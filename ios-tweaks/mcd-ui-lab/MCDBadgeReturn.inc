// V66 direct native badge-wall return. Capture actual stable Mine BODY
// before the push, not a proof token that has to capture after layout is
// already invalidated. One recent memory-only snapshot, exact selected
// root/window/native table/source/host and exact native badge child only.
// No neutral/blank substitute, no view loading, navigation or business data.
static const CFTimeInterval MCDBadgeProofRefresh=1.5, MCDBadgeProofMaxAge=2.8;
static const CFTimeInterval MCDBadgeVisitMaxAge=45, MCDBadgeReturnBudget=.65;
static __weak UIViewController *MCDBadgeReturnRoot,*MCDBadgeReturnChild,*MCDBadgeReturnAnchor;
static __weak UINavigationController *MCDBadgeReturnNav;
static __weak UITableView *MCDBadgeReturnTable;
static __weak UIWindow *MCDBadgeReturnWindow;
static __weak UIViewController *MCDBadgeNeutralRoot;
static __weak UIWindow *MCDBadgeNeutralWindow;
static CFTimeInterval MCDBadgeNeutralDeadline;
static __weak UIView *MCDBadgeReturnHost;
static __weak id<UITableViewDataSource> MCDBadgeReturnSource;
static __weak id<UITableViewDelegate> MCDBadgeReturnOriginalDelegate;
static UIView *MCDBadgeReturnSnapshot;
static CGRect MCDBadgeReturnBounds,MCDBadgeReturnBody,MCDBadgeReturnFrame,MCDBadgeReturnHostBounds;
static NSIndexSet *MCDBadgeReturnSettings;
static NSInteger MCDBadgeReturnStyle;
static CFTimeInterval MCDBadgeReturnCapturedAt,MCDBadgeReturnDeadline,MCDBadgeReturnCoverDeadline;
static MCDLab55Surface *MCDBadgeReturnCover;
static CADisplayLink *MCDBadgeReturnClock;
static unsigned MCDBadgeReturnStable;
static BOOL MCDBadgeReturnTransitionEnded;
static NSUInteger MCDBadgeReturnGeneration;
static __weak UIViewController *MCDBadgeProofRoot;
static __weak UITableView *MCDBadgeProofTable;
static __weak UIWindow *MCDBadgeProofWindow;
static __weak UIView *MCDBadgeProofHost;
static __weak id<UITableViewDataSource> MCDBadgeProofSource;
static __weak id<UITableViewDelegate> MCDBadgeProofOriginalDelegate;
static UIView *MCDBadgeProofSnapshot;
static CGRect MCDBadgeProofBounds,MCDBadgeProofBody,MCDBadgeProofFrame,MCDBadgeProofHostBounds;
static CFTimeInterval MCDBadgeProofAt;
static NSIndexSet *MCDBadgeProofSettings;
static NSInteger MCDBadgeProofStyle;
static NSUInteger MCDBadgeProofGeneration;
static BOOL MCDBadgeProofPending;

static void MCDBadgeReturnDropCover(NSInteger reason){
    if(MCDBadgeReturnCover)MCDLogRecord(@"badge_return_cover_end",MCDBadgeReturnTable,reason,MCDBadgeReturnStable,
        (NSInteger)llround(MAX(0,MCDBadgeReturnBudget-(MCDBadgeReturnCoverDeadline-CACurrentMediaTime()))*1000),NO);
    [MCDBadgeReturnClock invalidate];MCDBadgeReturnClock=nil;
    [MCDBadgeReturnCover removeFromSuperview];MCDBadgeReturnCover=nil;
    [MCDBadgeReturnSnapshot removeFromSuperview];MCDBadgeReturnSnapshot=nil;
    MCDBadgeReturnCapturedAt=0;MCDBadgeReturnStable=0;MCDBadgeReturnCoverDeadline=0;
}
static void MCDBadgeReturnClearProof(void){
    ++MCDBadgeProofGeneration;MCDBadgeProofPending=NO;
    MCDBadgeProofSnapshot=nil;MCDBadgeProofRoot=nil;MCDBadgeProofTable=nil;MCDBadgeProofWindow=nil;
    MCDBadgeProofHost=nil;MCDBadgeProofSource=nil;MCDBadgeProofOriginalDelegate=nil;
    MCDBadgeProofAt=0;MCDBadgeProofSettings=nil;
}
static void MCDBadgeReturnReset(void){
    ++MCDBadgeReturnGeneration;
    MCDBadgeReturnDropCover(8);MCDBadgeReturnClearProof();
    MCDBadgeReturnRoot=nil;MCDBadgeReturnChild=nil;MCDBadgeReturnAnchor=nil;MCDBadgeReturnNav=nil;
    MCDBadgeReturnTable=nil;MCDBadgeReturnWindow=nil;MCDBadgeReturnHost=nil;
    MCDBadgeReturnSource=nil;MCDBadgeReturnOriginalDelegate=nil;
    MCDBadgeReturnSettings=nil;MCDBadgeReturnDeadline=0;MCDBadgeReturnTransitionEnded=NO;
    MCDBadgeNeutralRoot=nil;MCDBadgeNeutralWindow=nil;MCDBadgeNeutralDeadline=0;
}
static BOOL MCDBadgeReturnRootSafe(UIWindow *w,UIViewController *root){
    UITabBarController *tabs=MCDRetainedTabRoots;
    return NSThread.isMainThread&&w&&w==MCDRetainedRootWindow&&w.isKeyWindow&&!w.hidden&&
        w.windowLevel==UIWindowLevelNormal&&w.windowScene.activationState==UISceneActivationStateForegroundActive&&
        UIApplication.sharedApplication.applicationState==UIApplicationStateActive&&root&&root==MCDRetainedMineRoot&&
        !MCDArmed&&!MCDKeyboard&&!MCDMenuPending&&!MCDSettings.presentingViewController&&
        !MCDSettings.isBeingPresented&&!MCDSettings.isBeingDismissed&&
        !UIAccessibilityIsVoiceOverRunning()&&!UIAccessibilityIsSwitchControlRunning()&&
        !MCDSensitiveController(root)&&!MCD60AccountBoundary(root)&&!root.presentedViewController&&tabs&&!tabs.presentedViewController&&
        MCDRetainedFullTabProof(tabs)&&tabs.selectedIndex==tabs.viewControllers.count-1&&
        tabs.selectedViewController==MCDRetainedMineContainer&&MCDFirstTabRoot(MCDRetainedMineContainer)==root;
}
// No-gray deadline survives only the same Mine root on a native table rebind.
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
    return cls&&child&&object_getClass(child)==cls&&!MCDSensitiveController(child)&&!MCD60AccountBoundary(child);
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
static id<UIViewControllerTransitionCoordinator> MCDBadgeReturnCoordinator(UIViewController *root,UINavigationController *nav,UIViewController *child){
    return nav.transitionCoordinator?:child.transitionCoordinator?:root.transitionCoordinator;
}
static BOOL MCDBadgeReturnGoingBack(UIWindow *w,UIViewController *root){
    UINavigationController *nav=MCDBadgeReturnNav;UIViewController *anchor=MCDBadgeReturnAnchor,*child=MCDBadgeReturnChild;
    if(!MCDBadgeReturnRootSafe(w,root)||root!=MCDBadgeReturnRoot||w!=MCDBadgeReturnWindow||
       !nav||!anchor||child.presentedViewController||nav.presentedViewController||
       anchor!=MCDBadgeReturnAnchorForNav(root,nav))return NO;
    BOOL childProven=MCDBadgeReturnNativeChild(child);
    BOOL popped=MCDBadgeReturnBackStack(root,nav,anchor);
    BOOL stillDirect=childProven&&MCDBadgeReturnDirectStack(root,nav,child);
    id<UIViewControllerTransitionCoordinator> tc=MCDBadgeReturnCoordinator(root,nav,child);
    UIViewController *from=[tc viewControllerForKey:UITransitionContextFromViewControllerKey];
    UIViewController *to=[tc viewControllerForKey:UITransitionContextToViewControllerKey];
    // UIKit may invoke the incoming root's appearance while the navigation
    // stack still contains the direct outgoing child, especially on an
    // interactive pop. Explicit direction beats either stack timing.
    if(from||to)return childProven&&(popped||stillDirect)&&from==child&&MCDBadgeReturnNativeChild(from)&&(to==anchor||to==root);
    // UIKit can release the outgoing child immediately after pop completion.
    // Only an already armed exact return may retain its final-root proof;
    // nil child cannot establish a new transition.
    return popped&&MCDTop(w.rootViewController)==root&&
        (childProven||(!child&&MCDBadgeReturnDeadline>CACurrentMediaTime()));
}
static BOOL MCDBadgeReturnTableIdentity(UIViewController *root,UITableView *table,UIWindow *w,BOOL allowDetached){
    if(!MCDBadgeReturnRootSafe(w,root)||!table||table!=MCDMineScopedTable||
       MCDMineNativeTablePointer(root,NULL)!=table||!MCDMineScopedIdentity(table)||
       !table.superview||!MCDInside(table,root.viewIfLoaded))return NO;
    UIWindow *rw=root.viewIfLoaded.window,*tw=table.window;
    // On an exact incoming navigation transition the retained root/host
    // may not be attached to its same window yet. No other window allowed.
    return allowDetached?(!rw||rw==w)&&(!tw||tw==w):rw==w&&tw==w;
}
static BOOL MCDBadgeReturnTableSafe(UIViewController *root,UITableView *table,UIWindow *w){
    return MCDBadgeReturnTableIdentity(root,table,w,NO);
}
static BOOL MCDBadgeReturnPresentationStable(UITableView *table){
    // Model flags alone can precede the next rendered frame. Reject a
    // visibly animating-away hidden card, or a still-narrow presentation
    // frame of the widened badge, before snapshot or cover release.
    UIView *wide=WideCards.firstObject;
    if(!wide||WideCards.count!=3)return NO;
    CALayer *model=wide.layer,*shown=model.presentationLayer?:model;
    CGRect a=model.frame,b=shown.frame;
    if(shown.hidden||shown.opacity<0.95||!isfinite(b.origin.x)||!isfinite(b.origin.y)||
       !isfinite(b.size.width)||!isfinite(b.size.height)||
       fabs(a.origin.x-b.origin.x)>1.5||fabs(a.origin.y-b.origin.y)>1.5||
       fabs(a.size.width-b.size.width)>1.5||fabs(a.size.height-b.size.height)>1.5)return NO;
    for(UIView *v in MCDMyHidden.keyEnumerator.allObjects){
        NSNumber *kind=[MCDMyHidden objectForKey:v];
        if(!kind||![MCDMyEnabled containsIndex:kind.unsignedIntegerValue]||
           !MCDInside(v,table)||!MCDVisualStillOwned(v))continue;
        CALayer *layer=v.layer.presentationLayer?:v.layer;
        if(!layer.hidden&&layer.opacity>0.05)return NO;
    }
    return YES;
}
// Readiness is a proof of the ACTUAL currently displayed body. An enabled
// optional service row entirely absent from the native menu need not have
// a fictitious path. A visible recognized enabled service must be collapsed;
// the proxy and currently mapped heights still need exact identity.
static NSInteger MCDBadgeReturnReadyMask(UIWindow *w,UIViewController *root,UITableView *table,BOOL hitProof){
    if(!MCDBadgeReturnTableSafe(root,table,w))return 1;
    NSInteger mask=0;
    if(![MCDMyEnabled containsIndex:17]||!WideWanted())mask|=2;
    if(!WideCell||!WidePath||!WideSame(table,WideCell,WidePath)||MCDTableForCell(WideCell)!=table||
       (WideStyle!=0&&(!WideArt||!WideArt.superlayer||WideArtCard!=WideCards.firstObject||!WideArtComplete||WideNeedsPaint)))mask|=4;
    if(MCDMineReadyMask(table)&6)mask|=8;
    if(hitProof&&!(mask&4)&&!WideHits(w))mask|=16;
    if(!(mask&4)&&!MCDBadgeReturnPresentationStable(table))mask|=128;
    if(!MCDMyDelegate||MCDMyDelegate.table!=table||MCDMyDelegate.invalid||![MCDMyDelegate validIdentity:table])return mask|32;
    for(UITableViewCell *cell in table.visibleCells){
        NSIndexPath *p=[table indexPathForCell:cell];
        if(!p){mask|=64;continue;}
        NSUInteger raw=MCDMyRawListKind(cell);
        if(MCDMyRawMatches(cell,17))raw=17;
        NSNumber *mapped=MCDMyDelegate.mapping[p];
        BOOL enabledMapped=mapped&&[MCDMyEnabled containsIndex:mapped.unsignedIntegerValue];
        BOOL enabledRaw=raw!=NSNotFound&&[MCDMyEnabled containsIndex:raw];
        if((enabledMapped||enabledRaw)&&(CGRectGetHeight(cell.bounds)>2.0||![MCDMyDelegate.hiddenPaths containsObject:p]))mask|=64;
    }
    return mask;
}
static BOOL MCDBadgeReturnReady(UIWindow *w,UIViewController *root,UITableView *table,BOOL hitProof){
    return MCDBadgeReturnReadyMask(w,root,table,hitProof)==0;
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
static BOOL MCDBadgeProofMatches(UIWindow *w,UIViewController *root,UITableView *table){
    // Existing proof is a pure-layer capture from before Metal. Validate
    // ownership, geometry and age; never sample a live rendering view.
    return MCDBadgeProofSnapshot&&MCDBadgeProofAt>0&&CACurrentMediaTime()-MCDBadgeProofAt<=MCDBadgeProofMaxAge&&
        MCDBadgeProofRoot==root&&MCDBadgeProofWindow==w&&MCDBadgeProofTable==table&&
        MCDBadgeProofHost==table.superview&&MCDBadgeProofSource==table.dataSource&&
        MCDBadgeProofOriginalDelegate==MCDMineScopedDelegate&&[MCDBadgeProofSettings isEqual:MCDMyEnabled]&&
        MCDBadgeProofStyle==WideStyle&&MCDBadgeReturnTableIdentity(root,table,w,YES);
}
static void MCDBadgeReturnInstallChildHook(void);
static void MCDBadgeReturnFinishRoute(UIViewController *root,UIWindow *w){
    // The user may immediately open the badge wall a second time. Once
    // the real Mine is back, release route/proof generation immediately
    // instead of waiting out the entire cover budget; preserve only the
    // independently bounded same-root no-gray interval.
    CFTimeInterval neutral=MCDBadgeReturnNeutralDeadlineForRoot(root,w);
    MCDBadgeReturnReset();
    if(neutral>0)MCDBadgeReturnRestoreNeutralDeadline(root,w,neutral);
}
// Called after completed normal Mine reconciliation, outside UIKit layout.
// Capture only after a short render-settle interval, at most one refresh
// every 1.5s, and expire unreserved pixels after 2.8s. No files/exports.
static void MCDBadgeReturnNoteStable(UIWindow *w,UIViewController *root){
    // UIKit snapshot of a live Metal view is not a proven body image.
    // Only its settled pure-layer artwork may enter the return snapshot.
    if(!MCDNativeBadgeCanSnapshotBody()){
        if(!MCDBadgeProofMatches(w,root,MCDMineScopedTable))MCDBadgeReturnClearProof();return;
    }
    if(MCDBadgeReturnCover)return;
    if(MCDBadgeReturnRoot){
        if(!MCDBadgeReturnRootSafe(w,root)||MCDTop(w.rootViewController)!=root)return;
        if(root!=MCDBadgeReturnRoot||w!=MCDBadgeReturnWindow){MCDBadgeReturnReset();}
        else{
            // A cancelled push or missed pop evidence can leave a reserved
            // route with no deadline. When the exact anchor is settled, retire
            // that route too; never let it block the next fresh proof.
            if(!MCDBadgeReturnBackStack(root,MCDBadgeReturnNav,MCDBadgeReturnAnchor)||
               MCDBadgeReturnCoordinator(root,MCDBadgeReturnNav,MCDBadgeReturnChild))return;
            MCDBadgeReturnFinishRoute(root,w);
        }
    }
    UITableView *table=MCDMineScopedTable;
    if(MCDMineShield||MCDTop(w.rootViewController)!=root||root.transitionCoordinator||
       !MCDBadgeReturnTableSafe(root,table,w)||!MCDCanRelayout(table)){
        if(!MCDBadgeProofMatches(w,root,table))MCDBadgeReturnClearProof();
        MCDLogRecord(@"badge_return_proof_skip",table,1,0,0,YES);return;
    }
    MCDBadgeReturnInstallChildHook();
    NSInteger mask=MCDBadgeReturnReadyMask(w,root,table,YES);
    CGRect body=MCDMineBodyRect(table,NULL),frame=CGRectZero;
    if(mask||!MCDBadgeReturnGeometry(table,body,&frame)){
        if(!MCDBadgeProofMatches(w,root,table))MCDBadgeReturnClearProof();
        MCDLogRecord(@"badge_return_proof_skip",table,2,mask,CGRectIsEmpty(body),YES);return;
    }
    if(MCDBadgeProofMatches(w,root,table)&&CACurrentMediaTime()-MCDBadgeProofAt<MCDBadgeProofRefresh&&
       CGRectEqualToRect(MCDBadgeProofBounds,table.bounds)&&CGRectEqualToRect(MCDBadgeProofFrame,frame))return;
    if(MCDBadgeProofPending)return;
    MCDBadgeProofPending=YES;NSUInteger generation=++MCDBadgeProofGeneration;
    __weak UIViewController *expectedRoot=root;__weak UITableView *expectedTable=table;__weak UIWindow *expectedWindow=w;
    __weak UIView *expectedHost=table.superview;CGRect expectedBounds=table.bounds;
    NSIndexSet *settings=[MCDMyEnabled copy];NSInteger style=WideStyle;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,80*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        if(generation!=MCDBadgeProofGeneration)return;
        MCDBadgeProofPending=NO;
        UIViewController *r=expectedRoot;UITableView *t=expectedTable;UIWindow *win=expectedWindow;
        if(!MCDNativeBadgeCanSnapshotBody()||MCDBadgeReturnRoot||MCDMineShield||!MCDBadgeReturnTableSafe(r,t,win)||MCDTop(win.rootViewController)!=r||
           r.transitionCoordinator||t.superview!=expectedHost||![settings isEqual:MCDMyEnabled]||style!=WideStyle||
           !CGRectEqualToRect(expectedBounds,t.bounds)||!MCDCanRelayout(t)||!MCDBadgeReturnReady(win,r,t,YES)){
            MCDLogRecord(@"badge_return_proof_skip",t,3,0,0,YES);return;
        }
        CGRect stableBody=MCDMineBodyRect(t,NULL),stableFrame=CGRectZero;
        if(!MCDBadgeReturnGeometry(t,stableBody,&stableFrame)||!CGRectEqualToRect(stableFrame,frame)){
            MCDLogRecord(@"badge_return_proof_skip",t,4,0,0,YES);return;
        }
        UIView *snap=[t resizableSnapshotViewFromRect:stableBody afterScreenUpdates:NO withCapInsets:UIEdgeInsetsZero];
        if(!snap||!CGSizeEqualToSize(snap.bounds.size,stableFrame.size)){
            MCDLogRecord(@"badge_return_proof_skip",t,5,0,0,YES);return;
        }
        snap.userInteractionEnabled=NO;snap.accessibilityElementsHidden=YES;
        MCDBadgeProofSnapshot=snap;MCDBadgeProofRoot=r;MCDBadgeProofTable=t;MCDBadgeProofWindow=win;
        MCDBadgeProofHost=t.superview;MCDBadgeProofSource=t.dataSource;MCDBadgeProofOriginalDelegate=MCDMineScopedDelegate;
        MCDBadgeProofBounds=t.bounds;MCDBadgeProofBody=stableBody;MCDBadgeProofFrame=stableFrame;
        MCDBadgeProofHostBounds=t.superview.bounds;MCDBadgeProofAt=CACurrentMediaTime();
        MCDBadgeProofSettings=settings;MCDBadgeProofStyle=style;
        MCDLogRecord(@"badge_return_proof_saved",t,0,0,0,NO);
        __weak UIView *expected=snap;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2800*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
            if(expected&&expected==MCDBadgeProofSnapshot)MCDBadgeReturnClearProof();
        });
    });
}
// Transfer already captured pixels, never recapture during a push/pop.
static void MCDBadgeReturnReserve(UIWindow *w,UIViewController *root,UINavigationController *nav,UIViewController *child){
    if(MCDBadgeReturnRoot==root&&MCDBadgeReturnWindow==w&&MCDBadgeReturnNav==nav&&MCDBadgeReturnChild==child)return;
    if(MCDBadgeReturnRoot){MCDBadgeReturnReset();}
    UITableView *table=MCDMineScopedTable;
    BOOL capture=MCDBadgeProofMatches(w,root,table);
    ++MCDBadgeReturnGeneration;
    MCDBadgeReturnRoot=root;MCDBadgeReturnWindow=w;MCDBadgeReturnNav=nav;
    MCDBadgeReturnAnchor=MCDBadgeReturnAnchorForNav(root,nav);MCDBadgeReturnChild=child;
    MCDBadgeReturnTable=table;
    if(capture){
        MCDBadgeReturnSnapshot=MCDBadgeProofSnapshot;MCDBadgeReturnCapturedAt=MCDBadgeProofAt;
        MCDBadgeReturnBounds=MCDBadgeProofBounds;MCDBadgeReturnBody=MCDBadgeProofBody;
        MCDBadgeReturnFrame=MCDBadgeProofFrame;MCDBadgeReturnHostBounds=MCDBadgeProofHostBounds;
        MCDBadgeReturnHost=MCDBadgeProofHost;MCDBadgeReturnSource=MCDBadgeProofSource;
        MCDBadgeReturnOriginalDelegate=MCDBadgeProofOriginalDelegate;
        MCDBadgeReturnSettings=MCDBadgeProofSettings;MCDBadgeReturnStyle=MCDBadgeProofStyle;
        __weak UIView *expected=MCDBadgeReturnSnapshot;
        NSUInteger generation=MCDBadgeReturnGeneration;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(MAX(0,MCDBadgeVisitMaxAge-(CACurrentMediaTime()-MCDBadgeReturnCapturedAt))*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
            if(expected&&expected==MCDBadgeReturnSnapshot&&generation==MCDBadgeReturnGeneration)MCDBadgeReturnDropCover(6);
        });
    }
    MCDLogRecord(@"badge_return_reserve",table,capture,MCDBadgeProofSnapshot!=nil,0,NO);
    MCDBadgeReturnClearProof();
}
static void MCDBadgeReturnBeforeDisappear(UIViewController *root){
    if(!NSThread.isMainThread||root!=MCDRetainedMineRoot)return;
    UIWindow *w=root.viewIfLoaded.window?:MCDRetainedRootWindow;
    if(!MCDBadgeReturnRootSafe(w,root)){MCDBadgeReturnReset();return;}
    UINavigationController *inner=root.navigationController,*outer=MCDRetainedOuterNav;
    for(id item in @[(id)inner?:NSNull.null,(id)outer?:NSNull.null]){
        if(item==NSNull.null)continue;
        UINavigationController *nav=item;UIViewController *anchor=MCDBadgeReturnAnchorForNav(root,nav);
        UIViewController *child=nav.topViewController;
        if(MCDBadgeReturnDirectStack(root,nav,child)){MCDBadgeReturnReserve(w,root,nav,child);return;}
        id<UIViewControllerTransitionCoordinator> tc=MCDBadgeReturnCoordinator(root,nav,child);
        UIViewController *from=[tc viewControllerForKey:UITransitionContextFromViewControllerKey];
        UIViewController *to=[tc viewControllerForKey:UITransitionContextToViewControllerKey];
        if(MCDBadgeReturnBackStack(root,nav,anchor)&&(from==anchor||from==root)&&
           MCDBadgeReturnNativeChild(to)&&!to.presentedViewController){MCDBadgeReturnReserve(w,root,nav,to);return;}
    }
    // UIKit has not supplied the destination yet. Keep a recent detached
    // proof ONLY in memory; first proven direct badge parking may reserve
    // it. No overlay on an unknown departure; another child resets it.
    MCDLogRecord(@"badge_return_reserve",MCDMineScopedTable,0,MCDBadgeProofSnapshot!=nil,1,YES);
}
static void MCDBadgeReturnBeforeAppear(UIViewController *root);
// Some UIKit pop animations update the stack before the outgoing badge
// ceases to be visible. The generic parked-child classifier is then nil;
// without this precise transition exception it can clear all Mine effects
// and the snapshot midway through the original pop. No child or modal
// other than the recorded direct badge -> exact anchor transition qualifies.
static BOOL MCDBadgeReturnHoldInFlight(UIWindow *w){
    UIViewController *root=MCDBadgeReturnRoot,*child=MCDBadgeReturnChild;
    if(MCDBadgeReturnTransitionEnded||!child||!MCDBadgeReturnGoingBack(w,root)||
       (MCDBadgeReturnDeadline&&MCDBadgeReturnDeadline<=CACurrentMediaTime()))return NO;
    id<UIViewControllerTransitionCoordinator> tc=MCDBadgeReturnCoordinator(root,MCDBadgeReturnNav,child);
    UIViewController *from=[tc viewControllerForKey:UITransitionContextFromViewControllerKey];
    UIViewController *to=[tc viewControllerForKey:UITransitionContextToViewControllerKey];
    UIViewController *actual=MCDTop(w.rootViewController);
    if(!tc||from!=child||(to!=MCDBadgeReturnAnchor&&to!=root)||(actual!=child&&actual!=root))return NO;
    MCDBadgeReturnBeforeAppear(root);
    return MCDBadgeReturnDeadline>CACurrentMediaTime();
}
static void MCDBadgeReturnValidatePark(UIWindow *w,UIViewController *context){
    UIViewController *root=MCDRetainedMineRoot;
    UINavigationController *nav=[context isKindOfClass:UINavigationController.class]?(id)context:nil;
    UIViewController *child=nav.topViewController;UIViewController *anchor=MCDBadgeReturnAnchorForNav(root,nav);
    // During a proven pop, keep the same route through either stack timing;
    // the old V65 DirectStack-only parking gate could erase its snapshot.
    if(nav&&nav==MCDBadgeReturnNav&&MCDBadgeReturnGoingBack(w,root)){
        MCDBadgeReturnBeforeAppear(root);return;
    }
    id<UIViewControllerTransitionCoordinator> tc=MCDBadgeReturnCoordinator(root,nav,child);
    UIViewController *from=[tc viewControllerForKey:UITransitionContextFromViewControllerKey];
    UIViewController *to=[tc viewControllerForKey:UITransitionContextToViewControllerKey];
    BOOL departing=MCDTop(w.rootViewController)==root&&tc&&to==child&&(from==anchor||from==root);
    if((MCDBadgeReturnWindow&&MCDBadgeReturnWindow!=w)||!MCDBadgeReturnRootSafe(w,root)||
       !MCDBadgeReturnDirectStack(root,nav,child)||(MCDTop(w.rootViewController)!=child&&!departing)){
        MCDLogRecord(@"badge_return_route_skip",nav,1,MCDBadgeReturnSnapshot!=nil,0,YES);
        MCDBadgeReturnReset();return;
    }
    // A settled direct-child stack after a previously armed pop means that
    // the pop was cancelled, even when UIKit did not deliver our completion.
    // Advance generation so the first attempt's deadline cannot clear a retry.
    if(MCDBadgeReturnRoot==root&&MCDBadgeReturnNav==nav&&MCDBadgeReturnChild==child&&
       MCDBadgeReturnDeadline&&!tc&&MCDTop(w.rootViewController)==child)MCDBadgeReturnReset();
    MCDBadgeReturnReserve(w,root,nav,child);
    if(MCDBadgeReturnCapturedAt&&CACurrentMediaTime()-MCDBadgeReturnCapturedAt>MCDBadgeVisitMaxAge)MCDBadgeReturnDropCover(6);
}
static void MCDBadgeReturnParkReset(UIWindow *w,UIViewController *context){
    MCDBadgeReturnValidatePark(w,context);
    MCDMineShieldResetState();
}
static BOOL MCDBadgeReturnSuppressNeutral(UITableView *table){
    UIViewController *root=MCDBadgeNeutralRoot;UIWindow *w=MCDBadgeNeutralWindow;
    return table&&table.window==w&&root==MCDRetainedMineRoot&&
        MCDMineNativeTablePointer(root,NULL)==table&&MCDInside(table,root.viewIfLoaded)&&
        MCDBadgeReturnNeutralDeadlineForRoot(root,w)>0;
}
// During an incoming native transition the same table's lower viewport
// may shrink while its safe-area settles. Keep exactly the captured body
// position/width/top; clip only its BOTTOM to the current same host/viewport,
// never scale, tile, cover the profile or extrapolate to a new table.
static BOOL MCDBadgeReturnFrameSafe(UIViewController *root,UITableView *table,UIWindow *w,CGRect *out,BOOL requireLiveBody){
    UIView *host=table.superview;
    if(!MCDBadgeReturnSnapshot||!MCDBadgeReturnCapturedAt||CACurrentMediaTime()-MCDBadgeReturnCapturedAt>MCDBadgeVisitMaxAge||
       ![MCDBadgeReturnSettings isEqual:MCDMyEnabled]||MCDBadgeReturnStyle!=WideStyle||
       table!=MCDBadgeReturnTable||host!=MCDBadgeReturnHost||table.dataSource!=MCDBadgeReturnSource||
       MCDMineScopedDelegate!=MCDBadgeReturnOriginalDelegate||!MCDBadgeReturnTableIdentity(root,table,w,YES))return NO;
    CGRect bounds=table.bounds,hb=host.bounds;
    if(!isfinite(bounds.origin.x)||!isfinite(bounds.origin.y)||!isfinite(bounds.size.width)||!isfinite(bounds.size.height)||
       !isfinite(hb.origin.x)||!isfinite(hb.origin.y)||!isfinite(hb.size.width)||!isfinite(hb.size.height)||
       fabs(bounds.origin.x-MCDBadgeReturnBounds.origin.x)>1||fabs(bounds.origin.y-MCDBadgeReturnBounds.origin.y)>1||
       fabs(bounds.size.width-MCDBadgeReturnBounds.size.width)>1||
       fabs(hb.origin.x-MCDBadgeReturnHostBounds.origin.x)>1||fabs(hb.origin.y-MCDBadgeReturnHostBounds.origin.y)>1||
       fabs(hb.size.width-MCDBadgeReturnHostBounds.size.width)>1)return NO;
    CGRect body=MCDMineBodyRect(table,NULL);
    if(CGRectIsEmpty(body)){if(requireLiveBody)return NO;}
    else if(fabs(body.origin.x-MCDBadgeReturnBody.origin.x)>1||fabs(body.origin.y-MCDBadgeReturnBody.origin.y)>1||
            fabs(body.size.width-MCDBadgeReturnBody.size.width)>1)return NO;
    CGRect mapped=[table convertRect:MCDBadgeReturnBody toView:host],saved=MCDBadgeReturnFrame;
    if(!isfinite(mapped.origin.x)||!isfinite(mapped.origin.y)||!isfinite(mapped.size.width)||!isfinite(mapped.size.height)||
       fabs(mapped.origin.x-saved.origin.x)>1||fabs(mapped.origin.y-saved.origin.y)>1||
       fabs(mapped.size.width-saved.size.width)>.5||fabs(mapped.size.height-saved.size.height)>.5)return NO;
    CGRect viewport=[table convertRect:bounds toView:host];
    CGRect frame=CGRectIntersection(saved,CGRectIntersection(viewport,hb));
    if(CGRectIsEmpty(frame)||!isfinite(frame.origin.x)||!isfinite(frame.origin.y)||
       !isfinite(frame.size.width)||!isfinite(frame.size.height)||
       fabs(frame.origin.x-saved.origin.x)>1||fabs(frame.origin.y-saved.origin.y)>1||
       fabs(frame.size.width-saved.size.width)>1||frame.size.height<50)return NO;
    // Keep snapshot's x/y exact. The intersection may only trim its bottom.
    if(out)*out=CGRectMake(saved.origin.x,saved.origin.y,saved.size.width,MIN(saved.size.height,frame.size.height));
    return YES;
}
@interface MCDLab65BadgeSurface : MCDLab55Surface
@end
@implementation MCDLab65BadgeSurface
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if(self==MCDBadgeReturnCover&&touches.count&&event)MCDBadgeReturnDropCover(5);
}
@end
@interface MCDLab65BadgeClock : NSObject
- (void)tick:(CADisplayLink *)link;
@end
@implementation MCDLab65BadgeClock
- (void)tick:(CADisplayLink *)link{
    if(link!=MCDBadgeReturnClock)return;
    UITableView *table=MCDBadgeReturnTable;UIViewController *root=MCDBadgeReturnRoot;
    UIWindow *w=MCDBadgeReturnWindow;
    if(CACurrentMediaTime()>=MCDBadgeReturnCoverDeadline){MCDBadgeReturnDropCover(4);return;}
    if(!MCDBadgeReturnGoingBack(w,root)||MCDBadgeReturnCover.superview!=MCDBadgeReturnHost){
        MCDBadgeReturnDropCover(2);return;
    }
    id<UIViewControllerTransitionCoordinator> tc=MCDBadgeReturnCoordinator(root,MCDBadgeReturnNav,MCDBadgeReturnChild);
    BOOL settled=MCDTop(w.rootViewController)==root&&(!tc||MCDBadgeReturnTransitionEnded);
    CGRect frame=CGRectZero;
    if(!MCDBadgeReturnFrameSafe(root,table,w,&frame,settled)){MCDBadgeReturnDropCover(3);return;}
    UIView *host=MCDBadgeReturnHost;
    NSUInteger ci=[host.subviews indexOfObjectIdenticalTo:MCDBadgeReturnCover];
    NSUInteger ti=[host.subviews indexOfObjectIdenticalTo:table];
    if(ci==NSNotFound||ti==NSNotFound){MCDBadgeReturnDropCover(3);return;}
    // Preserve above-table ordering only within the verified host. Native
    // layout can move the table; never bring a shield over other pages.
    if(ci<ti||!CGRectEqualToRect(frame,MCDBadgeReturnCover.frame)){
        [UIView performWithoutAnimation:^{
            MCDBadgeReturnCover.frame=frame;
            if(ci<ti)[host insertSubview:MCDBadgeReturnCover aboveSubview:table];
        }];
    }
    // Do not release simply because old model values look ready DURING the
    // native pop. Wait for settled destination plus three stable frames.
    NSInteger readyMask=MCDBadgeReturnReadyMask(w,root,table,YES);
    BOOL ready=settled&&MCDMineVisualContext(w,table)&&readyMask==0;
    MCDBadgeReturnStable=ready?MCDBadgeReturnStable+1:0;
    MCDLogRecord(@"badge_return_frame",table,settled,readyMask,MCDBadgeReturnStable,YES);
    if(MCDBadgeReturnStable>=3){
        MCDBadgeReturnDropCover(1);MCDBadgeReturnFinishRoute(root,w);MCDMarkEndpointDirty(root);return;
    }
    if(!ready&&settled)MCDMarkEndpointDirty(root);
}
@end
static void MCDBadgeReturnBeforeAppear(UIViewController *root){
    if(!NSThread.isMainThread||root!=MCDRetainedMineRoot)return;
    UIWindow *w=MCDBadgeReturnWindow?:root.viewIfLoaded.window?:MCDRetainedRootWindow;
    if(!MCDBadgeReturnGoingBack(w,root)){
        if(MCDBadgeReturnRoot)MCDLogRecord(@"badge_return_route_skip",MCDBadgeReturnNav,2,MCDBadgeReturnSnapshot!=nil,0,YES);
        return; // First native callback may precede coordinator evidence.
    }
    if(MCDBadgeReturnDeadline>CACurrentMediaTime())return;
    MCDBadgeReturnDeadline=CACurrentMediaTime()+MCDBadgeReturnBudget;
    CFTimeInterval deadline=MCDBadgeReturnDeadline;NSUInteger generation=MCDBadgeReturnGeneration;
    MCDBadgeReturnRestoreNeutralDeadline(root,w,deadline);
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,650*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        if(generation==MCDBadgeReturnGeneration&&MCDBadgeReturnDeadline==deadline)MCDBadgeReturnReset();
    });
    MCDMineShieldDrop(2);MCDMineVisitShielded=YES;
    // Track cancellation even if an optional snapshot could not be mounted.
    // End a cancelled generation before re-proving the direct child, so a
    // second gesture gets its own full no-gray interval with no stale pixels.
    id<UIViewControllerTransitionCoordinator> tc=MCDBadgeReturnCoordinator(root,MCDBadgeReturnNav,MCDBadgeReturnChild);
    __weak UINavigationController *expectedNav=MCDBadgeReturnNav;
    __weak UIViewController *expectedRoot=root;
    __weak UIViewController *expectedChild=MCDBadgeReturnChild;
    __weak UIWindow *expectedWindow=w;
    [tc animateAlongsideTransition:nil completion:^(id<UIViewControllerTransitionCoordinatorContext> context){
        BOOL cancelled=context.isCancelled;
        dispatch_async(dispatch_get_main_queue(),^{
            if(generation!=MCDBadgeReturnGeneration||MCDBadgeReturnDeadline!=deadline)return;
            if(cancelled){
                MCDBadgeReturnDropCover(7);MCDBadgeReturnReset();
                UIViewController *r=expectedRoot,*c=expectedChild;UIWindow *win=expectedWindow;
                UINavigationController *nav=expectedNav;
                if(MCDBadgeReturnRootSafe(win,r)&&MCDTop(win.rootViewController)==c&&
                   MCDBadgeReturnDirectStack(r,nav,c))MCDBadgeReturnReserve(win,r,nav,c);
                return;
            }
            MCDBadgeReturnTransitionEnded=YES;MCDMarkEndpointDirty(MCDBadgeReturnRoot);
        });
    }];
    UITableView *table=MCDBadgeReturnTable;CGRect frame=CGRectZero;
    if(![MCDMyEnabled containsIndex:17]||!MCDBadgeReturnSnapshot||
       !MCDBadgeReturnFrameSafe(root,table,w,&frame,NO)){
        MCDLogRecord(@"badge_return_cover_skip",table,1,MCDBadgeReturnSnapshot!=nil,0,NO);
        MCDBadgeReturnDropCover(3);return;
    }
    // Compose the same body into the retained host even while that exact
    // Mine view is detached from the window during an explicitly proven pop.
    MCDLab55Surface *cover=[[MCDLab65BadgeSurface alloc] initWithFrame:frame];
    cover.backgroundColor=UIColor.clearColor;cover.accessibilityElementsHidden=YES;cover.clipsToBounds=YES;
    MCDBadgeReturnSnapshot.frame=(CGRect){CGPointZero,MCDBadgeReturnFrame.size};
    [cover addSubview:MCDBadgeReturnSnapshot];MCDBadgeReturnCover=cover;MCDBadgeReturnStable=0;MCDBadgeReturnTransitionEnded=NO;
    MCDBadgeReturnCoverDeadline=deadline;
    [UIView performWithoutAnimation:^{[table.superview insertSubview:cover aboveSubview:table];}];
    MCDBadgeReturnClock=[CADisplayLink displayLinkWithTarget:[MCDLab65BadgeClock new] selector:@selector(tick:)];
    [MCDBadgeReturnClock addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    MCDLogRecord(@"badge_return_cover_begin",table,table.window!=nil,0,0,NO);

}
static void MCDBadgeReturnInstallChildHook(void){
    static BOOL installed=NO;if(installed||!NSThread.isMainThread)return;
    Class cls=MCDExactAppClass(@"MCDBadgeViewController",UIViewController.class);
    SEL sel=@selector(viewWillDisappear:);Method own=NULL;unsigned count=0;
    if(!cls)return;Method *methods=class_copyMethodList(cls,&count);
    for(unsigned i=0;i<count;i++)if(method_getName(methods[i])==sel){own=methods[i];break;}
    free(methods);
    if(!own||method_getNumberOfArguments(own)!=3)return;
    char ret[8]={0},arg[8]={0};method_getReturnType(own,ret,sizeof(ret));method_getArgumentType(own,2,arg,sizeof(arg));
    if(ret[0]!='v'||(arg[0]!='B'&&arg[0]!='c'))return;
    void(*original)(id,SEL,BOOL)=(void(*)(id,SEL,BOOL))method_getImplementation(own);
    if(!original)return;
    IMP hook=imp_implementationWithBlock(^(UIViewController *child,BOOL animated){
        if(NSThread.isMainThread&&object_getClass(child)==cls&&child==MCDBadgeReturnChild)
            MCDBadgeReturnBeforeAppear(MCDBadgeReturnRoot);
        original(child,sel,animated);
    });
    if(!hook)return;
    method_setImplementation(own,hook);installed=YES;
}
