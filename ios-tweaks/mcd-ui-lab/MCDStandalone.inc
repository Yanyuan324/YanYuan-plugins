// V19: opt-in, one bounded SwiftUI attempt; original navigation remains available.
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
- (UITabBar *)nativeTabBarView;
@end
static UIViewController<MCDSwiftNativeTabsBridge> *MCDStandaloneHost;
static BOOL MCDStandalonePending=NO;
static NSUInteger MCDStandaloneGeneration=0;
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
        if(title.length&&![title isEqualToString:MCDStandaloneTitles[i]])return nil;
        CGPoint p=CGPointMake(CGRectGetMidX(rect),CGRectGetMidY(rect));
        if(!MCDInside([w hitTest:p withEvent:nil],c))return nil;
        last=CGRectGetMidX(rect);
    }
    return controls;
}
static BOOL MCDStandaloneContext(UIWindow *w, UIViewController *top) {
    UITabBar *bar=MCDStandaloneSwiftBar();
    return !MCDStandalonePending&&MCDStandaloneSafeRoot(w,top)&&MCDStandalonePanel&&
        MCDStandalonePanel.superview==MCDStandaloneOwner.viewIfLoaded&&MCDLive(MCDStandalonePanel,w)&&
        MCDStandaloneOwnsHidden&&MCDStandaloneNativeGone(MCDStandaloneOwner,w)&&
        bar&&MCDStandaloneNativeControls(w,bar).count==MCDStandaloneIndexes.count;
}
static UIControl *MCDStandaloneMineControl(UIWindow *w,UIViewController *top) {
    return MCDStandaloneContext(w,top)?MCDStandalonePanel:nil;
}
static BOOL MCDStandaloneMineGesture(UIGestureRecognizer *gesture,UIWindow *w,UIViewController *top){
    if(gesture.view!=MCDStandalonePanel)return YES;
    if(!MCDStandaloneContext(w,top))return NO;
    NSArray<UIControl *> *controls=MCDStandaloneNativeControls(w,MCDStandaloneSwiftBar());
    UIControl *mine=controls.lastObject;
    if(!mine||MCDKind(MCDStandaloneTitles.lastObject)!=MCD_MINE)return NO;
    CGPoint point=[gesture locationInView:w];
    return CGRectContainsPoint(MCDRect(mine,w),point)&&MCDInside([w hitTest:point withEvent:nil],mine);
}
static BOOL MCDStandaloneSelectedIsRoot(UITabBarController *tabs) {
    UIViewController *selected=tabs.selectedViewController;
    if([selected isKindOfClass:UINavigationController.class])
        return ((UINavigationController *)selected).viewControllers.count==1;
    return selected!=nil;
}
static void MCDStandaloneClearOwnership(void) {
    MCDStandaloneOwner=nil;MCDStandaloneControllers=nil;MCDStandaloneItems=nil;
    MCDStandaloneOwnsHidden=NO;MCDStandaloneOwnsInsets=NO;
}
static void MCDRestoreStandalone(void) {
    ++MCDStandaloneGeneration;MCDStandalonePending=NO;MCDStandaloneApplying=NO;
    UITabBarController *tabs=MCDStandaloneOwner;
    UIViewController *host=MCDStandaloneHost;
    if(host.parentViewController)[host willMoveToParentViewController:nil];
    [MCDStandalonePanel removeFromSuperview];
    if(host.parentViewController)[host removeFromParentViewController];
    MCDStandaloneHost=nil;MCDStandalonePanel=nil;MCDStandaloneIndexes=nil;MCDStandaloneTitles=nil;
    if(tabs&&MCDStandaloneOwnsInsets){
        UIEdgeInsets current=tabs.additionalSafeAreaInsets;
        if(fabs(current.bottom-MCDStandaloneAppliedInsets.bottom)<0.5){
            current.bottom=MCDStandaloneOriginalInsets.bottom;tabs.additionalSafeAreaInsets=current;
        }
    }
    MCDStandaloneOwnsInsets=NO;
    if(tabs&&MCDStandaloneOwnsHidden&&!MCDStandaloneSelectedIsRoot(tabs))return;
    if(tabs&&MCDStandaloneOwnsHidden){
        if(@available(iOS 18.0,*)){if(tabs.isTabBarHidden)[tabs setTabBarHidden:NO animated:NO];}
    }
    MCDStandaloneClearOwnership();
}
static void MCDStandaloneFlushPending(UIWindow *w,UIViewController *top) {
    if(MCDStandalonePanel||!MCDStandaloneOwnsHidden)return;
    UITabBarController *tabs=MCDStandaloneOwner;
    if(!tabs){MCDStandaloneClearOwnership();return;}
    if(top&&MCDTabs(top)==tabs&&MCDStandaloneRootSelected(tabs,top)){
        if(@available(iOS 18.0,*)){if(tabs.isTabBarHidden)[tabs setTabBarHidden:NO animated:NO];}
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
static BOOL MCDStandaloneRepair(UIWindow *w,UIViewController *top){
    if(MCDStandalonePending||MCDStandaloneApplying||!MCDStandaloneSafeRoot(w,top)||!MCDStandalonePanel)return NO;
    UITabBarController *tabs=MCDStandaloneOwner;
    if(!MCDStandaloneOwnsHidden)return NO;
    if(@available(iOS 26.0,*)){
        if(!MCDStandaloneNativeGone(tabs,w)){
            MCDStandalonePanel.hidden=YES;
            [tabs setTabBarHidden:YES animated:NO];[tabs.view layoutIfNeeded];
            if(!MCDStandaloneNativeGone(tabs,w))return NO;
        }
        UIEdgeInsets current=tabs.additionalSafeAreaInsets;
        if(fabs(current.bottom-MCDStandaloneAppliedInsets.bottom)>=0.5){
            if(fabs(current.bottom-MCDStandaloneOriginalInsets.bottom)>=0.5)return NO;
            current.bottom=MCDStandaloneAppliedInsets.bottom;
            tabs.additionalSafeAreaInsets=current;
        }
        if(MCDStandalonePanel.superview!=tabs.viewIfLoaded)return NO;
        CGRect frame=MCDStandaloneFrame(w,tabs.view);
        if(CGRectIsEmpty(frame))return NO;
        if(!CGRectEqualToRect(MCDStandalonePanel.frame,frame))MCDStandalonePanel.frame=frame;
        MCDStandalonePanel.hidden=NO;
        [tabs.view bringSubviewToFront:MCDStandalonePanel];
        MCDStandaloneSelection(tabs);
        return MCDStandaloneContext(w,top);
    }
    return NO;
}
static void MCDStandaloneAfterSelection(NSUInteger generation,NSUInteger retries){
    if(generation!=MCDStandaloneGeneration||!MCDStandalonePanel)return;
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(!top&&retries){
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,120*NSEC_PER_MSEC),dispatch_get_main_queue(),^{MCDStandaloneAfterSelection(generation,retries-1);});return;
    }
    MCDStandaloneApplying=NO;
    if(!MCDStandaloneSafeRoot(w,top)){
        MCDStandaloneFinding=@"原生页面或模态变更，暂恢复原栏";MCDRestoreStandalone();MCDRefreshBinding();return;
    }
    if(!MCDStandaloneRepair(w,top)){
        if(retries){MCDStandaloneApplying=YES;dispatch_after(dispatch_time(DISPATCH_TIME_NOW,120*NSEC_PER_MSEC),dispatch_get_main_queue(),^{MCDStandaloneAfterSelection(generation,retries-1);});return;}
        MCDStandaloneFail(@"切页后 SwiftUI 底栏或安全区重新绑定失败");return;
    }
    MCDStandaloneFinding=@"系统 SwiftUI TabView 已重新绑定";MCDRefreshBinding();
}
static void MCDStandaloneHandleSelection(NSInteger index){
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    UITabBarController *tabs=MCDStandaloneOwner;
    if(MCDStandaloneApplying||!MCDStandaloneContext(w,top)||index<0||
       ![MCDStandaloneIndexes containsObject:@(index)]||!mcd_standalone_allowed(tabs.viewControllers.count,(NSUInteger)index,MCDStandaloneTwoMode)){
        MCDStandaloneSelection(tabs);return;
    }
    UIViewController *target=MCDStandaloneControllers[(NSUInteger)index],*before=tabs.selectedViewController;
    if(before==target||!target.tabBarItem.enabled||!MCDStandaloneDelegateSupported(tabs)){MCDStandaloneSelection(tabs);return;}
    id<UITabBarControllerDelegate> delegate=tabs.delegate;MCDStandaloneApplying=YES;
    BOOL allowed=![delegate respondsToSelector:@selector(tabBarController:shouldSelectViewController:)]||
        [delegate tabBarController:tabs shouldSelectViewController:target];
    if(allowed&&target.tabBarItem.enabled&&MCDDiagnosticPresenter(w)==top&&MCDStandaloneSafeRoot(w,top)&&tabs.delegate==delegate&&tabs.selectedViewController==before){
        tabs.selectedIndex=(NSUInteger)index;
        if(tabs.selectedViewController==target&&tabs.delegate==delegate&&[delegate respondsToSelector:@selector(tabBarController:didSelectViewController:)])
            [delegate tabBarController:tabs didSelectViewController:target];
    }
    MCDStandaloneSelection(tabs);
    if(!MCDStandaloneNativeGone(tabs,w))MCDStandalonePanel.hidden=YES;
    NSUInteger g=++MCDStandaloneGeneration;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,120*NSEC_PER_MSEC),dispatch_get_main_queue(),^{MCDStandaloneAfterSelection(g,8);});
}
static NSString *MCDStandaloneOriginalTitle(UIView *item,UIWindow *w){
    NSString *result=nil;
    for(UIView *box in item.subviews)if([box isMemberOfClass:UIView.class]&&MCDLive(box,w))
        for(UIView *v in box.subviews)if([v isMemberOfClass:UILabel.class]&&MCDLive(v,w)&&MCDKind(MCDTitle(v))!=MCD_UNKNOWN){
            if(result)return nil;result=MCDTitle(v);
        }
    return result;
}
static NSArray<NSString *> *MCDStandaloneInitial(UIWindow *w,UIViewController *top,UITabBarController *tabs) {
    UITabBar *bar=tabs.tabBar;NSUInteger n=tabs.viewControllers.count;
    if((n!=4&&n!=5)||bar.items.count!=n)return nil;
    for(NSUInteger i=0;i<n;i++)if(tabs.viewControllers[i].tabBarItem!=bar.items[i])return nil;
    NSMutableArray<UIView *> *visuals=[NSMutableArray array];
    for(UIView *v in bar.subviews){
        if(!mcd_item_class(NSStringFromClass(v.class).UTF8String)||!MCDLive(v,w)||v.userInteractionEnabled)continue;
        MCDTabKind k=MCDItemLabel(v,w);
        if(MCDTwoTabEnabled&&k!=MCD_HOME&&k!=MCD_MINE)continue;
        [visuals addObject:v];
    }
    if(visuals.count!=(MCDTwoTabEnabled?2:n))return nil;
    [visuals sortUsingComparator:^NSComparisonResult(UIView *a,UIView *b){
        CGFloat x=CGRectGetMidX(MCDRect(a,w)),y=CGRectGetMidX(MCDRect(b,w));
        return x<y?NSOrderedAscending:x>y?NSOrderedDescending:NSOrderedSame;
    }];
    MCDTabKind kinds[5]={0};NSMutableArray *titles=[NSMutableArray array],*hits=[NSMutableArray array];
    for(NSUInteger i=0;i<visuals.count;i++){
        UIView *v=visuals[i];NSString *title=MCDStandaloneOriginalTitle(v,w);
        if(!title.length||(kinds[i]=MCDKind(title))==MCD_UNKNOWN||MCDItemLabel(v,w)!=kinds[i])return nil;
        CGRect f=MCDRect(v,w);
        UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f)) withEvent:nil];
        while(hit&&hit.superview!=bar&&hit!=bar)hit=hit.superview;
        if(!hit||hit.superview!=bar||![NSStringFromClass(hit.class) isEqualToString:@"UITabBarButton"]||
           ![hit isKindOfClass:UIControl.class]||![(UIControl *)hit isEnabled]||!hit.userInteractionEnabled||[hits containsObject:hit])return nil;
        [hits addObject:hit];[titles addObject:title];
    }
    if(MCDTwoTabEnabled){
        CGRect b=MCDRect(bar,w),h=MCDRect(visuals.firstObject,w),m=MCDRect(visuals.lastObject,w);
        if(kinds[0]!=MCD_HOME||kinds[1]!=MCD_MINE||
           !mcd_mine_position(CGRectGetMidX(h)-CGRectGetMinX(b),CGRectGetMidX(m)-CGRectGetMinX(b),CGRectGetWidth(b)))return nil;
    }else if(!mcd_row_order(kinds,n))return nil;
    return titles;
}
static void MCDStandaloneFinishInstall(NSUInteger generation,NSUInteger retries){
    if(generation!=MCDStandaloneGeneration||!MCDStandalonePending||!MCDStandalonePanel)return;
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    UITabBarController *tabs=MCDStandaloneOwner;
    if(!MCDStandaloneEnabled||!MCDStandaloneSafeRoot(w,top)||MCDStandalonePanel.superview!=tabs.viewIfLoaded){
        MCDStandaloneFail(@"SwiftUI 安装期根页面或映射改变，已恢复原栏");return;
    }
    [MCDStandalonePanel layoutIfNeeded];[tabs.view layoutIfNeeded];
    UITabBar *swiftBar=MCDStandaloneSwiftBar();
    if(!swiftBar||CGRectIsEmpty(swiftBar.bounds)){
        if(retries){dispatch_after(dispatch_time(DISPATCH_TIME_NOW,120*NSEC_PER_MSEC),dispatch_get_main_queue(),^{MCDStandaloneFinishInstall(generation,retries-1);});return;}
        MCDStandaloneFail(@"SwiftUI 系统底栏未定位，保留原底栏");return;
    }
    if(@available(iOS 26.0,*)){
        MCDRestoreTabs();MCDRestoreGlass();
        MCDStandaloneOwnsHidden=YES;[tabs setTabBarHidden:YES animated:NO];[tabs.view layoutIfNeeded];
        CGRect safe=[w convertRect:w.safeAreaLayoutGuide.layoutFrame toView:tabs.view];
        if(!MCDStandaloneNativeGone(tabs,w)||CGRectGetMaxY(tabs.contentLayoutGuide.layoutFrame)<CGRectGetMaxY(safe)-4){
            MCDStandaloneFail(@"系统未释放原底栏空间，已回退");return;
        }
        CGRect frame=MCDStandaloneFrame(w,tabs.view);
        if(CGRectIsEmpty(frame)){MCDStandaloneFail(@"SwiftUI 底栏空间不足");return;}
        MCDStandaloneAppliedInsets=tabs.additionalSafeAreaInsets;
        MCDStandaloneOriginalInsets=MCDStandaloneAppliedInsets;
        MCDStandaloneAppliedInsets.bottom+=CGRectGetHeight(frame)+6;
        tabs.additionalSafeAreaInsets=MCDStandaloneAppliedInsets;MCDStandaloneOwnsInsets=YES;
        MCDStandalonePanel.frame=frame;MCDStandalonePanel.alpha=1;MCDStandalonePanel.userInteractionEnabled=YES;MCDStandalonePanel.hidden=NO;
        [tabs.view bringSubviewToFront:MCDStandalonePanel];MCDStandaloneSelection(tabs);
        [tabs.view layoutIfNeeded];MCDStandalonePending=NO;MCDStandaloneApplying=NO;
        MCDStandaloneFinding=[NSString stringWithFormat:@"SwiftUI 原生 TabView · %lu项",(unsigned long)MCDStandaloneIndexes.count];
        // Avoid declaring failure in the same UIKit layout pass.
        MCDStandaloneApplying=YES;NSUInteger g=++MCDStandaloneGeneration;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,120*NSEC_PER_MSEC),dispatch_get_main_queue(),^{MCDStandaloneAfterSelection(g,8);});
    }else MCDStandaloneFail(@"系统不支持 SwiftUI 玻璃底栏");
}
static BOOL MCDApplyStandalone(UIWindow *w,UIViewController *top) {
    if(!MCDStandaloneEnabled||MCDStandaloneFailed)return NO;
    if(MCDStandalonePending)return NO;
    if(MCDStandaloneApplying)return MCDStandalonePanel!=nil;
    if(@available(iOS 26.0,*)){
        if(MCDStandalonePanel){
            if(!MCDStandaloneRepair(w,top)){MCDStandaloneFail(@"SwiftUI 容器、映射或安全区变化，回退原栏");return NO;}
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
        if(!titles){MCDStandaloneFailed=YES;MCDStandaloneFinding=@"原生标签或命中映射未通过，已回退原栏";return NO;}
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
        if(!host||![host.view isKindOfClass:UIControl.class]||![host respondsToSelector:@selector(nativeTabBarView)]||![host respondsToSelector:@selector(setSelectedIndex:)]){
            MCDStandaloneFail(@"SwiftUI 承载控制器验证失败");return NO;
        }
        MCDStandaloneHost=(UIViewController<MCDSwiftNativeTabsBridge> *)host;
        MCDStandalonePanel=(UIControl *)host.view;MCDStandalonePanel.frame=f;
        // Prepare without hiding the SwiftUI hierarchy (hidden hosts may not
        // build their native bar). Alpha disables hits while preserving layout.
        MCDStandalonePanel.alpha=0.01;MCDStandalonePanel.userInteractionEnabled=NO;
        MCDStandalonePending=YES;MCDStandaloneApplying=YES;
        [tabs addChildViewController:host];[tabs.view addSubview:host.view];[host didMoveToParentViewController:tabs];[host.view layoutIfNeeded];
        MCDStandaloneFinding=@"正在安装 SwiftUI 原生 TabView（原栏仍可用）";
        NSUInteger g=++MCDStandaloneGeneration;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,120*NSEC_PER_MSEC),dispatch_get_main_queue(),^{MCDStandaloneFinishInstall(g,8);});
        return NO;
    }
    MCDStandaloneFinding=@"系统不支持 SwiftUI 原生玻璃";return NO;
}
