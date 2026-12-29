// V17 draft: opt-in, single independent Liquid Glass bar.
// Only the verified Home and Mine controller identities are selectable.
// Never replace the controller, data source, delegate, or original items.
static __weak UITabBarController *MCDStandaloneOwner;
static NSArray<UIViewController *> *MCDStandaloneControllers;
static NSArray<UITabBarItem *> *MCDStandaloneItems;
static UIVisualEffectView *MCDStandalonePanel;
static UIButton *MCDStandaloneHome,*MCDStandaloneMine;
static UIEdgeInsets MCDStandaloneOriginalInsets,MCDStandaloneAppliedInsets;
static BOOL MCDStandaloneOwnsHidden=NO,MCDStandaloneOwnsInsets=NO,MCDStandaloneApplying=NO;

static BOOL MCDStandaloneRootSelected(UITabBarController *tabs, UIViewController *top) {
    if(!tabs||!top)return NO;
    UIViewController *selected=tabs.selectedViewController;
    if([selected isKindOfClass:UINavigationController.class])
        return ((UINavigationController *)selected).viewControllers.firstObject==top;
    return selected==top;
}
static BOOL MCDStandaloneModel(UITabBarController *tabs) {
    NSUInteger n=tabs.viewControllers.count;
    if((n!=4&&n!=5)||tabs.tabBar.items.count!=n||
       ![tabs.viewControllers isEqualToArray:MCDStandaloneControllers]||
       ![tabs.tabBar.items isEqualToArray:MCDStandaloneItems])return NO;
    for(NSUInteger i=0;i<n;i++)if(tabs.viewControllers[i].tabBarItem!=tabs.tabBar.items[i])return NO;
    return (tabs.selectedIndex==0||tabs.selectedIndex==n-1)&&tabs.selectedViewController==tabs.viewControllers[tabs.selectedIndex];
}
static BOOL MCDStandaloneNativeGone(UITabBarController *tabs, UIWindow *w) {
    if(@available(iOS 18.0,*)){
        if(!tabs.isTabBarHidden)return NO;
        UITabBar *bar=tabs.tabBar;
        return !MCDLive(bar,w)||CGRectIsEmpty(CGRectIntersection(MCDRect(bar,w),w.bounds));
    }
    return NO;
}
static BOOL MCDStandaloneHit(UIWindow *w,UIButton *button){
    if(!button||!MCDLive(button,w)||!button.enabled||!button.userInteractionEnabled)return NO;
    CGPoint center=[button convertPoint:CGPointMake(CGRectGetMidX(button.bounds),CGRectGetMidY(button.bounds)) toView:w];
    return MCDInside([w hitTest:center withEvent:nil],button);
}
static BOOL MCDStandaloneContext(UIWindow *w, UIViewController *top) {
    if(!MCDStandalonePanel||!w||!top||MCDArmed||MCDKeyboard||MCDSensitiveController(top)||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())return NO;
    UITabBarController *tabs=MCDTabs(top);
    return tabs==MCDStandaloneOwner&&MCDStandaloneModel(tabs)&&MCDStandaloneRootSelected(tabs,top)&&
        MCDStandalonePanel.superview==tabs.viewIfLoaded&&MCDLive(MCDStandalonePanel,w)&&
        MCDStandaloneNativeGone(tabs,w)&&MCDStandaloneOwnsHidden&&
        MCDStandaloneHit(w,MCDStandaloneHome)&&MCDStandaloneHit(w,MCDStandaloneMine);
}
static UIControl *MCDStandaloneMineControl(UIWindow *w,UIViewController *top) {
    return MCDStandaloneContext(w,top)?MCDStandaloneMine:nil;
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
    UITabBarController *tabs=MCDStandaloneOwner;
    [MCDStandalonePanel removeFromSuperview];MCDStandalonePanel=nil;MCDStandaloneHome=nil;MCDStandaloneMine=nil;
    if(tabs&&MCDStandaloneOwnsInsets&&UIEdgeInsetsEqualToEdgeInsets(tabs.additionalSafeAreaInsets,MCDStandaloneAppliedInsets))
        tabs.additionalSafeAreaInsets=MCDStandaloneOriginalInsets;
    MCDStandaloneOwnsInsets=NO;
    // Do not force a tab bar onto a pushed ordering/account page. Drop the
    // overlay immediately; release the hidden flag when the root returns.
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
    CGRect safe=[w convertRect:w.safeAreaLayoutGuide.layoutFrame toView:host];
    CGFloat width=CGRectGetWidth(safe)-32,height=60;
    if(width<180||CGRectGetHeight(safe)<height+20)return CGRectZero;
    return CGRectMake(CGRectGetMinX(safe)+16,CGRectGetMaxY(safe)-height-7,width,height);
}
static void MCDStandaloneLayout(UIWindow *w,UITabBarController *tabs) {
    CGRect f=MCDStandaloneFrame(w,tabs.view);
    if(CGRectIsEmpty(f))return;
    MCDStandalonePanel.frame=f;
    CGFloat width=CGRectGetWidth(f)/2,height=CGRectGetHeight(f);
    MCDStandaloneHome.frame=CGRectMake(4,4,width-6,height-8);
    MCDStandaloneMine.frame=CGRectMake(width+2,4,width-6,height-8);
    MCDStandaloneHome.layer.cornerRadius=(height-8)/2;
    MCDStandaloneMine.layer.cornerRadius=(height-8)/2;
}
static void MCDStandaloneButtonStyle(UIButton *button,BOOL selected,BOOL mine) {
    UIButtonConfiguration *cfg=[UIButtonConfiguration plainButtonConfiguration];
    cfg.title=mine?@"我的":@"首页";
    NSString *symbol=mine?(selected?@"person.crop.circle.fill":@"person.crop.circle"):(selected?@"house.fill":@"house");
    cfg.image=[UIImage systemImageNamed:symbol withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:22 weight:UIFontWeightSemibold]];
    cfg.imagePlacement=NSDirectionalRectEdgeTop;cfg.imagePadding=3;
    cfg.baseForegroundColor=selected?[UIColor colorWithRed:0.70 green:0.42 blue:0.04 alpha:1]:UIColor.labelColor;
    cfg.contentInsets=NSDirectionalEdgeInsetsMake(2,3,2,3);
    button.configuration=cfg;button.selected=selected;
    button.backgroundColor=selected?[UIColor colorWithRed:1 green:0.72 blue:0.12 alpha:0.18]:UIColor.clearColor;
    button.accessibilityTraits=UIAccessibilityTraitButton|(selected?UIAccessibilityTraitSelected:0);
}
static void MCDStandaloneSelection(UITabBarController *tabs) {
    BOOL home=tabs.selectedIndex==0;
    if(!MCDStandaloneHome.configuration||MCDStandaloneHome.selected!=home)
        MCDStandaloneButtonStyle(MCDStandaloneHome,home,NO);
    if(!MCDStandaloneMine.configuration||MCDStandaloneMine.selected==home)
        MCDStandaloneButtonStyle(MCDStandaloneMine,!home,YES);
}
@interface MCDStandaloneTarget : NSObject
- (void)select:(UIButton *)button;
@end
@implementation MCDStandaloneTarget
- (void)select:(UIButton *)button {
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(MCDStandaloneApplying||!MCDStandaloneContext(w,top)||(button!=MCDStandaloneHome&&button!=MCDStandaloneMine))return;
    UITabBarController *tabs=MCDStandaloneOwner;NSUInteger desired=mcd_standalone_target(tabs.viewControllers.count,button==MCDStandaloneMine);
    if(desired>=tabs.viewControllers.count)return;
    UIViewController *target=MCDStandaloneControllers[desired],*before=tabs.selectedViewController;
    if(before==target)return;
    id<UITabBarControllerDelegate> delegate=tabs.delegate;
    MCDStandaloneApplying=YES;
    BOOL allowed=![delegate respondsToSelector:@selector(tabBarController:shouldSelectViewController:)]||
        [delegate tabBarController:tabs shouldSelectViewController:target];
    // A delegate may reject, redirect or present a modal: do not override it.
    if(allowed&&MCDDiagnosticPresenter(w)==top&&MCDStandaloneContext(w,top)&&tabs.delegate==delegate&&tabs.selectedViewController==before){
        tabs.selectedIndex=desired;
        if(tabs.selectedViewController==target&&tabs.delegate==delegate&&
           [delegate respondsToSelector:@selector(tabBarController:didSelectViewController:)])
            [delegate tabBarController:tabs didSelectViewController:target];
    }
    MCDStandaloneApplying=NO;
    if(tabs.selectedViewController==target)MCDStandaloneSelection(tabs);
    // Re-check outside UIKit delegate/selection stack.
    dispatch_async(dispatch_get_main_queue(),^{MCDRefreshBinding();});
}
@end
static MCDStandaloneTarget *MCDStandaloneActions;
static BOOL MCDStandaloneInitial(UIWindow *w,UIViewController *top,UITabBarController *tabs) {
    // Only endpoints are needed. Verify their exact labels, distinct native
    // hit controls and the controller/item identity map before hiding.
    UITabBar *bar=tabs.tabBar;NSUInteger n=tabs.viewControllers.count;
    if((n!=4&&n!=5)||bar.items.count!=n)return NO;
    for(NSUInteger i=0;i<n;i++)if(tabs.viewControllers[i].tabBarItem!=bar.items[i])return NO;
    UIView *home=nil,*mine=nil;
    for(UIView *v in bar.subviews){
        if(!mcd_item_class(NSStringFromClass(v.class).UTF8String)||!MCDLive(v,w)||v.userInteractionEnabled)continue;
        MCDTabKind kind=MCDItemLabel(v,w);
        if(kind==MCD_HOME){if(home)return NO;home=v;}
        if(kind==MCD_MINE){if(mine)return NO;mine=v;}
    }
    if(!home||!mine)return NO;
    CGRect b=MCDRect(bar,w),h=MCDRect(home,w),m=MCDRect(mine,w);
    if(!mcd_mine_position(CGRectGetMidX(h)-CGRectGetMinX(b),CGRectGetMidX(m)-CGRectGetMinX(b),CGRectGetWidth(b)))return NO;
    UIView *hits[2]={nil,nil};CGRect frames[]={h,m};
    for(int i=0;i<2;i++){
        CGRect f=frames[i];UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f)) withEvent:nil];
        while(hit&&hit.superview!=bar&&hit!=bar)hit=hit.superview;
        if(!hit||hit.superview!=bar||![NSStringFromClass(hit.class) isEqualToString:@"UITabBarButton"]||
           ![hit isKindOfClass:UIControl.class]||![(UIControl *)hit isEnabled]||!hit.userInteractionEnabled)return NO;
        hits[i]=hit;
    }
    return hits[0]!=hits[1];
}
static BOOL MCDApplyStandalone(UIWindow *w,UIViewController *top) {
    if(!MCDStandaloneEnabled||MCDStandaloneFailed||MCDStandaloneApplying){return NO;}
    if(@available(iOS 26.0,*)){
        if(MCDStandalonePanel){
            if(!MCDStandaloneContext(w,top)){MCDRestoreStandalone();MCDStandaloneFinding=@"容器或原生映射变化，等待重新匹配";return NO;}
            if(!UIEdgeInsetsEqualToEdgeInsets(MCDStandaloneOwner.additionalSafeAreaInsets,MCDStandaloneAppliedInsets)){
                MCDRestoreStandalone();MCDStandaloneFailed=YES;MCDStandaloneFinding=@"安全区被应用变更，回退原底栏";return NO;
            }
            MCDStandaloneLayout(w,MCDStandaloneOwner);MCDStandaloneSelection(MCDStandaloneOwner);
            return YES;
        }
        if(MCDStandaloneOwnsHidden)return NO;
        UITabBarController *tabs=MCDEntryContext(w,top);
        if(!tabs||tabs.isTabBarHidden)return NO;
        MCDRestoreTabs();MCDRestoreGlass();
        if(!MCDStandaloneInitial(w,top,tabs)){MCDStandaloneFinding=@"等待原生首页和我的映射";return NO;}
        CGRect f=MCDStandaloneFrame(w,tabs.view);if(CGRectIsEmpty(f))return NO;
        MCDStandaloneOwner=tabs;MCDStandaloneControllers=[tabs.viewControllers copy];MCDStandaloneItems=[tabs.tabBar.items copy];
        MCDStandaloneOriginalInsets=tabs.additionalSafeAreaInsets;MCDStandaloneOwnsHidden=YES;
        [tabs setTabBarHidden:YES animated:NO];[tabs.view layoutIfNeeded];
        CGRect safe=[w convertRect:w.safeAreaLayoutGuide.layoutFrame toView:tabs.view];
        // Confirm the original bar is gone and UIKit released its reserved
        // layout area, not merely painted a second control over a white strip.
        if(!MCDStandaloneNativeGone(tabs,w)||CGRectGetMaxY(tabs.contentLayoutGuide.layoutFrame)<CGRectGetMaxY(safe)-4||
           !MCDStandaloneModel(tabs)){
            MCDRestoreStandalone();MCDStandaloneFailed=YES;MCDStandaloneFinding=@"系统未释放原底栏空间，已回退";return NO;
        }
        // Reserve only the new floating bar's space for tappable/scrollable
        // content; use the window safe area independently for its frame.
        MCDStandaloneAppliedInsets=MCDStandaloneOriginalInsets;
        MCDStandaloneAppliedInsets.bottom+=CGRectGetHeight(f)+14;
        tabs.additionalSafeAreaInsets=MCDStandaloneAppliedInsets;MCDStandaloneOwnsInsets=YES;
        UIGlassEffect *effect=[UIGlassEffect effectWithStyle:UIGlassEffectStyleRegular];
        effect.interactive=YES;
        MCDStandalonePanel=[[UIVisualEffectView alloc] initWithEffect:effect];
        MCDStandalonePanel.cornerConfiguration=[UICornerConfiguration capsuleConfiguration];
        MCDStandaloneHome=[UIButton buttonWithType:UIButtonTypeSystem];MCDStandaloneMine=[UIButton buttonWithType:UIButtonTypeSystem];
        MCDStandaloneHome.accessibilityLabel=@"首页";MCDStandaloneMine.accessibilityLabel=@"我的";
        MCDStandaloneMine.accessibilityHint=@"长按打开插件设置";
        if(!MCDStandaloneActions)MCDStandaloneActions=[MCDStandaloneTarget new];
        for(UIButton *button in @[MCDStandaloneHome,MCDStandaloneMine]){
            [button addTarget:MCDStandaloneActions action:@selector(select:) forControlEvents:UIControlEventTouchUpInside];
            [MCDStandalonePanel.contentView addSubview:button];
        }
        [tabs.view addSubview:MCDStandalonePanel];MCDStandaloneLayout(w,tabs);MCDStandaloneSelection(tabs);
        [tabs.view layoutIfNeeded];
        if(!MCDStandaloneContext(w,top)){
            MCDRestoreStandalone();MCDStandaloneFailed=YES;MCDStandaloneFinding=@"独立按钮命中验证失败，已回退";return NO;
        }
        MCDStandaloneFinding=@"已替换原底栏 · 原生导航待真机验证";return YES;
    }
    MCDStandaloneFinding=@"系统不支持原生玻璃";return NO;
}
