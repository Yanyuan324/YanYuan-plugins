// The real library + personal bag responses establish this compact catalog
// of lit badges and static icon addresses. Use an anonymous, ephemeral GET
// only for a missing public PNG from the validated image CDN. Never create
// or replay signed badge API requests. Do not store raw API payloads.
static NSArray<NSDictionary *> *MCDBadgeAPIList;
static NSDictionary<NSString *,NSString *> *MCDBadgeAPIBag;
static NSString *MCDBadgeAPIOwner;
static NSString *const MCDBadgeOwnerKey=@"com.yanyuan.mcd-ui.badges.ownerhash.v1";
static unsigned MCDBadgeAPIStateEpoch;
static NSUInteger MCDBadgeAPIGeneration;
static NSMutableArray<NSDictionary *> *MCDBadgeAPIQueue;
static NSURLSession *MCDBadgeImageSession;
static BOOL MCDBadgeAPIAllowed(void){
    return MCDBadgeShowcaseEnabled&&MCDBadgeNetEnabled()&&!MCDArmed&&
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
    NSDictionary *item=self.item;NSUInteger g=self.generation;
    [session finishTasksAndInvalidate];
    dispatch_async(dispatch_get_main_queue(),^{
        if(g!=MCDBadgeAPIGeneration||MCDBadgeImageSession!=session)return;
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
        MCDBadgeNetContinue();
    });
}
@end
static void MCDBadgeNetCancel(void){
    ++MCDBadgeAPIGeneration;[MCDBadgeImageSession invalidateAndCancel];MCDBadgeImageSession=nil;MCDBadgeAPIQueue=nil;
}
static void MCDBadgeNetDeactivate(void){
    MCDBadgeNetSetEnabled(NO);MCDBadgeNetCancel();MCDBadgeAPIStateEpoch=0;
    MCDBadgeNetCatalog=nil;MCDBadgeNetExpected=0;MCDBadgeAPIList=nil;MCDBadgeAPIBag=nil;MCDBadgeAPIOwner=nil;
    [MCDBadgeNetDetails removeAllObjects];
}
static void MCDBadgeNetContinue(void){
    if(!MCDBadgeAPIAllowed()||MCDBadgeImageSession||!MCDBadgeAPIQueue.count)return;
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(!top||MCDSensitiveController(top)||(!MCDIsMine(top)&&
       object_getClass(top)!=NSClassFromString(@"MCDBadgeViewController")&&
       object_getClass(top)!=NSClassFromString(@"MCDBadgeDetailViewController")))return;
    NSDictionary *item=MCDBadgeAPIQueue.firstObject;[MCDBadgeAPIQueue removeObjectAtIndex:0];
    NSURL *url=MCDBadgeNetIconURL(item[@"icon"]);
    if(!url)return;
    MCDLab26BadgeImageLoader *loader=[MCDLab26BadgeImageLoader new];
    loader.url=url;loader.item=item;loader.generation=MCDBadgeAPIGeneration;loader.bytes=[NSMutableData data];
    NSURLSessionConfiguration *c=NSURLSessionConfiguration.ephemeralSessionConfiguration;
    c.HTTPCookieStorage=nil;c.HTTPShouldSetCookies=NO;c.URLCredentialStorage=nil;
    c.URLCache=nil;c.HTTPAdditionalHeaders=@{};c.timeoutIntervalForRequest=10;c.timeoutIntervalForResource=20;
    NSOperationQueue *q=[NSOperationQueue new];q.maxConcurrentOperationCount=1;
    MCDBadgeImageSession=[NSURLSession sessionWithConfiguration:c delegate:loader delegateQueue:q];
    NSURLRequest *request=[NSURLRequest requestWithURL:url cachePolicy:NSURLRequestReloadIgnoringLocalCacheData timeoutInterval:10];
    [[MCDBadgeImageSession dataTaskWithRequest:request] resume];
}
static void MCDBadgeApplyAPI(void){
    if(!MCDBadgeAPIAllowed()||!MCDBadgeAPIList||!MCDBadgeAPIBag||!MCDBadgeAPIOwner||
       MCDBadgeAPIList.count!=MCDBadgeAPIBag.count)return;
    for(NSDictionary *item in MCDBadgeAPIList)
        if(![MCDBadgeAPIBag[item[@"material"]] isEqual:item[@"name"]])return;
    MCDLoadBadgeCache();
    NSString *oldOwner=[NSUserDefaults.standardUserDefaults stringForKey:MCDBadgeOwnerKey];
    BOOL sameOwner=[oldOwner isEqual:MCDBadgeAPIOwner];
    if(sameOwner&&[MCDBadgeNetCatalog isEqual:MCDBadgeAPIList])return;
    MCDBadgeNetCancel();
    NSArray *old=sameOwner?[MCDBadgeCache copy]:@[];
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
    [NSUserDefaults.standardUserDefaults setObject:MCDBadgeAPIOwner forKey:MCDBadgeOwnerKey];
    MCDBadgeSaveCache();MCDBadgeNetContinue();
}
static void MCDBadgeNetReceive(NSDictionary *clean,unsigned ticket){
    if(!MCDBadgeAPIAllowed()||ticket!=atomic_load(&MCDBadgeNetEpoch))return;
    if(MCDBadgeAPIStateEpoch!=ticket){
        MCDBadgeNetCancel();MCDBadgeAPIStateEpoch=ticket;MCDBadgeAPIList=nil;MCDBadgeAPIBag=nil;MCDBadgeAPIOwner=nil;
        MCDBadgeNetCatalog=nil;MCDBadgeNetExpected=0;MCDBadgeNetDetails=[NSMutableDictionary dictionary];
    }
    if(clean[@"library"])MCDBadgeAPIList=clean[@"library"];
    if(clean[@"bag"]){
        NSString *owner=clean[@"owner"];
        // An account change replaces local badge ownership. Never carry
        // dates / thumbnails from a different confirmed private account.
        NSString *stored=[NSUserDefaults.standardUserDefaults stringForKey:MCDBadgeOwnerKey];
        if((MCDBadgeAPIOwner&&![MCDBadgeAPIOwner isEqual:owner])||(stored&&![stored isEqual:owner])){
            MCDBadgeNetCancel();if(MCDBadgeAPIOwner)MCDBadgeAPIList=nil;
            MCDBadgeNetCatalog=nil;MCDBadgeNetExpected=0;
            [MCDBadgeNetDetails removeAllObjects];MCDLoadBadgeCache();[MCDBadgeCache removeAllObjects];MCDBadgeSaveCache();
        }
        MCDBadgeAPIBag=clean[@"bag"];MCDBadgeAPIOwner=owner;
    }
    NSDictionary *detail=clean[@"detail"];
    if(detail&&(MCDBadgeNetDetails.count<MCDBadgeLimit||MCDBadgeNetDetails[detail[@"material"]])){
        NSString *material=detail[@"material"];
        MCDBadgeNetDetails[material]=detail;
        for(NSUInteger i=0;i<MCDBadgeCache.count;i++){
            NSDictionary *old=MCDBadgeCache[i];
            if([old[@"material"] isEqual:material]&&[old[@"name"] isEqual:detail[@"name"]]&&
               [MCDBadgeAPIBag[material] isEqual:detail[@"name"]]&&
               [[NSUserDefaults.standardUserDefaults stringForKey:MCDBadgeOwnerKey] isEqual:MCDBadgeAPIOwner]){
                NSMutableDictionary *entry=[old mutableCopy];entry[@"date"]=detail[@"date"];MCDBadgeCache[i]=entry;MCDBadgeSaveCache();break;
            }
        }
    }
    MCDBadgeApplyAPI();
}
