#import <UIKit/UIKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <string.h>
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
// V50: nil from the presenter lookup is classified, never treated as one
// safe state. Modal/alert/keyboard/inactive suspend work; only a plain tab
// transition on an explicitly verified selected root may receive the
// visual-only pre-display pass. Structural work still requires READY.
static UIViewController *MCDDiagnosticPresenterWithReason(UIWindow *w,MCDPresenterReason *reasonOut) {
    MCDPresenterReason reason=MCD_PRESENTER_READY;
    UIViewController *result=nil;
    if (!w) reason=MCD_PRESENTER_NO_WINDOW;
    else if (UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) reason=MCD_PRESENTER_INACTIVE;
    else if (MCDKeyboard) reason=MCD_PRESENTER_KEYBOARD;
    else if (!w.isKeyWindow) reason=MCD_PRESENTER_NON_KEY;
    else {
        UIViewController *root=w.rootViewController,*top=MCDTop(root);
        if (!top || top.viewIfLoaded.window!=w) reason=MCD_PRESENTER_DETACHED;
        else if ([top isKindOfClass:UIAlertController.class] ||
                 [top isKindOfClass:UIActivityViewController.class]) reason=MCD_PRESENTER_ALERT;
        else {
            // Modal evidence outranks transition evidence: a presenting
            // animation is still a modal, not a tab switch.
            for (UIViewController *c=top;c && reason==MCD_PRESENTER_READY;c=c.parentViewController) {
                if (c.presentedViewController) reason=MCD_PRESENTER_MODAL;
                else if (c.presentingViewController &&
                         (c.modalPresentationStyle!=UIModalPresentationFullScreen ||
                          !c.viewIfLoaded || c.viewIfLoaded.window!=w ||
                          !CGRectContainsRect(CGRectInset(MCDRect(c.viewIfLoaded,w),-2,-2),w.bounds)))
                    reason=MCD_PRESENTER_MODAL;
            }
            for (UIViewController *c=top;c && reason==MCD_PRESENTER_READY;c=c.parentViewController) {
                if (c.isBeingPresented || c.isBeingDismissed ||
                    c.isMovingToParentViewController || c.isMovingFromParentViewController ||
                    c.transitionCoordinator) reason=MCD_PRESENTER_TRANSITION;
            }
            if (reason==MCD_PRESENTER_READY) result=top;
        }
    }
    if (reasonOut) *reasonOut=reason;
    return result;
}
static UIViewController *MCDDiagnosticPresenter(UIWindow *w) {
    return MCDDiagnosticPresenterWithReason(w,NULL);
}
static NSData *MCDReportData(void) {
    NSMutableDictionary *data=[@{@"schema":@"mcd-ui-diagnostic-11",
        @"labelLegend":MCDKnownNames(),@"pages":MCDPages?:@[]} mutableCopy];
    return [NSJSONSerialization dataWithJSONObject:data options:NSJSONWritingSortedKeys error:nil];
}
static void MCDStopPanel(void) {
    ++MCDExportGeneration;
    MCDArmed=NO;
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
    NSMutableArray<NSData *> *parts=[NSMutableArray array];
    NSData *data=MCDReportData();
    const NSUInteger maxPart=4*1024*1024;
    if (data.length && data.length<=maxPart) [parts addObject:data];
    else for (NSUInteger i=0;i<MCDPages.count;i++) {
        NSMutableDictionary *chunk=[@{@"schema":@"mcd-ui-diagnostic-11",
            @"part":@(i+1),@"totalParts":@(MCDPages.count),@"labelLegend":MCDKnownNames(),@"pages":@[MCDPages[i]]} mutableCopy];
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
    MCDArmed=YES; MCDFinished=NO; MCDPages=[NSMutableArray array];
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
static BOOL MCDHomeScrollEnabled=NO;
static BOOL MCDMenuBannerEnabled=NO;
static NSString *MCDMenuBannerFinding=@"菜单营销横幅：未开启";
static void MCDRestoreMenuBanner(void);
static void MCDApplyHomeScroll(UIWindow *w,UIViewController *root);
static __weak UITableView *MCDHomeScrollOwned;
static __weak id<UITableViewDataSource> MCDHomeScrollSource;
static __weak id<UITableViewDelegate> MCDHomeScrollDelegate;
static void MCDRestoreHomeScroll(void){
    UITableView *table=MCDHomeScrollOwned;
    id source=MCDHomeScrollSource,delegate=MCDHomeScrollDelegate;
    MCDHomeScrollOwned=nil;MCDHomeScrollSource=nil;MCDHomeScrollDelegate=nil;
    // Only undo a scrollEnabled=NO installed on the same original owners.
    // The scoped setter restores before a native delegate/data-source change.
    if(table&&source&&delegate&&table.dataSource==source&&table.delegate==delegate&&
       !table.scrollEnabled)table.scrollEnabled=YES;
}
static __weak UITableViewCell *MCDShortcutsCell;
static __weak UIView *MCDShortcutsContent;
static BOOL MCDShortcutsApplied=NO;
static __weak UITableViewCell *MCDMarketingCell,*MCDYellowCell;
static __weak UIView *MCDMarketingContent,*MCDYellowContent;
static __weak UIView *MCDPartyCard,*MCDCorpCard,*MCDCardParent;
static BOOL MCDMarketingApplied=NO, MCDYellowApplied=NO;
static __weak UIViewController *MCDSettings;
static BOOL MCDMenuPending=NO;
static NSUInteger MCDMenuGeneration=0;
static __weak UIWindow *MCDRequestedWindow;
static __weak UIControl *MCDRequestedControl;
static NSString *MCDLastFinding=@"尚未验证";
static NSString *MCDModuleContextFinding=@"等待根页面识别";
static NSString *MCDHomeStatus=@"等待首页实际应用";
#include "MCDLog.inc"
static CFTimeInterval MCDColdStarted;
static uint64_t MCDColdKey,MCDColdActive,MCDColdRoot,MCDColdSkin,MCDColdMarketing,MCDColdTabs,MCDColdPrize,MCDColdWallet;
static void MCDColdMark(uint64_t *slot){
    if(!MCDColdStarted||*slot||!NSThread.isMainThread)return;
    double ms=(CACurrentMediaTime()-MCDColdStarted)*1000.0;
    if(isfinite(ms)&&ms>=0&&ms<86400000){
        *slot=(uint64_t)ms+1;
        NSString *name=slot==&MCDColdKey?@"window":slot==&MCDColdActive?@"active":slot==&MCDColdRoot?@"root":slot==&MCDColdSkin?@"skin_first":slot==&MCDColdMarketing?@"marketing_first":slot==&MCDColdTabs?@"tabs_first":slot==&MCDColdPrize?@"prize_first":@"wallet_first";
        MCDLogRecord(name,nil,0,0,0,NO);
    }
}
static NSString *MCDColdValue(uint64_t slot){return slot?[NSString stringWithFormat:@"%llu ms",(unsigned long long)(slot-1)]:@"未观测";}
static NSString *MCDColdStatus(void){
    return [NSString stringWithFormat:@"首次命中：窗口 %@ / 活动态 %@ / 根页 %@\n皮肤 %@ / 营销 %@ / 底栏 %@\n奖品 %@ / 钱包 %@",MCDColdValue(MCDColdKey),MCDColdValue(MCDColdActive),MCDColdValue(MCDColdRoot),MCDColdValue(MCDColdSkin),MCDColdValue(MCDColdMarketing),MCDColdValue(MCDColdTabs),MCDColdValue(MCDColdPrize),MCDColdValue(MCDColdWallet)];
}
// V50 per-page anonymous diagnostics: fixed page/event enums, relative
// milliseconds and counts only. No user text, images, account or network
// data. Each page has its own zero (home/mine observation start, glass
// trial install), so first-entry timing no longer includes user dwell.
static CFTimeInterval MCDDiagZero[MCD_DIAG_PAGE_COUNT];
static uint64_t MCDDiagMs[MCD_DIAG_PAGE_COUNT][MCD_DIAG_EVENT_COUNT];
static unsigned MCDDiagReexposed[MCD_DIAG_PAGE_COUNT];
static unsigned MCDDiagAttempts[MCD_DIAG_PAGE_COUNT];
static int MCDDiagStopReason[MCD_DIAG_PAGE_COUNT];
static void MCDDiagStart(MCDDiagPage page){
    if(page<0||page>=MCD_DIAG_PAGE_COUNT||MCDDiagZero[page]||!NSThread.isMainThread)return;
    MCDDiagZero[page]=CACurrentMediaTime();
    MCDDiagMs[page][MCD_DIAG_ZERO]=1; // 0ms with the +1 sentinel
}
static void MCDDiagMark(MCDDiagPage page,MCDDiagEvent event){
    if(page<0||page>=MCD_DIAG_PAGE_COUNT||event<0||event>=MCD_DIAG_EVENT_COUNT||
       !MCDDiagZero[page]||MCDDiagMs[page][event]||!NSThread.isMainThread)return;
    double ms=(CACurrentMediaTime()-MCDDiagZero[page])*1000.0;
    if(isfinite(ms)&&ms>=0&&ms<86400000){
        MCDDiagMs[page][event]=(uint64_t)ms+1;
        NSString *name=@"page_event";
        switch(event){
            case MCD_DIAG_ROOT:name=@"page_root";break;
            case MCD_DIAG_TABLE:name=@"page_table";break;
            case MCD_DIAG_LAYOUT:name=@"page_layout";break;
            case MCD_DIAG_SHAPE:name=@"page_shape";break;
            case MCD_DIAG_HIDDEN:name=@"page_hide";break;
            case MCD_DIAG_REEXPOSED:name=@"page_reexpose";break;
            case MCD_DIAG_READY:name=@"page_ready";break;
            case MCD_DIAG_CLICKABLE:name=@"page_clickable";break;
            default:break;
        }
        MCDLogRecord(name,nil,page,event,0,NO);
    }
}
static void MCDDiagNoteReexposed(MCDDiagPage page){
    if(page<0||page>=MCD_DIAG_PAGE_COUNT||!MCDDiagZero[page])return;
    ++MCDDiagReexposed[page];MCDDiagMark(page,MCD_DIAG_REEXPOSED);
    MCDLogRecord(@"reexpose",nil,page,MCDDiagReexposed[page],0,YES);
}
static NSString *MCDDiagValue(MCDDiagPage page,MCDDiagEvent event){
    uint64_t slot=MCDDiagMs[page][event];
    return slot?[NSString stringWithFormat:@"%llu",(unsigned long long)(slot-1)]:@"-";
}
static NSString *MCDDiagStopName(int reason){
    switch(reason){
        case MCD_OBSERVE_STOP_SUCCESS:return @"成功";
        case MCD_OBSERVE_STOP_TIMEOUT:return @"超时";
        case MCD_OBSERVE_STOP_LEAVE:return @"离页";
        case MCD_OBSERVE_STOP_MODAL:return @"模态";
        case MCD_OBSERVE_STOP_BACKGROUND:return @"后台";
        case MCD_OBSERVE_STOP_IDENTITY:return @"身份变化";
        case MCD_OBSERVE_STOP_DISABLED:return @"已关闭";
        default:return @"进行中";
    }
}
static NSString *MCDDiagStatus(void){
    return [NSString stringWithFormat:
        @"V56首页观察(ms)：根%@ 表%@ 形%@ 隐%@ 露%@(%u) 停%@\nV56我的前三卡观察(ms)：根%@ 表%@ 形%@ 隐%@ 露%@(%u) 停%@\nV56玻璃(ms)：帧%@ 可点%@ 尝试%u",
        MCDDiagValue(MCD_DIAG_HOME,MCD_DIAG_ROOT),MCDDiagValue(MCD_DIAG_HOME,MCD_DIAG_TABLE),
        MCDDiagValue(MCD_DIAG_HOME,MCD_DIAG_SHAPE),MCDDiagValue(MCD_DIAG_HOME,MCD_DIAG_HIDDEN),
        MCDDiagValue(MCD_DIAG_HOME,MCD_DIAG_REEXPOSED),MCDDiagReexposed[MCD_DIAG_HOME],
        MCDDiagStopName(MCDDiagStopReason[MCD_DIAG_HOME]),
        MCDDiagValue(MCD_DIAG_MINE,MCD_DIAG_ROOT),MCDDiagValue(MCD_DIAG_MINE,MCD_DIAG_TABLE),
        MCDDiagValue(MCD_DIAG_MINE,MCD_DIAG_SHAPE),MCDDiagValue(MCD_DIAG_MINE,MCD_DIAG_HIDDEN),
        MCDDiagValue(MCD_DIAG_MINE,MCD_DIAG_REEXPOSED),MCDDiagReexposed[MCD_DIAG_MINE],
        MCDDiagStopName(MCDDiagStopReason[MCD_DIAG_MINE]),
        MCDDiagValue(MCD_DIAG_TABS,MCD_DIAG_READY),MCDDiagValue(MCD_DIAG_TABS,MCD_DIAG_CLICKABLE),
        MCDDiagAttempts[MCD_DIAG_TABS]];
}
// V50 early weak registration from window/scene lifecycle. Before the app
// is active this only records existing controller identities: it never
// loads a view, installs a hook or changes anything visual. The first
// active, modal-free selected root still has to pass every existing gate.
static __weak UIWindow *MCDEarlyWindow;
static __weak UITabBarController *MCDEarlyTabs;
static __weak UIViewController *MCDEarlyHomeRoot,*MCDEarlyMineRoot;
static __weak UIViewController *MCDEarlyHomeContainer,*MCDEarlyMineContainer;
static void MCDColdCoverConsider(UIWindow *w,UITabBarController *tabs,UIViewController *home);
static void MCDColdCoverDrop(NSInteger reason);
static void MCDMineShieldBegin(UITableView *table,BOOL reload);
static void MCDMineShieldDrop(NSInteger reason);
static void MCDMineShieldReset(void);
static void MCDObserveRootLayout(UIViewController *root);
static void MCDObservationArm(void);
static void MCDObservationStopPage(MCDDiagPage page,MCDObserveStop reason);
static void MCDObservationMaybeStart(UIWindow *w,UIViewController *root);
static UIViewController *MCDEarlyFirstRoot(UIViewController *entry){
    return [entry isKindOfClass:UINavigationController.class]?
        ((UINavigationController *)entry).viewControllers.firstObject:entry;
}
static void MCDEarlyRegisterWindow(UIWindow *w){
    if(!NSThread.isMainThread||!w||w.windowLevel!=UIWindowLevelNormal)return;
    UIViewController *root=w.rootViewController;
    UITabBarController *tabs=nil;
    if([root isKindOfClass:UITabBarController.class])tabs=(UITabBarController *)root;
    else if([root isKindOfClass:UINavigationController.class]){
        UIViewController *top=((UINavigationController *)root).topViewController;
        if([top isKindOfClass:UITabBarController.class])tabs=(UITabBarController *)top;
    }
    NSUInteger n=tabs.viewControllers.count;
    if(!tabs||(n!=4&&n!=5))return;
    UIViewController *homeContainer=tabs.viewControllers.firstObject;
    UIViewController *mineContainer=tabs.viewControllers.lastObject;
    UIViewController *home=MCDEarlyFirstRoot(homeContainer);
    UIViewController *mine=MCDEarlyFirstRoot(mineContainer);
    if(!home||!mine||home==mine)return;
    MCDEarlyWindow=w;MCDEarlyTabs=tabs;
    MCDEarlyHomeContainer=homeContainer;MCDEarlyMineContainer=mineContainer;
    MCDEarlyHomeRoot=home;MCDEarlyMineRoot=mine;
    MCDColdCoverConsider(w,tabs,home);
    // Once active, pre-install the identity-guarded root layout/appear
    // hooks so the first retained layout is already observed. The hook
    // forwards the original IMP and does no visual work for any controller
    // that is not the retained selected root.
    if(UIApplication.sharedApplication.applicationState==UIApplicationStateActive){
        MCDObserveRootLayout(home);MCDObserveRootLayout(mine);
    }
}
static void MCDEarlyRegisterScenes(void){
    if(!NSThread.isMainThread)return;
    for(UIScene *scene in UIApplication.sharedApplication.connectedScenes){
        if(![scene isKindOfClass:UIWindowScene.class])continue;
        for(UIWindow *w in ((UIWindowScene *)scene).windows)MCDEarlyRegisterWindow(w);
    }
}
static UITabBarController *MCDSafeEndpointRoot(UIWindow *w,UIViewController *top);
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
static BOOL MCDRepairOwnedPath(UIView *v,UITableViewCell *cell){
    if(!v||!cell||v!=cell.contentView||!MCDVisualStillOwned(v))return NO;
    MCDLab13HiddenRecord *r=[MCDHiddenRecords objectForKey:v];
    if(r.cell!=cell)return NO;
    NSIndexPath *path=[r.table indexPathForCell:cell];
    if(path&&![path isEqual:r.path])return NO;
    if(!v.hidden){v.hidden=YES;MCDLogRecord(@"owned_home_rehide",cell,path!=nil,0,0,NO);}
    return YES;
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
            MCDShortcutShape(w,MCDShortcutsCell) && MCDRepairOwnedPath(MCDShortcutsContent,MCDShortcutsCell)) return;
        MCDRestoreShortcuts();
    }
    if(!MCDHomeState(w,top,NO))return;
    NSMutableArray *matches=[NSMutableArray array]; NSUInteger budget=6000;
    MCDShortcutCells(top.viewIfLoaded,w,matches,0,&budget);
    if (budget && matches.count==1 && !((UITableViewCell *)matches[0]).contentView.hidden) {
        MCDShortcutsCell=matches[0]; MCDShortcutsContent=MCDShortcutsCell.contentView;
        MCDShortcutsApplied=MCDVisualHide(MCDShortcutsContent);
        if(MCDShortcutsApplied)MCDLogRecord(@"shortcuts_hide",MCDShortcutsCell,0,0,0,NO);
    }
}
static NSHashTable<UIView *> *MCDEarlyHome;
static BOOL MCDHomeEarlyBusy;
static BOOL MCDHomeObservationActive=NO,MCDMineObservationActive=NO;
static BOOL MCDRootLayoutBusy=NO;
static void MCDReleaseEarlyHome(void){
    NSHashTable *old=MCDEarlyHome;MCDEarlyHome=nil;
    for(UIView *v in old.allObjects)
        if(v.hidden&&![MCDHiddenRecords objectForKey:v])v.hidden=NO;
}
static void MCDRestoreHomeTableObservation(void);
static void MCDRestoreHome(void) {
    MCDRestoreHomeScroll();MCDRestoreHomeTableObservation();MCDRestoreShortcuts();
    // Restore only our own changed cell content objects, not unrelated cells.
    if (MCDMarketingApplied){MCDLogRecord(@"marketing_restore_root",MCDMarketingCell,MCDMarketingContent.hidden,0,0,NO);MCDVisualRestore(MCDMarketingContent);}
    if (MCDYellowApplied) MCDVisualRestore(MCDYellowContent);
    MCDMarketingApplied=NO; MCDYellowApplied=NO;
    MCDMarketingCell=nil; MCDYellowCell=nil; MCDMarketingContent=nil; MCDYellowContent=nil;
    MCDPartyCard=nil; MCDCorpCard=nil; MCDCardParent=nil;
}
// V54 role proof: the real-device trace identified this dedicated app cell
// (MCDLab51Cell_MCDHomeCalendarAndStoreCell was V51's wrapper). No KVO or
// UIKit class is modified. Label absence while the app populates the exact
// known role is not a reason to show it. Other cells retain the old checks.
static Class MCDExactAppClass(NSString *name,Class base){
    Class cls=NSClassFromString(name);
    if(!cls||cls==base||![cls isSubclassOfClass:base])return Nil;
    const char *image=class_getImageName(cls);
    NSString *prefix=[NSBundle.mainBundle.bundlePath stringByAppendingString:@"/"];
    return image&&[[NSString stringWithUTF8String:image] hasPrefix:prefix]?cls:Nil;
}
static BOOL MCDExactHomeRole(UIWindow *w,UIViewController *home,UITableViewCell *cell){
    if(!w||!home||!cell||!MCDMarketingEnabled||MCDMenuPending||MCDSettings.presentingViewController||
       object_getClass(home)!=MCDExactAppClass(@"MCDHomePageViewController",UIViewController.class)||
       object_getClass(cell)!=MCDExactAppClass(@"MCDHomeCalendarAndStoreCell",UITableViewCell.class)||
       MCDTop(w.rootViewController)!=home||MCDTabs(home).selectedIndex!=0||
       !MCDSafeEndpointRoot(w,home)||!MCDInside(cell,home.viewIfLoaded)||cell.window!=w)return NO;
    UITableView *table=MCDTableForCell(cell);
    Class tableClass=MCDExactAppClass(@"MCDHomeTableView",UITableView.class);
    if(!tableClass||![table isKindOfClass:tableClass]||!table.dataSource||!table.delegate){
        MCDLogRecord(@"marketing_role_reject",cell,1,table.dataSource!=nil,table.delegate!=nil,YES);return NO;
    }
    if(!MCDInside(cell.contentView,cell))return NO;
    if(![table indexPathForCell:cell]){
        // Native reload temporarily removes the index path from the same
        // already matched cell. Only keep a record we still physically own.
        if(cell!=MCDMarketingCell||cell.contentView!=MCDMarketingContent||
           !MCDVisualStillOwned(cell.contentView)){
            MCDLogRecord(@"marketing_role_reject",cell,2,cell.contentView.hidden,0,YES);return NO;
        }
    }
    CGRect rect=MCDRect(cell,w);
    BOOL geometry=MCDNearRect(rect,rect,0,0,440,160);
    if(!geometry)MCDLogRecord(@"marketing_role_reject",cell,3,(NSInteger)llround(rect.size.width),(NSInteger)llround(rect.size.height),YES);
    return geometry;
}
static void MCDFindKnownMarketing(UIView *v,UIWindow *w,UIViewController *home,NSMutableArray *found,NSUInteger depth,NSUInteger *budget){
    if(!v||!*budget||depth>24||found.count>1)return;
    --*budget;
    if([v isKindOfClass:UITableViewCell.class]){
        if(MCDExactHomeRole(w,home,(UITableViewCell *)v))[found addObject:v];
        return;
    }
    for(UIView *child in v.subviews)MCDFindKnownMarketing(child,w,home,found,depth+1,budget);
}
static BOOL MCDLockKnownMarketing(UIWindow *w,UIViewController *home,UITableViewCell *cell){
    if(!MCDExactHomeRole(w,home,cell))return NO;
    if(MCDMarketingCell!=cell){
        if(MCDMarketingApplied&&MCDExactHomeRole(w,home,MCDMarketingCell)&&MCDVisualBound(MCDMarketingContent))return NO;
        if(MCDMarketingApplied)MCDVisualRestore(MCDMarketingContent);
        if(MCDYellowApplied)MCDVisualRestore(MCDYellowContent);
        MCDMarketingApplied=NO;MCDYellowApplied=NO;MCDYellowCell=nil;MCDYellowContent=nil;
        MCDMarketingCell=cell;MCDMarketingContent=cell.contentView;
        MCDPartyCard=nil;MCDCorpCard=nil;MCDCardParent=nil;
    }
    UIView *content=cell.contentView;
    if(content!=MCDMarketingContent)return NO;
    BOOL exposed=!content.hidden,owned=MCDVisualStillOwned(content);
    if(MCDVisualBound(content)){MCDMarketingApplied=YES;return YES;}
    if(content.hidden&&!owned)return NO; // Native hidden, never take ownership.
    UITableView *table=MCDTableForCell(cell);
    NSIndexPath *path=[table indexPathForCell:cell];
    if(!path&&owned&&cell==MCDMarketingCell){
        if(!content.hidden)content.hidden=YES;
        MCDMarketingApplied=YES;
        MCDLogRecord(@"marketing_hold_no_path",cell,content.hidden,0,0,YES);
        return YES;
    }
    if(!MCDVisualHideAtPath(content,cell,table,path))return NO;
    MCDMarketingApplied=YES;
    MCDLogRecord(@"marketing_role_hide",cell,path.section,path.row,exposed?1:0,NO);
    MCDColdMark(&MCDColdMarketing);MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_HIDDEN);
    return YES;
}
static void MCDApplyHome(UIWindow *w,UIViewController *top) {
    if (!MCDMarketingEnabled && !MCDYellowEnabled && !MCDMarketingApplied && !MCDYellowApplied) return;
    BOOL home=MCDTabs(top).selectedIndex==0;
    if (!home) { MCDRestoreHome(); return; }
    BOOL exactRole=MCDLockKnownMarketing(w,top,MCDMarketingCell);
    if(!exactRole&&MCDMarketingEnabled){
        NSMutableArray *known=[NSMutableArray array];NSUInteger budget=3000;
        MCDFindKnownMarketing(top.viewIfLoaded,w,top,known,0,&budget);
        if(budget&&known.count==1)exactRole=MCDLockKnownMarketing(w,top,known.firstObject);
    }
    if(MCDMarketingApplied && !exactRole && !MCDVisualBound(MCDMarketingContent)) {
        MCDLogRecord(@"marketing_restore_stale",MCDMarketingCell,MCDVisualStillOwned(MCDMarketingContent),MCDMarketingContent.hidden,0,NO);
        MCDVisualRestore(MCDMarketingContent); MCDMarketingApplied=NO;
    }
    if(MCDYellowApplied && !(MCDYellowShape(w,MCDYellowCell,MCDMarketingCell)&&MCDRepairOwnedPath(MCDYellowContent,MCDYellowCell))) { MCDVisualRestore(MCDYellowContent); MCDYellowApplied=NO; }
    BOOL anchor=MCDMarketingCell && MCDInside(MCDMarketingCell,top.viewIfLoaded) &&
        MCDMarketingCell.contentView==MCDMarketingContent &&
        MCDMarketingShape(w,MCDMarketingCell,MCDCardParent,MCDPartyCard,MCDCorpCard);
    if(!anchor&&exactRole){
        // The known marketing content may already be concealed, so inspect
        // only its local label/card structure without requiring visibility.
        for(UIView *right in MCDMarketingCell.contentView.subviews){
            UIView *party=nil,*corp=nil;NSUInteger parties=0,corps=0;
            for(UIView *card in right.subviews){
                if(MCDCardStillMatches(card,right,YES)){party=card;++parties;}
                if(MCDCardStillMatches(card,right,NO)){corp=card;++corps;}
            }
            if(parties==1&&corps==1&&party!=corp&&MCDMarketingShape(w,MCDMarketingCell,right,party,corp)){
                MCDPartyCard=party;MCDCorpCard=corp;MCDCardParent=right;anchor=YES;
                MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_SHAPE);break;
            }
        }
        // Keep the verified dedicated role hidden even while its text is
        // loading. Do not hide a yellow neighbor until full shape is known.
        if(!anchor)MCDLogRecord(@"marketing_role_wait_labels",MCDMarketingCell,MCDMarketingContent.hidden,0,0,YES);
    }
    if (!anchor&&!exactRole) {
        MCDLogRecord(@"marketing_anchor_lost",MCDMarketingCell,MCDMarketingApplied,MCDMarketingContent.hidden,0,YES);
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
    if (!MCDMarketingCell) { MCDLogRecord(@"marketing_no_match",top,0,0,0,YES);MCDLastFinding=@"等待首页整块营销区域匹配"; return; }
    if (!MCDMarketingEnabled && MCDMarketingApplied) { MCDVisualRestore(MCDMarketingContent); MCDMarketingApplied=NO; }
    if (MCDMarketingEnabled && !MCDMarketingApplied && !MCDMarketingContent.hidden) {
        MCDMarketingApplied=MCDVisualHide(MCDMarketingContent);
        if(MCDMarketingApplied){
            MCDLogRecord(@"marketing_hide",MCDMarketingContent,0,0,0,NO);
            MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_SHAPE);
            MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_HIDDEN);
            MCDColdMark(&MCDColdMarketing);
        }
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
            if(MCDYellowApplied)MCDLogRecord(@"yellow_hide",MCDYellowCell,exactRole,anchor,0,NO);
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
static void WideRestore(void);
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
static void MCDRestoreMineTableObservation(void);
static BOOL MCDMineRebinding=NO;
static NSUInteger MCDMineRebindGeneration=0;
static void MCDRestoreMy(void) {
    MCDStopMyCollapse(); WideRestore(); MCDRestoreMyPair();MCDRestoreMyBottomFill();
    MCDRestoreMineTableObservation();
    for (UIView *v in MCDMyHidden.keyEnumerator.allObjects) MCDVisualRestore(v);
    [MCDMyHidden removeAllObjects];
    // Full restoration (including a root replacement or settings reset)
    // invalidates an older deferred owner cleanup.
    ++MCDMineRebindGeneration;MCDMineRebinding=NO;
}
static void MCDMyTables(UIView *v,UIWindow *w,NSMutableArray<UITableView *> *out,NSUInteger depth,NSUInteger *budget) {
    if (!v || depth>20 || !*budget || !MCDLive(v,w) || MCDSkipText(v)) return;
    --*budget;
    if ([v isKindOfClass:UITableView.class]) { [out addObject:(UITableView *)v]; return; }
    for (UIView *child in v.subviews) MCDMyTables(child,w,out,depth+1,budget);
}
// V63: The supplied 7.0.480 IPA exposes these exact typed ivars in
// Objective-C metadata. Read-only direct ownership avoids repeatedly
// walking the entire Mine hierarchy. On any mismatch the existing
// bounded visible-table discovery remains the authority. Never use KVC,
// execute a getter, load a view, or inspect an arbitrary object's fields.
static id MCDReadExactObjectIvar(id object,Class exact,const char *name,const char *encoding){
    if(!object||!exact||object_getClass(object)!=exact||!name||!encoding)return nil;
    Ivar ivar=class_getInstanceVariable(exact,name);
    const char *type=ivar?ivar_getTypeEncoding(ivar):NULL;
    if(!type||strcmp(type,encoding))return nil;
    return object_getIvar(object,ivar);
}
// Canonical object identity can be read even as its new table is still
// attaching. This allows old callbacks to decline a definitive replacement.
static UITableView *MCDMineNativeTablePointer(UIViewController *root,UIView *__autoreleasing *centerOut){
    if(centerOut)*centerOut=nil;
    if(!NSThread.isMainThread||!root.viewIfLoaded)return nil;
    Class rootClass=MCDExactAppClass(@"MCDUserCenterViewController",UIViewController.class);
    Class centerClass=MCDExactAppClass(@"MCDMyCenterView",UIView.class);
    UIView *center=MCDReadExactObjectIvar(root,rootClass,"_myCenterView","@\"MCDMyCenterView\"");
    if(!center||object_getClass(center)!=centerClass)return nil;
    UITableView *table=MCDReadExactObjectIvar(center,centerClass,"_bgTableView","@\"UITableView\"");
    if(![table isKindOfClass:UITableView.class])return nil;
    if(centerOut)*centerOut=center;
    return table;
}
static void MCDMineTables(UIViewController *root,UIWindow *w,NSMutableArray<UITableView *> *out,NSUInteger *budget);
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
    MCDCouponLabels(cell.contentView,labels,0,&budget);
    const unsigned dateMask=([labels containsObject:@"今日可用"]?MCD_COUPON_TODAY:0u)|
                            ([labels containsObject:@"明天"]?MCD_COUPON_TOMORROW:0u)|
                            ([labels containsObject:@"后天"]?MCD_COUPON_AFTER_TOMORROW:0u);
    return budget&&mcd_coupon_dates_match(dateMask);
}
static BOOL MCDMyCouponShape(UIWindow *w,UITableViewCell *cell) {
    // Retain the V62 date/content proof. The IPA class identity alone
    // never authorizes hiding an unpopulated or reused coupon row.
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
static BOOL MCDMineVisualContext(UIWindow *w,UITableView *table);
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
        if(cards[0]&&cards[1]&&cards[2]&&MCDMineVisualContext(w,MCDTableForCell(cell))) {
            // Only the exact badge label/icon/background/tap shape reaches
            // kind 0; a lottery placeholder can never stand in for it.
            MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_SHAPE);
            for(NSUInteger i=0;i<3;i++) MCDMyAdd(targets,ambiguous,i,cards[i]);
        }else{
            // V49: the first card may be the real native lottery placeholder.
            // Only independently proven right cards in a real attached Mine row.
            UIViewController *top=MCDTop(w.rootViewController);
            UITabBarController *tabs=MCDSafeEndpointRoot(w,top);
            UITableView *table=MCDTableForCell(cell);
            if(tabs&&tabs.selectedIndex==tabs.viewControllers.count-1&&table&&table.window==w&&
               MCDInside(table,top.viewIfLoaded)&&MCDInside(cell,table)){
                for(NSUInteger i=1;i<3;i++)if(cards[i])MCDMyAdd(targets,ambiguous,i,cards[i]);
            }
        }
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
    BOOL owned=self.original && self.source && table==self.table && object_getClass(table)==MCDScopedTableClass && table.delegate==self &&
        table.dataSource==self.source && self.mineRoot&&self.mineContainer&&last==self.mineContainer&&root==self.mineRoot&&
        MCDInside(table,root.viewIfLoaded)&&mcd_entry_context_allowed(tabs.viewControllers.count,tabs.selectedIndex);
    if(!owned)return NO;
    // Read-only canonical pointer check inside UIKit callbacks. No row,
    // data-source, layout or observation teardown queries here.
    UITableView *native=MCDMineNativeTablePointer(root,NULL);
    return !native||native==table;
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
    if(![self validIdentity:table])return;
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
static BOOL MCDGuardVisualPass(UIViewController *root,UITableView *table);
static void MCDGuardStop(void);
static void MCDGuardBegin(UIWindow *w,UITabBarController *tabs,NSUInteger to);
static void MCDGuardSelected(UITabBarController *tabs);
#include "MCDMyCompact.inc"
// Only bypass the legacy unique-table walk after that exact table has
// already been observed successfully. A new/unknown table always goes
// through bounded discovery, even if its ivar is present in the IPA.
static BOOL MCDMineScopedIdentity(UITableView *table){
    if(MCDMineRebinding||!table||table!=MCDMineScopedTable||object_getClass(table)!=MCDScopedTableClass||
       !MCDMineScopedSource||!MCDMineScopedDelegate||table.dataSource!=MCDMineScopedSource)return NO;
    if(MCDMyDelegate)
        return table.delegate==MCDMyDelegate&&MCDMyDelegate.table==table&&MCDMyDelegate.original==MCDMineScopedDelegate;
    return table.delegate==MCDMineScopedDelegate;
}
static void MCDMineTables(UIViewController *root,UIWindow *w,NSMutableArray<UITableView *> *out,NSUInteger *budget){
    if(!root||!w||!out||!budget||!*budget||MCDMineRebinding)return;
    UIView *center=nil;
    UITableView *verified=MCDMineNativeTablePointer(root,&center);
    if(verified&&MCDMineScopedIdentity(verified)&&MCDLive(center,w)&&MCDLive(verified,w)&&
       MCDInside(center,root.viewIfLoaded)&&MCDInside(verified,center)&&verified.window==w&&
       verified.dataSource==(id)center&&!MCDSkipText(center)&&!MCDSkipText(verified)){
        --*budget;[out addObject:verified];MCDLogRecord(@"mine_exact_table",verified,0,0,0,YES);return;
    }
    MCDMyTables(root.viewIfLoaded,w,out,0,budget);
    // A definitive native pointer different from the one remaining in
    // the visible hierarchy is a transition, not a second target.
    if(verified&&out.count==1&&out.firstObject!=verified)[out removeAllObjects];
}
#include "MCDMyPair.inc"
// V29: native card and native recognizer only. No new action or overlay.
static __weak UITableViewCell *WideCell;
static NSIndexPath *WidePath;
static NSArray<UIView *> *WideCards,*WideChildren;
// Proven native artwork from the very same successful geometry scan.
static __weak UIImageView *WideNativeBackground;
static NSArray<NSDictionary *> *WideEdits;
static CFTimeInterval WideRetry;
static NSString *WideStatus=@"等待原生三卡行";
static BOOL WideWanted(void){
    return [MCDMyEnabled containsIndex:1]&&[MCDMyEnabled containsIndex:2];
}
#include "MCDWideStyle.inc"
static void WideRestore(void){
    if(WideCards)MCDLogRecord(@"mine_badge_restore",WideCell,0,0,0,NO);
    WideUndress();
    NSArray *edits=WideEdits;
    WideEdits=nil;WideCards=nil;WideChildren=nil;WideNativeBackground=nil;WidePath=nil;WideCell=nil;
    for(NSDictionary *e in edits.reverseObjectEnumerator){
        UIView *v=e[@"v"];
        if(CGAffineTransformEqualToTransform(v.transform,[e[@"t"] CGAffineTransformValue]))
            v.transform=CGAffineTransformIdentity;
        if(v.superview==e[@"p"]&&MCDPairRectEqual(v.bounds,[e[@"b"] CGRectValue])&&
           MCDPairPointEqual(v.center,[e[@"new"] CGPointValue]))v.center=[e[@"old"] CGPointValue];
    }
}
static BOOL WideSame(UITableView *t,UITableViewCell *cell,NSIndexPath *path){
    if(!WideWanted()||!cell||cell!=WideCell||![path isEqual:WidePath]||MCDTableForCell(cell)!=t||
       ![WideCards[0].subviews isEqualToArray:WideChildren])return NO;
    for(NSUInteger k=0;k<3;k++){
        UIView *v=WideCards[k];
        if(v.superview!=cell.contentView||!MCDHasTap(v)||!MCDPairHasName(v,k)||v.hidden!=(k!=0))return NO;
        if(k){
            MCDLab13HiddenRecord *r=[MCDHiddenRecords objectForKey:v];
            if(r.table!=t||r.cell!=cell||![r.path isEqual:path]||!MCDVisualStillOwned(v))return NO;
        }
    }
    for(NSDictionary *e in WideEdits){
        UIView *v=e[@"v"];
        if(v.superview!=e[@"p"]||!MCDPairAnchor(v)||!MCDPairRectEqual(v.bounds,[e[@"b"] CGRectValue])||
           !MCDPairPointEqual(v.center,[e[@"new"] CGPointValue])||
           !CGAffineTransformEqualToTransform(v.transform,[e[@"t"] CGAffineTransformValue]))return NO;
    }
    return YES;
}
// V40: restore owned visual geometry when the same native cell is
// temporarily reset by its layout. Never match a new/reused card by index.
static BOOL WideRepairBusy;
static BOOL WideRepairExact(UITableView *t,UITableViewCell *cell,NSIndexPath *path){
    if(WideRepairBusy||!WideWanted()||WideCards.count!=3||!WideEdits.count||!cell||cell!=WideCell||
       !path||![path isEqual:WidePath]||MCDTableForCell(cell)!=t||
       ![WideCards[0].subviews isEqualToArray:WideChildren])return NO;
    for(NSUInteger k=0;k<3;k++){
        UIView *v=WideCards[k];
        if(v.superview!=cell.contentView||!MCDHasTap(v)||!MCDPairHasName(v,k)||(k==0&&v.hidden))return NO;
        if(k){
            MCDLab13HiddenRecord *r=[MCDHiddenRecords objectForKey:v];
            if(r.table!=t||r.cell!=cell||![r.path isEqual:path]||!MCDVisualStillOwned(v)||
               ![[MCDMyHidden objectForKey:v] isEqual:@(k)])return NO;
        }
    }
    for(NSDictionary *e in WideEdits){
        UIView *v=e[@"v"];CGAffineTransform tr=[e[@"t"] CGAffineTransformValue];
        if(v.superview!=e[@"p"]||!MCDPairAnchor(v)||!MCDPairRectEqual(v.bounds,[e[@"b"] CGRectValue])||
           (!MCDPairPointEqual(v.center,[e[@"new"] CGPointValue])&&!MCDPairPointEqual(v.center,[e[@"old"] CGPointValue]))||
           (!CGAffineTransformEqualToTransform(v.transform,tr)&&!CGAffineTransformIsIdentity(v.transform)))return NO;
    }
    WideRepairBusy=YES;
    @try{
        [UIView performWithoutAnimation:^{
            for(NSUInteger k=1;k<3;k++)if(!WideCards[k].hidden)WideCards[k].hidden=YES;
            for(NSDictionary *e in WideEdits){
                UIView *v=e[@"v"];CGAffineTransform tr=[e[@"t"] CGAffineTransformValue];
                if(!CGAffineTransformEqualToTransform(v.transform,tr))v.transform=tr;
                CGPoint c=[e[@"new"] CGPointValue];if(!MCDPairPointEqual(v.center,c))v.center=c;
            }
        }];
    }@finally{WideRepairBusy=NO;}
    return WideSame(t,cell,path);
}
// V30: local shape-only diagnostics, never user content or account data.
static NSString *WidePart(UIView *v){
    if(!v)return @"无";
    NSString *kind=[v isKindOfClass:UIImageView.class]?@"图":
        [v isKindOfClass:UILabel.class]?@"字":
        [v isKindOfClass:UIControl.class]?@"控":
        [v isMemberOfClass:UIView.class]?@"层":@"其他";
    return [NSString stringWithFormat:@"%@%.0fx%.0f i%d g%lu n%lu",kind,v.bounds.size.width,v.bounds.size.height,
            (int)v.userInteractionEnabled,(unsigned long)v.gestureRecognizers.count,(unsigned long)v.subviews.count];
}
static void WideReject(NSString *why,UIView *v){
    // All callers use fixed reason prefixes (H1/C2/etc), not app text.
    if(why.length>=2)MCDLogRecord(@"mine_badge_reject",v,[why characterAtIndex:0],[why characterAtIndex:1]-'0',0,YES);
    WideStatus=v?[NSString stringWithFormat:@"%@ %@",why,WidePart(v)]:why;
}
static BOOL WideClearSpan(UIView *parent,UIView *a,UIView *b,UIView *c,CGRect span){
    if(!parent||a.superview!=parent||b.superview!=parent||c.superview!=parent){
        WideReject(@"G3 三卡父行改变",nil);return NO;
    }
    NSArray<UIView *> *views=parent.subviews;
    BOOL valid=YES;
    NSMutableString *report=[NSMutableString string];
    CGFloat eps=1.0/MAX(1.0,parent.window.screen.scale);
    CGRect row=parent.bounds;
    CGRect cover=CGRectUnion(span,CGRectUnion([b convertRect:b.bounds toView:parent],
                                             [c convertRect:c.bounds toView:parent]));
    SEL inputs[]={@selector(hitTest:withEvent:),@selector(pointInside:withEvent:),
        @selector(touchesBegan:withEvent:),@selector(touchesMoved:withEvent:),
        @selector(touchesEnded:withEvent:),@selector(touchesCancelled:withEvent:)};
    for(UIView *v in views){
        if(v==a||v==b||v==c||v.hidden||v.alpha<=.01)continue;
        CGRect f=[v convertRect:v.bounds toView:parent];
        if(!CGRectIntersectsRect(cover,f))continue;
        // UIKit hit testing belongs to views. Drawing-only CALayers stay untouched.
        BOOL input=[v isKindOfClass:UIControl.class]||[v isKindOfClass:UIScrollView.class]||
            [v isKindOfClass:UILabel.class]||v.isAccessibilityElement||v.isFirstResponder||
            v.gestureRecognizers.count||v.interactions.count||v.subviews.count;
        BOOL custom=NO;
        for(NSUInteger i=0;v.userInteractionEnabled&&i<sizeof(inputs)/sizeof(inputs[0]);i++){
            if(class_getMethodImplementation(object_getClass(v),inputs[i])!=
               class_getMethodImplementation(UIView.class,inputs[i])){custom=YES;break;}
        }
        BOOL transform=!CATransform3DIsIdentity(parent.layer.sublayerTransform)||
                       !CATransform3DIsIdentity(v.layer.transform);
        BOOL geometry=fabs(row.size.width-440)<1&&fabs(row.size.height-195)<1&&
            fabs(f.size.width-row.size.width)<1&&fabs(f.size.width-440)<1&&
            v.superview==parent&&fabs(CGRectGetMinX(f)-CGRectGetMinX(row))<=eps&&
            fabs(CGRectGetMaxX(f)-CGRectGetMaxX(row))<=eps&&
            CGRectContainsRect(CGRectInset(row,-eps,-eps),cover)&&
            CGRectContainsRect(CGRectInset(f,-eps,-eps),cover);
        NSUInteger back=[views indexOfObjectIdenticalTo:v];
        BOOL behind=YES,zOK=YES;
        for(UIView *card in @[a,b,c]){
            NSUInteger front=[views indexOfObjectIdenticalTo:card];
            if(front==NSNotFound||back>=front)behind=NO;
            if(!(v.layer.zPosition<=card.layer.zPosition))zOK=NO;
        }
        BOOL pass=behind&&zOK&&geometry&&!transform&&!input&&!custom;
        if(!pass)valid=NO;
        [report appendFormat:@" #%lu %.1f,%.1f %.1fx%.1f %@%@%@%@%@%@%@",
            (unsigned long)back,f.origin.x,f.origin.y,f.size.width,f.size.height,
            behind?@"后":@"前F",zOK?@"":@"高Z",geometry?@"":@"范围R",
            transform?@"变换T":@"",input?@"交互I":@"",custom?@"触摸C":@"",pass?@"✓":@""];
    }
    if(!valid)WideReject([NSString stringWithFormat:@"G3 需y%.1f–%.1f%@",
        CGRectGetMinY(cover),CGRectGetMaxY(cover),report],nil);
    return valid;
}
static BOOL WideHits(UIWindow *w){
    UIView *card=WideCards.firstObject;
    if(!w||!MCDLive(card,w)){WideReject(@"H1 卡片不可见",card);return NO;}
    CGRect f=MCDRect(card,w),row=MCDRect(WideCell,w);
    if(!MCDNearRect(f,row,18,44,405,147)){WideReject(@"H2 整行几何未匹配",card);return NO;}
    if(!CGRectContainsRect(w.bounds,f)){WideReject(@"H3 卡片离屏",card);return NO;}
    UIView *parent=WideCell.contentView;
    if(!WideClearSpan(parent,card,WideCards[1],WideCards[2],[card convertRect:card.bounds toView:parent]))return NO;
    for(int i=0;i<5;i++){
        CGPoint p=CGPointMake(f.origin.x+f.size.width*(.1+.2*i),CGRectGetMidY(f));
        if(!CGRectContainsPoint(card.bounds,[card convertPoint:p fromView:w])){WideReject(@"H4 原生坐标未命中",card);return NO;}
        if(!MCDInside([w hitTest:p withEvent:nil],card)){WideReject(@"H5 窗口命中未通过",card);return NO;}
    }
    return YES;
}
static void WideApply(UIWindow *w,UITableView *t,NSDictionary<NSNumber *,UIView *> *targets){
    if(!WideWanted()){WideRestore();WideStatus=@"保留各卡原始布局";return;}
    UIView *a=targets[@0],*b=targets[@1],*c=targets[@2];
    if(WideCards){
        if(a==WideCards[0]&&b==WideCards[1]&&c==WideCards[2]){WideDress(a,YES);return;}
        MCDLogRecord(@"badge_restore_replaced",WideCell,a==WideCards[0],b==WideCards[1],c==WideCards[2],NO);
        WideRestore();
        // New fully verified cards can be installed on this same stable pass.
    }
    if(CACurrentMediaTime()<WideRetry)return;
    if(!MCDCanRelayout(t)){if([WideStatus isEqualToString:@"等待原生三卡行"])WideReject(@"T0 表格忙，等待",nil);return;}
    if(!a||!b||!c){WideReject([NSString stringWithFormat:@"T1 三卡匹配 %d%d%d",a!=nil,b!=nil,c!=nil],nil);return;}
    if(a.hidden||!MCDHasTap(a)){WideReject(@"T2 徽章隐藏或无原生单击",a);return;}
    if(!MCDVisualBound(b)||!MCDVisualBound(c)){WideReject(@"T3 奖品/钱包隐藏绑定失效",!MCDVisualBound(b)?b:c);return;}
    if(!MCDPairIdentity(a)||!MCDPairIdentity(b)||!MCDPairIdentity(c)){WideReject(@"G1 卡片已有未知变换",!MCDPairIdentity(a)?a:!MCDPairIdentity(b)?b:c);return;}
    UITableViewCell *cell=MCDCell(a);
    if(!cell||MCDTableForCell(cell)!=t||a.superview!=cell.contentView||b.superview!=a.superview||c.superview!=a.superview){WideReject(@"T4 三卡父级不匹配",a);return;}
    if(a.subviews.count>12){WideReject(@"C0 子层过多",a);return;}
    NSIndexPath *path=[t indexPathForCell:cell];if(!path){WideReject(@"T5 行绑定失效",a);return;}
    CGRect span=CGRectUnion(a.frame,c.frame);
    CGFloat scale=span.size.width/a.bounds.size.width;
    if(!isfinite(scale)||scale<3||scale>3.35||!CGRectContainsRect(cell.contentView.bounds,span)){WideReject(@"G2 原生三卡跨度异常",a);return;}
    if(!WideClearSpan(cell.contentView,a,b,c,span))return;
    NSMutableArray *edits=[NSMutableArray array];NSUInteger bg=0,icon=0,title=0;
    UIImageView *nativeBackground=nil;
    NSArray *children=[a.subviews copy];
    for(UIView *v in [@[a] arrayByAddingObjectsFromArray:children]){
        if(!MCDPairIdentity(v)){WideReject(@"C1 子层未知变换",v);return;}
        CGPoint p=v.center;
        if(v==a)p.x=CGRectGetMidX(span);
        else{
            if(v.gestureRecognizers.count||[v isKindOfClass:UIControl.class]||(v.userInteractionEnabled&&v.subviews.count)){
                WideReject(@"C2 独立交互层",v);return;
            }
            if([v isKindOfClass:UIImageView.class]){
                CGRect q=MCDRect(v,w);
                if(fabs(q.size.width-128)<5&&fabs(q.size.height-147)<5){
                    if(!MCDNearRect(q,MCDRect(cell,w),18,44,128,147)){WideReject(@"C3 背景偏移",v);return;}
                    nativeBackground=(UIImageView *)v;bg++;continue;
                }
                if(fabs(q.size.width-76)<5&&fabs(q.size.height-76)<5)icon++;
                else if(v.bounds.size.width>24||v.bounds.size.height>24){WideReject(@"C4 未识别图层",v);return;}
            }else if([v isKindOfClass:UILabel.class]){
                if([MCDTitle(v) isEqualToString:MCDMyLabels()[0]])title++;
            }else{WideReject(@"C5 未识别子层",v);return;}
            CGFloat mid=CGRectGetMidX(a.bounds);
            p.x=mid+(p.x-mid)/scale;
        }
        CGAffineTransform tr=CGAffineTransformMakeScale(v==a?scale:1/scale,1);
        [edits addObject:@{@"v":v,@"p":v.superview,@"b":[NSValue valueWithCGRect:v.bounds],
            @"old":[NSValue valueWithCGPoint:v.center],@"new":[NSValue valueWithCGPoint:p],
            @"t":[NSValue valueWithCGAffineTransform:tr]}];
    }
    if(bg!=1||icon!=1||title!=1){WideReject([NSString stringWithFormat:@"C6 图文计数 %lu/%lu/%lu",(unsigned long)bg,(unsigned long)icon,(unsigned long)title],nil);return;}
    WideCards=@[a,b,c];WideCell=cell;WidePath=path;WideChildren=children;WideEdits=edits;WideNativeBackground=nativeBackground;
    [UIView performWithoutAnimation:^{
        for(NSDictionary *e in edits){
            UIView *v=e[@"v"];v.transform=[e[@"t"] CGAffineTransformValue];v.center=[e[@"new"] CGPointValue];
        }
        BOOL same=WideSame(t,cell,path);
        if(!same)WideReject(@"R1 应用后原生结构变化",nil);
        if(!same||!WideHits(w)){
            WideRestore();WideRetry=CACurrentMediaTime()+(MCDMineObservationActive?0.12:1.5);
        }else{WideStatus=@"原生徽章卡五点命中通过";WideDress(a,YES);MCDLogRecord(@"mine_badge_applied",cell,0,0,0,NO);}
    }];
}
static void MCDSavePreferences(void);
static UITabBarController *MCDEntryContext(UIWindow *w,UIViewController *top);
#include "MCDSkin.inc"
static BOOL MCDMyVisualEligible(UITableView *table,NSUInteger kind,UIView *v) {
    if(!mcd_my_hide_kind_allowed(kind)||![MCDMyEnabled containsIndex:kind])return NO;
    if(kind<5)return YES;
    UITableViewCell *cell=MCDCell(v);
    if(kind==17&&cell&&v==cell.contentView&&MCDTableForCell(cell)==table&&MCDMineVisualContext(table.window,table)){
        // Full native coupon proof is sufficient for a visual-only hide
        // while its actual 140-point row is still waiting to collapse.
        if(MCDMyCouponShape(table.window,cell))return YES;
        MCDLab13HiddenRecord *record=[MCDHiddenRecords objectForKey:v];
        if(record.cell==cell&&record.table==table&&[[MCDMyHidden objectForKey:v] isEqual:@17]&&
           MCDVisualStillOwned(v)&&MCDMyRawMatches(cell,17))return YES;
    }
    if(!MCDMyDelegate||![MCDMyDelegate validForCallbacks:table])return NO;
    NSIndexPath *path=cell?[table indexPathForCell:cell]:nil;
    return path&&[MCDMyDelegate.hiddenPaths containsObject:path]&&
        [MCDMyDelegate.mapping[path] unsignedIntegerValue]==kind&&
        MCDMyRawMatches(cell,kind)&&CGRectGetHeight(cell.bounds)<=2.0;
}
static __weak UIViewController *MCDRetainedMineRoot;
static __weak UIViewController *MCDRetainedHomeRoot,*MCDRetainedHomeContainer,*MCDRetainedMineContainer;
// Recheck the original wide pair even when its text and path have not
// changed. Only repair the plugin-owned hidden bit here. The ordinary
// external pass still owns all expansion and five-point hit validation.
static BOOL MCDPairReviewVisual(UITableView *table,UITableViewCell *cell,NSIndexPath *path){
    UIView *other=MCDPairHidden,*kept=MCDPairExpanded;
    if(!other||!kept||!cell||cell!=MCDPairCell||!table||!path)return NO;
    NSUInteger k=MCDPairExpandedKind==3?4:3;
    MCDLab13HiddenRecord *r=[MCDHiddenRecords objectForKey:other];
    BOOL exact=r&&r.cell==cell&&r.table==table&&[r.path isEqual:path]&&[MCDPairPath isEqual:path]&&
        [MCDMyEnabled containsIndex:k]&&![MCDMyEnabled containsIndex:MCDPairExpandedKind]&&
        [[MCDMyHidden objectForKey:other] isEqual:@(k)]&&MCDVisualStillOwned(other)&&
        kept.superview==MCDPairParent&&other.superview==MCDPairParent&&MCDCell(kept)==cell&&
        MCDPairHasName(kept,MCDPairExpandedKind)&&MCDPairHasName(other,k)&&MCDHasTap(kept)&&MCDHasTap(other);
    BOOL intact=exact&&MCDPairChangedViews.count>0&&(!MCDPairDivider||MCDPairDivider.hidden);
    for(NSUInteger i=0;intact&&i<MCDPairChangedViews.count;i++){
        UIView *v=MCDPairChangedViews[i];
        intact=v.superview==(i==0?MCDPairParent:kept)&&MCDPairRectEqual(v.bounds,[MCDPairBounds[i] CGRectValue])&&
            CGAffineTransformEqualToTransform(v.transform,[MCDPairTransforms[i] CGAffineTransformValue])&&
            MCDPairPointEqual(v.center,[MCDPairNewCenters[i] CGPointValue]);
    }
    MCDPairVisual action=mcd_pair_visual(exact,other.hidden,intact);
    if(action==MCD_PAIR_RECHECK)return NO;
    if(action==MCD_PAIR_REHIDE)other.hidden=YES;
    if(action!=MCD_PAIR_KEEP)MCDMarkEndpointDirty(MCDRetainedMineRoot);
    return YES;
}
// V50 unified Mine visual-mutation context. READY presenter, or a plain
// tab transition on the explicitly retained selected Mine root, may hide
// exact-shape cards. Modal, keyboard, background, sensitive page and
// assistive modes never may. Height callbacks keep their read-only
// snapshot exception and do not use this gate.
static BOOL MCDMineOwnershipChanged(UITableView *native){
    return native&&((MCDMineScopedTable&&MCDMineScopedTable!=native)||
                   (MCDMyDelegate.table&&MCDMyDelegate.table!=native));
}
static void MCDMineResetOwnership(UIViewController *root){
    if(MCDMineRebinding)return;
    UITableView *oldScope=MCDMineScopedTable;
    MCDLab14MyDelegate *oldProxy=MCDMyDelegate;
    if(!oldScope&&!oldProxy)return;
    // This may be called during UIKit's native layout/appearance.
    // Synchronously deny old visual/height callbacks, but never perform
    // structural teardown inside that callback; defer it exactly once.
    MCDMineRebinding=YES;
    NSUInteger generation=++MCDMineRebindGeneration;
    if(oldProxy)oldProxy.invalid=YES;
    __weak UIViewController *pending=root;
    dispatch_async(dispatch_get_main_queue(),^{
        if(generation!=MCDMineRebindGeneration||!MCDMineRebinding)return;
        UIViewController *expected=pending;
        @try{
            // Released old references do not cancel full visual cleanup;
            // a newer, different owner may never be cleaned by this block.
            BOOL oldOrReleased=(!MCDMineScopedTable||MCDMineScopedTable==oldScope)&&
                (!MCDMyDelegate||MCDMyDelegate==oldProxy);
            if(expected&&expected==MCDRetainedMineRoot&&oldOrReleased){
                MCDMineShieldReset();MCDRestoreMy();
            }
        }@finally{if(generation==MCDMineRebindGeneration)MCDMineRebinding=NO;}
        MCDMarkEndpointDirty(expected);
    });
}
static BOOL MCDMineVisualOwnerCurrent(UIViewController *root,UITableView *table){
    if(MCDMineRebinding||!root||!table)return NO;
    UITableView *native=MCDMineNativeTablePointer(root,NULL);
    if(native&&native!=table){
        if(MCDMineOwnershipChanged(native))MCDMineResetOwnership(root);
        else MCDMarkEndpointDirty(root);
        return NO;
    }
    return !MCDMineOwnershipChanged(table);
}
static BOOL MCDMineVisualContext(UIWindow *w,UITableView *table){
    UIViewController *mine=MCDRetainedMineRoot;
    if(!w||!table||!mine||MCDMineRebinding||MCDArmed||MCDKeyboard||table.window!=w||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning()||
       MCDSensitiveController(mine)||!MCDInside(table,mine.viewIfLoaded))return NO;
    if(!MCDSafeEndpointRoot(w,mine)||!MCDMineVisualOwnerCurrent(mine,table))return NO;
    MCDPresenterReason reason=MCD_PRESENTER_READY;
    UIViewController *top=MCDDiagnosticPresenterWithReason(w,&reason);
    if(top==mine)return YES;
    return mcd_presenter_visual_allowed(reason,YES,NO)&&MCDTop(w.rootViewController)==mine;
}
// Early only: hide cards with the full exact visual shape and rows that
// already have a validated collapse mapping. No structural changes, no
static void MCDPreDisplayMyCell(UIWindow *w,UITableView *table,UITableViewCell *cell,NSIndexPath *path){
    if(!w||!table||!cell||!path||!MCDMyEnabled.count||!MCDMineVisualContext(w,table))return;
    if(WideRepairBusy)return;
    if(WideCards&&cell==WideCell){
        BOOL same=WideSame(table,cell,path);
        BOOL repaired=!same&&WideRepairExact(table,cell,path);
        if(same||repaired){
            WideDress(WideCards.firstObject,YES);
            if(repaired||WideNeedsPaint)MCDMarkEndpointDirty(MCDRetainedMineRoot);
            return;
        }
        MCDLogRecord(@"badge_restore_predisplay",cell,path.section,path.row,0,NO);
        WideRestore();
    }
    if(MCDPairExpanded&&MCDPairCell==cell){
        // Preserve a still-matched V24 wide card; undo owned transforms if
        // UIKit recycled this very cell for a different row/content.
        if(MCDPairReviewVisual(table,cell,path))return;
        MCDRestoreMyPair();
    }
    if(!MCDMyHidden)MCDMyHidden=[NSMapTable weakToStrongObjectsMapTable];
    NSMutableDictionary<NSNumber *,UIView *> *targets=[NSMutableDictionary dictionary];
    NSMutableSet<NSNumber *> *ambiguous=[NSMutableSet set];
    NSNumber *expected=MCDMyDelegate.mapping[path];
    if([MCDMyEnabled containsIndex:17]&&MCDMyCouponShape(w,cell)){
        MCDMyAdd(targets,ambiguous,17,cell.contentView);
        MCDLogRecord(@"mine_coupon_predisplay",cell,path.section,path.row,cell.contentView.hidden,YES);
    }else if(MCDMyDelegate&&[MCDMyDelegate validForCallbacks:table]&&expected&&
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
        if([MCDMyEnabled containsIndex:kind.unsignedIntegerValue]){
            MCDMineEarlyFormalize(v);
            BOOL previouslyBound=MCDVisualBound(v),wasVisible=!v.hidden;
            if(MCDVisualHideAtPath(v,cell,table,path)){
                [MCDMyHidden setObject:kind forKey:v];
                if(!previouslyBound)MCDLogRecord(@"mine_item_hide",v,kind.unsignedIntegerValue,wasVisible,0,NO);
                if(kind.unsignedIntegerValue==1)MCDColdMark(&MCDColdPrize);
                if(kind.unsignedIntegerValue==2)MCDColdMark(&MCDColdWallet);
            }
        }
    }];
    if((![MCDMyEnabled containsIndex:1]||MCDVisualBound(targets[@1]))&&
       (![MCDMyEnabled containsIndex:2]||MCDVisualBound(targets[@2]))&&
       ([MCDMyEnabled containsIndex:1]||[MCDMyEnabled containsIndex:2]))
        MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_HIDDEN);
    // First verified badge row: request existing outer before-waiting
    // binding immediately instead of waiting for the 350ms fallback.
    if(WideWanted()&&targets[@0]&&targets[@1]&&targets[@2]&&MCDRetainedMineRoot)
        MCDMarkEndpointDirty(MCDRetainedMineRoot);
}
// V50: discover the unique attached Mine table by real ownership alone,
// before any card shape is complete and whether or not the row-height
// proxy will ever install (e.g. only prize/wallet hiding is enabled).
// Observation forwards every original IMP; hiding still needs exact shape.
static BOOL MCDObserveMineTable(UIWindow *w,UIViewController *root,UITableView *known){
    if(!w||!root||root!=MCDRetainedMineRoot||MCDMineRebinding||!MCDMyEnabled.count||!root.viewIfLoaded)return NO;
    UITableView *native=MCDMineNativeTablePointer(root,NULL);
    if(MCDMineOwnershipChanged(native)){
        MCDMineResetOwnership(root);return NO;
    }
    UITableView *table=known;
    if(!table){
        NSMutableArray<UITableView *> *tables=[NSMutableArray array];NSUInteger budget=3000;
        MCDMineTables(root,w,tables,&budget);
        if(!budget||tables.count!=1)return NO;
        table=tables.firstObject;
    }
    if(native&&native!=table)return NO;
    if(MCDMineOwnershipChanged(table)){
        MCDMineResetOwnership(root);return NO;
    }
    UITableView *existing=MCDMineScopedTable;
    if(existing){
        if(existing==table&&MCDMineScopedIdentity(existing)&&
           MCDInside(existing,root.viewIfLoaded)&&existing.window==w){
            MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_TABLE);MCDMineShieldBegin(existing,NO);return YES;
        }
        MCDMineResetOwnership(root);return NO;
    }
    id<UITableViewDelegate> original=table.delegate==MCDMyDelegate?
        MCDMyDelegate.original:table.delegate;
    if(!table.dataSource||!original||table.window!=w||table==MCDHomeScopedTable||
       !MCDInside(table,root.viewIfLoaded)||
       (object_getClass(table)!=UITableView.class&&
        !(object_getClass(table)==MCDScopedTableClass&&table==MCDMyDelegate.table)))return NO;
    if(object_getClass(table)==UITableView.class&&!MCDInstallScopedObservation(table))return NO;
    MCDMineScopedTable=table;MCDMineScopedSource=table.dataSource;MCDMineScopedDelegate=original;
    MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_TABLE);
    MCDMineShieldBegin(table,NO);
    return YES;
}
static BOOL MCDMineLayoutBusy=NO;
// After the confirmed Mine table's original layoutSubviews returns, only
// revalidate its already attached cells. Exact right cards may be
// provisionally hidden in this same layout pass; Wide expansion and all
// structural row-height work stay in the external stable stage.
static void MCDMineLayoutReview(UITableView *t){
    if(!t||t!=MCDMineScopedTable||MCDMineLayoutBusy||!NSThread.isMainThread||
       MCDUpdatingHeights||!MCDMyEnabled.count)return;
    UIWindow *w=t.window;
    if(!w||!MCDMineVisualContext(w,t))return;
    if(!MCDMineScopedIdentity(t)){MCDMineResetOwnership(MCDRetainedMineRoot);return;}
    MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_LAYOUT);
    MCDMineLayoutBusy=YES;
    @try{
        NSArray *views=t.subviews;
        if(views.count>96){MCDReleaseMineEarly();return;}
        NSMutableDictionary<NSNumber *,UIView *> *targets=[NSMutableDictionary dictionary];
        NSMutableSet<NSNumber *> *ambiguous=[NSMutableSet set];
        for(UIView *v in views){
            if(![v isKindOfClass:UITableViewCell.class]||!MCDLive(v,w)||
               !CGRectIntersectsRect(v.frame,t.bounds))continue;
            UITableViewCell *cell=(UITableViewCell *)v;
            if([MCDMyEnabled containsIndex:17]&&MCDMyCouponShape(w,cell)){
                MCDMyAdd(targets,ambiguous,17,cell.contentView);
                MCDLogRecord(@"mine_coupon_layout",cell,(NSInteger)llround(cell.bounds.size.height),cell.contentView.hidden,0,YES);
            }else MCDMyCards(w,(UITableViewCell *)v,targets,ambiguous);
        }
        if(targets[@0]||targets[@1]||targets[@2])MCDMineScopedVerified=YES;
        NSMutableSet<UIView *> *desired=[NSMutableSet set];
        for(NSNumber *key in @[@0,@1,@2,@17]){
            NSUInteger kind=key.unsignedIntegerValue;
            UIView *v=targets[key];
            if(v&&[MCDMyEnabled containsIndex:kind])[desired addObject:v];
        }
        for(UIView *v in MCDMineEarlyHidden.allObjects){
            if([desired containsObject:v])continue;
            [MCDMineEarlyHidden removeObject:v];
            if(v.hidden&&![MCDHiddenRecords objectForKey:v])v.hidden=NO;
        }
        for(NSNumber *key in @[@0,@1,@2,@17]){
            NSUInteger kind=key.unsignedIntegerValue;
            UIView *v=targets[key];
            if(!v||![MCDMyEnabled containsIndex:kind])continue;
            if(MCDVisualBound(v)){[MCDMineEarlyHidden removeObject:v];continue;}
            if(v.hidden&&![MCDMineEarlyHidden containsObject:v])continue; // native-hidden: not ours
            if(!v.hidden){
                if(kind&&MCDDiagMs[MCD_DIAG_MINE][MCD_DIAG_HIDDEN])
                    MCDDiagNoteReexposed(MCD_DIAG_MINE);
                if(!MCDMineEarlyHidden)MCDMineEarlyHidden=[NSHashTable weakObjectsHashTable];
                [MCDMineEarlyHidden addObject:v];
                v.hidden=YES;
            }
        }
        if((![MCDMyEnabled containsIndex:1]||targets[@1].hidden)&&
           (![MCDMyEnabled containsIndex:2]||targets[@2].hidden)&&
           ([MCDMyEnabled containsIndex:1]||[MCDMyEnabled containsIndex:2])&&
           (targets[@1]||targets[@2]))
            MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_HIDDEN);
        if(WideWanted()&&targets[@0]&&targets[@1]&&targets[@2]&&MCDRetainedMineRoot)
            MCDMarkEndpointDirty(MCDRetainedMineRoot);
    }@finally{MCDMineLayoutBusy=NO;}
}
static void MCDApplyMy(UIWindow *w,UIViewController *top) {
    if(MCDMineRebinding)return;
    if (!MCDMyEnabled.count || !MCDIsMine(top)) { MCDRestoreMy(); return; }
    NSMutableArray<UITableView *> *tables=[NSMutableArray array]; NSUInteger budget=3000;
    MCDMineTables(top,w,tables,&budget);
    if (!budget || tables.count!=1) {
        if(MCDMineOwnershipChanged(MCDMineNativeTablePointer(top,NULL))){
            MCDMineResetOwnership(top);return;
        }
        MCDLogRecord(@"mine_table_reject",top,tables.count,budget?0:1,0,YES);
        WideRestore();
        if(!MCDMyDelegate||!MCDInside(MCDMyDelegate.table,top.viewIfLoaded)||
           ![MCDMyDelegate validIdentity:MCDMyDelegate.table])MCDRestoreMy();
        return;
    }
    UITableView *table=tables[0];
    if(!MCDObserveMineTable(w,top,table))return;
    if(WideCards&&(!WideCell||MCDTableForCell(WideCell)!=table||![table.visibleCells containsObject:WideCell])){
        MCDLogRecord(@"badge_restore_not_visible",WideCell,WideCell!=nil,MCDTableForCell(WideCell)==table,0,NO);
        WideRestore();
    }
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
    if(WideCards){
        NSIndexPath *path=WideCell?[table indexPathForCell:WideCell]:nil;
        BOOL intact=WideCell&&WideSame(table,WideCell,path);
        BOOL repaired=!intact&&WideCell&&WideRepairExact(table,WideCell,path);
        BOOL hits=(intact||repaired)&&WideHits(w);
        if(!hits){MCDLogRecord(@"badge_restore_layout",WideCell,intact,repaired,hits,NO);WideRestore();}
    }
    NSMutableDictionary<NSNumber *,UIView *> *targets=[NSMutableDictionary dictionary];
    NSMutableSet<NSNumber *> *ambiguous=[NSMutableSet set];
    for (UITableViewCell *cell in tables[0].visibleCells) {
        if(WideCards&&cell==WideCell){
            for(NSUInteger k=0;k<3;k++)MCDMyAdd(targets,ambiguous,k,WideCards[k]);
            continue;
        }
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
            NSInteger why=(targets[kind]!=v?1:0)|(!MCDMyVisualEligible(tables[0],kind.unsignedIntegerValue,v)?2:0)|(!MCDVisualBound(v)?4:0);
            MCDLogRecord(@"mine_item_restore",v,kind.unsignedIntegerValue,why,v.hidden,NO);
            MCDVisualRestore(v); [MCDMyHidden removeObjectForKey:v];
        }
    }
    [targets enumerateKeysAndObjectsUsingBlock:^(NSNumber *kind,UIView *v,__unused BOOL *stop){
        if(MCDMyVisualEligible(tables[0],kind.unsignedIntegerValue,v) && ![MCDMyHidden objectForKey:v]) {
            MCDMineEarlyFormalize(v);
            if(!v.hidden&&MCDVisualHide(v)){
                [MCDMyHidden setObject:kind forKey:v];
                MCDLogRecord(@"mine_item_hide",v,kind.unsignedIntegerValue,0,0,NO);
                if(kind.unsignedIntegerValue==1)MCDColdMark(&MCDColdPrize);
                if(kind.unsignedIntegerValue==2)MCDColdMark(&MCDColdWallet);
            }
        }
    }];
    if((![MCDMyEnabled containsIndex:1]||MCDVisualBound(targets[@1]))&&
       (![MCDMyEnabled containsIndex:2]||MCDVisualBound(targets[@2]))&&
       ([MCDMyEnabled containsIndex:1]||[MCDMyEnabled containsIndex:2]))
        MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_HIDDEN);
    MCDApplyMyPair(w,targets); WideApply(w,table,targets);MCDApplyMyBottomFill(tables[0]);
    if(WideCards&&!MCDDiagMs[MCD_DIAG_MINE][MCD_DIAG_CLICKABLE]&&WideHits(w))MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_CLICKABLE);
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
static BOOL MCDParkRetainedChild(UIWindow *w);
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
    // V41: hide the floating recovery button when a genuine settings
    // entry is bound. Native gestures and SwiftUI's own exclusive Mine
    // long press are separate; do not mistake a visible panel for a
    // bound entry. Keep the emergency route only on a valid root with
    // no confirmed long-press entry, so settings can always be recovered.
    BOOL bound=NO;
    if(mine&&mine==MCDStandalonePanel){
        bound=MCDStandaloneContext(w,top)&&[MCDStandaloneHost isGlassFallback]&&
            [MCDStandaloneHost respondsToSelector:@selector(setSettingsAction:)]&&
            MCDKind(MCDStandaloneTitles.lastObject)==MCD_MINE;
    }else if(mine){
        bound=mine==MCDMineControl&&MCDMinePress&&MCDMinePress.enabled&&
            MCDMinePress.view==mine&&MCDMinePress.delegate==MCDEntryTarget&&
            [mine.gestureRecognizers containsObject:MCDMinePress]&&mine.userInteractionEnabled&&MCDLive(mine,w);
    }
    if(!tabs || !mcd_recovery_needed(bound,tabs.selectedIndex==tabs.viewControllers.count-1,MCDTwoTabEnabled||MCDStandaloneEnabled)){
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
static UIViewController *MCDFirstTabRoot(UIViewController *entry){
    return [entry isKindOfClass:UINavigationController.class]?((UINavigationController *)entry).viewControllers.firstObject:entry;
}
// V27. An authorized Home <-> Mine choice gets one short, non-interactive
// visual repair window. The link itself is the generation token. Never use
// these callbacks to discover rows, change layout, or mutate navigation.
static CADisplayLink *MCDGuardLink;
static __weak UIWindow *MCDGuardWindow;
static NSUInteger MCDGuardFrom,MCDGuardTo;
static CFTimeInterval MCDGuardStart;
static unsigned MCDGuardTicks;
static BOOL MCDGuardBusy,MCDGuardCommitted;
static void MCDGuardStop(void){
    [MCDGuardLink invalidate];MCDGuardLink=nil;MCDGuardWindow=nil;
    MCDGuardTicks=0;MCDGuardCommitted=NO;
}
static BOOL MCDGuardRootMatches(UIViewController *entry,UIViewController *root){
    if(!entry||!root||MCDFirstTabRoot(entry)!=root||entry.presentedViewController||
       root.presentedViewController||root.isBeingDismissed||MCDSensitiveController(root))return NO;
    return ![entry isKindOfClass:UINavigationController.class]||
        ((UINavigationController *)entry).topViewController==root;
}
static BOOL MCDGuardContext(UIWindow *w){
    UITabBarController *tabs=MCDRetainedTabRoots;
    if(!w||!w.isKeyWindow||w.hidden||w!=MCDGuardWindow||!tabs||tabs!=MCDStandaloneOwner||
       !MCDStandaloneEnabled||!MCDStandalonePanel||MCDStandalonePanel.superview!=tabs.viewIfLoaded||
       tabs.viewIfLoaded.window!=w||tabs.presentedViewController||MCDArmed||MCDKeyboard||MCDMenuPending||
       MCDSettings.presentingViewController||MCDSettings.isBeingPresented||MCDSettings.isBeingDismissed||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning()||
       !MCDStandaloneModel(tabs)||!mcd_endpoint_switch(tabs.viewControllers.count,MCDGuardFrom,MCDGuardTo)||
       (tabs.selectedIndex!=MCDGuardTo&&(MCDGuardCommitted||tabs.selectedIndex!=MCDGuardFrom))||
       tabs.viewControllers.firstObject!=MCDRetainedHomeContainer||tabs.viewControllers.lastObject!=MCDRetainedMineContainer||
       !MCDGuardRootMatches(MCDRetainedHomeContainer,MCDRetainedHomeRoot)||
       !MCDGuardRootMatches(MCDRetainedMineContainer,MCDRetainedMineRoot))return NO;
    UIViewController *top=MCDTop(w.rootViewController);
    return top&&(top==MCDRetainedHomeRoot||top==MCDRetainedMineRoot);
}
// V28. Visual pass over actual attached cells after the original table layout.
// Never infer a row index or touch the data source. Normal binding takes over.
static BOOL MCDHomeEarlyMarketing(UIWindow *w,UITableViewCell *cell){
    CGRect row=MCDRect(cell,w);
    if(!MCDNearRect(row,row,0,0,440,160))return NO;
    for(UIView *right in cell.contentView.subviews){
        if(!MCDNearRect(MCDRect(right,w),row,258,48,164,112))continue;
        UIView *party=nil,*corp=nil;
        for(UIView *card in right.subviews){
            if(!card.userInteractionEnabled||!MCDHasTap(card)||fabs(card.bounds.size.width-77)>=8||
               fabs(card.bounds.size.height-77)>=8)continue;
            if(MCDCardStillMatches(card,right,YES)){if(party)return NO;party=card;}
            if(MCDCardStillMatches(card,right,NO)){if(corp)return NO;corp=card;}
        }
        if(party&&corp&&party!=corp&&MCDMarketingShape(w,cell,right,party,corp))return YES;
    }
    return NO;
}
static void MCDReviewAttachedHome(UITableView *t,BOOL outer){
    if(!t||t!=MCDHomeScopedTable||MCDHomeEarlyBusy||!NSThread.isMainThread||
       MCDUpdatingHeights||(!outer&&MCDDirtyFlushing)||MCDArmed||MCDKeyboard||MCDMenuPending||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    UIWindow *w=t.window;UIViewController *home=MCDRetainedHomeRoot;
    UITabBarController *tabs=MCDRetainedTabRoots;
    if(!w||!w.isKeyWindow||!home||!tabs||tabs.selectedIndex!=0||tabs.viewControllers.firstObject!=MCDRetainedHomeContainer||
       !MCDGuardRootMatches(MCDRetainedHomeContainer,home)||!MCDInside(t,home.viewIfLoaded)||
       object_getClass(t)!=MCDScopedTableClass||!MCDHomeScopedSource||!MCDHomeScopedDelegate||
       t.dataSource!=MCDHomeScopedSource||t.delegate!=MCDHomeScopedDelegate||
       MCDTop(w.rootViewController)!=home||MCDSafeEndpointRoot(w,home)!=tabs)return;
    // Modal/alert/keyboard/background never receive visual changes; a plain
    // tab transition on this verified selected root may.
    MCDPresenterReason reason=MCD_PRESENTER_READY;
    UIViewController *presenter=MCDDiagnosticPresenterWithReason(w,&reason);
    if(presenter!=home&&!mcd_presenter_visual_allowed(reason,YES,MCDSensitiveController(home)))return;
    MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_LAYOUT);
    MCDHomeEarlyBusy=YES;
    @try{
        NSArray *views=t.subviews;
        if(views.count>96){MCDReleaseEarlyHome();return;}
        UITableViewCell *shortcut=nil,*market=nil,*yellow=nil;
        NSUInteger s=0,m=0,y=0;
        for(UIView *v in views){
            if(![v isKindOfClass:UITableViewCell.class]||!MCDLive(v,w)||
               !CGRectIntersectsRect(v.frame,t.bounds))continue;
            UITableViewCell *c=(UITableViewCell *)v;
            if(MCDShortcutsEnabled&&MCDShortcutShape(w,c)){shortcut=c;s++;}
            if((MCDMarketingEnabled||MCDYellowEnabled)&&MCDHomeEarlyMarketing(w,c)){market=c;m++;}
        }
        if(MCDYellowEnabled&&m==1)for(UIView *v in views){
            if([v isKindOfClass:UITableViewCell.class]&&MCDLive(v,w)&&CGRectIntersectsRect(v.frame,t.bounds)&&
               MCDYellowShape(w,(UITableViewCell *)v,market)){yellow=(UITableViewCell *)v;y++;}
        }
        if(s==1||m==1)MCDHomeScopedVerified=YES;
        if(m==1)MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_SHAPE);
        UIView *targets[]={s==1?shortcut.contentView:nil,m==1&&MCDMarketingEnabled?market.contentView:nil,
                           y==1?yellow.contentView:nil};
        for(UIView *v in MCDEarlyHome.allObjects){
            if(v==targets[0]||v==targets[1]||v==targets[2])continue;
            [MCDEarlyHome removeObject:v];
            if(v.hidden&&![MCDHiddenRecords objectForKey:v])v.hidden=NO;
        }
        for(unsigned i=0;i<3;i++){
            UIView *v=targets[i];if(!v||v.hidden)continue;
            if(i==1&&MCDDiagMs[MCD_DIAG_HOME][MCD_DIAG_HIDDEN])
                MCDDiagNoteReexposed(MCD_DIAG_HOME);
            if([MCDHiddenRecords objectForKey:v]){
                if(!MCDVisualStillOwned(v))continue;
            }else{
                if(!MCDEarlyHome)MCDEarlyHome=[NSHashTable weakObjectsHashTable];
                [MCDEarlyHome addObject:v];
            }
            v.hidden=YES;
            if(i==1){MCDColdMark(&MCDColdMarketing);MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_HIDDEN);}
        }
    }@finally{MCDHomeEarlyBusy=NO;}
}
static void MCDHomeEarlyPass(UITableView *t){MCDReviewAttachedHome(t,NO);}
// V50: table discovery no longer waits for a complete shortcut/marketing
// shape (the V49 chicken-and-egg that left cold start to timers). Real
// ownership is enough to observe: retained selected Home root, unique
// attached exact-class table with its original source/delegate. Hiding
// still requires the unchanged unique exact shapes, labels and gestures;
// an unknown yellow row is never guessed. A table that never verifies a
// target is unobserved when the bounded window ends.
static void MCDObserveColdHomeTable(UIWindow *w,UIViewController *root){
    if(root!=MCDRetainedHomeRoot||MCDSafeEndpointRoot(w,root)!=MCDRetainedTabRoots||
       MCDRetainedTabRoots.selectedIndex!=0||!(MCDShortcutsEnabled||MCDMarketingEnabled||MCDYellowEnabled))return;
    if(MCDHomeScopedTable){
        if(MCDInside(MCDHomeScopedTable,root.viewIfLoaded)&&MCDHomeScopedTable.window==w&&
           object_getClass(MCDHomeScopedTable)==MCDScopedTableClass&&
           MCDHomeScopedTable.dataSource==MCDHomeScopedSource&&
           MCDHomeScopedTable.delegate==MCDHomeScopedDelegate){
            MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_TABLE);return;
        }
        MCDRestoreHomeTableObservation();
    }
    NSMutableArray<UITableView *> *tables=[NSMutableArray array];NSUInteger budget=3000;
    MCDMyTables(root.viewIfLoaded,w,tables,0,&budget);
    if(!budget||tables.count!=1){MCDLogRecord(@"home_table_reject",root,tables.count,budget?0:1,0,YES);return;}
    UITableView *table=tables.firstObject;
    MCDLogRecord(@"home_table_candidate",table,table.dataSource!=nil,table.delegate!=nil,object_getClass(table)==UITableView.class,YES);
    if(table==MCDMyDelegate.table||table==MCDMineScopedTable||
       object_getClass(table)!=UITableView.class||!table.dataSource||!table.delegate||
       table.window!=w||!MCDInside(table,root.viewIfLoaded))return;
    if(table.subviews.count>96)return;
    if(MCDInstallScopedObservation(table)){
        MCDHomeScopedTable=table;MCDHomeScopedSource=table.dataSource;MCDHomeScopedDelegate=table.delegate;
        MCDHomeScopedVerified=NO;
        MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_TABLE);
        // The shape may already be complete in this same pass.
        MCDReviewAttachedHome(table,YES);
    }
}
static void MCDReconcileHome(UIWindow *w,UIViewController *top){
    // A reload can replace the three rows before both native order labels
    // return. Keep provisional hides only through a fresh shape check.
    if(MCDEarlyHome.count&&MCDHomeState(w,top,NO))MCDReleaseEarlyHome();
    MCDApplyHome(w,top);MCDApplyShortcuts(w,top);MCDObserveKnownHomeTable(top);
    MCDObserveColdHomeTable(w,top);
    if(MCDMarketingApplied){MCDColdMark(&MCDColdMarketing);MCDDiagMark(MCD_DIAG_HOME,MCD_DIAG_HIDDEN);}
    if(MCDEarlyHome.count||(MCDShortcutsEnabled&&!MCDShortcutsApplied)||
       (MCDMarketingEnabled&&!MCDMarketingApplied)||(MCDYellowEnabled&&!MCDYellowApplied))
        MCDReviewAttachedHome(MCDHomeScopedTable,YES);
}
static BOOL MCDGuardOwned(UIView *content,UITableViewCell *cell,UITableView *table){
    if(!content||!cell||content!=cell.contentView)return NO;
    MCDLab13HiddenRecord *r=[MCDHiddenRecords objectForKey:content];
    return r.cell==cell&&r.table==table&&MCDVisualStillOwned(content);
}
static BOOL MCDGuardHome(UIWindow *w,UITableView *table){
    if(!table||table.window!=w||object_getClass(table)!=MCDScopedTableClass||
       !MCDHomeScopedSource||!MCDHomeScopedDelegate||table.dataSource!=MCDHomeScopedSource||
       table.delegate!=MCDHomeScopedDelegate||!MCDInside(table,MCDRetainedHomeRoot.viewIfLoaded))return NO;
    BOOL ready=YES;
    if(MCDShortcutsEnabled){
        if(MCDShortcutsApplied&&MCDGuardOwned(MCDShortcutsContent,MCDShortcutsCell,table)&&
           MCDShortcutShape(w,MCDShortcutsCell)){
            if(!MCDShortcutsContent.hidden)MCDShortcutsContent.hidden=YES;
        }else ready=NO;
    }
    if(!MCDMarketingEnabled&&!MCDYellowEnabled)return ready;
    if(!MCDMarketingCell||MCDTableForCell(MCDMarketingCell)!=table||
       !MCDMarketingShape(w,MCDMarketingCell,MCDCardParent,MCDPartyCard,MCDCorpCard))return NO;
    if(MCDMarketingEnabled){
        if(MCDMarketingApplied&&MCDGuardOwned(MCDMarketingContent,MCDMarketingCell,table)){
            if(!MCDMarketingContent.hidden)MCDMarketingContent.hidden=YES;
        }else ready=NO;
    }
    if(MCDYellowEnabled){
        if(MCDYellowApplied&&MCDGuardOwned(MCDYellowContent,MCDYellowCell,table)&&
           MCDYellowShape(w,MCDYellowCell,MCDMarketingCell)){
            if(!MCDYellowContent.hidden)MCDYellowContent.hidden=YES;
        }else ready=NO;
    }
    return ready;
}
static BOOL MCDGuardVisualPass(UIViewController *root,UITableView *table){
    if(!MCDGuardLink||MCDGuardBusy||MCDUpdatingHeights||MCDDirtyFlushing||!NSThread.isMainThread)return NO;
    UIWindow *w=MCDGuardWindow;
    if(!mcd_endpoint_live(CACurrentMediaTime()-MCDGuardStart,MCDGuardTicks,MCDGuardContext(w))){
        MCDGuardStop();return NO;
    }
    BOOL homeReady=NO;
    MCDGuardBusy=YES;
    @try{
        if((!root||root==MCDRetainedHomeRoot)&&(!table||table==MCDHomeScopedTable))
            homeReady=MCDGuardHome(w,MCDHomeScopedTable);
        if(!MCDMineRebinding&&(!root||root==MCDRetainedMineRoot)&&WideCell&&WideCards.count==3){
            UITableView *mine=MCDTableForCell(WideCell);
            if(mine&&mine.window==w&&(!table||table==mine)&&MCDInside(mine,MCDRetainedMineRoot.viewIfLoaded)&&
               MCDMineVisualOwnerCurrent(MCDRetainedMineRoot,mine)&&
               MCDMyDelegate.table==mine&&[MCDMyDelegate validForGeometryCallbacks:mine]&&
               WideSame(mine,WideCell,WidePath))
                WideDress(WideCards.firstObject,NO);
        }
        if(!MCDMineRebinding&&(!root||root==MCDRetainedMineRoot)&&MCDPairCell&&MCDPairExpanded){
            UITableView *mine=MCDTableForCell(MCDPairCell);
            if(mine&&mine.window==w&&(!table||table==mine)&&MCDInside(mine,MCDRetainedMineRoot.viewIfLoaded)&&
               MCDMineVisualOwnerCurrent(MCDRetainedMineRoot,mine)&&
               ((!MCDMyDelegate&&MCDMineScopedIdentity(mine))||
                (MCDMyDelegate.table==mine&&[MCDMyDelegate validForGeometryCallbacks:mine])))
                MCDPairReviewVisual(mine,MCDPairCell,MCDPairPath);
        }
    }@finally{MCDGuardBusy=NO;}
    return homeReady;
}
@interface MCDLab27EndpointClock : NSObject
- (void)tick:(CADisplayLink *)link;
@end
@implementation MCDLab27EndpointClock
- (void)tick:(CADisplayLink *)link {
    if(link!=MCDGuardLink)return;
    MCDGuardVisualPass(nil,nil);
    if(link!=MCDGuardLink)return;
    if(++MCDGuardTicks>=12)MCDGuardStop();
}
@end
static void MCDGuardBegin(UIWindow *w,UITabBarController *tabs,NSUInteger to){
    MCDGuardStop();
    if(!mcd_endpoint_switch(tabs.viewControllers.count,tabs.selectedIndex,to)||
       (!MCDShortcutsEnabled&&!MCDMarketingEnabled&&!MCDYellowEnabled&&!MCDPairExpanded&&!WideCards))return;
    MCDGuardWindow=w;MCDGuardFrom=tabs.selectedIndex;MCDGuardTo=to;
    if(!MCDGuardContext(w)){MCDGuardStop();return;}
    MCDGuardStart=CACurrentMediaTime();
    MCDGuardLink=[CADisplayLink displayLinkWithTarget:[MCDLab27EndpointClock new] selector:@selector(tick:)];
    [MCDGuardLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    MCDGuardVisualPass(nil,nil);
}
static void MCDGuardSelected(UITabBarController *tabs){
    if(!MCDGuardLink)return;
    if(tabs!=MCDRetainedTabRoots||tabs.selectedIndex!=MCDGuardTo){MCDGuardStop();return;}
    MCDGuardCommitted=YES;
    MCDGuardVisualPass(nil,nil);
    if(MCDGuardLink)MCDMarkEndpointDirty(MCDGuardTo==0?MCDRetainedHomeRoot:MCDRetainedMineRoot);
}
// V50 bounded first-entry observation, one window per page per process.
// Native layout/reload/willDisplay events do the hiding; this display link
// only merges checks of the already confirmed attached table and stops on
// success, leaving, modal, background, identity change or 600ms timeout.
static BOOL MCDObserveArmed[2],MCDObserveConsumed[2],MCDObserveActive[2],MCDObserveVisited[2];
static NSUInteger MCDObserveGeneration[2];
static CFTimeInterval MCDObserveStart[2];
static unsigned MCDObserveTicks[2],MCDObserveReconcileTick[2];
static CADisplayLink *MCDObserveLink[2];
static __weak UIViewController *MCDObserveHomeRoot,*MCDObserveMineRoot;
static UIViewController *MCDObserveRootForPage(MCDDiagPage page){
    return page==MCD_DIAG_HOME?MCDObserveHomeRoot:MCDObserveMineRoot;
}
static BOOL MCDObserveEnabled(MCDDiagPage page){
    if(page==MCD_DIAG_HOME)return MCDShortcutsEnabled||MCDMarketingEnabled||MCDYellowEnabled;
    return [MCDMyEnabled containsIndex:1]||[MCDMyEnabled containsIndex:2];
}
static void MCDObservationArm(void){
    // Armed once at first binding, before either endpoint is visited. A
    // module enabled later in settings uses the normal refresh paths.
    if(!MCDObserveVisited[MCD_DIAG_HOME]&&MCDObserveEnabled(MCD_DIAG_HOME))
        MCDObserveArmed[MCD_DIAG_HOME]=YES;
    if(!MCDObserveVisited[MCD_DIAG_MINE]&&MCDObserveEnabled(MCD_DIAG_MINE))
        MCDObserveArmed[MCD_DIAG_MINE]=YES;
}
static void MCDObservationStopPage(MCDDiagPage page,MCDObserveStop reason){
    if(page!=MCD_DIAG_HOME&&page!=MCD_DIAG_MINE)return;
    if(!MCDObserveActive[page])return;
    [MCDObserveLink[page] invalidate];MCDObserveLink[page]=nil;
    MCDObserveActive[page]=NO;MCDObserveConsumed[page]=YES;
    ++MCDObserveGeneration[page];
    if(page==MCD_DIAG_HOME)MCDHomeObservationActive=NO;else MCDMineObservationActive=NO;
    MCDDiagStopReason[page]=reason;
    MCDLogRecord(@"observe_stop",nil,page,reason,page==MCD_DIAG_MINE?1:0,NO);
    MCDDiagMark(page,MCD_DIAG_STOP);
    if(reason==MCD_OBSERVE_STOP_SUCCESS)MCDDiagMark(page,MCD_DIAG_READY);
    // A table that never verified a target was only a candidate: restore
    // its original class and fall back to the pre-V50 event/timer paths.
    if(reason==MCD_OBSERVE_STOP_TIMEOUT&&page==MCD_DIAG_HOME&&!MCDHomeScopedVerified)
        MCDRestoreHomeTableObservation();
    if(reason==MCD_OBSERVE_STOP_TIMEOUT&&page==MCD_DIAG_MINE&&!MCDMineScopedVerified&&
       MCDMineScopedTable!=MCDMyDelegate.table)
        MCDRestoreMineTableObservation();
}
static BOOL MCDObserveHomeDone(void){
    NSUInteger enabled=(MCDShortcutsEnabled?1:0)+(MCDMarketingEnabled?1:0)+(MCDYellowEnabled?1:0);
    if(!enabled)return YES;
    NSUInteger formal=(MCDShortcutsEnabled&&MCDShortcutsApplied&&MCDShortcutsContent.hidden?1:0)+
        (MCDMarketingEnabled&&MCDMarketingApplied&&MCDMarketingContent.hidden?1:0)+
        (MCDYellowEnabled&&MCDYellowApplied&&MCDYellowContent.hidden?1:0);
    return formal+MCDEarlyHome.count>=enabled;
}
static BOOL MCDObserveMineDone(UIWindow *w,NSDictionary<NSNumber *,UIView *> *targets){
    for(NSUInteger kind=0;kind<3;kind++){
        if(![MCDMyEnabled containsIndex:kind])continue;
        UIView *v=targets[@(kind)];
        if(!v||!v.hidden)return NO;
        if(!MCDVisualBound(v)&&![MCDMineEarlyHidden containsObject:v])return NO;
    }
    if(WideWanted()){
        if(!WideCards||!WideCell||!WideHits(w))return NO;
        MCDDiagMark(MCD_DIAG_MINE,MCD_DIAG_CLICKABLE);
        return YES;
    }
    return YES;
}
static MCDObserveStop MCDObserveContextStop(MCDDiagPage page,UIWindow *w,UIViewController *root){
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)
        return MCD_OBSERVE_STOP_BACKGROUND;
    if(MCDKeyboard||MCDArmed||MCDMenuPending||MCDSettings.presentingViewController||
       MCDSettings.isBeingPresented||MCDSettings.isBeingDismissed||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())
        return MCD_OBSERVE_STOP_MODAL;
    if(!w||!root||root!=MCDObserveRootForPage(page))return MCD_OBSERVE_STOP_IDENTITY;
    if(MCDSensitiveController(root))return MCD_OBSERVE_STOP_MODAL;
    UITabBarController *tabs=MCDRetainedTabRoots;
    if(!tabs||MCDSafeEndpointRoot(w,root)!=tabs)return MCD_OBSERVE_STOP_IDENTITY;
    NSUInteger selected=tabs.selectedIndex;
    BOOL selectedOK=page==MCD_DIAG_HOME?selected==0:selected==tabs.viewControllers.count-1;
    if(!selectedOK)return MCD_OBSERVE_STOP_LEAVE;
    MCDPresenterReason reason=MCD_PRESENTER_READY;
    UIViewController *top=MCDDiagnosticPresenterWithReason(w,&reason);
    if(top==root)return MCD_OBSERVE_STOP_NONE;
    if(top&&(top==MCDRetainedHomeRoot||top==MCDRetainedMineRoot))return MCD_OBSERVE_STOP_LEAVE;
    if(mcd_presenter_visual_allowed(reason,YES,NO)&&MCDTop(w.rootViewController)==root)
        return MCD_OBSERVE_STOP_NONE;
    if(mcd_presenter_action(reason)==MCD_PRESENTER_ACT_SUSPEND)return MCD_OBSERVE_STOP_MODAL;
    return MCD_OBSERVE_STOP_IDENTITY;
}
static void MCDObservationTick(MCDDiagPage page,NSUInteger generation,CADisplayLink *link);
@interface MCDLab50ObservationClock : NSObject
@property(nonatomic) MCDDiagPage page;
@property(nonatomic) NSUInteger generation;
- (void)tick:(CADisplayLink *)link;
@end
@implementation MCDLab50ObservationClock
- (void)tick:(CADisplayLink *)link{ MCDObservationTick(self.page,self.generation,link); }
@end
static void MCDObservationTick(MCDDiagPage page,NSUInteger generation,CADisplayLink *link){
    if(page!=MCD_DIAG_HOME&&page!=MCD_DIAG_MINE)return;
    if(!MCDObserveActive[page]||generation!=MCDObserveGeneration[page]||link!=MCDObserveLink[page])return;
    ++MCDObserveTicks[page];
    double elapsed=CACurrentMediaTime()-MCDObserveStart[page];
    UIWindow *w=MCDActiveWindow();
    UIViewController *root=MCDObserveRootForPage(page);
    if(!mcd_observe_live(elapsed,MCDObserveTicks[page],YES,YES,NO)){
        MCDObservationStopPage(page,MCD_OBSERVE_STOP_TIMEOUT);return;
    }
    MCDObserveStop stop=MCDObserveContextStop(page,w,root);
    if(stop!=MCD_OBSERVE_STOP_NONE){MCDObservationStopPage(page,stop);return;}
    if(page==MCD_DIAG_HOME){
        BOOL identityOK=MCDHomeScopedTable&&MCDInside(MCDHomeScopedTable,root.viewIfLoaded)&&
            MCDHomeScopedTable.dataSource==MCDHomeScopedSource&&
            MCDHomeScopedTable.delegate==MCDHomeScopedDelegate;
        if(identityOK)MCDReviewAttachedHome(MCDHomeScopedTable,YES);
        else if(MCDObserveTicks[page]%6==1)MCDObserveColdHomeTable(w,root);
        if(MCDObserveHomeDone()){
            // Formalize a provisional hide once, in this same pass, when the
            // native order labels are present; otherwise the scoped table
            // observation keeps revalidating after the link stops.
            if(MCDEarlyHome.count&&MCDObserveTicks[page]-MCDObserveReconcileTick[page]>=6&&
               MCDHomeState(w,root,NO)){
                MCDObserveReconcileTick[page]=MCDObserveTicks[page];
                MCDReconcileHome(w,root);
            }
            if(MCDObserveHomeDone())MCDObservationStopPage(page,MCD_OBSERVE_STOP_SUCCESS);
        }
        return;
    }
    // Mine: confirmed table only; discovery is throttled to an event-scale
    // cadence, never a root traversal on every display-link tick.
    if(MCDMineRebinding)return;
    UITableView *native=MCDMineNativeTablePointer(root,NULL);
    if(MCDMineOwnershipChanged(native)){MCDMineResetOwnership(root);return;}
    if(MCDMineScopedTable&&!MCDMineScopedIdentity(MCDMineScopedTable)){MCDMineResetOwnership(root);return;}
    BOOL mineIdentityOK=MCDMineScopedIdentity(MCDMineScopedTable)&&
        (!native||native==MCDMineScopedTable)&&MCDInside(MCDMineScopedTable,root.viewIfLoaded);
    if(!mineIdentityOK){
        if(MCDObserveTicks[page]%6==1)MCDObserveMineTable(w,root,nil);
        return;
    }
    UITableView *table=MCDMineScopedTable;
    MCDMineLayoutReview(table);
    NSMutableDictionary<NSNumber *,UIView *> *targets=[NSMutableDictionary dictionary];
    NSMutableSet<NSNumber *> *ambiguous=[NSMutableSet set];
    NSMutableSet<UITableViewCell *> *cardCells=[NSMutableSet set];
    for(UITableViewCell *cell in table.visibleCells){
        if(WideCards&&cell==WideCell){
            for(NSUInteger k=0;k<3;k++)MCDMyAdd(targets,ambiguous,k,WideCards[k]);
            [cardCells addObject:cell];continue;
        }
        NSUInteger before=targets.count;
        MCDMyCards(w,cell,targets,ambiguous);
        if(targets.count>before&&(targets[@0]||targets[@1]||targets[@2]))[cardCells addObject:cell];
    }
    // Formalize/Wide only when every card target came from one unambiguous
    // row; a duplicate three-card row must not be bypassed cell-by-cell.
    UITableViewCell *cardCell=cardCells.count==1&&
        ![ambiguous containsObject:@0]&&![ambiguous containsObject:@1]&&
        ![ambiguous containsObject:@2]?cardCells.anyObject:nil;
    if(targets[@0]||targets[@1]||targets[@2])MCDMineScopedVerified=YES;
    // Formalize exact right-card hides outside layout, then Wide only in a
    // stable external stage with a fully visible row and READY presenter.
    MCDPresenterReason reason=MCD_PRESENTER_READY;
    UIViewController *top=MCDDiagnosticPresenterWithReason(w,&reason);
    if(cardCell&&top==root&&!MCDRootLayoutBusy&&!MCDMineLayoutBusy&&!MCDHomeEarlyBusy){
        NSIndexPath *path=[table indexPathForCell:cardCell];
        if(path)MCDPreDisplayMyCell(w,table,cardCell,path);
        if(WideWanted()&&targets[@0]&&targets[@1]&&targets[@2]&&!WideCards&&
           MCDVisualBound(targets[@1])&&MCDVisualBound(targets[@2])&&
           MCDCanRelayout(table)&&CACurrentMediaTime()>=WideRetry&&
           CGRectContainsRect(w.bounds,MCDRect(cardCell,w)))
            WideApply(w,table,targets);
    }
    if(MCDObserveMineDone(w,targets))MCDObservationStopPage(page,MCD_OBSERVE_STOP_SUCCESS);
}
static void MCDObservationMaybeStart(UIWindow *w,UIViewController *root){
    if(!w||!root||!NSThread.isMainThread)return;
    MCDDiagPage page=root==MCDRetainedHomeRoot?MCD_DIAG_HOME:
        root==MCDRetainedMineRoot?MCD_DIAG_MINE:(MCDDiagPage)-1;
    if(page!=MCD_DIAG_HOME&&page!=MCD_DIAG_MINE)return;
    MCDObserveVisited[page]=YES;
    // Context check needs the candidate root recorded first; a replaced
    // root identity supersedes a stale recorded one while inactive.
    if(!MCDObserveActive[page]){
        if(page==MCD_DIAG_HOME)MCDObserveHomeRoot=root;else MCDObserveMineRoot=root;
    }
    BOOL context=MCDObserveContextStop(page,w,root)==MCD_OBSERVE_STOP_NONE;
    if(!context&&!MCDObserveActive[page]){
        if(page==MCD_DIAG_HOME)MCDObserveHomeRoot=nil;else MCDObserveMineRoot=nil;
    }
    if(!mcd_observe_can_start(MCDObserveArmed[page],MCDObserveConsumed[page],
                              MCDObserveActive[page],context,MCDObserveEnabled(page)))return;
    MCDObserveActive[page]=YES;
    MCDLogRecord(@"observe_start",root,page,0,0,NO);
    MCDObserveStart[page]=CACurrentMediaTime();
    MCDObserveTicks[page]=0;MCDObserveReconcileTick[page]=0;
    NSUInteger generation=++MCDObserveGeneration[page];
    if(page==MCD_DIAG_HOME){MCDObserveHomeRoot=root;MCDHomeObservationActive=YES;}
    else{MCDObserveMineRoot=root;MCDMineObservationActive=YES;}
    MCDDiagStart(page);MCDDiagMark(page,MCD_DIAG_ROOT);
    if(page==MCD_DIAG_HOME){
        MCDObserveColdHomeTable(w,root);
        if(MCDHomeScopedTable)MCDReviewAttachedHome(MCDHomeScopedTable,YES);
        if(MCDObserveHomeDone()){MCDObservationStopPage(page,MCD_OBSERVE_STOP_SUCCESS);return;}
    }else{
        MCDObserveMineTable(w,root,nil);
        if(MCDMineScopedTable)MCDMineLayoutReview(MCDMineScopedTable);
    }
    MCDLab50ObservationClock *clock=[MCDLab50ObservationClock new];
    clock.page=page;clock.generation=generation;
    CADisplayLink *link=[CADisplayLink displayLinkWithTarget:clock selector:@selector(tick:)];
    MCDObserveLink[page]=link;
    [link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    // One merged check in the starting pass, but never structural work
    // inside a root layout/appear callback: there the first display-link
    // tick is the external stable stage.
    if(!MCDRootLayoutBusy)MCDObservationTick(page,generation,link);
}
static __weak UIViewController *MCDParkedNavigation;
static __weak UINavigationController *MCDRetainedOuterNav;
static __weak UIViewController *MCDRetainedOuterEntry;
static __weak UIWindow *MCDRetainedRootWindow;
static NSPointerArray *MCDRetainedControllerProof,*MCDRetainedItemProof;
typedef NS_ENUM(NSUInteger,MCDDormantMode){MCD_DORMANT_NONE=0,MCD_DORMANT_INNER=1,MCD_DORMANT_OUTER=2,MCD_DORMANT_MODAL=3};
static MCDDormantMode MCDParkedMode=MCD_DORMANT_NONE;
static BOOL MCDRetainedFullTabProof(UITabBarController *tabs){
    NSArray<UIViewController *> *controllers=tabs.viewControllers;
    if(!MCDRetainedControllerProof||!MCDRetainedItemProof||
       MCDRetainedControllerProof.count!=controllers.count||MCDRetainedItemProof.count!=controllers.count)return NO;
    for(NSUInteger i=0;i<controllers.count;i++){
        UIViewController *vc=controllers[i];
        if([MCDRetainedControllerProof pointerAtIndex:i]!=(__bridge void *)vc||
           [MCDRetainedItemProof pointerAtIndex:i]!=(__bridge void *)vc.tabBarItem)return NO;
    }
    return YES;
}
static void MCDObserveOuterAnchor(UIWindow *w,UITabBarController *tabs){
    if(!w||!tabs||tabs.viewIfLoaded.window!=w)return;
    if(!MCDRetainedFullTabProof(tabs)){
        MCDRetainedControllerProof=[NSPointerArray weakObjectsPointerArray];MCDRetainedItemProof=[NSPointerArray weakObjectsPointerArray];
        for(UIViewController *vc in tabs.viewControllers){
            [MCDRetainedControllerProof addPointer:(__bridge void *)vc];
            [MCDRetainedItemProof addPointer:(__bridge void *)vc.tabBarItem];
        }
    }
    UINavigationController *nav=nil;UIViewController *anchor=nil;
    // Resolve the exact direct entry in an outer native navigation stack
    // while the verified tabs are actually visible. Never guess from a
    // controller class name or search the app's entire hierarchy.
    for(UIViewController *entry=tabs;entry&&entry.parentViewController;entry=entry.parentViewController){
        if([entry.parentViewController isKindOfClass:UINavigationController.class]){
            UINavigationController *candidate=(UINavigationController *)entry.parentViewController;
            if(candidate.topViewController==entry&&[candidate.viewControllers containsObject:entry]&&candidate.viewIfLoaded.window==w){
                nav=candidate;anchor=entry;break;
            }
        }
    }
    if(!nav){
        UINavigationController *candidate=tabs.navigationController;
        if(candidate&&candidate.topViewController==tabs&&[candidate.viewControllers containsObject:tabs]&&candidate.viewIfLoaded.window==w){nav=candidate;anchor=tabs;}
    }
    if(nav!=MCDRetainedOuterNav||anchor!=MCDRetainedOuterEntry||w!=MCDRetainedRootWindow){
        MCDRetainedOuterNav=nav;MCDRetainedOuterEntry=anchor;MCDRetainedRootWindow=w;
        MCDLogRecord(@"root_outer_anchor",nav,nav.viewControllers.count,anchor?(NSInteger)[nav.viewControllers indexOfObjectIdenticalTo:anchor]:-1,nav!=nil,NO);
    }
}
static void MCDClearRetainedRootEffects(void){
    MCDParkedNavigation=nil;MCDParkedMode=MCD_DORMANT_NONE;MCDRetainedOuterNav=nil;MCDRetainedOuterEntry=nil;MCDRetainedRootWindow=nil;MCDRetainedControllerProof=nil;MCDRetainedItemProof=nil;
    MCDMineShieldReset();
    if(MCDRetainedTabRoots)MCDLogRecord(@"root_effects_clear",MCDRetainedTabRoots,MCDMarketingApplied,WideCards!=nil,MCDSkinPairLayer!=nil,NO);
    MCDObservationStopPage(MCD_DIAG_HOME,MCD_OBSERVE_STOP_IDENTITY);
    MCDObservationStopPage(MCD_DIAG_MINE,MCD_OBSERVE_STOP_IDENTITY);
    MCDGuardStop();MCDDirtyMask=0;MCDRestoreHome();MCDRestoreMy();MCDRestoreSkin();
    MCDRetainedTabRoots=nil;MCDRetainedHomeRoot=nil;MCDRetainedMineRoot=nil;MCDRetainedHomeContainer=nil;MCDRetainedMineContainer=nil;
}
static BOOL MCDRetainedTransitionIdentity(UIWindow *w){
    UITabBarController *tabs=MCDRetainedTabRoots;
    if(!w||!tabs||MCDArmed||MCDKeyboard||MCDMenuPending||MCDSettings.presentingViewController||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())return NO;
    NSUInteger count=tabs.viewControllers.count,selected=tabs.selectedIndex;
    if((count!=4&&count!=5)||(selected!=0&&selected!=count-1)||
       tabs.viewControllers.firstObject!=MCDRetainedHomeContainer||tabs.viewControllers.lastObject!=MCDRetainedMineContainer||
       MCDFirstTabRoot(MCDRetainedHomeContainer)!=MCDRetainedHomeRoot||
       MCDFirstTabRoot(MCDRetainedMineContainer)!=MCDRetainedMineRoot)return NO;
    UIViewController *expected=selected==0?MCDRetainedHomeRoot:MCDRetainedMineRoot;
    return expected&&MCDTop(w.rootViewController)==expected&&!MCDSensitiveController(expected);
}
// A selected endpoint's original UINavigationController can temporarily
// display a pushed business controller. Keep root-owned UI state dormant;
// require exact tab/container/root identities and a real navigation stack.
static BOOL MCDControllerContainedBy(UIViewController *child,UIViewController *ancestor){
    for(NSUInteger i=0;child&&i<20;i++,child=child.parentViewController)if(child==ancestor)return YES;
    return NO;
}
static BOOL MCDVisibleFromChild(UIViewController *visible,UIViewController *child){
    if(!visible||!child)return NO;
    // Parent and presenting links only, bounded; no speculative controller
    // lookup or view attachment. Nested business presentation is covered by
    // the same verified child and does not own the retained tab UI.
    for(NSUInteger hops=0;visible&&hops<16;hops++){
        if(MCDControllerContainedBy(visible,child))return YES;
        UIViewController *presenter=nil;
        for(UIViewController *c=visible;c;c=c.parentViewController)if(c.presentingViewController){presenter=c.presentingViewController;break;}
        if(!presenter||presenter==visible)return NO;visible=presenter;
    }
    return NO;
}
static UIViewController *MCDRetainedChildContext(UIWindow *w,MCDDormantMode *mode){
    if(mode)*mode=MCD_DORMANT_NONE;
    UITabBarController *tabs=MCDRetainedTabRoots;
    if(!w||w!=MCDRetainedRootWindow||w.hidden||w.windowLevel!=UIWindowLevelNormal||
       w.windowScene.activationState!=UISceneActivationStateForegroundActive||(!w.isKeyWindow&&!MCDKeyboard)||!tabs||!MCDRetainedFullTabProof(tabs)||MCDArmed||MCDMenuPending||
       MCDSettings.presentingViewController||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())return nil;
    NSUInteger n=tabs.viewControllers.count,i=tabs.selectedIndex;
    if((n!=4&&n!=5)||(i!=0&&i!=n-1)||tabs.viewControllers.firstObject!=MCDRetainedHomeContainer||
       tabs.viewControllers.lastObject!=MCDRetainedMineContainer||MCDFirstTabRoot(MCDRetainedHomeContainer)!=MCDRetainedHomeRoot||
       MCDFirstTabRoot(MCDRetainedMineContainer)!=MCDRetainedMineRoot)return nil;
    UIViewController *root=i==0?MCDRetainedHomeRoot:MCDRetainedMineRoot;
    UIViewController *container=i==0?MCDRetainedHomeContainer:MCDRetainedMineContainer;
    if(!root||MCDSensitiveController(root)||tabs.selectedViewController!=container)return nil;
    UIViewController *visible=MCDTop(w.rootViewController);
    // First check the outer stack, which can cover the entire retained tab
    // controller. Offscreen tabs legitimately have view.window == nil.
    UINavigationController *outer=MCDRetainedOuterNav;UIViewController *entry=MCDRetainedOuterEntry;
    if(outer&&entry&&outer.viewIfLoaded.window==w&&MCDControllerContainedBy(tabs,entry)&&!outer.presentedViewController){
        NSArray<UIViewController *> *stack=outer.viewControllers;
        NSUInteger anchorIndex=[stack indexOfObjectIdenticalTo:entry];UIViewController *child=outer.topViewController;
        if(anchorIndex!=NSNotFound&&anchorIndex+1<stack.count&&stack.lastObject==child&&child!=entry&&
           child.navigationController==outer&&
           (MCDVisibleFromChild(visible,child)||(visible==root&&outer.transitionCoordinator))){
            if(mode)*mode=MCD_DORMANT_OUTER;return outer;
        }
    }
    // Inner tab navigation: root and child are both in the selected,
    // original container. Only here may our independent bar need parking.
    if(tabs.viewIfLoaded.window==w&&[container isKindOfClass:UINavigationController.class]){
        UINavigationController *nav=(UINavigationController *)container;NSArray<UIViewController *> *stack=nav.viewControllers;
        UIViewController *child=nav.topViewController;
        if(stack.count>=2&&stack.firstObject==root&&stack.lastObject==child&&child!=root&&
           child.navigationController==nav&&root.navigationController==nav&&!nav.presentedViewController&&!tabs.presentedViewController&&
           (MCDVisibleFromChild(visible,child)||(visible==root&&nav.transitionCoordinator))){
            if(mode)*mode=MCD_DORMANT_INNER;return nav;
        }
    }
    // Only directly proven full-screen presentations from the retained
    // endpoint ancestry qualify. Leave tab content under the actual modal
    // without altering its view, gesture, data, payment, or navigation.
    for(UIViewController *presenter=root;presenter;presenter=presenter.parentViewController){
        UIViewController *presented=presenter.presentedViewController;
        if(!presented||presented.presentingViewController==nil||
           (!MCDControllerContainedBy(presented.presentingViewController,presenter)&&!MCDControllerContainedBy(presenter,presented.presentingViewController))||
           (presented.modalPresentationStyle!=UIModalPresentationFullScreen&&presented.modalPresentationStyle!=UIModalPresentationOverFullScreen))continue;
        if(presented.viewIfLoaded.window==w&&visible==MCDTop(presented)&&visible!=root){
            if(mode)*mode=MCD_DORMANT_MODAL;return presented;
        }
    }
    return nil;
}
// Identity-changing screens invalidate root-owned visual state, even if
// the parent navigation objects have not changed. Never cache or log the
// page's actual text or account details.
static BOOL MCD60AccountBoundary(UIViewController *visible){
    for(UIViewController *vc=visible;vc;vc=vc.parentViewController){
        NSString *name=NSStringFromClass(object_getClass(vc)).lowercaseString;
        for(NSString *word in @[@"login",@"signin",@"signup",@"authentication",@"accountsecurity",@"switchaccount",@"logout",@"register"]){
            if([name containsString:word])return YES;
        }
        for(NSString *title in @[vc.title?:@"",vc.navigationItem.title?:@""])
            for(NSString *word in @[@"登录",@"注册",@"切换账号",@"切换账户",@"账户安全",@"账号安全",@"修改手机号",@"个人资料",@"绑定手机号",@"退出登录",@"注销"]){
                if([title containsString:word])return YES;
            }
    }
    return NO;
}
static BOOL MCDParkRetainedChild(UIWindow *w){
    MCDDormantMode mode=MCD_DORMANT_NONE;
    UIViewController *context=MCDRetainedChildContext(w,&mode);
    if(!context){
        if(MCDRetainedTabRoots&&MCDTop(w.rootViewController)!=MCDRetainedHomeRoot&&MCDTop(w.rootViewController)!=MCDRetainedMineRoot)
            MCDLogRecord(@"root_hold_reject",MCDTop(w.rootViewController),MCDRetainedOuterNav!=nil,MCDRetainedOuterEntry!=nil,MCDRetainedTabRoots.viewIfLoaded.window==w,YES);
        return NO;
    }
    UIViewController *actual=MCDTop(w.rootViewController);
    if(MCD60AccountBoundary(actual)){
        MCDLogRecord(@"root_identity_boundary",actual,mode,0,0,NO);
        MCDClearRetainedRootEffects();MCDRestoreTabs();MCDRestoreStandalone();MCDDetachMine();MCDRemoveRecovery();return YES;
    }
    if(MCDKeyboard&&MCDParkedNavigation==context&&MCDParkedMode==mode)return YES;
    if(MCDParkedNavigation!=context||MCDParkedMode!=mode){
        MCDParkedNavigation=context;MCDParkedMode=mode;
        MCDGuardStop();MCDMineShieldReset();MCDHomeEmblemPause();
        MCDObservationStopPage(MCD_DIAG_HOME,MCD_OBSERVE_STOP_LEAVE);
        MCDObservationStopPage(MCD_DIAG_MINE,MCD_OBSERVE_STOP_LEAVE);
        MCDDetachMine();MCDRemoveRecovery();
        MCDLogRecord(@"root_hold_child",context,mode,MCDRetainedTabRoots.selectedIndex,MCDStandalonePanel!=nil,NO);
    }
    if(mode==MCD_DORMANT_INNER){
        UINavigationController *nav=(UINavigationController *)context;
        BOOL hides=NO;for(NSUInteger i=1;i<nav.viewControllers.count;i++)if(nav.viewControllers[i].hidesBottomBarWhenPushed){hides=YES;break;}
        // It is only safe to park the owned tab bar when the original
        // pushed page natively hides it. Otherwise release navigation UI,
        // never the verified offscreen root content.
        if(!hides||!MCDStandaloneParkForChild(MCDRetainedTabRoots)){
            if(MCDStandalonePanel)MCDRestoreStandalone();
            if(MCDPreviewRow&&!hides)MCDRestoreTabs();
        }
    }else{
        // The outer stack/presentation covers the entire tab controller.
        // Its owned host cannot overlap the child: keep it in the old
        // tabs, do not change child safe area or native bar visibility.
        MCDStandaloneDormantPause(MCDRetainedTabRoots);
    }
    MCDModuleContextFinding=@"下级页面：保留已验证根页";
    return YES;
}
static BOOL MCDRetainEndpointRoots(UIWindow *w,UIViewController *top){
    UITabBarController *tabs=MCDSafeEndpointRoot(w,top);
    UIViewController *homeContainer=tabs.viewControllers.firstObject,*mineContainer=tabs.viewControllers.lastObject;
    UIViewController *home=MCDFirstTabRoot(homeContainer),*mine=MCDFirstTabRoot(mineContainer);
    if(!tabs||!home||!mine||home==mine||(top!=home&&top!=mine)){
        if(MCDRetainedTransitionIdentity(w)){MCDLogRecord(@"root_hold_transition",top,1,0,0,YES);return NO;}
        MCDLogRecord(@"root_clear_reason",top,1,tabs!=nil,0,NO);
        MCDClearRetainedRootEffects();return NO;
    }
    if(tabs!=MCDRetainedTabRoots||home!=MCDRetainedHomeRoot||mine!=MCDRetainedMineRoot||
       homeContainer!=MCDRetainedHomeContainer||mineContainer!=MCDRetainedMineContainer){
        // A first, verified pre-display role can already be owned before
        // the selected root is registered. Do not clear this exact cohort.
        BOOL first=!MCDRetainedTabRoots&&MCDEarlyTabs==tabs&&MCDEarlyHomeRoot==home&&MCDEarlyMineRoot==mine&&
            (!MCDMarketingCell||MCDInside(MCDMarketingCell,home.viewIfLoaded))&&
            (!MCDSkinPairHost||MCDInside(MCDSkinPairHost,home.viewIfLoaded))&&!MCDMyDelegate;
        if(!first){MCDLogRecord(@"root_clear_reason",top,2,0,0,NO);MCDClearRetainedRootEffects();}
        else MCDLogRecord(@"root_adopt_early",top,0,0,0,NO);
        MCDRetainedTabRoots=tabs;MCDRetainedHomeRoot=home;MCDRetainedMineRoot=mine;MCDRetainedHomeContainer=homeContainer;MCDRetainedMineContainer=mineContainer;
    }
    if(MCDParkedNavigation){MCDLogRecord(@"root_return_child",top,MCDParkedMode,0,0,NO);MCDParkedNavigation=nil;MCDParkedMode=MCD_DORMANT_NONE;}
    MCDObserveOuterAnchor(w,tabs);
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
    // Do not partially tear down the old Mine scope while its coalesced
    // full cleanup is pending. Root replacement above already fully restores.
    if(MCDMineRebinding)return YES;
    if(MCDMineOwnershipChanged(MCDMineNativeTablePointer(mine,NULL))){
        MCDMineResetOwnership(mine);return YES;
    }
    if(MCDMyDelegate && (!MCDMyDelegate.table ||
       MCDMyDelegate.table.delegate!=MCDMyDelegate || MCDMyDelegate.table.dataSource!=MCDMyDelegate.source ||
       !MCDInside(MCDMyDelegate.table,mine.viewIfLoaded))){
        MCDMineResetOwnership(mine);return YES;
    }
    for(UIView *v in MCDMyHidden.keyEnumerator.allObjects){
        BOOL owned=MCDInside(v,mine.viewIfLoaded)&&MCDVisualStillOwned(v);
        if(top==mine)owned=owned&&MCDVisualBound(v);
        if(!owned){MCDVisualRestore(v);[MCDMyHidden removeObjectForKey:v];}
    }
    if(MCDPairExpanded&&!MCDInside(MCDPairExpanded,mine.viewIfLoaded))MCDRestoreMyPair();
    if(WideCards&&!MCDInside(WideCards.firstObject,mine.viewIfLoaded))WideRestore();
    return YES;
}
// V25: the known root controllers get a narrow post-native-layout hook.
// It runs before the next frame, never replaces the root or touches a
// business page. The timer remains a conservative recovery path. The guard
// forbids recursive layout and all table structural/height changes here.
static NSMutableSet<NSValue *> *MCDRootLayoutIMPs,*MCDRootAppearIMPs;
static void MCDMarkEndpointDirty(UIViewController *root){
    if(!NSThread.isMainThread||!root||MCDDirtyFlushing||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    unsigned bit=(root==MCDRetainedHomeRoot&&(MCDShortcutsEnabled||MCDMarketingEnabled||MCDYellowEnabled||MCDSkinEnabled||MCDClassicHeaderEnabled))?MCDDirtyHome:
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
        if(reload||MCDMyDelegate.invalid||![MCDMyDelegate validIdentity:table]||
           MCDMineObservationActive){
            if(reload)MCDReloadEvents++;MCDMarkEndpointDirty(MCDRetainedMineRoot);
        }
    }else if(table==MCDMineScopedTable&&MCDRetainedMineRoot&&
       MCDInside(table,MCDRetainedMineRoot.viewIfLoaded)){
        // Observed before/without the proxy: layout arrival during the
        // bounded first-entry window wakes the outer stable pass once per
        // run-loop turn (dirty bit coalesces); afterwards only reloads do.
        if(reload||MCDMineObservationActive||
           table.dataSource!=MCDMineScopedSource||table.delegate!=MCDMineScopedDelegate){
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
    if(!w||!top||MCDSafeEndpointRoot(w,top)!=retained)return;
    unsigned bit=top==MCDRetainedHomeRoot?MCDDirtyHome:top==MCDRetainedMineRoot?MCDDirtyMine:0;
    if(bit!=selected)return;
    if(!bit||!(MCDDirtyMask&bit))return;
    // Find the current real table, not the old detached proxy table. A
    // same-table busy transition keeps its event until a subsequent natural
    // run-loop turn. A definite replacement can safely release stale state.
    if(bit==MCDDirtyMine&&MCDMyEnabled.count){
        if(MCDMineRebinding)return;
        NSMutableArray<UITableView *> *tables=[NSMutableArray array];NSUInteger budget=3000;
        MCDMineTables(top,w,tables,&budget);
        UITableView *old=MCDMyDelegate.table;
        if(MCDMineOwnershipChanged(MCDMineNativeTablePointer(top,NULL))){
            MCDMineResetOwnership(top);return;
        }
        if(!budget||tables.count!=1){
            if(old&&!MCDInside(old,top.viewIfLoaded)){
                MCDDirtyFlushing=YES;@try{MCDStopMyCollapse();}@finally{MCDDirtyFlushing=NO;}
            }
            return;
        }
        UITableView *current=tables.firstObject;
        if(MCDMineOwnershipChanged(current)){
            MCDMineResetOwnership(top);return;
        }
        if(!MCDCanRelayout(current))return;
    }
    // Never loop recursively or dispatch a busy retry.
    MCDDirtyMask&=~bit;MCDDirtyFlushing=YES;MCDDirtyPasses++;
    @try{
        if(bit==MCDDirtyHome){
            if(MCDShortcutsEnabled||MCDMarketingEnabled||MCDYellowEnabled){
                MCDReconcileHome(w,top);
                MCDApplyHomeScroll(w,top); // outside UIKit callbacks after native reload
            }
            if((MCDSkinEnabled||MCDClassicHeaderEnabled)&&!MCDSkinCapturePending)MCDApplySkin(w,top);
        }else if(bit==MCDDirtyMine&&MCDMyEnabled.count)MCDApplyMy(w,top);
    }@finally{MCDDirtyFlushing=NO;}
}
// V34. No extra wakeups. Only stable, selected endpoints may acquire hooks.
static unsigned MCDBindTurns,MCDBindPasses;
static CFTimeInterval MCDBindUntil,MCDBindNext;
static void MCDArmBinding(void){
    MCDBindTurns=0;
    if(!MCDPreferencesLoaded||!(MCDShortcutsEnabled||MCDMarketingEnabled||MCDYellowEnabled||MCDMyEnabled.count||
       MCDSkinEnabled||MCDClassicHeaderEnabled||MCDTwoTabEnabled||MCDStandaloneEnabled)||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    MCDBindTurns=96;MCDBindPasses=4;MCDBindNext=0;MCDBindUntil=CACurrentMediaTime()+2.0;
}
static void MCDObserveRootLayout(UIViewController *root);
static void MCDPrimeTabs(UIWindow *w,UIViewController *top){
    if(!(MCDTwoTabEnabled||MCDStandaloneEnabled)||!MCDSafeEndpointRoot(w,top)||MCDStandalonePending)return;
    if(MCDStandaloneEnabled&&MCDStandaloneContext(w,top)){
        MCDColdMark(&MCDColdTabs);
        if(!MCDStandaloneApplying)MCDDiagMark(MCD_DIAG_TABS,MCD_DIAG_CLICKABLE);
        return;
    }
    if(MCDStandaloneApplying)return;
    NSArray<NSArray<UIView *> *> *row=MCDActiveRow(w,top);
    // The native row must pass its existing full model and hit validation.
    if(!row)return;
    if(MCDTwoTabEnabled&&!MCDPreviewRow)MCDApplyTwoTabs(w,top,row);
    if(MCDTwoTabEnabled&&MCDPreviewValid(w,top))MCDColdMark(&MCDColdTabs);
    if(MCDStandaloneEnabled&&!MCDStandalonePanel&&!MCDStandaloneOwnsHidden&&!MCDStandaloneFailed&&MCDEntryContext(w,top))
        MCDApplyStandalone(w,top);
}
static void MCDPrimeBinding(void){
    if(!MCDBindTurns)return;
    --MCDBindTurns;
    CFTimeInterval now=CACurrentMediaTime();
    if(now>=MCDBindUntil||!MCDBindPasses){MCDBindTurns=0;return;}
    if(now<MCDBindNext||MCDDirtyFlushing||MCDRootLayoutBusy||MCDUpdatingHeights||
       MCDHomeEarlyBusy||MCDGuardBusy||MCDArmed||MCDKeyboard||MCDMenuPending||
       MCDSettings.presentingViewController||MCDSettings.isBeingPresented||MCDSettings.isBeingDismissed||
       MCDMinePress.state==UIGestureRecognizerStateBegan||MCDMinePress.state==UIGestureRecognizerStateChanged)return;
    UIWindow *w=MCDActiveWindow();
    UIViewController *top=MCDDiagnosticPresenter(w);
    UITabBarController *tabs=MCDSafeEndpointRoot(w,top);
    if(!tabs&&MCDEarlyTabs&&MCDEarlyWindow==w){
        // Real tab model already weak-registered but a modal/transition is
        // covering it: do not burn the finite prime budget or the
        // observation window; the 2s arm deadline still bounds this.
        MCDBindTurns=96;return;
    }
    if(!tabs||!MCDLive(top.viewIfLoaded,w))return;
    BOOL home=tabs.selectedIndex==0;
    BOOL visual=home?(MCDShortcutsEnabled||MCDMarketingEnabled||MCDYellowEnabled||MCDSkinEnabled||MCDClassicHeaderEnabled):MCDMyEnabled.count>0;
    BOOL navigation=MCDTwoTabEnabled||MCDStandaloneEnabled;
    if(!visual&&!navigation)return;
    // Leave teardown of a changed model to the normal binding path.
    if(MCDRetainedTabRoots&&(tabs!=MCDRetainedTabRoots||
       tabs.viewControllers.firstObject!=MCDRetainedHomeContainer||
       tabs.viewControllers.lastObject!=MCDRetainedMineContainer||
       MCDFirstTabRoot(MCDRetainedHomeContainer)!=MCDRetainedHomeRoot||
       MCDFirstTabRoot(MCDRetainedMineContainer)!=MCDRetainedMineRoot))return;
    --MCDBindPasses;MCDBindNext=now+0.06;
    BOOL visualReady=visual;
    if(!home&&visual){
        NSMutableArray<UITableView *> *tables=[NSMutableArray array];NSUInteger budget=3000;
        MCDMineTables(top,w,tables,&budget);
        visualReady=budget&&tables.count==1&&MCDCanRelayout(tables.firstObject);
        if(!visualReady&&!navigation)return;
    }
    MCDDirtyFlushing=YES;
    @try{
        if(!MCDRetainedTabRoots&&!MCDRetainEndpointRoots(w,top))return;
        MCDObserveRootLayout(MCDRetainedHomeRoot);
        MCDObserveRootLayout(MCDRetainedMineRoot);
    }@finally{MCDDirtyFlushing=NO;}
    MCDColdMark(&MCDColdRoot);
    MCDObservationMaybeStart(w,top);
    // Never terminate the finite cold-start budget merely because one table
    // is observed: the skin/standalone/native row can arrive later.
    if(visualReady)MCDMarkEndpointDirty(top);
    if(navigation)MCDPrimeTabs(w,top);
}
static void MCDStartDirtyObserver(void){
    if(MCDDirtyObserver)return;
    MCDDirtyObserver=CFRunLoopObserverCreateWithHandler(kCFAllocatorDefault,kCFRunLoopBeforeWaiting,true,0,
        ^(__unused CFRunLoopObserverRef observer,__unused CFRunLoopActivity activity){MCDPrimeBinding();MCDFlushDirtyRoots();});
    if(MCDDirtyObserver)CFRunLoopAddObserver(CFRunLoopGetMain(),MCDDirtyObserver,kCFRunLoopCommonModes);
}
static void MCDPreDisplayRoot(UIViewController *root){
    if(!root||MCDArmed||MCDKeyboard||MCDUpdatingHeights||MCDMenuPending||
       MCDSettings.presentingViewController||MCDSettings.isBeingPresented||MCDSettings.isBeingDismissed||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())return;
    UIWindow *w=MCDActiveWindow();
    MCDPresenterReason reason=MCD_PRESENTER_READY;
    UIViewController *top=MCDDiagnosticPresenterWithReason(w,&reason);
    // V50: presenter nil is not safe. Only READY, or a plain tab transition
    // on this explicitly verified selected root, may receive visual work;
    // modal/alert/keyboard/background receive none.
    BOOL visual=top==root||(mcd_presenter_visual_allowed(reason,YES,MCDSensitiveController(root))&&
                           MCDTop(w.rootViewController)==root);
    UINavigationController *nav=root.navigationController;
    BOOL navMatches=!nav||nav.topViewController==root||(nav==MCDRetainedOuterNav&&nav.topViewController==MCDRetainedOuterEntry&&MCDControllerContainedBy(root,MCDRetainedOuterEntry));
    if(!w||root.viewIfLoaded.window!=w||!visual||!navMatches||
       !MCDSafeEndpointRoot(w,root))return;
    MCDObservationMaybeStart(w,root);
    if(root==MCDRetainedHomeRoot){
        MCDObserveColdHomeTable(w,root);
        MCDHomeEarlyPass(MCDHomeScopedTable);
        if(!MCDEarlyHome.count){MCDApplyHome(w,root);MCDApplyShortcuts(w,root);}
        if((MCDSkinEnabled||MCDClassicHeaderEnabled)&&!MCDSkinCapturePending)MCDApplySkin(w,root);
    }else if(root==MCDRetainedMineRoot&&MCDMyEnabled.count){
        if(!MCDObserveMineTable(w,root,nil))return;
        UITableView *table=MCDMineScopedTable;
        if(!table||!MCDMineVisualContext(w,table))return;
        MCDMineLayoutReview(table);
        for(UITableViewCell *cell in table.visibleCells){
            NSIndexPath *path=[table indexPathForCell:cell];
            if(path)MCDPreDisplayMyCell(w,table,cell,path);
        }
    }
}
static NSMutableSet<NSString *> *MCD59RootLifeHooks;
static void MCD59ObserveChildLife(Class cls,SEL sel,BOOL disappearing){
    Method method=class_getInstanceMethod(cls,sel);if(!method||method_getNumberOfArguments(method)!=3)return;
    NSString *key=[NSString stringWithFormat:@"%@:%@",NSStringFromClass(cls),NSStringFromSelector(sel)];
    if(!MCD59RootLifeHooks)MCD59RootLifeHooks=[NSMutableSet set];if([MCD59RootLifeHooks containsObject:key])return;
    void(*original)(id,SEL,BOOL)=(void(*)(id,SEL,BOOL))method_getImplementation(method);if(!original)return;
    IMP hook=imp_implementationWithBlock(^(UIViewController *root,BOOL animated){
        original(root,sel,animated);
        if(root!=MCDRetainedHomeRoot&&root!=MCDRetainedMineRoot)return;
        if(disappearing){MCDParkRetainedChild(MCDActiveWindow());}
        else if(MCDParkedNavigation||MCDStandaloneParkedChild){
            MCDStandalonePrepareParkedReturn(root);MCDPreDisplayRoot(root);MCDMarkEndpointDirty(root);
            // Run full structural checks only once the actual presenter is ready.
            dispatch_async(dispatch_get_main_queue(),^{MCDRefreshBinding();});
        }
    });
    if(!class_addMethod(cls,sel,hook,method_getTypeEncoding(method)))method_setImplementation(class_getInstanceMethod(cls,sel),hook);
    [MCD59RootLifeHooks addObject:key];
}
static void MCDObserveRootAppearance(Class cls){
    SEL sel=@selector(viewWillAppear:);Method method=class_getInstanceMethod(cls,sel);
    if(!method||method_getNumberOfArguments(method)!=3)return;
    char ret[8]={0},arg[8]={0};method_getReturnType(method,ret,sizeof(ret));method_getArgumentType(method,2,arg,sizeof(arg));
    if(ret[0]!='v'||(arg[0]!='B'&&arg[0]!='c'))return;
    IMP raw=method_getImplementation(method);if(!raw)return;
    if(!MCDRootAppearIMPs)MCDRootAppearIMPs=[NSMutableSet set];
    if([MCDRootAppearIMPs containsObject:[NSValue valueWithPointer:(const void *)raw]])return;
    void(*original)(id,SEL,BOOL)=(void(*)(id,SEL,BOOL))raw;
    IMP hook=imp_implementationWithBlock(^(UIViewController *controller,BOOL animated){
        if(MCDRootLayoutBusy||(controller!=MCDRetainedHomeRoot&&controller!=MCDRetainedMineRoot)){
            original(controller,sel,animated);return;
        }
        MCDRootLayoutBusy=YES;
        @try{original(controller,sel,animated);MCDStandalonePrepareParkedReturn(controller);MCDPreDisplayRoot(controller);MCDMarkEndpointDirty(controller);
            if(MCDParkedNavigation&&controller.transitionCoordinator){
                __weak UIViewController *expected=controller;
                [controller.transitionCoordinator animateAlongsideTransition:nil completion:^(id<UIViewControllerTransitionCoordinatorContext> ctx){
                    // The UIKit transition context is only valid during this
                    // completion. Capture the scalar result here, never defer
                    // a message to the context object onto the next run loop.
                    BOOL cancelled=ctx.isCancelled;
                    dispatch_async(dispatch_get_main_queue(),^{
                        UIViewController *root=expected;if(!root||(root!=MCDRetainedHomeRoot&&root!=MCDRetainedMineRoot))return;
                        if(cancelled){MCDLogRecord(@"root_return_cancelled",root,1,0,0,NO);MCDParkRetainedChild(MCDActiveWindow());}
                        else MCDRefreshBinding();
                    });
                }];
            }
        }
        @finally{MCDRootLayoutBusy=NO;}
    });
    if(!class_addMethod(cls,sel,hook,method_getTypeEncoding(method)))method_setImplementation(method,hook);
    [MCDRootAppearIMPs addObject:[NSValue valueWithPointer:(const void *)hook]];
}
static void MCDObserveRootLayout(UIViewController *root){
    if(!root)return;Class cls=object_getClass(root);
    const char *image=class_getImageName(cls);
    NSString *appPrefix=[NSBundle.mainBundle.bundlePath stringByAppendingString:@"/"];
    if(!image||![[NSString stringWithUTF8String:image] hasPrefix:appPrefix])return;
    MCDObserveRootAppearance(cls);MCD59ObserveChildLife(cls,@selector(viewWillDisappear:),YES);MCD59ObserveChildLife(cls,@selector(viewDidAppear:),NO);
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
        @try{
            original(controller,sel);
            MCDDiagMark(controller==MCDRetainedHomeRoot?MCD_DIAG_HOME:MCD_DIAG_MINE,MCD_DIAG_LAYOUT);
            // Avoid destructive path checks mid-layout only if every enabled
            // home view is still owned and matches its exact visible shape.
            if(!MCDGuardVisualPass(controller,nil))MCDPreDisplayRoot(controller);
            else if(controller==MCDRetainedHomeRoot)MCDSkinApplyContrast(controller.viewIfLoaded.window,controller);
            MCDMarkEndpointDirty(controller);
        }
        @finally{MCDRootLayoutBusy=NO;}
    });
    if(!class_addMethod(cls,sel,hook,method_getTypeEncoding(method)))method_setImplementation(method,hook);
    [MCDRootLayoutIMPs addObject:[NSValue valueWithPointer:(const void *)hook]];
}
static BOOL MCDTargetVisualBusy;
static BOOL MCDTargetVisualContext(UIView *v,UIWindow **window,UIViewController **root){
    UIWindow *w=v.window;UIViewController *home=MCDRetainedHomeRoot?:MCDEarlyHomeRoot;
    if(!w||!home||w!=MCDActiveWindow()||MCDMenuPending||MCDSettings.presentingViewController||
       !MCDInside(v,home.viewIfLoaded)||MCDTop(w.rootViewController)!=home||
       !MCDSafeEndpointRoot(w,home)||MCDTabs(home).selectedIndex!=0)return NO;
    *window=w;*root=home;return YES;
}
static void MCDTargetVisualPass(UIView *v,BOOL marketing){
    if(!NSThread.isMainThread||MCDTargetVisualBusy||MCDUpdatingHeights)return;
    UIWindow *w=nil;UIViewController *root=nil;
    if(!MCDTargetVisualContext(v,&w,&root)){
        MCDLogRecord(@"target_context_skip",v,marketing,v.window!=nil,UIApplication.sharedApplication.applicationState,YES);return;
    }
    MCDTargetVisualBusy=YES;
    @try{
        if(marketing&&MCDMarketingEnabled)MCDLockKnownMarketing(w,root,(UITableViewCell *)v);
        else if(!marketing&&(MCDSkinEnabled||MCDClassicHeaderEnabled)&&!MCDSkinCapturePending&&!MCDRootLayoutBusy){
            BOOL stable=MCDSkinCanRetainRoot(root)&&MCDSkinPairLayer.superlayer==v.layer;
            if(stable)for(CALayer *layer in v.layer.sublayers)
                if(layer!=MCDSkinPairLayer&&layer.zPosition>=MCDSkinPairLayer.zPosition){stable=NO;break;}
            if(!stable)MCDApplySkin(w,root);
        }
    }@finally{MCDTargetVisualBusy=NO;}
}
static void MCDInstallVisualTargetHook(NSString *name,Class base,SEL sel,BOOL marketing){
    Class cls=MCDExactAppClass(name,base);if(!cls)return;
    Method m=class_getInstanceMethod(cls,sel);
    if(!m||method_getNumberOfArguments(m)!=2)return;
    char result[8]={0};method_getReturnType(m,result,sizeof(result));if(result[0]!='v')return;
    static NSMutableSet<NSString *> *installed;
    if(!installed)installed=[NSMutableSet set];
    NSString *key=[NSString stringWithFormat:@"%@:%@",name,NSStringFromSelector(sel)];
    if([installed containsObject:key])return;
    IMP raw=method_getImplementation(m);if(!raw)return;
    void(*original)(id,SEL)=(void(*)(id,SEL))raw;
    IMP hook=imp_implementationWithBlock(^(UIView *v){
        original(v,sel);
        if(object_getClass(v)==cls)MCDTargetVisualPass(v,marketing);
    });
    if(!class_addMethod(cls,sel,hook,method_getTypeEncoding(m))){
        Method own=class_getInstanceMethod(cls,sel);
        if(!own){imp_removeBlock(hook);return;}
        method_setImplementation(own,hook);
    }
    [installed addObject:key];
}
static void MCDInstallVisualTargets(void){
    // This hook is only on the proved app Home controller. It queues the
    // early window check even when the initial view has not become active.
    if(MCDMarketingEnabled||MCDShortcutsEnabled||MCDYellowEnabled||MCDSkinEnabled||MCDClassicHeaderEnabled){
        Class cls=MCDExactAppClass(@"MCDHomePageViewController",UIViewController.class);
        SEL sel=@selector(viewWillAppear:);static BOOL installed=NO;
        Method m=cls?class_getInstanceMethod(cls,sel):NULL;
        if(!installed&&m&&method_getNumberOfArguments(m)==3){
            char ret[8]={0},arg[8]={0};method_getReturnType(m,ret,sizeof(ret));method_getArgumentType(m,2,arg,sizeof(arg));
            IMP raw=method_getImplementation(m);
            if(raw&&ret[0]=='v'&&(arg[0]=='B'||arg[0]=='c')){
                void(*original)(id,SEL,BOOL)=(void(*)(id,SEL,BOOL))raw;
                IMP hook=imp_implementationWithBlock(^(UIViewController *vc,BOOL animated){
                    original(vc,sel,animated);
                    if(object_getClass(vc)==cls&&NSThread.isMainThread)MCDEarlyRegisterScenes();
                });
                if(!class_addMethod(cls,sel,hook,method_getTypeEncoding(m)))method_setImplementation(class_getInstanceMethod(cls,sel),hook);
                installed=YES;
            }
        }
    }
    if(MCDMarketingEnabled){
        MCDInstallVisualTargetHook(@"MCDHomeCalendarAndStoreCell",UITableViewCell.class,@selector(layoutSubviews),YES);
        MCDInstallVisualTargetHook(@"MCDHomeCalendarAndStoreCell",UITableViewCell.class,@selector(didMoveToWindow),YES);
    }
    if(MCDSkinEnabled||MCDClassicHeaderEnabled)MCDInstallVisualTargetHook(@"MCDTwoBigItemView",UIView.class,@selector(layoutSubviews),NO);
}
#include "MCDPresentation.inc"
#include "MCDMenuBanner.inc"
// V64: exact original home controller _tableView and _topFloatView were
// verified in the provided IPA. No swizzle of UIScrollView, native
// scrollViewDidScroll: or ordering gestures. Only the opted-in root may
// disable its own table pan; other roots and any unknown rows fail open.
// The true-device video showed only the literal end-of-list marker.
// IPA confirms MCDHomeFooterView owns a UILabel plus two UIView lines.
// No implicit acceptance of noninteractive labels/images or unknown footer.
static BOOL MCDHomeScrollFooterMarker(UIView *footer){
    Class cls=MCDExactAppClass(@"MCDHomeFooterView",UIView.class);
    UILabel *title=MCDReadExactObjectIvar(footer,cls,"_labTitle","@\"UILabel\"");
    UIView *left=MCDReadExactObjectIvar(footer,cls,"_leftLine","@\"UIView\"");
    UIView *right=MCDReadExactObjectIvar(footer,cls,"_rightLine","@\"UIView\"");
    if(![title isMemberOfClass:UILabel.class]||![title.text isEqualToString:@"我是有底线的"]||
       ![left isMemberOfClass:UIView.class]||![right isMemberOfClass:UIView.class]||
       left==right||title.superview!=footer||left.superview!=footer||right.superview!=footer)return NO;
    if(footer.subviews.count!=3||title.subviews.count||left.subviews.count||right.subviews.count)return NO;
    for(UIView *v in @[footer,title,left,right])
        for(UIGestureRecognizer *g in v.gestureRecognizers)if(g.enabled)return NO;
    return YES;
}
static CGFloat MCDHomeScrollVisibleBottom(UITableView *table){
    UIWindow *w=table.window;if(!w)return NAN;
    CGRect clip=CGRectIntersection(MCDRect(table,w),w.safeAreaLayoutGuide.layoutFrame);
    clip=CGRectIntersection(clip,w.bounds);
    for(UIView *p=table.superview;p&&p!=w;p=p.superview)
        if(p.clipsToBounds)clip=CGRectIntersection(clip,MCDRect(p,w));
    for(id item in @[(id)MCDStandalonePanel?:NSNull.null,(id)MCDRetainedTabRoots.tabBar?:NSNull.null]){
        if(item==NSNull.null)continue;
        UIView *bar=item;if(!MCDLive(bar,w))continue;
        CGRect barFrame=MCDRect(bar,w);
        if(CGRectIntersectsRect(clip,barFrame)){
            CGFloat y=MIN(CGRectGetMaxY(clip),CGRectGetMinY(barFrame));
            clip.size.height=y-CGRectGetMinY(clip);
        }
    }
    if(CGRectIsNull(clip)||CGRectIsEmpty(clip))return NAN;
    CGRect inTable=[table convertRect:clip fromView:w];
    CGFloat bottom=CGRectGetMaxY(inTable);
    return isfinite(bottom)&&bottom>0?bottom:NAN;
}
static BOOL MCDHomeScrollKnownRows(UITableView *table){
    UIEdgeInsets i=table.adjustedContentInset;CGFloat bottom=MIN(CGRectGetHeight(table.bounds)-i.top-i.bottom,MCDHomeScrollVisibleBottom(table));
    if(!isfinite(bottom)||bottom<=0)return NO;
    if(!mcd_home_scroll_top(table.contentOffset.y,i.top,i.bottom,CGRectGetHeight(table.bounds))||
       !isfinite(table.contentSize.height)||table.contentSize.height<=0||table.editing||
       table.hasUncommittedUpdates||MCDUpdatingHeights||table.refreshControl.refreshing)return NO;
    UIView *header=table.tableHeaderView;
    if(header&&!header.hidden&&!mcd_home_scroll_row_allowed(CGRectGetMinY(header.frame),CGRectGetMaxY(header.frame),bottom,false))return NO;
    NSInteger sections=table.numberOfSections,seen=0;
    if(sections<=0||sections>8)return NO;
    NSArray<UIView *> *hidden=@[(id)MCDShortcutsContent?:NSNull.null,(id)MCDMarketingContent?:NSNull.null,(id)MCDYellowContent?:NSNull.null];
    for(NSInteger section=0;section<sections;section++){
        NSInteger rows=[table numberOfRowsInSection:section];
        if(rows<0||rows>20||seen+rows>20)return NO;
        seen+=rows;
        CGRect supplementary[2]={[table rectForHeaderInSection:section],[table rectForFooterInSection:section]};
        for(unsigned j=0;j<2;j++)if(!CGRectIsNull(supplementary[j])&&CGRectGetHeight(supplementary[j])>1&&
            !mcd_home_scroll_row_allowed(CGRectGetMinY(supplementary[j]),CGRectGetMaxY(supplementary[j]),bottom,false))return NO;
        for(NSInteger row=0;row<rows;row++){
            NSIndexPath *path=[NSIndexPath indexPathForRow:row inSection:section];
            CGRect r=[table rectForRowAtIndexPath:path];BOOL owned=NO;
            for(id item in hidden){
                if(item==NSNull.null)continue;
                UIView *v=item;MCDLab13HiddenRecord *record=[MCDHiddenRecords objectForKey:v];
                if(record.table==table&&[record.path isEqual:path]&&MCDVisualBound(v)&&v==record.cell.contentView){
                    owned=YES;break;
                }
            }
            if(!mcd_home_scroll_row_allowed(CGRectGetMinY(r),CGRectGetMaxY(r),bottom,owned))return NO;
        }
    }
    if(!seen)return NO;
    UIView *footer=table.tableFooterView;
    if(footer&&!footer.hidden&&CGRectGetMaxY(footer.frame)>bottom+1){
        if(!MCDHomeScrollFooterMarker(footer))return NO;
    }
    return YES;
}
static void MCDApplyHomeScroll(UIWindow *w,UIViewController *root){
    if(!MCDHomeScrollEnabled||!w||root!=MCDRetainedHomeRoot||
       !MCDShortcutsEnabled||!MCDMarketingEnabled||!MCDYellowEnabled||
       !MCDShortcutsApplied||!MCDMarketingApplied||!MCDYellowApplied||
       MCDSafeEndpointRoot(w,root)!=MCDRetainedTabRoots||MCDRetainedTabRoots.selectedIndex!=0||
       !MCDAtHome(w,root)){MCDRestoreHomeScroll();return;}
    Class cls=MCDExactAppClass(@"MCDHomePageViewController",UIViewController.class);
    UITableView *table=MCDReadExactObjectIvar(root,cls,"_tableView","@\"UITableView\"");
    if(![table isKindOfClass:UITableView.class]||table.window!=w||!MCDInside(table,root.viewIfLoaded)||
       table!=MCDHomeScopedTable||object_getClass(table)!=MCDScopedTableClass||
       !table.dataSource||!table.delegate||table.dataSource!=MCDHomeScopedSource||table.delegate!=MCDHomeScopedDelegate||
       table==MCDMineScopedTable||table==MCDMyDelegate.table||
       !MCDGuardOwned(MCDShortcutsContent,MCDShortcutsCell,table)||
       !MCDGuardOwned(MCDMarketingContent,MCDMarketingCell,table)||
       !MCDGuardOwned(MCDYellowContent,MCDYellowCell,table)||
       !MCDVisualBound(MCDShortcutsContent)||!MCDVisualBound(MCDMarketingContent)||!MCDVisualBound(MCDYellowContent)||
       !MCDHomeScrollKnownRows(table)){MCDRestoreHomeScroll();return;}
    if(MCDHomeScrollOwned&&(MCDHomeScrollOwned!=table||MCDHomeScrollSource!=table.dataSource||
       MCDHomeScrollDelegate!=table.delegate))MCDRestoreHomeScroll();
    // The native floating shortcuts appear only after scrolling; refuse
    // to freeze an already elevated floating bar. Never hide it by guess.
    UIView *floating=MCDReadExactObjectIvar(root,cls,"_topFloatView","@\"MCDHomePageTopFloatView\"");
    if(floating&&[floating isKindOfClass:UIView.class]&&MCDLive(floating,w)&&
       CGRectIntersectsRect(MCDRect(floating,w),w.bounds)){MCDRestoreHomeScroll();return;}
    if(MCDHomeScrollOwned==table&&!table.scrollEnabled)return;
    if(!table.scrollEnabled||table.dragging||table.tracking||table.decelerating)return;
    MCDHomeScrollOwned=table;MCDHomeScrollSource=table.dataSource;MCDHomeScrollDelegate=table.delegate;
    table.scrollEnabled=NO;
}
static void MCDRefreshBinding(void) {
    // App switcher snapshot retains the current UI; never mutate it inactive.
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    if(MCDSettings.presentingViewController || MCDSettings.isBeingPresented || MCDSettings.isBeingDismissed || MCDMenuPending){MCDRestoreHomeScroll();MCDRestoreMenuBanner();return;}
    // Do not detach a live recognizer or move its view during a recognized long press.
    if(MCDMinePress.state==UIGestureRecognizerStateBegan||MCDMinePress.state==UIGestureRecognizerStateChanged)return;
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDDiagnosticPresenter(w);
    MCDApplyMenuBanner(w,top); // before parking an exact menu child
    if(top!=MCDRetainedHomeRoot||!MCDHomeScrollEnabled)MCDRestoreHomeScroll();
    if(MCDParkRetainedChild(w))return;
    if(!w&&MCDKeyboard&&MCDParkedNavigation&&MCDRetainedRootWindow){
        MCDDormantMode mode=MCD_DORMANT_NONE;
        if(MCDRetainedChildContext(MCDRetainedRootWindow,&mode)==MCDParkedNavigation&&mode==MCDParkedMode){
            MCDLogRecord(@"root_hold_child_keyboard",MCDParkedNavigation,mode,0,0,YES);return;
        }
    }
    if(top)MCDStandaloneResumeAttempts();
    MCDStandaloneFlushPending(w,top);
    if(!MCDStandaloneEnabled)MCDRestoreStandalone();
    if(top && MCDIsMine(top))
        for(UITableView *pending in MCDPendingHeightTables.allObjects)if(MCDInside(pending,top.viewIfLoaded))MCDFlushHeightRestore(pending);
    if(!top&&!MCDArmed&&!MCDKeyboard&&w&&!UIAccessibilityIsVoiceOverRunning()&&!UIAccessibilityIsSwitchControlRunning()){MCDRemoveRecovery();return;}
    if(MCDArmed||!top||MCDSensitiveController(top)||UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning()){
        MCDLogRecord(@"root_clear_reason",top,4,MCDArmed,top?MCDSensitiveController(top):0,NO);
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
        if(MCDRetainedTransitionIdentity(w)){MCDLogRecord(@"root_hold_transition",top,2,0,0,YES);return;}
        MCDLogRecord(@"root_clear_reason",top,3,0,0,NO);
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
        if(!retained)MCDRestoreHomeScroll();
        if(retained){
            MCDColdMark(&MCDColdRoot);
            MCDFrameProbeMaybeStart(top);
            MCDObserveRootLayout(MCDRetainedHomeRoot);MCDObserveRootLayout(MCDRetainedMineRoot);
            MCDObservationMaybeStart(w,top);
            // Never restore the other, verified offscreen root just because
            // the person taps a neighboring endpoint. On actual root change
            // or suspect identity, original behavior restores it.
            if(top==MCDRetainedHomeRoot){MCDMineShieldDrop(2);MCDReconcileHome(w,top);MCDApplyHomeScroll(w,top);}
            else if(top==MCDRetainedMineRoot)MCDApplyMy(w,top);
        }
        // A verified Home-to-Mine switch must not remove the retained
        // home skin. Real root replacement/unsafe pages still restore.
        if((retained||MCDRetainedTransitionIdentity(w))&&top==MCDRetainedMineRoot&&(MCDSkinCanvasIdentity(MCDRetainedHomeRoot)||MCDClassicHeaderIdentity(MCDRetainedHomeRoot))){
            MCDHomeEmblemPause();MCDLogRecord(@"skin_hold_offscreen",MCDSkinPairHost,MCDSkinPairLayer.superlayer!=nil,MCDSkinCanRetainRoot(MCDRetainedHomeRoot),0,YES);
        }else MCDApplySkin(w,top);
        if(MCDTabs(top).selectedIndex==0){
            MCDHomeStatus=[NSString stringWithFormat:@"快捷入口：%@；营销区：%@；黄色点餐条：%@；滚动：%@",
                MCDShortcutsApplied?@"已隐藏":(MCDShortcutsEnabled?@"等待匹配":@"关闭"),
                MCDMarketingApplied?@"已隐藏":(MCDMarketingEnabled?@"等待匹配":@"关闭"),
                MCDYellowApplied?@"已隐藏":(MCDYellowEnabled?@"等待匹配":@"关闭"),
                MCDHomeScrollOwned?@"已锁定":(MCDHomeScrollEnabled?@"等待安全布局":@"关闭")];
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
    if(MCDStandaloneContext(w,top)||(MCDTwoTabEnabled&&MCDPreviewValid(w,top)))MCDColdMark(&MCDColdTabs);
    MCDRefreshRecovery(w,top,mine);
}
static void MCDStartBinding(void) {
    MCDLoadPreferences();MCDEarlyRegisterScenes();MCDInstallVisualTargets();MCDObservationArm();
    MCDStartDirtyObserver();MCDArmBinding();MCDStandaloneResumeAttempts();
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
        MCDLogLoadEarly();
        id adPrefs=[NSUserDefaults.standardUserDefaults objectForKey:MCDPreferenceKey];
        NSDictionary *prefs=[adPrefs isKindOfClass:NSDictionary.class]?adPrefs:@{};
        MCDColdArmPrelaunch(prefs); // exact-class first lifecycle, before queued binding
        MCDAdLoad(prefs);
        MCDAdInstall();
        dispatch_async(dispatch_get_main_queue(), ^{
            MCDColdStarted=CACurrentMediaTime();
            MCDLoadPreferences();MCDInstallVisualTargets();
            NSDate *startupDate=[NSDate date];
            NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
            // Early weak registration only: existing scene/window/root
            // identities, no view loading and no visual change pre-active.
            [center addObserverForName:UISceneWillConnectNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDEarlyRegisterScenes(); }];
            [center addObserverForName:UISceneDidActivateNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDLogRecord(@"scene_active",nil,0,0,0,NO);MCDEarlyRegisterScenes(); MCDArmBinding(); }];
            [center addObserverForName:UIWindowDidBecomeVisibleNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(NSNotification *note){
                    if([note.object isKindOfClass:UIWindow.class])MCDEarlyRegisterWindow(note.object);
                }];
            [center addObserverForName:UIWindowDidBecomeKeyNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(NSNotification *note){
                    UIWindow *w=note.object;
                    if([w isKindOfClass:UIWindow.class]&&w.windowLevel==UIWindowLevelNormal&&w.isKeyWindow){
                        MCDEarlyRegisterWindow(w);
                        MCDColdMark(&MCDColdKey);MCDArmBinding();
                    }
                }];
            [center addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDColdMark(&MCDColdActive);if(MCDSkinCapturePending)MCDSkinCaptureReady=YES; MCDStartBinding(); MCDRefreshPanel(); if([MCDSettings isKindOfClass:UINavigationController.class]) { UIViewController *controller=((UINavigationController *)MCDSettings).topViewController; if([controller isKindOfClass:MCDLab14Settings.class]) [((MCDLab14Settings *)controller).tableView reloadData]; } }];
            [center addObserverForName:UIApplicationWillResignActiveNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDLogRecord(@"resign",nil,0,0,0,NO);MCDColdCoverDrop(3);MCDMineShieldReset();MCDFrameProbeStop();MCDFrameProbeRoot=nil;MCDBindTurns=0; MCDGuardStop(); MCDObservationStopPage(MCD_DIAG_HOME,MCD_OBSERVE_STOP_BACKGROUND); MCDObservationStopPage(MCD_DIAG_MINE,MCD_OBSERVE_STOP_BACKGROUND); MCDStandaloneSuspendAttempts(); ++MCDMenuGeneration; MCDMenuPending=NO; MCDRemoveRecovery(); MCDDirtyMask=0; [MCDBindingTimer invalidate]; MCDBindingTimer=nil;
                    if(MCDMyDelegate.table){if(!MCDPendingHeightTables)MCDPendingHeightTables=[NSHashTable weakObjectsHashTable];[MCDPendingHeightTables addObject:MCDMyDelegate.table];}
                    MCDDetachMine(); MCDPanel.hidden=YES;MCDHomeEmblemPause();MCDLogFlushAsync(); }];
            [center addObserverForName:UIKeyboardWillShowNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=YES; MCDGuardStop(); MCDObservationStopPage(MCD_DIAG_HOME,MCD_OBSERVE_STOP_MODAL); MCDObservationStopPage(MCD_DIAG_MINE,MCD_OBSERVE_STOP_MODAL); MCDStandaloneSuspendAttempts(); MCDRefreshBinding(); MCDPanel.hidden=YES; }];
            [center addObserverForName:UIKeyboardDidHideNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=NO; MCDStandaloneResumeAttempts(); MCDRefreshBinding(); MCDRefreshPanel(); }];
            MCDEarlyRegisterScenes();
            if(UIApplication.sharedApplication.applicationState==UIApplicationStateActive)MCDColdMark(&MCDColdActive);
            if(MCDActiveWindow())MCDColdMark(&MCDColdKey);
            MCDStartBinding();
            // Cleanup does not compete with first binding and never deletes
            // files created/modified during this session.
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
                NSFileManager *fm=NSFileManager.defaultManager;
                for(NSString *name in [fm contentsOfDirectoryAtPath:NSTemporaryDirectory() error:nil]){
                    NSString *prefix=@"MCD-UI-Diagnostic-";
                    if(![name hasPrefix:prefix]||![name hasSuffix:@".json"]||name.length!=prefix.length+36+5)continue;
                    NSString *uuid=[name substringWithRange:NSMakeRange(prefix.length,36)];
                    if(![[NSUUID alloc] initWithUUIDString:uuid])continue;
                    NSString *path=[NSTemporaryDirectory() stringByAppendingPathComponent:name];
                    NSDictionary *attrs=[fm attributesOfItemAtPath:path error:nil];
                    NSDate *mtime=attrs[NSFileModificationDate];
                    if([attrs[NSFileType] isEqual:NSFileTypeRegular]&&mtime&&[mtime compare:startupDate]==NSOrderedAscending)
                        [fm removeItemAtPath:path error:nil];
                }
            });
        });
    }
}
