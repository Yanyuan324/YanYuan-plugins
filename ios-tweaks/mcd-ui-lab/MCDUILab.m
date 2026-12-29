#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>
#import <math.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/runtime.h>
#import "MCDPolicy.h"

// Build with exact expected Bundle ID and version. Never run in other apps.
#ifndef MCD_TARGET_BUNDLE_ID
#error Define MCD_TARGET_BUNDLE_ID with the authorized exact app Bundle ID.
#endif
#ifndef MCD_TARGET_VERSION
#error Define MCD_TARGET_VERSION with the authorized exact app version.
#endif
#ifndef MCD_TARGET_BUILD
#error Define MCD_TARGET_BUILD with the authorized exact app build.
#endif

#include "MCDBadgeNet.inc"
#include "MCDAdFilter.inc"

static BOOL MCDSkipText(UIView *v);

static MCDTabKind MCDKind(NSString *title) {
    return mcd_tab_kind(title.UTF8String);
}

static UIWindow *MCDActiveWindow(void) {
    UIWindow *found=nil;
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:UIWindowScene.class] || scene.activationState != UISceneActivationStateForegroundActive) continue;
        for (UIWindow *w in ((UIWindowScene *)scene).windows) {
            if (!w.isKeyWindow || w.hidden || !w.rootViewController) continue;
            if (found || w.windowLevel!=UIWindowLevelNormal || w.alpha<0.05) return nil;
            found=w;
        }
    }
    return found;
}
static UIViewController *MCDTop(UIViewController *vc) {
    if (!vc) return nil;
    for (NSUInteger i = 0; i < 16; i++) {
        UIViewController *next = vc.presentedViewController;
        if (!next && [vc isKindOfClass:UITabBarController.class]) next = ((UITabBarController *)vc).selectedViewController;
        if (!next && [vc isKindOfClass:UINavigationController.class]) next = ((UINavigationController *)vc).visibleViewController;
        if (!next || next == vc) break;
        vc = next;
    }
    return vc;
}
static BOOL MCDInside(UIView *a, UIView *b) {
    return a && b && (a==b || [a isDescendantOfView:b]);
}
static BOOL MCDLive(UIView *v, UIWindow *w) {
    if (!v || !w || (v!=w && v.window!=w)) return NO;
    for (UIView *p=v;p;p=p.superview) {
        if (p.hidden || p.alpha<0.05) return NO;
        if (p==w) return YES;
    }
    return NO;
}
static CGRect MCDRect(UIView *v, UIWindow *w) { return [v convertRect:v.bounds toView:w]; }
static NSString *MCDTitle(UIView *v) {
    if ([v isKindOfClass:UILabel.class]) return ((UILabel *)v).text;
    if ([v isKindOfClass:UIButton.class]) return ((UIButton *)v).currentTitle;
    return nil;
}
static BOOL MCDVisibleLabel(UIView *v, UIWindow *w) {
    if (!MCDLive(v,w)) return NO;
    CGRect r=CGRectIntersection(MCDRect(v,w),w.bounds);
    if (CGRectIsEmpty(r) || CGRectIsNull(r)) return NO;
    UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r)) withEvent:nil];
    if (MCDInside(hit,v)) return YES;
    // UILabel is often non-interactive. Only accept a nearby, bounded ancestor.
    NSUInteger ancestors=0;
    for (UIView *p=v.superview; p && p!=w && ancestors<4; p=p.superview,ancestors++) {
        if (p!=hit) continue;
        CGRect q=MCDRect(p,w);
        return CGRectGetWidth(q)<=CGRectGetWidth(w.bounds) &&
               CGRectGetHeight(q)<CGRectGetHeight(w.bounds)*0.50;
    }
    return NO;
}
static void MCDHomeMarkers(UIView *v, UIWindow *w, unsigned *mask, NSUInteger *budget, NSUInteger depth, BOOL sample) {
    if (!v || !*budget || depth>24 || *mask==3 || MCDSkipText(v) || !MCDLive(v,w)) return;
    --*budget;
    CGRect area=MCDRect(v,w);
    if (!CGRectIntersectsRect(area,w.bounds) || CGRectGetMinY(area)>CGRectGetHeight(w.bounds)*0.7) return;
    NSString *s=MCDTitle(v);
    unsigned flag=[s isEqualToString:@"麦乐送"]?1:([s isEqualToString:@"到店取餐"]?2:0);
    if (flag) {
        CGRect r=MCDRect(v,w);
        if (CGRectGetMidY(r)<CGRectGetMinY(w.bounds)+CGRectGetHeight(w.bounds)*0.7 && CGRectIntersectsRect(r,w.bounds) && (!sample || MCDVisibleLabel(v,w))) {
            *mask|=flag;
        }
    }
    for (UIView *child in v.subviews) MCDHomeMarkers(child,w,mask,budget,depth+1,sample);
}
static BOOL MCDHomeState(UIWindow *w, UIViewController *top, BOOL sample) {
    unsigned mask=0; NSUInteger budget=6000;
    MCDHomeMarkers(top.viewIfLoaded,w,&mask,&budget,0,sample);
    return mask==3;
}
static BOOL MCDAtHome(UIWindow *w, UIViewController *top) { return MCDHomeState(w,top,YES); }
static NSString *MCDLabelName(MCDTabKind k) {
    switch(k) {
        case MCD_HOME:return @"首页"; case MCD_MINE:return @"我的";
        case MCD_DRAW:return @"奖励/抽奖"; case MCD_GOLD:return @"麦金卡"; case MCD_MALL:return @"麦麦商城";
        default:return @"未知";
    }
}
// Only the public view hierarchy observed in the V4 report is eligible.
static void MCDCollectBars(UIView *v, UIWindow *w, NSMutableArray<UITabBar *> *bars,
                           NSUInteger *budget, NSUInteger depth) {
    if (!*budget || bars.count>1 || !MCDLive(v,w)) return;
    if (depth>48) { *budget=0; return; }
    --*budget;
    if ([v isKindOfClass:UITabBar.class] && CGRectIntersectsRect(MCDRect(v,w),w.bounds)) {
        [bars addObject:(UITabBar *)v];
    }
    for (UIView *child in v.subviews) MCDCollectBars(child,w,bars,budget,depth+1);
}
static MCDTabKind MCDItemLabel(UIView *item, UIWindow *w) {
    MCDTabKind result=MCD_UNKNOWN;
    for (UIView *box in item.subviews) {
        if (![box isMemberOfClass:UIView.class] || !MCDLive(box,w)) continue;
        for (UIView *v in box.subviews) {
            if (![v isMemberOfClass:UILabel.class] || !MCDLive(v,w)) continue;
            NSString *text=((UILabel *)v).text;
            if (!text.length) continue;
            CGRect r=MCDRect(v,w);
            if (result!=MCD_UNKNOWN || !CGRectContainsRect(CGRectInset(MCDRect(item,w),-2,-2),r) ||
                CGRectIsEmpty(r)) return MCD_UNKNOWN;
            result=MCDKind(text);
            if (result==MCD_UNKNOWN) return MCD_UNKNOWN;
        }
    }
    return result;
}
// When our own modal is up, hit-testing would measure the alert. Recheck structure only.
static NSArray<UIView *> *MCDVerifiedRow(UIWindow *w, BOOL sample, NSMutableString *info) {
    NSMutableArray<UITabBar *> *bars=[NSMutableArray array];
    NSUInteger budget=6000;
    MCDCollectBars(w,w,bars,&budget,0);
    [info appendFormat:@"可见底栏 %lu，遍历%@。",(unsigned long)bars.count,budget?@"完成":@"超限"];
    if (!budget || bars.count!=1) return nil;
    UITabBar *bar=bars.firstObject;
    CGRect b=MCDRect(bar,w);
    if (![bar isMemberOfClass:UITabBar.class] || !bar.userInteractionEnabled ||
        fabs(CGRectGetMinX(b)-CGRectGetMinX(w.bounds))>2 ||
        fabs(CGRectGetMaxX(b)-CGRectGetMaxX(w.bounds))>2 ||
        fabs(CGRectGetMaxY(b)-CGRectGetMaxY(w.bounds))>2 ||
        CGRectGetHeight(b)<47 || CGRectGetHeight(b)>110) {
        [info appendString:@"底栏类型或位置不符。"]; return nil;
    }
    NSMutableArray<UIView *> *row=[NSMutableArray array];
    NSUInteger shortOnly=0;
    for (UIView *v in bar.subviews) {
        NSString *cls=NSStringFromClass(v.class);
        if (!mcd_item_class(cls.UTF8String)) {
            if ([cls hasSuffix:@".MCDTabItemView"]) ++shortOnly;
            continue;
        }
        if (!MCDLive(v,w)) { [info appendString:@"存在不可见的目标项。"]; return nil; }
        [row addObject:v];
    }
    NSUInteger n=row.count;
    [info appendFormat:@"直属精确类 %lu，带模块前缀 %lu。",(unsigned long)n,(unsigned long)shortOnly];
    if (shortOnly || (n!=4 && n!=5)) return nil;
    [row sortUsingComparator:^NSComparisonResult(UIView *a,UIView *c) {
        CGFloat x=CGRectGetMinX(MCDRect(a,w)),y=CGRectGetMinX(MCDRect(c,w));
        return x<y?NSOrderedAscending:(x>y?NSOrderedDescending:NSOrderedSame);
    }];
    MCDTabKind kinds[5]={0};
    BOOL ok=YES;
    for (NSUInteger i=0;i<n;i++) {
        UIView *v=row[i];
        CGRect r=MCDRect(v,w);
        BOOL geometry=mcd_slot(n,i,CGRectGetWidth(b),CGRectGetMinX(r)-CGRectGetMinX(b),
                               CGRectGetMinY(r)-CGRectGetMinY(b),CGRectGetWidth(r),CGRectGetHeight(r));
        kinds[i]=MCDItemLabel(v,w);
        if (!geometry || kinds[i]==MCD_UNKNOWN || v.superview!=bar ||
            mcd_middle(n,i)==mcd_keep(kinds[i])) ok=NO;
        if (sample) {
            if (mcd_middle(n,i) && (v.maskView || v.layer.mask)) {
                [info appendString:@"已有遮罩。"]; ok=NO;
            }
            UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r)) withEvent:nil];
            NSString *where=hit==bar?@"栏":MCDInside(hit,v)?@"本项":MCDInside(hit,bar)?@"栏内其他":@"栏外";
            if (!MCDInside(hit,bar)) ok=NO;
            for (UIView *sibling in row) if (sibling!=v && MCDInside(hit,sibling)) ok=NO;
            [info appendFormat:@"\n%lu. %@ %.0fx%.0f %@，中心命中%@",
                (unsigned long)(i+1),MCDLabelName(kinds[i]),CGRectGetWidth(r),CGRectGetHeight(r),
                geometry?@"位置符合":@"位置异常",where];
        }
    }
    UITabBarItem *selected=bar.selectedItem;
    NSUInteger index=selected?[bar.items indexOfObjectIdenticalTo:selected]:NSNotFound;
    if (!selected || !bar.items.count || index!=0) ok=NO;
    [info appendFormat:@"\n系统选中项%@。",!selected?@"未知":index==0?@"为首项":@"不是首项"];
    if (!mcd_at_home_row(kinds,n,selected!=nil,index)) {
        [info appendString:@"标签顺序或选中项不符。"]; return nil;
    }
    return ok?[row copy]:nil;
}


__attribute__((unused)) static UIViewController *MCDPresenter(UIWindow *w) {
    UIViewController *root=w.rootViewController,*top=MCDTop(root);
    if (!w || !w.isKeyWindow || !top || top.viewIfLoaded.window!=w ||
        root.presentedViewController || [top isKindOfClass:UIAlertController.class]) return nil;
    for (UIViewController *p=top;p;p=p.parentViewController) {
        if (p.presentedViewController || p.isBeingPresented || p.isBeingDismissed ||
            p.isMovingToParentViewController || p.isMovingFromParentViewController ||
            p.transitionCoordinator) return nil;
        if (p==root) return top;
    }
    return nil;
}
__attribute__((unused)) static BOOL MCDSameItems(NSArray *before, NSArray *after) {
    if (!before || before.count!=after.count) return NO;
    for (NSUInteger i=0;i<before.count;i++) if (before[i]!=after[i]) return NO;
    return YES;
}
static NSUInteger MCDGestures(UIView *v) {
    NSUInteger count=0;
    for (UIGestureRecognizer *g in v.gestureRecognizers) if (g.enabled) ++count;
    return count;
}
__attribute__((unused)) static NSUInteger MCDSharedGestures(UIView *bar) {
    NSUInteger n=0;
    for (UIView *p=bar.superview;p;p=p.superview) n+=MCDGestures(p);
    return n;
}
__attribute__((unused)) static BOOL MCDStillBound(UIWindow *w, UITabBar *bar, NSArray<UIView *> *row) {
    if (!MCDLive(bar,w) || !bar.userInteractionEnabled) return NO;
    NSUInteger seen=0;
    for (UIView *v in bar.subviews) {
        NSString *cls=NSStringFromClass(v.class);
        if ([cls hasSuffix:@".MCDTabItemView"]) return NO;
        if (mcd_item_class(cls.UTF8String)) ++seen;
    }
    if (seen!=row.count || (seen!=4 && seen!=5)) return NO;
    MCDTabKind kinds[5]={0};
    CGRect b=MCDRect(bar,w);
    for (NSUInteger i=0;i<row.count;i++) {
        UIView *v=row[i];
        if (v.superview!=bar || !MCDLive(v,w)) return NO;
        CGRect f=MCDRect(v,w);
        if (!mcd_slot(row.count,i,CGRectGetWidth(b),CGRectGetMinX(f)-CGRectGetMinX(b),
                      CGRectGetMinY(f)-CGRectGetMinY(b),CGRectGetWidth(f),CGRectGetHeight(f))) return NO;
        kinds[i]=MCDItemLabel(v,w);
    }
    UITabBarItem *selected=bar.selectedItem;
    return selected && mcd_at_home_row(kinds,row.count,true,
        selected && bar.items.count?[bar.items indexOfObjectIdenticalTo:selected]:NSNotFound);
}

static BOOL MCDSkipText(UIView *v) {
    Class web=NSClassFromString(@"WKWebView");
    return [v isKindOfClass:UITextField.class] || [v isKindOfClass:UITextView.class] ||
           [v isKindOfClass:UISearchBar.class] || (web && [v isKindOfClass:web]);
}
static NSString *MCDPublicClass(id object, NSMutableDictionary<NSString *,NSNumber *> *custom) {
    if (!object) return @"none";
    NSString *name=NSStringFromClass([object class]);
    NSCharacterSet *bad=[[NSCharacterSet characterSetWithCharactersInString:
        @"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_."] invertedSet];
    NSBundle *owner=[NSBundle bundleForClass:[object class]];
    Class web=NSClassFromString(@"WKWebView");
    BOOL system=owner==[NSBundle bundleForClass:UIView.class] || (web && owner==[NSBundle bundleForClass:web]);
    BOOL safe=name.length<=64 && [name rangeOfCharacterFromSet:bad].location==NSNotFound &&
        ([name isEqualToString:@"MCDTabItemView"] || (system &&
         ([name hasPrefix:@"UI"] || [name hasPrefix:@"_UI"] || [name hasPrefix:@"WK"])));
    if (safe) return name;
    NSNumber *n=custom[name];
    if (!n) { n=@(custom.count+1); custom[name]=n; }
    return [NSString stringWithFormat:@"Custom#%@",n];
}
static NSArray<NSNumber *> *MCDFrame(CGRect r) {
    if (CGRectIsNull(r) || CGRectIsInfinite(r)) return @[];
    CGFloat x=CGRectGetMinX(r),y=CGRectGetMinY(r),width=CGRectGetWidth(r),height=CGRectGetHeight(r);
    if (!isfinite(x)||!isfinite(y)||!isfinite(width)||!isfinite(height) ||
        fabs(x)>1000000 || fabs(y)>1000000 || fabs(width)>1000000 || fabs(height)>1000000) return @[];
    return @[@(llround(x)),@(llround(y)),@(llround(width)),@(llround(height))];
}
static NSArray *MCDGestureTypes(UIView *v) {
    NSMutableArray *items=[NSMutableArray array];
    for (UIGestureRecognizer *g in v.gestureRecognizers) {
        if (items.count>=20) break;
        NSString *type=@"other";
        if ([g isKindOfClass:UITapGestureRecognizer.class]) type=@"tap";
        else if ([g isKindOfClass:UILongPressGestureRecognizer.class]) type=@"longpress";
        else if ([g isKindOfClass:UIPanGestureRecognizer.class]) type=@"pan";
        else if ([g isKindOfClass:UISwipeGestureRecognizer.class]) type=@"swipe";
        else if ([g isKindOfClass:UIPinchGestureRecognizer.class]) type=@"pinch";
        else if ([g isKindOfClass:UIRotationGestureRecognizer.class]) type=@"rotation";
        NSMutableDictionary *d=[@{@"type":type,@"enabled":@(g.enabled),
            @"cancelTouches":@(g.cancelsTouchesInView)} mutableCopy];
        if ([g isKindOfClass:UITapGestureRecognizer.class]) {
            UITapGestureRecognizer *tap=(UITapGestureRecognizer *)g;
            d[@"touches"]=@(tap.numberOfTouchesRequired); d[@"taps"]=@(tap.numberOfTapsRequired);
        } else if ([g isKindOfClass:UILongPressGestureRecognizer.class]) {
            UILongPressGestureRecognizer *press=(UILongPressGestureRecognizer *)g;
            d[@"touches"]=@(press.numberOfTouchesRequired);
        }
        [items addObject:d];
    }
    return items;
}
static NSArray<NSString *> *MCDKnownNames(void) {
    return @[@"none",@"首页",@"我的",@"奖励/抽奖",@"麦金卡",@"麦麦商城",
        @"",@"",@"",@"",@"语言",@"缓存",@"隐私",@"隐私政策摘要",@"个人信息共享清单",@"联系客服",@"关于麦当劳APP",
        @"",@"",@"",@"",@"",@"",@"",@"",@"",@"",@"",@"",@"",
        @"设置",@"麦乐送",@"到店取餐",@"甜品站",@"麦咖啡",@"麦麦日历",@"亲子乐园",@"车道取餐",
        @"派对预定",@"派对预订",@"企业团餐",@"更多优惠",@"去领取",@"领券",@"会员日领券",
        @"麦当劳APP更便宜！",@"麦当劳APP更便宜!",@"麦当劳APP更便宜",@"我的优惠券",
        @"我的徽章",@"我的奖品",@"麦当劳钱包",@"我的订单",@"我的收藏",@"发票管理",@"我的地址",@"车辆管理",@"小组件",@"学生专属",@"宝贝管理",@"送卡券",@"兑换券",@"投诉与建议",@"经营证照公示",@"条款与规则",@"今日可用",@"明天",@"后天"];
}
static int MCDNodeLabel(UIView *v) {
    // Only fixed feature names. Never query arbitrary accessibility labels or values.
    if (MCDSkipText(v)) return 0;
    NSString *s=MCDTitle(v);
    return s.length<=20?mcd_ui_label(s.UTF8String):0;
}
// Keep live UI objects only while collecting. Persist only structural metadata,
// parent IDs, bounds, hit node IDs, categories and recognizer types.
static void MCDCollectNodes(UIView *v, UIWindow *w, CGRect visible, NSInteger parent,
    NSMutableArray<NSMutableDictionary *> *nodes, NSMutableArray<UIView *> *objects,
    NSMapTable<UIView *,NSNumber *> *indices, NSMutableDictionary<NSString *,NSNumber *> *custom,
    NSUInteger *budget, BOOL *truncated, unsigned depth) {
    if (!v || !MCDLive(v,w)) return;
    if (depth>40 || !*budget || nodes.count>=MCD_DIAG_MAX_NODES) { *truncated=YES; return; }
    --*budget;
    CGRect raw=MCDRect(v,w), clip=CGRectIntersection(raw,visible);
    if (CGRectIsNull(clip) || CGRectIsEmpty(clip)) return;
    NSUInteger i=nodes.count;
    [indices setObject:@(i) forKey:v];
    NSMutableDictionary *d=[@{@"id":@(i),@"parent":@(parent),@"class":MCDPublicClass(v,custom),
        @"frame":MCDFrame(raw),@"visibleFrame":MCDFrame(clip),
        @"interacts":@(v.userInteractionEnabled),@"control":@([v isKindOfClass:UIControl.class]),
        @"gestures":MCDGestureTypes(v),@"label":@(MCDNodeLabel(v))} mutableCopy];
    BOOL sensitive=MCDSkipText(v);
    if (sensitive) d[@"interiorSkipped"]=@YES;
    [nodes addObject:d]; [objects addObject:v];
    if (sensitive) return;
    CGRect childBounds=v.clipsToBounds?clip:visible;
    for (UIView *child in v.subviews) {
        if (nodes.count>=MCD_DIAG_MAX_NODES || !*budget) { *truncated=YES; break; }
        MCDCollectNodes(child,w,childBounds,(NSInteger)i,nodes,objects,indices,custom,budget,truncated,depth+1);
    }
}
static BOOL MCDBadgeRouteProbeEnabled=NO,MCDBadgeProbeSawList=NO;
static NSDictionary *MCDBadgeRouteProbe(UIWindow *w,UIViewController *top);
static void MCDBadgeRouteObservationStart(void);
static void MCDBadgeRouteObservationStop(void);
static NSArray *MCDBadgeRouteObservationEvents(void);
static NSDictionary *MCDCollectPage(UIWindow *w, UIViewController *top) {
    NSMutableArray<NSMutableDictionary *> *nodes=[NSMutableArray array];
    NSMutableArray<UIView *> *objects=[NSMutableArray array];
    NSMapTable<UIView *,NSNumber *> *indices=[NSMapTable mapTableWithKeyOptions:NSPointerFunctionsStrongMemory|NSPointerFunctionsObjectPointerPersonality valueOptions:NSPointerFunctionsStrongMemory];
    NSMutableDictionary<NSString *,NSNumber *> *custom=[NSMutableDictionary dictionary];
    NSUInteger budget=5000; BOOL truncated=NO;
    MCDCollectNodes(w,w,w.bounds,-1,nodes,objects,indices,custom,&budget,&truncated,0);
    for (NSUInteger i=0;i<nodes.count;i++) {
        UIView *v=objects[i];
        NSArray *frame=nodes[i][@"visibleFrame"];
        if (frame.count!=4 || [nodes[i][@"interiorSkipped"] boolValue]) continue;
        CGPoint p=CGPointMake([frame[0] doubleValue]+[frame[2] doubleValue]/2,
                              [frame[1] doubleValue]+[frame[3] doubleValue]/2);
        UIView *hit=[w hitTest:p withEvent:nil];
        NSNumber *hitID=hit?[indices objectForKey:hit]:nil;
        nodes[i][@"hit"]=hitID ?: @(-1);
        if (!hitID) nodes[i][@"hitClass"]=MCDPublicClass(hit,custom);
        if (v==top.viewIfLoaded) nodes[i][@"currentPageRoot"]=@YES;
    }
    // Identify only the original known homepage markers and tab row. Diagnostic
    // does not rely on them to capture the user-selected current page.
    unsigned mask=0; NSUInteger homeBudget=6000;
    MCDHomeMarkers(w,w,&mask,&homeBudget,0,YES);
    NSArray<UIView *> *row=MCDVerifiedRow(w,YES,nil);
    NSMutableArray *tabIDs=[NSMutableArray array];
    for (UIView *v in row) [tabIDs addObject:[indices objectForKey:v]?:@(-1)];
    BOOL topHome=MCDAtHome(w,top);
    NSMutableArray *controllers=[NSMutableArray array];
    for (UIViewController *c=top;c && controllers.count<8;c=c.parentViewController)
        [controllers addObject:MCDPublicClass(c,custom)];
    BOOL mapping=NO; NSString *mappingStatus=row?@"controller_or_bar_mismatch":@"no_tab_row";
    UITabBarController *tabs=top.tabBarController;
    UITabBar *bar=(UITabBar *)row.firstObject.superview;
    if (tabs && row.count>=4 && tabs.tabBar==bar && tabs.viewControllers.count==row.count && bar.items.count==row.count) {
        mapping=YES;
        for (NSUInteger i=0;i<row.count;i++) if (tabs.viewControllers[i].tabBarItem!=bar.items[i]) mapping=NO;
        mappingStatus=mapping?@"ordered_mapping":@"item_identity_mismatch";
    } else if (tabs && bar && tabs.tabBar==bar) mappingStatus=@"count_mismatch";
    id compatibility=[NSBundle.mainBundle objectForInfoDictionaryKey:@"UIDesignRequiresCompatibility"];
    NSMutableDictionary *glass=[@{@"UIGlassEffectAvailable":@(NSClassFromString(@"UIGlassEffect")!=Nil),
        @"compatibilityFlag":[compatibility isKindOfClass:NSNumber.class]?@([compatibility boolValue]):(compatibility?@"other":@"unset"),
        @"safeArea":@[@(w.safeAreaInsets.top),@(w.safeAreaInsets.left),@(w.safeAreaInsets.bottom),@(w.safeAreaInsets.right)]} mutableCopy];
    if (bar) {
        glass[@"tabFrame"]=MCDFrame(MCDRect(bar,w));
        glass[@"standardBackgroundEffect"]=MCDPublicClass(bar.standardAppearance.backgroundEffect,custom);
        glass[@"scrollEdgeBackgroundEffect"]=MCDPublicClass(bar.scrollEdgeAppearance.backgroundEffect,custom);
        glass[@"selectedFirst"]=@(bar.items.count>0 && bar.selectedItem==bar.items.firstObject);
        NSMutableArray *children=[NSMutableArray array];
        for (UIView *v in bar.subviews) {
            if (children.count>=30) break;
            [children addObject:@{@"class":MCDPublicClass(v,custom),@"frame":MCDFrame(MCDRect(v,w)),
                @"node":[indices objectForKey:v]?:@(-1)}];
        }
        glass[@"barChildren"]=children;
    }
    NSMutableArray<UITabBar *> *visibleBars=[NSMutableArray array];
    NSUInteger barBudget=6000;
    MCDCollectBars(w,w,visibleBars,&barBudget,0);
    NSMutableArray *barInventory=[NSMutableArray array];
    for (UITabBar *visibleBar in visibleBars) {
        NSMutableArray *children=[NSMutableArray array];
        for (UIView *v in visibleBar.subviews) {
            if (children.count>=40) break;
            if (!MCDLive(v,w)) continue;
            MCDTabKind kind=MCDItemLabel(v,w);
            [children addObject:@{@"id":[indices objectForKey:v]?:@(-1),
                @"class":MCDPublicClass(v,custom),@"frame":MCDFrame(MCDRect(v,w)),
                @"knownTabKind":@(kind)}];
        }
        [barInventory addObject:@{@"id":[indices objectForKey:visibleBar]?:@(-1),
            @"frame":MCDFrame(MCDRect(visibleBar,w)),@"children":children,
            @"selectedIndex":@(visibleBar.selectedItem?[visibleBar.items indexOfObjectIdenticalTo:visibleBar.selectedItem]:NSNotFound)}];
    }
    NSMutableDictionary *report=[@{@"window":MCDFrame(w.bounds),@"controllers":controllers,@"nodes":nodes,@"liquidGlass":glass,@"barInventory":barInventory,
        @"truncated":@(truncated),@"homeWholeWindow":@(mask==3),@"homeCurrentPage":@(topHome),
        @"tabNodeIDs":tabIDs,@"nativeTabMapping":@(mapping),@"mappingStatus":mappingStatus,@"voiceOver":@(UIAccessibilityIsVoiceOverRunning()),
        @"switchControl":@(UIAccessibilityIsSwitchControlRunning())} mutableCopy];
    if(MCDBadgeRouteProbeEnabled){NSDictionary *probe=MCDBadgeRouteProbe(w,top);if(probe)report[@"badgeRouteProbe"]=probe;}
    return report;
}
// V11: read-only, user-driven. A non-key compact window isolates controls from
// app gestures. No page collection or export is triggered by a timer.
static NSMutableArray<NSDictionary *> *MCDPages;
static BOOL MCDKeyboard=NO, MCDArmed=NO, MCDExporting=NO, MCDFinished=NO;
static NSUInteger MCDExportGeneration=0;
static NSTimer *MCDPanelTimer;
static UILabel *MCDStatus;
static UIButton *MCDCaptureButton,*MCDFinishButton;
static UIWindow *MCDPanel;
static NSString *MCDStatusText;
static CGPoint MCDOrigin;
static BOOL MCDHasOrigin=NO;
static void MCDRefreshPanel(void);
static void MCDSetStatus(NSString *s) { MCDStatusText=[s copy]; MCDStatus.text=s; }
static void MCDUpdateButtons(void) {
    MCDCaptureButton.enabled=mcd_manual_can_capture(MCDArmed,MCDFinished,MCDExporting,true,MCDPages.count);
    MCDFinishButton.enabled=mcd_manual_can_export(MCDArmed,MCDExporting,true,MCDPages.count);
}
static BOOL MCDSensitiveController(UIViewController *top) {
    NSArray *excluded=@[@"登录",@"登录/注册",@"支付",@"收银台",@"确认订单",@"订单详情",@"个人资料",@"地址管理",@"购物车",@"账户安全",@"修改手机号",@"我的订单"];
    for (UIViewController *p=top;p;p=p.parentViewController) {
        for (NSString *title in @[p.navigationItem.title?:@"",p.title?:@""]) {
            for (NSString *term in excluded) if ([title containsString:term]) return YES;
        }
    }
    return NO;
}
static UIViewController *MCDDiagnosticPresenter(UIWindow *w) {
    if (!w || !w.isKeyWindow || MCDKeyboard || UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) return nil;
    UIViewController *root=w.rootViewController,*top=MCDTop(root);
    if (!top || top.viewIfLoaded.window!=w ||
        [top isKindOfClass:UIAlertController.class] || [top isKindOfClass:UIActivityViewController.class]) return nil;
    for (UIViewController *c=top;c;c=c.parentViewController) {
        if (c.presentedViewController || c.isBeingPresented || c.isBeingDismissed ||
            c.isMovingToParentViewController || c.isMovingFromParentViewController || c.transitionCoordinator) return nil;
        if (c.presentingViewController) {
            // Accept a stable fullscreen presented container, not an alert,
            // sheet or partially covering page.
            if (c.modalPresentationStyle!=UIModalPresentationFullScreen ||
                !c.viewIfLoaded || c.viewIfLoaded.window!=w ||
                !CGRectContainsRect(CGRectInset(MCDRect(c.viewIfLoaded,w),-2,-2),w.bounds)) return nil;
        }
    }
    return top;
}
static NSData *MCDReportData(void) {
    NSMutableDictionary *data=[@{@"schema":@"mcd-ui-diagnostic-11",
        @"labelLegend":MCDKnownNames(),@"pages":MCDPages?:@[]} mutableCopy];
    if(MCDBadgeRouteProbeEnabled)data[@"badgeRouteEvents"]=MCDBadgeRouteObservationEvents();
    return [NSJSONSerialization dataWithJSONObject:data options:NSJSONWritingSortedKeys error:nil];
}
static void MCDStopPanel(void) {
    ++MCDExportGeneration;
    MCDArmed=NO;MCDBadgeRouteObservationStop();MCDBadgeRouteProbeEnabled=NO;MCDBadgeProbeSawList=NO;
    [MCDPanelTimer invalidate]; MCDPanelTimer=nil;
    MCDPanel.hidden=YES; MCDPanel.rootViewController=nil; MCDPanel=nil;
    MCDStatus=nil; MCDCaptureButton=nil; MCDFinishButton=nil;
    MCDStatusText=nil; MCDHasOrigin=NO;
    MCDPages=nil; MCDFinished=NO; MCDExporting=NO;
}
static void MCDCaptureNow(void) {
    if (!MCDArmed || MCDExporting || MCDFinished) return;
    UIWindow *w=MCDActiveWindow();
    UIViewController *top=MCDDiagnosticPresenter(w);
    if (!top || MCDSensitiveController(top)) { MCDSetStatus(@"当前页不可采集，请返回公开页"); return; }
    if (!mcd_manual_can_capture(MCDArmed,MCDFinished,MCDExporting,true,MCDPages.count)) { MCDSetStatus(@"已达上限，请结束导出"); MCDUpdateButtons(); return; }
    // Panel is a separate non-key window, never part of the inspected hierarchy.
    NSDictionary *page=MCDCollectPage(w,top);
    if ([page[@"nodes"] count]==0) { MCDSetStatus(@"未发现控件，请重试"); return; }
    [MCDPages addObject:page];
    MCDSetStatus([NSString stringWithFormat:@"已采集 %lu/5 页 · 本页 %lu 控件%@",
        (unsigned long)MCDPages.count,(unsigned long)[page[@"nodes"] count],[page[@"truncated"] boolValue]?@"（部分）":@""]);
    MCDUpdateButtons();
}
static void MCDFinishNow(void) {
    if (!mcd_manual_can_export(MCDArmed,MCDExporting,true,MCDPages.count)) return;
    UIWindow *w=MCDActiveWindow();
    UIViewController *top=MCDDiagnosticPresenter(w);
    if (!top || MCDSensitiveController(top)) { MCDSetStatus(@"返回公开页后再导出"); return; }
    MCDFinished=YES;
    MCDBadgeRouteObservationStop();
    NSMutableArray<NSData *> *parts=[NSMutableArray array];
    NSData *data=MCDReportData();
    const NSUInteger maxPart=4*1024*1024;
    if (data.length && data.length<=maxPart) [parts addObject:data];
    else for (NSUInteger i=0;i<MCDPages.count;i++) {
        NSMutableDictionary *chunk=[@{@"schema":@"mcd-ui-diagnostic-11",
            @"part":@(i+1),@"totalParts":@(MCDPages.count),@"labelLegend":MCDKnownNames(),@"pages":@[MCDPages[i]]} mutableCopy];
        if(MCDBadgeRouteProbeEnabled)chunk[@"badgeRouteEvents"]=MCDBadgeRouteObservationEvents();
        NSData *part=[NSJSONSerialization dataWithJSONObject:chunk options:NSJSONWritingSortedKeys error:nil];
        if (!part.length || part.length>maxPart) { [parts removeAllObjects]; break; }
        [parts addObject:part];
    }
    NSMutableArray<NSURL *> *urls=[NSMutableArray array];
    for (NSData *part in parts) {
        NSURL *url=[NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:
            [NSString stringWithFormat:@"MCD-UI-Diagnostic-%@.json",NSUUID.UUID.UUIDString]]];
        if (![part writeToURL:url options:NSDataWritingAtomic|NSDataWritingFileProtectionComplete error:nil]) break;
        [urls addObject:url];
    }
    if (!urls.count || urls.count!=parts.count) {
        for (NSURL *url in urls) [NSFileManager.defaultManager removeItemAtURL:url error:nil];
        MCDSetStatus(@"导出失败，数据仍保留，请重试"); MCDUpdateButtons(); return;
    }
    NSUInteger exportGeneration=++MCDExportGeneration;
    MCDExporting=YES; MCDUpdateButtons(); MCDPanel.hidden=YES;
    UIActivityViewController *share=[[UIActivityViewController alloc] initWithActivityItems:urls applicationActivities:nil];
    if (share.popoverPresentationController) {
        share.popoverPresentationController.sourceView=top.viewIfLoaded;
        share.popoverPresentationController.sourceRect=CGRectMake(CGRectGetMidX(top.view.bounds),CGRectGetMidY(top.view.bounds),1,1);
    }
    share.completionWithItemsHandler=^(__unused UIActivityType type,BOOL complete,__unused NSArray *items,NSError *e){
        for (NSURL *url in urls) [NSFileManager.defaultManager removeItemAtURL:url error:nil];
        if (exportGeneration!=MCDExportGeneration) return;
        MCDExporting=NO;
        if (complete && !e) { MCDStopPanel(); return; }
        MCDSetStatus(@"已结束采集，可再次导出"); MCDUpdateButtons(); MCDRefreshPanel();
    };
    [top presentViewController:share animated:YES completion:nil];
    // If UIKit rejects presentation, keep all data and the manual export control.
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if (MCDArmed && MCDExporting && exportGeneration==MCDExportGeneration && !share.presentingViewController && !share.isBeingPresented) {
            for (NSURL *url in urls) [NSFileManager.defaultManager removeItemAtURL:url error:nil];
            MCDExporting=NO; MCDSetStatus(@"分享页未打开，请重试"); MCDUpdateButtons(); MCDRefreshPanel();
        }
    });
}
@interface MCDLab11Window : UIWindow
@end
@implementation MCDLab11Window
- (BOOL)canBecomeKeyWindow { return NO; }
@end
@interface MCDLab11Actions : NSObject
- (void)capture:(id)sender;
- (void)finish:(id)sender;
- (void)close:(id)sender;
- (void)drag:(UIPanGestureRecognizer *)gesture;
@end
@implementation MCDLab11Actions
- (void)capture:(__unused id)sender { MCDCaptureNow(); }
- (void)finish:(__unused id)sender { MCDFinishNow(); }
- (void)close:(__unused id)sender {
    if (!MCDPages.count) { MCDStopPanel(); return; }
    UIViewController *top=MCDDiagnosticPresenter(MCDActiveWindow());
    if (!top || MCDSensitiveController(top)) { MCDSetStatus(@"返回公开页后可关闭"); return; }
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"关闭诊断"
        message:@"尚未导出的诊断数据将丢弃。" preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"继续诊断" style:UIAlertActionStyleCancel handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:@"丢弃并关闭" style:UIAlertActionStyleDestructive handler:^(__unused UIAlertAction *act){ MCDStopPanel(); }]];
    [top presentViewController:a animated:YES completion:nil];
}
- (void)drag:(UIPanGestureRecognizer *)gesture {
    if (!MCDPanel) return;
    CGPoint delta=[gesture translationInView:MCDPanel.rootViewController.view];
    MCDOrigin=CGPointMake(MCDPanel.frame.origin.x+delta.x,MCDPanel.frame.origin.y+delta.y);
    MCDHasOrigin=YES;
    [gesture setTranslation:CGPointZero inView:MCDPanel.rootViewController.view];
    MCDRefreshPanel();
}
@end
static MCDLab11Actions *MCDActions;
static UIButton *MCDButton(NSString *title,CGRect frame,SEL action) {
    UIButton *b=[UIButton buttonWithType:UIButtonTypeSystem];
    b.frame=frame; b.titleLabel.font=[UIFont systemFontOfSize:14 weight:UIFontWeightSemibold];
    [b setTitle:title forState:UIControlStateNormal];
    [b addTarget:MCDActions action:action forControlEvents:UIControlEventTouchUpInside];
    return b;
}
static void MCDCreatePanel(UIWindowScene *scene) {
    MCDPanel.hidden=YES; MCDPanel.rootViewController=nil;
    MCDPanel=[[MCDLab11Window alloc] initWithWindowScene:scene];
    MCDPanel.windowLevel=UIWindowLevelNormal+1;
    MCDPanel.backgroundColor=UIColor.clearColor;
    UIViewController *vc=[UIViewController new];
    vc.view.backgroundColor=UIColor.secondarySystemBackgroundColor;
    vc.view.layer.cornerRadius=14; vc.view.layer.masksToBounds=YES;
    vc.view.layer.borderWidth=1; vc.view.layer.borderColor=UIColor.separatorColor.CGColor;
    MCDPanel.rootViewController=vc;
    if (!MCDActions) MCDActions=[MCDLab11Actions new];
    MCDStatus=[[UILabel alloc] initWithFrame:CGRectMake(8,3,284,30)];
    MCDStatus.font=[UIFont systemFontOfSize:12 weight:UIFontWeightSemibold];
    MCDStatus.textColor=UIColor.labelColor; MCDStatus.textAlignment=NSTextAlignmentCenter;
    MCDStatus.adjustsFontSizeToFitWidth=YES; MCDStatus.minimumScaleFactor=0.75;
    MCDStatus.text=MCDStatusText; MCDStatus.userInteractionEnabled=YES;
    [MCDStatus addGestureRecognizer:[[UIPanGestureRecognizer alloc] initWithTarget:MCDActions action:@selector(drag:)]];
    [vc.view addSubview:MCDStatus];
    MCDCaptureButton=MCDButton(@"采集公开页",CGRectMake(4,32,120,44),@selector(capture:));
    MCDFinishButton=MCDButton(@"结束导出",CGRectMake(126,32,120,44),@selector(finish:));
    UIButton *close=MCDButton(@"×",CGRectMake(248,32,48,44),@selector(close:));
    close.accessibilityLabel=@"关闭诊断";
    for (UIButton *b in @[MCDCaptureButton,MCDFinishButton,close]) [vc.view addSubview:b];
    MCDUpdateButtons();
}
static void MCDRefreshPanel(void) {
    if (!MCDArmed || MCDExporting || MCDKeyboard || UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) {
        MCDPanel.hidden=YES; return;
    }
    UIWindow *w=MCDActiveWindow();
    UIViewController *top=MCDTop(w.rootViewController);
    // Visibility does not depend on the strict presenter lookup. If a capture
    // is temporarily unavailable, its button reports that explicitly.
    if (!w || !w.windowScene || MCDSensitiveController(top) || [top isKindOfClass:UIAlertController.class] ||
        [top isKindOfClass:UIActivityViewController.class]) { MCDPanel.hidden=YES; return; }
    if (!MCDPanel || MCDPanel.windowScene!=w.windowScene) MCDCreatePanel(w.windowScene);
    CGRect safe=UIEdgeInsetsInsetRect(w.frame,w.safeAreaInsets);
    if (CGRectGetWidth(safe)<300 || CGRectGetHeight(safe)<80) { MCDPanel.hidden=YES; return; }
    CGPoint pos=MCDHasOrigin?MCDOrigin:CGPointMake(CGRectGetMidX(safe)-150,CGRectGetMinY(safe)+6);
    pos.x=MAX(CGRectGetMinX(safe),MIN(pos.x,CGRectGetMaxX(safe)-300));
    pos.y=MAX(CGRectGetMinY(safe),MIN(pos.y,CGRectGetMaxY(safe)-80));
    MCDPanel.frame=CGRectMake(pos.x,pos.y,300,80);
    MCDPanel.hidden=NO; // Do not call makeKeyWindow or makeKeyAndVisible.
}
static void MCDArm(void) {
    MCDArmed=YES; MCDFinished=NO; MCDBadgeRouteProbeEnabled=NO;MCDBadgeProbeSawList=NO;MCDPages=[NSMutableArray array];
    MCDSetStatus(@"仅公开页面 · 已采集 0/5 页");
    [MCDPanelTimer invalidate];
    MCDPanelTimer=[NSTimer timerWithTimeInterval:0.5 repeats:YES block:^(__unused NSTimer *timer){ MCDRefreshPanel(); }];
    [[NSRunLoop mainRunLoop] addTimer:MCDPanelTimer forMode:NSRunLoopCommonModes];
    MCDRefreshPanel();
}
// V12: the actual tab hit target was confirmed on Home and My by V11.
static NSTimer *MCDBindingTimer;
static __weak UIControl *MCDMineControl;
static UILongPressGestureRecognizer *MCDMinePress;
static BOOL MCDMarketingEnabled=NO, MCDYellowEnabled=NO, MCDShortcutsEnabled=NO;
static __weak UITableViewCell *MCDShortcutsCell;
static __weak UIView *MCDShortcutsContent;
static BOOL MCDShortcutsApplied=NO;
static __weak UITableViewCell *MCDMarketingCell,*MCDYellowCell;
static __weak UIView *MCDMarketingContent,*MCDYellowContent;
static __weak UIView *MCDPartyCard,*MCDCorpCard,*MCDCardParent;
static BOOL MCDMarketingApplied=NO, MCDYellowApplied=NO;
static __weak UIViewController *MCDSettings;
static NSUInteger MCDMenuGeneration=0;
static __weak UIWindow *MCDRequestedWindow;
static __weak UIControl *MCDRequestedControl;
static NSString *MCDLastFinding=@"尚未验证";
static NSString *MCDModuleContextFinding=@"等待根页面识别";
static NSString *MCDHomeStatus=@"等待首页实际应用";
static UITabBarController *MCDTabs(UIViewController *top) {
    if ([top isKindOfClass:UITabBarController.class]) return (UITabBarController *)top;
    return top.tabBarController;
}
static BOOL MCDIsMine(UIViewController *top) {
    UITabBarController *tabs=MCDTabs(top);NSUInteger n=tabs.viewControllers.count;
    return (n==4||n==5)&&tabs.selectedIndex==n-1;
}
static NSArray<NSArray<UIView *> *> *MCDNativeRow(UIWindow *w,UIViewController *top) {
    UITabBarController *tabs=MCDTabs(top); UITabBar *bar=tabs.tabBar;
    if (!w || !top || !tabs || !MCDLive(bar,w) || ![bar isMemberOfClass:UITabBar.class] || !bar.userInteractionEnabled) return nil;
    NSUInteger n=tabs.viewControllers.count;
    if ((n!=4 && n!=5) || bar.items.count!=n || (tabs.selectedIndex!=0 && tabs.selectedIndex!=n-1) ||
        bar.selectedItem!=bar.items[tabs.selectedIndex]) return nil;
    for (NSUInteger i=0;i<n;i++) if (tabs.viewControllers[i].tabBarItem!=bar.items[i]) return nil;
    CGRect r=MCDRect(bar,w);
    if (fabs(CGRectGetMinX(r)-CGRectGetMinX(w.bounds))>2 || fabs(CGRectGetMaxX(r)-CGRectGetMaxX(w.bounds))>2 ||
        fabs(CGRectGetMaxY(r)-CGRectGetMaxY(w.bounds))>2 || CGRectGetHeight(r)<47 || CGRectGetHeight(r)>110) return nil;
    NSMutableArray<UIView *> *visual=[NSMutableArray array],*native=[NSMutableArray array];
    for (UIView *v in bar.subviews) {
        NSString *name=NSStringFromClass(v.class);
        if (mcd_item_class(name.UTF8String)) [visual addObject:v];
        else if ([name isEqualToString:@"UITabBarButton"] && [v isKindOfClass:UIControl.class]) [native addObject:v];
        else if ([name hasSuffix:@".MCDTabItemView"]) return nil;
    }
    if (visual.count!=n || native.count!=n) return nil;
    NSComparator compare=^NSComparisonResult(UIView *a,UIView *b){
        CGFloat x=CGRectGetMinX(MCDRect(a,w)),y=CGRectGetMinX(MCDRect(b,w));
        return x<y?NSOrderedAscending:(x>y?NSOrderedDescending:NSOrderedSame);
    };
    [visual sortUsingComparator:compare]; [native sortUsingComparator:compare];
    MCDTabKind kinds[5]={0};
    for (NSUInteger i=0;i<n;i++) {
        UIView *v=visual[i],*c=native[i];
        CGRect f=MCDRect(v,w),g=MCDRect(c,w);
        kinds[i]=MCDItemLabel(v,w);
        if (!MCDLive(v,w) || !MCDLive(c,w) || !c.userInteractionEnabled || ![(UIControl *)c isEnabled] ||
            v.userInteractionEnabled || !mcd_slot(n,i,CGRectGetWidth(r),CGRectGetMinX(f)-CGRectGetMinX(r),
            CGRectGetMinY(f)-CGRectGetMinY(r),CGRectGetWidth(f),CGRectGetHeight(f)) ||
            fabs(CGRectGetMidX(f)-CGRectGetMidX(g))>3 ||
            CGRectGetWidth(g)<CGRectGetWidth(f)-8 || CGRectGetWidth(g)>CGRectGetWidth(f)+2 ||
            fabs(CGRectGetHeight(g)-CGRectGetHeight(f))>4 || !CGRectContainsRect(CGRectInset(f,-3,-3),g)) return nil;
        UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(g),CGRectGetMidY(g)) withEvent:nil];
        if (!MCDInside(hit,c)) return nil;
    }
    return mcd_native_compact_allowed(kinds,n,tabs.selectedIndex,true,true,true)?@[visual,native]:nil;
}
static BOOL MCDHasTap(UIView *v) {
    for (UIGestureRecognizer *g in v.gestureRecognizers)
        if (g.enabled && [g isKindOfClass:UITapGestureRecognizer.class] &&
            ((UITapGestureRecognizer *)g).numberOfTapsRequired==1) return YES;
    return NO;
}
static void MCDPartyCandidates(UIView *v,UIWindow *w, NSMutableArray<UIView *> *party,
                               NSMutableArray<UIView *> *corp,NSUInteger *budget,NSUInteger depth) {
    if (!*budget || depth>32 || !MCDLive(v,w) || MCDSkipText(v)) return;
    --*budget;
    if ([v isKindOfClass:UILabel.class]) {
        NSString *label=MCDTitle(v);
        BOOL isParty=[label isEqualToString:@"派对预定"] || [label isEqualToString:@"派对预订"];
        BOOL isCorp=[label isEqualToString:@"企业团餐"];
        if (isParty || isCorp) {
            UIView *holder=v.superview,*card=holder.superview;
            CGRect c=MCDRect(card,w),h=MCDRect(holder,w);
            if (card && holder && [holder isMemberOfClass:UIView.class] && MCDLive(card,w) &&
                fabs(CGRectGetWidth(c)-77)<8 && fabs(CGRectGetHeight(c)-77)<8 &&
                fabs(CGRectGetWidth(h)-CGRectGetWidth(c))<4 && CGRectGetHeight(h)<CGRectGetHeight(c) &&
                CGRectContainsRect(CGRectInset(c,-2,-2),MCDRect(v,w)) &&
                card.userInteractionEnabled && MCDHasTap(card) && CGRectIntersectsRect(c,w.bounds)) {
                NSMutableArray *out=isParty?party:corp;
                if (![out containsObject:card]) [out addObject:card];
            }
        }
    }
    for (UIView *child in v.subviews) MCDPartyCandidates(child,w,party,corp,budget,depth+1);
}
static BOOL MCDCardStillMatches(UIView *card,UIView *parent,BOOL party) {
    if (!card || !parent || card.superview!=parent) return NO;
    for (UIView *holder in card.subviews) {
        if (![holder isMemberOfClass:UIView.class]) continue;
        for (UIView *label in holder.subviews) if ([label isKindOfClass:UILabel.class]) {
            NSString *name=MCDTitle(label);
            if (party?([name isEqualToString:@"派对预定"]||[name isEqualToString:@"派对预订"]):[name isEqualToString:@"企业团餐"]) return YES;
        }
    }
    return NO;
}
// Match the exact two full-width home cells from the anonymous V11
// inventory and screenshot. The yellow row is accepted only next to a verified
// marketing row. All geometry is relative to its parent, not screen position.
static BOOL MCDNearRect(CGRect actual,CGRect base,double x,double y,double width,double height) {
    return mcd_reference_rect(CGRectGetWidth(base),
        CGRectGetMinX(actual)-CGRectGetMinX(base),CGRectGetMinY(actual)-CGRectGetMinY(base),
        CGRectGetWidth(actual),CGRectGetHeight(actual),x,y,width,height);
}
static UITableViewCell *MCDCell(UIView *v) {
    for (UIView *p=v;p;p=p.superview) if ([p isKindOfClass:UITableViewCell.class]) return (UITableViewCell *)p;
    return nil;
}
// Track the exact table/cell/indexPath for our visibility changes. A
// recycled or reparented view is restored immediately on the next check.
@interface MCDLab13HiddenRecord : NSObject
@property(nonatomic,weak) UITableViewCell *cell;
@property(nonatomic,weak) UITableView *table;
@property(nonatomic,copy) NSIndexPath *path;
@end
@implementation MCDLab13HiddenRecord
@end
static NSMapTable<UIView *,MCDLab13HiddenRecord *> *MCDHiddenRecords;
static UITableView *MCDTableForCell(UITableViewCell *cell) {
    for(UIView *v=cell.superview;v;v=v.superview) if([v isKindOfClass:UITableView.class]) return (UITableView *)v;
    return nil;
}
static BOOL MCDVisualBound(UIView *v) {
    if(!v)return NO;
    MCDLab13HiddenRecord *record=[MCDHiddenRecords objectForKey:v];
    return record && v.hidden && record.cell && record.table && record.path &&
        MCDCell(v)==record.cell && MCDTableForCell(record.cell)==record.table &&
        [[record.table indexPathForCell:record.cell] isEqual:record.path] && MCDInside(v,record.cell.contentView);
}
static void MCDVisualRestore(UIView *v) {
    if(!v)return;
    MCDLab13HiddenRecord *record=[MCDHiddenRecords objectForKey:v];
    if(record) { if(v.hidden)v.hidden=NO; [MCDHiddenRecords removeObjectForKey:v]; }
}
static BOOL MCDVisualHideAtPath(UIView *v,UITableViewCell *cell,UITableView *table,NSIndexPath *path){
    if(!v||!cell||!table||!path||MCDCell(v)!=cell||MCDTableForCell(cell)!=table||!MCDInside(v,cell.contentView))return NO;
    MCDLab13HiddenRecord *old=[MCDHiddenRecords objectForKey:v];
    if(old&&old.cell==cell&&old.table==table&&[old.path isEqual:path]&&v.hidden)return YES;
    MCDVisualRestore(v);if(v.hidden)return NO;
    if(!MCDHiddenRecords)MCDHiddenRecords=[NSMapTable weakToStrongObjectsMapTable];
    MCDLab13HiddenRecord *record=[MCDLab13HiddenRecord new];record.cell=cell;record.table=table;record.path=path;
    [MCDHiddenRecords setObject:record forKey:v];v.hidden=YES;return YES;
}
static BOOL MCDVisualStillOwned(UIView *v){
    MCDLab13HiddenRecord *r=[MCDHiddenRecords objectForKey:v];
    return r&&r.cell&&r.table&&r.path&&MCDCell(v)==r.cell&&MCDTableForCell(r.cell)==r.table&&MCDInside(v,r.cell.contentView);
}
static BOOL MCDVisualHide(UIView *v) {
    if(!v)return NO;
    if(MCDVisualBound(v))return YES;
    MCDVisualRestore(v);
    UITableViewCell *cell=MCDCell(v); UITableView *table=MCDTableForCell(cell);
    NSIndexPath *path=[table indexPathForCell:cell];
    if(!cell||!table||!path||v.hidden||!MCDInside(v,cell.contentView))return NO;
    if(!MCDHiddenRecords)MCDHiddenRecords=[NSMapTable weakToStrongObjectsMapTable];
    MCDLab13HiddenRecord *record=[MCDLab13HiddenRecord new]; record.cell=cell;record.table=table;record.path=path;
    [MCDHiddenRecords setObject:record forKey:v]; v.hidden=YES;return YES;
}
static BOOL MCDMarketingShape(UIWindow *w,UITableViewCell *cell,UIView *right,UIView *party,UIView *corp) {
    if (!w || !cell || !right || right.superview!=cell.contentView ||
        party.superview!=right || corp.superview!=right ||
        !MCDCardStillMatches(party,right,YES) || !MCDCardStillMatches(corp,right,NO)) return NO;
    CGRect f=MCDRect(cell,w);
    if (!MCDNearRect(f,f,0,0,440,160) || !MCDNearRect(MCDRect(right,w),f,258,48,164,112)) return NO;
    NSUInteger left=0,header=0,badge=0;
    for (UIView *v in cell.contentView.subviews) {
        CGRect g=MCDRect(v,w);
        if (v!=right && MCDNearRect(g,f,18,48,229,112)) ++left;
        if ([v isKindOfClass:UIImageView.class] && MCDNearRect(g,f,21,17,229,18)) ++header;
        if ([v isKindOfClass:UIImageView.class] && MCDNearRect(g,f,293,1,129,53) && MCDHasTap(v)) ++badge;
    }
    return left==1 && header==1 && badge==1;
}
static NSUInteger MCDYellowButtonCount(UIView *v,UIWindow *w,CGRect row,NSUInteger depth) {
    if (!v || depth>7 || MCDSkipText(v)) return 0;
    NSUInteger n=0;
    if ([v isKindOfClass:UIButton.class] && MCDNearRect(MCDRect(v,w),row,15,15,410,386) && MCDHasTap(v)) n++;
    for (UIView *child in v.subviews) n+=MCDYellowButtonCount(child,w,row,depth+1);
    return n;
}
static BOOL MCDYellowShape(UIWindow *w,UITableViewCell *cell,UITableViewCell *marketing) {
    if (!w || !cell || !marketing || cell==marketing || cell.superview!=marketing.superview) return NO;
    CGRect f=MCDRect(cell,w),m=MCDRect(marketing,w);
    if (!MCDNearRect(f,m,0,159,440,401)) return NO;
    NSUInteger body=0;
    for (UIView *v in cell.contentView.subviews) if (MCDNearRect(MCDRect(v,w),f,15,15,410,386)) ++body;
    return body==1 && MCDYellowButtonCount(cell.contentView,w,f,0)==1;
}
static NSArray<NSString *> *MCDShortcutLabels(void) { return @[@"甜品站",@"麦咖啡",@"麦麦日历",@"亲子乐园",@"车道取餐"]; }
static void MCDShortcutLabelsIn(UIView *v,NSMutableSet<NSString *> *labels,NSUInteger depth,NSUInteger *budget) {
    if (!v || depth>8 || !*budget || MCDSkipText(v)) return;
    --*budget;
    if ([v isKindOfClass:UILabel.class] && [MCDShortcutLabels() containsObject:MCDTitle(v)]) {
        for (UIView *sibling in v.superview.subviews)
            if ([sibling isKindOfClass:UIButton.class] && MCDHasTap(sibling)) { [labels addObject:MCDTitle(v)]; break; }
    }
    for (UIView *child in v.subviews) MCDShortcutLabelsIn(child,labels,depth+1,budget);
}
static BOOL MCDShortcutShape(UIWindow *w,UITableViewCell *cell) {
    if (!w || !cell) return NO;
    CGRect f=MCDRect(cell,w); if (!MCDNearRect(f,f,0,0,440,91)) return NO;
    NSMutableSet *labels=[NSMutableSet set]; NSUInteger budget=300;
    MCDShortcutLabelsIn(cell.contentView,labels,0,&budget);
    return budget && labels.count==5;
}
static void MCDShortcutCells(UIView *v,UIWindow *w,NSMutableArray<UITableViewCell *> *matches,NSUInteger depth,NSUInteger *budget) {
    if (!v || depth>24 || !*budget || !MCDLive(v,w) || MCDSkipText(v)) return;
    --*budget;
    if ([v isKindOfClass:UITableViewCell.class] && MCDShortcutShape(w,(UITableViewCell *)v)) {
        [matches addObject:(UITableViewCell *)v]; return;
    }
    for (UIView *child in v.subviews) MCDShortcutCells(child,w,matches,depth+1,budget);
}
static void MCDRestoreShortcuts(void) {
    if (MCDShortcutsApplied) MCDVisualRestore(MCDShortcutsContent);
    MCDShortcutsApplied=NO; MCDShortcutsCell=nil; MCDShortcutsContent=nil;
}
static void MCDApplyShortcuts(UIWindow *w,UIViewController *top) {
    if (!MCDShortcutsEnabled || MCDTabs(top).selectedIndex!=0) { MCDRestoreShortcuts(); return; }
    if (MCDShortcutsApplied) {
        if (MCDShortcutsCell.contentView==MCDShortcutsContent && MCDInside(MCDShortcutsCell,top.viewIfLoaded) &&
            MCDShortcutShape(w,MCDShortcutsCell) && MCDVisualBound(MCDShortcutsContent)) return;
        MCDRestoreShortcuts();
    }
    if(!MCDHomeState(w,top,NO))return;
    NSMutableArray *matches=[NSMutableArray array]; NSUInteger budget=6000;
    MCDShortcutCells(top.viewIfLoaded,w,matches,0,&budget);
    if (budget && matches.count==1 && !((UITableViewCell *)matches[0]).contentView.hidden) {
        MCDShortcutsCell=matches[0]; MCDShortcutsContent=MCDShortcutsCell.contentView;
        MCDShortcutsApplied=MCDVisualHide(MCDShortcutsContent);
    }
}
static void MCDRestoreHomeTableObservation(void);
static void MCDRestoreHome(void) {
    MCDRestoreHomeTableObservation();MCDRestoreShortcuts();
    // Restore only our own changed cell content objects, not unrelated cells.
    if (MCDMarketingApplied) MCDVisualRestore(MCDMarketingContent);
    if (MCDYellowApplied) MCDVisualRestore(MCDYellowContent);
    MCDMarketingApplied=NO; MCDYellowApplied=NO;
    MCDMarketingCell=nil; MCDYellowCell=nil; MCDMarketingContent=nil; MCDYellowContent=nil;
    MCDPartyCard=nil; MCDCorpCard=nil; MCDCardParent=nil;
}
static void MCDApplyHome(UIWindow *w,UIViewController *top) {
    if (!MCDMarketingEnabled && !MCDYellowEnabled && !MCDMarketingApplied && !MCDYellowApplied) return;
    BOOL home=MCDTabs(top).selectedIndex==0;
    if (!home) { MCDRestoreHome(); return; }
    if(MCDMarketingApplied && !MCDVisualBound(MCDMarketingContent)) { MCDVisualRestore(MCDMarketingContent); MCDMarketingApplied=NO; }
    if(MCDYellowApplied && !MCDVisualBound(MCDYellowContent)) { MCDVisualRestore(MCDYellowContent); MCDYellowApplied=NO; }
    BOOL anchor=MCDMarketingCell && MCDInside(MCDMarketingCell,top.viewIfLoaded) &&
        MCDMarketingCell.contentView==MCDMarketingContent &&
        MCDMarketingShape(w,MCDMarketingCell,MCDCardParent,MCDPartyCard,MCDCorpCard);
    if (!anchor) {
        // Restore only the two marketing/restaurant cells on anchor changes.
        if (MCDMarketingApplied) MCDVisualRestore(MCDMarketingContent);
        if (MCDYellowApplied) MCDVisualRestore(MCDYellowContent);
        MCDMarketingApplied=NO; MCDYellowApplied=NO;
        MCDMarketingCell=nil; MCDYellowCell=nil; MCDMarketingContent=nil; MCDYellowContent=nil;
        MCDPartyCard=nil; MCDCorpCard=nil; MCDCardParent=nil;
        if(!MCDHomeState(w,top,NO))return;
        NSMutableArray *party=[NSMutableArray array],*corp=[NSMutableArray array];
        NSUInteger budget=6000; MCDPartyCandidates(top.viewIfLoaded,w,party,corp,&budget,0);
        if (budget && party.count==1 && corp.count==1 && party[0]!=corp[0] &&
            ((UIView *)party[0]).superview==((UIView *)corp[0]).superview) {
            UIView *right=((UIView *)party[0]).superview; UITableViewCell *cell=MCDCell(right);
            if (MCDMarketingShape(w,cell,right,party[0],corp[0])) {
                MCDMarketingCell=cell; MCDMarketingContent=cell.contentView;
                MCDPartyCard=party[0]; MCDCorpCard=corp[0]; MCDCardParent=right;
            }
        }
    }
    if (!MCDMarketingCell) { MCDLastFinding=@"等待首页整块营销区域匹配"; return; }
    if (!MCDMarketingEnabled && MCDMarketingApplied) { MCDVisualRestore(MCDMarketingContent); MCDMarketingApplied=NO; }
    if (MCDMarketingEnabled && !MCDMarketingApplied && !MCDMarketingContent.hidden) {
        MCDMarketingApplied=MCDVisualHide(MCDMarketingContent);
    }
    if (MCDYellowApplied && !MCDYellowShape(w,MCDYellowCell,MCDMarketingCell)) {
        MCDVisualRestore(MCDYellowContent);
        MCDYellowApplied=NO; MCDYellowCell=nil; MCDYellowContent=nil;
    }
    if (!MCDYellowEnabled && MCDYellowApplied) { MCDVisualRestore(MCDYellowContent); MCDYellowApplied=NO; }
    if (MCDYellowEnabled && !MCDYellowApplied) {
        NSMutableArray<UITableViewCell *> *matches=[NSMutableArray array];
        for (UIView *candidate in MCDMarketingCell.superview.subviews) {
            if ([candidate isKindOfClass:UITableViewCell.class] && MCDLive(candidate,w) &&
                MCDYellowShape(w,(UITableViewCell *)candidate,MCDMarketingCell)) [matches addObject:(UITableViewCell *)candidate];
        }
        if (matches.count==1 && !matches[0].contentView.hidden) {
            MCDYellowCell=matches[0]; MCDYellowContent=MCDYellowCell.contentView;
            MCDYellowApplied=MCDVisualHide(MCDYellowContent);
        }
    }
    MCDLastFinding=[NSString stringWithFormat:@"整块营销区：%@；黄色点餐条：%@",
        MCDMarketingApplied?@"已隐藏":(MCDMarketingEnabled?@"等待匹配":@"关闭"),
        MCDYellowApplied?@"已隐藏":(MCDYellowEnabled?@"等待匹配":@"关闭")];
}
// Fixed public UI labels supplied by the owner; no arbitrary user/account text.
static NSArray<NSString *> *MCDMyLabels(void) {
    return @[@"我的徽章",@"我的奖品",@"麦当劳钱包",@"我的订单",@"我的收藏",
        @"发票管理",@"我的地址",@"车辆管理",@"小组件",@"学生专属",@"宝贝管理",@"送卡券",@"兑换券",
        @"投诉与建议",@"经营证照公示",@"条款与规则",@"设置"];
}
static NSMutableIndexSet *MCDMyEnabled;
static NSMapTable<UIView *,NSNumber *> *MCDMyHidden;
static void MCDStopMyCollapse(void);
static void MCDRestoreBadgePreview(void);
static void MCDRestoreMyPair(void);
static UIView *MCDMyBottomFill;
static __weak UITableView *MCDMyBottomFillTable;
static void MCDRestoreMyBottomFill(void){
    [MCDMyBottomFill removeFromSuperview];MCDMyBottomFill=nil;MCDMyBottomFillTable=nil;
}
static CGRect MCDMyBottomFillRect(UITableView *table){
    // Geometry only. No row counts, data source callbacks, or layout calls.
    CGRect bounds=table.bounds;CGFloat end=table.contentSize.height,visibleBottom=CGRectGetMaxY(bounds);
    if(!isfinite(end)||!isfinite(visibleBottom)||end<=0||visibleBottom<=end+1)return CGRectZero;
    if(table.tableFooterView&&CGRectGetHeight(table.tableFooterView.frame)>1)
        end=MAX(end,CGRectGetMaxY(table.tableFooterView.frame));
    if(visibleBottom<=end+1)return CGRectZero;
    return CGRectMake(CGRectGetMinX(bounds),end,CGRectGetWidth(bounds),visibleBottom-end);
}
static void MCDRefreshMyBottomFillGeometry(UITableView *table){
    // Called after the scoped original layoutSubviews returns, including
    // app-switcher layout. No new/remove subviews or UITableView updates here.
    if(!table||table!=MCDMyBottomFillTable||MCDMyBottomFill.superview!=table)return;
    CGRect f=MCDMyBottomFillRect(table);
    BOOL hide=CGRectIsEmpty(f);
    if(MCDMyBottomFill.hidden!=hide)MCDMyBottomFill.hidden=hide;
    if(!hide&&!CGRectEqualToRect(MCDMyBottomFill.frame,f))MCDMyBottomFill.frame=f;
}
static void MCDApplyMyBottomFill(UITableView *table){
    if(!table||!table.window||!table.visibleCells.count){MCDRestoreMyBottomFill();return;}
    CGRect f=MCDMyBottomFillRect(table);
    if(CGRectIsEmpty(f)){
        if(MCDMyBottomFillTable==table)MCDRefreshMyBottomFillGeometry(table);
        else MCDRestoreMyBottomFill();
        return;
    }
    if(MCDMyBottomFillTable!=table||MCDMyBottomFill.superview!=table){
        MCDRestoreMyBottomFill();MCDMyBottomFill=[UIView new];
        MCDMyBottomFill.backgroundColor=UIColor.whiteColor;
        MCDMyBottomFill.userInteractionEnabled=NO;MCDMyBottomFill.accessibilityElementsHidden=YES;
        if(table.backgroundView.superview==table)[table insertSubview:MCDMyBottomFill aboveSubview:table.backgroundView];
        else [table insertSubview:MCDMyBottomFill atIndex:0];
        MCDMyBottomFillTable=table;
    }
    MCDRefreshMyBottomFillGeometry(table);
}
static void MCDRestoreMy(void) {
    MCDStopMyCollapse(); MCDRestoreBadgePreview(); MCDRestoreMyPair();MCDRestoreMyBottomFill();
    for (UIView *v in MCDMyHidden.keyEnumerator.allObjects) MCDVisualRestore(v);
    [MCDMyHidden removeAllObjects];
}
static void MCDMyTables(UIView *v,UIWindow *w,NSMutableArray<UITableView *> *out,NSUInteger depth,NSUInteger *budget) {
    if (!v || depth>20 || !*budget || !MCDLive(v,w) || MCDSkipText(v)) return;
    --*budget;
    if ([v isKindOfClass:UITableView.class]) { [out addObject:(UITableView *)v]; return; }
    for (UIView *child in v.subviews) MCDMyTables(child,w,out,depth+1,budget);
}
static NSUInteger MCDMyKnownLabel(NSString *name) {
    return name.length<=16?[MCDMyLabels() indexOfObject:name]:NSNotFound;
}
static NSUInteger MCDMyListKind(UIWindow *w,UITableViewCell *cell) {
    CGRect row=MCDRect(cell,w);
    if (!MCDNearRect(row,row,0,0,440,57)) return NSNotFound;
    NSUInteger kind=NSNotFound,arrow=0,back=0;
    for (UIView *v in cell.contentView.subviews) {
        CGRect f=MCDRect(v,w);
        if ([v isKindOfClass:UILabel.class]) {
            NSUInteger candidate=MCDMyKnownLabel(MCDTitle(v));
            if (candidate>=5 && candidate< MCDMyLabels().count && fabs(CGRectGetMinX(f)-CGRectGetMinX(row)-30)<5 &&
                fabs(CGRectGetMinY(f)-CGRectGetMinY(row)-15)<5 && fabs(CGRectGetHeight(f)-24)<5) {
                if(kind!=NSNotFound)return NSNotFound; kind=candidate;
            }
        } else if ([v isKindOfClass:UIImageView.class] && MCDNearRect(f,row,394,15,16,16)) ++arrow;
        else if ([v isMemberOfClass:UIView.class] && MCDNearRect(f,row,15,0,410,57)) ++back;
    }
    return arrow==1 && back==1?kind:NSNotFound;
}
static void MCDCouponLabels(UIView *v,NSMutableSet<NSString *> *labels,NSUInteger depth,NSUInteger *budget) {
    if(!v||depth>5||!*budget||MCDSkipText(v))return;--*budget;
    if([v isKindOfClass:UILabel.class]){NSString *label=MCDTitle(v);if([@[@"今日可用",@"明天",@"后天"] containsObject:label])[labels addObject:label];}
    for(UIView *child in v.subviews)MCDCouponLabels(child,labels,depth+1,budget);
}
static BOOL MCDCouponHasLabels(UITableViewCell *cell) {
    if(!cell)return NO;
    NSMutableSet *labels=[NSMutableSet set];NSUInteger budget=150;
    MCDCouponLabels(cell.contentView,labels,0,&budget);return budget&&labels.count==3;
}
static BOOL MCDMyCouponShape(UIWindow *w,UITableViewCell *cell) {
    if(!w||!cell||!MCDCouponHasLabels(cell))return NO;
    CGRect row=MCDRect(cell,w);if(!MCDNearRect(row,row,0,0,440,140))return NO;
    NSUInteger carousel=0,more=0,tabs=0;
    for(UIView *v in cell.contentView.subviews){
        CGRect f=MCDRect(v,w);
        if([v isKindOfClass:UICollectionView.class]&&MCDNearRect(f,row,0,60,440,80))++carousel;
        else if([v isKindOfClass:UIButton.class]&&MCDHasTap(v)&&MCDNearRect(f,row,381,12,59,45))++more;
        else if(MCDNearRect(f,row,10,12,381,53))++tabs;
    }
    return carousel==1&&more==1&&tabs==1;
}
static void MCDMyAdd(NSMutableDictionary<NSNumber *,UIView *> *targets,NSMutableSet<NSNumber *> *ambiguous,NSUInteger kind,UIView *v) {
    if (!v || kind>17) return;
    NSNumber *key=@(kind);
    if (targets[key] && targets[key]!=v) { [ambiguous addObject:key]; [targets removeObjectForKey:key]; }
    else if (![ambiguous containsObject:key]) targets[key]=v;
}
static void MCDMyCards(UIWindow *w,UITableViewCell *cell,NSMutableDictionary<NSNumber *,UIView *> *targets,NSMutableSet<NSNumber *> *ambiguous) {
    CGRect row=MCDRect(cell,w);
    if (MCDNearRect(row,row,0,0,440,72)) {
        for (UIView *container in cell.contentView.subviews) {
            if (!MCDNearRect(MCDRect(container,w),row,15,0,410,72)) continue;
            NSMutableArray<UIView *> *pair=[NSMutableArray array]; NSUInteger kinds[2]={NSNotFound,NSNotFound};
            for (UIView *card in container.subviews) {
                CGRect f=MCDRect(card,w);
                NSUInteger index=MCDNearRect(f,row,15,0,205,72)?0:(MCDNearRect(f,row,220,0,205,72)?1:NSNotFound);
                if (index==NSNotFound || !MCDHasTap(card)) continue;
                for (UIView *v in card.subviews) if ([v isKindOfClass:UILabel.class] && [MCDTitle(v) isEqualToString:MCDMyLabels()[3+index]]) {
                    if(kinds[index]!=NSNotFound) return;
                    kinds[index]=3+index; [pair addObject:card];
                }
            }
            if (pair.count==2 && kinds[0]==3 && kinds[1]==4)
                for (UIView *card in pair) {
                    NSUInteger i=MCDNearRect(MCDRect(card,w),row,15,0,205,72)?3:4;
                    MCDMyAdd(targets,ambiguous,i,card);
                }
        }
    } else if (MCDNearRect(row,row,0,0,440,195)) {
        UIView *cards[3]={nil,nil,nil};
        for (UIView *card in cell.contentView.subviews) {
            CGRect f=MCDRect(card,w); NSUInteger k=NSNotFound;
            for (NSUInteger i=0;i<3;i++) if (MCDNearRect(f,row,(double[]){18,156,295}[i],44,128,147)) k=i;
            if(k==NSNotFound || !MCDHasTap(card))continue;
            NSUInteger backgrounds=0,icons=0;BOOL label=NO;
            for(UIView *v in card.subviews) {
                if([v isKindOfClass:UILabel.class]&&[MCDTitle(v) isEqualToString:MCDMyLabels()[k]]) label=YES;
                if([v isKindOfClass:UIImageView.class]){
                    CGRect q=MCDRect(v,w);
                    if(fabs(CGRectGetWidth(q)-128)<5 && fabs(CGRectGetHeight(q)-147)<5)++backgrounds;
                    if(fabs(CGRectGetWidth(q)-76)<5 && fabs(CGRectGetHeight(q)-76)<5)++icons;
                }
            }
            if(label && backgrounds==1 && icons==1) { if(cards[k])return; cards[k]=card; }
        }
        if(cards[0]&&cards[1]&&cards[2]) for(NSUInteger i=0;i<3;i++) MCDMyAdd(targets,ambiguous,i,cards[i]);
    }
}
static NSString *MCDMyLayoutFinding=@"列表收起等待匹配";
static NSUInteger MCDMyRawListKind(UITableViewCell *cell) {
    NSUInteger kind=NSNotFound;
    for(UIView *v in cell.contentView.subviews) if([v isKindOfClass:UILabel.class]){
        NSUInteger k=MCDMyKnownLabel(MCDTitle(v));
        if(k>=5&&k<MCDMyLabels().count){if(kind!=NSNotFound)return NSNotFound;kind=k;}
    }
    return kind;
}
// Only used for paths already identified by the full coupon geometry:
// a collapsed row no longer has its original 140pt height.
static BOOL MCDMyRawMatches(UITableViewCell *cell,NSUInteger expected) {
    if(expected!=17)return MCDMyRawListKind(cell)==expected;
    if(!MCDCouponHasLabels(cell))return NO;
    NSUInteger carousel=0,more=0;
    for(UIView *v in cell.contentView.subviews){
        if([v isKindOfClass:UICollectionView.class])carousel++;
        else if([v isKindOfClass:UIButton.class]&&MCDHasTap(v))more++;
    }
    return carousel==1&&more==1;
}
static NSArray<NSNumber *> *MCDTableSignature(UITableView *table) {
    if(!table || table.numberOfSections>40)return nil;
    NSMutableArray *counts=[NSMutableArray array];
    for(NSInteger section=0;section<table.numberOfSections;section++)
        [counts addObject:@([table numberOfRowsInSection:section])];
    return counts;
}
static Class MCDScopedTableClass;
static void MCDMarkEndpointDirty(UIViewController *root);
static void MCDPreDisplayMyCell(UIWindow *w,UITableView *table,UITableViewCell *cell,NSIndexPath *path);
@interface MCDLab14MyDelegate : NSObject <UITableViewDelegate>
@property(nonatomic,strong) id<UITableViewDelegate> original;
@property(nonatomic,weak) id<UITableViewDataSource> source;
@property(nonatomic,weak) UITableView *table;
@property(nonatomic) Class originalTableClass;
@property(nonatomic,weak) UITabBarController *tabs;
@property(nonatomic,weak) UIViewController *mineRoot;
@property(nonatomic,weak) UIViewController *mineContainer;
@property(nonatomic,copy) NSDictionary<NSIndexPath *,NSNumber *> *mapping;
@property(nonatomic,copy) NSArray<NSNumber *> *signature;
@property(nonatomic,copy) NSSet<NSIndexPath *> *hiddenPaths;
@property(nonatomic) BOOL invalid;
- (BOOL)validIdentity:(UITableView *)table;
- (BOOL)validForGeometryCallbacks:(UITableView *)table;
- (BOOL)validForCallbacks:(UITableView *)table;
- (BOOL)validFor:(UITableView *)table;
@end
@implementation MCDLab14MyDelegate
- (BOOL)respondsToSelector:(SEL)selector { return [super respondsToSelector:selector] || [self.original respondsToSelector:selector]; }
- (id)forwardingTargetForSelector:(SEL)selector { return [self.original respondsToSelector:selector]?self.original:[super forwardingTargetForSelector:selector]; }
// UIKit calls these delegate methods while building its internal row data.
// Never query table.numberOfSections/numberOfRows here: the crash log showed
// that doing so re-enters estimatedHeightForRow and exhausts the stack.
- (BOOL)validIdentity:(UITableView *)table {
    // Read-only known heights stay stable during a system snapshot. The
    // foreground mutation/selection checks are separate and remain active-only.
    UITabBarController *tabs=self.tabs;
    UIViewController *last=tabs.viewControllers.lastObject;
    UIViewController *root=[last isKindOfClass:UINavigationController.class]?((UINavigationController *)last).viewControllers.firstObject:last;
    return self.original && self.source && table==self.table && object_getClass(table)==MCDScopedTableClass && table.delegate==self &&
        table.dataSource==self.source && self.mineRoot&&self.mineContainer&&last==self.mineContainer&&root==self.mineRoot&&
        MCDInside(table,root.viewIfLoaded)&&mcd_entry_context_allowed(tabs.viewControllers.count,tabs.selectedIndex);
}
- (BOOL)validForGeometryCallbacks:(UITableView *)table {
    return !self.invalid&&[self validIdentity:table];
}
- (BOOL)validForCallbacks:(UITableView *)table {
    return UIApplication.sharedApplication.applicationState==UIApplicationStateActive && [self validForGeometryCallbacks:table]&&self.tabs.selectedIndex==self.tabs.viewControllers.count-1;
}
// This full validation is only for the external foreground refresh, never
// called by row-height/estimated-height/selection delegate callbacks.
- (BOOL)validFor:(UITableView *)table {
    return [self validForCallbacks:table]&&[MCDTableSignature(table) isEqualToArray:self.signature];
}
- (CGFloat)tableView:(UITableView *)table heightForRowAtIndexPath:(NSIndexPath *)path {
    if([self validForGeometryCallbacks:table] && [self.hiddenPaths containsObject:path]&&self.mapping[path]&&[MCDMyEnabled containsIndex:[self.mapping[path] unsignedIntegerValue]])return 0.01;
    return [self.original respondsToSelector:_cmd]?[self.original tableView:table heightForRowAtIndexPath:path]:table.rowHeight;
}
- (CGFloat)tableView:(UITableView *)table estimatedHeightForRowAtIndexPath:(NSIndexPath *)path {
    if([self validForGeometryCallbacks:table] && [self.hiddenPaths containsObject:path]&&self.mapping[path]&&[MCDMyEnabled containsIndex:[self.mapping[path] unsignedIntegerValue]])return 0.01;
    if([self.original respondsToSelector:_cmd])return [self.original tableView:table estimatedHeightForRowAtIndexPath:path];
    return table.estimatedRowHeight;
}
- (NSIndexPath *)tableView:(UITableView *)table willSelectRowAtIndexPath:(NSIndexPath *)path {
    if([self validForCallbacks:table] && [self.hiddenPaths containsObject:path])return nil;
    return [self.original respondsToSelector:_cmd]?[self.original tableView:table willSelectRowAtIndexPath:path]:path;
}
- (void)tableView:(UITableView *)table willDisplayCell:(UITableViewCell *)cell forRowAtIndexPath:(NSIndexPath *)path {
    // Let the original app finish configuring the cell first. This is a
    // visual-only callback: use the supplied path, never query row counts,
    // begin/end updates, or call the external refresh/height machinery.
    if([self.original respondsToSelector:_cmd])[self.original tableView:table willDisplayCell:cell forRowAtIndexPath:path];
    NSNumber *expected=self.mapping[path];
    if(expected && !MCDMyRawMatches(cell,expected.unsignedIntegerValue))self.invalid=YES;
    if(table==self.table&&table.delegate==self&&table.dataSource==self.source&&
       self.mineRoot&&self.mineContainer==self.tabs.viewControllers.lastObject&&
       self.tabs.selectedIndex==self.tabs.viewControllers.count-1&&MCDInside(table,self.mineRoot.viewIfLoaded))
        MCDPreDisplayMyCell(table.window,table,cell,path);
}
@end
static MCDLab14MyDelegate *MCDMyDelegate;
static BOOL MCDUpdatingHeights=NO;
static NSUInteger MCDDirtyEvents=0,MCDDirtyPasses=0,MCDReloadEvents=0;
#include "MCDMyCompact.inc"
#include "MCDBadge.inc"
#include "MCDMyPair.inc"
static void MCDSavePreferences(void);
static UITabBarController *MCDEntryContext(UIWindow *w,UIViewController *top);
#include "MCDSkin.inc"
static BOOL MCDMyVisualEligible(UITableView *table,NSUInteger kind,UIView *v) {
    if(![MCDMyEnabled containsIndex:kind])return NO;
    if(kind<5)return YES;
    if(!MCDMyDelegate||![MCDMyDelegate validForCallbacks:table])return NO;
    UITableViewCell *cell=MCDCell(v);NSIndexPath *path=cell?[table indexPathForCell:cell]:nil;
    return path&&[MCDMyDelegate.hiddenPaths containsObject:path]&&
        [MCDMyDelegate.mapping[path] unsignedIntegerValue]==kind&&
        MCDMyRawMatches(cell,kind)&&CGRectGetHeight(cell.bounds)<=2.0;
}
// Early only: hide cards with the full exact visual shape and rows that
// already have a validated collapse mapping. No structural changes, no
// badge preview reparenting, no order/favourites transform or height updates.
static void MCDPreDisplayMyCell(UIWindow *w,UITableView *table,UITableViewCell *cell,NSIndexPath *path){
    if(!w||!table||!cell||!path||!MCDMyEnabled.count||MCDArmed||MCDKeyboard||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    if(MCDPairExpanded&&MCDPairCell==cell){
        // Preserve a still-matched V24 wide card; undo owned transforms if
        // UIKit recycled this very cell for a different row/content.
        if([MCDPairPath isEqual:path]&&MCDPairHasName(MCDPairExpanded,MCDPairExpandedKind)&&
           MCDPairHasName(MCDPairHidden,MCDPairExpandedKind==3?4:3))return;
        MCDRestoreMyPair();
    }
    if(!MCDMyHidden)MCDMyHidden=[NSMapTable weakToStrongObjectsMapTable];
    NSMutableDictionary<NSNumber *,UIView *> *targets=[NSMutableDictionary dictionary];
    NSMutableSet<NSNumber *> *ambiguous=[NSMutableSet set];
    NSNumber *expected=MCDMyDelegate.mapping[path];
    if(MCDMyDelegate&&[MCDMyDelegate validForCallbacks:table]&&expected&&
       [MCDMyDelegate.hiddenPaths containsObject:path]&&MCDMyRawMatches(cell,expected.unsignedIntegerValue)&&CGRectGetHeight(cell.bounds)<=2.0)
        targets[expected]=cell.contentView;
    else if(CGRectGetHeight(cell.bounds)>2.0){
        // A full-height native list row remains visible/clickable until
        // the external revalidation can collapse it. Never create an
        // invisible active row while the proxy's mapping is invalid.
        NSUInteger kind=([MCDMyDelegate validIdentity:table]&&
            MCDMyDelegate.tabs.selectedIndex==MCDMyDelegate.tabs.viewControllers.count-1)?
            (MCDMyCouponShape(w,cell)?17:MCDMyListKind(w,cell)):NSNotFound;
        if(kind!=NSNotFound){
            if([MCDMyEnabled containsIndex:kind])MCDMarkEndpointDirty(MCDMyDelegate.mineRoot);
        }else MCDMyCards(w,cell,targets,ambiguous);
    }
    // Restore only records owned by this reused cell whose current
    // verified path/identity/setting has changed. No data-source query.
    for(UIView *v in MCDMyHidden.keyEnumerator.allObjects){
        MCDLab13HiddenRecord *record=[MCDHiddenRecords objectForKey:v];NSNumber *kind=[MCDMyHidden objectForKey:v];
        if(record.cell!=cell&&MCDCell(v)!=cell)continue;
        if(!kind||![MCDMyEnabled containsIndex:kind.unsignedIntegerValue]||
           ![record.path isEqual:path]||record.table!=table||targets[kind]!=v){
            MCDVisualRestore(v);[MCDMyHidden removeObjectForKey:v];
        }
    }
    [targets enumerateKeysAndObjectsUsingBlock:^(NSNumber *kind,UIView *v,__unused BOOL *stop){
        if([MCDMyEnabled containsIndex:kind.unsignedIntegerValue]&&MCDVisualHideAtPath(v,cell,table,path))
            [MCDMyHidden setObject:kind forKey:v];
    }];
}
static void MCDApplyMy(UIWindow *w,UIViewController *top) {
    if (!MCDMyEnabled.count || !MCDIsMine(top)) { MCDRestoreMy(); return; }
    NSMutableArray<UITableView *> *tables=[NSMutableArray array]; NSUInteger budget=3000;
    MCDMyTables(top.viewIfLoaded,w,tables,0,&budget);
    if (!budget || tables.count!=1) {
        if(!MCDMyDelegate||!MCDInside(MCDMyDelegate.table,top.viewIfLoaded)||
           ![MCDMyDelegate validIdentity:MCDMyDelegate.table])MCDRestoreMy();
        return;
    }
    UITableView *table=tables[0];
    if(!table.visibleCells.count&&MCDMyDelegate.table==table&&[MCDMyDelegate validIdentity:table])return;
    [UIView performWithoutAnimation:^{
        // Force only the currently visible layout before each bounded pass.
        // No offscreen data-source calls; never use cached paths as authority.
        for(unsigned pass=0;pass<13;pass++){
            NSUInteger before=MCDMyDelegate.hiddenPaths.count;
            MCDUpdateMyCollapse(w,top,table);
            if(!MCDMyDelegate||MCDMyDelegate.table!=table||MCDMyDelegate.invalid||
               !mcd_compact_progress(before,MCDMyDelegate.hiddenPaths.count,pass)||!MCDCanRelayout(table))break;
            [table layoutIfNeeded];
        }
    }];
    NSMutableDictionary<NSNumber *,UIView *> *targets=[NSMutableDictionary dictionary];
    NSMutableSet<NSNumber *> *ambiguous=[NSMutableSet set];
    for (UITableViewCell *cell in tables[0].visibleCells) {
        NSUInteger kind=MCDMyCouponShape(w,cell)?17:MCDMyListKind(w,cell);
        if(kind==NSNotFound && MCDMyDelegate && [MCDMyDelegate validForCallbacks:tables[0]]) {
            NSIndexPath *path=[tables[0] indexPathForCell:cell];NSNumber *expected=path?MCDMyDelegate.mapping[path]:nil;
            if(expected&&[MCDMyDelegate.hiddenPaths containsObject:path]&&MCDMyRawMatches(cell,expected.unsignedIntegerValue))kind=expected.unsignedIntegerValue;
        }
        if(kind!=NSNotFound) MCDMyAdd(targets,ambiguous,kind,cell.contentView);
        else MCDMyCards(w,cell,targets,ambiguous);
    }
    MCDMyPairCached(w,targets);
    if (!MCDMyHidden) MCDMyHidden=[NSMapTable weakToStrongObjectsMapTable];
    // When a cell is recycled or its switch turned off, undo only our own
    // visibility change. No UITableView model, data source or row count changes.
    for (UIView *v in MCDMyHidden.keyEnumerator.allObjects) {
        NSNumber *kind=[MCDMyHidden objectForKey:v];
        if (targets[kind]!=v || !MCDMyVisualEligible(tables[0],kind.unsignedIntegerValue,v) || !MCDVisualBound(v)) {
            MCDVisualRestore(v); [MCDMyHidden removeObjectForKey:v];
        }
    }
    [targets enumerateKeysAndObjectsUsingBlock:^(NSNumber *kind,UIView *v,__unused BOOL *stop){
        if(MCDMyVisualEligible(tables[0],kind.unsignedIntegerValue,v) && !v.hidden && ![MCDMyHidden objectForKey:v]) {
            if(MCDVisualHide(v)) [MCDMyHidden setObject:kind forKey:v];
        }
    }];
    MCDApplyMyPair(w,targets); MCDRenderBadgePreview(targets);MCDApplyMyBottomFill(tables[0]);
}
// Optional two-slot experiment, not a replacement navigation controller.
// The exact original native hit controls are moved with their visible icons.
// Original selection model and recognizers remain intact; mismatch rolls back.
static BOOL MCDTwoTabEnabled=NO;
static __weak UITabBar *MCDPreviewBar;
static NSArray<NSArray<UIView *> *> *MCDPreviewRow;
static NSArray<UITabBarItem *> *MCDPreviewItems;
static NSArray<NSValue *> *MCDOriginalFrames;
static NSString *MCDTabFinding=@"未开启";
static CGRect MCDPreviewGlobalFrame,MCDPreviewBounds;
static BOOL MCDRectEqual(CGRect a,CGRect b) {
    return fabs(a.origin.x-b.origin.x)<1 && fabs(a.origin.y-b.origin.y)<1 &&
        fabs(a.size.width-b.size.width)<1 && fabs(a.size.height-b.size.height)<1;
}
static void MCDRestoreTabs(void) {
    if(MCDPreviewRow&&MCDPreviewBar){
        NSArray *all=[MCDPreviewRow.firstObject arrayByAddingObjectsFromArray:MCDPreviewRow.lastObject];
        NSUInteger n=MCDPreviewRow.firstObject.count;
        for(NSUInteger i=0;i<all.count;i++){
            UIView *v=all[i];if(v.superview==MCDPreviewBar&&mcd_middle(n,i%n))v.hidden=NO;
        }
    }
    MCDPreviewRow=nil;MCDPreviewBar=nil;MCDPreviewItems=nil;MCDOriginalFrames=nil;
}
static BOOL MCDPreviewValid(UIWindow *w,UIViewController *top) {
    UITabBarController *tabs=MCDTabs(top);UITabBar *bar=tabs.tabBar;
    if(!MCDPreviewRow||!w||!MCDLive(bar,w)||bar!=MCDPreviewBar||
       !mcd_entry_context_allowed(tabs.viewControllers.count,tabs.selectedIndex)||
       tabs.viewControllers.count!=MCDPreviewRow.firstObject.count||![bar.items isEqualToArray:MCDPreviewItems]||
       bar.items.count!=tabs.viewControllers.count||bar.selectedItem!=bar.items[tabs.selectedIndex])return NO;
    if(!MCDRectEqual(MCDRect(bar,w),MCDPreviewGlobalFrame)||!MCDRectEqual(bar.bounds,MCDPreviewBounds))return NO;
    NSUInteger n=tabs.viewControllers.count;
    for(NSUInteger i=0;i<n;i++)if(tabs.viewControllers[i].tabBarItem!=bar.items[i])return NO;
    NSArray *all=[MCDPreviewRow.firstObject arrayByAddingObjectsFromArray:MCDPreviewRow.lastObject];
    if(all.count!=2*n||MCDOriginalFrames.count!=2*n)return NO;
    for(NSUInteger i=0;i<2*n;i++){
        UIView *v=all[i];NSUInteger slot=i%n;
        if(v.superview!=bar||(mcd_middle(n,slot)?!v.hidden:v.hidden))return NO;
        if(!mcd_middle(n,slot)&&!MCDRectEqual(v.frame,[MCDOriginalFrames[i] CGRectValue]))return NO;
    }
    if(MCDItemLabel(MCDPreviewRow.firstObject[0],w)!=MCD_HOME||MCDItemLabel(MCDPreviewRow.firstObject[n-1],w)!=MCD_MINE)return NO;
    for(NSUInteger side=0;side<2;side++){
        UIView *native=MCDPreviewRow.lastObject[side?n-1:0];
        if(!MCDLive(native,w)||!native.userInteractionEnabled||![(UIControl *)native isEnabled])return NO;
        CGRect f=MCDRect(native,w);
        if(!MCDInside([w hitTest:CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f)) withEvent:nil],native))return NO;
    }
    return YES;
}
static NSArray<NSArray<UIView *> *> *MCDActiveRow(UIWindow *w,UIViewController *top) {
    if(MCDPreviewRow)return MCDPreviewValid(w,top)?MCDPreviewRow:nil;
    return MCDNativeRow(w,top);
}
static BOOL MCDApplyTwoTabs(UIWindow *w,UIViewController *top,NSArray<NSArray<UIView *> *> *row) {
    NSUInteger n=row.firstObject.count;
    if(!MCDTwoTabEnabled||!row||MCDPreviewRow||(n!=4&&n!=5)||row.lastObject.count!=n)return NO;
    UITabBarController *tabs=MCDTabs(top);UITabBar *bar=tabs.tabBar;
    NSArray *all=[row.firstObject arrayByAddingObjectsFromArray:row.lastObject];
    if(CGRectGetWidth(bar.bounds)<=0)return NO;
    NSMutableArray *frames=[NSMutableArray array];
    for(UIView *v in all)[frames addObject:[NSValue valueWithCGRect:v.frame]];
    MCDPreviewRow=row;MCDPreviewBar=bar;MCDPreviewItems=[bar.items copy];
    MCDPreviewGlobalFrame=MCDRect(bar,w);MCDPreviewBounds=bar.bounds;MCDOriginalFrames=frames;
    // Keep endpoint frames unchanged. The independent glass bar handles
    // equal-width layout; native fallback only hides verified middle slots.
    for(NSUInteger i=0;i<all.count;i++)if(mcd_middle(n,i%n))((UIView *)all[i]).hidden=YES;
    if(!MCDPreviewValid(w,top)){
        MCDRestoreTabs();MCDTabFinding=@"原生按钮匹配未通过，保留设置等待布局";return NO;
    }
    MCDTabFinding=[NSString stringWithFormat:@"已隐藏中间%lu项；首尾原槽位保留",(unsigned long)(n-2)];return YES;
}
// V15: settings access is deliberately independent of the experimental row.
static UIButton *MCDRecoveryButton;
static void MCDRemoveRecovery(void) {
    [MCDRecoveryButton removeFromSuperview]; MCDRecoveryButton=nil;
}
static void MCDDetachMine(void) {
    if (MCDMinePress.view) [MCDMinePress.view removeGestureRecognizer:MCDMinePress];
    MCDMinePress=nil; MCDMineControl=nil;
}
static void MCDRefreshBinding(void);
static void MCDRequestStandaloneSettings(void);
static BOOL MCDStandaloneEnabled=NO,MCDStandaloneFailed=NO;
static NSUInteger MCDStandalonePreflightFailures=0;
static NSString *MCDStandaloneFinding=@"未开启";
static void MCDRestoreStandalone(void);
static BOOL MCDStandaloneContext(UIWindow *w,UIViewController *top);
static UIControl *MCDStandaloneMineControl(UIWindow *w,UIViewController *top);
#include "MCDSettings14.inc"
// Only accept the original tab controller on its Home or Mine root page.
// The middle items may be hidden or their geometry temporarily changing.
static UITabBarController *MCDSafeEndpointRoot(UIWindow *w,UIViewController *top){
    if(!w||!top||MCDArmed||MCDKeyboard||MCDSensitiveController(top)||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())return nil;
    UITabBarController *tabs=MCDTabs(top);
    if(!tabs||tabs.viewIfLoaded.window!=w||!mcd_entry_context_allowed(tabs.viewControllers.count,tabs.selectedIndex))return nil;
    UIViewController *selected=tabs.selectedViewController;
    if([selected isKindOfClass:UINavigationController.class]){
        if(((UINavigationController *)selected).viewControllers.firstObject!=top)return nil;
    }else if(selected!=top)return nil;
    return tabs;
}
static UITabBarController *MCDEntryContext(UIWindow *w, UIViewController *top) {
    if(!w || !top || MCDArmed || MCDKeyboard || MCDSensitiveController(top) ||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive ||
       UIAccessibilityIsVoiceOverRunning() || UIAccessibilityIsSwitchControlRunning())return nil;
    if(MCDStandaloneContext(w,top))return MCDTabs(top);
    UITabBarController *tabs=MCDTabs(top); UITabBar *bar=tabs.tabBar;
    NSUInteger n=tabs.viewControllers.count;
    if(!mcd_entry_context_allowed(n,tabs.selectedIndex) || bar.items.count!=n ||
       !MCDLive(bar,w) || ![bar isMemberOfClass:UITabBar.class] || !bar.userInteractionEnabled ||
       bar.selectedItem!=bar.items[tabs.selectedIndex])return nil;
    if(tabs.viewControllers.firstObject.tabBarItem!=bar.items.firstObject ||
       tabs.viewControllers.lastObject.tabBarItem!=bar.items.lastObject)return nil;
    UIViewController *selected=tabs.selectedViewController;
    if([selected isKindOfClass:UINavigationController.class]){
        if(((UINavigationController *)selected).viewControllers.firstObject!=top)return nil;
    }else if(selected!=top)return nil;
    CGRect r=MCDRect(bar,w);
    if(fabs(CGRectGetMinX(r)-CGRectGetMinX(w.bounds))>2 ||
       fabs(CGRectGetMaxX(r)-CGRectGetMaxX(w.bounds))>2 ||
       fabs(CGRectGetMaxY(r)-CGRectGetMaxY(w.bounds))>2 ||
       CGRectGetHeight(r)<47 || CGRectGetHeight(r)>110)return nil;
    return tabs;
}
#include "MCDStandalone.inc"
// Match the unique visible "我的" icon to its actual native hit control.
// No dependency on the middle slots, equal spacing, glass background, or
// MCDPreviewValid. Keep this valid before and after changes to native frames.
static UIControl *MCDIndependentMine(UIWindow *w, UIViewController *top) {
    UIControl *standalone=MCDStandaloneMineControl(w,top);if(standalone)return standalone;
    UITabBarController *entry=MCDEntryContext(w,top)?:MCDSafeEndpointRoot(w,top);
    UITabBar *bar=entry.tabBar;
    NSUInteger n=entry.viewControllers.count;
    if(!bar||bar.items.count!=n||!MCDLive(bar,w)||!bar.userInteractionEnabled||
       !mcd_entry_context_allowed(n,entry.selectedIndex)||bar.selectedItem!=bar.items[entry.selectedIndex]||
       entry.viewControllers.firstObject.tabBarItem!=bar.items.firstObject||
       entry.viewControllers.lastObject.tabBarItem!=bar.items.lastObject)return nil;
    UIView *mine=nil,*home=nil;
    for(UIView *v in bar.subviews){
        if(!mcd_item_class(NSStringFromClass(v.class).UTF8String)||!MCDLive(v,w)||v.userInteractionEnabled)continue;
        MCDTabKind k=MCDItemLabel(v,w);
        if(k==MCD_MINE){if(mine)return nil;mine=v;}
        if(k==MCD_HOME){if(home)return nil;home=v;}
    }
    if(!mine||!home)return nil;
    CGRect f=MCDRect(mine,w),h=MCDRect(home,w),b=MCDRect(bar,w);
    if(!mcd_mine_position(CGRectGetMidX(h)-CGRectGetMinX(b),CGRectGetMidX(f)-CGRectGetMinX(b),CGRectGetWidth(b)) ||
       CGRectIsEmpty(f)||!CGRectContainsRect(CGRectInset(b,-2,-2),f))return nil;
    CGPoint point=CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f));
    UIControl *matched=nil;
    CGFloat rightmost=-CGFLOAT_MAX;
    for(UIView *c in bar.subviews){
        if(![NSStringFromClass(c.class) isEqualToString:@"UITabBarButton"]||![c isKindOfClass:UIControl.class]||
           !MCDLive(c,w))continue;
        CGRect g=MCDRect(c,w);
        if(CGRectIsEmpty(g))continue;
        rightmost=MAX(rightmost,CGRectGetMidX(g));
        if(!c.userInteractionEnabled||![(UIControl *)c isEnabled]||
           !CGRectContainsPoint(g,point)||fabs(CGRectGetMidX(g)-point.x)>5)continue;
        if(matched)return nil;matched=(UIControl *)c;
    }
    if(!matched||fabs(CGRectGetMidX(MCDRect(matched,w))-rightmost)>1 ||
       !MCDInside([w hitTest:point withEvent:nil],matched))return nil;
    return matched;
}
static BOOL MCDMenuPending=NO;
static __weak UIButton *MCDRequestedRecovery;
static void MCDShowMenu(NSUInteger generation,NSUInteger retries) {
    if(generation!=MCDMenuGeneration)return;
    if(MCDArmed || MCDSettings.presentingViewController ||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive){MCDMenuPending=NO;return;}
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDDiagnosticPresenter(w);
    if(!w||w!=MCDRequestedWindow){MCDMenuPending=NO;return;}
    if(!top){
        if(retries){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,250*NSEC_PER_MSEC),dispatch_get_main_queue(),^{MCDShowMenu(generation,retries-1);});return;}
        MCDMenuPending=NO;return;
    }
    UITabBarController *tabs=MCDEntryContext(w,top)?:MCDSafeEndpointRoot(w,top);
    BOOL valid=tabs && ((MCDRequestedRecovery && MCDRequestedRecovery==MCDRecoveryButton &&
                         MCDRequestedRecovery.superview==w && MCDLive(MCDRequestedRecovery,w)) ||
                       (MCDRequestedControl && MCDRequestedControl==MCDIndependentMine(w,top)));
    if(!valid){MCDMenuPending=NO;return;}
    MCDMenuPending=NO; MCDRemoveRecovery();
    MCDLab14Settings *settings=[[MCDLab14Settings alloc] initWithStyle:UITableViewStyleInsetGrouped];
    UINavigationController *nav=[[UINavigationController alloc] initWithRootViewController:settings];
    nav.modalPresentationStyle=UIModalPresentationFormSheet;
    MCDSettings=nav; [top presentViewController:nav animated:YES completion:nil];
}
// Direct SwiftUI gesture callback from the explicitly mapped Mine button.
static void MCDRequestStandaloneSettings(void){
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(MCDMenuPending||!MCDStandaloneContext(w,top)||!MCDStandalonePanel||
       MCDKind(MCDStandaloneTitles.lastObject)!=MCD_MINE)return;
    MCDRequestedWindow=w;MCDRequestedControl=MCDStandalonePanel;MCDRequestedRecovery=nil;
    MCDMenuPending=YES;NSUInteger generation=++MCDMenuGeneration;
    dispatch_async(dispatch_get_main_queue(),^{MCDShowMenu(generation,8);});
}
@interface MCDLab12Entry : NSObject <UIGestureRecognizerDelegate>
- (void)pressed:(UILongPressGestureRecognizer *)g;
- (void)recover:(UIButton *)button;
@end
@implementation MCDLab12Entry
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)g {
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDDiagnosticPresenter(w);
    return !MCDMenuPending && g==MCDMinePress && g.view==MCDMineControl &&
           MCDMineControl && MCDIndependentMine(w,top)==MCDMineControl;
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)g shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer *)other {
    return g==MCDMinePress && other!=MCDMinePress && other.view==MCDMineControl.superview;
}
- (void)pressed:(UILongPressGestureRecognizer *)g {
    if(g!=MCDMinePress||g.state!=UIGestureRecognizerStateEnded)return;
    MCDRequestedWindow=MCDActiveWindow(); MCDRequestedControl=MCDMineControl; MCDRequestedRecovery=nil;
    MCDMenuPending=YES;
    NSUInteger generation=++MCDMenuGeneration;
    dispatch_async(dispatch_get_main_queue(),^{MCDShowMenu(generation,8);});
}
- (void)recover:(UIButton *)button {
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(MCDMenuPending||button!=MCDRecoveryButton||button.superview!=w||!MCDSafeEndpointRoot(w,top))return;
    MCDRequestedWindow=w;MCDRequestedControl=nil;MCDRequestedRecovery=button;MCDMenuPending=YES;
    NSUInteger generation=++MCDMenuGeneration;
    dispatch_async(dispatch_get_main_queue(),^{MCDShowMenu(generation,8);});
}
@end
static MCDLab12Entry *MCDEntryTarget;
static void MCDRefreshRecovery(UIWindow *w,UIViewController *top,UIControl *mine){
    UITabBarController *tabs=MCDSafeEndpointRoot(w,top);
    // An explicit emergency route is present on Mine while the tab
    // experiment is enabled, or any eligible root page without a binding.
    if(!tabs || !mcd_recovery_needed(mine!=nil,tabs.selectedIndex==tabs.viewControllers.count-1,MCDTwoTabEnabled||MCDStandaloneEnabled)){
        MCDRemoveRecovery(); return;
    }
    if(MCDRecoveryButton.superview!=w){
        MCDRemoveRecovery();
        MCDRecoveryButton=[UIButton buttonWithType:UIButtonTypeSystem];
        [MCDRecoveryButton setTitle:@"插件设置" forState:UIControlStateNormal];
        MCDRecoveryButton.accessibilityLabel=@"插件设置恢复入口";
        MCDRecoveryButton.titleLabel.font=[UIFont systemFontOfSize:14 weight:UIFontWeightSemibold];
        MCDRecoveryButton.backgroundColor=UIColor.secondarySystemBackgroundColor;
        MCDRecoveryButton.layer.cornerRadius=12;MCDRecoveryButton.layer.borderWidth=1;
        MCDRecoveryButton.layer.borderColor=UIColor.separatorColor.CGColor;
        [MCDRecoveryButton addTarget:MCDEntryTarget action:@selector(recover:) forControlEvents:UIControlEventTouchUpInside];
        [w addSubview:MCDRecoveryButton];
    }
    CGRect safe=w.safeAreaLayoutGuide.layoutFrame;
    CGFloat bottom=CGRectGetMaxY(safe)-56;
    if(MCDLive(tabs.tabBar,w))bottom=MIN(bottom,CGRectGetMinY(MCDRect(tabs.tabBar,w)));
    if(MCDStandaloneContext(w,top)&&MCDLive(MCDStandalonePanel,w))bottom=MIN(bottom,CGRectGetMinY(MCDRect(MCDStandalonePanel,w)));
    MCDRecoveryButton.frame=CGRectMake(CGRectGetMaxX(safe)-106,bottom-46,96,44);
    [w bringSubviewToFront:MCDRecoveryButton];
}
// V26: only mark known endpoints whose native table/layout changed. Never
// call a structural update from a UIKit callback. One coalesced pass before
// the run loop sleeps, with the previous 350ms timer as recovery only.
enum { MCDDirtyHome=1u,MCDDirtyMine=2u };
static unsigned MCDDirtyMask=0;
static BOOL MCDDirtyFlushing=NO;
static CFRunLoopObserverRef MCDDirtyObserver;
static __weak UITabBarController *MCDRetainedTabRoots;
static __weak UIViewController *MCDRetainedHomeRoot,*MCDRetainedMineRoot,*MCDRetainedHomeContainer,*MCDRetainedMineContainer;
static UIViewController *MCDFirstTabRoot(UIViewController *entry){
    return [entry isKindOfClass:UINavigationController.class]?((UINavigationController *)entry).viewControllers.firstObject:entry;
}
static void MCDClearRetainedRootEffects(void){
    MCDDirtyMask=0;MCDRestoreHome();MCDRestoreMy();
    MCDRetainedTabRoots=nil;MCDRetainedHomeRoot=nil;MCDRetainedMineRoot=nil;MCDRetainedHomeContainer=nil;MCDRetainedMineContainer=nil;
}
static BOOL MCDRetainEndpointRoots(UIWindow *w,UIViewController *top){
    UITabBarController *tabs=MCDSafeEndpointRoot(w,top);
    UIViewController *homeContainer=tabs.viewControllers.firstObject,*mineContainer=tabs.viewControllers.lastObject;
    UIViewController *home=MCDFirstTabRoot(homeContainer),*mine=MCDFirstTabRoot(mineContainer);
    if(!tabs||!home||!mine||home==mine||(top!=home&&top!=mine)){
        MCDClearRetainedRootEffects();return NO;
    }
    if(tabs!=MCDRetainedTabRoots||home!=MCDRetainedHomeRoot||mine!=MCDRetainedMineRoot||
       homeContainer!=MCDRetainedHomeContainer||mineContainer!=MCDRetainedMineContainer){
        MCDClearRetainedRootEffects();
        MCDRetainedTabRoots=tabs;MCDRetainedHomeRoot=home;MCDRetainedMineRoot=mine;MCDRetainedHomeContainer=homeContainer;MCDRetainedMineContainer=mineContainer;
    }
    // If app recycles the actual resources elsewhere, undo only our own
    // changes immediately. Do not keep a stale target across another page.
    if(MCDShortcutsContent&&!MCDInside(MCDShortcutsContent,home.viewIfLoaded))MCDRestoreShortcuts();
    if(MCDMarketingContent&&!MCDInside(MCDMarketingContent,home.viewIfLoaded)){
        if(MCDMarketingApplied)MCDVisualRestore(MCDMarketingContent);
        MCDMarketingApplied=NO;MCDMarketingCell=nil;MCDMarketingContent=nil;
        MCDPartyCard=nil;MCDCorpCard=nil;MCDCardParent=nil;
        // Yellow proof requires the adjacent original marketing cell.
        if(MCDYellowApplied)MCDVisualRestore(MCDYellowContent);
        MCDYellowApplied=NO;MCDYellowCell=nil;MCDYellowContent=nil;
    }else if(MCDYellowContent&&!MCDInside(MCDYellowContent,home.viewIfLoaded)){
        if(MCDYellowApplied)MCDVisualRestore(MCDYellowContent);
        MCDYellowApplied=NO;MCDYellowCell=nil;MCDYellowContent=nil;
    }
    if(MCDMyDelegate && (!MCDMyDelegate.table ||
       MCDMyDelegate.table.delegate!=MCDMyDelegate || MCDMyDelegate.table.dataSource!=MCDMyDelegate.source ||
       !MCDInside(MCDMyDelegate.table,mine.viewIfLoaded)))MCDStopMyCollapse();
    for(UIView *v in MCDMyHidden.keyEnumerator.allObjects){
        BOOL owned=MCDInside(v,mine.viewIfLoaded)&&MCDVisualStillOwned(v);
        if(top==mine)owned=owned&&MCDVisualBound(v);
        if(!owned){MCDVisualRestore(v);[MCDMyHidden removeObjectForKey:v];}
    }
    if(MCDPairExpanded&&!MCDInside(MCDPairExpanded,mine.viewIfLoaded))MCDRestoreMyPair();
    if(MCDBadgePreview&&!MCDInside(MCDBadgePreview,mine.viewIfLoaded))MCDRestoreBadgePreview();
    return YES;
}
// V25: the known root controllers get a narrow post-native-layout hook.
// It runs before the next frame, never replaces the root or touches a
// business page. The timer remains a conservative recovery path. The guard
// forbids recursive layout and all table structural/height changes here.
static BOOL MCDRootLayoutBusy=NO;
static NSMutableSet<NSValue *> *MCDRootLayoutIMPs;
static void MCDMarkEndpointDirty(UIViewController *root){
    if(!NSThread.isMainThread||!root||MCDDirtyFlushing||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    unsigned bit=(root==MCDRetainedHomeRoot&&(MCDShortcutsEnabled||MCDMarketingEnabled||MCDYellowEnabled))?MCDDirtyHome:
       (root==MCDRetainedMineRoot&&MCDMyEnabled.count)?MCDDirtyMine:0;
    if(bit){MCDDirtyMask|=bit;MCDDirtyEvents++;}
}
static void MCDMarkScopedDirty(UITableView *table,BOOL reload){
    if(!NSThread.isMainThread||!table||MCDDirtyFlushing||MCDUpdatingHeights)return;
    if(table==MCDHomeScopedTable&&MCDRetainedHomeRoot&&MCDInside(table,MCDRetainedHomeRoot.viewIfLoaded)){
        // Inside layoutSubviews only read view visibility and ancestry;
        // indexPathForCell and all mapping validation stay in the outer pass.
        BOOL missing=(MCDShortcutsEnabled&&(!MCDShortcutsContent.hidden||!MCDInside(MCDShortcutsContent,table)))||
           (MCDMarketingEnabled&&(!MCDMarketingContent.hidden||!MCDInside(MCDMarketingContent,table)))||
           (MCDYellowEnabled&&(!MCDYellowContent.hidden||!MCDInside(MCDYellowContent,table)));
        if(reload||missing||table.dataSource!=MCDHomeScopedSource||table.delegate!=MCDHomeScopedDelegate){
            if(reload)MCDReloadEvents++;MCDMarkEndpointDirty(MCDRetainedHomeRoot);
        }
    }else if(table==MCDMyDelegate.table&&MCDMyDelegate.mineRoot==MCDRetainedMineRoot&&
       MCDRetainedMineRoot&&MCDInside(table,MCDRetainedMineRoot.viewIfLoaded)){
        if(reload||MCDMyDelegate.invalid||![MCDMyDelegate validIdentity:table]){
            if(reload)MCDReloadEvents++;MCDMarkEndpointDirty(MCDRetainedMineRoot);
        }
    }
}
static void MCDFlushDirtyRoots(void){
    if(!MCDDirtyMask||MCDDirtyFlushing||MCDRootLayoutBusy||MCDUpdatingHeights||
       MCDArmed||MCDKeyboard||MCDMenuPending||MCDSettings.presentingViewController||
       MCDSettings.isBeingPresented||MCDSettings.isBeingDismissed||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())return;
    UITabBarController *retained=MCDRetainedTabRoots;
    if(!retained)return;
    unsigned selected=mcd_dirty_endpoint(retained.viewControllers.count,retained.selectedIndex);
    if(!(selected&MCDDirtyMask))return;
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(!w||!top||MCDBadgeInteractionActive(w)||MCDSafeEndpointRoot(w,top)!=retained)return;
    unsigned bit=top==MCDRetainedHomeRoot?MCDDirtyHome:top==MCDRetainedMineRoot?MCDDirtyMine:0;
    if(bit!=selected)return;
    if(!bit||!(MCDDirtyMask&bit))return;
    // Find the current real table, not the old detached proxy table. A
    // same-table busy transition keeps its event until a subsequent natural
    // run-loop turn. A definite replacement can safely release stale state.
    if(bit==MCDDirtyMine&&MCDMyEnabled.count){
        NSMutableArray<UITableView *> *tables=[NSMutableArray array];NSUInteger budget=3000;
        MCDMyTables(top.viewIfLoaded,w,tables,0,&budget);
        UITableView *old=MCDMyDelegate.table;
        if(!budget||tables.count!=1){
            if(old&&!MCDInside(old,top.viewIfLoaded)){
                MCDDirtyFlushing=YES;@try{MCDStopMyCollapse();}@finally{MCDDirtyFlushing=NO;}
            }
            return;
        }
        UITableView *current=tables.firstObject;
        if(old&&old!=current){
            MCDDirtyFlushing=YES;@try{MCDStopMyCollapse();}@finally{MCDDirtyFlushing=NO;}
        }
        if(!MCDCanRelayout(current))return;
    }
    // Never loop recursively or dispatch a busy retry.
    MCDDirtyMask&=~bit;MCDDirtyFlushing=YES;MCDDirtyPasses++;
    @try{
        if(bit==MCDDirtyHome){
            if(MCDShortcutsEnabled||MCDMarketingEnabled||MCDYellowEnabled){
                MCDApplyHome(w,top);MCDApplyShortcuts(w,top);MCDObserveKnownHomeTable(top);
            }
        }else if(bit==MCDDirtyMine&&MCDMyEnabled.count)MCDApplyMy(w,top);
    }@finally{MCDDirtyFlushing=NO;}
}
static void MCDStartDirtyObserver(void){
    if(MCDDirtyObserver)return;
    MCDDirtyObserver=CFRunLoopObserverCreateWithHandler(kCFAllocatorDefault,kCFRunLoopBeforeWaiting,true,0,
        ^(__unused CFRunLoopObserverRef observer,__unused CFRunLoopActivity activity){MCDFlushDirtyRoots();});
    if(MCDDirtyObserver)CFRunLoopAddObserver(CFRunLoopGetMain(),MCDDirtyObserver,kCFRunLoopCommonModes);
}
static void MCDPreDisplayRoot(UIViewController *root){
    if(!root||MCDArmed||MCDKeyboard||MCDUpdatingHeights||MCDMenuPending||
       MCDSettings.presentingViewController||MCDSettings.isBeingPresented||MCDSettings.isBeingDismissed||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())return;
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(!w||root.viewIfLoaded.window!=w||(top&&top!=root)||
       (root.navigationController&&root.navigationController.topViewController!=root)||
       !MCDSafeEndpointRoot(w,root)||MCDBadgeInteractionActive(w))return;
    if(root==MCDRetainedHomeRoot){
        MCDApplyHome(w,root);MCDApplyShortcuts(w,root);
    }else if(root==MCDRetainedMineRoot&&MCDMyEnabled.count){
        NSMutableArray<UITableView *> *tables=[NSMutableArray array];NSUInteger budget=3000;
        MCDMyTables(root.viewIfLoaded,w,tables,0,&budget);
        if(!budget||tables.count!=1)return;
        UITableView *table=tables.firstObject;
        for(UITableViewCell *cell in table.visibleCells){
            NSIndexPath *path=[table indexPathForCell:cell];
            if(path)MCDPreDisplayMyCell(w,table,cell,path);
        }
    }
}
static void MCDObserveRootLayout(UIViewController *root){
    if(!root)return;Class cls=object_getClass(root);
    const char *image=class_getImageName(cls);
    NSString *appPrefix=[NSBundle.mainBundle.bundlePath stringByAppendingString:@"/"];
    if(!image||![[NSString stringWithUTF8String:image] hasPrefix:appPrefix])return;
    SEL sel=@selector(viewDidLayoutSubviews);
    Method method=class_getInstanceMethod(cls,sel);
    if(!method||method_getNumberOfArguments(method)!=2)return;
    char ret[8]={0};method_getReturnType(method,ret,sizeof(ret));if(ret[0]!='v')return;
    IMP raw=method_getImplementation(method);
    if(!raw)return;
    if(!MCDRootLayoutIMPs)MCDRootLayoutIMPs=[NSMutableSet set];
    if([MCDRootLayoutIMPs containsObject:[NSValue valueWithPointer:(const void *)raw]])return;
    void(*original)(id,SEL)=(void(*)(id,SEL))raw;
    IMP hook=imp_implementationWithBlock(^(UIViewController *controller){
        // Forward every original implementation exactly once; unaffected
        // classes/instances never enter the early visual pass.
        if(MCDRootLayoutBusy||(controller!=MCDRetainedHomeRoot&&controller!=MCDRetainedMineRoot)){
            original(controller,sel);return;
        }
        MCDRootLayoutBusy=YES;
        @try{original(controller,sel);MCDPreDisplayRoot(controller);MCDMarkEndpointDirty(controller);}
        @finally{MCDRootLayoutBusy=NO;}
    });
    if(!class_addMethod(cls,sel,hook,method_getTypeEncoding(method)))method_setImplementation(method,hook);
    [MCDRootLayoutIMPs addObject:[NSValue valueWithPointer:(const void *)hook]];
}
static void MCDRefreshBinding(void) {
    // App switcher snapshot retains the current UI; never mutate it inactive.
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    if(MCDSettings.presentingViewController || MCDSettings.isBeingPresented || MCDSettings.isBeingDismissed || MCDMenuPending)return;
    // Do not detach a live recognizer or move its view during a recognized long press.
    if(MCDMinePress.state==UIGestureRecognizerStateBegan||MCDMinePress.state==UIGestureRecognizerStateChanged)return;
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDDiagnosticPresenter(w);
    // An actual login/account-switch controller is an identity boundary.
    // No login request, credentials, or account fields are read here.
    if(top&&MCDBadgeCurrentOwner){
        BOOL login=NO;
        for(UIViewController *c=top;c&&!login;c=c.parentViewController)
            for(NSString *title in @[c.title?:@"",c.navigationItem.title?:@""])
                if([title containsString:@"登录"]||[title containsString:@"切换账号"]||[title containsString:@"切换账户"]){login=YES;break;}
        if(login)MCDBadgeForgetOwner();
    }
    // Respect an ongoing badge carousel gesture, including UIKit's
    // transient layout while scrolling. Never rebuild its parent mid-swipe.
    if(MCDBadgeInteractionActive(w)&&(!top||(!MCDSensitiveController(top)&&MCDIsMine(top))))return;
    MCDStandaloneFlushPending(w,top);
    if(!MCDStandaloneEnabled)MCDRestoreStandalone();
    if(top){MCDBadgeHarvest(w,top);MCDBadgeNetContinue();}
    if(top && MCDIsMine(top))
        for(UITableView *pending in MCDPendingHeightTables.allObjects)if(MCDInside(pending,top.viewIfLoaded))MCDFlushHeightRestore(pending);
    if(!top&&!MCDArmed&&!MCDKeyboard&&w&&!UIAccessibilityIsVoiceOverRunning()&&!UIAccessibilityIsSwitchControlRunning()){MCDRemoveRecovery();return;}
    if(MCDArmed||!top||MCDSensitiveController(top)||UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning()){
        MCDClearRetainedRootEffects(); MCDRestoreTabs(); MCDRestoreSkin(); MCDRestoreStandalone();
        MCDDetachMine();MCDRemoveRecovery();return;
    }
    if(MCDStandalonePanel&&!MCDStandalonePending&&!MCDStandaloneApplying&&MCDStandaloneSafeRoot(w,top)&&!MCDStandaloneRepair(w,top)){
        MCDStandaloneFailed=YES;MCDStandaloneFinding=[NSString stringWithFormat:@"玻璃栏重绑定失败：%@",MCDStandaloneRepairDetail];
        MCDRestoreStandalone();
    }
    if(MCDSkinCapturePending)MCDCaptureSkinPending(w,top);
    // SwiftUI installation/selection is not a global refresh lock. The
    // primary modules and emergency settings use the real endpoint root,
    // independent of the experimental bar geometry or asynchronous host.
    BOOL safeRoot=MCDEntryContext(w,top)!=nil||MCDSafeEndpointRoot(w,top)!=nil||
        (MCDStandalonePanel&&MCDStandaloneApplying&&MCDStandaloneSafeRoot(w,top));
    if(!safeRoot){
        MCDModuleContextFinding=@"等待安全的首页/我的根页面";
        MCDClearRetainedRootEffects();MCDRestoreTabs();MCDRestoreSkin();MCDRestoreStandalone();
        MCDDetachMine();if(!MCDEntryTarget)MCDEntryTarget=[MCDLab12Entry new];MCDRefreshRecovery(w,top,nil);return;
    }
    BOOL standalone=MCDStandaloneEnabled&&(MCDStandalonePanel||MCDStandaloneOwnsHidden)&&MCDApplyStandalone(w,top);
    // Initial preparation leaves the native compact bar available; after
    // committing, keep it untouched while a selection is being rebound.
    if(MCDStandaloneApplying&&!MCDStandalonePending&&MCDStandalonePanel)standalone=YES;
    if(!standalone){
    if(MCDPreviewRow&&(!MCDTwoTabEnabled||!MCDPreviewValid(w,top))){
        MCDRestoreTabs();
        MCDTabFinding=MCDTwoTabEnabled?@"布局变化，等待重新匹配":@"未开启";
    }
    NSArray<NSArray<UIView *> *> *row=MCDActiveRow(w,top);
    if(MCDTwoTabEnabled&&row&&!MCDPreviewRow)MCDApplyTwoTabs(w,top,row);
    row=MCDActiveRow(w,top);
    // V16: only the two-slot experiment depends on the full strict row.
    // Other modules retain their own target and geometry checks. Restoring
    // one mismatched module must never revert unrelated modules.
    if(!row){
        MCDRestoreTabs();
        if(MCDTwoTabEnabled)MCDTabFinding=@"原生完整底栏未匹配，保留设置等待重试";
    }
    }
    // New installation is after native fallback repair on this same pass,
    // not before the existing compact row has been revalidated/reapplied.
    if(MCDStandaloneEnabled&&!MCDStandalonePanel&&!MCDStandaloneOwnsHidden&&!MCDStandaloneFailed)
        standalone=MCDApplyStandalone(w,top);
    {
        MCDModuleContextFinding=@"首页/我的根页面已识别；功能独立匹配";
        BOOL retained=MCDRetainEndpointRoots(w,top);
        if(retained){
            MCDObserveRootLayout(MCDRetainedHomeRoot);MCDObserveRootLayout(MCDRetainedMineRoot);
            // Never restore the other, verified offscreen root just because
            // the person taps a neighboring endpoint. On actual root change
            // or suspect identity, original behavior restores it.
            if(top==MCDRetainedHomeRoot){MCDApplyHome(w,top);MCDApplyShortcuts(w,top);MCDObserveKnownHomeTable(top);}
            else if(top==MCDRetainedMineRoot)MCDApplyMy(w,top);
        }
        MCDApplySkin(w,top);
        if(MCDTabs(top).selectedIndex==0){
            MCDHomeStatus=[NSString stringWithFormat:@"快捷入口：%@；营销区：%@；黄色点餐条：%@",
                MCDShortcutsApplied?@"已隐藏":(MCDShortcutsEnabled?@"等待匹配":@"关闭"),
                MCDMarketingApplied?@"已隐藏":(MCDMarketingEnabled?@"等待匹配":@"关闭"),
                MCDYellowApplied?@"已隐藏":(MCDYellowEnabled?@"等待匹配":@"关闭")];
        }
    }
    // Bind after layout work, even if full-row validation failed.
    UIControl *mine=MCDIndependentMine(w,top);
    if(!MCDEntryTarget)MCDEntryTarget=[MCDLab12Entry new];
    // GlassButton owns its long press; no competing UIKit recognizer.
    if(!mine||mine==MCDStandalonePanel)MCDDetachMine();
    else if(MCDMineControl!=mine||MCDMinePress.view!=mine){
        MCDDetachMine();MCDMineControl=mine;
        MCDMinePress=[[UILongPressGestureRecognizer alloc] initWithTarget:MCDEntryTarget action:@selector(pressed:)];
        MCDMinePress.delegate=MCDEntryTarget;MCDMinePress.numberOfTouchesRequired=1;
        MCDMinePress.minimumPressDuration=0.8;MCDMinePress.allowableMovement=12;
        MCDMinePress.delaysTouchesBegan=NO;MCDMinePress.delaysTouchesEnded=NO;MCDMinePress.cancelsTouchesInView=YES;
        [mine addGestureRecognizer:MCDMinePress];
    }
    MCDRefreshRecovery(w,top,mine);
}
static void MCDStartBinding(void) {
    MCDLoadPreferences();MCDStartDirtyObserver();
    if (!MCDBindingTimer) {
        MCDBindingTimer=[NSTimer timerWithTimeInterval:0.35 repeats:YES block:^(__unused NSTimer *timer){ MCDRefreshBinding(); }];
        [[NSRunLoop mainRunLoop] addTimer:MCDBindingTimer forMode:NSRunLoopCommonModes];
    }
    MCDRefreshBinding();
}
__attribute__((constructor)) static void MCDStart(void) {
    @autoreleasepool {
        NSString *bundle=NSBundle.mainBundle.bundleIdentifier;
        NSString *version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
        NSString *build=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
        if (![bundle isEqualToString:@MCD_TARGET_BUNDLE_ID] || ![version isEqualToString:@MCD_TARGET_VERSION] ||
            ![build isEqualToString:@MCD_TARGET_BUILD]) return;
        id adPrefs=[NSUserDefaults.standardUserDefaults objectForKey:MCDPreferenceKey];
        NSDictionary *prefs=[adPrefs isKindOfClass:NSDictionary.class]?adPrefs:@{};
        MCDAdLoad(prefs);
        id my=prefs[@"my"];BOOL badge=[my isKindOfClass:NSArray.class]&&[my containsObject:@1]&&[my containsObject:@2]&&![my containsObject:@0]&&MCDPreferenceFlag(prefs,@"badgeShowcase");
        MCDBadgeNetSetEnabled(badge);MCDAdInstall();
        dispatch_async(dispatch_get_main_queue(), ^{
            NSFileManager *fm=NSFileManager.defaultManager;
            for (NSString *name in [fm contentsOfDirectoryAtPath:NSTemporaryDirectory() error:nil]) {
                NSString *prefix=@"MCD-UI-Diagnostic-";
                if (![name hasPrefix:prefix] || ![name hasSuffix:@".json"] || name.length!=prefix.length+36+5) continue;
                NSString *uuid=[name substringWithRange:NSMakeRange(prefix.length,36)];
                if ([[NSUUID alloc] initWithUUIDString:uuid])
                    [fm removeItemAtPath:[NSTemporaryDirectory() stringByAppendingPathComponent:name] error:nil];
            }
            NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
            [center addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ if(MCDSkinCapturePending)MCDSkinCaptureReady=YES; MCDStartBinding(); MCDRefreshPanel(); if([MCDSettings isKindOfClass:UINavigationController.class]) { UIViewController *controller=((UINavigationController *)MCDSettings).topViewController; if([controller isKindOfClass:MCDLab14Settings.class]) [((MCDLab14Settings *)controller).tableView reloadData]; } }];
            [center addObserverForName:UIApplicationWillResignActiveNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ ++MCDMenuGeneration; MCDMenuPending=NO; MCDRemoveRecovery(); MCDDirtyMask=0; [MCDBindingTimer invalidate]; MCDBindingTimer=nil;
                    if(MCDMyDelegate.table){if(!MCDPendingHeightTables)MCDPendingHeightTables=[NSHashTable weakObjectsHashTable];[MCDPendingHeightTables addObject:MCDMyDelegate.table];}
                    MCDDetachMine(); MCDPanel.hidden=YES; }];
            [center addObserverForName:UIKeyboardWillShowNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=YES; MCDRefreshBinding(); MCDPanel.hidden=YES; }];
            [center addObserverForName:UIKeyboardDidHideNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=NO; MCDRefreshBinding(); MCDRefreshPanel(); }];
            MCDStartBinding();
        });
    }
}
