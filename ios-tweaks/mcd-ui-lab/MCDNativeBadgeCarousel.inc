// V66 native-sourced 3D badge preview (opt-in, session-only).
// Native MCDBadge3DView's URL loader and render delegate have telemetry;
// do NOT construct it, call a private model loader, or keep its controller,
// renderer, original scene, callback or account object. Read only original
// app views on an exact naturally visited badge route. Fresh public SceneKit
// Metal view receives a bounded static copy of already loaded native geometry.

enum { MCDNativeBadgeMaxImages=40, MCDNativeBadgeMaxScenes=3, MCDNativeBadgeMaxNodes=160 };
static __weak UIViewController *MCDNativeBadgeOwner;
static __weak UIWindow *MCDNativeBadgeWindow;
static __weak UITableView *MCDNativeBadgeOwnerTable;
static __weak UITabBarController *MCDNativeBadgeOwnerTabs;
static __weak UIViewController *MCDNativeBadgeOwnerHome;
static BOOL MCDNativeBadgeEndpointParked;
static BOOL MCDNativeBadgeReplayPending;
static __weak UIView *MCDNativeBadgeProofAttemptCard;
static NSString *MCDNativeBadgeProofAttemptMaterial;
static CFTimeInterval MCDNativeBadgeProofWaitUntil;
static BOOL MCDNativeBadgeProofRetryScheduled;
static NSSet<NSString *> *MCDNativeBadgeEarned;
static NSMutableArray<NSString *> *MCDNativeBadgeOrder;
static NSMutableDictionary<NSString *,UIImage *> *MCDNativeBadgeImages;
static NSMutableDictionary<NSString *,NSDictionary *> *MCDNativeBadgeScenes;
static NSMutableSet<NSString *> *MCDNativeBadgeFailedScenes;
static NSMutableArray<NSString *> *MCDNativeBadgeSceneOrder;
@interface MCDLab66BadgeImageSample : NSObject
@property(nonatomic,weak) id model;
@property(nonatomic,weak) UIImage *image;
@property(nonatomic) CFTimeInterval time;
@property(nonatomic) BOOL awaitingNewImage;
@end
@implementation MCDLab66BadgeImageSample
@end
static NSMapTable<UIView *,MCDLab66BadgeImageSample *> *MCDNativeBadgeSamples;
static NSString *MCDNativeBadgeSelected;
static BOOL MCDNativeBadgeFirstUsableSelected;
static __weak UIView *MCDNativeBadgeGestureCard;
static UIPanGestureRecognizer *MCDNativeBadgePan;
@class MCDLab66BadgeRenderGate;
static MCDLab66BadgeRenderGate *MCDNativeBadgeRenderGate;
static SCNView *MCDNativeBadgeView;
static SCNNode *MCDNativeBadgeDrawModel;
static NSMapTable<UIView *,UIView *> *MCDNativeBadgeRetiringViews;
static NSString *MCDNativeBadgeDrawMaterial;
static NSUInteger MCDNativeBadgeGeneration;
static NSUInteger MCDNativeBadgeArtGeneration=1;
static NSUInteger MCDNativeBadgeArtEpoch(void){return MCDNativeBadgeArtGeneration;}
static BOOL MCDNativeBadgeRenderReadyFlag;
static UIImage *MCDNativeBadgeSettledFrame;
static NSString *MCDNativeBadgeSettledMaterial;
static NSInteger MCDNativeBadgeSettledStyle;
static BOOL MCDNativeBadgeSettledDark;
static void MCDNativeBadgeClearSettled(void){
    MCDNativeBadgeSettledFrame=nil;MCDNativeBadgeSettledMaterial=nil;MCDNativeBadgeSettledStyle=0;MCDNativeBadgeReplayPending=NO;
}
static BOOL MCDNativeBadgeCanSnapshotBody(void){return MCDNativeBadgeView==nil&&!MCDNativeBadgeRetiringViews.count;}
static CGRect MCDNativeBadgeRect;
static CFTimeInterval MCDNativeBadgeLastHarvest;
static __weak UIViewController *MCDNativeBadgeLastDetail;
static NSString *MCDNativeBadgeLastDetailMaterial;
static BOOL MCDNativeBadgeTriedDetail;
static NSString *MCDNativeBadgeFinding=@"本机会话未采集";
// V67 diagnostic: fixed stage labels only, no badge identifier, raw fields,
// class name, image, or log export. Keep last observed failure in RAM even
// when the visual cache is invalidated during navigation. Reset on toggle.
static NSString *MCDNativeBadgeRouteStage=@"未进入";
static NSString *MCDNativeBadgeWallStage=@"未采集";
static NSString *MCDNativeBadgeDetailStage=@"未采集";
static NSString *MCDNativeBadgeCopyStage=@"未尝试";
static NSString *MCDNativeBadgeRenderStage=@"未尝试";
static NSString *MCDNativeBadgeResetStage=@"无";
static void MCDNativeBadgeResetTrace(void){
    MCDNativeBadgeRouteStage=@"未进入";MCDNativeBadgeWallStage=@"未采集";
    MCDNativeBadgeDetailStage=@"未采集";MCDNativeBadgeCopyStage=@"未尝试";
    MCDNativeBadgeRenderStage=@"未尝试";MCDNativeBadgeResetStage=@"无";
}
static NSString *MCDNativeBadgeTrace(void){
    return [NSString stringWithFormat:@"\n诊断（各阶段最近一次观察）：路径 %@ · 列表 %@ · 详情 %@ · 模型 %@ · 渲染 %@ · 清理 %@",
        MCDNativeBadgeRouteStage,MCDNativeBadgeWallStage,MCDNativeBadgeDetailStage,
        MCDNativeBadgeCopyStage,MCDNativeBadgeRenderStage,MCDNativeBadgeResetStage];
}

static BOOL MCDNativeBadgeMaterial(id value){
    if(![value isKindOfClass:NSString.class]||[value length]!=30||![value hasPrefix:@"BGL_"])return NO;
    for(NSUInteger i=4;i<30;i++){
        unichar c=[value characterAtIndex:i];if(!((c>='0'&&c<='9')||(c>='A'&&c<='Z')))return NO;
    }
    return YES;
}
static BOOL MCDNativeBadgeReadScalar(id obj,Class cls,const char *name,const char *encoding,void *out,size_t bytes){
    if(!obj||!cls||object_getClass(obj)!=cls||!out||!bytes)return NO;
    Ivar iv=class_getInstanceVariable(cls,name);const char *type=iv?ivar_getTypeEncoding(iv):NULL;
    ptrdiff_t off=iv?ivar_getOffset(iv):-1;
    if(!type||strcmp(type,encoding)||off<0||(size_t)off>class_getInstanceSize(cls)||
       bytes>class_getInstanceSize(cls)-(size_t)off)return NO;
    memcpy(out,(const uint8_t *)(__bridge const void *)obj+off,bytes);return YES;
}
static BOOL MCDNativeBadgeUnlocked(id info,Class cls,BOOL *unlocked){
    unsigned char b=2;
    if(!MCDNativeBadgeReadScalar(info,cls,"_unlocked","B",&b,1)||b>1)return NO;
    *unlocked=(BOOL)b;return YES;
}
static void MCDNativeBadgeUpdateFinding(void){
    if(!MCDNativeBadgeEarned.count){MCDNativeBadgeFinding=@"打开原生徽章库以采集已拥有徽章";return;}
    MCDNativeBadgeFinding=[NSString stringWithFormat:@"本次会话：已拥有 %lu，静态图 %lu，本机 3D %lu",
       (unsigned long)MCDNativeBadgeEarned.count,(unsigned long)MCDNativeBadgeImages.count,(unsigned long)MCDNativeBadgeScenes.count];
}
static BOOL MCDNativeBadgeCallbackBusy(void){
    return MCDRootLayoutBusy||MCDMineLayoutBusy||MCDUpdatingHeights||MCDDirtyFlushing;
}
static void MCDNativeBadgeDisposeRenderer(SCNView *view,SCNNode *model,id gate){
    // Keep the old delegate in scope through disposal. Its generation is
    // already stale and will never attach a late scene to a new row.
    (void)gate;
    @try{
        if(view){view.playing=NO;view.delegate=nil;view.scene=nil;}
        if(model)[model removeAllAnimations]; // our private cloned node only
    }@catch(__unused NSException *exception){}
    @finally{[view removeFromSuperview];[MCDNativeBadgeRetiringViews removeObjectForKey:view];}
}
static void MCDNativeBadgeDropRenderer(void){
    ++MCDNativeBadgeGeneration;
    SCNView *view=MCDNativeBadgeView;SCNNode *model=MCDNativeBadgeDrawModel;id gate=MCDNativeBadgeRenderGate;
    MCDNativeBadgeView=nil;MCDNativeBadgeDrawModel=nil;MCDNativeBadgeDrawMaterial=nil;
    MCDNativeBadgeRenderReadyFlag=NO;MCDNativeBadgeRenderGate=nil;
    if(!view)return;
    if(MCDNativeBadgeCallbackBusy()){
        // Only layer-hide inside UIKit callbacks. SceneKit teardown and
        // view hierarchy changes happen once on the next main-loop turn.
        view.layer.hidden=YES;
        if(!MCDNativeBadgeRetiringViews)MCDNativeBadgeRetiringViews=[NSMapTable weakToWeakObjectsMapTable];
        if(view.superview)[MCDNativeBadgeRetiringViews setObject:view.superview forKey:view];
        dispatch_async(dispatch_get_main_queue(),^{MCDNativeBadgeDisposeRenderer(view,model,gate);});
    }else MCDNativeBadgeDisposeRenderer(view,model,gate);
}
static void MCDNativeBadgePreviewDetach(void){
    MCDNativeBadgeDropRenderer();
    UIPanGestureRecognizer *pan=MCDNativeBadgePan;UIView *card=MCDNativeBadgeGestureCard;
    MCDNativeBadgePan=nil;MCDNativeBadgeGestureCard=nil;MCDNativeBadgeRect=CGRectZero;
    if(!pan||!card)return;
    // Old gesture's delegate/action compare the cleared token and fail.
    if(MCDNativeBadgeCallbackBusy()){
        __weak UIView *expected=card;
        dispatch_async(dispatch_get_main_queue(),^{if(expected&&pan.view==expected)[expected removeGestureRecognizer:pan];});
    }else if(pan.view==card)[card removeGestureRecognizer:pan];
}
static void MCDNativeBadgeInvalidateBodyCaches(void){
    MCDMineSnapshot=nil;MCDMineSnapshotTable=nil;
    MCDBadgeReturnClearProof();
}
static void MCDNativeBadgeForget(BOOL preserveProvenReturn){
    BOOL hadSession=MCDNativeBadgeOwner||MCDNativeBadgeEarned.count||MCDNativeBadgeSelected||WideArtHasNativePreview;
    MCDNativeBadgePreviewDetach();MCDNativeBadgeClearSettled();
    if(hadSession){
        MCDNativeBadgeResetStage=preserveProvenReturn?@"返页换表":@"会话状态已清理";
        ++MCDNativeBadgeArtGeneration;
        // Composite pixels are stronger than the weak source reference;
        // remove only the owned preview-bearing layer synchronously.
        if(WideArtHasNativePreview){WideUndress();WideNeedsPaint=YES;}
        MCDMineShieldResetState();
        if(preserveProvenReturn){
            // Exact same-root pop with table replacement: never carry old
            // pixels, but leave the already armed navigation generation and
            // its original no-gray deadline untouched. No new budget.
            MCDBadgeReturnDropCover(3);MCDBadgeReturnClearProof();
        }else MCDBadgeReturnReset();
    }
    MCDNativeBadgeOwner=nil;MCDNativeBadgeWindow=nil;MCDNativeBadgeOwnerTable=nil;MCDNativeBadgeEarned=nil;MCDNativeBadgeSelected=nil;
    MCDNativeBadgeOwnerTabs=nil;MCDNativeBadgeOwnerHome=nil;MCDNativeBadgeEndpointParked=NO;
    MCDNativeBadgeProofAttemptCard=nil;MCDNativeBadgeProofAttemptMaterial=nil;MCDNativeBadgeProofWaitUntil=0;MCDNativeBadgeProofRetryScheduled=NO;
    MCDNativeBadgeImages=nil;MCDNativeBadgeScenes=nil;MCDNativeBadgeSamples=nil;
    MCDNativeBadgeOrder=nil;MCDNativeBadgeSceneOrder=nil;MCDNativeBadgeFailedScenes=nil;
    MCDNativeBadgeLastDetail=nil;MCDNativeBadgeLastDetailMaterial=nil;MCDNativeBadgeTriedDetail=NO;
    MCDNativeBadgeFirstUsableSelected=NO;MCDNativeBadgeLastHarvest=0;MCDNativeBadgeUpdateFinding();
}
static void MCDNativeBadgePreviewForget(void){MCDNativeBadgeForget(NO);}
// Fixed reason labels; preserve the last actual cleanup instead of
// overwriting it on subsequent refreshes without an active session.
static void MCDNativeBadgeForgetWithReason(NSString *reason){
    BOOL hadSession=MCDNativeBadgeOwner||MCDNativeBadgeEarned.count||MCDNativeBadgeSelected||WideArtHasNativePreview;
    MCDNativeBadgePreviewForget();
    if(hadSession)MCDNativeBadgeResetStage=reason;
}
// Scope: this retained Mine root, native exact direct badge wall and its
// exact badge detail only. Unknown pages/identity loss/background clear the
// authentication-session-local graphics. No account token/ID is read.
static BOOL MCDNativeBadgeRootScope(UIWindow *w,UIViewController *root){
    UITabBarController *tabs=MCDRetainedTabRoots;
    return MCDNativeBadgePreviewEnabled&&WideWanted()&&NSThread.isMainThread&&w&&w==MCDRetainedRootWindow&&
        root&&root==MCDRetainedMineRoot&&w.isKeyWindow&&!w.hidden&&w.windowLevel==UIWindowLevelNormal&&
        w.windowScene.activationState==UISceneActivationStateForegroundActive&&
        UIApplication.sharedApplication.applicationState==UIApplicationStateActive&&
        !MCDArmed&&!MCDKeyboard&&!MCDMenuPending&&!MCDSettings.presentingViewController&&
        !MCDSettings.isBeingPresented&&!MCDSettings.isBeingDismissed&&!root.presentedViewController&&
        !UIAccessibilityIsVoiceOverRunning()&&!UIAccessibilityIsSwitchControlRunning()&&
        tabs&&!tabs.presentedViewController&&MCDRetainedFullTabProof(tabs)&&tabs.selectedIndex==tabs.viewControllers.count-1&&
        tabs.selectedViewController==MCDRetainedMineContainer&&MCDFirstTabRoot(MCDRetainedMineContainer)==root&&
        !MCDSensitiveController(root)&&!MCD60AccountBoundary(root);
}
// Only the two original root endpoints may park the *same* foreground
// account session. Unknown child/modal/keyboard/background/rebind still
// clears every graphic; no account identifier or credential is read.
static BOOL MCDNativeBadgeEndpointProof(UIWindow *w,UIViewController *root,UIViewController *actual){
    UITabBarController *tabs=MCDRetainedTabRoots;UIViewController *home=MCDRetainedHomeRoot;
    UITableView *table=MCDNativeBadgeOwnerTable;
    if(!MCDNativeBadgePreviewEnabled||!WideWanted()||!NSThread.isMainThread||
       !root||root!=MCDRetainedMineRoot||root!=MCDNativeBadgeOwner||!home||home!=MCDNativeBadgeOwnerHome||
       !w||w!=MCDNativeBadgeWindow||w!=MCDRetainedRootWindow||!w.isKeyWindow||w.hidden||w.windowLevel!=UIWindowLevelNormal||
       w.windowScene.activationState!=UISceneActivationStateForegroundActive||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
       MCDArmed||MCDKeyboard||MCDMenuPending||MCDSettings.presentingViewController||MCDSettings.isBeingPresented||MCDSettings.isBeingDismissed||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning()||
       !tabs||tabs!=MCDNativeBadgeOwnerTabs||tabs.viewIfLoaded.window!=w||tabs.presentedViewController||!MCDRetainedFullTabProof(tabs)||
       root.presentedViewController||home.presentedViewController||
       MCDSensitiveController(root)||MCDSensitiveController(home)||MCD60AccountBoundary(root)||MCD60AccountBoundary(home)||
       !table||table!=MCDMineScopedTable||MCDMineNativeTablePointer(root,NULL)!=table||!MCDMineScopedIdentity(table)||
       !MCDInside(table,root.viewIfLoaded)||!table.superview||
       (table.window&&table.window!=w)||(root.viewIfLoaded.window&&root.viewIfLoaded.window!=w))return NO;
    NSUInteger n=tabs.viewControllers.count,i=tabs.selectedIndex;
    if((n!=4&&n!=5)||(i!=0&&i!=n-1)||
       tabs.viewControllers.firstObject!=MCDRetainedHomeContainer||tabs.viewControllers.lastObject!=MCDRetainedMineContainer||
       MCDFirstTabRoot(MCDRetainedHomeContainer)!=home||MCDFirstTabRoot(MCDRetainedMineContainer)!=root||
       tabs.selectedViewController!=(i==0?MCDRetainedHomeContainer:MCDRetainedMineContainer))return NO;
    if(actual!=home&&actual!=root)return NO;
    UIViewController *selected=i==0?home:root;
    if(actual!=selected&&!tabs.transitionCoordinator&&!MCDGuardLink)return NO;
    // Refuse any pushed child on either native endpoint or the retained
    // outer anchor, even where the old root is visually transitioning.
    for(UIViewController *container in @[MCDRetainedHomeContainer,MCDRetainedMineContainer]){
        if(container.presentedViewController)return NO;
        if([container isKindOfClass:UINavigationController.class]){
            UINavigationController *nav=(UINavigationController *)container;
            if(nav.viewControllers.count!=1||nav.topViewController!=MCDFirstTabRoot(container))return NO;
        }
    }
    if(MCDRetainedOuterNav&&(!MCDRetainedOuterEntry||MCDRetainedOuterNav.topViewController!=MCDRetainedOuterEntry||MCDRetainedOuterNav.presentedViewController))return NO;
    return YES;
}
static void MCDNativeBadgeParkEndpoint(void){
    if(!MCDNativeBadgeEndpointParked){
        MCDNativeBadgeEndpointParked=YES;MCDNativeBadgeResetStage=@"X7 同根页暂存";
        MCDNativeBadgeProofAttemptCard=nil;MCDNativeBadgeProofAttemptMaterial=nil;MCDNativeBadgeProofWaitUntil=0;MCDNativeBadgeProofRetryScheduled=NO;
    }
    if(MCDNativeBadgeView||MCDNativeBadgePan||MCDNativeBadgeGestureCard)MCDNativeBadgePreviewDetach();
}
static BOOL MCDNativeBadgeHoldSamePreviewArt(UIView *card){
    UIWindow *w=MCDNativeBadgeWindow;
    UIViewController *actual=w?MCDTop(w.rootViewController):nil;
    UITableView *table=MCDNativeBadgeOwnerTable;
    // Do not reassign pixels or attach a view on the other endpoint.
    // Only preserve an already installed decoration on its exact owner.
    return card&&card==WideArtCard&&card==WideCards.firstObject&&WideStyle!=0&&WideArtMode==WideStyle&&WideArtHasNativePreview&&
        WideArtNativeEpoch==MCDNativeBadgeArtEpoch()&&WideArt.superlayer==card.superview.layer&&
        table&&MCDTableForCell(WideCell)==table&&MCDInside(card,table)&&
        MCDNativeBadgeEndpointProof(w,MCDNativeBadgeOwner,actual);
}
static BOOL MCDNativeBadgeSnapshotOnly(UITableView *table){
    // Do not show the old neutral gray body placeholder on resume when
    // the user chose native badge preview; only a real proven snapshot.
    return MCDNativeBadgePreviewEnabled&&WideWanted()&&table&&table==MCDMineScopedTable;
}
static int MCDNativeBadgeRoute(UIWindow *w,UIViewController *actual){
    UIViewController *root=MCDRetainedMineRoot;if(!MCDNativeBadgeRootScope(w,root)||!actual||MCDSensitiveController(actual)||MCD60AccountBoundary(actual))return 0;
    if(actual==root&&root.viewIfLoaded.window==w)return 1;
    Class wall=MCDExactAppClass(@"MCDBadgeViewController",UIViewController.class);
    Class detail=MCDExactAppClass(@"MCDBadgeDetailViewController",UIViewController.class);
    int kind=wall&&object_getClass(actual)==wall?2:(detail&&object_getClass(actual)==detail?3:0);
    UINavigationController *nav=actual.navigationController;
    if(!kind||!nav||nav.topViewController!=actual||nav.presentedViewController||actual.presentedViewController)return 0;
    UIViewController *anchor=nil;
    if(nav==MCDRetainedOuterNav&&MCDRetainedOuterEntry&&MCDControllerContainedBy(MCDRetainedTabRoots,MCDRetainedOuterEntry))anchor=MCDRetainedOuterEntry;
    else if(nav==MCDRetainedMineContainer&&root.navigationController==nav&&nav.viewControllers.firstObject==root)anchor=root;
    NSArray *stack=nav.viewControllers;NSUInteger idx=anchor?[stack indexOfObjectIdenticalTo:anchor]:NSNotFound;
    if(idx==NSNotFound||idx+(NSUInteger)kind!=stack.count||object_getClass(stack[idx+1])!=wall)return 0;
    return kind;
}
static BOOL MCDNativeBadgeUsableScene(NSString *key){
    return key&&[MCDNativeBadgeEarned containsObject:key]&&MCDNativeBadgeImages[key]&&
        MCDNativeBadgeScenes[key]&&![MCDNativeBadgeFailedScenes containsObject:key];
}
static void MCDNativeBadgeSelectDefault(void){
    BOOL selectedImage=MCDNativeBadgeSelected&&[MCDNativeBadgeEarned containsObject:MCDNativeBadgeSelected]&&MCDNativeBadgeImages[MCDNativeBadgeSelected];
    if(selectedImage&&MCDNativeBadgeUsableScene(MCDNativeBadgeSelected)){
        MCDNativeBadgeFirstUsableSelected=YES;return;
    }
    // The first usable scene needs both resources, in either arrival order.
    // Subsequent user choices are preserved until the session is cleared.
    if(selectedImage&&MCDNativeBadgeFirstUsableSelected)return;
    for(NSString *key in MCDNativeBadgeOrder){
        if(MCDNativeBadgeUsableScene(key)){
            MCDNativeBadgeFirstUsableSelected=YES;
            MCDNativeBadgeSelected=key;MCDNativeBadgeClearSettled();MCDNativeBadgeInvalidateBodyCaches();WideNeedsPaint=YES;return;
        }
    }
    if(!selectedImage)MCDNativeBadgeSelected=nil;
}
static void MCDNativeBadgePrune(NSArray<NSString *> *order,NSSet<NSString *> *earned){
    if(!MCDNativeBadgeImages)MCDNativeBadgeImages=[NSMutableDictionary dictionary];
    if(!MCDNativeBadgeScenes)MCDNativeBadgeScenes=[NSMutableDictionary dictionary];
    if(!MCDNativeBadgeFailedScenes)MCDNativeBadgeFailedScenes=[NSMutableSet set];
    if(!MCDNativeBadgeSceneOrder)MCDNativeBadgeSceneOrder=[NSMutableArray array];
    for(NSString *key in MCDNativeBadgeImages.allKeys)if(![earned containsObject:key])[MCDNativeBadgeImages removeObjectForKey:key];
    for(NSString *key in MCDNativeBadgeScenes.allKeys)if(![earned containsObject:key]){
        [MCDNativeBadgeScenes removeObjectForKey:key];[MCDNativeBadgeSceneOrder removeObject:key];[MCDNativeBadgeFailedScenes removeObject:key];
    }
    MCDNativeBadgeEarned=[earned copy];MCDNativeBadgeOrder=[order mutableCopy];
    if(MCDNativeBadgeSelected&&![earned containsObject:MCDNativeBadgeSelected]){
        MCDNativeBadgeSelected=nil;MCDNativeBadgeClearSettled();++MCDNativeBadgeArtGeneration;
        MCDNativeBadgeDropRenderer();
        if(WideArtHasNativePreview){WideUndress();WideNeedsPaint=YES;}
        MCDMineShieldResetState();MCDBadgeReturnReset();
    }
}
// Native exact library model only. Same material can repeat in native
// aggregate/category tabs; consistent status is deduplicated, conflict
// invalidates that material (never promote locked to unlocked).
// A tab is created before its badgeInfoList is fetched. The verified
// native buildData:badgeInfoList: sets ONLY the current tab's list.
// Distinguish a typed nil object from a missing/wrong ivar: explicit
// metadata proof is required before skipping an inactive lazy tab.
static BOOL MCDNativeBadgeCatalogIvar(Class cls,const char *name,const char *encoding){
    Ivar ivar=cls?class_getInstanceVariable(cls,name):NULL;
    const char *type=ivar?ivar_getTypeEncoding(ivar):NULL;
    return type&&strcmp(type,encoding)==0;
}
static BOOL MCDNativeBadgeCatalog(UIView *library,NSArray **orderOut,NSSet **earnedOut,BOOL *currentPendingOut){
    Class cls=MCDExactAppClass(@"MCDBadgeLibraryView",UIView.class);
    Class tabCls=MCDExactAppClass(@"MCDBadgeTabInfo",NSObject.class),infoCls=MCDExactAppClass(@"MCDBadgeInfo",NSObject.class);
    MCDNativeBadgeWallStage=@"W4a 目录类型";
    if(!cls||object_getClass(library)!=cls||!tabCls||!infoCls||
       !MCDNativeBadgeCatalogIvar(cls,"_badgeTabList","@\"NSArray\"")||
       !MCDNativeBadgeCatalogIvar(tabCls,"_badgeInfoList","@\"NSArray\"")||
       !MCDNativeBadgeCatalogIvar(infoCls,"_materialCode","@\"NSString\"")||
       !MCDNativeBadgeCatalogIvar(infoCls,"_unlocked","B"))return NO;
    NSArray *tabs=MCDReadExactObjectIvar(library,cls,"_badgeTabList","@\"NSArray\"");
    if(!tabs){MCDNativeBadgeWallStage=@"W4b 等待目录";return NO;}
    if(![tabs isKindOfClass:NSArray.class]||tabs.count>80){MCDNativeBadgeWallStage=@"W4c 目录容量";return NO;}
    long long current=-1;
    if(!MCDNativeBadgeReadScalar(library,cls,"_currentTabIndex","q",&current,sizeof(current))||
       current<0||(unsigned long long)current>=tabs.count){MCDNativeBadgeWallStage=@"W4d 当前分类";return NO;}
    NSMutableDictionary *flags=[NSMutableDictionary dictionary];NSMutableArray *order=[NSMutableArray array];
    NSUInteger rows=0,index=0,loaded=0;BOOL currentPending=NO;
    for(id tab in tabs){
        if(object_getClass(tab)!=tabCls){MCDNativeBadgeWallStage=@"W4e 分类模型";return NO;}
        NSArray *items=MCDReadExactObjectIvar(tab,tabCls,"_badgeInfoList","@\"NSArray\"");
        BOOL active=index++==(NSUInteger)current;
        // _badgeInfoList is nil by default until a category is naturally
        // fetched; this is absence of evidence, NEVER evidence of ownership.
        if(!items){if(active)currentPending=YES;continue;}
        if(![items isKindOfClass:NSArray.class]||items.count>800||rows+items.count>3000){
            MCDNativeBadgeWallStage=@"W4g 分类容量";return NO;
        }
        ++loaded;rows+=items.count;
        for(id entry in items){
            if(object_getClass(entry)!=infoCls){MCDNativeBadgeWallStage=@"W4h 徽章模型";return NO;}
            BOOL on=NO;
            NSString *key=MCDReadExactObjectIvar(entry,infoCls,"_materialCode","@\"NSString\"");
            if(!MCDNativeBadgeMaterial(key))continue;
            if(!MCDNativeBadgeUnlocked(entry,infoCls,&on)){MCDNativeBadgeWallStage=@"W4i 点亮状态";return NO;}
            key=[key copy];NSUInteger mask=[flags[key] unsignedIntegerValue];if(!mask)[order addObject:key];
            flags[key]=@(mask|(on?1:2));
        }
    }
    // During a tab switch the previously fetched categories remain in
    // the same native tab array. Recompute from those currently present
    // rather than carrying our stale snapshot or requiring current loaded.
    if(!loaded){MCDNativeBadgeWallStage=@"W4f 等待分类数据";return NO;}
    NSMutableArray *filtered=[NSMutableArray array];
    for(NSString *key in order)if([flags[key] unsignedIntegerValue]==1)[filtered addObject:key];
    *orderOut=filtered;*earnedOut=[NSSet setWithArray:filtered];*currentPendingOut=currentPending;return YES;
}
static void MCDNativeBadgeFindViews(UIView *v,UIWindow *w,Class lib,Class card,NSMutableArray *libs,NSMutableArray *cards,unsigned depth,NSUInteger *budget){
    if(!v||!*budget||depth>36||!MCDLive(v,w)||MCDSkipText(v))return;--*budget;
    if(object_getClass(v)==lib)[libs addObject:v];
    if(object_getClass(v)==card&&CGRectIntersectsRect(MCDRect(v,w),w.bounds)){[cards addObject:v];return;}
    for(UIView *child in v.subviews)MCDNativeBadgeFindViews(child,w,lib,card,libs,cards,depth+1,budget);
}
static UIImage *MCDNativeBadgeThumbnail(UIImage *image){
    CGFloat w=image.size.width,h=image.size.height;
    if(!image.CGImage||!isfinite(w)||!isfinite(h)||w<20||h<20||w>1024||h>1024||
       !isfinite(image.scale)||image.scale<1||image.scale>4||w*image.scale>4096||h*image.scale>4096)return nil;
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat defaultFormat];format.opaque=NO;format.scale=1;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(112,112) format:format];
    return [renderer imageWithActions:^(__unused UIGraphicsImageRendererContext *ctx){
        CGFloat k=112/MAX(w,h);[image drawInRect:CGRectMake((112-w*k)/2,(112-h*k)/2,w*k,h*k)];
    }];
}
static void MCDNativeBadgeHarvestWall(UIWindow *w,UIViewController *wall){
    Class libCls=MCDExactAppClass(@"MCDBadgeLibraryView",UIView.class),cardCls=MCDExactAppClass(@"MCDBadgeLibraryInfoView",UIView.class);
    if(!libCls||!cardCls){MCDNativeBadgeWallStage=@"W1 组件类型";return;}
    NSMutableArray *libs=[NSMutableArray array],*cards=[NSMutableArray array];NSUInteger budget=3500;
    MCDNativeBadgeFindViews(wall.viewIfLoaded,w,libCls,cardCls,libs,cards,0,&budget);
    if(!budget||libs.count>1){MCDNativeBadgeWallStage=@"W2 扫描范围";MCDNativeBadgePrune(@[],[NSSet set]);MCDNativeBadgeUpdateFinding();return;}
    if(!libs.count){if(!MCDNativeBadgeEarned.count)MCDNativeBadgeWallStage=@"W3 未打开徽章库";return;} // closed library; stay in this already proven native session
    UIView *library=libs.firstObject;NSArray *order=nil;NSSet *earned=nil;BOOL currentPending=NO;
    if(!MCDNativeBadgeCatalog(library,&order,&earned,&currentPending)){MCDNativeBadgePrune(@[],[NSSet set]);MCDNativeBadgeUpdateFinding();return;}
    MCDNativeBadgePrune(order,earned);
    if(!MCDNativeBadgeSamples)MCDNativeBadgeSamples=[NSMapTable weakToStrongObjectsMapTable];
    Class infoCls=NSClassFromString(@"MCDBadgeInfo");
    CFTimeInterval now=CACurrentMediaTime();
    for(UIView *card in cards){
        if(!MCDInside(card,library))continue;
        id model=MCDReadExactObjectIvar(card,cardCls,"_badgeInfo","@\"MCDBadgeInfo\"");
        NSString *key=MCDReadExactObjectIvar(model,infoCls,"_materialCode","@\"NSString\"");
        UIImageView *iv=MCDReadExactObjectIvar(card,cardCls,"_imgView","@\"UIImageView\"");
        BOOL unlocked=NO;UIImage *image=[iv isKindOfClass:UIImageView.class]?iv.image:nil;
        if(!MCDNativeBadgeMaterial(key)||![earned containsObject:key]||!MCDNativeBadgeUnlocked(model,infoCls,&unlocked)||!unlocked||
           ![iv isKindOfClass:UIImageView.class]||!MCDInside(iv,card)||!MCDLive(iv,w)||!image||
           MCDNativeBadgeImages.count>=MCDNativeBadgeMaxImages){
            [MCDNativeBadgeSamples removeObjectForKey:card];continue;
        }
        // Native reused view must keep the same exact model AND image for
        // two observed foreground samples. Tokens are local, never logged.
        MCDLab66BadgeImageSample *sample=[MCDNativeBadgeSamples objectForKey:card];
        if(!sample){
            sample=[MCDLab66BadgeImageSample new];sample.model=model;sample.image=image;sample.time=now;
            [MCDNativeBadgeSamples setObject:sample forKey:card];continue;
        }
        if(sample.model!=model){
            sample.awaitingNewImage=sample.image==image;sample.model=model;sample.image=image;sample.time=now;continue;
        }
        if(sample.image!=image){sample.awaitingNewImage=NO;sample.image=image;sample.time=now;continue;}
        // If a reused card's new model still shows the old image, wait for
        // a real image reassignment. No pointer values or objects exported.
        if(sample.awaitingNewImage||now-sample.time<.35||MCDNativeBadgeImages[key])continue;
        UIImage *thumbnail=MCDNativeBadgeThumbnail(image);
        if(thumbnail)MCDNativeBadgeImages[key]=thumbnail;
    }
    MCDNativeBadgeSelectDefault();MCDNativeBadgeUpdateFinding();
    MCDNativeBadgeWallStage=currentPending?@"W7a 已采集旧分类/等待当前分类":(!earned.count?@"W5 无通过校验的已拥有徽章":(!MCDNativeBadgeImages.count?@"W6 等待原生图片":@"W7 已采集"));
}

// ---- Independent, local SceneKit copy. No native renderer or URL loader. ----
#include "MCDBadgeGeometryPolicy.h"
#include "MCDBadgeMaterialPolicy.h"
typedef struct {
    NSUInteger nodes,materials,bytes,textureBytes;
    __unsafe_unretained SCNNode *sourceModel;
    __unsafe_unretained SCNNode *sourceCamera;
    __unsafe_unretained SCNNode *copyModel;
    __unsafe_unretained SCNNode *copyCamera;
} MCDNativeBadgeCopyState;
static BOOL MCDNativeBadgeSystemSceneObject(id o,Class base){
    return o&&[o isKindOfClass:base]&&[NSBundle bundleForClass:object_getClass(o)]==[NSBundle bundleForClass:base];
}
static BOOL MCDNativeBadgeCharge(NSUInteger *spent,NSUInteger bytes,NSUInteger limit){
    if(bytes>limit||*spent>limit-bytes)return NO;*spent+=bytes;return YES;
}
static BOOL MCDNativeBadgeMatrixSafe(SCNMatrix4 m);
// The original app GLTFSCNSceneSource supplies CGImageRef for standard
// and WebP textures, not exclusively UIImage. Match the actual runtime
// CGImage class from a locally created one-pixel image before CF type
// inspection; never probe an arbitrary app object as a CF object.
static CGImageRef MCDNativeBadgeDirectCGImage(id value){
    static Class imageClass=Nil;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        CGColorSpaceRef color=CGColorSpaceCreateDeviceRGB();
        CGContextRef ctx=color?CGBitmapContextCreate(NULL,1,1,8,4,color,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big):NULL;
        if(color)CGColorSpaceRelease(color);
        if(!ctx)return;
        CGImageRef image=CGBitmapContextCreateImage(ctx);
        CGContextRelease(ctx);
        if(image){imageClass=object_getClass((__bridge id)image);CGImageRelease(image);}
    });
    if(!imageClass||object_getClass(value)!=imageClass)return NULL;
    CFTypeRef type=(__bridge CFTypeRef)value;
    return CFGetTypeID(type)==CGImageGetTypeID()?(CGImageRef)type:NULL;
}
#include "MCDBadgeMaterialNative.inc"
static BOOL MCDNativeBadgeCopyTexture(id value,MCDNativeBadgeCopyState *state,id *out){
    *out=nil;if(!value)return YES;
    if([value isKindOfClass:NSNumber.class]){*out=[value copy];return YES;}
    if([value isKindOfClass:UIColor.class]){
        CGColorRef cg=[(UIColor *)value CGColor];if(!cg)return NO;
        *out=[UIColor colorWithCGColor:cg];return *out!=nil;
    }
    CGColorRef nativeColor=MCDNativeBadgeDirectCGColor(value);
    if(nativeColor)return MCDNativeBadgeCopyCGColor(nativeColor,out);
    CGImageRef source=NULL;
    BOOL nativeCGImage=NO;
    if([value isKindOfClass:UIImage.class]){
        UIImage *im=value;if(im.imageOrientation!=UIImageOrientationUp)return NO;source=im.CGImage;
    }else{
        source=MCDNativeBadgeDirectCGImage(value);nativeCGImage=source!=NULL;
    }
    if(!source)return NO;
    size_t w=CGImageGetWidth(source),h=CGImageGetHeight(source);
    if(!w||!h||w>4096||h>4096)return NO;
    // Native geometry is displayed in a ~200 px render surface. Bound
    // each real texture at 512 px instead of retaining its 2K/4K native
    // render allocation. Preserve color space where supported.
    CGFloat scale=MIN(1.0,512.0/MAX(w,h));
    size_t cw=MAX(1,(size_t)llround(w*scale)),ch=MAX(1,(size_t)llround(h*scale));
    if(!MCDNativeBadgeCharge(&state->textureBytes,cw*ch*4,10*1024*1024))return NO;
    CGColorSpaceRef color=CGImageGetColorSpace(source),owned=NULL;
    if(!color||CGColorSpaceGetModel(color)!=kCGColorSpaceModelRGB){owned=CGColorSpaceCreateDeviceRGB();color=owned;}
    CGContextRef ctx=color?CGBitmapContextCreate(NULL,cw,ch,8,cw*4,color,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big):NULL;
    if(owned)CGColorSpaceRelease(owned);
    if(!ctx)return NO;
    CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
    CGContextDrawImage(ctx,CGRectMake(0,0,cw,ch),source);
    CGImageRef copy=CGBitmapContextCreateImage(ctx);CGContextRelease(ctx);
    if(!copy)return NO;
    // Return the same supported type, from our bounded independent pixels.
    if(nativeCGImage){*out=CFBridgingRelease(copy);return *out!=nil;}
    UIImage *image=[UIImage imageWithCGImage:copy];CGImageRelease(copy);*out=image;return image!=nil;
    // No URL/string/file/AVPlayer/Metal mutable texture/material scene.
}
static BOOL MCDNativeBadgeCopyProperty(SCNMaterialProperty *from,SCNMaterialProperty *to,MCDNativeBadgeCopyState *state){
    id texture=nil;if(!isfinite(from.intensity)||!MCDNativeBadgeMatrixSafe(from.contentsTransform)||!MCDNativeBadgeCopyTexture(from.contents,state,&texture))return NO;
    to.contents=texture;to.intensity=from.intensity;to.mappingChannel=from.mappingChannel;
    to.wrapS=from.wrapS;to.wrapT=from.wrapT;to.minificationFilter=from.minificationFilter;
    to.magnificationFilter=from.magnificationFilter;to.mipFilter=from.mipFilter;
    to.maxAnisotropy=from.maxAnisotropy;to.contentsTransform=from.contentsTransform;
    // glTF packs metalness/roughness/AO into specific color channels.
    // Losing the original component mask changes the material visually.
    to.textureComponents=from.textureComponents;
    return YES;
}
static SCNMaterial *MCDNativeBadgeCopyMaterial(SCNMaterial *m,MCDNativeBadgeCopyState *state){
    MCDNativeBadgeCopyStage=@"C6m1 材质对象或预算";
    if(!MCDNativeBadgeSystemSceneObject(m,SCNMaterial.class)||m.program||++state->materials>120)return nil;
    MCDNativeBadgeCopyStage=@"C6m2 光照模型";
    if(![@[SCNLightingModelPhysicallyBased,SCNLightingModelBlinn,SCNLightingModelPhong,SCNLightingModelLambert,SCNLightingModelConstant] containsObject:m.lightingModelName?:@""])return nil;
    SCNMaterial *n=[SCNMaterial material];n.lightingModelName=m.lightingModelName;n.doubleSided=m.doubleSided;
    MCDNativeBadgeCopyStage=@"C6m3 固定材质着色器";
    if(!MCDNativeBadgeCopyMaterialShaders(m,n))return nil;
    n.locksAmbientWithDiffuse=m.locksAmbientWithDiffuse;
    n.blendMode=m.blendMode;n.cullMode=m.cullMode;n.transparency=m.transparency;n.transparencyMode=m.transparencyMode;
    n.readsFromDepthBuffer=m.readsFromDepthBuffer;n.writesToDepthBuffer=m.writesToDepthBuffer;
    n.colorBufferWriteMask=m.colorBufferWriteMask;n.fillMode=m.fillMode;n.shininess=m.shininess;n.fresnelExponent=m.fresnelExponent;
    SCNMaterialProperty *src[]={m.diffuse,m.ambient,m.specular,m.emission,m.transparent,m.reflective,m.multiply,m.normal,m.displacement,m.ambientOcclusion,m.selfIllumination,m.metalness,m.roughness,m.clearCoat,m.clearCoatRoughness};
    SCNMaterialProperty *dst[]={n.diffuse,n.ambient,n.specular,n.emission,n.transparent,n.reflective,n.multiply,n.normal,n.displacement,n.ambientOcclusion,n.selfIllumination,n.metalness,n.roughness,n.clearCoat,n.clearCoatRoughness};
    for(NSUInteger i=0;i<sizeof(src)/sizeof(src[0]);i++)if(!MCDNativeBadgeCopyProperty(src[i],dst[i],state)){MCDNativeBadgeCopyStage=@"C6t 普通贴图格式或预算";return nil;}
    return n;
}
static BOOL MCDNativeBadgeVertexBytes(NSUInteger length,NSInteger count,NSInteger components,NSInteger bytes,NSInteger offset,NSInteger stride){
    if(!length||count<=0||count>250000||components<1||components>4||
       (bytes!=1&&bytes!=2&&bytes!=4&&bytes!=8)||offset<0||stride<components*bytes)return NO;
    NSUInteger unit=(NSUInteger)(components*bytes),start=(NSUInteger)offset,step=(NSUInteger)stride;
    return start<=length&&unit<=length-start&&(NSUInteger)(count-1)<=(length-start-unit)/step;
}
static SCNGeometry *MCDNativeBadgeCopyGeometry(SCNGeometry *g,MCDNativeBadgeCopyState *state){
    MCDNativeBadgeCopyStage=@"C6g1 几何对象或结构";
    if(!MCDNativeBadgeSystemSceneObject(g,SCNGeometry.class)||g.program||g.shaderModifiers.count||g.levelsOfDetail.count)return nil;
    NSArray<SCNGeometrySource *> *sources=g.geometrySources;
    NSArray<SCNGeometryElement *> *elements=g.geometryElements;
    if(sources.count>16||!sources.count||elements.count>32||!elements.count||
       !g.materials.count||g.materials.count>16)return nil;
    NSMutableArray *newSources=[NSMutableArray array],*newElements=[NSMutableArray array];
    NSInteger vertices=0;
    for(SCNGeometrySource *src in sources){
        MCDNativeBadgeCopyStage=@"C6g2 顶点数据";
        NSData *raw=src.data;NSString *semantic=src.semantic;
        if(![raw isKindOfClass:NSData.class]||!raw.bytes)return nil;
        MCDNativeBadgeCopyStage=@"C6g3 顶点格式";
        if(![@[SCNGeometrySourceSemanticVertex,SCNGeometrySourceSemanticNormal,SCNGeometrySourceSemanticColor,
            SCNGeometrySourceSemanticTexcoord,SCNGeometrySourceSemanticTangent] containsObject:semantic?:@""]||
           !MCDNativeBadgeVertexBytes(raw.length,src.vectorCount,src.componentsPerVector,src.bytesPerComponent,src.dataOffset,src.dataStride))return nil;
        MCDNativeBadgeCopyStage=@"C6g4 几何内存预算";
        if(!MCDNativeBadgeCharge(&state->bytes,raw.length,8*1024*1024))return nil;
        MCDNativeBadgeCopyStage=@"C6g5 顶点计数";
        if([semantic isEqual:SCNGeometrySourceSemanticVertex]){
            if(vertices)return nil;vertices=src.vectorCount;
        }
        // Rebuild public source from independent byte storage; never
        // retain a mutable native renderer buffer or node reference.
        MCDNativeBadgeCopyStage=@"C6g9 重建失败";
        NSData *bytes=[NSData dataWithBytes:raw.bytes length:raw.length];
        SCNGeometrySource *copy=[SCNGeometrySource geometrySourceWithData:bytes semantic:semantic
            vectorCount:src.vectorCount floatComponents:src.floatComponents componentsPerVector:src.componentsPerVector
            bytesPerComponent:src.bytesPerComponent dataOffset:src.dataOffset dataStride:src.dataStride];
        if(!copy)return nil;[newSources addObject:copy];
    }
    MCDNativeBadgeCopyStage=@"C6g5 顶点计数";
    if(!vertices)return nil;
    for(SCNGeometrySource *src in sources)if(src.vectorCount!=vertices)return nil;
    for(SCNGeometryElement *el in elements){
        MCDNativeBadgeCopyStage=@"C6g6 索引格式";
        NSData *raw=el.data;NSInteger pc=el.primitiveCount,b=el.bytesPerIndex;
        if(![raw isKindOfClass:NSData.class]||!raw.bytes)return nil;
        if(pc<=0||pc>250000||(b!=1&&b!=2&&b!=4))return nil;
        NSUInteger count=0;
        if(el.primitiveType==SCNGeometryPrimitiveTypeTriangles)count=(NSUInteger)pc*3;
        else if(el.primitiveType==SCNGeometryPrimitiveTypeTriangleStrip)count=(NSUInteger)pc+2;
        else return nil;
        NSRange range=el.primitiveRange;
        if(count>raw.length/(NSUInteger)b)return nil;
        // GLTFKit2 constructs elements with the default range and does not
        // set primitiveRange. NSNotFound/0 means render all, not invalid.
        MCDNativeBadgeCopyStage=@"C6g7 绘制范围";
        if(!MCDBadgePrimitiveRangeValid(range.location,range.length,(NSUInteger)pc,NSNotFound))return nil;
        MCDNativeBadgeCopyStage=@"C6g4 几何内存预算";
        if(!MCDNativeBadgeCharge(&state->bytes,raw.length,8*1024*1024))return nil;
        // Reject out-of-bounds indices before constructing a new Metal mesh.
        MCDNativeBadgeCopyStage=@"C6g8 索引越界";
        const uint8_t *data=raw.bytes;
        for(NSUInteger i=0;i<count;i++){
            uint32_t index=0;memcpy(&index,data+i*b,(size_t)b);
            if(index>=(NSUInteger)vertices)return nil;
        }
        MCDNativeBadgeCopyStage=@"C6g9 重建失败";
        NSData *bytes=[NSData dataWithBytes:raw.bytes length:raw.length];
        SCNGeometryElement *copy=[SCNGeometryElement geometryElementWithData:bytes primitiveType:el.primitiveType primitiveCount:pc bytesPerIndex:b];
        if(!copy)return nil;
        // Leave Apple's default full-element sentinel on the fresh copy;
        // apply only a validated explicit range.
        if(!MCDBadgePrimitiveRangeIsFull(range.location,range.length,NSNotFound))copy.primitiveRange=range;
        [newElements addObject:copy];
    }
    NSMutableArray *materials=[NSMutableArray array];
    for(SCNMaterial *m in g.materials){MCDNativeBadgeCopyStage=@"C6m 材质结构";SCNMaterial *copy=MCDNativeBadgeCopyMaterial(m,state);if(!copy)return nil;[materials addObject:copy];}
    MCDNativeBadgeCopyStage=@"C6g9 重建失败";
    SCNGeometry *copy=[SCNGeometry geometryWithSources:newSources elements:newElements];
    copy.materials=materials;return copy;
}
static BOOL MCDNativeBadgeMatrixSafe(SCNMatrix4 m){
    const CGFloat f[]={m.m11,m.m12,m.m13,m.m14,m.m21,m.m22,m.m23,m.m24,m.m31,m.m32,m.m33,m.m34,m.m41,m.m42,m.m43,m.m44};
    for(NSUInteger i=0;i<16;i++)if(!isfinite(f[i])||fabs(f[i])>100000)return NO;
    return YES;
}
static BOOL MCDNativeBadgeCopyNode(SCNNode *source,SCNNode *dest,MCDNativeBadgeCopyState *state,unsigned depth){
    if(!MCDNativeBadgeSystemSceneObject(source,SCNNode.class)||depth>18||++state->nodes>MCDNativeBadgeMaxNodes||
       source.skinner||source.morpher||source.constraints.count||source.particleSystems.count||source.physicsBody||
       source.physicsField||source.audioPlayers.count||source.rendererDelegate||source.filters.count||source.hasActions||
       (source!=state->sourceModel&&source.animationKeys.count)||
       !isfinite(source.opacity)||source.opacity<0||source.opacity>1||
       !MCDNativeBadgeMatrixSafe(source.transform)||!MCDNativeBadgeMatrixSafe(source.pivot))return NO;
    dest.transform=source.transform;dest.pivot=source.pivot;dest.hidden=source.hidden;
    dest.opacity=source.opacity;dest.renderingOrder=source.renderingOrder;dest.categoryBitMask=source.categoryBitMask;
    if(source==state->sourceModel)state->copyModel=dest;
    if(source==state->sourceCamera)state->copyCamera=dest;
    if(source.geometry){MCDNativeBadgeCopyStage=@"C6g 几何结构";SCNGeometry *g=MCDNativeBadgeCopyGeometry(source.geometry,state);if(!g)return NO;dest.geometry=g;MCDNativeBadgeCopyStage=@"C6 节点结构";}
    if(source.camera){
        SCNCamera *c=source.camera;
        if(!MCDNativeBadgeSystemSceneObject(c,SCNCamera.class)||!isfinite(c.fieldOfView)||c.fieldOfView<=0||
           c.fieldOfView>=180||!isfinite(c.zNear)||!isfinite(c.zFar)||c.zNear<=0||c.zFar<=c.zNear||
           !isfinite(c.orthographicScale)||c.orthographicScale<=0)return NO;
        // Original setupCamera creates a basic camera; no copied color
        // grading, URL, post-processing configuration or unknown callback.
        SCNCamera *camera=[SCNCamera camera];camera.projectionDirection=c.projectionDirection;
        camera.fieldOfView=c.fieldOfView;camera.usesOrthographicProjection=c.usesOrthographicProjection;
        camera.orthographicScale=c.orthographicScale;camera.zNear=c.zNear;camera.zFar=c.zFar;
        camera.automaticallyAdjustsZRange=c.automaticallyAdjustsZRange;dest.camera=camera;
    }
    if(source.light){
        SCNLight *original=source.light;id color=nil,gobo=nil;
        if(!MCDNativeBadgeSystemSceneObject(original,SCNLight.class)||original.castsShadow||
           ![@[SCNLightTypeAmbient,SCNLightTypeDirectional,SCNLightTypeOmni,SCNLightTypeSpot] containsObject:original.type?:@""]||
           !MCDNativeBadgeCopyTexture(original.color,state,&color)||!MCDNativeBadgeCopyTexture(original.gobo.contents,state,&gobo)||
           !isfinite(original.intensity)||!isfinite(original.temperature))return NO;
        SCNLight *light=[SCNLight light];light.type=original.type;light.color=color;
        light.intensity=original.intensity;light.temperature=original.temperature;
        light.attenuationStartDistance=original.attenuationStartDistance;light.attenuationEndDistance=original.attenuationEndDistance;
        light.attenuationFalloffExponent=original.attenuationFalloffExponent;light.spotInnerAngle=original.spotInnerAngle;light.spotOuterAngle=original.spotOuterAngle;
        light.categoryBitMask=original.categoryBitMask;light.gobo.contents=gobo;dest.light=light;
    }
    // New nodes only. No clone/archive, no original animation delegate,
    // action blocks, constraints, particles, audio, physics or controllers.
    for(SCNNode *child in source.childNodes){
        SCNNode *node=[SCNNode node];[dest addChildNode:node];
        if(!MCDNativeBadgeCopyNode(child,node,state,depth+1))return NO;
    }
    return YES;
}
static NSDictionary *MCDNativeBadgeCopyNativeScene(SCNView *native,SCNNode *model,SCNNode *camera){
    if(!native.scene||native.pointOfView!=camera||!model||!camera||!camera.camera){MCDNativeBadgeCopyStage=@"C1 场景或相机";return nil;}
    // Native detail is a square render surface. Do not guess a crop for
    // non-square or yet-unlaid-out model views.
    CGSize s=native.bounds.size;
    if(!isfinite(s.width)||!isfinite(s.height)||s.width<40||s.height<40||s.width/s.height<.8||s.width/s.height>1.25){MCDNativeBadgeCopyStage=@"C2 视图尺寸";return nil;}
    SCNScene *original=native.scene,*copy=[SCNScene scene];MCDNativeBadgeCopyState state={0};
    state.sourceModel=model;state.sourceCamera=camera;
    id env=original.lightingEnvironment.contents;
    // Exact bundled IBL is proven by original setupIBLEnvironment's
    // URLForResource:withExtension: call and the IPA asset. No other URL.
    if([env isKindOfClass:NSURL.class]){
        NSURL *u=env,*allowed=[NSBundle.mainBundle URLForResource:@"output_ibl" withExtension:@"ktx"];
        if(!u.isFileURL||!allowed.isFileURL||![[u.path stringByResolvingSymlinksInPath] isEqual:[allowed.path stringByResolvingSymlinksInPath]]){MCDNativeBadgeCopyStage=@"C3 环境贴图来源";return nil;}
        copy.lightingEnvironment.contents=allowed;
    }else{
        id texture=nil;if(!MCDNativeBadgeCopyTexture(env,&state,&texture)){MCDNativeBadgeCopyStage=@"C4 环境贴图格式";return nil;}copy.lightingEnvironment.contents=texture;
    }
    if(!isfinite(original.lightingEnvironment.intensity)||!MCDNativeBadgeMatrixSafe(original.lightingEnvironment.contentsTransform)){MCDNativeBadgeCopyStage=@"C5 环境字段";return nil;}
    copy.lightingEnvironment.intensity=original.lightingEnvironment.intensity;
    copy.lightingEnvironment.contentsTransform=original.lightingEnvironment.contentsTransform;
    MCDNativeBadgeCopyStage=@"C6 节点结构";
    if(!MCDNativeBadgeCopyNode(original.rootNode,copy.rootNode,&state,0))return nil;
    if(!state.copyModel||!state.copyCamera||!state.bytes){MCDNativeBadgeCopyStage=@"C7 模型为空";return nil;}
    MCDNativeBadgeCopyStage=@"C8 已复制";
    SCNNode *localModel=state.copyModel,*localCamera=state.copyCamera;
    localModel.eulerAngles=SCNVector3Make(0,0,0); // original setAsset: initial Euler
    return @{@"scene":copy,@"model":localModel,@"camera":localCamera,@"lighting":@(native.autoenablesDefaultLighting),
        @"cost":@(state.bytes+state.textureBytes)};
}
static void MCDNativeBadgeHarvestDetail(UIViewController *detail){
    Class cls=MCDExactAppClass(@"MCDBadgeDetailViewController",UIViewController.class),rendererCls=MCDExactAppClass(@"MCDBadge3DView",UIView.class);
    NSString *key=MCDReadExactObjectIvar(detail,cls,"_materialCode","@\"NSString\"");
    if(!MCDNativeBadgeMaterial(key)){MCDNativeBadgeDetailStage=@"D1 材料码格式";MCDNativeBadgeCopyStage=@"C0 未尝试";return;}
    if(![MCDNativeBadgeEarned containsObject:key]){MCDNativeBadgeDetailStage=@"D2 未证实已拥有";MCDNativeBadgeCopyStage=@"C0 未尝试";return;}
    if(MCDNativeBadgeLastDetail!=detail||![MCDNativeBadgeLastDetailMaterial isEqual:key]){
        MCDNativeBadgeTriedDetail=NO;MCDNativeBadgeLastDetail=detail;MCDNativeBadgeLastDetailMaterial=key;MCDNativeBadgeCopyStage=@"C0 未尝试";
    }
    if(MCDNativeBadgeScenes[key]){
        BOOL failed=[MCDNativeBadgeFailedScenes containsObject:key];
        MCDNativeBadgeDetailStage=failed?@"D11 模型已缓存但渲染失败":@"D10 已有本机模型";
        MCDNativeBadgeCopyStage=failed?@"C11 缓存不可渲染":@"C10 复用缓存";return;
    }
    if(MCDNativeBadgeTriedDetail)return;
    UIView *renderer=MCDReadExactObjectIvar(detail,cls,"_badge3DView","@\"MCDBadge3DView\"");
    if(!renderer||object_getClass(renderer)!=rendererCls||!MCDInside(renderer,detail.viewIfLoaded)||!MCDLive(renderer,detail.viewIfLoaded.window)){MCDNativeBadgeDetailStage=@"D3 原生3D视图";return;}
    long long frames=0;unsigned char began=0,rotating=1;
    // The original renderer's didRenderScene callback invokes native
    // badge3DViewLoadSuccess before setting hasStartedAutoRotation.
    // Read the proven typed fields; never call these native methods.
    if(!MCDNativeBadgeReadScalar(renderer,rendererCls,"_renderedFrameCount","q",&frames,sizeof(frames))||frames<3||
       !MCDNativeBadgeReadScalar(renderer,rendererCls,"_hasStartedAutoRotation","B",&began,1)||began!=1||
       !MCDNativeBadgeReadScalar(renderer,rendererCls,"_isAutoRotating","B",&rotating,1)||rotating!=0){MCDNativeBadgeDetailStage=@"D4 等待渲染/旋转完成";return;}
    SCNView *scene=MCDReadExactObjectIvar(renderer,rendererCls,"_sceneView","@\"SCNView\"");
    SCNNode *model=MCDReadExactObjectIvar(renderer,rendererCls,"_modelNode","@\"SCNNode\"");
    SCNNode *camera=MCDReadExactObjectIvar(renderer,rendererCls,"_cameraNode","@\"SCNNode\"");
    if(!MCDNativeBadgeSystemSceneObject(scene,SCNView.class)||!MCDNativeBadgeSystemSceneObject(model,SCNNode.class)||
       !MCDNativeBadgeSystemSceneObject(camera,SCNNode.class)||!MCDInside(scene,renderer)||!MCDLive(scene,detail.viewIfLoaded.window)){MCDNativeBadgeDetailStage=@"D5 SceneKit对象";return;}
    for(UIGestureRecognizer *g in scene.gestureRecognizers)
        if(g.state==UIGestureRecognizerStateBegan||g.state==UIGestureRecognizerStateChanged)return;
    MCDNativeBadgeTriedDetail=YES;MCDNativeBadgeDetailStage=@"D6 尝试复制";NSDictionary *local=nil;
    @try{local=MCDNativeBadgeCopyNativeScene(scene,model,camera);}@catch(__unused NSException *exception){local=nil;MCDNativeBadgeCopyStage=@"C9 复制异常";}
    if(!local){MCDNativeBadgeDetailStage=@"D7 复制失败";return;}
    // Limit memory to three independently copied scenes, discard oldest
    // before storing the next. No scene/disk cache survives this session.
    NSUInteger total=[local[@"cost"] unsignedIntegerValue],budget=18*1024*1024;
    for(NSDictionary *sceneCopy in MCDNativeBadgeScenes.allValues)total+=[sceneCopy[@"cost"] unsignedIntegerValue];
    while(MCDNativeBadgeSceneOrder.count&&(MCDNativeBadgeSceneOrder.count>=MCDNativeBadgeMaxScenes||total>budget)){
        NSString *old=MCDNativeBadgeSceneOrder.firstObject;
        total-=[MCDNativeBadgeScenes[old][@"cost"] unsignedIntegerValue];
        [MCDNativeBadgeSceneOrder removeObjectAtIndex:0];[MCDNativeBadgeScenes removeObjectForKey:old];[MCDNativeBadgeFailedScenes removeObject:old];
    }
    if(total>budget){MCDNativeBadgeDetailStage=@"D8 场景缓存预算";return;}
    MCDNativeBadgeDetailStage=@"D9 已取得模型";
    MCDNativeBadgeScenes[key]=local;[MCDNativeBadgeSceneOrder addObject:key];[MCDNativeBadgeFailedScenes removeObject:key];
    MCDNativeBadgeSelectDefault();MCDNativeBadgeUpdateFinding();
}

// ----- Read-only root sampling and one preview view. -----
static void MCDNativeBadgeForgetOnMineRebind(UIWindow *w,UIViewController *root,int route,NSString *reason){
    // After a settled pop, the independent no-gray window can outlive the
    // dedicated route. Only the same safe selected Mine root and window may
    // carry that scalar deadline across a table change. Never carry pixels,
    // route, account data, or re-arm/extend this existing deadline.
    CFTimeInterval neutral=(route==1&&MCDNativeBadgeOwner==root&&MCDNativeBadgeWindow==w&&
        MCDNativeBadgeRootScope(w,root))?MCDBadgeReturnNeutralDeadlineForRoot(root,w):0;
    MCDNativeBadgeForgetWithReason(reason);
    if(neutral>0)MCDBadgeReturnRestoreNeutralDeadline(root,w,neutral);
}
static void MCDNativeBadgePreviewRefresh(UIWindow *w,UIViewController *top){
    if(!NSThread.isMainThread)return;
    UIViewController *root=MCDRetainedMineRoot,*actual=w?MCDTop(w.rootViewController):nil;
    UITableView *nativeTable=MCDMineNativeTablePointer(root,NULL);
    // A legal native pop can update nav stack before replacing the actual
    // visible badge child or mounting Mine. This path is not a new account
    // or an unknown page. The independent exact-route proof checks root,
    // window, anchor, child/transition, active state and security boundaries.
    BOOL provenReturn=MCDNativeBadgePreviewEnabled&&MCDBadgeReturnRoot==root&&MCDBadgeReturnWindow==w&&
        MCDBadgeReturnGoingBack(w,root)&&(actual==root||actual==MCDBadgeReturnChild);
    if(provenReturn){
        BOOL oldOwner=MCDNativeBadgeOwner==root&&MCDNativeBadgeWindow==w;
        if(oldOwner&&(!nativeTable||nativeTable!=MCDNativeBadgeOwnerTable||
                      nativeTable!=MCDMineScopedTable||!MCDMineScopedIdentity(nativeTable))){
            // Only a strictly proven return may arm the existing interval.
            // Drop all preview and snapshot pixels before the new table can
            // appear; preserve the exact route/deadline without extending it.
            MCDBadgeReturnBeforeAppear(root);MCDNativeBadgeForget(YES);return;
        }
        if(actual!=root||root.viewIfLoaded.window!=w||
           MCDBadgeReturnCoordinator(root,MCDBadgeReturnNav,MCDBadgeReturnChild)){
            MCDNativeBadgePreviewDetach();return;
        }
    }
    int route=MCDNativeBadgeRoute(w,actual);
    if(!route){
        if(MCDNativeBadgeEndpointProof(w,root,actual)){
            MCDNativeBadgeParkEndpoint();return;
        }
        Class wall=MCDExactAppClass(@"MCDBadgeViewController",UIViewController.class);
        Class detail=MCDExactAppClass(@"MCDBadgeDetailViewController",UIViewController.class);
        if(MCDNativeBadgePreviewEnabled&&actual&&((wall&&object_getClass(actual)==wall)||(detail&&object_getClass(actual)==detail)))
            MCDNativeBadgeRouteStage=MCDNativeBadgeRootScope(w,root)?@"P1 徽章路径校验":@"P2 根页范围校验";
        NSString *reason=@"X4 路径不再匹配";
        if(MCDMenuPending||MCDSettings.presentingViewController||MCDSettings.isBeingPresented||
           MCDSettings.isBeingDismissed||root.presentedViewController)reason=@"X1 设置或模态";
        else if(!root||!w||root!=MCDNativeBadgeOwner||w!=MCDNativeBadgeWindow)reason=@"X2 根页或窗口变化";
        else if(!MCDNativeBadgeRootScope(w,root))reason=@"X3 根页范围不满足";
        MCDNativeBadgeForgetWithReason(reason);return;
    }
    if(route==2)MCDNativeBadgeRouteStage=@"P3 已进入徽章墙";
    else if(route==3)MCDNativeBadgeRouteStage=@"P4 已进入详情";
    if(!nativeTable||nativeTable!=MCDMineScopedTable||!MCDMineScopedIdentity(nativeTable)){
        if(route!=1)MCDNativeBadgeRouteStage=@"P5 原表校验";
        MCDNativeBadgeForgetOnMineRebind(w,root,route,@"X5 原表校验失败");return;
    }
    if(MCDNativeBadgeOwner!=root||MCDNativeBadgeWindow!=w||MCDNativeBadgeOwnerTable!=nativeTable||
       MCDNativeBadgeOwnerTabs!=MCDRetainedTabRoots||MCDNativeBadgeOwnerHome!=MCDRetainedHomeRoot){
        MCDNativeBadgeForgetOnMineRebind(w,root,route,@"X6 会话所有者变化");
        // Start an epoch only on the verified Mine root, never on a
        // detached/unknown badge page or another account's reused view.
        if(route!=1){MCDNativeBadgeRouteStage=@"P6 会话未建立";return;}
        MCDNativeBadgeOwner=root;MCDNativeBadgeWindow=w;MCDNativeBadgeOwnerTable=nativeTable;
        MCDNativeBadgeOwnerTabs=MCDRetainedTabRoots;MCDNativeBadgeOwnerHome=MCDRetainedHomeRoot;
    }
    if(route==1){
        if(MCDNativeBadgeEndpointParked){
            // Revalidate BOTH navigation stacks and all original owners
            // before consuming any previously parked cache.
            if(!MCDNativeBadgeEndpointProof(w,root,actual)){
                MCDNativeBadgeForgetWithReason(@"X9 暂存复核失败");return;
            }
            MCDNativeBadgeEndpointParked=NO;MCDNativeBadgeResetStage=@"X8 同根页恢复";
            MCDNativeBadgeReplayPending=MCDNativeBadgeUsableScene(MCDNativeBadgeSelected)&&MCDNativeBadgeSettledFrame!=nil;
        }
        MCDNativeBadgeLastDetail=nil;MCDNativeBadgeLastDetailMaterial=nil;MCDNativeBadgeTriedDetail=NO;return;
    }
    MCDNativeBadgeEndpointParked=NO;MCDNativeBadgeProofAttemptCard=nil;MCDNativeBadgeProofAttemptMaterial=nil;MCDNativeBadgeProofWaitUntil=0;MCDNativeBadgeProofRetryScheduled=NO;
    MCDNativeBadgePreviewDetach();MCDNativeBadgeClearSettled(); // no renderer/timer while native badge page visible
    if(top!=actual||actual.viewIfLoaded.window!=w)return; // no capture mid-transition
    CFTimeInterval now=CACurrentMediaTime();if(now-MCDNativeBadgeLastHarvest<.45)return;
    MCDNativeBadgeLastHarvest=now;
    if(route==2){
        MCDNativeBadgeLastDetail=nil;MCDNativeBadgeLastDetailMaterial=nil;MCDNativeBadgeTriedDetail=NO;
        MCDNativeBadgeHarvestWall(w,actual);
    }else if(route==3)MCDNativeBadgeHarvestDetail(actual);
}
static NSArray<NSString *> *MCDNativeBadgeAvailable(void){
    NSMutableArray *list=[NSMutableArray array];
    for(NSString *key in MCDNativeBadgeOrder)
        if([MCDNativeBadgeEarned containsObject:key]&&MCDNativeBadgeImages[key])[list addObject:key];
    return list;
}
static BOOL MCDNativeBadgeCardContext(UIView *card){
    UIViewController *root=MCDNativeBadgeOwner;
    UITableView *table=MCDTableForCell(WideCell);UIWindow *w=card.window;
    return !MCDNativeBadgeEndpointParked&&card&&card==WideCards.firstObject&&WideStyle!=0&&root==MCDRetainedMineRoot&&w==MCDNativeBadgeWindow&&
        MCDNativeBadgeRoute(w,MCDTop(w.rootViewController))==1&&table&&table==MCDMineScopedTable&&table==MCDNativeBadgeOwnerTable&&
        MCDMineNativeTablePointer(root,NULL)==table&&MCDMineScopedIdentity(table)&&MCDInside(card,table)&&
        [[table indexPathForCell:WideCell] isEqual:WidePath]&&WideSame(table,WideCell,WidePath);
}
static UIImage *MCDNativeBadgeDisplayImage(UIView *card,UIImage *original,BOOL direct){
    if(!direct||!MCDNativeBadgeSelected||!MCDNativeBadgeCardContext(card)||![MCDNativeBadgeEarned containsObject:MCDNativeBadgeSelected])return original;
    BOOL dark=card.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
    if(MCDNativeBadgeSettledFrame&&[MCDNativeBadgeSettledMaterial isEqual:MCDNativeBadgeSelected]&&
       MCDNativeBadgeSettledStyle==WideStyle&&MCDNativeBadgeSettledDark==dark)return MCDNativeBadgeSettledFrame;
    return MCDNativeBadgeImages[MCDNativeBadgeSelected]?:original;
}
static BOOL MCDNativeBadgeIsSettledFrame(UIImage *image){return image&&image==MCDNativeBadgeSettledFrame;}

static BOOL MCDNativeBadgeDisk(UIView *card,CGRect *out){
    if(!MCDNativeBadgeCardContext(card)||!WideArt||!WideArtComplete||WideArtCard!=card||
       WideArt.superlayer!=card.superview.layer||WideNeedsPaint)return NO;
    CGRect f=WideArt.frame;CGFloat k=MIN(f.size.width/405.0,f.size.height/147.0),r=49*k;
    if(!isfinite(k)||k<.6||k>1.4||!CGRectContainsRect(card.superview.bounds,f))return NO;
    CGRect disk=CGRectMake(f.origin.x+f.size.width-107*k-r+1,f.origin.y+f.size.height*.5-r+1,2*r-2,2*r-2);
    if(!CGRectContainsRect([card convertRect:card.bounds toView:card.superview],disk))return NO;
    *out=disk;return YES;
}
static BOOL MCDNativeBadgeOwnedOverlay(UIView *view,UIView *parent,UIView *card){
    // Called from the existing WideClearSpan safety proof. Only this exact
    // noninteractive compositor in its known icon rectangle is exempt.
    if(view&&parent&&[MCDNativeBadgeRetiringViews objectForKey:view]==parent&&view.superview==parent&&
       view.layer.hidden&&!view.userInteractionEnabled&&view.accessibilityElementsHidden)return YES;
    return view&&view==MCDNativeBadgeView&&card==MCDNativeBadgeGestureCard&&card==WideArtCard&&
        parent==card.superview&&view.superview==parent&&!view.userInteractionEnabled&&view.accessibilityElementsHidden&&
        CGRectEqualToRect(view.frame,MCDNativeBadgeRect)&&CGRectContainsRect(parent.bounds,view.frame)&&
        view.layer.zPosition==WideArt.zPosition+.02&&WideArt.superlayer==parent.layer;
}
@interface MCDLab66BadgePanTarget : NSObject <UIGestureRecognizerDelegate>
@end
@implementation MCDLab66BadgePanTarget
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gestureRecognizer shouldReceiveTouch:(UITouch *)touch{
    UIView *card=MCDNativeBadgeGestureCard;CGRect disk=CGRectZero;
    return gestureRecognizer==MCDNativeBadgePan&&MCDNativeBadgeDisk(card,&disk)&&
        CGRectContainsPoint(disk,[touch locationInView:card.superview]);
}
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gestureRecognizer{
    UIView *card=MCDNativeBadgeGestureCard;
    if(gestureRecognizer!=MCDNativeBadgePan||!MCDNativeBadgeCardContext(card))return NO;
    CGPoint v=[MCDNativeBadgePan velocityInView:card.superview];
    return isfinite(v.x)&&isfinite(v.y)&&fabs(v.x)>1.8*fabs(v.y);
}
- (void)pan:(UIPanGestureRecognizer *)pan {
    UIView *card=MCDNativeBadgeGestureCard;
    if(pan!=MCDNativeBadgePan||pan.state!=UIGestureRecognizerStateEnded||!MCDNativeBadgeCardContext(card))return;
    CGPoint delta=[pan translationInView:card.superview];
    if(!isfinite(delta.x)||!isfinite(delta.y)||fabs(delta.x)<28||fabs(delta.x)<1.8*fabs(delta.y))return;
    NSArray *available=MCDNativeBadgeAvailable();if(available.count<2)return;
    NSUInteger i=MCDNativeBadgeSelected?[available indexOfObject:MCDNativeBadgeSelected]:NSNotFound;
    if(i==NSNotFound)i=delta.x<0?0:available.count-1;
    else i=delta.x<0?(i+1)%available.count:(i+available.count-1)%available.count;
    MCDNativeBadgeSelected=available[i];MCDNativeBadgeDropRenderer();MCDNativeBadgeClearSettled();MCDNativeBadgeInvalidateBodyCaches();
    // Existing original card's tap remains the only click route. Repaint
    // using the verified row through its ordinary coalesced refresh.
    WideNeedsPaint=YES;MCDMarkEndpointDirty(MCDRetainedMineRoot);
    __weak UIView *expected=card;
    NSString *selection=MCDNativeBadgeSelected;
    dispatch_async(dispatch_get_main_queue(),^{
        UIView *same=expected;
        if(same&&[selection isEqual:MCDNativeBadgeSelected]&&MCDNativeBadgeCardContext(same)&&!MCDRootLayoutBusy&&!MCDMineLayoutBusy&&!MCDUpdatingHeights&&!MCDDirtyFlushing){
            WideDress(same,YES);MCDNativeBadgePreviewReconcile(same);
        }
    });
}
@end
static MCDLab66BadgePanTarget *MCDNativeBadgePanTarget;

static void MCDNativeBadgeRenderReady(SCNView *view,NSUInteger generation);
@interface MCDLab66BadgeRenderGate : NSObject <SCNSceneRendererDelegate>{
    atomic_bool notified;
}
@property(nonatomic,weak) SCNView *ownedView;
@property(nonatomic) NSUInteger generation;
@end
@implementation MCDLab66BadgeRenderGate
- (instancetype)init{if((self=[super init]))atomic_init(&notified,false);return self;}
- (void)renderer:(id<SCNSceneRenderer>)renderer didRenderScene:(SCNScene *)scene atTime:(NSTimeInterval)time{
    (void)scene;(void)time;
    SCNView *view=self.ownedView;
    if(!view||renderer!=view||atomic_exchange_explicit(&notified,true,memory_order_acq_rel))return;
    NSUInteger gen=self.generation;__weak SCNView *weakView=view;
    dispatch_async(dispatch_get_main_queue(),^{MCDNativeBadgeRenderReady(weakView,gen);});
}
@end
// One tiny local render sample: uniform/background-only frame is not a
// proven visible badge. This image never leaves memory and is not cached.
static BOOL MCDNativeBadgeImageNonblank(UIImage *image){
    if(!image.CGImage)return NO;
    uint8_t rgba[16*16*4]={0};
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();if(!space)return NO;
    CGContextRef ctx=CGBitmapContextCreate(rgba,16,16,8,16*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);if(!ctx)return NO;
    CGContextDrawImage(ctx,CGRectMake(0,0,16,16),image.CGImage);CGContextRelease(ctx);
    NSUInteger changed=0;
    for(NSUInteger i=0;i<16*16;i++){
        int d=abs((int)rgba[4*i]-rgba[0])+abs((int)rgba[4*i+1]-rgba[1])+abs((int)rgba[4*i+2]-rgba[2])+abs((int)rgba[4*i+3]-rgba[3]);
        if(d>=28)++changed;
    }
    return changed>=12;
}
static void MCDNativeBadgeRenderReady(SCNView *view,NSUInteger generation){
    if(!view||view!=MCDNativeBadgeView||generation!=MCDNativeBadgeGeneration)return;
    if(!MCDNativeBadgeOwnedOverlay(view,view.superview,MCDNativeBadgeGestureCard)||
       !MCDNativeBadgeCardContext(MCDNativeBadgeGestureCard)){MCDNativeBadgeDropRenderer();return;}
    BOOL visible=NO;@try{visible=MCDNativeBadgeImageNonblank([view snapshot]);}@catch(__unused NSException *exception){visible=NO;}
    if(!visible){MCDNativeBadgeRenderStage=@"R6 首帧空白";if(MCDNativeBadgeDrawMaterial)[MCDNativeBadgeFailedScenes addObject:MCDNativeBadgeDrawMaterial];MCDNativeBadgeDropRenderer();return;}
    MCDNativeBadgeRenderStage=@"R7 首帧可见";MCDNativeBadgeRenderReadyFlag=YES;view.alpha=1;
    SCNNode *model=MCDNativeBadgeDrawModel;
    if(!model||UIAccessibilityIsReduceMotionEnabled()){MCDNativeBadgeDropRenderer();return;}
    // Original ARM64 startAutoRotate360: duration 1.580000043 s,
    // timing control points (.59,1.47,.70,1), Y angle subtract 2pi.
    // Apply the same values to our detached *copy*, not a native delegate.
    BOOL rotated=NO;
    [SCNTransaction begin];
    @try{
        [SCNTransaction setAnimationDuration:1.5800000429153442];
        [SCNTransaction setAnimationTimingFunction:[CAMediaTimingFunction functionWithControlPoints:.59f :1.47f :.70f :1.f]];
        model.eulerAngles=SCNVector3Make(0,model.eulerAngles.y-2*M_PI,0);rotated=YES;
    }@catch(__unused NSException *exception){}@finally{[SCNTransaction commit];}
    if(!rotated){MCDNativeBadgeRenderStage=@"R8 旋转失败";if(MCDNativeBadgeDrawMaterial)[MCDNativeBadgeFailedScenes addObject:MCDNativeBadgeDrawMaterial];MCDNativeBadgeDropRenderer();return;}
    __weak SCNView *expected=view;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,1700*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        SCNView *same=expected;UIView *card=MCDNativeBadgeGestureCard;
        if(!same||same!=MCDNativeBadgeView||generation!=MCDNativeBadgeGeneration)return;
        same.playing=NO;
        if(!MCDNativeBadgeCardContext(card)||!MCDNativeBadgeOwnedOverlay(same,card.superview,card)){
            MCDNativeBadgeRenderStage=@"R14 归属变化取消";MCDNativeBadgeDropRenderer();return;
        }
        UIImage *settled=nil;
        @try{settled=[same snapshot];}@catch(__unused NSException *exception){settled=nil;}
        if(same!=MCDNativeBadgeView||generation!=MCDNativeBadgeGeneration)return;
        if(!MCDNativeBadgeCardContext(card)||!MCDNativeBadgeOwnedOverlay(same,card.superview,card)){
            MCDNativeBadgeRenderStage=@"R14 归属变化取消";MCDNativeBadgeDropRenderer();return;
        }
        if(settled.CGImage&&CGImageGetWidth(settled.CGImage)<=512&&CGImageGetHeight(settled.CGImage)<=512&&
           MCDNativeBadgeImageNonblank(settled)){
            MCDNativeBadgeRenderStage=@"R9 延时采样末帧非空";MCDNativeBadgeSettledFrame=settled;MCDNativeBadgeSettledMaterial=MCDNativeBadgeDrawMaterial;
            MCDNativeBadgeSettledStyle=WideStyle;MCDNativeBadgeSettledDark=card.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
            MCDNativeBadgeInvalidateBodyCaches();
        }else if(MCDNativeBadgeDrawMaterial){MCDNativeBadgeRenderStage=@"R10 最终帧无效";[MCDNativeBadgeFailedScenes addObject:MCDNativeBadgeDrawMaterial];}
        MCDNativeBadgeDropRenderer(); // no idle GPU surface in steady Mine
        if(MCDNativeBadgeCardContext(card)&&!MCDRootLayoutBusy&&!MCDUpdatingHeights){
            WideNeedsPaint=YES;WideDress(card,YES);
            if(MCDNativeBadgeCanSnapshotBody())MCDBadgeReturnNoteStable(card.window,MCDNativeBadgeOwner);
            MCDNativeBadgePreviewReconcile(card);
        }
    });
}
static void MCDNativeBadgePreviewReconcile(UIView *card){
    CGRect disk=CGRectZero;
    NSArray *available=MCDNativeBadgeAvailable();
    if(MCDNativeBadgeCallbackBusy()||MCDNativeBadgeRetiringViews.count)return;
    if(MCDMineShield||MCDBadgeReturnCover){if(MCDNativeBadgeView)MCDNativeBadgeDropRenderer();return;}
    if(!available.count||!MCDNativeBadgeDisk(card,&disk)){if(MCDNativeBadgePreviewEnabled&&MCDNativeBadgeScenes.count)MCDNativeBadgeRenderStage=!available.count?@"R1 无静态图":@"R2 卡片区域未通过";MCDNativeBadgePreviewDetach();return;}
    if(MCDNativeBadgeGestureCard!=card||!CGRectEqualToRect(MCDNativeBadgeRect,disk)){
        MCDNativeBadgePreviewDetach();MCDNativeBadgeGestureCard=card;MCDNativeBadgeRect=disk;
    }
    // User's native card tap is not replaced. One directional pan only
    // begins in the verified right-hand circle, never on label/arrow.
    if(available.count>=2&&!MCDNativeBadgePan){
        if(!MCDNativeBadgePanTarget)MCDNativeBadgePanTarget=[MCDLab66BadgePanTarget new];
        MCDNativeBadgePan=[[UIPanGestureRecognizer alloc] initWithTarget:MCDNativeBadgePanTarget action:@selector(pan:)];
        MCDNativeBadgePan.delegate=MCDNativeBadgePanTarget;
        MCDNativeBadgePan.minimumNumberOfTouches=1;MCDNativeBadgePan.maximumNumberOfTouches=1;
        MCDNativeBadgePan.cancelsTouchesInView=YES;MCDNativeBadgePan.delaysTouchesBegan=NO;MCDNativeBadgePan.delaysTouchesEnded=NO;
        [card addGestureRecognizer:MCDNativeBadgePan];
    }
    if(available.count<2&&MCDNativeBadgePan){[card removeGestureRecognizer:MCDNativeBadgePan];MCDNativeBadgePan=nil;}
    NSString *material=MCDNativeBadgeSelected;
    BOOL dark=card.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark;
    BOOL sameSettled=MCDNativeBadgeSettledFrame&&[MCDNativeBadgeSettledMaterial isEqual:material]&&
       MCDNativeBadgeSettledStyle==WideStyle&&MCDNativeBadgeSettledDark==dark;
    if(sameSettled&&!MCDNativeBadgeReplayPending)return;
    if(MCDNativeBadgeSettledFrame&&!sameSettled)MCDNativeBadgeClearSettled();
    NSDictionary *local=material&&[MCDNativeBadgeEarned containsObject:material]?MCDNativeBadgeScenes[material]:nil;
    if(!local||!MCDNativeBadgeImages[material]||[MCDNativeBadgeFailedScenes containsObject:material]||UIAccessibilityIsReduceMotionEnabled()){
        if(MCDNativeBadgeScenes.count&&(!material||![MCDNativeBadgeFailedScenes containsObject:material]))MCDNativeBadgeRenderStage=UIAccessibilityIsReduceMotionEnabled()?@"R3 系统减弱动态效果":(!local?@"R4 选中徽章没有模型":@"R1 无静态图");
        if(MCDNativeBadgeView)MCDNativeBadgeDropRenderer();return;
    }
    if(MCDNativeBadgeView&&[MCDNativeBadgeDrawMaterial isEqual:material]&&MCDNativeBadgeOwnedOverlay(MCDNativeBadgeView,card.superview,card))return;
    // Prime a safe, pure-layer body proof before starting Metal. If
    // model geometry has settled but presentation geometry has not, retry
    // next frame; one immutable 120ms deadline per card/key, never extend.
    if(!MCDNativeBadgeView&&(MCDNativeBadgeProofAttemptCard!=card||![MCDNativeBadgeProofAttemptMaterial isEqual:material])){
        MCDNativeBadgeProofAttemptCard=card;MCDNativeBadgeProofAttemptMaterial=material;MCDNativeBadgeProofRetryScheduled=NO;
        if(MCDBadgeReturnRootSafe(card.window,MCDNativeBadgeOwner)&&!MCDBadgeProofMatches(card.window,MCDNativeBadgeOwner,MCDMineScopedTable))
            MCDNativeBadgeProofWaitUntil=CACurrentMediaTime()+.12;
        else MCDNativeBadgeProofWaitUntil=0;
    }
    if(!MCDNativeBadgeView&&MCDNativeBadgeProofWaitUntil>CACurrentMediaTime()&&
       !MCDBadgeProofMatches(card.window,MCDNativeBadgeOwner,MCDMineScopedTable)){
        // Existing function independently checks ready presentation geometry
        // and schedules a pure-layer capture only outside active Metal.
        MCDBadgeReturnNoteStable(card.window,MCDNativeBadgeOwner);
        if(CACurrentMediaTime()<MCDNativeBadgeProofWaitUntil&&!MCDBadgeProofMatches(card.window,MCDNativeBadgeOwner,MCDMineScopedTable)){
            if(!MCDNativeBadgeProofRetryScheduled){
                MCDNativeBadgeProofRetryScheduled=YES;
                __weak UIView *expectedCard=card;NSUInteger epoch=MCDNativeBadgeArtEpoch();
                CFTimeInterval deadline=MCDNativeBadgeProofWaitUntil;
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW,16*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
                    UIView *current=expectedCard;
                    if(deadline!=MCDNativeBadgeProofWaitUntil||current!=MCDNativeBadgeProofAttemptCard||
                       epoch!=MCDNativeBadgeArtEpoch()||![material isEqual:MCDNativeBadgeSelected])return;
                    MCDNativeBadgeProofRetryScheduled=NO;
                    if(MCDNativeBadgeCardContext(current))MCDNativeBadgePreviewReconcile(current);
                });
            }
            return;
        }
    }
    MCDNativeBadgeProofWaitUntil=0;MCDNativeBadgeProofRetryScheduled=NO;MCDNativeBadgeReplayPending=NO;
    MCDNativeBadgeDropRenderer();
    SCNView *view=nil;
    @try{view=[[SCNView alloc] initWithFrame:disk options:@{SCNPreferredRenderingAPIKey:@(SCNRenderingAPIMetal)}];}
    @catch(__unused NSException *exception){view=nil;}
    if(!view){MCDNativeBadgeRenderStage=@"R5 无法创建渲染视图";[MCDNativeBadgeFailedScenes addObject:material];return;}
    @try{
    view.userInteractionEnabled=NO;view.accessibilityElementsHidden=YES;view.isAccessibilityElement=NO;
    view.opaque=NO;view.clipsToBounds=YES;view.layer.cornerRadius=disk.size.width/2;
    view.layer.zPosition=WideArt.zPosition+.02;
    view.contentScaleFactor=MIN(card.window.screen.scale,2);
    view.backgroundColor=WideRGB(card.traitCollection.userInterfaceStyle==UIUserInterfaceStyleDark?0x63503A:0xFFF4DA);
    view.allowsCameraControl=NO;view.preferredFramesPerSecond=30;view.rendersContinuously=NO;
    for(UIGestureRecognizer *g in view.gestureRecognizers)g.enabled=NO;
    SCNNode *model=local[@"model"];[model removeAllAnimations];model.eulerAngles=SCNVector3Make(0,0,0);
    view.scene=local[@"scene"];view.pointOfView=local[@"camera"];view.autoenablesDefaultLighting=[local[@"lighting"] boolValue];
    view.alpha=.01;MCDNativeBadgeView=view;MCDNativeBadgeDrawMaterial=material;MCDNativeBadgeDrawModel=model;
    NSUInteger generation=++MCDNativeBadgeGeneration;
    MCDNativeBadgeRenderGate=[MCDLab66BadgeRenderGate new];MCDNativeBadgeRenderGate.ownedView=view;MCDNativeBadgeRenderGate.generation=generation;
    view.delegate=MCDNativeBadgeRenderGate;
    MCDNativeBadgeRenderStage=@"R11 等待首帧";[card.superview addSubview:view];view.playing=YES;
    // If this device does not render the proven model, preserve the
    // already drawn native static icon instead of showing a blank disc.
    __weak SCNView *expected=view;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,600*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        if(!expected||expected!=MCDNativeBadgeView||generation!=MCDNativeBadgeGeneration||MCDNativeBadgeRenderReadyFlag)return;
        MCDNativeBadgeRenderStage=@"R12 首帧超时";if(MCDNativeBadgeDrawMaterial)[MCDNativeBadgeFailedScenes addObject:MCDNativeBadgeDrawMaterial];MCDNativeBadgeDropRenderer();
    });
    }@catch(__unused NSException *exception){
        MCDNativeBadgeRenderStage=@"R13 渲染异常";[MCDNativeBadgeFailedScenes addObject:material];
        MCDNativeBadgeDropRenderer();
        [view removeFromSuperview];
    }
}
