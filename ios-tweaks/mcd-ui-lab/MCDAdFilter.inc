// App-local migration of the owner's existing Loon rules, not a proxy.
// Do not interrogate headers/tokens, log URLs or create external requests.
// Only the exact three advertising URL families enter these paths.
#import "MCDAdPolicy.h"
#import <stdatomic.h>
static atomic_uint MCDAdFlags=3;
static atomic_uint MCDAdMatched[3],MCDAdRemoved[3];
static const NSUInteger MCDAdMaxBody=2*1024*1024;
static unsigned MCDAdSlot(MCDAdKind k){return k==MCD_AD_SPLASH?0:k==MCD_AD_POPUP?1:2;}
static BOOL MCDAdEnabled(MCDAdKind k){return k!=MCD_AD_NONE&&(atomic_load(&MCDAdFlags)&(unsigned)k)!=0;}
static void MCDAdSet(MCDAdKind k,BOOL on){
    if(on)atomic_fetch_or(&MCDAdFlags,(unsigned)k);else atomic_fetch_and(&MCDAdFlags,~(unsigned)k);
}
static void MCDAdLoad(NSDictionary *d){
    NSArray *keys=@[@"adSplash",@"adPopup",@"adHot"];
    for(NSUInteger i=0;i<keys.count;i++){id v=d[keys[i]];MCDAdSet((MCDAdKind)(1U<<i),[v isKindOfClass:NSNumber.class]?[v boolValue]:(i!=2));}
}
static NSString *MCDAdFinding(void){
    return [NSString stringWithFormat:@"开屏 %u/%u；弹窗 %u/%u；热门活动 %u/%u（已处理/匹配）。仅统计本进程，不记录接口内容。",
        atomic_load(&MCDAdRemoved[0]),atomic_load(&MCDAdMatched[0]),atomic_load(&MCDAdRemoved[1]),atomic_load(&MCDAdMatched[1]),atomic_load(&MCDAdRemoved[2]),atomic_load(&MCDAdMatched[2])];
}
static MCDAdKind MCDAdURL(NSURL *url){
    if(!url)return MCD_AD_NONE;
    NSURLComponents *c=[NSURLComponents componentsWithURL:url resolvingAgainstBaseURL:NO];
    NSString *scheme=c.scheme.lowercaseString;
    if((![scheme isEqualToString:@"https"]&&![scheme isEqualToString:@"http"])||c.user||c.password||c.fragment||
       c.port)return MCD_AD_NONE;
    return mcd_ad_match(c.host.lowercaseString.UTF8String,c.percentEncodedPath.UTF8String);
}
static NSData *MCDAdEmpty(void){return [@"{}" dataUsingEncoding:NSUTF8StringEncoding];}
static NSData *MCDAdFilterBody(MCDAdKind k,NSURLResponse *response,NSData *data,NSError *error){
    if(!MCDAdEnabled(k)||error||MCDAdURL(response.URL)!=k||![response isKindOfClass:NSHTTPURLResponse.class])return data;
    NSInteger status=((NSHTTPURLResponse *)response).statusCode;
    if(status<200||status>=300)return data;
    if(k!=MCD_AD_SPLASH)return data;
    atomic_fetch_add(&MCDAdMatched[0],1);
    if(!data.length||data.length>MCDAdMaxBody)return data;
    @try{
        id value=[NSJSONSerialization JSONObjectWithData:data options:NSJSONReadingMutableContainers error:nil];
        if(![value isKindOfClass:NSMutableDictionary.class])return data;
        id nested=value[@"data"];
        if(![nested isKindOfClass:NSMutableDictionary.class])return data;
        id list=nested[@"list"];
        if(![list isKindOfClass:NSArray.class]||![list count])return data;
        nested[@"list"]=@[];
        NSData *out=[NSJSONSerialization dataWithJSONObject:value options:0 error:nil];
        if(out){atomic_fetch_add(&MCDAdRemoved[0],1);return out;}
    }@catch(__unused NSException *e){}
    return data;
}
// Same as Loon reject_dict(200). No HTTP request, extra session, or certificate
// override is created for these two exact marketing routes.
@interface MCDLab23AdProtocol : NSURLProtocol
@property(atomic) BOOL stopped;
@end
@implementation MCDLab23AdProtocol
+ (BOOL)canInitWithRequest:(NSURLRequest *)request {
    MCDAdKind k=MCDAdURL(request.URL);
    return (k==MCD_AD_POPUP||k==MCD_AD_HOT)&&MCDAdEnabled(k);
}
+ (BOOL)canInitWithTask:(NSURLSessionTask *)task{return [self canInitWithRequest:task.currentRequest?:task.originalRequest];}
+ (NSURLRequest *)canonicalRequestForRequest:(NSURLRequest *)request{return request;}
- (void)startLoading {
    MCDAdKind k=MCDAdURL(self.request.URL);
    // Classification has already selected the in-flight request. A later
    // settings change takes effect on the next request, not mid-delivery.
    if(self.stopped)return;
    if(k!=MCD_AD_POPUP&&k!=MCD_AD_HOT){
        [self.client URLProtocol:self didFailWithError:[NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorUnsupportedURL userInfo:nil]];return;
    }
    NSData *body=MCDAdEmpty();
    NSHTTPURLResponse *response=[[NSHTTPURLResponse alloc] initWithURL:self.request.URL statusCode:200 HTTPVersion:@"HTTP/1.1"
        headerFields:@{@"Content-Type":@"application/json",@"Content-Length":@"2",@"Cache-Control":@"no-store"}];
    if(!response){[self.client URLProtocol:self didFailWithError:[NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorCannotParseResponse userInfo:nil]];return;}
    atomic_fetch_add(&MCDAdMatched[MCDAdSlot(k)],1);atomic_fetch_add(&MCDAdRemoved[MCDAdSlot(k)],1);
    [self.client URLProtocol:self didReceiveResponse:response cacheStoragePolicy:NSURLCacheStorageNotAllowed];
    if(self.stopped)return;[self.client URLProtocol:self didLoadData:body];
    if(!self.stopped)[self.client URLProtocolDidFinishLoading:self];
}
- (void)stopLoading{self.stopped=YES;}
@end
static NSURLSessionConfiguration *MCDAdConfig(NSURLSessionConfiguration *c){
    if(!c||!(atomic_load(&MCDAdFlags)&(MCD_AD_POPUP|MCD_AD_HOT))||c.identifier.length||[c.protocolClasses containsObject:MCDLab23AdProtocol.class])return c;
    NSURLSessionConfiguration *copy=[c copy];
    copy.protocolClasses=[@[MCDLab23AdProtocol.class] arrayByAddingObjectsFromArray:c.protocolClasses?:@[]];
    return copy;
}
typedef void (^MCDAdCompletion)(NSData *,NSURLResponse *,NSError *);
typedef NSURLSessionDataTask *(*MCDAdTaskIMP)(id,SEL,id,MCDAdCompletion);
static NSObject *MCDAdHookLock;
static NSMutableSet<NSValue *> *MCDAdHookIMPs;
static __thread unsigned MCDAdTaskDepth;
static BOOL MCDAdReplace(Class cls,SEL sel,IMP replacement){
    Method m=class_getInstanceMethod(cls,sel);
    if(!m)return NO;
    if(!class_addMethod(cls,sel,replacement,method_getTypeEncoding(m)))method_setImplementation(m,replacement);
    [MCDAdHookIMPs addObject:[NSValue valueWithPointer:(const void *)replacement]];
    return YES;
}
static BOOL MCDAdAlready(IMP imp){return [MCDAdHookIMPs containsObject:[NSValue valueWithPointer:(const void *)imp]];}
static void MCDAdHookTaskClass(Class cls,SEL sel){
    if(!cls)return;
    @synchronized(MCDAdHookLock){
        Method m=class_getInstanceMethod(cls,sel);if(!m||method_getNumberOfArguments(m)!=4)return;
        IMP raw=method_getImplementation(m);if(!raw||MCDAdAlready(raw))return;
        MCDAdTaskIMP original=(MCDAdTaskIMP)raw;
        IMP replacement=imp_implementationWithBlock(^NSURLSessionDataTask *(NSURLSession *session,id request,MCDAdCompletion done){
            if(MCDAdTaskDepth)return original(session,sel,request,done);
            NSURL *url=[request isKindOfClass:NSURLRequest.class]?[(NSURLRequest *)request URL]:[request isKindOfClass:NSURL.class]?request:nil;
            MCDAdKind k=MCDAdURL(url);
            NSString *method=[request isKindOfClass:NSURLRequest.class]?[(NSURLRequest *)request HTTPMethod]:@"GET";
            unsigned badgeTicket=done?MCDBadgeNetTicket(url,method):0;
            BOOL splash=done&&MCDAdEnabled(k)&&k==MCD_AD_SPLASH;
            if(!done||(!splash&&!badgeTicket))return original(session,sel,request,done);
            MCDAdCompletion filtered=^(NSData *data,NSURLResponse *response,NSError *error){
                if(badgeTicket){@try{MCDBadgeNetObserveResponse(url,method,data,response,error,badgeTicket);}@catch(__unused NSException *e){}}
                done(splash?MCDAdFilterBody(k,response,data,error):data,response,error);
            };
            MCDAdTaskDepth++;
            @try{return original(session,sel,request,filtered);}@finally{MCDAdTaskDepth--;}
        });
        if(!MCDAdReplace(cls,sel,replacement))imp_removeBlock(replacement);
    }
}
// Delegate-driven badge tasks carry the epoch from their exact creation.
// An old request that starts receiving data after a login transition must
// never be accepted under the new user's account.
static void MCDHookBadgeDataTaskClass(Class cls,SEL sel){
    if(!cls)return;
    @synchronized(MCDAdHookLock){
        Method m=class_getInstanceMethod(cls,sel);if(!m||method_getNumberOfArguments(m)!=3)return;
        char ret[8]={0},arg[8]={0};method_getReturnType(m,ret,sizeof(ret));method_getArgumentType(m,2,arg,sizeof(arg));
        if(ret[0]!='@'||arg[0]!='@')return;
        IMP raw=method_getImplementation(m);if(!raw||MCDAdAlready(raw))return;
        NSURLSessionDataTask *(*original)(id,SEL,id)=(void *)raw;
        IMP hook=imp_implementationWithBlock(^NSURLSessionDataTask *(NSURLSession *session,id request){
            NSURL *url=[request isKindOfClass:NSURLRequest.class]?[(NSURLRequest *)request URL]:[request isKindOfClass:NSURL.class]?request:nil;
            NSString *method=[request isKindOfClass:NSURLRequest.class]?[(NSURLRequest *)request HTTPMethod]:@"GET";
            unsigned ticket=MCDBadgeNetTicket(url,method);
            NSURLSessionDataTask *task=original(session,sel,request);
            if(ticket){@try{MCDBadgeNetAttachTaskTicket(task,ticket);}@catch(__unused NSException *e){}}
            return task;
        });
        if(!MCDAdReplace(cls,sel,hook))imp_removeBlock(hook);
    }
}
// Delegate-based data tasks are used by several networking libraries. Buffer
// only the known splash response, never general traffic. Observe only a
// session whose extant delegate handles BOTH callbacks and uses a serial queue.
// The complete original payload is replayed unchanged on error/size/shape
// mismatch. No delegate replacement or trust challenge hooks.
@interface MCDLab23AdBody : NSObject
@property(nonatomic,strong) NSMutableData *data;
@property(nonatomic) BOOL bypass;
@end
@implementation MCDLab23AdBody
@end
static char MCDAdBodyKey,MCDAdSessionBindingKey;
@interface MCDLab23AdBinding : NSObject
@property(nonatomic,weak) id delegate;
@property(nonatomic) IMP dataHook;
@property(nonatomic) IMP doneHook;
@end
@implementation MCDLab23AdBinding
@end
static NSMutableDictionary<NSValue *,NSValue *> *MCDAdDelegatePairs;
static void MCDAdBindDelegate(NSURLSession *session,id delegate,IMP dataHook,IMP doneHook){
    if(!session||!delegate||!dataHook||!doneHook)return;
    MCDLab23AdBinding *binding=[MCDLab23AdBinding new];binding.delegate=delegate;binding.dataHook=dataHook;binding.doneHook=doneHook;
    objc_setAssociatedObject(session,&MCDAdSessionBindingKey,binding,OBJC_ASSOCIATION_RETAIN);
}
static BOOL MCDAdBoundDelegate(NSURLSession *session,id target){
    MCDLab23AdBinding *binding=objc_getAssociatedObject(session,&MCDAdSessionBindingKey);
    if(!binding||binding.delegate!=target||session.delegate!=target)return NO;
    Class cls=object_getClass(target);
    return class_getMethodImplementation(cls,@selector(URLSession:dataTask:didReceiveData:))==binding.dataHook&&
        class_getMethodImplementation(cls,@selector(URLSession:task:didCompleteWithError:))==binding.doneHook;
}
static __thread unsigned MCDAdDelegateDepth;
typedef void (*MCDAdDataIMP)(id,SEL,NSURLSession *,NSURLSessionDataTask *,NSData *);
typedef void (*MCDAdDoneIMP)(id,SEL,NSURLSession *,NSURLSessionTask *,NSError *);
static BOOL MCDAdEligibleTask(NSURLSession *session,NSURLSessionDataTask *task){
    return session.delegateQueue.maxConcurrentOperationCount==1&&
        MCDAdEnabled(MCD_AD_SPLASH)&&MCDAdURL(task.originalRequest.URL)==MCD_AD_SPLASH&&
        MCDAdURL(task.response.URL)==MCD_AD_SPLASH&&[task.response isKindOfClass:NSHTTPURLResponse.class]&&
        ((NSHTTPURLResponse *)task.response).statusCode>=200&&((NSHTTPURLResponse *)task.response).statusCode<300;
}
static void MCDAdHookDelegate(NSURLSession *session){
    id delegate=session.delegate;
    if((!MCDAdEnabled(MCD_AD_SPLASH)&&!MCDBadgeNetEnabled())||!delegate||session.delegateQueue.maxConcurrentOperationCount!=1)return;
    Class cls=object_getClass(delegate);
    const char *image=class_getImageName(cls);NSString *appPrefix=[NSBundle.mainBundle.bundlePath stringByAppendingString:@"/"];
    if(!image||![[NSString stringWithUTF8String:image] hasPrefix:appPrefix])return;
    SEL ds=@selector(URLSession:dataTask:didReceiveData:),cs=@selector(URLSession:task:didCompleteWithError:);
    @synchronized(MCDAdHookLock){
        Method dm=class_getInstanceMethod(cls,ds),cm=class_getInstanceMethod(cls,cs);
        if(!dm||!cm||method_getNumberOfArguments(dm)!=5||method_getNumberOfArguments(cm)!=5)return;
        IMP dr=method_getImplementation(dm),cr=method_getImplementation(cm);
        if(!dr||!cr)return;
        // An inherited pair is usable only if both exact IMPs belong to the
        // same previously installed pair. Partial inheritance is fail-open.
        NSValue *known=MCDAdDelegatePairs[[NSValue valueWithPointer:(const void *)dr]];
        if(known&&known.pointerValue==(const void *)cr){
            MCDAdBindDelegate(session,delegate,dr,cr);return;
        }
        if(MCDAdAlready(dr)||MCDAdAlready(cr))return;
        MCDAdDataIMP dataOriginal=(MCDAdDataIMP)dr;MCDAdDoneIMP doneOriginal=(MCDAdDoneIMP)cr;
        IMP dataHook=imp_implementationWithBlock(^(id target,NSURLSession *s,NSURLSessionDataTask *task,NSData *data){
            if(MCDAdDelegateDepth){dataOriginal(target,ds,s,task,data);return;}
            if(MCDAdBoundDelegate(s,target)&&MCDBadgeNetEnabled()){@try{MCDBadgeNetObserveChunk(task,data);}@catch(__unused NSException *e){}}
            MCDLab23AdBody *state=objc_getAssociatedObject(task,&MCDAdBodyKey);
            if(!state&&MCDAdBoundDelegate(s,target)&&MCDAdEligibleTask(s,task)){
                state=[MCDLab23AdBody new];state.data=[NSMutableData data];
                objc_setAssociatedObject(task,&MCDAdBodyKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
            }
            if(state&&!state.bypass&&data.length<=MCDAdMaxBody-state.data.length){[state.data appendData:data];return;}
            MCDAdDelegateDepth++;
            @try{
                if(state&&!state.bypass){
                    state.bypass=YES;if(state.data.length)dataOriginal(target,ds,s,task,state.data);
                    state.data=nil;
                }
                dataOriginal(target,ds,s,task,data);
            }@finally{MCDAdDelegateDepth--;}
        });
        IMP doneHook=imp_implementationWithBlock(^(id target,NSURLSession *s,NSURLSessionTask *task,NSError *error){
            if(MCDAdDelegateDepth){doneOriginal(target,cs,s,task,error);return;}
            @try{MCDBadgeNetObserveDone(task,error);}@catch(__unused NSException *e){}
            MCDLab23AdBody *state=objc_getAssociatedObject(task,&MCDAdBodyKey);
            MCDAdDelegateDepth++;
            @try{
                if(state){
                    objc_setAssociatedObject(task,&MCDAdBodyKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
                    if(!state.bypass&&state.data.length&&[task isKindOfClass:NSURLSessionDataTask.class]){
                        NSData *body=MCDAdFilterBody(MCD_AD_SPLASH,task.response,state.data,error);
                        dataOriginal(target,ds,s,(NSURLSessionDataTask *)task,body);
                    }
                }
                doneOriginal(target,cs,s,task,error);
            }@finally{MCDAdDelegateDepth--;}
        });
        if(MCDAdReplace(cls,ds,dataHook)&&MCDAdReplace(cls,cs,doneHook)){
            MCDAdDelegatePairs[[NSValue valueWithPointer:(const void *)dataHook]]=[NSValue valueWithPointer:(const void *)doneHook];
            MCDAdBindDelegate(session,delegate,dataHook,doneHook);
        }
    }
}
static void MCDAdHookSession(NSURLSession *session){
    if(!session||(!atomic_load(&MCDAdFlags)&&!MCDBadgeNetEnabled()))return;
    Class cls=object_getClass(session);
    MCDAdHookTaskClass(cls,@selector(dataTaskWithRequest:completionHandler:));
    MCDAdHookTaskClass(cls,@selector(dataTaskWithURL:completionHandler:));
    MCDHookBadgeDataTaskClass(cls,@selector(dataTaskWithRequest:));
    MCDHookBadgeDataTaskClass(cls,@selector(dataTaskWithURL:));
    MCDAdHookDelegate(session);
}
static void MCDAdInstall(void){
    if(!atomic_load(&MCDAdFlags)&&!MCDBadgeNetEnabled())return;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        MCDAdHookLock=[NSObject new];MCDAdHookIMPs=[NSMutableSet set];MCDAdDelegatePairs=[NSMutableDictionary dictionary];
        [NSURLProtocol registerClass:MCDLab23AdProtocol.class];
        Class cls=object_getClass(NSURLSession.class);
        SEL ss=@selector(sharedSession),sc=@selector(sessionWithConfiguration:),sd=@selector(sessionWithConfiguration:delegate:delegateQueue:);
        Method sm=class_getInstanceMethod(cls,ss),cm=class_getInstanceMethod(cls,sc),dm=class_getInstanceMethod(cls,sd);
        if(sm){
            NSURLSession *(*orig)(id,SEL)=(void *)method_getImplementation(sm);
            MCDAdReplace(cls,ss,imp_implementationWithBlock(^NSURLSession *(id target){NSURLSession *s=orig(target,ss);MCDAdHookSession(s);return s;}));
        }
        if(cm){
            NSURLSession *(*orig)(id,SEL,NSURLSessionConfiguration *)=(void *)method_getImplementation(cm);
            MCDAdReplace(cls,sc,imp_implementationWithBlock(^NSURLSession *(id target,NSURLSessionConfiguration *config){
                NSURLSession *s=orig(target,sc,MCDAdConfig(config));MCDAdHookSession(s);return s;}));
        }
        if(dm){
            NSURLSession *(*orig)(id,SEL,NSURLSessionConfiguration *,id,NSOperationQueue *)=(void *)method_getImplementation(dm);
            MCDAdReplace(cls,sd,imp_implementationWithBlock(^NSURLSession *(id target,NSURLSessionConfiguration *config,id delegate,NSOperationQueue *queue){
                NSURLSession *s=orig(target,sd,MCDAdConfig(config),delegate,queue);MCDAdHookSession(s);return s;}));
        }
        MCDAdHookTaskClass(NSURLSession.class,@selector(dataTaskWithRequest:completionHandler:));
        MCDAdHookTaskClass(NSURLSession.class,@selector(dataTaskWithURL:completionHandler:));
        MCDHookBadgeDataTaskClass(NSURLSession.class,@selector(dataTaskWithRequest:));
        MCDHookBadgeDataTaskClass(NSURLSession.class,@selector(dataTaskWithURL:));
    });
}
