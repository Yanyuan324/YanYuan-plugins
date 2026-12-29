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

static void (^MCDUndo)(void);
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
static BOOL MCDSameItems(NSArray *before, NSArray *after) {
    if (!before || before.count!=after.count) return NO;
    for (NSUInteger i=0;i<before.count;i++) if (before[i]!=after[i]) return NO;
    return YES;
}
static NSUInteger MCDGestures(UIView *v) {
    NSUInteger count=0;
    for (UIGestureRecognizer *g in v.gestureRecognizers) if (g.enabled) ++count;
    return count;
}
static NSUInteger MCDSharedGestures(UIView *bar) {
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

// A separate, non-navigable mock-up using only two in-memory UIKit views.
// The underlying bar, its items, masks, frames and handlers are never changed.
static void MCDPreview(UIWindow *w, UIViewController *top, NSArray<UIView *> *row) {
    UITabBar *bar=(UITabBar *)row.firstObject.superview;
    UIView *parent=bar.superview;
    UIViewController *root=w.rootViewController;
    __block UIView *mock=nil;
    __block id inactive=nil;
    __block BOOL done=NO;
    void (^stop)(void)=^{
        if (done) return;
        done=YES; MCDUndo=nil;
        [mock removeFromSuperview]; mock=nil;
        if (inactive) { [NSNotificationCenter.defaultCenter removeObserver:inactive]; inactive=nil; }
    };
    UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 9：均分预览"
        message:@"仅看布局，不可点击。关闭或约 12 秒后恢复原状。"
        preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"恢复并关闭" style:UIAlertActionStyleCancel
        handler:^(__unused UIAlertAction *act){ stop(); }]];
    __weak UIAlertController *weakAlert=alert;
    MCDUndo=[stop copy];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(3*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
        if (!done && !mock) stop();
    });
    [top presentViewController:alert animated:YES completion:^{
        UIAlertController *shown=weakAlert;
        if (done || !shown.presentingViewController || shown.viewIfLoaded.window!=w ||
            MCDActiveWindow()!=w || w.rootViewController!=root || top.viewIfLoaded.window!=w ||
            parent!=bar.superview || bar!=row.firstObject.superview || MCDTop(root)!=shown ||
            !MCDSameItems(row,MCDVerifiedRow(w,NO,nil)) || !MCDHomeState(w,top,NO)) {
            stop(); shown.message=@"页面或底栏已变化，未应用预览。"; return;
        }
        CGRect b=MCDRect(bar,w);
        mock=[[UIView alloc] initWithFrame:[parent convertRect:b fromView:w]];
        mock.backgroundColor=UIColor.systemBackgroundColor;
        mock.opaque=YES; mock.userInteractionEnabled=NO;
        mock.accessibilityElementsHidden=YES;
        for (NSUInteger i=0;i<2;i++) {
            UIView *source=i?row.lastObject:row.firstObject;
            CGRect r=MCDRect(source,w);
            CGFloat x=mcd_preview_center(CGRectGetWidth(b),i!=0);
            CGPoint q=CGPointMake(CGRectGetMinX(b)+x,CGRectGetMidY(r));
            UIView *hit=[w hitTest:q withEvent:nil];
            if (!hit || MCDInside(hit,bar) || MCDInside(hit,parent)) {
                stop(); shown.message=@"未确认弹窗隔离，已取消预览。"; return;
            }
            UIView *visual=[source snapshotViewAfterScreenUpdates:NO];
            if (!visual || visual==source || visual.superview) {
                stop(); shown.message=@"未取得端点视图，已取消预览。"; return;
            }
            visual.center=CGPointMake(x,CGRectGetMidY(r)-CGRectGetMinY(b));
            visual.userInteractionEnabled=NO;
            [mock addSubview:visual];
        }
        [parent insertSubview:mock aboveSubview:bar];
        inactive=[NSNotificationCenter.defaultCenter addObserverForName:UIApplicationWillResignActiveNotification
            object:nil queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note){ stop(); }];
        NSTimeInterval deadline=NSProcessInfo.processInfo.systemUptime+12.0;
        NSTimer *timer=[NSTimer timerWithTimeInterval:0.15 repeats:YES block:^(NSTimer *t){
            UIAlertController *current=weakAlert;
            if (done || !current.presentingViewController || current.isBeingDismissed ||
                MCDTop(root)!=current || current.viewIfLoaded.window!=w || MCDActiveWindow()!=w ||
                w.rootViewController!=root || top.viewIfLoaded.window!=w || bar.superview!=parent ||
                mock.superview!=parent || !CGRectEqualToRect(MCDRect(bar,w),b) ||
                !MCDStillBound(w,bar,row) || NSProcessInfo.processInfo.systemUptime>=deadline) {
                [t invalidate]; stop();
                if (current.presentingViewController && !current.isBeingDismissed)
                    current.message=@"均分预览已结束。";
            }
        }];
        [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
    }];
}

static BOOL MCDSkipText(UIView *v) {
    return [v isKindOfClass:UITextField.class] || [v isKindOfClass:UITextView.class] ||
        [v isKindOfClass:UISearchBar.class];
}
// Record only an actual UIKit class or a fixed safe category. Never emit
// controller names, item titles, gesture targets or arbitrary app class names.
static NSString *MCDHit(UIView *hit, UITabBar *bar) {
    if (!MCDInside(hit,bar)) return @"栏外";
    NSString *name=NSStringFromClass(hit.class);
    BOOL system=[NSBundle bundleForClass:hit.class]==[NSBundle bundleForClass:UIView.class];
    if (!system || name.length>64 || !([name hasPrefix:@"UI"] || [name hasPrefix:@"_UI"]))
        name=mcd_item_class(name.UTF8String)?@"MCDTabItemView":@"其他视图";
    NSString *kind=@"非控件";
    for (UIView *p=hit;p && p!=bar;p=p.superview) {
        if ([p isKindOfClass:UIControl.class]) {
            kind=p==hit?@"控件":@"上层控件"; break;
        }
    }
    return [NSString stringWithFormat:@"%@·%@",name,kind];
}
static NSString *MCDMapping(UIViewController *top, UITabBar *bar, NSUInteger n) {
    UITabBarController *tabs=top.tabBarController;
    if (!tabs || !tabs.isViewLoaded || tabs.tabBar!=bar) return @"未确认同一系统栏";
    NSArray<UIViewController *> *controllers=tabs.viewControllers;
    NSArray<UITabBarItem *> *items=bar.items;
    if (controllers.count!=n || items.count!=n) return @"数量不一致";
    for (NSUInteger i=0;i<n;i++) {
        if (controllers[i].tabBarItem!=items[i]) return @"按序对象不符";
        if ([controllers indexOfObjectIdenticalTo:controllers[i]]!=i ||
            [items indexOfObjectIdenticalTo:items[i]]!=i) return @"对象重复";
    }
    if (tabs.selectedIndex!=0 || tabs.selectedViewController!=controllers.firstObject ||
        bar.selectedItem!=items.firstObject) return @"首项状态不符";
    return @"按序一一对应，首项选中";
}
static NSString *MCDDetails(UIWindow *w, UIViewController *top, NSArray<UIView *> *row) {
    UITabBar *bar=(UITabBar *)row.firstObject.superview;
    NSMutableString *s=[NSMutableString stringWithFormat:@"系统项与控制器%@。\n启用手势 栏%lu，上层%lu（含窗口）。",
        MCDMapping(top,bar,row.count),(unsigned long)MCDGestures(bar),(unsigned long)MCDSharedGestures(bar)];
    CGRect b=MCDRect(bar,w);
    CGFloat y=CGRectGetMidY(MCDRect(row.firstObject,w));
    for (UIView *v in row) {
        CGRect f=MCDRect(v,w);
        UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f)) withEvent:nil];
        [s appendFormat:@"\n%@  %@",MCDLabelName(MCDItemLabel(v,w)),MCDHit(hit,bar)];
    }
    for (unsigned i=0;i<2;i++) {
        CGFloat x=CGRectGetMinX(b)+mcd_preview_center(CGRectGetWidth(b),i!=0);
        [s appendFormat:@"\n%@  %@",i?@"3/4":@"1/4",MCDHit([w hitTest:CGPointMake(x,y) withEvent:nil],bar)];
    }
    [s appendString:@"\n控件指 UIControl。命中与映射不证明点击归属。"];
    return [s copy];
}


// Three-finger gesture is attached only to the verified, visible home view.
// No global hooks, original recognizer changes or event forwarding.
static UILongPressGestureRecognizer *MCDLongPress;
static __weak UIViewController *MCDGestureTop;
static __weak UIWindow *MCDGestureWindow;
static NSTimer *MCDGestureWatch;
static __weak UIAlertController *MCDGestureMenu;
static BOOL MCDKeyboard=NO, MCDPressAccepted=NO;
static NSUInteger MCDGestureGeneration=0;
static void MCDDetachGesture(void) {
    MCDPressAccepted=NO;
    if (MCDLongPress.view) [MCDLongPress.view removeGestureRecognizer:MCDLongPress];
    MCDLongPress=nil; MCDGestureTop=nil; MCDGestureWindow=nil;
}
static BOOL MCDAssistive(void) {
    return UIAccessibilityIsVoiceOverRunning() || UIAccessibilityIsSwitchControlRunning();
}
static BOOL MCDHomeContext(UIWindow **outWindow, UIViewController **outTop, NSArray<UIView *> **outRow) {
    if (UIApplication.sharedApplication.applicationState!=UIApplicationStateActive ||
        MCDKeyboard || MCDAssistive() || MCDUndo || MCDGestureMenu.presentingViewController) return NO;
    UIWindow *w=MCDActiveWindow();
    UIViewController *top=MCDPresenter(w);
    if (!w || !top || !MCDLive(top.viewIfLoaded,w) || !top.viewIfLoaded.userInteractionEnabled) return NO;
    // Known home markers PLUS the observed original tab row, with first tab selected.
    // Both markers must belong to the exact host on which the gesture is installed.
    if (top.tabBarController && top.tabBarController.selectedIndex!=0) return NO;
    NSArray<UIView *> *row=MCDVerifiedRow(w,YES,nil);
    if (!row || !MCDStillBound(w,(UITabBar *)row.firstObject.superview,row)) return NO;
    if (!MCDAtHome(w,top)) return NO;
    if (outWindow) *outWindow=w;
    if (outTop) *outTop=top;
    if (outRow) *outRow=row;
    return YES;
}
static BOOL MCDTouchSafe(UIView *v, UIView *host, UIWindow *w, CGPoint p) {
    if (!host || !w || !v || !MCDInside(v,host) || !CGRectContainsPoint(MCDRect(host,w),p)) return NO;
    // Avoid status bar/navigation, the original tab bar, and interactive controls.
    CGRect b=w.bounds;
    if (p.y<CGRectGetMinY(b)+w.safeAreaInsets.top+48 ||
        p.y>CGRectGetMaxY(b)-w.safeAreaInsets.bottom-54) return NO;
    for (UIView *q=v;q;q=q.superview) {
        if (MCDSkipText(q) || [q isKindOfClass:UIControl.class] ||
            [q isKindOfClass:UITabBar.class] || [q isKindOfClass:UINavigationBar.class] ||
            [NSStringFromClass(q.class) hasPrefix:@"WKWebView"]) return NO;
        if (q==host) return YES;
        for (UIGestureRecognizer *g in q.gestureRecognizers)
            if (g.enabled && ([g isKindOfClass:UITapGestureRecognizer.class] ||
                              [g isKindOfClass:UILongPressGestureRecognizer.class])) return NO;
    }
    return NO;
}
static BOOL MCDGestureCurrent(UIWindow **w, UIViewController **top, NSArray<UIView *> **row) {
    UIWindow *window=nil; UIViewController *page=nil; NSArray<UIView *> *items=nil;
    BOOL home=MCDHomeContext(&window,&page,&items);
    BOOL own=home && window==MCDGestureWindow && page==MCDGestureTop &&
        MCDLongPress && MCDLongPress.view==page.viewIfLoaded;
    if (!mcd_gesture_allowed(UIApplication.sharedApplication.applicationState==UIApplicationStateActive,
            home,own,!MCDGestureMenu.presentingViewController && !MCDUndo,MCDKeyboard,MCDAssistive())) return NO;
    if (w) *w=window; if (top) *top=page; if (row) *row=items;
    return YES;
}
static void MCDShowGestureMenu(UIWindow *w, UIViewController *top, NSArray<UIView *> *row) {
    if (!w || !top || !row || MCDGestureMenu.presentingViewController || MCDUndo) return;
    UIViewController *root=w.rootViewController;
    NSString *report=MCDDetails(w,top,row);
    UIAlertController *menu=[UIAlertController alertControllerWithTitle:@"界面精简 · 实验 9"
        message:@"首页三指长按入口已触发。均分目前仅可预览；点击诊断可复制底栏控件映射。"
        preferredStyle:UIAlertControllerStyleAlert];
    [menu addAction:[UIAlertAction actionWithTitle:@"均分视觉预览（12 秒）" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *act){
            NSUInteger generation=MCDGestureGeneration;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(0.8*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
                if (generation!=MCDGestureGeneration) return;
                UIWindow *active=nil; UIViewController *current=nil; NSArray<UIView *> *live=nil;
                if (!MCDHomeContext(&active,&current,&live) || active!=w || current!=top ||
                    w.rootViewController!=root || !MCDSameItems(row,live)) return;
                MCDPreview(w,top,live);
            });
        }]];
    [menu addAction:[UIAlertAction actionWithTitle:@"复制底栏诊断" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *act){
            [UIPasteboard.generalPasteboard setItems:@[@{@"public.utf8-plain-text":report}]
                options:@{UIPasteboardOptionLocalOnly:@YES,
                          UIPasteboardOptionExpirationDate:[NSDate dateWithTimeIntervalSinceNow:180]}];
        }]];
    [menu addAction:[UIAlertAction actionWithTitle:@"还原并关闭" style:UIAlertActionStyleCancel
        handler:^(__unused UIAlertAction *act){ if (MCDUndo) MCDUndo(); }]];
    MCDGestureMenu=menu;
    [top presentViewController:menu animated:YES completion:nil];
}
@interface MCDLab9Gesture : NSObject <UIGestureRecognizerDelegate>
- (void)longPress:(UILongPressGestureRecognizer *)g;
@end
@implementation MCDLab9Gesture
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)g shouldReceiveTouch:(UITouch *)touch {
    if (g!=MCDLongPress || !MCDGestureTop || MCDKeyboard || MCDAssistive() ||
        UIApplication.sharedApplication.applicationState!=UIApplicationStateActive ||
        MCDGestureMenu.presentingViewController || MCDUndo) return NO;
    UIWindow *w=MCDGestureWindow;
    return w && MCDTouchSafe(touch.view,g.view,w,[touch locationInView:w]);
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)g {
    UIWindow *w=nil; UIViewController *top=nil;
    if (g!=MCDLongPress || !MCDGestureCurrent(&w,&top,NULL)) return NO;
    if (!mcd_three_finger_eligible((unsigned)g.numberOfTouches,YES)) return NO;
    for (NSUInteger i=0;i<g.numberOfTouches;i++) {
        CGPoint p=[g locationOfTouch:i inView:w];
        if (!MCDTouchSafe([w hitTest:p withEvent:nil],top.viewIfLoaded,w,p)) return NO;
    }
    return YES;
}
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)g shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer *)other {
    // Never require original recognizers to fail or reconfigure them.
    return g==MCDLongPress && other!=MCDLongPress;
}
- (void)longPress:(UILongPressGestureRecognizer *)g {
    if (g!=MCDLongPress) return;
    if (g.state==UIGestureRecognizerStateBegan) {
        MCDPressAccepted=MCDGestureCurrent(NULL,NULL,NULL);
    } else if (g.state==UIGestureRecognizerStateEnded) {
        BOOL accepted=MCDPressAccepted; MCDPressAccepted=NO;
        UIWindow *w=nil; UIViewController *top=nil; NSArray<UIView *> *row=nil;
        if (accepted && MCDGestureCurrent(&w,&top,&row)) MCDShowGestureMenu(w,top,row);
    } else if (g.state==UIGestureRecognizerStateCancelled || g.state==UIGestureRecognizerStateFailed) {
        MCDPressAccepted=NO;
    }
}
@end
static MCDLab9Gesture *MCDGestureTarget;
static void MCDGestureTick(void) {
    UIWindow *w=nil; UIViewController *top=nil;
    if (!MCDHomeContext(&w,&top,NULL)) { MCDDetachGesture(); return; }
    UIView *host=top.viewIfLoaded;
    if (MCDLongPress && MCDLongPress.view==host && MCDGestureTop==top && MCDGestureWindow==w) return;
    MCDDetachGesture();
    if (!MCDGestureTarget) MCDGestureTarget=[MCDLab9Gesture new];
    UILongPressGestureRecognizer *g=[[UILongPressGestureRecognizer alloc] initWithTarget:MCDGestureTarget action:@selector(longPress:)];
    g.numberOfTouchesRequired=3;
    g.minimumPressDuration=1.0;
    g.allowableMovement=12.0;
    g.cancelsTouchesInView=NO;
    g.delaysTouchesBegan=NO;
    g.delaysTouchesEnded=NO;
    g.delegate=MCDGestureTarget;
    MCDLongPress=g; MCDGestureTop=top; MCDGestureWindow=w;
    [host addGestureRecognizer:g];
}
static void MCDGestureResume(void) {
    if (MCDGestureWatch || UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) return;
    MCDGestureTick();
    MCDGestureWatch=[NSTimer scheduledTimerWithTimeInterval:1.25 repeats:YES block:^(__unused NSTimer *t){ MCDGestureTick(); }];
}
static void MCDGesturePause(void) {
    ++MCDGestureGeneration;
    [MCDGestureWatch invalidate]; MCDGestureWatch=nil;
    MCDDetachGesture();
    if (MCDUndo) MCDUndo();
}
__attribute__((constructor)) static void MCDStart(void) {
    @autoreleasepool {
        NSString *bundle=NSBundle.mainBundle.bundleIdentifier;
        NSString *version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
        NSString *build=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
        if (![bundle isEqualToString:@MCD_TARGET_BUNDLE_ID] || ![version isEqualToString:@MCD_TARGET_VERSION] ||
            ![build isEqualToString:@MCD_TARGET_BUILD]) return;
        dispatch_async(dispatch_get_main_queue(), ^{
            NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
            [center addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDGestureResume(); }];
            [center addObserverForName:UIApplicationWillResignActiveNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDGesturePause(); }];
            [center addObserverForName:UIKeyboardWillShowNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=YES; ++MCDGestureGeneration; MCDDetachGesture(); }];
            [center addObserverForName:UIKeyboardDidHideNotification object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(__unused NSNotification *note){ MCDKeyboard=NO; }];
            MCDGestureResume();
        });
    }
}
