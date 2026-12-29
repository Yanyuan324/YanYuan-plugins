// V17 draft: opt-in, single independent Liquid Glass bar.
// Display all verified original tabs, or only Home/Mine when simplification is requested.
// Never replace the controller, data source, delegate, or original items.
static __weak UITabBarController *MCDStandaloneOwner;
static NSArray<UIViewController *> *MCDStandaloneControllers;
static NSArray<UITabBarItem *> *MCDStandaloneItems;
static UIVisualEffectView *MCDStandalonePanel;
static UIButton *MCDStandaloneHome,*MCDStandaloneMine;
static NSArray<UIButton *> *MCDStandaloneButtons;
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
    if((n!=4&&n!=5)||tabs.tabBar.items.count!=n||
       ![tabs.viewControllers isEqualToArray:MCDStandaloneControllers]||
       ![tabs.tabBar.items isEqualToArray:MCDStandaloneItems])return NO;
    for(NSUInteger i=0;i<n;i++)if(tabs.viewControllers[i].tabBarItem!=tabs.tabBar.items[i])return NO;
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
    if(tabs!=MCDStandaloneOwner||!MCDStandaloneModel(tabs)||!MCDStandaloneRootSelected(tabs,top)||
       MCDStandalonePanel.superview!=tabs.viewIfLoaded||!MCDLive(MCDStandalonePanel,w)||
       !MCDStandaloneNativeGone(tabs,w)||!MCDStandaloneOwnsHidden||
       MCDStandaloneButtons.count!=(MCDStandaloneTwoMode?2:tabs.viewControllers.count))return NO;
    for(UIButton *button in MCDStandaloneButtons)if(!MCDStandaloneHit(w,button))return NO;
    return YES;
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
    [MCDStandalonePanel removeFromSuperview];MCDStandalonePanel=nil;MCDStandaloneHome=nil;MCDStandaloneMine=nil;MCDStandaloneButtons=nil;MCDStandaloneIndexes=nil;MCDStandaloneTitles=nil;
    if(tabs&&MCDStandaloneOwnsInsets){
        UIEdgeInsets current=tabs.additionalSafeAreaInsets;
        // Only the bottom edge was ours. Preserve an unrelated top/side
        // mutation by the application while restoring our owned bottom inset.
        if(fabs(current.bottom-MCDStandaloneAppliedInsets.bottom)<0.5){
            current.bottom=MCDStandaloneOriginalInsets.bottom;tabs.additionalSafeAreaInsets=current;
        }
    }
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
    if(CGRectIsEmpty(f)||!MCDStandaloneButtons.count)return;
    MCDStandalonePanel.frame=f;
    CGFloat width=CGRectGetWidth(f)/MCDStandaloneButtons.count,height=CGRectGetHeight(f);
    for(NSUInteger i=0;i<MCDStandaloneButtons.count;i++){
        UIButton *button=MCDStandaloneButtons[i];
        button.frame=CGRectMake(i*width+3,4,width-6,height-8);
        button.layer.cornerRadius=(height-8)/2;
    }
}
static NSString *MCDStandaloneSymbol(MCDTabKind kind,BOOL selected){
    switch(kind){
        case MCD_HOME:return selected?@"house.fill":@"house";
        case MCD_MINE:return selected?@"person.crop.circle.fill":@"person.crop.circle";
        case MCD_DRAW:return selected?@"ticket.fill":@"ticket";
        case MCD_GOLD:return selected?@"creditcard.fill":@"creditcard";
        case MCD_MALL:return selected?@"bag.fill":@"bag";
        default:return @"circle";
    }
}
static void MCDStandaloneButtonStyle(UIButton *button,NSString *title,BOOL selected) {
    UIButtonConfiguration *cfg=[UIButtonConfiguration plainButtonConfiguration];
    cfg.attributedTitle=[[NSAttributedString alloc] initWithString:title attributes:@{NSFontAttributeName:[UIFont systemFontOfSize:MCDStandaloneTwoMode?13:11 weight:UIFontWeightSemibold]}];
    cfg.image=[UIImage systemImageNamed:MCDStandaloneSymbol(MCDKind(title),selected) withConfiguration:[UIImageSymbolConfiguration configurationWithPointSize:MCDStandaloneTwoMode?22:20 weight:UIImageSymbolWeightSemibold]];
    cfg.imagePlacement=NSDirectionalRectEdgeTop;cfg.imagePadding=3;
    cfg.baseForegroundColor=selected?[UIColor colorWithRed:0.70 green:0.42 blue:0.04 alpha:1]:UIColor.labelColor;
    cfg.contentInsets=NSDirectionalEdgeInsetsMake(2,2,2,2);
    button.configuration=cfg;button.selected=selected;
    button.backgroundColor=selected?[UIColor colorWithRed:1 green:0.72 blue:0.12 alpha:0.18]:UIColor.clearColor;
    button.accessibilityTraits=UIAccessibilityTraitButton|(selected?UIAccessibilityTraitSelected:0);
}
static void MCDStandaloneSelection(UITabBarController *tabs) {
    for(NSUInteger i=0;i<MCDStandaloneButtons.count;i++){
        UIButton *button=MCDStandaloneButtons[i];
        BOOL selected=tabs.selectedIndex==MCDStandaloneIndexes[i].unsignedIntegerValue;
        if(!button.configuration||button.selected!=selected)MCDStandaloneButtonStyle(button,MCDStandaloneTitles[i],selected);
    }
}
@interface MCDStandaloneTarget : NSObject
- (void)select:(UIButton *)button;
@end
@implementation MCDStandaloneTarget
- (void)select:(UIButton *)button {
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(MCDStandaloneApplying||!MCDStandaloneContext(w,top)||![MCDStandaloneButtons containsObject:button])return;
    UITabBarController *tabs=MCDStandaloneOwner;NSUInteger desired=(NSUInteger)button.tag;
    if(![MCDStandaloneIndexes containsObject:@(desired)]||!mcd_standalone_allowed(tabs.viewControllers.count,desired,MCDStandaloneTwoMode))return;
    UIViewController *target=MCDStandaloneControllers[desired],*before=tabs.selectedViewController;
    if(before==target||!target.tabBarItem.enabled||!MCDStandaloneDelegateSupported(tabs))return;
    id<UITabBarControllerDelegate> delegate=tabs.delegate;
    MCDStandaloneApplying=YES;
    BOOL allowed=![delegate respondsToSelector:@selector(tabBarController:shouldSelectViewController:)]||
        [delegate tabBarController:tabs shouldSelectViewController:target];
    // A delegate may reject, redirect or present a modal: do not override it.
    if(allowed&&target.tabBarItem.enabled&&MCDDiagnosticPresenter(w)==top&&MCDStandaloneContext(w,top)&&tabs.delegate==delegate&&tabs.selectedViewController==before){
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
static BOOL MCDApplyStandalone(UIWindow *w,UIViewController *top) {
    if(!MCDStandaloneEnabled||MCDStandaloneFailed||MCDStandaloneApplying){return NO;}
    if(@available(iOS 26.0,*)){
        if(MCDStandalonePanel){
            if(!MCDStandaloneContext(w,top)){MCDRestoreStandalone();MCDStandaloneFinding=@"容器或原生映射变化，等待重新匹配";return NO;}
            if(fabs(MCDStandaloneOwner.additionalSafeAreaInsets.bottom-MCDStandaloneAppliedInsets.bottom)>=0.5){
                MCDRestoreStandalone();MCDStandaloneFailed=YES;MCDStandaloneFinding=@"安全区被应用变更，回退原底栏";return NO;
            }
            MCDStandaloneLayout(w,MCDStandaloneOwner);MCDStandaloneSelection(MCDStandaloneOwner);
            return YES;
        }
        if(MCDStandaloneOwnsHidden)return NO;
        UITabBarController *tabs=MCDEntryContext(w,top);
        if(!tabs||tabs.isTabBarHidden)return NO;
        if(!MCDStandaloneShownEnabled(tabs)||!MCDStandaloneDelegateSupported(tabs)){
            MCDStandaloneFinding=@"原生入口未启用或选择代理不兼容，保留原底栏";return NO;
        }
        MCDRestoreTabs();MCDRestoreGlass();
        NSArray<NSString *> *titles=MCDStandaloneInitial(w,top,tabs);
        if(!titles){MCDStandaloneFinding=@"等待原生底栏标签和命中映射";return NO;}
        CGRect f=MCDStandaloneFrame(w,tabs.view);if(CGRectIsEmpty(f))return NO;
        MCDStandaloneOwner=tabs;MCDStandaloneControllers=[tabs.viewControllers copy];MCDStandaloneItems=[tabs.tabBar.items copy];
        MCDStandaloneTwoMode=MCDTwoTabEnabled;MCDStandaloneTitles=[titles copy];
        NSMutableArray *indexes=[NSMutableArray array];
        for(NSUInteger i=0;i<tabs.viewControllers.count;i++)if(mcd_standalone_allowed(tabs.viewControllers.count,i,MCDStandaloneTwoMode))[indexes addObject:@(i)];
        MCDStandaloneIndexes=[indexes copy];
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
        if(!MCDStandaloneActions)MCDStandaloneActions=[MCDStandaloneTarget new];
        NSMutableArray *buttons=[NSMutableArray array];
        for(NSUInteger slot=0;slot<MCDStandaloneIndexes.count;slot++){
            UIButton *button=[UIButton buttonWithType:UIButtonTypeSystem];
            button.tag=MCDStandaloneIndexes[slot].integerValue;button.accessibilityLabel=MCDStandaloneTitles[slot];
            [button addTarget:MCDStandaloneActions action:@selector(select:) forControlEvents:UIControlEventTouchUpInside];
            [MCDStandalonePanel.contentView addSubview:button];[buttons addObject:button];
        }
        MCDStandaloneButtons=[buttons copy];MCDStandaloneHome=buttons.firstObject;MCDStandaloneMine=buttons.lastObject;
        MCDStandaloneMine.accessibilityHint=@"长按打开插件设置";
        [tabs.view addSubview:MCDStandalonePanel];MCDStandaloneLayout(w,tabs);MCDStandaloneSelection(tabs);
        [tabs.view layoutIfNeeded];
        if(!MCDStandaloneContext(w,top)){
            MCDRestoreStandalone();MCDStandaloneFailed=YES;MCDStandaloneFinding=@"独立按钮命中验证失败，已回退";return NO;
        }
        MCDStandaloneFinding=[NSString stringWithFormat:@"已替换原底栏 · %lu项原生导航待真机验证",(unsigned long)MCDStandaloneButtons.count];return YES;
    }
    MCDStandaloneFinding=@"系统不支持原生玻璃";return NO;
}
