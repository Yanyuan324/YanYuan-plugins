// The real library + personal bag responses establish this compact catalog
// of lit badges and static icon addresses. Use an anonymous, ephemeral GET
// only for a missing public PNG from the validated image CDN. Never create
// or replay signed badge API requests. Do not store raw API payloads.
static NSArray<NSDictionary *> *MCDBadgeAPIList;
static NSDictionary<NSString *,NSString *> *MCDBadgeAPIBag;
static NSString *MCDBadgeAPIOwner;
static unsigned MCDBadgeAPIStateEpoch;
static NSUInteger MCDBadgeAPIGeneration;
static NSMutableArray<NSDictionary *> *MCDBadgeAPIQueue;
static NSMutableDictionary<NSString *,NSNumber *> *MCDBadgeAPIAttempts;
static NSURLSession *MCDBadgeImageSession;
static BOOL MCDBadgeLoginBoundary=NO,MCDBadgePreviewInvalidated=NO;
static void MCDBadgeObserveAccountBoundary(void);
static BOOL MCDBadgeAPIAllowed(void){
    return MCDBadgeShowcaseEnabled&&MCDBadgeNetEnabled()&&!MCDBadgeLoginBoundary&&!MCDArmed&&
        UIApplication.sharedApplication.applicationState==UIApplicationStateActive;
}
static BOOL MCDBadgePngShape(NSData *data){
    static const unsigned char signature[]={137,80,78,71,13,10,26,10};
    if(data.length<33||data.length>512*1024)return NO;
    const unsigned char *b=data.bytes;
    if(memcmp(b,signature,sizeof(signature))||memcmp(b+12,"IHDR",4))return NO;
    unsigned w=((unsigned)b[16]<<24)|((unsigned)b[17]<<16)|((unsigned)b[18]<<8)|b[19];
    unsigned h=((unsigned)b[20]<<24)|((unsigned)b[21]<<16)|((unsigned)b[22]<<8)|b[23];
    return w>=24&&h>=24&&w<=2048&&h<=2048;
}
@interface MCDLab26BadgeImageLoader : NSObject <NSURLSessionDataDelegate,NSURLSessionTaskDelegate>
@property(nonatomic,strong) NSURL *url;
@property(nonatomic,strong) NSDictionary *item;
@property(nonatomic,strong) NSMutableData *bytes;
@property(nonatomic) NSUInteger generation;
@property(nonatomic) unsigned ticket;
@property(nonatomic,copy) NSString *owner;
@property(nonatomic) BOOL refused;
@end
@implementation MCDLab26BadgeImageLoader
- (void)URLSession:(__unused NSURLSession *)session task:(__unused NSURLSessionTask *)task
    willPerformHTTPRedirection:(__unused NSHTTPURLResponse *)response newRequest:(__unused NSURLRequest *)request
    completionHandler:(void (^)(NSURLRequest *))completionHandler {
    self.refused=YES;completionHandler(nil);
}
- (void)URLSession:(__unused NSURLSession *)session dataTask:(__unused NSURLSessionDataTask *)task
    didReceiveResponse:(NSURLResponse *)response completionHandler:(void (^)(NSURLSessionResponseDisposition))completionHandler {
    BOOL ok=[response isKindOfClass:NSHTTPURLResponse.class]&&((NSHTTPURLResponse *)response).statusCode==200&&
        [response.URL isEqual:self.url]&&[response.MIMEType.lowercaseString isEqualToString:@"image/png"]&&
        response.expectedContentLength<=512*1024;
    self.refused=!ok;completionHandler(ok?NSURLSessionResponseAllow:NSURLSessionResponseCancel);
}
- (void)URLSession:(__unused NSURLSession *)session dataTask:(NSURLSessionDataTask *)task didReceiveData:(NSData *)data {
    if(self.refused||data.length>512*1024-self.bytes.length){self.refused=YES;[task cancel];return;}
    [self.bytes appendData:data];
}
- (void)URLSession:(NSURLSession *)session task:(__unused NSURLSessionTask *)task didCompleteWithError:(NSError *)error {
    NSData *validated=!error&&!self.refused&&MCDBadgePngShape(self.bytes)?[self.bytes copy]:nil;
    NSDictionary *item=self.item;NSUInteger g=self.generation;unsigned ticket=self.ticket;NSString *owner=self.owner;
    [session finishTasksAndInvalidate];
    dispatch_async(dispatch_get_main_queue(),^{
        if(g!=MCDBadgeAPIGeneration||MCDBadgeImageSession!=session||ticket!=atomic_load(&MCDBadgeNetEpoch)||![owner isEqual:MCDBadgeCurrentOwner])return;
        MCDBadgeImageSession=nil;
        if(validated&&MCDBadgeNetEnabled()&&MCDBadgeShowcaseEnabled&&!MCDArmed&&
           UIApplication.sharedApplication.applicationState!=UIApplicationStateActive){
            if(MCDBadgeAPIQueue)[MCDBadgeAPIQueue insertObject:item atIndex:0];
            return;
        }
        if(validated&&MCDBadgeAPIAllowed()){
            BOOL known=NO;
            for(NSDictionary *confirmed in MCDBadgeNetCatalog)if([confirmed isEqual:item]){known=YES;break;}
            if(known){
                UIImage *image=[UIImage imageWithData:validated];NSData *thumb=MCDBadgeThumb(image);
                if(thumb){
                    NSString *material=item[@"material"],*name=item[@"name"];NSString *date=@"";
                    NSDictionary *detail=MCDBadgeNetDetails[material];
                    if([detail[@"name"] isEqual:name])date=detail[@"date"]?:@"";
                    NSMutableDictionary *entry=[@{@"png":thumb,@"name":name,@"date":date,@"material":material,@"icon":item[@"icon"]} mutableCopy];
                    NSUInteger idx=NSNotFound;
                    for(NSUInteger i=0;i<MCDBadgeCache.count;i++)if([MCDBadgeCache[i][@"material"] isEqual:material]){idx=i;break;}
                    if(idx!=NSNotFound){
                        if(!date.length)entry[@"date"]=MCDBadgeCache[idx][@"date"]?:@"";
                        MCDBadgeCache[idx]=entry;
                    }else if(MCDBadgeCache.count<MCDBadgeLimit)[MCDBadgeCache addObject:entry];
                    MCDBadgeSaveCache();
                }
            }
        }
        if(!validated&&MCDBadgeAPIAllowed()&&[MCDBadgeAPIAttempts[item[@"material"]] unsignedIntegerValue]<2)
            [MCDBadgeAPIQueue addObject:item];
        MCDBadgeNetContinue();
    });
}
@end
static void MCDBadgeNetCancel(void){
    ++MCDBadgeAPIGeneration;[MCDBadgeImageSession invalidateAndCancel];MCDBadgeImageSession=nil;MCDBadgeAPIQueue=nil;
}
static void MCDBadgeForgetOwner(void){
    MCDBadgeNetCancel();MCDBadgeNetBumpEpoch();MCDBadgeAPIStateEpoch=atomic_load(&MCDBadgeNetEpoch);
    MCDBadgeCurrentOwner=nil;MCDBadgeCache=nil;MCDBadgePreviewInvalidated=YES;
    // Do not mutate the switcher snapshot while inactive. In-memory
    // ownership and all asynchronous tickets are invalidated immediately.
    if(UIApplication.sharedApplication.applicationState==UIApplicationStateActive){
        MCDRestoreBadgePreview();MCDBadgePreviewInvalidated=NO;
    }
    MCDBadgeNetCatalog=nil;MCDBadgeNetExpected=0;MCDBadgeAPIList=nil;MCDBadgeAPIBag=nil;MCDBadgeAPIOwner=nil;
    MCDBadgeAPIAttempts=nil;[MCDBadgeNetDetails removeAllObjects];MCDBadgeUpdateStatus();
}
static BOOL MCDBadgeNativeLoginController(UIViewController *controller){
    if(!controller)return NO;
    for(UIViewController *c=controller;c;c=c.parentViewController){
        for(NSString *title in @[c.title?:@"",c.navigationItem.title?:@""])
            if([title containsString:@"登录"]||[title containsString:@"切换账号"]||[title containsString:@"切换账户"])return YES;
        Class cls=object_getClass(c);const char *image=class_getImageName(cls);
        NSString *prefix=[NSBundle.mainBundle.bundlePath stringByAppendingString:@"/"];
        if(image&&[[NSString stringWithUTF8String:image] hasPrefix:prefix]){
            NSString *name=NSStringFromClass(cls);
            if([name hasSuffix:@"LoginViewController"]||[name hasSuffix:@"LoginVC"]||[name hasSuffix:@"AccountSwitchViewController"])return YES;
        }
    }
    return NO;
}
static void MCDBadgeObserveAccountBoundary(void){
    if(!NSThread.isMainThread||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    if(MCDBadgePreviewInvalidated){MCDRestoreBadgePreview();MCDBadgePreviewInvalidated=NO;}
    if(!MCDBadgeNetEnabled())return;
    // The raw native controller chain deliberately does not use
    // MCDDiagnosticPresenter: sheets/keyboards/transitions are valid
    // login boundaries even when no diagnostic page is available.
    BOOL found=NO,login=NO;
    for(UIScene *scene in UIApplication.sharedApplication.connectedScenes){
        if(![scene isKindOfClass:UIWindowScene.class]||scene.activationState!=UISceneActivationStateForegroundActive)continue;
        for(UIWindow *window in ((UIWindowScene *)scene).windows){
            if(window==MCDPanel||window.hidden||window.alpha<.05||window.windowLevel!=UIWindowLevelNormal||!window.rootViewController)continue;
            UIViewController *top=MCDTop(window.rootViewController);
            if(!top)continue;found=YES;
            if(MCDBadgeNativeLoginController(top)){login=YES;break;}
        }
        if(login)break;
    }
    if(!found)return;
    if(login&&!MCDBadgeLoginBoundary){
        MCDBadgeLoginBoundary=YES;MCDBadgeForgetOwner();
    }else if(!login&&MCDBadgeLoginBoundary)MCDBadgeLoginBoundary=NO;
}
static void MCDBadgeNetDeactivate(void){
    MCDBadgeNetSetEnabled(NO);MCDBadgeLoginBoundary=NO;MCDBadgeForgetOwner();
}
static BOOL MCDBadgeAPIKnownScene(UIViewController *top){
    if(!top||MCDSensitiveController(top))return NO;
    if(object_getClass(top)==NSClassFromString(@"MCDBadgeViewController")||
       object_getClass(top)==NSClassFromString(@"MCDBadgeDetailViewController"))return YES;
    UITabBarController *tabs=MCDTabs(top);UIViewController *selected=tabs.selectedViewController;
    if(!MCDIsMine(top)||!selected)return NO;
    if([selected isKindOfClass:UINavigationController.class]){
        UINavigationController *nav=(UINavigationController *)selected;
        return nav.topViewController==top&&nav.viewControllers.firstObject==top;
    }
    return selected==top;
}
static BOOL MCDBadgeCatalogMatchesBag(NSArray *list,NSDictionary *bag){
    if(!list||!bag||list.count!=bag.count)return NO;
    for(NSDictionary *item in list)if(![bag[item[@"material"]] isEqual:item[@"name"]])return NO;
    return YES;
}
static BOOL MCDBadgeConfirmFirstOwner(NSString *owner,NSDictionary *confirmingBag){
    if(!owner.length||MCDBadgeLoginBoundary||!MCDBadgeAPIAllowed())return NO;
    if(MCDBadgeCurrentOwner)return [MCDBadgeCurrentOwner isEqual:owner];
    // First identity establishes a new epoch too. Retain only the
    // confirming bag and exact public catalog that agrees with that bag;
    // never carry pre-confirmation detail dates or in-flight callbacks.
    NSArray *matched=MCDBadgeCatalogMatchesBag(MCDBadgeAPIList,confirmingBag)?MCDBadgeAPIList:nil;
    MCDBadgeForgetOwner();
    MCDBadgeCurrentOwner=[owner copy];MCDBadgeAPIList=matched;
    if(confirmingBag){MCDBadgeAPIBag=confirmingBag;MCDBadgeAPIOwner=MCDBadgeCurrentOwner;}
    MCDBadgeNetDetails=[NSMutableDictionary dictionary];MCDLoadBadgeCache();MCDBadgeUpdateStatus();return YES;
}
static void MCDBadgeNetContinue(void){
    if(!MCDBadgeAPIAllowed()||!MCDBadgeCurrentOwner||![MCDBadgeCurrentOwner isEqual:MCDBadgeAPIOwner]||
       MCDBadgeImageSession||!MCDBadgeAPIQueue.count)return;
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(!MCDBadgeAPIKnownScene(top))return;
    NSDictionary *item=MCDBadgeAPIQueue.firstObject;[MCDBadgeAPIQueue removeObjectAtIndex:0];
    NSURL *url=MCDBadgeNetIconURL(item[@"icon"]);
    if(!url)return;
    MCDLab26BadgeImageLoader *loader=[MCDLab26BadgeImageLoader new];
    loader.url=url;loader.item=item;loader.generation=MCDBadgeAPIGeneration;loader.ticket=atomic_load(&MCDBadgeNetEpoch);
    loader.owner=MCDBadgeCurrentOwner;loader.bytes=[NSMutableData data];
    NSString *material=item[@"material"];
    MCDBadgeAPIAttempts[material]=@([MCDBadgeAPIAttempts[material] unsignedIntegerValue]+1);
    NSURLSessionConfiguration *c=NSURLSessionConfiguration.ephemeralSessionConfiguration;
    c.HTTPCookieStorage=nil;c.HTTPShouldSetCookies=NO;c.URLCredentialStorage=nil;
    c.URLCache=nil;c.HTTPAdditionalHeaders=@{};c.timeoutIntervalForRequest=10;c.timeoutIntervalForResource=20;
    NSOperationQueue *q=[NSOperationQueue new];q.maxConcurrentOperationCount=1;
    MCDBadgeImageSession=[NSURLSession sessionWithConfiguration:c delegate:loader delegateQueue:q];
    NSURLRequest *request=[NSURLRequest requestWithURL:url cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:10];
    [[MCDBadgeImageSession dataTaskWithRequest:request] resume];
}
static void MCDBadgeApplyAPI(void){
    if(!MCDBadgeAPIAllowed()||!MCDBadgeAPIList||!MCDBadgeAPIBag||!MCDBadgeCurrentOwner||
       ![MCDBadgeCurrentOwner isEqual:MCDBadgeAPIOwner]||MCDBadgeAPIList.count!=MCDBadgeAPIBag.count)return;
    for(NSDictionary *item in MCDBadgeAPIList)
        if(![MCDBadgeAPIBag[item[@"material"]] isEqual:item[@"name"]])return;
    MCDLoadBadgeCache();
    if([MCDBadgeNetCatalog isEqual:MCDBadgeAPIList]){
        // A later genuine response may retry still missing images once.
        // Never loop on a failing URL: at most three attempts per snapshot.
        if(!MCDBadgeImageSession&&!MCDBadgeAPIQueue.count){
            MCDBadgeAPIQueue=[NSMutableArray array];
            for(NSDictionary *item in MCDBadgeNetCatalog){
                NSString *material=item[@"material"];BOOL found=NO;
                for(NSDictionary *e in MCDBadgeCache)if([e[@"material"] isEqual:material]){found=YES;break;}
                if(!found&&[MCDBadgeAPIAttempts[material] unsignedIntegerValue]<3)[MCDBadgeAPIQueue addObject:item];
            }
            MCDBadgeNetContinue();
        }
        return;
    }
    MCDBadgeNetCancel();MCDBadgeAPIAttempts=[NSMutableDictionary dictionary];
    NSArray *old=[MCDBadgeCache copy];
    MCDBadgeNetCatalog=[MCDBadgeAPIList copy];MCDBadgeNetExpected=MCDBadgeNetCatalog.count;
    [MCDBadgeCache removeAllObjects];MCDBadgeAPIQueue=[NSMutableArray array];
    for(NSDictionary *item in MCDBadgeNetCatalog){
        NSDictionary *cached=nil;
        for(NSDictionary *e in old)if([e[@"material"] isEqual:item[@"material"]]&&[e[@"icon"] isEqual:item[@"icon"]]&&
           [e[@"name"] isEqual:item[@"name"]]&&[e[@"png"] length]){cached=e;break;}
        if(cached){
            NSMutableDictionary *entry=[cached mutableCopy];NSDictionary *detail=MCDBadgeNetDetails[item[@"material"]];
            if([detail[@"name"] isEqual:item[@"name"]])entry[@"date"]=detail[@"date"];
            [MCDBadgeCache addObject:entry];
        }else [MCDBadgeAPIQueue addObject:item];
    }
    MCDBadgeSaveCache();MCDBadgeNetContinue();
}
static void MCDBadgeNetReceive(NSDictionary *clean,unsigned ticket){
    if(!MCDBadgeShowcaseEnabled||!MCDBadgeNetEnabled()||ticket!=atomic_load(&MCDBadgeNetEpoch))return;
    // Identity conflicts invalidate immediately even if the app is inactive,
    // while a fresh owner is only installed in a live, non-login context.
    NSString *identity=clean[@"identity"],*bagOwner=clean[@"bag"]?clean[@"owner"]:nil;
    if(MCDBadgeCurrentOwner&&(clean[@"identityAbsent"]||
       (identity&&![MCDBadgeCurrentOwner isEqual:identity])||
       (bagOwner&&![MCDBadgeCurrentOwner isEqual:bagOwner]))){MCDBadgeForgetOwner();return;}
    if(UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)return;
    MCDBadgeObserveAccountBoundary();
    if(!MCDBadgeAPIAllowed()||ticket!=atomic_load(&MCDBadgeNetEpoch))return;
    if(MCDBadgeAPIStateEpoch!=ticket){
        MCDBadgeNetCancel();MCDBadgeAPIStateEpoch=ticket;MCDBadgeAPIList=nil;MCDBadgeAPIBag=nil;MCDBadgeAPIOwner=nil;
        MCDBadgeNetCatalog=nil;MCDBadgeNetExpected=0;MCDBadgeNetDetails=[NSMutableDictionary dictionary];
    }
    if(identity){
        MCDBadgeConfirmFirstOwner(identity,nil);return;
    }
    if(clean[@"identityAbsent"])return;
    if(clean[@"library"])MCDBadgeAPIList=clean[@"library"];
    if(clean[@"bag"]){
        if(!MCDBadgeConfirmFirstOwner(bagOwner,clean[@"bag"]))return;
        MCDBadgeAPIBag=clean[@"bag"];MCDBadgeAPIOwner=bagOwner;
    }
    NSDictionary *detail=clean[@"detail"];
    if(detail&&MCDBadgeCurrentOwner&&[MCDBadgeAPIOwner isEqual:MCDBadgeCurrentOwner]&&
       [MCDBadgeAPIBag[detail[@"material"]] isEqual:detail[@"name"]]&&
       (MCDBadgeNetDetails.count<MCDBadgeLimit||MCDBadgeNetDetails[detail[@"material"]])){
        NSString *material=detail[@"material"];MCDBadgeNetDetails[material]=detail;
        for(NSUInteger i=0;i<MCDBadgeCache.count;i++){
            NSDictionary *old=MCDBadgeCache[i];
            if([old[@"material"] isEqual:material]&&[old[@"name"] isEqual:detail[@"name"]]){
                NSMutableDictionary *entry=[old mutableCopy];entry[@"date"]=detail[@"date"];MCDBadgeCache[i]=entry;MCDBadgeSaveCache();break;
            }
        }
    }
    MCDBadgeApplyAPI();
}
