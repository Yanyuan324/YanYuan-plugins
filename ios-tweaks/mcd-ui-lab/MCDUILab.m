#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>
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

static BOOL MCDAsked = NO;
static id MCDObserver = nil;

static MCDTabKind MCDKind(NSString *title) {
    return mcd_tab_kind(title.UTF8String);
}

static UIWindow *MCDActiveWindow(void) {
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:UIWindowScene.class] || scene.activationState != UISceneActivationStateForegroundActive) continue;
        for (UIWindow *w in ((UIWindowScene *)scene).windows) {
            if (w.isKeyWindow && !w.hidden && w.rootViewController) return w;
        }
    }
    return nil;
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
static UITabBarController *MCDNativeTab(UIViewController *vc, NSUInteger depth) {
    if (!vc || depth > 10) return nil;
    if ([vc isKindOfClass:UITabBarController.class]) return (UITabBarController *)vc;
    for (UIViewController *child in vc.childViewControllers) {
        UITabBarController *t = MCDNativeTab(child,depth+1);
        if (t) return t;
    }
    return nil;
}
static BOOL MCDCheckNativeTabs(UITabBarController *tab, NSArray<UIViewController *> **keptOut) {
    NSArray<UIViewController *> *controllers = tab.viewControllers;
    if (controllers.count != 5 || tab.selectedIndex >= 5 || tab.tabBar.hidden) return NO;
    MCDTabKind kinds[5];
    for (NSUInteger i=0;i<5;i++) kinds[i] = MCDKind(controllers[i].tabBarItem.title);
    if (!mcd_can_filter(kinds,5,tab.selectedIndex)) return NO;
    NSMutableArray<UIViewController *> *kept = [NSMutableArray arrayWithCapacity:2];
    for (NSUInteger i=0;i<5;i++) if (mcd_keep(kinds[i])) [kept addObject:controllers[i]];
    if (kept.count!=2) return NO;
    if (keptOut) *keptOut=[kept copy];
    return YES;
}

static void MCDInspectBottomViews(UIView *view, UIWindow *window,
                                  NSMutableIndexSet *hits, NSUInteger *budget, NSUInteger depth) {
    if (!view || !window || *budget==0 || depth>20 || view.hidden || view.alpha<0.05) return;
    --*budget;
    CGRect f=[view convertRect:view.bounds toView:window];
    CGRect b=window.bounds;
    if (!CGRectIntersectsRect(f,b)) return;
    if (CGRectGetMaxY(f)>=CGRectGetMaxY(b)-MIN(180.0,CGRectGetHeight(b)*0.24)) {
        MCDTabKind k=MCD_UNKNOWN;
        if ([view isKindOfClass:UILabel.class]) k=MCDKind(((UILabel *)view).text);
        if (k==MCD_UNKNOWN && [view isKindOfClass:UIButton.class]) k=MCDKind(((UIButton *)view).currentTitle);
        // Compare only exact known UI labels; never output arbitrary titles.
        if (k==MCD_UNKNOWN) k=MCDKind(view.accessibilityLabel);
        if (k!=MCD_UNKNOWN) [hits addIndex:(NSUInteger)k];
    }
    for (UIView *child in view.subviews) {
        if (*budget==0) break;
        MCDInspectBottomViews(child,window,hits,budget,depth+1);
    }
}

static void MCDProbe(NSUInteger retries) {
    if (MCDAsked) return;
    UIWindow *window=MCDActiveWindow();
    UIViewController *root=window.rootViewController;
    UIViewController *top=MCDTop(root);
    if (!window || !top || !top.viewIfLoaded.window || root.presentedViewController || [top isKindOfClass:UIAlertController.class]) {
        if (retries) dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 2*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDProbe(retries-1); });
        return;
    }
    UITabBarController *tab=MCDNativeTab(root,0);
    NSArray<UIViewController *> *keep=nil;
    BOOL nativeSafe=tab && MCDCheckNativeTabs(tab,&keep);
    NSMutableIndexSet *hits=[NSMutableIndexSet indexSet];
    NSUInteger budget=4000;
    MCDInspectBottomViews(window,window,hits,&budget,0);
    BOOL visibleHome=[hits containsIndex:MCD_HOME];
    BOOL visibleMine=[hits containsIndex:MCD_MINE];
    BOOL customMatches=visibleHome && visibleMine && ([hits containsIndex:MCD_DRAW] || [hits containsIndex:MCD_GOLD] || [hits containsIndex:MCD_MALL]);
    // Avoid interrupting other pages and all checkout/payment activity.
    if (!nativeSafe && !customMatches) {
        if (retries) dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDProbe(retries-1); });
        return;
    }
    MCDAsked=YES;
    NSString *message=nativeSafe
        ? @"检测到原生五项底栏。点击试验，仅保留首页和我的；退出 App 后恢复。先测试界面和菜单，不实际下单或支付。"
        : [NSString stringWithFormat:@"底栏控件可能是自定义实现。已检测到：积分抽奖 %@、麦金卡 %@、麦麦商城 %@。本次不修改界面。",
           [hits containsIndex:MCD_DRAW]?@"有":@"无",[hits containsIndex:MCD_GOLD]?@"有":@"无",[hits containsIndex:MCD_MALL]?@"有":@"无"];
    UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验" message:message preferredStyle:UIAlertControllerStyleAlert];
    if (nativeSafe) {
        __weak UITabBarController *weakTab=tab;
        [alert addAction:[UIAlertAction actionWithTitle:@"试验隐藏三项" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *action) {
            UITabBarController *strongTab=weakTab;
            NSArray<UIViewController *> *safeKeep=nil;
            if (!strongTab || !MCDCheckNativeTabs(strongTab,&safeKeep)) return;
            UIViewController *selected=strongTab.selectedViewController;
            [strongTab setViewControllers:safeKeep animated:NO];
            if ([safeKeep containsObject:selected]) strongTab.selectedViewController=selected;
        }]];
    }
    [alert addAction:[UIAlertAction actionWithTitle:@"不修改" style:UIAlertActionStyleCancel handler:nil]];
    [top presentViewController:alert animated:YES completion:nil];
}

__attribute__((constructor)) static void MCDStart(void) {
    @autoreleasepool {
        NSString *bundle=NSBundle.mainBundle.bundleIdentifier;
        NSString *version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
        NSString *build=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
        if (![bundle isEqualToString:@MCD_TARGET_BUNDLE_ID] || ![version isEqualToString:@MCD_TARGET_VERSION] || ![build isEqualToString:@MCD_TARGET_BUILD]) return;
        dispatch_async(dispatch_get_main_queue(), ^{
            MCDObserver=[NSNotificationCenter.defaultCenter addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note) {
                if (!MCDAsked) dispatch_after(dispatch_time(DISPATCH_TIME_NOW,3*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDProbe(3); });
            }];
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,3*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDProbe(3); });
        });
    }
}
