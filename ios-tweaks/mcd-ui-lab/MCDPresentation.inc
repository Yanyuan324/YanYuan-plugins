// V55: bounded presentation handoffs. These are NOT substitutes for
// matching, nor are they used on business pages. No image is saved/exported.
// A nil-event hit test is used by the plugin's existing native target proof;
// actual UIKit touch events are swallowed while a cover is present.
@interface MCDLab55Surface : UIView
@end
@implementation MCDLab55Surface
- (UIView *)hitTest:(CGPoint)p withEvent:(UIEvent *)event {
    if(!event||self.hidden||self.alpha<0.01||!self.userInteractionEnabled)return nil;
    return [self pointInside:p withEvent:event]?self:nil;
}
@end
// V64 launch handoff: one cover is composed with the first exact tab
// root, before that view can appear. Window notifications can only promote
// this same cover; they must never create another late white frame.
static MCDLab55Surface *MCDColdCover;
static CADisplayLink *MCDColdCoverLink;
static __weak UIView *MCDColdCoverHost;
static __weak UIWindow *MCDColdCoverWindow;
static __weak UIViewController *MCDColdCoverRoot;
static __weak UITabBarController *MCDColdCoverTabs;
static __weak UITabBarController *MCDColdInitialTabs;
static CFTimeInterval MCDColdCoverStart,MCDColdPrelaunchAt;
static BOOL MCDColdCoverConsumed,MCDColdInitialTabsSeen,MCDColdInitialHomeWillAppear;
static BOOL MCDColdInitialVisibleLayoutSeen;
static BOOL MCDColdPrelaunchOptIn;
static unsigned MCDColdCoverStable;
static NSInteger MCDColdLastMask=-1;
static void MCDColdCoverDrop(NSInteger reason){
    if(!MCDColdCover)return;
    MCDLogRecord(@"cold_cover_end",MCDColdCoverRoot,reason,(NSInteger)llround((CACurrentMediaTime()-MCDColdCoverStart)*1000),MCDColdLastMask,NO);
    [MCDColdCoverLink invalidate];MCDColdCoverLink=nil;
    [MCDColdCover removeFromSuperview];MCDColdCover=nil;MCDColdCoverHost=nil;MCDColdCoverWindow=nil;
    MCDColdCoverRoot=nil;MCDColdCoverTabs=nil;MCDColdCoverConsumed=YES;
}
@interface MCDLab64LaunchSurface : MCDLab55Surface
@end
@implementation MCDLab64LaunchSurface
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    // A real user touch can fail open immediately. Do not replay that
    // touch onto a hidden original ordering/navigation control.
    if(self==MCDColdCover&&touches.count&&event)MCDColdCoverDrop(5);
}
@end
static BOOL MCDColdCoverEnabled(void){
    if(!MCDPreferencesLoaded)return MCDColdPrelaunchOptIn;
    return !MCDSkinCapturePending&&(MCDMarketingEnabled||MCDYellowEnabled||
        MCDShortcutsEnabled||MCDSkinEnabled||MCDClassicHeaderEnabled||
        MCDTwoTabEnabled||MCDStandaloneEnabled);
}
static BOOL MCDColdCoverEnvironmentSafe(void){
    return NSThread.isMainThread&&MCDColdCoverEnabled()&&!MCDArmed&&!MCDKeyboard&&!MCDMenuPending&&
        !MCDSettings.presentingViewController&&!MCDSettings.isBeingPresented&&!MCDSettings.isBeingDismissed&&
        !UIAccessibilityIsVoiceOverRunning()&&!UIAccessibilityIsSwitchControlRunning()&&
        UIApplication.sharedApplication.applicationState!=UIApplicationStateBackground;
}
static BOOL MCDColdExactTabModel(UITabBarController *tabs,UIViewController *home){
    if(!tabs||!home||tabs!=MCDColdInitialTabs||
       object_getClass(tabs)!=MCDExactAppClass(@"MCDTabBarController",UITabBarController.class)||
       object_getClass(home)!=MCDExactAppClass(@"MCDHomePageViewController",UIViewController.class)||
       tabs.selectedIndex!=0||tabs.presentedViewController||tabs.presentingViewController||
       home.presentedViewController||home.presentingViewController)return NO;
    NSArray<UIViewController *> *entries=tabs.viewControllers;
    if(entries.count!=4&&entries.count!=5)return NO;
    UIViewController *first=entries.firstObject,*mine=MCDEarlyFirstRoot(entries.lastObject);
    if(!mine||tabs.selectedViewController!=first||MCDEarlyFirstRoot(first)!=home||
       first.presentedViewController||first.presentingViewController||
       object_getClass(mine)!=MCDExactAppClass(@"MCDUserCenterViewController",UIViewController.class))return NO;
    if([first isKindOfClass:UINavigationController.class]&&
       ((UINavigationController *)first).topViewController!=home)return NO;
    UIViewController *parent=tabs.parentViewController;
    if(parent&&(![parent isKindOfClass:UINavigationController.class]||
       ((UINavigationController *)parent).topViewController!=tabs||
       parent.presentedViewController||parent.presentingViewController))return NO;
    return YES;
}
static BOOL MCDColdWindowMatches(UIWindow *w,UITabBarController *tabs,UIViewController *home){
    if(!w||w.windowLevel!=UIWindowLevelNormal||tabs.viewIfLoaded.window!=w||
       w.windowScene.activationState==UISceneActivationStateBackground||
       MCDTop(w.rootViewController)!=home)return NO;
    UIViewController *root=w.rootViewController;
    return root==tabs||([root isKindOfClass:UINavigationController.class]&&
        ((UINavigationController *)root).topViewController==tabs&&tabs.parentViewController==root);
}
static NSInteger MCDColdReadyMask(void){
    NSInteger missing=0;
    if(MCDMarketingEnabled&&(!MCDMarketingApplied||!MCDMarketingContent.hidden))missing|=1;
    if(MCDYellowEnabled&&(!MCDYellowApplied||!MCDYellowContent.hidden))missing|=2;
    if(MCDShortcutsEnabled&&(!MCDShortcutsApplied||!MCDShortcutsContent.hidden))missing|=4;
    if((MCDSkinEnabled&&(!MCDSkinPairLayer||!MCDSkinPairLayer.superlayer))||((MCDSkinEnabled||MCDClassicHeaderEnabled)&&!MCDSkinHeaderCoverValid()))missing|=8;
    if(MCDStandaloneEnabled&&(!MCDStandalonePanel||MCDStandalonePending||!MCDColdTabs||
       MCDStandalonePanel.superview!=MCDColdCoverTabs.viewIfLoaded||
       MCDStandalonePanel.hidden||MCDStandalonePanel.alpha<0.95||!MCDStandalonePanel.userInteractionEnabled||
       !MCDStandaloneNativeGone(MCDColdCoverTabs,MCDColdCoverWindow)))missing|=16;
    else if(MCDTwoTabEnabled&&!MCDStandaloneEnabled&&!MCDPreviewRow)missing|=16;
    return missing;
}
// Old call site remains useful: only move an already-composed cover onto
// the exact window in one main-thread, no-animation transaction.
static void MCDColdCoverConsider(UIWindow *w,UITabBarController *tabs,UIViewController *home){
    if(!MCDColdCover||MCDColdCoverConsumed||tabs!=MCDColdCoverTabs||home!=MCDColdCoverRoot||
       !MCDColdCoverEnvironmentSafe()||!MCDColdExactTabModel(tabs,home)||
       !MCDColdWindowMatches(w,tabs,home)||CACurrentMediaTime()-MCDColdCoverStart>=0.95)return;
    UIView *host=MCDColdCoverHost;
    if(MCDColdCover.superview!=host||(host!=tabs.viewIfLoaded&&host!=w))return;
    if(MCDColdCoverWindow&&MCDColdCoverWindow!=w)return;
    if(host==w){MCDColdCoverWindow=w;return;}
    [UIView performWithoutAnimation:^{
        MCDColdCover.frame=w.bounds;
        [w addSubview:MCDColdCover];
    }];
    MCDColdCoverHost=w;MCDColdCoverWindow=w;
    MCDLogRecord(@"cold_cover_promote",home,0,0,0,NO);
}
static void MCDColdCoverRaise(void){
    if(!MCDColdCover)return;
    UITabBarController *tabs=MCDColdCoverTabs;
    UIViewController *home=MCDColdCoverRoot;
    if(CACurrentMediaTime()-MCDColdCoverStart>=0.95){MCDColdCoverDrop(4);return;}
    if(!MCDColdCoverEnvironmentSafe()||!MCDColdExactTabModel(tabs,home)){
        MCDColdCoverDrop(2);return;
    }
    UIWindow *w=tabs.viewIfLoaded.window;
    if(MCDColdCoverWindow&&w!=MCDColdCoverWindow){MCDColdCoverDrop(2);return;}
    if(w){
        if(!MCDColdWindowMatches(w,tabs,home)){
            // No cover on an unknown/presented page.
            MCDColdCoverDrop(2);return;
        }
        MCDColdCoverConsider(w,tabs,home);
    }else if(MCDColdCoverWindow){
        MCDColdCoverDrop(2);return;
    }
    UIView *host=MCDColdCoverHost;
    if(!host||MCDColdCover.superview!=host||
       (host!=tabs.viewIfLoaded&&host!=MCDColdCoverWindow)){
        MCDColdCoverDrop(2);return;
    }
    if(host.subviews.lastObject!=MCDColdCover)[host bringSubviewToFront:MCDColdCover];
}
@interface MCDLab55ColdClock : NSObject
- (void)tick:(CADisplayLink *)link;
@end
@implementation MCDLab55ColdClock
- (void)tick:(CADisplayLink *)link {
    if(link!=MCDColdCoverLink)return;
    CFTimeInterval elapsed=CACurrentMediaTime()-MCDColdCoverStart;
    if(elapsed>=0.95){MCDColdCoverDrop(4);return;}
    MCDColdCoverRaise();
    if(!MCDColdCover||!MCDColdCoverWindow)return;
    UIViewController *home=MCDColdCoverRoot;
    NSInteger mask=MCDPreferencesLoaded?MCDColdReadyMask():31;
    if(mask!=MCDColdLastMask){
        MCDColdLastMask=mask;MCDLogRecord(@"cold_frame_mask",home,mask,0,0,NO);
    }
    if(elapsed>=0.12&&mask==0&&UIApplication.sharedApplication.applicationState==UIApplicationStateActive)
        ++MCDColdCoverStable;
    else MCDColdCoverStable=0;
    if(MCDColdCoverStable>=3){MCDColdCoverDrop(1);return;}
}
@end
static void MCDColdPrecompose(UITabBarController *tabs,UIViewController *home,BOOL firstWillAppear){
    if(MCDColdCover||MCDColdCoverConsumed||!MCDColdPrelaunchAt||
       CACurrentMediaTime()-MCDColdPrelaunchAt>1.20||
       !MCDColdCoverEnvironmentSafe()||!MCDColdExactTabModel(tabs,home))return;
    UIView *host=tabs.viewIfLoaded;UIWindow *w=host.window;
    // Only exact initial load (not yet onscreen), or that same exact
    // Home's first willAppear, BEFORE forwarding the original callback.
    // A missed handoff fails open; no later scene/window event may create it.
    if(!host||MCDColdInitialVisibleLayoutSeen||(w&&!w.hidden&&!firstWillAppear)||
       (w&&!MCDColdWindowMatches(w,tabs,home)))return;
    CGRect frame=host.bounds;
    if(!isfinite(frame.size.width)||!isfinite(frame.size.height)||
       frame.size.width<100||frame.size.height<100)return;
    MCDLab55Surface *cover=[[MCDLab64LaunchSurface alloc] initWithFrame:frame];
    cover.backgroundColor=UIColor.whiteColor;cover.opaque=YES;cover.accessibilityElementsHidden=YES;
    cover.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
    MCDColdCover=cover;MCDColdCoverHost=host;MCDColdCoverRoot=home;MCDColdCoverTabs=tabs;
    MCDColdCoverStart=CACurrentMediaTime();MCDColdCoverStable=0;MCDColdLastMask=-1;
    [UIView performWithoutAnimation:^{[host addSubview:cover];}];
    MCDColdCoverLink=[CADisplayLink displayLinkWithTarget:[MCDLab55ColdClock new] selector:@selector(tick:)];
    [MCDColdCoverLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    // Same 950ms budget even if the display link pauses in an inactive
    // scene. A timer from the old cover cannot drop anything else.
    __weak UIView *expected=cover;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,950*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        if(expected&&expected==MCDColdCover)MCDColdCoverDrop(4);
    });
    MCDLogRecord(@"cold_cover_begin",home,1,0,0,NO);
    if(w)MCDColdCoverConsider(w,tabs,home);
}
// Exact IPA classes own these methods. Do not mutate an inherited UIKit
// implementation even if a target build unexpectedly differs.
static Method MCDColdOwnLifecycle(Class cls,SEL sel,unsigned arguments){
    if(!cls)return NULL;
    unsigned count=0;Method *methods=class_copyMethodList(cls,&count);Method found=NULL;
    for(unsigned i=0;i<count;i++)if(method_getName(methods[i])==sel){found=methods[i];break;}
    free(methods);
    if(!found||method_getNumberOfArguments(found)!=arguments)return NULL;
    char ret[8]={0};method_getReturnType(found,ret,sizeof(ret));if(ret[0]!='v')return NULL;
    if(arguments==3){
        char arg[8]={0};method_getArgumentType(found,2,arg,sizeof(arg));
        if(arg[0]!='B'&&arg[0]!='c')return NULL;
    }
    return found;
}
static void MCDColdArmPrelaunch(NSDictionary *prefs){
    // Constructor is already exact-bundle/version/build checked. Read
    // flags only; no view loading, layout, image decode or UI allocation
    // until the native first lifecycle invokes the scoped hooks.
    if(!NSThread.isMainThread||MCDColdPrelaunchAt)return;
    MCDColdPrelaunchOptIn=!MCDPreferenceFlag(prefs,@"skinPending")&&
        (MCDPreferenceFlag(prefs,@"homeMarketing")||MCDPreferenceFlag(prefs,@"homeYellow")||
         MCDPreferenceFlag(prefs,@"homeShortcuts")||MCDPreferenceFlag(prefs,@"skin")||
         MCDPreferenceFlag(prefs,@"classicHeader")||MCDPreferenceFlag(prefs,@"tabsHide")||
         MCDPreferenceFlag(prefs,@"standaloneGlass"));
    if(!MCDColdPrelaunchOptIn)return;
    Class tabClass=MCDExactAppClass(@"MCDTabBarController",UITabBarController.class);
    Class homeClass=MCDExactAppClass(@"MCDHomePageViewController",UIViewController.class);
    SEL loadSel=@selector(viewDidLoad),layoutSel=@selector(viewDidLayoutSubviews),appearSel=@selector(viewWillAppear:);
    Method load=MCDColdOwnLifecycle(tabClass,loadSel,2);
    Method layout=MCDColdOwnLifecycle(tabClass,layoutSel,2);
    Method appear=MCDColdOwnLifecycle(homeClass,appearSel,3);
    if(!load||!layout||!appear)return;
    void(*originalLoad)(id,SEL)=(void(*)(id,SEL))method_getImplementation(load);
    void(*originalLayout)(id,SEL)=(void(*)(id,SEL))method_getImplementation(layout);
    void(*originalAppear)(id,SEL,BOOL)=(void(*)(id,SEL,BOOL))method_getImplementation(appear);
    if(!originalLoad||!originalLayout||!originalAppear)return;
    IMP loadHook=imp_implementationWithBlock(^(UITabBarController *tabs){
        if(object_getClass(tabs)==tabClass&&NSThread.isMainThread&&!MCDColdInitialTabsSeen&&
           CACurrentMediaTime()-MCDColdPrelaunchAt<=1.20&&
           tabs.viewIfLoaded&&(!tabs.viewIfLoaded.window||tabs.viewIfLoaded.window.hidden)){
            MCDColdInitialTabsSeen=YES;MCDColdInitialTabs=tabs;
        }
        originalLoad(tabs,loadSel);
        if(tabs==MCDColdInitialTabs&&NSThread.isMainThread){
            MCDColdPrecompose(tabs,MCDEarlyFirstRoot(tabs.viewControllers.firstObject),NO);
            MCDColdCoverRaise();
        }
    });
    IMP layoutHook=imp_implementationWithBlock(^(UITabBarController *tabs){
        // Once an uncovered visible layout has begun, do not create a
        // fresh cover in a later appearance/layout. Missing the first
        // handoff is safer than flashing native -> white -> simplified.
        if(tabs==MCDColdInitialTabs&&NSThread.isMainThread){
            UIWindow *w=tabs.viewIfLoaded.window;
            if(w&&!w.hidden)MCDColdInitialVisibleLayoutSeen=YES;
        }
        originalLayout(tabs,layoutSel);
        if(tabs==MCDColdCoverTabs&&NSThread.isMainThread)MCDColdCoverRaise();
    });
    IMP appearHook=imp_implementationWithBlock(^(UIViewController *home,BOOL animated){
        UITabBarController *tabs=nil;
        if(object_getClass(home)==homeClass&&NSThread.isMainThread){
            tabs=home.tabBarController;
            if(tabs&&tabs==MCDColdInitialTabs&&!MCDColdInitialHomeWillAppear){
                MCDColdInitialHomeWillAppear=YES;
                MCDColdPrecompose(tabs,home,YES);
            }
        }
        originalAppear(home,appearSel,animated);
        if(tabs&&tabs==MCDColdCoverTabs)MCDColdCoverRaise();
    });
    if(!loadHook||!layoutHook||!appearHook){
        if(loadHook)imp_removeBlock(loadHook);
        if(layoutHook)imp_removeBlock(layoutHook);
        if(appearHook)imp_removeBlock(appearHook);
        return;
    }
    MCDColdPrelaunchAt=CACurrentMediaTime();
    method_setImplementation(load,loadHook);
    method_setImplementation(layout,layoutHook);
    method_setImplementation(appear,appearHook);
}
// Mine table handoff. Cache only an in-memory snapshot of the *already
// stabilized same table* so reloads can retain the previous visual. First
// entry has a neutral table-only placeholder, never a whole-window cover.
static MCDLab55Surface *MCDMineShield;
static CADisplayLink *MCDMineShieldLink;
static __weak UITableView *MCDMineShieldTable,*MCDMineSnapshotTable;
static UIView *MCDMineSnapshot;
static __weak UITableView *MCDMineVerifiedTable;
static CGRect MCDMineVerifiedBounds,MCDMineVerifiedBody;
static BOOL MCDMineVerifiedHidesCoupon;
static CFTimeInterval MCDMineShieldStart,MCDMineBudgetStart;
static unsigned MCDMineShieldStable,MCDMineBudgetUsed;
static BOOL MCDMineVisitShielded;
static NSInteger MCDMineLastMask=-1;
// V56: the native yellow profile header is transparent over a separate
// background image. A whole-table opaque shield therefore paints it gray,
// even with a snapshot. Keep every shield/snapshot below the verified native
// profile row and the observed curved-header band. Never guess on other rows.
static CGRect MCDMineBodyRect(UITableView *table,UITableViewCell **profileOut){
    if(profileOut)*profileOut=nil;
    if(!table||table.bounds.size.width<=0)return CGRectZero;
    CGRect bounds=table.bounds;
    CGFloat scale=CGRectGetWidth(bounds)/440.0;
    if(!isfinite(scale)||scale<0.55||scale>1.5)return CGRectZero;
    UITableViewCell *profile=nil;
    // Do not query the data source or ask for offscreen cells.
    for(UITableViewCell *cell in table.visibleCells){
        NSIndexPath *path=[table indexPathForCell:cell];
        if(!path||path.section!=0||path.row!=0)continue;
        CGRect rect=[cell convertRect:cell.bounds toView:table];
        if(fabs(rect.size.width-440*scale)>8*scale||
           fabs(rect.size.height-127*scale)>12*scale||
           CGRectGetMinY(rect)>CGRectGetMinY(bounds)+20*scale||
           CGRectGetMaxY(rect)<=CGRectGetMinY(bounds))continue;
        if(profile)return CGRectZero;
        profile=cell;
    }
    if(!profile)return CGRectZero;
    CGRect header=[profile convertRect:profile.bounds toView:table];
    CGFloat cut=MAX(CGRectGetMinY(bounds),CGRectGetMaxY(header)+32*scale);
    // When the coupon switch is OFF, the transparent yellow coupon row
    // is part of the native header too. Never paint over it with the
    // opaque body shield; if the exact live row is not proven, skip.
    if(![MCDMyEnabled containsIndex:17]){
        UITableViewCell *coupon=nil;
        for(UITableViewCell *cell in table.visibleCells){
            if(cell==profile||!MCDMyCouponShape(table.window,cell))continue;
            if(coupon)return CGRectZero;
            coupon=cell;
        }
        if(!coupon)return CGRectZero;
        CGRect couponRect=[coupon convertRect:coupon.bounds toView:table];
        double couponCut=mcd_mine_visible_coupon_cut(CGRectGetMaxY(header),CGRectGetMinY(couponRect),CGRectGetMaxY(couponRect),scale);
        if(!isfinite(couponCut))return CGRectZero;
        cut=MAX(cut,couponCut);
    }
    if(cut>=CGRectGetMaxY(bounds)-50)return CGRectZero;
    if(profileOut)*profileOut=profile;
    return CGRectMake(CGRectGetMinX(bounds),cut,CGRectGetWidth(bounds),CGRectGetMaxY(bounds)-cut);
}
static NSInteger MCDMineReadyMask(UITableView *table){
    NSInteger mask=0;NSUInteger wanted=0;
    for(NSUInteger k=5;k<=17;k++)if([MCDMyEnabled containsIndex:k])++wanted;
    if(wanted&&(!MCDMyDelegate||MCDMyDelegate.table!=table||MCDMyDelegate.invalid||
       ![MCDMyDelegate validIdentity:table]||MCDMyDelegate.hiddenPaths.count<wanted))mask|=1;
    if(WideWanted()&&(!WideCell||WideCards.count!=3||MCDTableForCell(WideCell)!=table||
        !WideCards[1].hidden||!WideCards[2].hidden))mask|=2;
    for(NSUInteger k=0;k<5;k++)if([MCDMyEnabled containsIndex:k]){
        BOOL hidden=NO;
        for(UIView *v in MCDMyHidden.keyEnumerator.allObjects){
            if([[MCDMyHidden objectForKey:v] unsignedIntegerValue]==k&&v.hidden&&
               MCDInside(v,table)&&MCDVisualStillOwned(v)){hidden=YES;break;}
        }
        if(!hidden)mask|=4;
    }
    return mask;
}
static void MCDMineShieldDrop(NSInteger reason){
    if(reason==2){MCDMineVisitShielded=NO;MCDMineBudgetStart=0;MCDMineBudgetUsed=0;}
    if(!MCDMineShield)return;
    MCDLogRecord(@"mine_cover_end",MCDMineShieldTable,reason,(NSInteger)llround((CACurrentMediaTime()-MCDMineShieldStart)*1000),MCDMineLastMask,NO);
    [MCDMineShieldLink invalidate];MCDMineShieldLink=nil;
    [MCDMineShield removeFromSuperview];MCDMineShield=nil;MCDMineShieldTable=nil;
}
static void MCDMineShieldResetState(void){
    MCDMineShieldDrop(3);MCDMineVisitShielded=NO;
    MCDMineSnapshot=nil;MCDMineSnapshotTable=nil;MCDMineVerifiedTable=nil;MCDMineVerifiedBounds=CGRectZero;MCDMineVerifiedBody=CGRectZero;MCDMineVerifiedHidesCoupon=NO;
}
static void MCDMineShieldReset(void){
    MCDBadgeReturnReset();
    MCDMineShieldResetState();
}
@interface MCDLab55MineClock : NSObject
- (void)tick:(CADisplayLink *)link;
@end
@implementation MCDLab55MineClock
- (void)tick:(CADisplayLink *)link {
    if(link!=MCDMineShieldLink)return;
    if(![MCDMyEnabled containsIndex:17]){MCDMineShieldDrop(5);return;}
    UITableView *table=MCDMineShieldTable;
    if(!table||!MCDMineVisualContext(table.window,table)||table.superview!=MCDMineShield.superview){
        MCDMineShieldDrop(2);return;
    }
    UITableViewCell *profile=nil;
    CGRect body=MCDMineBodyRect(table,&profile);
    if(CGRectIsEmpty(body)){MCDLogRecord(@"mine_body_cover_skip",table,2,0,0,YES);MCDMineShieldDrop(5);return;}
    CGRect frame=[table convertRect:body toView:table.superview];
    if(!CGRectEqualToRect(frame,MCDMineShield.frame)){
        // Do not resize a snapshot across a live coupon/header geometry
        // change; it is safer to remove the optional shield altogether.
        if(![MCDMyEnabled containsIndex:17]){MCDMineShieldDrop(5);return;}
        MCDMineShield.frame=frame;
    }
    NSInteger mask=MCDMineReadyMask(table);
    if(mask!=MCDMineLastMask){MCDMineLastMask=mask;MCDLogRecord(@"mine_frame_mask",table,mask,0,0,NO);}
    MCDMineShieldStable=mask==0?MCDMineShieldStable+1:0;
    if(MCDMineShieldStable>=3){
        // The native UI has had multiple rendering transactions to settle.
        // Snapshot only the verified body, never the yellow profile header.
        MCDMineVerifiedTable=table;MCDMineVerifiedBounds=table.bounds;MCDMineVerifiedBody=body;
        MCDMineVerifiedHidesCoupon=[MCDMyEnabled containsIndex:17];
        UIView *snap=MCDNativeBadgeCanSnapshotBody()?[table resizableSnapshotViewFromRect:body afterScreenUpdates:NO withCapInsets:UIEdgeInsetsZero]:nil;
        MCDMineSnapshot=nil;MCDMineSnapshotTable=nil;
        if(snap){snap.userInteractionEnabled=NO;MCDMineSnapshot=snap;MCDMineSnapshotTable=table;}
        MCDMineShieldDrop(1);return;
    }
    if(CACurrentMediaTime()-MCDMineShieldStart>=0.27)MCDMineShieldDrop(4);
}
@end
static void MCDMineShieldBegin(UITableView *table,BOOL reload){
    BOOL hidesCoupon=[MCDMyEnabled containsIndex:17];
    // V64 real-device recording: with native coupons visible a gray
    // body-only shield could obscure the already-rendered cards for up
    // to 270ms after a tab switch. Do not install any optional opaque
    // body cover in the visible-coupon mode, even on a non-reload visit.
    if(!hidesCoupon){
        if(MCDMineShieldTable==table)MCDMineShieldDrop(5);
        if(MCDMineSnapshotTable==table){MCDMineSnapshot=nil;MCDMineSnapshotTable=nil;}
        if(MCDMineVerifiedTable==table){MCDMineVerifiedTable=nil;MCDMineVerifiedBounds=CGRectZero;MCDMineVerifiedBody=CGRectZero;}
        return;
    }
    if(!MCDNativeBadgeCanSnapshotBody()){
        MCDMineSnapshot=nil;MCDMineSnapshotTable=nil;
        if(MCDMineShieldTable==table)MCDMineShieldDrop(2);
        return;
    }
    if(MCDBadgeReturnSuppressNeutral(table))return;
    if(MCDMineShield||(!reload&&MCDMineVisitShielded)||!table||!table.superview||!MCDMyEnabled.count||
       !MCDMineVisualContext(table.window,table)||UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning())return;
    CFTimeInterval now=CACurrentMediaTime();
    if(now-MCDMineBudgetStart>2.0){MCDMineBudgetStart=now;MCDMineBudgetUsed=0;}
    if(MCDMineBudgetUsed>=3)return;
    UITableViewCell *profile=nil;
    // Native reload hooks can run inside a UIKit update. Do not query row
    // paths or visible cells there; reuse only a previously verified exact
    // viewport on the same table. The display link revalidates subsequently.
    CGRect body=reload?(MCDMineVerifiedTable==table&&CGRectEqualToRect(MCDMineVerifiedBounds,table.bounds)&&MCDMineVerifiedHidesCoupon==hidesCoupon?MCDMineVerifiedBody:CGRectZero):MCDMineBodyRect(table,&profile);
    if(CGRectIsEmpty(body)){MCDLogRecord(@"mine_body_cover_skip",table,reload?3:1,0,0,YES);return;}
    CGRect frame=[table convertRect:body toView:table.superview];
    if(CGRectGetWidth(frame)<50||CGRectGetHeight(frame)<50)return;
    MCDLogRecord(@"mine_body_clip",profile?:table,profile?(NSInteger)llround(CGRectGetHeight(profile.bounds)):0,(NSInteger)llround(CGRectGetMinY(body)-CGRectGetMinY(table.bounds)),(NSInteger)llround(CGRectGetHeight(body)),NO);
    BOOL exactSnapshot=MCDMineSnapshot&&MCDMineSnapshotTable==table&&MCDMineVerifiedHidesCoupon==hidesCoupon&&
       CGRectEqualToRect(MCDMineVerifiedBounds,table.bounds)&&CGRectEqualToRect(MCDMineVerifiedBody,body)&&
       CGSizeEqualToSize(MCDMineSnapshot.bounds.size,frame.size);
    if(MCDNativeBadgeSnapshotOnly(table)&&!exactSnapshot)return;
    MCDLab55Surface *cover=[[MCDLab55Surface alloc] initWithFrame:frame];
    cover.backgroundColor=UIColor.systemGroupedBackgroundColor;cover.opaque=YES;cover.accessibilityElementsHidden=YES;
    if(exactSnapshot){
        MCDMineSnapshot.frame=cover.bounds;MCDMineSnapshot.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
        [cover addSubview:MCDMineSnapshot];MCDMineSnapshot=nil;MCDMineSnapshotTable=nil;
    }
    MCDMineShield=cover;MCDMineShieldTable=table;MCDMineShieldStart=now;MCDMineShieldStable=0;MCDMineLastMask=-1;
    MCDMineVisitShielded=YES;++MCDMineBudgetUsed;
    [table.superview insertSubview:cover aboveSubview:table];
    MCDMineShieldLink=[CADisplayLink displayLinkWithTarget:[MCDLab55MineClock new] selector:@selector(tick:)];
    [MCDMineShieldLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    MCDLogRecord(@"mine_cover_begin",table,reload,cover.subviews.count!=0,MCDMineBudgetUsed,NO);
}

#include "MCDBadgeReturn.inc"

// Opt-in frame-state sampler: reads model/presentation layer flags only,
// never captures pixels, text, or a screenshot. No continuous display link
// when logging is off; one bounded window for each actual selected root.
static CADisplayLink *MCDFrameProbeLink;
static __weak UIViewController *MCDFrameProbeRoot;
static CFTimeInterval MCDFrameProbeStartTime;
static NSInteger MCDFrameLastA=-1,MCDFrameLastB=-1,MCDFrameLastC=-1;
static BOOL MCDFrameLayerExposed(UIView *v){
    if(!v)return YES;
    CALayer *layer=v.layer.presentationLayer?:v.layer;
    return !layer.hidden&&layer.opacity>0.05;
}
static void MCDFrameProbeStop(void){
    [MCDFrameProbeLink invalidate];MCDFrameProbeLink=nil;
}
@interface MCDLab55FrameProbe : NSObject
- (void)tick:(CADisplayLink *)link;
@end
@implementation MCDLab55FrameProbe
- (void)tick:(CADisplayLink *)link{
    if(link!=MCDFrameProbeLink)return;
    UIWindow *w=MCDActiveWindow();UIViewController *root=MCDFrameProbeRoot;
    if(!MCDLogRecording||!w||!root||MCDTop(w.rootViewController)!=root||
       CACurrentMediaTime()-MCDFrameProbeStartTime>1.5){MCDFrameProbeStop();return;}
    NSInteger model=0,presentation=0,state=0;
    if(root==MCDRetainedHomeRoot){
        if(MCDMarketingEnabled){if(!MCDMarketingContent.hidden)model|=1;if(MCDFrameLayerExposed(MCDMarketingContent))presentation|=1;}
        if(MCDYellowEnabled){if(!MCDYellowContent.hidden)model|=2;if(MCDFrameLayerExposed(MCDYellowContent))presentation|=2;}
        if(MCDShortcutsEnabled){if(!MCDShortcutsContent.hidden)model|=4;if(MCDFrameLayerExposed(MCDShortcutsContent))presentation|=4;}
        if(MCDSkinEnabled){if(!MCDSkinPairLayer.superlayer)state|=1;if(!MCDSkinHeaderCoverValid())state|=2;}
        if(MCDColdCover)state|=4;
    }else if(root==MCDRetainedMineRoot){
        UITableView *t=MCDMineScopedTable;
        model=t?MCDMineReadyMask(t):7;state=MCDMineShield?4:0;
        if(WideWanted()){
            if(WideCards.count!=3||MCDFrameLayerExposed(WideCards[1]))presentation|=1;
            if(WideCards.count!=3||MCDFrameLayerExposed(WideCards[2]))presentation|=2;
        }
        if(t){
            UITableViewCell *profile=nil;CGRect body=MCDMineBodyRect(t,&profile);
            if(profile){
                CGRect modelHeader=[profile convertRect:profile.bounds toView:t.superview];
                CGRect shieldFrame=MCDMineShield.superview==t.superview?MCDMineShield.frame:CGRectZero;
                BOOL overlap=!CGRectIsEmpty(shieldFrame)&&CGRectIntersectsRect(modelHeader,shieldFrame);
                MCDLogRecord(@"mine_header_state",profile,(NSInteger)llround(CGRectGetHeight(modelHeader)),(NSInteger)llround(CGRectGetMinY(body)-CGRectGetMinY(t.bounds)),overlap,YES);
            }
        }
    }else{MCDFrameProbeStop();return;}
    if(model!=MCDFrameLastA||presentation!=MCDFrameLastB||state!=MCDFrameLastC){
        MCDFrameLastA=model;MCDFrameLastB=presentation;MCDFrameLastC=state;
        MCDLogRecord(root==MCDRetainedHomeRoot?@"home_frame_state":@"mine_frame_state",root,model,presentation,state,NO);
    }
}
@end
static void MCDFrameProbeMaybeStart(UIViewController *root){
    if(!MCDLogRecording||!root||MCDFrameProbeRoot==root)return;
    if(root!=MCDRetainedHomeRoot&&root!=MCDRetainedMineRoot)return;
    MCDFrameProbeStop();MCDFrameProbeRoot=root;MCDFrameProbeStartTime=CACurrentMediaTime();
    MCDFrameLastA=MCDFrameLastB=MCDFrameLastC=-1;
    MCDFrameProbeLink=[CADisplayLink displayLinkWithTarget:[MCDLab55FrameProbe new] selector:@selector(tick:)];
    [MCDFrameProbeLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}
