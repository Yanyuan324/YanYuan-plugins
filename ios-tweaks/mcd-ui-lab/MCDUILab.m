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
static BOOL MCDStillBound(UIWindow *w, UITabBar *bar, NSArray<UIView *> *row) {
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
    return @{@"window":MCDFrame(w.bounds),@"controllers":controllers,@"nodes":nodes,@"liquidGlass":glass,
        @"truncated":@(truncated),@"homeWholeWindow":@(mask==3),@"homeCurrentPage":@(topHome),
        @"tabNodeIDs":tabIDs,@"nativeTabMapping":@(mapping),@"mappingStatus":mappingStatus,@"voiceOver":@(UIAccessibilityIsVoiceOverRunning()),
        @"switchControl":@(UIAccessibilityIsSwitchControlRunning())};
}
// Temporary, user-initiated diagnostic only; no home UI mutation, no production gesture.
static NSMutableArray<NSDictionary *> *MCDPages;
static NSUInteger MCDGeneration=0, MCDPromptAttempts=0;
static BOOL MCDPromptShown=NO, MCDPromptQueued=NO, MCDKeyboard=NO;
static __weak UIAlertController *MCDPrompt;
static __weak UIWindow *MCDProbeWindow;
static __weak UIViewController *MCDProbePage;
static NSArray<UIView *> *MCDProbeRow;
static UILongPressGestureRecognizer *MCDProbe;
static NSMutableDictionary *MCDProbeReport;
static NSTimer *MCDProbeWatch;
static void MCDClearProbe(void) {
    [MCDProbeWatch invalidate]; MCDProbeWatch=nil;
    if (MCDProbe.view) [MCDProbe.view removeGestureRecognizer:MCDProbe];
    MCDProbe=nil; MCDProbeWindow=nil; MCDProbePage=nil; MCDProbeRow=nil;
}
static BOOL MCDProbeContext(void) {
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDPresenter(w);
    UITabBar *bar=(UITabBar *)MCDProbeRow.firstObject.superview;
    return w && w==MCDProbeWindow && top==MCDProbePage && !MCDKeyboard &&
        !UIAccessibilityIsVoiceOverRunning() && !UIAccessibilityIsSwitchControlRunning() &&
        MCDStillBound(w,bar,MCDProbeRow) && MCDAtHome(w,top);
}
@interface MCDLab10Probe : NSObject <UIGestureRecognizerDelegate>
- (void)probe:(UILongPressGestureRecognizer *)g;
@end
@implementation MCDLab10Probe
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)g shouldReceiveTouch:(UITouch *)touch {
    if (g!=MCDProbe || MCDKeyboard || UIApplication.sharedApplication.applicationState!=UIApplicationStateActive ||
        !MCDProbeContext()) return NO;
    // Count only anonymous acceptance/rejection, not touch locations.
    NSString *reason=nil;
    CGPoint point=[touch locationInView:MCDProbeWindow];
    CGRect bounds=MCDProbeWindow.bounds;
    if (!MCDInside(touch.view,g.view)) reason=@"outsideHost";
    else if (point.y<CGRectGetMinY(bounds)+MCDProbeWindow.safeAreaInsets.top+48 ||
             point.y>CGRectGetMaxY(bounds)-MCDProbeWindow.safeAreaInsets.bottom-54) reason=@"edgeExcluded";
    for (UIView *v=touch.view;!reason && v && v!=g.view;v=v.superview) {
        if (MCDSkipText(v) || [v isKindOfClass:UIControl.class] || [v isKindOfClass:UITabBar.class] ||
            [v isKindOfClass:UINavigationBar.class]) { reason=@"controlExcluded"; break; }
        for (UIGestureRecognizer *r in v.gestureRecognizers)
            if (r.enabled && ([r isKindOfClass:UITapGestureRecognizer.class] ||
                              [r isKindOfClass:UILongPressGestureRecognizer.class])) { reason=@"localGestureExcluded"; break; }
    }
    NSString *k=reason?@"rejectedTouch":@"acceptedTouch";
    MCDProbeReport[k]=@([MCDProbeReport[k] unsignedIntegerValue]+1);
    if(reason) MCDProbeReport[reason]=@([MCDProbeReport[reason] unsignedIntegerValue]+1);
    return reason==nil;
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)g {
    if (g!=MCDProbe || MCDKeyboard || !MCDProbeContext()) return NO;
    MCDProbeReport[@"shouldBegin"]=@([MCDProbeReport[@"shouldBegin"] unsignedIntegerValue]+1);
    return g.numberOfTouches==3;
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)g shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer *)other {
    return g==MCDProbe && other!=MCDProbe;
}
- (void)probe:(UILongPressGestureRecognizer *)g {
    if (g!=MCDProbe) return;
    NSString *key=nil;
    if (g.state==UIGestureRecognizerStateBegan) key=@"began";
    else if (g.state==UIGestureRecognizerStateEnded) key=@"ended";
    else if (g.state==UIGestureRecognizerStateCancelled) key=@"cancelled";
    else if (g.state==UIGestureRecognizerStateFailed) key=@"failed";
    if(key) MCDProbeReport[key]=@([MCDProbeReport[key] unsignedIntegerValue]+1);
}
@end
static MCDLab10Probe *MCDProbeTarget;
static void MCDShowResults(UIWindow *w, NSUInteger retries);
static void MCDCapture(UIWindow *w, BOOL probe, NSUInteger generation, NSUInteger retries);
static void MCDScheduleCapture(UIWindow *w, NSUInteger seconds, BOOL probe) {
    NSUInteger generation=++MCDGeneration;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)seconds*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        MCDCapture(w,probe,generation,5);
    });
}
static NSData *MCDReportData(void) {
    return [NSJSONSerialization dataWithJSONObject:@{@"schema":@"mcd-ui-diagnostic-10",
        @"labelLegend":MCDKnownNames(),@"pages":MCDPages?:@[]} options:NSJSONWritingSortedKeys error:nil];
}
static void MCDShare(UIWindow *w) {
    NSData *data=MCDReportData();
    NSMutableArray<NSData *> *parts=[NSMutableArray array];
    const NSUInteger maxPart=4*1024*1024;
    if (data.length && data.length<=maxPart) [parts addObject:data];
    else for (NSUInteger i=0;i<MCDPages.count;i++) {
        NSData *part=[NSJSONSerialization dataWithJSONObject:@{@"schema":@"mcd-ui-diagnostic-10",
            @"part":@(i+1),@"totalParts":@(MCDPages.count),@"labelLegend":MCDKnownNames(),@"pages":@[MCDPages[i]]}
            options:NSJSONWritingSortedKeys error:nil];
        if (!part.length || part.length>maxPart) { [parts removeAllObjects]; break; }
        [parts addObject:part];
    }
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(0.75*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
        UIViewController *top=MCDPresenter(w);
        if (!top || MCDActiveWindow()!=w || UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) return;
        NSMutableArray<NSURL *> *urls=[NSMutableArray array];
        for (NSData *part in parts) {
            NSURL *url=[NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:
                [NSString stringWithFormat:@"MCD-UI-Diagnostic-%@.json",NSUUID.UUID.UUIDString]]];
            if (![part writeToURL:url options:NSDataWritingAtomic|NSDataWritingFileProtectionComplete error:nil]) break;
            [urls addObject:url];
        }
        if (!urls.count || urls.count!=parts.count) {
            for (NSURL *url in urls) [NSFileManager.defaultManager removeItemAtURL:url error:nil];
            UIAlertController *warn=[UIAlertController alertControllerWithTitle:@"诊断文件未生成"
                message:@"报告过大或文件写入失败，请使用复制精简摘要，或重新采集较少页面。"
                preferredStyle:UIAlertControllerStyleAlert];
            [warn addAction:[UIAlertAction actionWithTitle:@"返回结果" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDShowResults(w,3); });
            }]];
            [top presentViewController:warn animated:YES completion:nil];
            return;
        }
        UIActivityViewController *share=[[UIActivityViewController alloc] initWithActivityItems:urls applicationActivities:nil];
        if (share.popoverPresentationController) {
            share.popoverPresentationController.sourceView=top.viewIfLoaded;
            share.popoverPresentationController.sourceRect=CGRectMake(CGRectGetMidX(top.view.bounds),CGRectGetMidY(top.view.bounds),1,1);
        }
        share.completionWithItemsHandler=^(__unused UIActivityType type,BOOL complete,__unused NSArray *items,__unused NSError *e){
            for (NSURL *url in urls) [NSFileManager.defaultManager removeItemAtURL:url error:nil];
            if (!complete) dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDShowResults(w,3); });
        };
        [top presentViewController:share animated:YES completion:nil];
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,300*NSEC_PER_SEC),dispatch_get_main_queue(),^{
            for (NSURL *url in urls) [NSFileManager.defaultManager removeItemAtURL:url error:nil];
        });
    });
}
static void MCDShowResults(UIWindow *w, NSUInteger retries) {
    if (!w || MCDActiveWindow()!=w || UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) return;
    UIViewController *top=MCDPresenter(w);
    if (!top) {
        if (retries) dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDShowResults(w,retries-1); });
        return;
    }
    NSDictionary *last=MCDPages.lastObject;
    NSDictionary *probe=last[@"probe"];
    NSString *probeText=probe?[NSString stringWithFormat:@"\n三指试验：注册%@，接收%@，拒绝%@，开始%@，结束%@。",
        probe[@"installed"]?:@0,probe[@"acceptedTouch"]?:@0,probe[@"rejectedTouch"]?:@0,probe[@"began"]?:@0,probe[@"ended"]?:@0]:@"";
    NSString *msg=[NSString stringWithFormat:@"已收集 %lu 页，本页 %lu 个可见控件%@。%@\n可继续采集下一页，最后分享一个 JSON 文件，不包含账号、订单、图片或任意原始文字。",
        (unsigned long)MCDPages.count,(unsigned long)[last[@"nodes"] count],[last[@"truncated"] boolValue]?@"（达到上限）":@"",probeText];
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 10：诊断结果"
        message:msg preferredStyle:UIAlertControllerStyleAlert];
    if (MCDPages.count<MCD_DIAG_MAX_PAGES)
        [a addAction:[UIAlertAction actionWithTitle:@"20 秒后采集下一页" style:UIAlertActionStyleDefault
            handler:^(__unused UIAlertAction *act){ MCDScheduleCapture(w,20,NO); }]];
    [a addAction:[UIAlertAction actionWithTitle:@"分享累计 JSON 文件" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *act){ MCDShare(w); }]];
    [a addAction:[UIAlertAction actionWithTitle:@"复制精简摘要" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *act){
            NSDictionary *latest=MCDPages.lastObject;
            NSDictionary *brief=@{@"pages":@(MCDPages.count),@"nodes":@([latest[@"nodes"] count]),
                @"homeWholeWindow":latest[@"homeWholeWindow"]?:@NO,@"homeCurrentPage":latest[@"homeCurrentPage"]?:@NO,
                @"tabNodeIDs":latest[@"tabNodeIDs"]?:@[],@"probe":latest[@"probe"]?:@{}};
            NSData *raw=[NSJSONSerialization dataWithJSONObject:brief options:NSJSONWritingSortedKeys error:nil];
            NSString *text=[[NSString alloc] initWithData:raw encoding:NSUTF8StringEncoding];
            if (text.length) [UIPasteboard.generalPasteboard setItems:@[@{@"public.utf8-plain-text":text}]
                options:@{UIPasteboardOptionLocalOnly:@YES,UIPasteboardOptionExpirationDate:[NSDate dateWithTimeIntervalSinceNow:180]}];
        }]];
    [a addAction:[UIAlertAction actionWithTitle:@"结束诊断" style:UIAlertActionStyleCancel handler:^(__unused UIAlertAction *act){
        ++MCDGeneration; MCDClearProbe(); MCDPages=nil;
    }]];
    [top presentViewController:a animated:YES completion:nil];
}
static void MCDCaptureConfirmed(UIWindow *w,UIViewController *top,BOOL probe,NSUInteger generation) {
    if (generation!=MCDGeneration || MCDActiveWindow()!=w || MCDPresenter(w)!=top ||
        UIApplication.sharedApplication.applicationState!=UIApplicationStateActive || MCDKeyboard) return;
    if (!MCDPages) MCDPages=[NSMutableArray array];
    if (!mcd_diagnostic_capacity(MCDPages.count,0)) { MCDShowResults(w,2); return; }
    NSMutableDictionary *page=[MCDCollectPage(w,top) mutableCopy];
    if (!probe) { [MCDPages addObject:page]; MCDShowResults(w,3); return; }
    MCDClearProbe();
    MCDProbeReport=[@{@"installed":@NO,@"acceptedTouch":@0,@"rejectedTouch":@0,@"shouldBegin":@0,
        @"began":@0,@"ended":@0,@"cancelled":@0,@"failed":@0} mutableCopy];
    BOOL isHome=[page[@"homeWholeWindow"] boolValue] && [page[@"homeCurrentPage"] boolValue] && [page[@"tabNodeIDs"] count]>=4;
    if (!isHome || UIAccessibilityIsVoiceOverRunning() || UIAccessibilityIsSwitchControlRunning()) {
        MCDProbeReport[@"reason"]=@"v9_home_or_accessibility_gate";
        page[@"probe"]=[MCDProbeReport copy];
        [MCDPages addObject:page]; MCDShowResults(w,3); return;
    }
    // Explicit 12-second test on a confirmed home, cancelled on background.
    if (!MCDProbeTarget) MCDProbeTarget=[MCDLab10Probe new];
    MCDProbe=[[UILongPressGestureRecognizer alloc] initWithTarget:MCDProbeTarget action:@selector(probe:)];
    MCDProbe.numberOfTouchesRequired=3; MCDProbe.minimumPressDuration=1.0; MCDProbe.allowableMovement=12;
    MCDProbe.cancelsTouchesInView=NO; MCDProbe.delaysTouchesBegan=NO; MCDProbe.delaysTouchesEnded=NO;
    MCDProbe.delegate=MCDProbeTarget;
    MCDProbeWindow=w; MCDProbePage=top; MCDProbeRow=MCDVerifiedRow(w,YES,nil);
    if (!MCDProbeRow) { MCDClearProbe(); page[@"probe"]=@{@"installed":@NO,@"reason":@"row_changed"}; [MCDPages addObject:page]; MCDShowResults(w,3); return; }
    [top.viewIfLoaded addGestureRecognizer:MCDProbe];
    MCDProbeReport[@"installed"]=@YES;
    MCDProbeWatch=[NSTimer scheduledTimerWithTimeInterval:0.4 repeats:YES block:^(__unused NSTimer *t){
        if (generation!=MCDGeneration) { MCDClearProbe(); return; }
        if (!MCDProbeContext()) {
            MCDProbeReport[@"reason"]=@"page_or_home_changed";
            NSDictionary *final=[MCDProbeReport copy];
            ++MCDGeneration; MCDClearProbe();
            page[@"probe"]=final;
            if (MCDPages.count<MCD_DIAG_MAX_PAGES) [MCDPages addObject:page];
        }
    }];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,12*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if (generation!=MCDGeneration) return;
        if (MCDActiveWindow()!=w || UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) { MCDClearProbe(); return; }
        MCDProbeReport[@"homeStillBound"]=@(MCDProbeContext());
        MCDClearProbe();
        page[@"probe"]=[MCDProbeReport copy];
        [MCDPages addObject:page];
        MCDShowResults(w,3);
    });
}

static void MCDCapture(UIWindow *w, BOOL probe, NSUInteger generation, NSUInteger retries) {
    if (!w || MCDActiveWindow()!=w || generation!=MCDGeneration ||
        UIApplication.sharedApplication.applicationState!=UIApplicationStateActive || MCDKeyboard) return;
    UIViewController *top=MCDPresenter(w);
    if (!top) {
        if (retries) dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{
            MCDCapture(w,probe,generation,retries-1);
        });
        return;
    }
    // The user has explicitly selected an intended page. Confirm other pages
    // again after navigation, and skip known sensitive navigation titles.
    NSString *title=top.navigationItem.title;
    NSArray *excluded=@[@"登录",@"登录/注册",@"支付",@"收银台",@"确认订单",@"订单详情",@"个人资料",@"地址管理",@"购物车"];
    BOOL sensitive=[excluded containsObject:title?:@""];
    if (probe && !sensitive) {
        NSArray *row=MCDVerifiedRow(w,YES,nil);
        if (row.count>=4 && MCDAtHome(w,top)) { MCDCaptureConfirmed(w,top,YES,generation); return; }
    }
    UIAlertController *confirm=[UIAlertController alertControllerWithTitle:@"确认当前诊断页"
        message:sensitive?@"当前为敏感业务页面，不采集。请返回首页或设置后重试。":
            @"请确认当前为首页、设置或其他公开展示页面，非登录、账号详情、订单或支付。仅收集可见界面结构。"
        preferredStyle:UIAlertControllerStyleAlert];
    if (!sensitive) [confirm addAction:[UIAlertAction actionWithTitle:@"确认采集当前页" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *act){
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(0.75*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
                MCDCaptureConfirmed(w,top,probe,generation);
            });
        }]];
    [confirm addAction:[UIAlertAction actionWithTitle:@"20 秒后重新选择页面" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *act){ MCDScheduleCapture(w,20,probe); }]];
    [confirm addAction:[UIAlertAction actionWithTitle:@"取消" style:UIAlertActionStyleCancel handler:nil]];
    [top presentViewController:confirm animated:YES completion:nil];
}
static void MCDLaunchSchedule(void);
static void MCDLaunch(void) {
    MCDLaunchSchedule();
    if (MCDPrompt.presentingViewController || MCDPrompt.isBeingPresented) return;
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDPresenter(w);
    if (!top) return;
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 10：全量控件诊断"
        message:@"临时只读工具，无去广告操作。建议停在首页待加载，选首页采集＋三指测试。弹窗关闭约3秒后，连续三指长按再松开。也可预约20秒后采集其他页面。最多5页，最后分享诊断文件；不记录账户、订单或原始文字。"
        preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"首页采集＋三指测试" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){
        MCDPromptShown=YES; MCDScheduleCapture(w,3,YES);
    }]];
    [a addAction:[UIAlertAction actionWithTitle:@"20 秒后采集当前页" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){
        MCDPromptShown=YES; MCDScheduleCapture(w,20,NO);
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
                usingBlock:^(__unused NSNotification *note){ MCDLaunchSchedule(); }];
            [center addObserverForName:UIApplicationWillResignActiveNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ ++MCDGeneration; MCDClearProbe(); }];
            [center addObserverForName:UIKeyboardWillShowNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=YES; ++MCDGeneration; MCDClearProbe(); }];
            [center addObserverForName:UIKeyboardDidHideNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=NO; }];
            MCDLaunchSchedule();
        });
    }
}
