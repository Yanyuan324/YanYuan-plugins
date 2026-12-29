#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>
#import <math.h>
#import <QuartzCore/QuartzCore.h>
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


static UIViewController *MCDPresenter(UIWindow *w) {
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
        @"麦当劳APP更便宜！",@"麦当劳APP更便宜!",@"麦当劳APP更便宜",@"我的优惠券"];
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
    return @{@"window":MCDFrame(w.bounds),@"controllers":controllers,@"nodes":nodes,@"liquidGlass":glass,@"barInventory":barInventory,
        @"truncated":@(truncated),@"homeWholeWindow":@(mask==3),@"homeCurrentPage":@(topHome),
        @"tabNodeIDs":tabIDs,@"nativeTabMapping":@(mapping),@"mappingStatus":mappingStatus,@"voiceOver":@(UIAccessibilityIsVoiceOverRunning()),
        @"switchControl":@(UIAccessibilityIsSwitchControlRunning())};
}
// V11: read-only, user-driven. A non-key compact window isolates controls from
// app gestures. No page collection or export is triggered by a timer.
static NSMutableArray<NSDictionary *> *MCDPages;
static BOOL MCDPromptShown=NO, MCDPromptQueued=NO, MCDKeyboard=NO, MCDArmed=NO, MCDExporting=NO, MCDFinished=NO;
static NSUInteger MCDPromptAttempts=0, MCDExportGeneration=0;
static __weak UIAlertController *MCDPrompt;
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
    return [NSJSONSerialization dataWithJSONObject:@{@"schema":@"mcd-ui-diagnostic-11",
        @"labelLegend":MCDKnownNames(),@"pages":MCDPages?:@[]} options:NSJSONWritingSortedKeys error:nil];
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
        NSData *part=[NSJSONSerialization dataWithJSONObject:@{@"schema":@"mcd-ui-diagnostic-11",
            @"part":@(i+1),@"totalParts":@(MCDPages.count),@"labelLegend":MCDKnownNames(),@"pages":@[MCDPages[i]]}
            options:NSJSONWritingSortedKeys error:nil];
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
static void MCDLaunchSchedule(void);
static void MCDLaunch(void) {
    MCDLaunchSchedule();
    if (MCDPrompt.presentingViewController || MCDPrompt.isBeingPresented) return;
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDPresenter(w);
    if (!top) return;
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 11：手动诊断"
        message:@"主动开启临时诊断面板，拖动面板上方文字可移动。停留在首页、设置或其它公开展示页面后，点击采集公开页，最多5页。最后点结束导出并保存JSON；不要采集登录、账户、订单、购物车或付款页。不会记录原始文字、账号、订单或图片。"
        preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"开启手动诊断" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){
        MCDPromptShown=YES; MCDArm();
    }]];
    [a addAction:[UIAlertAction actionWithTitle:@"不诊断" style:UIAlertActionStyleCancel handler:^(__unused UIAlertAction *act){ MCDPromptShown=YES; }]];
    MCDPrompt=a;
    [top presentViewController:a animated:YES completion:^{
        if (a.presentingViewController && a.viewIfLoaded.window==w) MCDPromptShown=YES;
    }];
}
static void MCDLaunchSchedule(void) {
    if (MCDPromptShown || MCDPromptQueued || MCDPromptAttempts>=31) return;
    MCDPromptQueued=YES;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        MCDPromptQueued=NO;
        if (MCDPromptShown || MCDPromptAttempts>=31) return;
        ++MCDPromptAttempts; MCDLaunch();
    });
}
__attribute__((constructor)) static void MCDStart(void) {
    @autoreleasepool {
        NSString *bundle=NSBundle.mainBundle.bundleIdentifier;
        NSString *version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
        NSString *build=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
        if (![bundle isEqualToString:@MCD_TARGET_BUNDLE_ID] || ![version isEqualToString:@MCD_TARGET_VERSION] ||
            ![build isEqualToString:@MCD_TARGET_BUILD]) return;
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
                usingBlock:^(__unused NSNotification *note){ MCDLaunchSchedule(); MCDRefreshPanel(); }];
            [center addObserverForName:UIApplicationWillResignActiveNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDPanel.hidden=YES; }];
            [center addObserverForName:UIKeyboardWillShowNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=YES; MCDPanel.hidden=YES; }];
            [center addObserverForName:UIKeyboardDidHideNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=NO; MCDRefreshPanel(); }];
            MCDLaunchSchedule();
        });
    }
}
