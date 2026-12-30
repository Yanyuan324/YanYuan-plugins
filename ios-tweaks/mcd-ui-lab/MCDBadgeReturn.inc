// V65 direct native badge-wall return. A snapshot is optional and is never
// captured from a badge/detail screen, saved/exported, or used as new data.
// Without a recent exact proof and matching geometry, show native UI; never
// paint a neutral gray substitute on this route.
static __weak UIViewController *MCDBadgeReturnRoot,*MCDBadgeReturnChild,*MCDBadgeReturnAnchor;
static __weak UINavigationController *MCDBadgeReturnNav;
static __weak UITableView *MCDBadgeReturnTable;
static __weak UIWindow *MCDBadgeReturnWindow,*MCDBadgeProofWindow;
static __weak UIViewController *MCDBadgeNeutralRoot;
static __weak UIWindow *MCDBadgeNeutralWindow;
static CFTimeInterval MCDBadgeNeutralDeadline;
static __weak UIView *MCDBadgeReturnHost;
static UIView *MCDBadgeReturnSnapshot;
static CGRect MCDBadgeReturnBounds,MCDBadgeReturnBody,MCDBadgeReturnFrame;
static NSIndexSet *MCDBadgeReturnSettings;
static NSInteger MCDBadgeReturnStyle;
static CFTimeInterval MCDBadgeReturnCapturedAt,MCDBadgeReturnDeadline,MCDBadgeReturnCoverDeadline;
static MCDLab55Surface *MCDBadgeReturnCover;
static CADisplayLink *MCDBadgeReturnClock;
static unsigned MCDBadgeReturnStable;
static __weak UIViewController *MCDBadgeProofRoot;
static __weak UITableView *MCDBadgeProofTable;
static CGRect MCDBadgeProofBounds,MCDBadgeProofBody,MCDBadgeProofFrame;
static CFTimeInterval MCDBadgeProofAt;
static NSIndexSet *MCDBadgeProofSettings;
static NSInteger MCDBadgeProofStyle;

static void MCDBadgeReturnDropCover(void){
    [MCDBadgeReturnClock invalidate];MCDBadgeReturnClock=nil;
    [MCDBadgeReturnCover removeFromSuperview];MCDBadgeReturnCover=nil;
    MCDBadgeReturnSnapshot=nil;MCDBadgeReturnCapturedAt=0;MCDBadgeReturnStable=0;MCDBadgeReturnCoverDeadline=0;
}
static void MCDBadgeReturnClearProof(void){
    MCDBadgeProofRoot=nil;MCDBadgeProofTable=nil;MCDBadgeProofWindow=nil;MCDBadgeProofAt=0;MCDBadgeProofSettings=nil;
}
static void MCDBadgeReturnReset(void){
    MCDBadgeReturnDropCover();MCDBadgeReturnClearProof();
    MCDBadgeReturnRoot=nil;MCDBadgeReturnChild=nil;MCDBadgeReturnAnchor=nil;MCDBadgeReturnNav=nil;
    MCDBadgeReturnTable=nil;MCDBadgeReturnWindow=nil;MCDBadgeReturnHost=nil;MCDBadgeReturnSettings=nil;MCDBadgeReturnDeadline=0;
    MCDBadgeNeutralRoot=nil;MCDBadgeNeutralWindow=nil;MCDBadgeNeutralDeadline=0;
}
static BOOL MCDBadgeReturnRootSafe(UIWindow *w,UIViewController *root){
    UITabBarController *tabs=MCDRetainedTabRoots;
    return NSThread.isMainThread&&w&&w==MCDRetainedRootWindow&&w.isKeyWindow&&!w.hidden&&
        w.windowLevel==UIWindowLevelNormal&&w.windowScene.activationState==UISceneActivationStateForegroundActive&&
        UIApplication.sharedApplication.applicationState==UIApplicationStateActive&&root&&root==MCDRetainedMineRoot&&
        !MCDArmed&&!MCDKeyboard&&!MCDMenuPending&&!MCDSettings.presentingViewController&&
        !UIAccessibilityIsVoiceOverRunning()&&!UIAccessibilityIsSwitchControlRunning()&&
        !MCDSensitiveController(root)&&tabs&&MCDRetainedFullTabProof(tabs)&&
        tabs.selectedIndex==tabs.viewControllers.count-1&&tabs.selectedViewController==MCDRetainedMineContainer&&
        MCDFirstTabRoot(MCDRetainedMineContainer)==root;
}
// Independent no-gray deadline survives only the same verified Mine root
// during a native table rebind. Snapshot data never travels to a new table.
static CFTimeInterval MCDBadgeReturnNeutralDeadlineForRoot(UIViewController *root,UIWindow *w){
    return MCDBadgeNeutralRoot==root&&MCDBadgeNeutralWindow==w&&
        MCDBadgeReturnRootSafe(w,root)&&MCDBadgeNeutralDeadline>CACurrentMediaTime()?MCDBadgeNeutralDeadline:0;
}
static void MCDBadgeReturnRestoreNeutralDeadline(UIViewController *root,UIWindow *w,CFTimeInterval deadline){
    if(deadline<=CACurrentMediaTime()||!MCDBadgeReturnRootSafe(w,root))return;
    MCDBadgeNeutralRoot=root;MCDBadgeNeutralWindow=w;MCDBadgeNeutralDeadline=deadline;
    int64_t remaining=(int64_t)(MAX(0,deadline-CACurrentMediaTime())*NSEC_PER_SEC);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,remaining),dispatch_get_main_queue(),^{
        if(MCDBadgeNeutralDeadline==deadline){MCDBadgeNeutralRoot=nil;MCDBadgeNeutralWindow=nil;MCDBadgeNeutralDeadline=0;}
    });
}
static BOOL MCDBadgeReturnNativeChild(UIViewController *child){
    Class cls=MCDExactAppClass(@"MCDBadgeViewController",UIViewController.class);
    return cls&&child&&object_getClass(child)==cls;
}
static UIViewController *MCDBadgeReturnAnchorForNav(UIViewController *root,UINavigationController *nav){
    if(!nav)return nil;
    if(nav==MCDRetainedOuterNav&&MCDRetainedOuterEntry&&MCDControllerContainedBy(MCDRetainedTabRoots,MCDRetainedOuterEntry))
        return MCDRetainedOuterEntry;
    if(nav==MCDRetainedMineContainer&&root.navigationController==nav&&nav.viewControllers.firstObject==root)return root;
    return nil;
}
static BOOL MCDBadgeReturnDirectStack(UIViewController *root,UINavigationController *nav,UIViewController *child){
    UIViewController *anchor=MCDBadgeReturnAnchorForNav(root,nav);
    NSArray *stack=nav.viewControllers;
    NSUInteger i=anchor?[stack indexOfObjectIdenticalTo:anchor]:NSNotFound;
    return i!=NSNotFound&&i+2==stack.count&&stack.lastObject==child&&MCDBadgeReturnNativeChild(child)&&
        child.navigationController==nav&&!nav.presentedViewController&&!child.presentedViewController&&!root.presentedViewController;
}
static BOOL MCDBadgeReturnBackStack(UIViewController *root,UINavigationController *nav,UIViewController *anchor){
    return nav&&anchor&&anchor==MCDBadgeReturnAnchorForNav(root,nav)&&
        nav.viewControllers.lastObject==anchor&&!nav.presentedViewController&&!root.presentedViewController;
}
// No view loading or row/height queries while resolving route identity.
static UINavigationController *MCDBadgeReturnDepartureNav(UIViewController *root){
    UINavigationController *inner=root.navigationController,*outer=MCDRetainedOuterNav;
    for(id item in @[(id)inner?:NSNull.null,(id)outer?:NSNull.null]){
        if(item==NSNull.null)continue;
        UINavigationController *nav=item;UIViewController *child=nav.topViewController;
        if(MCDBadgeReturnDirectStack(root,nav,child))return nav;
    }
    return nil;
}
static BOOL MCDBadgeReturnTableSafe(UIViewController *root,UITableView *table,UIWindow *w){
    return MCDBadgeReturnRootSafe(w,root)&&table&&table==MCDMineScopedTable&&
        MCDMineNativeTablePointer(root,NULL)==table&&MCDMineScopedIdentity(table)&&
        root.viewIfLoaded.window==w&&table.window==w&&table.superview&&MCDInside(table,root.viewIfLoaded);
}
// This is the stronger readiness predicate for the badge route only. The
// generic hidden-coupon shield's existing mask and cold paths remain intact.
static BOOL MCDBadgeReturnReady(UIWindow *w,UIViewController *root,UITableView *table,BOOL hitProof){
    if(!MCDBadgeReturnTableSafe(root,table,w)||![MCDMyEnabled containsIndex:17]||
       MCDMineReadyMask(table)!=0||!WideWanted()||!WideCell||!WidePath||
       !WideSame(table,WideCell,WidePath)||MCDTableForCell(WideCell)!=table||
       (WideStyle!=0&&(!WideArt||!WideArt.superlayer||WideArtCard!=WideCards.firstObject||!WideArtComplete||WideNeedsPaint)))return NO;
    if(hitProof&&!WideHits(w))return NO;
    // Every enabled collapsed list kind needs its own valid mapped path,
    // not merely a sufficient total count including another kind.
    for(NSUInteger kind=5;kind<=17;kind++)if([MCDMyEnabled containsIndex:kind]){
        BOOL found=NO;
        for(NSIndexPath *p in MCDMyDelegate.hiddenPaths)
            if([MCDMyDelegate.mapping[p] isEqual:@(kind)]){found=YES;break;}
        if(!found)return NO;
    }
    // If a currently visible enabled row is still full-height, don't
    // claim a stable body on the stale mapping alone.
    for(UITableViewCell *cell in table.visibleCells){
        NSIndexPath *p=[table indexPathForCell:cell];NSNumber *kind=p?MCDMyDelegate.mapping[p]:nil;
        if(kind&&[MCDMyEnabled containsIndex:kind.unsignedIntegerValue]&&
           [MCDMyDelegate.hiddenPaths containsObject:p]&&CGRectGetHeight(cell.bounds)>2.0)return NO;
    }
    return YES;
}
static BOOL MCDBadgeReturnGeometry(UITableView *table,CGRect body,CGRect *frameOut){
    if(!table||!table.superview||CGRectIsEmpty(body)||!CGRectContainsRect(table.bounds,body))return NO;
    CGRect frame=[table convertRect:body toView:table.superview];
    CGFloat width=CGRectGetWidth(frame),height=CGRectGetHeight(frame);
    if(!isfinite(frame.origin.x)||!isfinite(frame.origin.y)||!isfinite(width)||!isfinite(height)||
       width<50||height<50||width>700||height>1300||
       fabs(width-CGRectGetWidth(body))>.5||fabs(height-CGRectGetHeight(body))>.5)return NO;
    if(frameOut)*frameOut=frame;return YES;
}
// Called after a completed normal Mine reconciliation outside UIKit layout.
static void MCDBadgeReturnNoteStable(UIWindow *w,UIViewController *root){
    UITableView *table=MCDMineScopedTable;
    if(MCDMineShield||MCDBadgeReturnCover||MCDTop(w.rootViewController)!=root||
       !MCDBadgeReturnReady(w,root,table,YES)||!MCDCanRelayout(table)){
        MCDBadgeReturnClearProof();return;
    }
    CGRect body=MCDMineBodyRect(table,NULL),frame=CGRectZero;
    if(!MCDBadgeReturnGeometry(table,body,&frame)){MCDBadgeReturnClearProof();return;}
    MCDBadgeProofRoot=root;MCDBadgeProofTable=table;MCDBadgeProofWindow=w;MCDBadgeProofBounds=table.bounds;
    MCDBadgeProofBody=body;MCDBadgeProofFrame=frame;MCDBadgeProofAt=CACurrentMediaTime();
    MCDBadgeProofSettings=[MCDMyEnabled copy];MCDBadgeProofStyle=WideStyle;
}
static void MCDBadgeReturnBeforeDisappear(UIViewController *root){
    if(!NSThread.isMainThread||root!=MCDRetainedMineRoot)return;
    UIWindow *w=root.viewIfLoaded.window;
    UINavigationController *nav=MCDBadgeReturnRootSafe(w,root)?MCDBadgeReturnDepartureNav(root):nil;
    if(!nav){MCDBadgeReturnReset();return;}
    // Preserve the prior stable proof only through this one exact departure.
    MCDBadgeReturnDropCover();MCDBadgeReturnDeadline=0;
    MCDBadgeReturnRoot=root;MCDBadgeReturnWindow=w;MCDBadgeReturnNav=nav;MCDBadgeReturnAnchor=MCDBadgeReturnAnchorForNav(root,nav);
    MCDBadgeReturnChild=nav.topViewController;MCDBadgeReturnTable=MCDMineScopedTable;
    UITableView *table=MCDBadgeReturnTable;
    if(!table){MCDBadgeReturnClearProof();return;}
    CFTimeInterval now=CACurrentMediaTime();CGRect body=MCDMineBodyRect(table,NULL),frame=CGRectZero;
    BOOL capture=!MCDMineShield&&MCDBadgeProofRoot==root&&MCDBadgeProofTable==table&&MCDBadgeProofWindow==w&&
        MCDBadgeProofAt>0&&now-MCDBadgeProofAt<=.65&&[MCDBadgeProofSettings isEqual:MCDMyEnabled]&&
        MCDBadgeProofStyle==WideStyle&&CGRectEqualToRect(MCDBadgeProofBounds,table.bounds)&&
        CGRectEqualToRect(MCDBadgeProofBody,body)&&MCDBadgeReturnGeometry(table,body,&frame)&&
        CGRectEqualToRect(MCDBadgeProofFrame,frame)&&MCDBadgeReturnReady(w,root,table,NO)&&MCDCanRelayout(table);
    MCDBadgeReturnClearProof();
    if(!capture)return;
    // Body below proven native profile/header only. No file/data export.
    UIView *snap=[table resizableSnapshotViewFromRect:body afterScreenUpdates:NO withCapInsets:UIEdgeInsetsZero];
    if(!snap||!CGSizeEqualToSize(snap.bounds.size,frame.size))return;
    snap.userInteractionEnabled=NO;snap.accessibilityElementsHidden=YES;
    MCDBadgeReturnSnapshot=snap;MCDBadgeReturnHost=table.superview;MCDBadgeReturnBounds=table.bounds;
    MCDBadgeReturnBody=body;MCDBadgeReturnFrame=frame;MCDBadgeReturnCapturedAt=now;
    MCDBadgeReturnSettings=[MCDMyEnabled copy];MCDBadgeReturnStyle=WideStyle;
    __weak UIView *expectedSnapshot=snap;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,45*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if(expectedSnapshot&&expectedSnapshot==MCDBadgeReturnSnapshot)MCDBadgeReturnDropCover();
    });
}
static BOOL MCDBadgeReturnGoingBack(UIWindow *w,UIViewController *root){
    UINavigationController *nav=MCDBadgeReturnNav;UIViewController *anchor=MCDBadgeReturnAnchor,*child=MCDBadgeReturnChild;
    if(!MCDBadgeReturnRootSafe(w,root)||root!=MCDBadgeReturnRoot||w!=MCDBadgeReturnWindow||
       !MCDBadgeReturnBackStack(root,nav,anchor))return NO;
    id<UIViewControllerTransitionCoordinator> tc=root.transitionCoordinator?:nav.transitionCoordinator;
    UIViewController *from=[tc viewControllerForKey:UITransitionContextFromViewControllerKey];
    UIViewController *to=[tc viewControllerForKey:UITransitionContextToViewControllerKey];
    // Explicit transition evidence takes precedence over actual top. A
    // different source must not be authorized by Mine already being top.
    if(from||to)return child&&from==child&&MCDBadgeReturnNativeChild(from)&&(to==anchor||to==root);
    return MCDTop(w.rootViewController)==root;
}
// Called on every proven parked-child pass; discard capture immediately on
// a different child, modal, account/identity boundary or expired visit.
static void MCDBadgeReturnValidatePark(UIWindow *w,UIViewController *context){
    UIViewController *root=MCDRetainedMineRoot;
    UINavigationController *nav=[context isKindOfClass:UINavigationController.class]?(id)context:nil;
    UIViewController *child=nav.topViewController;
    UIViewController *anchor=MCDBadgeReturnAnchorForNav(root,nav);
    id<UIViewControllerTransitionCoordinator> tc=root.transitionCoordinator?:nav.transitionCoordinator;
    // During the initial push the actual presenter can still be Mine.
    // Accept only its synchronous coordinator's exact destination.
    BOOL departing=MCDTop(w.rootViewController)==root&&tc&&
        [tc viewControllerForKey:UITransitionContextToViewControllerKey]==child&&
        ([tc viewControllerForKey:UITransitionContextFromViewControllerKey]==anchor||
         [tc viewControllerForKey:UITransitionContextFromViewControllerKey]==root);
    if((MCDBadgeReturnWindow&&MCDBadgeReturnWindow!=w)||!MCDBadgeReturnRootSafe(w,root)||!MCDBadgeReturnDirectStack(root,nav,child)||
       (MCDTop(w.rootViewController)!=child&&!departing)){
        MCDBadgeReturnReset();return;
    }
    if(MCDBadgeReturnRoot!=root||MCDBadgeReturnNav!=nav||MCDBadgeReturnChild!=child){
        // The parking callback can precede Mine's willDisappear. In that
        // case preserve only its recent proof token, not any old snapshot.
        if(MCDBadgeReturnRoot)MCDBadgeReturnReset();else MCDBadgeReturnDropCover();
        MCDBadgeReturnRoot=root;MCDBadgeReturnWindow=w;MCDBadgeReturnNav=nav;MCDBadgeReturnChild=child;
        MCDBadgeReturnAnchor=anchor;MCDBadgeReturnTable=MCDMineScopedTable;
    }
    if(MCDBadgeReturnCapturedAt&&CACurrentMediaTime()-MCDBadgeReturnCapturedAt>45)MCDBadgeReturnDropCover();
}
static void MCDBadgeReturnParkReset(UIWindow *w,UIViewController *context){
    MCDBadgeReturnValidatePark(w,context);
    // Normal parking still clears the generic shield/cache. The dedicated
    // snapshot survives only the exact direct badge route above.
    MCDMineShieldResetState();
}
static BOOL MCDBadgeReturnSuppressNeutral(UITableView *table){
    // This is read only and usable from an early UIKit reload hook;
    // no visibleCells/paths, no new cover and no structural work here.
    UIViewController *root=MCDBadgeNeutralRoot;UIWindow *w=MCDBadgeNeutralWindow;
    return table&&table.window==w&&root==MCDRetainedMineRoot&&
        MCDMineNativeTablePointer(root,NULL)==table&&MCDInside(table,root.viewIfLoaded)&&
        MCDBadgeReturnNeutralDeadlineForRoot(root,w)>0;
}
@interface MCDLab65BadgeSurface : MCDLab55Surface
@end
@implementation MCDLab65BadgeSurface
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if(self==MCDBadgeReturnCover&&touches.count&&event)MCDBadgeReturnDropCover();
}
@end
@interface MCDLab65BadgeClock : NSObject
- (void)tick:(CADisplayLink *)link;
@end
@implementation MCDLab65BadgeClock
- (void)tick:(CADisplayLink *)link{
    if(link!=MCDBadgeReturnClock)return;
    UITableView *table=MCDBadgeReturnTable;UIViewController *root=MCDBadgeReturnRoot;
    UIWindow *w=table.window;
    if(CACurrentMediaTime()>=MCDBadgeReturnCoverDeadline||![MCDMyEnabled containsIndex:17]||
       ![MCDBadgeReturnSettings isEqual:MCDMyEnabled]||MCDBadgeReturnStyle!=WideStyle||
       !MCDBadgeReturnGoingBack(w,root)||!MCDBadgeReturnTableSafe(root,table,w)||
       table.superview!=MCDBadgeReturnHost||MCDBadgeReturnCover.superview!=MCDBadgeReturnHost||
       !CGRectEqualToRect(table.bounds,MCDBadgeReturnBounds)){
        MCDBadgeReturnDropCover();return;
    }
    CGRect body=MCDMineBodyRect(table,NULL),frame=CGRectZero;
    if(!CGRectEqualToRect(body,MCDBadgeReturnBody)||!MCDBadgeReturnGeometry(table,body,&frame)||
       !CGRectEqualToRect(frame,MCDBadgeReturnFrame)){
        MCDBadgeReturnDropCover();return;
    }
    // Mark only merged native root repair. No height changes in the clock.
    BOOL ready=MCDMineVisualContext(w,table)&&MCDBadgeReturnReady(w,root,table,YES);
    MCDBadgeReturnStable=ready?MCDBadgeReturnStable+1:0;
    if(MCDBadgeReturnStable>=3){MCDBadgeReturnDropCover();return;}
    if(!ready&&MCDTop(w.rootViewController)==root)MCDMarkEndpointDirty(root);
}
@end
static void MCDBadgeReturnBeforeAppear(UIViewController *root){
    if(!NSThread.isMainThread||root!=MCDRetainedMineRoot)return;
    UIWindow *w=root.viewIfLoaded.window?:MCDRetainedRootWindow;
    if(!MCDBadgeReturnGoingBack(w,root)){MCDBadgeReturnReset();return;}
    if(MCDBadgeReturnDeadline>CACurrentMediaTime())return;
    // Even if capture was impossible, do not substitute a blank gray body
    // immediately on this proven return; existing predisplay still runs.
    // Never transfer the captured snapshot to a replacement table.
    if(MCDBadgeReturnTable!=MCDMineScopedTable)MCDBadgeReturnDropCover();
    MCDBadgeReturnTable=MCDMineScopedTable;
    MCDBadgeReturnDeadline=CACurrentMediaTime()+.50;
    CFTimeInterval deadline=MCDBadgeReturnDeadline;
    MCDBadgeReturnRestoreNeutralDeadline(root,w,deadline);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,500*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        if(MCDBadgeReturnDeadline==deadline)MCDBadgeReturnReset();
    });
    MCDMineShieldDrop(2);MCDMineVisitShielded=YES;
    UITableView *table=MCDBadgeReturnTable;CGRect frame=CGRectZero;
    if(![MCDMyEnabled containsIndex:17]||!MCDBadgeReturnSnapshot||!MCDBadgeReturnCapturedAt||
       CACurrentMediaTime()-MCDBadgeReturnCapturedAt>45||![MCDBadgeReturnSettings isEqual:MCDMyEnabled]||
       MCDBadgeReturnStyle!=WideStyle||!MCDBadgeReturnTableSafe(root,table,w)||
       table.superview!=MCDBadgeReturnHost||!CGRectEqualToRect(table.bounds,MCDBadgeReturnBounds)||
       !CGRectEqualToRect(MCDMineBodyRect(table,NULL),MCDBadgeReturnBody)||
       !MCDBadgeReturnGeometry(table,MCDBadgeReturnBody,&frame)||!CGRectEqualToRect(frame,MCDBadgeReturnFrame)){
        MCDBadgeReturnDropCover();return;
    }
    // Only the exact snapshot is shown; no opaque gray replacement.
    MCDLab55Surface *cover=[[MCDLab65BadgeSurface alloc] initWithFrame:frame];
    cover.backgroundColor=UIColor.clearColor;cover.accessibilityElementsHidden=YES;
    MCDBadgeReturnSnapshot.frame=cover.bounds;[cover addSubview:MCDBadgeReturnSnapshot];
    MCDBadgeReturnSnapshot=nil;MCDBadgeReturnCover=cover;MCDBadgeReturnStable=0;
    MCDBadgeReturnCoverDeadline=CACurrentMediaTime()+.27;
    [table.superview insertSubview:cover aboveSubview:table];
    MCDBadgeReturnClock=[CADisplayLink displayLinkWithTarget:[MCDLab65BadgeClock new] selector:@selector(tick:)];
    [MCDBadgeReturnClock addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    // Guaranteed deadline even if the display-link is paused.
    __weak UIView *expected=cover;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,270*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        if(expected&&expected==MCDBadgeReturnCover)MCDBadgeReturnDropCover();
    });
}
