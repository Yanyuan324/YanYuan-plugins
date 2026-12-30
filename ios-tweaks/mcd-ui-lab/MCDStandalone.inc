// V22: real SwiftUI glassEffect with scoped suppression of the verified original bar.
// Display all verified original tabs, or only Home/Mine when simplification is requested.
// Never replace the controller, data source, delegate, or original items.
static __weak UITabBarController *MCDStandaloneOwner;
static NSArray<UIViewController *> *MCDStandaloneControllers;
static NSArray<UITabBarItem *> *MCDStandaloneItems;
static UIControl *MCDStandalonePanel;
static NSArray<NSNumber *> *MCDStandaloneIndexes;
static NSArray<NSString *> *MCDStandaloneTitles;
static BOOL MCDStandaloneTwoMode=NO;
static UIEdgeInsets MCDStandaloneOriginalInsets,MCDStandaloneAppliedInsets;
static BOOL MCDStandaloneParkedChild=NO,MCDStandaloneDormantInteractions=NO;
static BOOL MCDStandaloneOwnsHidden=NO,MCDStandaloneOwnsInsets=NO,MCDStandaloneApplying=NO;

static BOOL MCDStandaloneRootSelected(UITabBarController *tabs, UIViewController *top) {
    if(!tabs||!top)return NO;
    UIViewController *selected=tabs.selectedViewController;
    if([selected isKindOfClass:UINavigationController.class])
        return ((UINavigationController *)selected).viewControllers.firstObject==top;
    return selected==top;
}
static BOOL MCDStandaloneDelegateSupported(UITabBarController *tabs){
    id delegate=tabs.delegate;
    // The newer UITab-based selection contract is not mapped by this legacy
    // two-controller adapter. Respect it by leaving the native bar in charge.
    return ![delegate respondsToSelector:NSSelectorFromString(@"tabBarController:shouldSelectTab:")]&&
           ![delegate respondsToSelector:NSSelectorFromString(@"tabBarController:didSelectTab:previousTab:")];
}
static BOOL MCDStandaloneShownEnabled(UITabBarController *tabs){
    NSUInteger n=tabs.viewControllers.count;
    for(NSUInteger i=0;i<n;i++)if(mcd_standalone_allowed(n,i,MCDTwoTabEnabled)&&!tabs.viewControllers[i].tabBarItem.enabled)return NO;
    return n==4||n==5;
}
static BOOL MCDStandaloneModel(UITabBarController *tabs) {
    NSUInteger n=tabs.viewControllers.count;
    if((n!=4&&n!=5)||MCDStandaloneItems.count!=n||
       ![tabs.viewControllers isEqualToArray:MCDStandaloneControllers])return NO;
    // Hidden system bars can rebuild/detach their item views on selection.
    // Guard the original controller/item identities, not transient bar views.
    for(NSUInteger i=0;i<n;i++)if(tabs.viewControllers[i].tabBarItem!=MCDStandaloneItems[i])return NO;
    return MCDStandaloneTwoMode==MCDTwoTabEnabled&&MCDStandaloneShownEnabled(tabs)&&MCDStandaloneDelegateSupported(tabs)&&
        mcd_standalone_allowed(n,tabs.selectedIndex,MCDStandaloneTwoMode)&&tabs.selectedViewController==tabs.viewControllers[tabs.selectedIndex];
}
static BOOL MCDStandaloneNativeGone(UITabBarController *tabs, UIWindow *w) {
    if(@available(iOS 18.0,*)){
        if(!tabs.isTabBarHidden)return NO;
        UITabBar *bar=tabs.tabBar;
        return !MCDLive(bar,w)||CGRectIsEmpty(CGRectIntersection(MCDRect(bar,w),w.bounds));
    }
    return NO;
}
@protocol MCDSwiftNativeTabsBridge <NSObject>
+ (UIViewController *)createWithTitles:(NSArray<NSString *> *)titles symbols:(NSArray<NSString *> *)symbols indexes:(NSArray<NSNumber *> *)indexes selected:(NSInteger)selected onSelect:(void (^)(NSInteger))onSelect;
- (void)setSelectedIndex:(NSInteger)index;
- (void)setSettingsAction:(void (^)(void))action;
- (void)setReadyAction:(void (^)(void))action;
- (UITabBar *)nativeTabBarView;
- (void)activateGlassFallback;
- (BOOL)isGlassFallback;
- (NSArray<NSValue *> *)glassButtonFrames;
@end
static UIViewController<MCDSwiftNativeTabsBridge> *MCDStandaloneHost;
static BOOL MCDStandalonePending=NO,MCDStandaloneHostAppeared=NO;
static NSUInteger MCDStandaloneGeneration=0;
// V50 single-flight install/verify attempts. A SwiftUI frames-ready event
// supersedes the queued 120ms fallback (serial bump) instead of running a
// second retry chain beside it. Modal/keyboard/background suspend an
// attempt without burning its retry budget.
static BOOL MCDStandaloneSelecting=NO;
static unsigned long long MCDStandaloneAttemptSerial=0;
static BOOL MCDStandaloneAttemptSuspended=NO;
static NSUInteger MCDStandaloneInstallRetries=16,MCDStandaloneVerifyRetries=8;
static void MCDStandaloneFinishInstall(NSUInteger generation,NSUInteger retries);
static BOOL MCDStandaloneSafeRoot(UIWindow *w,UIViewController *top);
static void MCDStandaloneAfterSelection(NSUInteger generation,NSUInteger retries);
static void MCDStandaloneScheduleFinish(NSUInteger generation,NSUInteger retries,NSUInteger delayMs){
    unsigned long long serial=++MCDStandaloneAttemptSerial;
    MCDStandaloneAttemptSuspended=NO;MCDStandaloneInstallRetries=retries;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)delayMs*NSEC_PER_MSEC),
        dispatch_get_main_queue(),^{
            if(mcd_attempt_current(serial,MCDStandaloneAttemptSerial,
                                   generation==MCDStandaloneGeneration))
                MCDStandaloneFinishInstall(generation,retries);
        });
}
static void MCDStandaloneScheduleVerify(NSUInteger generation,NSUInteger retries,NSUInteger delayMs){
    unsigned long long serial=++MCDStandaloneAttemptSerial;
    MCDStandaloneAttemptSuspended=NO;MCDStandaloneVerifyRetries=retries;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)delayMs*NSEC_PER_MSEC),
        dispatch_get_main_queue(),^{
            if(mcd_attempt_current(serial,MCDStandaloneAttemptSerial,
                                   generation==MCDStandaloneGeneration))
                MCDStandaloneAfterSelection(generation,retries);
        });
}
static void MCDStandaloneSuspendAttempts(void){
    ++MCDStandaloneAttemptSerial;
    if(MCDStandalonePending||(MCDStandaloneApplying&&MCDStandalonePanel))
        MCDStandaloneAttemptSuspended=YES;
}
static BOOL MCDStandaloneTopIsModal(UIViewController *top){
    for(UIViewController *c=top;c;c=c.parentViewController)
        if(c.presentingViewController)return YES;
    return NO;
}
static void MCDStandaloneResumeAttempts(void){
    if(!MCDStandaloneAttemptSuspended)return;
    // A stable fullscreen modal is a presenter, but not an endpoint root:
    // stay suspended instead of failing/restoring under it.
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if((top!=MCDRetainedHomeRoot&&top!=MCDRetainedMineRoot)||!MCDStandaloneSafeRoot(w,top)||
       MCDTop(w.rootViewController)!=top||MCDStandalonePanel.superview!=MCDStandaloneOwner.viewIfLoaded)return;
    MCDStandaloneAttemptSuspended=NO;
    if(MCDStandalonePending)
        MCDStandaloneScheduleFinish(MCDStandaloneGeneration,MCDStandaloneInstallRetries,0);
    else if(MCDStandaloneApplying&&MCDStandalonePanel)
        MCDStandaloneScheduleVerify(MCDStandaloneGeneration,MCDStandaloneVerifyRetries,0);
}
static void MCDStandaloneFramesReady(void){
    // A delayed SwiftUI layout callback must not reopen a suspended attempt
    // under a child, modal, keyboard or unrelated page.
    MCDDiagMark(MCD_DIAG_TABS,MCD_DIAG_READY);
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(MCDParkRetainedChild(w))return;
    if(!top||MCDStandaloneTopIsModal(top)||!MCDStandaloneSafeRoot(w,top)||MCDTop(w.rootViewController)!=top){
        MCDStandaloneSuspendAttempts();return;
    }
    if(MCDStandaloneAttemptSuspended){MCDStandaloneResumeAttempts();return;}
    if(MCDStandalonePending)
        MCDStandaloneScheduleFinish(MCDStandaloneGeneration,MCDStandaloneInstallRetries,0);
    else if(MCDStandaloneApplying&&MCDStandalonePanel)
        MCDStandaloneScheduleVerify(MCDStandaloneGeneration,MCDStandaloneVerifyRetries,0);
}
static UITabBar *MCDStandaloneSwiftBar(void){return [MCDStandaloneHost nativeTabBarView];}
static BOOL MCDStandaloneSafeRoot(UIWindow *w,UIViewController *top){
    return w&&top&&!MCDArmed&&!MCDKeyboard&&!MCDSensitiveController(top)&&
        UIApplication.sharedApplication.applicationState==UIApplicationStateActive&&
        !UIAccessibilityIsVoiceOverRunning()&&!UIAccessibilityIsSwitchControlRunning()&&
        MCDTabs(top)==MCDStandaloneOwner&&MCDStandaloneModel(MCDStandaloneOwner)&&
        MCDStandaloneRootSelected(MCDStandaloneOwner,top);
}
// Discover actual native tab controls rather than assuming equal hit regions.
// Fail closed when the system changes its native hierarchy or title mapping.
static void MCDStandaloneCollectNativeControls(UIView *v,UIWindow *w,NSMutableArray<UIControl *> *out,NSUInteger depth,NSUInteger *budget){
    if(!v||depth>12||!*budget||!MCDLive(v,w))return;--*budget;
    if([v isKindOfClass:UIControl.class]&&[NSStringFromClass(v.class) isEqualToString:@"UITabBarButton"]){
        UIControl *c=(UIControl *)v;
        if(c.enabled&&c.userInteractionEnabled)[out addObject:c];
        return;
    }
    for(UIView *child in v.subviews)MCDStandaloneCollectNativeControls(child,w,out,depth+1,budget);
}
// Inspect only the new host before commit. Its wrapper is deliberately
// alpha-zero-ish, so MCDLive would reject it; actual UIKit window hits are
// also checked after commit. A changed native internal class uses glassEffect.
static void MCDStandalonePreparedControls(UIView *v,NSMutableArray<UIControl *> *out,NSUInteger depth,NSUInteger *budget){
    if(!v||depth>12||!*budget||v.hidden||v.alpha<0.05)return;--*budget;
    if([v isKindOfClass:UIControl.class]&&[NSStringFromClass(v.class) isEqualToString:@"UITabBarButton"]){
        UIControl *c=(UIControl *)v;
        if(c.enabled&&c.userInteractionEnabled&&!CGRectIsEmpty(c.bounds))[out addObject:c];
        return;
    }
    for(UIView *child in v.subviews)MCDStandalonePreparedControls(child,out,depth+1,budget);
}
static BOOL MCDStandaloneNativePrepared(UITabBar *bar){
    if(!bar||CGRectIsEmpty(bar.bounds)||bar.items.count!=MCDStandaloneTitles.count)return NO;
    for(NSUInteger i=0;i<bar.items.count;i++)if(![bar.items[i].title isEqualToString:MCDStandaloneTitles[i]])return NO;
    NSMutableArray *controls=[NSMutableArray array];NSUInteger budget=300;
    MCDStandalonePreparedControls(bar,controls,0,&budget);
    return budget&&controls.count==MCDStandaloneTitles.count;
}
static NSArray<UIControl *> *MCDStandaloneNativeControls(UIWindow *w,UITabBar *bar){
    if(!w||!bar||!MCDLive(bar,w)||bar.items.count!=MCDStandaloneTitles.count)return nil;
    for(NSUInteger i=0;i<bar.items.count;i++)if(![bar.items[i].title isEqualToString:MCDStandaloneTitles[i]])return nil;
    NSMutableArray<UIControl *> *controls=[NSMutableArray array];NSUInteger budget=300;
    MCDStandaloneCollectNativeControls(bar,w,controls,0,&budget);
    if(!budget||controls.count!=bar.items.count)return nil;
    [controls sortUsingComparator:^NSComparisonResult(UIControl *a,UIControl *b){
        CGFloat x=CGRectGetMidX(MCDRect(a,w)),y=CGRectGetMidX(MCDRect(b,w));
        return x<y?NSOrderedAscending:x>y?NSOrderedDescending:NSOrderedSame;
    }];
    CGFloat last=-CGFLOAT_MAX;
    for(NSUInteger i=0;i<controls.count;i++){
        UIControl *c=controls[i];CGRect rect=MCDRect(c,w);
        if(CGRectIsEmpty(rect)||CGRectGetMidX(rect)<=last||!CGRectContainsRect(CGRectInset(MCDRect(bar,w),-2,-2),rect))return nil;
        NSString *title=c.accessibilityLabel;
        if(title.length&&[MCDStandaloneTitles containsObject:title]&&![title isEqualToString:MCDStandaloneTitles[i]])return nil;
        CGPoint p=CGPointMake(CGRectGetMidX(rect),CGRectGetMidY(rect));
        if(!MCDInside([w hitTest:p withEvent:nil],c))return nil;
        last=CGRectGetMidX(rect);
    }
    return controls;
}
// If SwiftUI does not materialize a UIKit UITabBar, our alternative uses
// SwiftUI's real glassEffect and Button layout. Its geometry comes from
// GeometryReader preferences, not guessed equal-width UIKit hit regions.
static NSArray<NSValue *> *MCDStandaloneGlassHitFrames(UIWindow *w){
    if(!w||![MCDStandaloneHost isGlassFallback]||!MCDLive(MCDStandalonePanel,w))return nil;
    NSArray<NSValue *> *local=[MCDStandaloneHost glassButtonFrames];
    if(local.count!=MCDStandaloneIndexes.count)return nil;
    NSMutableArray *frames=[NSMutableArray array];
    for(NSValue *value in local){
        CGRect rect=[MCDStandalonePanel convertRect:value.CGRectValue toView:w];
        if(CGRectIsEmpty(rect)||!CGRectContainsRect(CGRectInset(MCDRect(MCDStandalonePanel,w),-1,-1),rect))return nil;
        UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(rect),CGRectGetMidY(rect)) withEvent:nil];
        if(hit==MCDStandalonePanel||!MCDInside(hit,MCDStandalonePanel))return nil;
        [frames addObject:[NSValue valueWithCGRect:rect]];
    }
    return frames;
}
static BOOL MCDStandaloneContext(UIWindow *w, UIViewController *top) {
    UITabBar *bar=MCDStandaloneSwiftBar();
    return !MCDStandalonePending&&MCDStandaloneSafeRoot(w,top)&&MCDStandalonePanel&&
        MCDStandalonePanel.superview==MCDStandaloneOwner.viewIfLoaded&&MCDLive(MCDStandalonePanel,w)&&
        MCDStandaloneOwnsHidden&&MCDStandaloneNativeGone(MCDStandaloneOwner,w)&&
        ([MCDStandaloneHost isGlassFallback]?
         MCDStandaloneGlassHitFrames(w).count==MCDStandaloneIndexes.count:
         (bar&&MCDStandaloneNativeControls(w,bar).count==MCDStandaloneIndexes.count));
}
static UIControl *MCDStandaloneMineControl(UIWindow *w,UIViewController *top) {
    return MCDStandaloneContext(w,top)?MCDStandalonePanel:nil;
}
static BOOL MCDStandaloneSelectedIsRoot(UITabBarController *tabs) {
    UIViewController *selected=tabs.selectedViewController;
    if([selected isKindOfClass:UINavigationController.class])
        return ((UINavigationController *)selected).viewControllers.count==1;
    return selected!=nil;
}
// The app can unhide its native UITabBar while scrolling. Intercept only
// the exact original instance, only while our validated glass surface owns
// its visibility. Never swizzle UITabBar globally or touch a business view.
static __weak UITabBar *MCDStandaloneLockedBar;
static Class MCDStandaloneBarClass;
static BOOL MCDStandaloneBarLock=NO,MCDStandaloneBarWasHidden=NO;
static BOOL MCDStandaloneBarLockEligible(UITabBar *bar){
    UITabBarController *tabs=MCDStandaloneOwner;
    if(!bar||!tabs||bar!=MCDStandaloneLockedBar||tabs.tabBar!=bar)return NO;
    return mcd_bar_lock_eligible(MCDStandaloneBarLock,MCDStandaloneEnabled,MCDStandaloneOwnsHidden,true,
        MCDStandaloneSelectedIsRoot(tabs),MCDStandaloneModel(tabs),MCDStandalonePanel!=nil);
}
static void MCDStandaloneBarSetHidden(UITabBar *bar,SEL cmd,BOOL hidden){
    IMP base=class_getMethodImplementation(UITabBar.class,cmd);
    if(base)((void(*)(id,SEL,BOOL))base)(bar,cmd,MCDStandaloneBarLockEligible(bar)?YES:hidden);
}
static void MCDStandaloneBarLayout(UITabBar *bar,SEL cmd){
    IMP base=class_getMethodImplementation(UITabBar.class,cmd);
    if(base)((void(*)(id,SEL))base)(bar,cmd);
    // No layout recursion, no controller mutations in a layout callback.
    if(MCDStandaloneBarLockEligible(bar)&&!bar.hidden)
        MCDStandaloneBarSetHidden(bar,@selector(setHidden:),YES);
}
static BOOL MCDStandaloneLockNativeBar(UITabBarController *tabs){
    UITabBar *bar=tabs.tabBar;
    if(!bar||object_getClass(bar)!=UITabBar.class||MCDStandaloneLockedBar)return NO;
    if(!MCDStandaloneBarClass){
        Class cls=objc_allocateClassPair(UITabBar.class,"MCDLab22ScopedOriginalTabBar",0);
        if(!cls)return NO;
        Method hidden=class_getInstanceMethod(UITabBar.class,@selector(setHidden:));
        Method layout=class_getInstanceMethod(UITabBar.class,@selector(layoutSubviews));
        if(!hidden||!layout||
           !class_addMethod(cls,@selector(setHidden:),(IMP)MCDStandaloneBarSetHidden,method_getTypeEncoding(hidden))||
           !class_addMethod(cls,@selector(layoutSubviews),(IMP)MCDStandaloneBarLayout,method_getTypeEncoding(layout))){
            objc_disposeClassPair(cls);return NO;
        }
        objc_registerClassPair(cls);MCDStandaloneBarClass=cls;
    }
    MCDStandaloneLockedBar=bar;MCDStandaloneBarLock=YES;
    object_setClass(bar,MCDStandaloneBarClass);
    if(object_getClass(bar)!=MCDStandaloneBarClass){MCDStandaloneBarLock=NO;MCDStandaloneLockedBar=nil;return NO;}
    if(!bar.hidden)MCDStandaloneBarSetHidden(bar,@selector(setHidden:),YES);
    return bar.hidden;
}
static void MCDStandaloneUnlockNativeBar(void){
    MCDStandaloneBarLock=NO;
    UITabBar *bar=MCDStandaloneLockedBar;
    if(bar&&object_getClass(bar)==MCDStandaloneBarClass)object_setClass(bar,UITabBar.class);
    // Keep weak identity until the original root is safe to restore.
}
static void MCDStandaloneRestoreOriginalBarVisibility(UITabBarController *tabs){
    if(!tabs)return;
    UITabBar *bar=MCDStandaloneLockedBar;
    if(@available(iOS 18.0,*)){
        if(tabs.isTabBarHidden)[tabs setTabBarHidden:NO animated:NO];
        // UIKit may think it is visible while our scoped setter had kept
        // it hidden. Restore only our exact instance at the verified root.
        if(bar&&bar==tabs.tabBar&&[bar isKindOfClass:UITabBar.class]&&
           !tabs.isTabBarHidden&&!MCDStandaloneBarWasHidden&&bar.hidden)bar.hidden=NO;
    }
}
static void MCDStandaloneClearOwnership(void) {
    MCDStandaloneOwner=nil;MCDStandaloneControllers=nil;MCDStandaloneItems=nil;
    MCDStandaloneParkedChild=NO;MCDStandaloneDormantInteractions=NO;MCDStandaloneOwnsHidden=NO;MCDStandaloneOwnsInsets=NO;MCDStandaloneBarLock=NO;MCDStandaloneLockedBar=nil;
}
static void MCDRestoreStandalone(void) {
    MCDGuardStop();
    ++MCDStandaloneGeneration;++MCDStandaloneAttemptSerial;
    MCDStandaloneParkedChild=NO;MCDStandaloneDormantInteractions=NO;MCDStandaloneAttemptSuspended=NO;MCDStandaloneSelecting=NO;
    MCDStandalonePending=NO;MCDStandaloneApplying=NO;
    UITabBarController *tabs=MCDStandaloneOwner;
    UIViewController *host=MCDStandaloneHost;
    MCDStandaloneUnlockNativeBar();
    // The independent host owns its own hosting child. It is never added as
    // a child of the application's UITabBarController, whose children are
    // the original business pages. Balance only our own appearance calls.
    if(host&&MCDStandaloneHostAppeared)[host beginAppearanceTransition:NO animated:NO];
    [MCDStandalonePanel removeFromSuperview];
    if(host&&MCDStandaloneHostAppeared)[host endAppearanceTransition];
    MCDStandaloneHostAppeared=NO;
    MCDStandaloneHost=nil;MCDStandalonePanel=nil;MCDStandaloneIndexes=nil;MCDStandaloneTitles=nil;
    if(tabs&&MCDStandaloneOwnsInsets){
        UIEdgeInsets current=tabs.additionalSafeAreaInsets;
        if(fabs(current.bottom-MCDStandaloneAppliedInsets.bottom)<0.5){
            current.bottom=MCDStandaloneOriginalInsets.bottom;tabs.additionalSafeAreaInsets=current;
        }
    }
    MCDStandaloneOwnsInsets=NO;
    if(tabs&&MCDStandaloneOwnsHidden&&!MCDStandaloneSelectedIsRoot(tabs))return;
    if(tabs&&MCDStandaloneOwnsHidden)MCDStandaloneRestoreOriginalBarVisibility(tabs);
    MCDStandaloneClearOwnership();
}
// V59: suspend only our own bar on a proven child push. Keep the exact
// original bar lock and host for the return; do not reserve its extra inset
// on a child page that normally hides the tab bar.
static void MCDStandaloneDormantPause(UITabBarController *tabs){
    MCDStandaloneSuspendAttempts();
    if(tabs&&tabs==MCDStandaloneOwner&&MCDStandalonePanel&&MCDStandalonePanel.superview==tabs.viewIfLoaded){
        MCDStandaloneDormantInteractions=YES;MCDStandalonePanel.userInteractionEnabled=NO;
    }
}
static BOOL MCDStandaloneParkForChild(UITabBarController *tabs){
    if(!MCDStandaloneEnabled||!tabs||tabs!=MCDStandaloneOwner||!MCDStandalonePanel||
       !MCDStandaloneModel(tabs)||MCDStandalonePanel.superview!=tabs.viewIfLoaded||
       !MCDStandaloneOwnsHidden||!MCDStandaloneBarLock||MCDStandaloneLockedBar!=tabs.tabBar)return NO;
    if(!MCDStandaloneParkedChild){
        MCDStandaloneSuspendAttempts();MCDStandaloneParkedChild=YES;
        MCDStandalonePanel.userInteractionEnabled=NO;MCDStandalonePanel.hidden=YES;
        MCDLogRecord(@"glass_park_child",tabs,1,0,0,NO);
    }
    if(MCDStandaloneOwnsInsets){
        UIEdgeInsets current=tabs.additionalSafeAreaInsets;
        if(fabs(current.bottom-MCDStandaloneAppliedInsets.bottom)<0.5){
            current.bottom=MCDStandaloneOriginalInsets.bottom;tabs.additionalSafeAreaInsets=current;
        }else if(fabs(current.bottom-MCDStandaloneOriginalInsets.bottom)>=0.5)return NO;
    }
    return YES;
}
static void MCDStandalonePrepareParkedReturn(UIViewController *root){
    UITabBarController *tabs=MCDStandaloneOwner;
    if(!MCDStandaloneParkedChild||!root||!tabs||!MCDStandaloneModel(tabs)||
       !MCDStandaloneRootSelected(tabs,root)||!MCDStandaloneSelectedIsRoot(tabs)||
       !MCDStandalonePanel||MCDStandalonePanel.superview!=tabs.viewIfLoaded||
       !MCDStandaloneOwnsHidden||MCDStandaloneLockedBar!=tabs.tabBar||!MCDStandaloneBarLock)return;
    // No hit testing or layout forcing mid-pop. The stable root repair
    // reveals the already installed glass host; scoped bar lock blocks
    // the native five-tab bar as soon as the selected stack is root.
    if(@available(iOS 18.0,*)){
        if(!tabs.isTabBarHidden)[tabs setTabBarHidden:YES animated:NO];
        if(!tabs.tabBar.hidden)MCDStandaloneBarSetHidden(tabs.tabBar,@selector(setHidden:),YES);
    }
    UIEdgeInsets current=tabs.additionalSafeAreaInsets;
    if(MCDStandaloneOwnsInsets&&fabs(current.bottom-MCDStandaloneOriginalInsets.bottom)<0.5){
        current.bottom=MCDStandaloneAppliedInsets.bottom;tabs.additionalSafeAreaInsets=current;
    }
    MCDLogRecord(@"glass_prepare_return",root,1,0,0,YES);
}
static void MCDStandaloneFlushPending(UIWindow *w,UIViewController *top) {
    if(MCDStandalonePanel||!MCDStandaloneOwnsHidden)return;
    UITabBarController *tabs=MCDStandaloneOwner;
    if(!tabs){MCDStandaloneClearOwnership();return;}
    if(top&&MCDTabs(top)==tabs&&MCDStandaloneRootSelected(tabs,top)){
        MCDStandaloneRestoreOriginalBarVisibility(tabs);
        MCDStandaloneClearOwnership();
    }
}
static CGRect MCDStandaloneFrame(UIWindow *w,UIView *host) {
    // Let the SwiftUI system tab view draw the bar. The transparent host's
    // band remains above the device home indicator, not under it.
    CGRect safe=[w convertRect:w.safeAreaLayoutGuide.layoutFrame toView:host];
    CGFloat width=CGRectGetWidth(safe),height=82;
    if(width<180||CGRectGetHeight(safe)<height+20)return CGRectZero;
    return CGRectMake(CGRectGetMinX(safe),CGRectGetMaxY(safe)-height-4,width,height);
}
static NSString *MCDStandaloneSymbol(MCDTabKind kind){
    switch(kind){case MCD_HOME:return @"house";case MCD_MINE:return @"person";case MCD_DRAW:return @"ticket";case MCD_GOLD:return @"creditcard";case MCD_MALL:return @"bag";default:return @"circle";}
}
static void MCDStandaloneSelection(UITabBarController *tabs) {
    if(tabs&&MCDStandaloneHost)[MCDStandaloneHost setSelectedIndex:tabs.selectedIndex];
}
static void MCDStandaloneFail(NSString *reason){
    MCDRestoreStandalone();MCDStandaloneFailed=YES;MCDStandaloneFinding=reason;
    dispatch_async(dispatch_get_main_queue(),^{MCDRefreshBinding();});
}
static NSString *MCDStandaloneRepairDetail=@"";
static BOOL MCDStandaloneRepair(UIWindow *w,UIViewController *top){
    MCDStandaloneRepairDetail=@"";
    if(MCDStandalonePending||MCDStandaloneApplying||!MCDStandaloneSafeRoot(w,top)||!MCDStandalonePanel){
        MCDStandaloneRepairDetail=@"根页或宿主未就绪";return NO;
    }
    UITabBarController *tabs=MCDStandaloneOwner;
    if(!MCDStandaloneOwnsHidden){MCDStandaloneRepairDetail=@"原栏隐藏所有权丢失";return NO;}
    if(@available(iOS 26.0,*)){
        if(!MCDStandaloneBarLock||MCDStandaloneLockedBar!=tabs.tabBar||
           object_getClass(tabs.tabBar)!=MCDStandaloneBarClass){
            MCDStandaloneRepairDetail=@"原底栏实例或可见性锁发生变化";return NO;
        }
        if(!MCDStandaloneNativeGone(tabs,w)){
            // System intent and visual suppression are separate. The scoped
            // setter keeps the original noninteractive/invisible while the
            // original controller recomputes its content layout.
            [tabs setTabBarHidden:YES animated:NO];[tabs.view layoutIfNeeded];
            if(!tabs.tabBar.hidden)MCDStandaloneBarSetHidden(tabs.tabBar,@selector(setHidden:),YES);
            if(!MCDStandaloneNativeGone(tabs,w)){
                MCDStandalonePanel.hidden=YES;MCDStandaloneRepairDetail=@"原栏隐藏状态重新布局未通过";return NO;
            }
        }
        UIEdgeInsets current=tabs.additionalSafeAreaInsets;
        if(fabs(current.bottom-MCDStandaloneAppliedInsets.bottom)>=0.5){
            if(fabs(current.bottom-MCDStandaloneOriginalInsets.bottom)>=0.5){
                MCDStandaloneRepairDetail=@"原生安全区被其他布局修改";return NO;
            }
            current.bottom=MCDStandaloneAppliedInsets.bottom;
            tabs.additionalSafeAreaInsets=current;
        }
        if(MCDStandalonePanel.superview!=tabs.viewIfLoaded){MCDStandaloneRepairDetail=@"宿主视图脱离原页面容器";return NO;}
        CGRect frame=MCDStandaloneFrame(w,tabs.view);
        if(CGRectIsEmpty(frame)){MCDStandaloneRepairDetail=@"可用安全区不足";return NO;}
        // The old system bar must not silently reserve an additional strip.
        // Our own inset may occupy the glass band, but no extra original bar
        // can shrink the content guide above its top edge.
        if(CGRectGetMaxY(tabs.contentLayoutGuide.layoutFrame)<CGRectGetMinY(frame)-4){
            [tabs setTabBarHidden:YES animated:NO];[tabs.view layoutIfNeeded];
            if(CGRectGetMaxY(tabs.contentLayoutGuide.layoutFrame)<CGRectGetMinY(frame)-4){
                MCDStandaloneRepairDetail=@"原底栏额外占位未释放";return NO;
            }
        }
        if(!CGRectEqualToRect(MCDStandalonePanel.frame,frame))MCDStandalonePanel.frame=frame;
        MCDStandalonePanel.hidden=NO;
        if(MCDStandaloneParkedChild||MCDStandaloneDormantInteractions)MCDStandalonePanel.userInteractionEnabled=YES;
        [tabs.view bringSubviewToFront:MCDStandalonePanel];
        MCDStandaloneSelection(tabs);
        [MCDStandalonePanel layoutIfNeeded];
        if(!MCDStandaloneContext(w,top)){
            NSUInteger expected=MCDStandaloneIndexes.count,actual=[MCDStandaloneHost glassButtonFrames].count;
            if(actual!=expected)MCDStandaloneRepairDetail=[NSString stringWithFormat:@"玻璃按钮实测布局 %lu/%lu",(unsigned long)actual,(unsigned long)expected];
            else if(!MCDLive(MCDStandalonePanel,w))MCDStandaloneRepairDetail=@"玻璃宿主不可见";
            else if(!MCDStandaloneGlassHitFrames(w))MCDStandaloneRepairDetail=@"玻璃按钮窗口命中未通过";
            else MCDStandaloneRepairDetail=@"原生控制器或安全区验证失效";
            return NO;
        }
        if(MCDStandaloneParkedChild||MCDStandaloneDormantInteractions){MCDStandaloneParkedChild=NO;MCDStandaloneDormantInteractions=NO;MCDLogRecord(@"glass_return_ready",top,1,0,0,NO);}
        return YES;
    }
    MCDStandaloneRepairDetail=@"系统版本不支持";return NO;
}
static void MCDStandaloneAfterSelection(NSUInteger generation,NSUInteger retries){
    if(generation!=MCDStandaloneGeneration||!MCDStandalonePanel||MCDStandaloneAttemptSuspended)return;
    ++MCDDiagAttempts[MCD_DIAG_TABS];
    UIWindow *w=MCDActiveWindow();
    MCDPresenterReason reason=MCD_PRESENTER_READY;
    UIViewController *top=MCDDiagnosticPresenterWithReason(w,&reason);
    if(MCDParkRetainedChild(w))return;
    if(!top){
        if(mcd_presenter_action(reason)==MCD_PRESENTER_ACT_SUSPEND){
            MCDStandaloneVerifyRetries=retries;MCDStandaloneSuspendAttempts();return;
        }
        if(retries){MCDStandaloneApplying=YES;MCDStandaloneScheduleVerify(generation,retries-1,120);return;}
    }
    if(top&&MCDStandaloneTopIsModal(top)){
        MCDStandaloneVerifyRetries=retries;MCDStandaloneSuspendAttempts();return;
    }
    MCDStandaloneApplying=NO;
    if(!MCDStandaloneSafeRoot(w,top)){
        MCDStandaloneFinding=@"原生页面或模态变更，暂恢复原栏";MCDRestoreStandalone();MCDRefreshBinding();return;
    }
    if(!MCDStandaloneRepair(w,top)){
        if(retries){MCDStandaloneApplying=YES;MCDStandaloneScheduleVerify(generation,retries-1,120);return;}
        MCDStandaloneFail([NSString stringWithFormat:@"玻璃栏重绑定失败：%@",MCDStandaloneRepairDetail]);return;
    }
    MCDDiagMark(MCD_DIAG_TABS,MCD_DIAG_CLICKABLE);
    MCDStandaloneFinding=[MCDStandaloneHost isGlassFallback]?@"SwiftUI 系统玻璃组件已重新绑定":@"系统 SwiftUI TabView 已重新绑定";MCDRefreshBinding();
}
static void MCDStandaloneHandleSelection(NSInteger index){
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    UITabBarController *tabs=MCDStandaloneOwner;
    // Verification in progress does not reject a click whose full context
    // (model, safe root, native bar gone, window hits) is already valid;
    // only the synchronous selection section itself is locked.
    if(MCDStandaloneSelecting||!MCDStandaloneContext(w,top)||index<0||
       ![MCDStandaloneIndexes containsObject:@(index)]||!mcd_standalone_allowed(tabs.viewControllers.count,(NSUInteger)index,MCDStandaloneTwoMode)){
        MCDStandaloneSelection(tabs);return;
    }
    UIViewController *target=MCDStandaloneControllers[(NSUInteger)index],*before=tabs.selectedViewController;
    if(before==target||!target.tabBarItem.enabled||!MCDStandaloneDelegateSupported(tabs)){MCDStandaloneSelection(tabs);return;}
    id<UITabBarControllerDelegate> delegate=tabs.delegate;
    MCDStandaloneSelecting=YES;MCDStandaloneApplying=YES;
    BOOL allowed=![delegate respondsToSelector:@selector(tabBarController:shouldSelectViewController:)]||
        [delegate tabBarController:tabs shouldSelectViewController:target];
    BOOL changed=NO;
    if(allowed&&target.tabBarItem.enabled&&MCDDiagnosticPresenter(w)==top&&MCDStandaloneSafeRoot(w,top)&&tabs.delegate==delegate&&tabs.selectedViewController==before){
        // Install the endpoint guard before synchronous disappearance/layout.
        MCDGuardBegin(w,tabs,(NSUInteger)index);
        tabs.selectedIndex=(NSUInteger)index;
        changed=tabs.selectedViewController==target;
        if(changed&&tabs.delegate==delegate&&[delegate respondsToSelector:@selector(tabBarController:didSelectViewController:)])
            [delegate tabBarController:tabs didSelectViewController:target];
        MCDGuardSelected(tabs);
    }
    MCDStandaloneSelecting=NO;
    MCDStandaloneSelection(tabs);
    if(!changed){
        // Delegate veto or no real page change: unlock immediately only if
        // the full context is still valid; a modal/model change during
        // shouldSelect keeps verification alive instead of stranding it.
        if(MCDStandaloneContext(w,MCDDiagnosticPresenter(w))){
            MCDStandaloneApplying=NO;
            MCDDiagMark(MCD_DIAG_TABS,MCD_DIAG_CLICKABLE);
        }else{
            NSUInteger g=++MCDStandaloneGeneration;
            MCDStandaloneScheduleVerify(g,8,0);
        }
        return;
    }
    if(!MCDStandaloneNativeGone(tabs,w))MCDStandalonePanel.hidden=YES;
    NSUInteger g=++MCDStandaloneGeneration;
    // If the new root has already finished its transition, apply its UI
    // before the current event returns. The normal pass rejects an unstable
    // presenter; a main-queue pass handles a root that attaches slightly later.
    if(MCDDiagnosticPresenter(w)&&g==MCDStandaloneGeneration)MCDRefreshBinding();
    dispatch_async(dispatch_get_main_queue(),^{
        if(g==MCDStandaloneGeneration&&MCDStandalonePanel)MCDRefreshBinding();
    });
    MCDStandaloneScheduleVerify(g,8,0);
}
static NSString *MCDStandaloneOriginalTitle(UIView *item,UIWindow *w){
    NSString *result=nil;
    for(UIView *box in item.subviews)if([box isMemberOfClass:UIView.class]&&MCDLive(box,w))
        for(UIView *v in box.subviews)if([v isMemberOfClass:UILabel.class]&&MCDLive(v,w)&&MCDKind(MCDTitle(v))!=MCD_UNKNOWN){
            if(result)return nil;result=MCDTitle(v);
        }
    return result;
}
static NSArray<NSString *> *MCDStandaloneVerifiedEndpoints(UIWindow *w,UITabBarController *tabs){
    UITabBar *bar=tabs.tabBar;NSUInteger n=tabs.viewControllers.count;
    if((n!=4&&n!=5)||bar.items.count!=n||!MCDLive(bar,w))return nil;
    for(NSUInteger i=0;i<n;i++)if(tabs.viewControllers[i].tabBarItem!=bar.items[i])return nil;
    UIView *home=nil,*mine=nil;NSMutableArray<UIControl *> *native=[NSMutableArray array];
    for(UIView *v in bar.subviews){
        NSString *name=NSStringFromClass(v.class);
        if([name isEqualToString:@"UITabBarButton"]&&[v isKindOfClass:UIControl.class]){
            [native addObject:(UIControl *)v];continue;
        }
        if(!mcd_item_class(name.UTF8String)||!MCDLive(v,w)||v.userInteractionEnabled)continue;
        MCDTabKind k=MCDItemLabel(v,w);
        if(k==MCD_HOME){if(home)return nil;home=v;}else if(k==MCD_MINE){if(mine)return nil;mine=v;}
    }
    if(!home||!mine||native.count!=n)return nil;
    CGRect b=MCDRect(bar,w),h=MCDRect(home,w),m=MCDRect(mine,w);
    if(!mcd_mine_position(CGRectGetMidX(h)-CGRectGetMinX(b),CGRectGetMidX(m)-CGRectGetMinX(b),CGRectGetWidth(b)))return nil;
    [native sortUsingComparator:^NSComparisonResult(UIControl *x,UIControl *y){
        CGFloat a=CGRectGetMidX(MCDRect(x,w)),c=CGRectGetMidX(MCDRect(y,w));
        return a<c?NSOrderedAscending:a>c?NSOrderedDescending:NSOrderedSame;
    }];
    NSArray *visuals=@[home,mine],*controls=@[native.firstObject,native.lastObject];
    // A currently validated compact preview preserves the exact endpoint
    // identities even if hidden marketing views have zeroed their frames.
    if(MCDPreviewBar==bar&&MCDPreviewRow.firstObject.count==n&&MCDPreviewRow.lastObject.count==n&&
       [MCDPreviewItems isEqualToArray:bar.items]&&MCDPreviewRow.firstObject.firstObject==home&&
       MCDPreviewRow.firstObject.lastObject==mine){
        controls=@[MCDPreviewRow.lastObject.firstObject,MCDPreviewRow.lastObject.lastObject];
    }
    NSMutableArray *titles=[NSMutableArray array];
    for(NSUInteger i=0;i<2;i++){
        UIView *v=visuals[i];UIControl *c=controls[i];CGRect f=MCDRect(v,w),g=MCDRect(c,w);
        CGPoint center=CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f));
        if(!MCDLive(c,w)||!c.enabled||!c.userInteractionEnabled||
           !CGRectContainsRect(CGRectInset(b,-2,-2),f)||!CGRectContainsPoint(g,center)||
           !MCDInside([w hitTest:center withEvent:nil],c))return nil;
        // MCDItemLabel already validated the exact original visual label and bounds.
        NSString *title=MCDStandaloneOriginalTitle(v,w);
        if(MCDKind(title)!=(i==0?MCD_HOME:MCD_MINE))title=i==0?@"首页":@"我的";
        [titles addObject:title];
    }
    return titles;
}
static NSArray<NSString *> *MCDStandaloneInitial(UIWindow *w,UIViewController *top,UITabBarController *tabs) {
    UITabBar *bar=tabs.tabBar;NSUInteger n=tabs.viewControllers.count;
    if((n!=4&&n!=5)||bar.items.count!=n)return nil;
    // Exact same row that V19 uses for working native simplification. It
    // validates controller/item identities, slot geometry, actual hit controls,
    // endpoint names, and duplicate endpoints. No second marketing-label gate.
    if(MCDTwoTabEnabled)return MCDStandaloneVerifiedEndpoints(w,tabs);
    NSArray<NSArray<UIView *> *> *row=MCDActiveRow(w,top);
    if(!row||row.firstObject.count!=n||row.lastObject.count!=n)return nil;
    NSMutableArray<NSString *> *titles=[NSMutableArray array];
    for(NSUInteger i=0;i<n;i++){
        if(!mcd_standalone_allowed(n,i,MCDTwoTabEnabled))continue;
        UIView *visual=row.firstObject[i],*native=row.lastObject[i];
        if(!MCDLive(visual,w)||!MCDLive(native,w)||!native.userInteractionEnabled||
           ![native isKindOfClass:UIControl.class]||![(UIControl *)native isEnabled])return nil;
        NSString *title=MCDStandaloneOriginalTitle(visual,w);
        if(!title.length){
            NSString *itemTitle=bar.items[i].title;
            if(MCDKind(itemTitle)!=MCD_UNKNOWN)title=itemTitle;
            else if(MCDKind(native.accessibilityLabel)!=MCD_UNKNOWN)title=native.accessibilityLabel;
        }
        if(i==0&&MCDKind(title)!=MCD_HOME)return nil;
        if(i==n-1&&MCDKind(title)!=MCD_MINE)return nil;
        if(mcd_middle(n,i)){
            if(mcd_keep(MCDKind(title)))return nil;
            // An image-only changing campaign may genuinely have no usable
            // text. Its hit and original controller are still verified.
            // Use a neutral slot label, never claim a guessed function.
            if(!title.length)title=i==n-2?@"麦麦商城":[NSString stringWithFormat:@"第%lu项",(unsigned long)(i+1)];
        }
        if([titles containsObject:title])return nil;
        [titles addObject:title];
    }
    if(titles.count!=(MCDTwoTabEnabled?2:n))return nil;
    return titles;
}
static BOOL MCDStandalonePreparedGlassHits(void){
    NSArray<NSValue *> *frames=[MCDStandaloneHost glassButtonFrames];
    if(frames.count!=MCDStandaloneIndexes.count)return NO;
    // Verify the SwiftUI host's own hit delivery synchronously before
    // hiding the original bar. These temporary presentation properties
    // are restored inside the same main-thread pass, before any display.
    UIControl *panel=MCDStandalonePanel;
    CGFloat alpha=panel.alpha;BOOL interactive=panel.userInteractionEnabled,ok=YES;
    [UIView performWithoutAnimation:^{
        panel.alpha=1;panel.userInteractionEnabled=YES;
    }];
    for(NSValue *value in frames){
        CGRect f=value.CGRectValue;
        UIView *hit=[panel hitTest:CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f)) withEvent:nil];
        if(hit==panel||!MCDInside(hit,panel)){ok=NO;break;}
    }
    [UIView performWithoutAnimation:^{panel.alpha=alpha;panel.userInteractionEnabled=interactive;}];
    return ok;
}
static void MCDStandaloneFinishInstall(NSUInteger generation,NSUInteger retries){
    if(generation!=MCDStandaloneGeneration||!MCDStandalonePending||!MCDStandalonePanel||MCDStandaloneAttemptSuspended)return;
    ++MCDDiagAttempts[MCD_DIAG_TABS];
    UIWindow *w=MCDActiveWindow();
    MCDPresenterReason reason=MCD_PRESENTER_READY;
    UIViewController *top=MCDDiagnosticPresenterWithReason(w,&reason);
    if(MCDParkRetainedChild(w))return;
    UITabBarController *tabs=MCDStandaloneOwner;
    if(!MCDStandaloneEnabled||!tabs||MCDStandalonePanel.superview!=tabs.viewIfLoaded){
        MCDStandaloneFail(@"SwiftUI 承载视图或原底栏所有者变化，已回退");return;
    }
    if(!MCDStandaloneModel(tabs)){
        MCDStandaloneFail(@"原有控制器或 TabBarItem 身份发生变化，已回退");return;
    }
    if(!top){
        // Modal/keyboard/background suspend without burning the budget;
        // the original bar stays usable throughout the trial install.
        if(mcd_presenter_action(reason)==MCD_PRESENTER_ACT_SUSPEND){
            MCDStandaloneInstallRetries=retries;MCDStandaloneSuspendAttempts();return;
        }
        if(retries){MCDStandaloneScheduleFinish(generation,retries-1,120);return;}
        MCDStandaloneFail(@"等待根页面稳定超时，原栏保持可用");return;
    }
    if(MCDStandaloneTopIsModal(top)){
        MCDStandaloneInstallRetries=retries;MCDStandaloneSuspendAttempts();return;
    }
    if(!MCDStandaloneSafeRoot(w,top)){
        MCDStandaloneFail(@"实际选中根页面或安全条件不符，已回退");return;
    }
    [MCDStandalonePanel layoutIfNeeded];[tabs.view layoutIfNeeded];
    UITabBar *swiftBar=MCDStandaloneSwiftBar();
    BOOL glass=[MCDStandaloneHost isGlassFallback];
    BOOL ready=glass?MCDStandalonePreparedGlassHits():
        MCDStandaloneNativePrepared(swiftBar);
    if(!ready){
        if(!glass&&retries<=8&&retries>0){
            [MCDStandaloneHost activateGlassFallback];
            MCDStandaloneFinding=@"原生 TabView 未定位，准备 SwiftUI 系统玻璃组件";
        }
        if(retries){MCDStandaloneScheduleFinish(generation,retries-1,120);return;}
        MCDStandaloneFail([MCDStandaloneHost glassButtonFrames].count==MCDStandaloneIndexes.count?@"试装玻璃组件本地按钮命中失败，保留原栏":@"SwiftUI 玻璃布局未就绪，原底栏保持可用");return;
    }
    if(@available(iOS 26.0,*)){
        MCDRestoreTabs();
        MCDStandaloneBarWasHidden=tabs.tabBar.hidden;
        if(object_getClass(tabs.tabBar)!=UITabBar.class){MCDStandaloneFail(@"原底栏类型发生变化，保留原栏");return;}
        MCDStandaloneOwnsHidden=YES;[tabs setTabBarHidden:YES animated:NO];[tabs.view layoutIfNeeded];
        CGRect safe=[w convertRect:w.safeAreaLayoutGuide.layoutFrame toView:tabs.view];
        if(!MCDStandaloneNativeGone(tabs,w)||CGRectGetMaxY(tabs.contentLayoutGuide.layoutFrame)<CGRectGetMaxY(safe)-4){
            MCDStandaloneFail(@"系统未释放原底栏空间，已回退");return;
        }
        if(!MCDStandaloneLockNativeBar(tabs)){
            MCDStandaloneFail(@"原底栏可见性锁未安装，保留原栏");return;
        }
        CGRect frame=MCDStandaloneFrame(w,tabs.view);
        if(CGRectIsEmpty(frame)){MCDStandaloneFail(@"SwiftUI 底栏空间不足");return;}
        MCDStandaloneAppliedInsets=tabs.additionalSafeAreaInsets;
        MCDStandaloneOriginalInsets=MCDStandaloneAppliedInsets;
        MCDStandaloneAppliedInsets.bottom+=CGRectGetHeight(frame)+6;
        tabs.additionalSafeAreaInsets=MCDStandaloneAppliedInsets;MCDStandaloneOwnsInsets=YES;
        MCDStandalonePanel.frame=frame;MCDStandalonePanel.alpha=1;MCDStandalonePanel.userInteractionEnabled=YES;MCDStandalonePanel.hidden=NO;
        [tabs.view bringSubviewToFront:MCDStandalonePanel];MCDStandaloneSelection(tabs);
        [tabs.view layoutIfNeeded];MCDStandalonePending=NO;MCDStandaloneApplying=NO;MCDStandaloneDormantInteractions=NO;
        MCDStandaloneFinding=[NSString stringWithFormat:@"SwiftUI %@ · %lu项",glass?@"系统玻璃组件":@"原生 TabView",(unsigned long)MCDStandaloneIndexes.count];
        if(MCDStandaloneContext(w,MCDDiagnosticPresenter(w))){
            // Already genuinely clickable: do not impose a fixed 120ms
            // rejection window. Failure is still never declared here.
            MCDDiagMark(MCD_DIAG_TABS,MCD_DIAG_CLICKABLE);
            dispatch_async(dispatch_get_main_queue(),^{MCDRefreshBinding();});
        }else{
            MCDStandaloneApplying=YES;NSUInteger g=++MCDStandaloneGeneration;
            MCDStandaloneScheduleVerify(g,8,0);
        }
    }else MCDStandaloneFail(@"系统不支持 SwiftUI 玻璃底栏");
}
static BOOL MCDApplyStandalone(UIWindow *w,UIViewController *top) {
    if(!MCDStandaloneEnabled||MCDStandaloneFailed)return NO;
    if(MCDStandalonePending)return NO;
    if(MCDStandaloneApplying)return MCDStandalonePanel!=nil;
    if(@available(iOS 26.0,*)){
        if(MCDStandalonePanel){
            if(!MCDStandaloneRepair(w,top)){MCDStandaloneFail([NSString stringWithFormat:@"玻璃栏校验失败：%@",MCDStandaloneRepairDetail]);return NO;}
            return YES;
        }
        if(MCDStandaloneOwnsHidden)return NO;
        UITabBarController *tabs=MCDEntryContext(w,top);
        if(!tabs||tabs.isTabBarHidden)return NO;
        if(!MCDStandaloneShownEnabled(tabs)||!MCDStandaloneDelegateSupported(tabs)){
            MCDStandaloneFailed=YES;MCDStandaloneFinding=@"原生入口或选择代理不兼容，保留原栏";return NO;
        }
        // Do not dismantle a working native compact bar on every failed trial.
        NSArray<NSString *> *titles=MCDStandaloneInitial(w,top,tabs);
        if(!titles){
            if(++MCDStandalonePreflightFailures>=6){MCDStandaloneFailed=YES;MCDStandaloneFinding=@"原生端点或完整槽位映射未通过，已回退原栏";}
            else MCDStandaloneFinding=@"等待原生槽位稳定（原栏保持可用）";
            return NO;
        }
        MCDStandalonePreflightFailures=0;
        CGRect f=MCDStandaloneFrame(w,tabs.view);if(CGRectIsEmpty(f)){MCDStandaloneFailed=YES;MCDStandaloneFinding=@"底栏空间不足，已回退";return NO;}
        MCDStandaloneOwner=tabs;MCDStandaloneControllers=[tabs.viewControllers copy];MCDStandaloneItems=[tabs.tabBar.items copy];
        MCDStandaloneTwoMode=MCDTwoTabEnabled;MCDStandaloneTitles=[titles copy];
        NSMutableArray *indexes=[NSMutableArray array],*symbols=[NSMutableArray array];
        for(NSUInteger i=0;i<tabs.viewControllers.count;i++)if(mcd_standalone_allowed(tabs.viewControllers.count,i,MCDStandaloneTwoMode))[indexes addObject:@(i)];
        for(NSString *title in titles)[symbols addObject:MCDStandaloneSymbol(MCDKind(title))];
        MCDStandaloneIndexes=[indexes copy];
        Class<MCDSwiftNativeTabsBridge> factory=(Class<MCDSwiftNativeTabsBridge>)NSClassFromString(@"MCDSwiftNativeTabsHost");
        if(!factory||![factory respondsToSelector:@selector(createWithTitles:symbols:indexes:selected:onSelect:)]){
            MCDStandaloneFail(@"SwiftUI 承载模块不可用");return NO;
        }
        UIViewController *host=[factory createWithTitles:titles symbols:symbols indexes:indexes selected:tabs.selectedIndex onSelect:^(NSInteger index){MCDStandaloneHandleSelection(index);}];
        if(!host||![host respondsToSelector:@selector(setSelectedIndex:)]||
           ![host respondsToSelector:@selector(glassButtonFrames)]||![host respondsToSelector:@selector(isGlassFallback)]||![host respondsToSelector:@selector(activateGlassFallback)]||![host respondsToSelector:@selector(setSettingsAction:)]||![host respondsToSelector:@selector(setReadyAction:)]){
            MCDStandaloneFail(@"SwiftUI 承载控制器验证失败");return NO;
        }
        MCDStandaloneHost=(UIViewController<MCDSwiftNativeTabsBridge> *)host;
        [MCDStandaloneHost setSettingsAction:^{MCDRequestStandaloneSettings();}];
        __weak UIViewController *weakHost=host;
        [MCDStandaloneHost setReadyAction:^{
            if(weakHost&&weakHost==MCDStandaloneHost)MCDStandaloneFramesReady();
        }];
        [MCDStandaloneHost activateGlassFallback];
        if(![host.view isKindOfClass:UIControl.class]){MCDStandaloneFail(@"SwiftUI 玻璃宿主视图不符");return NO;}
        MCDStandalonePanel=(UIControl *)host.view;MCDStandalonePanel.frame=f;
        // Prepare without hiding the SwiftUI hierarchy (hidden hosts may not
        // build their native bar). Alpha disables hits while preserving layout.
        MCDStandalonePanel.alpha=0.01;MCDStandalonePanel.userInteractionEnabled=NO;
        MCDStandalonePending=YES;MCDStandaloneApplying=YES;
        // Do not add an extra controller to the original tab controller.
        // This is an independently retained host; its SwiftUI child has
        // normal containment inside it, and we supply its appearance events.
        [host beginAppearanceTransition:YES animated:NO];
        [tabs.view addSubview:host.view];
        [host endAppearanceTransition];MCDStandaloneHostAppeared=YES;
        [host.view layoutIfNeeded];
        if(!MCDStandaloneModel(tabs)){
            MCDStandaloneFail(@"试装后原导航模型发生变化，已回退");return NO;
        }
        MCDStandaloneFinding=@"正在安装 SwiftUI 系统玻璃组件（原栏仍可用）";
        MCDDiagStart(MCD_DIAG_TABS);
        NSUInteger g=++MCDStandaloneGeneration;
        // Immediate merged attempt; the 120ms chain inside FinishInstall is
        // only the missed-ready-event fallback, single-flight throughout.
        MCDStandaloneScheduleFinish(g,16,0);
        return NO;
    }
    MCDStandaloneFinding=@"系统不支持 SwiftUI 原生玻璃";return NO;
}
