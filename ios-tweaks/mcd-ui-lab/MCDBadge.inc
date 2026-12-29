// A local, opt-in showcase of real, previously seen earned badge images.
// No network requests, screenshot upload, credentials, or badge modification.
static BOOL MCDBadgeShowcaseEnabled=NO;
static NSMutableArray<NSDictionary *> *MCDBadgeCache;
enum { MCDBadgeLimit=40, MCDBadgeMaxCacheBytes=8000000 };
static UIView *MCDBadgePreview;
static __weak UIScrollView *MCDBadgeScroll;
static __weak UIView *MCDBadgeAnchor;
static NSArray<NSDictionary *> *MCDBadgeDisplayed;
static NSString *MCDBadgeFinding=@"等待 App 原生徽章数据";
static NSArray<NSDictionary *> *MCDBadgeNetCatalog;
static NSMutableDictionary<NSString *,NSDictionary *> *MCDBadgeNetDetails;
static NSUInteger MCDBadgeNetExpected=0;
static void MCDBadgeNetContinue(void);
static void MCDBadgeNetCancel(void);
static NSURL *MCDBadgeCacheURL(void) {
    NSURL *base=[NSFileManager.defaultManager URLsForDirectory:NSCachesDirectory inDomains:NSUserDomainMask].firstObject;
    return [base URLByAppendingPathComponent:@"MCDUILab-earned-badges-v1.plist"];
}
static NSString *MCDBadgeSafeName(id value) {
    if(![value isKindOfClass:NSString.class])return @"";
    NSString *name=[value stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    return name.length>0&&name.length<=40?name:@"";
}
static void MCDBadgeUpdateStatus(void) {
    NSUInteger named=0;
    for(NSDictionary *entry in MCDBadgeCache)if([entry[@"name"] length])named++;
    MCDBadgeFinding=MCDBadgeNetCatalog?[NSString stringWithFormat:@"原生接口已确认 %lu 枚，图标本机缓存 %lu 枚",(unsigned long)MCDBadgeNetExpected,(unsigned long)MCDBadgeCache.count]:
        [NSString stringWithFormat:@"本机缓存 %lu 枚，已采集名称 %lu 枚",(unsigned long)MCDBadgeCache.count,(unsigned long)named];
}
static void MCDLoadBadgeCache(void) {
    if(MCDBadgeCache)return;
    MCDBadgeCache=[NSMutableArray array];
    NSData *raw=[NSData dataWithContentsOfURL:MCDBadgeCacheURL()];
    if(!raw.length||raw.length>MCDBadgeMaxCacheBytes)return;
    id arr=[NSPropertyListSerialization propertyListWithData:raw options:NSPropertyListImmutable format:nil error:nil];
    if(![arr isKindOfClass:NSArray.class])return;
    for(id x in arr){
        if(MCDBadgeCache.count>=MCDBadgeLimit)break;
        NSData *png=[x isKindOfClass:NSData.class]?x:([x isKindOfClass:NSDictionary.class]?x[@"png"]:nil);
        if(![png isKindOfClass:NSData.class]||!png.length||png.length>180000||![UIImage imageWithData:png])continue;
        NSString *name=[x isKindOfClass:NSDictionary.class]?MCDBadgeSafeName(x[@"name"]):@"";
        NSString *date=[x isKindOfClass:NSDictionary.class]?MCDBadgeSafeName(x[@"date"]):@"";
        NSMutableDictionary *entry=[@{@"png":png,@"name":name,@"date":date} mutableCopy];
        if([x isKindOfClass:NSDictionary.class]&&MCDBadgeNetValidMaterial(x[@"material"])&&MCDBadgeNetIconURL(x[@"icon"])){
            entry[@"material"]=x[@"material"];entry[@"icon"]=x[@"icon"];
        }
        [MCDBadgeCache addObject:entry];
    }
    MCDBadgeUpdateStatus();
}
static NSData *MCDBadgeThumb(UIImage *image) {
    if(!image||image.size.width<24||image.size.height<24)return nil;
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat defaultFormat];format.scale=1;format.opaque=NO;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(112,112) format:format];
    NSData *png=[renderer PNGDataWithActions:^(__unused UIGraphicsImageRendererContext *ctx){
        CGFloat scale=MIN(112/image.size.width,112/image.size.height),ww=image.size.width*scale,hh=image.size.height*scale;
        [image drawInRect:CGRectMake((112-ww)/2,(112-hh)/2,ww,hh)];
    }];
    return png.length<=180000?png:nil;
}
static NSData *MCDBadgeComparison(UIImage *image);
static BOOL MCDBadgeSimilar(UIImage *a,UIImage *b);
static BOOL MCDBadgeHasColor(UIImage *image){
    NSData *data=MCDBadgeComparison(image);const unsigned char *p=data.bytes;NSUInteger color=0,total=0;
    for(NSUInteger i=0;i+3<data.length;i+=4){int hi=MAX(p[i],MAX(p[i+1],p[i+2])),lo=MIN(p[i],MIN(p[i+1],p[i+2]));
        ++total;if(hi-lo>=20)++color;}
    return total && color*100>=total*3;
}
static BOOL MCDBadgeLit(NSString *text) {
    if(!text||text.length>24)return NO;
    NSString *label=[text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    static NSRegularExpression *regex;
    if(!regex)regex=[NSRegularExpression regularExpressionWithPattern:@"^20[0-9]{2}\\.[0-9]{2}\\.[0-9]{2}\\s*点亮$" options:0 error:nil];
    return [regex firstMatchInString:label options:0 range:NSMakeRange(0,label.length)]!=nil;
}
static void MCDBadgePageTags(UIView *v,UIWindow *w,NSMutableSet<NSString *> *tags,NSUInteger depth,NSUInteger *budget){
    if(!v||depth>28||!*budget||!MCDLive(v,w)||MCDSkipText(v))return;--*budget;
    if([v isKindOfClass:UILabel.class]){NSString *t=MCDTitle(v);if([@[@"我的徽章",@"麦麦徽章",@"全部徽章",@"麦麦24节气",@"粉丝成就",@"会员纪念"] containsObject:t])[tags addObject:t];}
    for(UIView *child in v.subviews)MCDBadgePageTags(child,w,tags,depth+1,budget);
}
// User-armed, badge-only diagnostics. Record code identifiers and public
// control target-action metadata; no property values, account text, tokens,
// raw payloads, or guessed navigation calls.
static BOOL MCDBadgeProbeName(NSString *name) {
    if(!name.length||name.length>120)return NO;
    NSString *lower=name.lowercaseString;
    for(NSString *term in @[@"badge",@"medal",@"achievement",@"honor",@"emblem",@"detail",@"model",@"route",@"initwith",@"setdata",@"item"])
        if([lower containsString:term])return YES;
    return NO;
}
static NSDictionary *MCDBadgeProbeClass(Class cls) {
    NSMutableArray *methods=[NSMutableArray array],*properties=[NSMutableArray array];
    unsigned count=0;Method *list=class_copyMethodList(cls,&count);
    for(unsigned i=0;i<count&&methods.count<32;i++){
        NSString *name=NSStringFromSelector(method_getName(list[i]));
        if(MCDBadgeProbeName(name))[methods addObject:name];
    }
    free(list);count=0;objc_property_t *props=class_copyPropertyList(cls,&count);
    for(unsigned i=0;i<count&&properties.count<32;i++){
        const char *raw=property_getName(props[i]);NSString *name=raw?[NSString stringWithUTF8String:raw]:@"";
        if(MCDBadgeProbeName(name))[properties addObject:name];
    }
    free(props);
    return @{@"class":NSStringFromClass(cls)?:@"",@"methods":methods,@"propertyNames":properties};
}
// V23 routing evidence: actual DetailModel class was observed in the
// native bindModel:/setData: sequence. Record declarations and anonymous
// identity correlations only, never raw fields, IDs, URLs or credentials.
static NSNumber *MCDBadgeObjectIdentity(id object);
static BOOL MCDBadgeModelPropertyName(NSString *name){
    if(!name.length||name.length>120)return NO;
    NSString *lower=name.lowercaseString;
    for(NSString *term in @[@"badge",@"model",@"data",@"image",@"icon",@"name",@"title",@"date",@"time",@"status",@"light",@"material",@"code",@"list",@"earned"])
        if([lower containsString:term])return YES;
    return NO;
}
static NSString *MCDBadgePropertyClass(objc_property_t prop){
    const char *attrs=prop?property_getAttributes(prop):NULL;
    if(!attrs)return @"";
    NSString *type=[[NSString stringWithUTF8String:attrs] componentsSeparatedByString:@","].firstObject;
    if([type hasPrefix:@"T@\""]&&[type hasSuffix:@"\""]&&type.length>4)
        return [type substringWithRange:NSMakeRange(3,type.length-4)];
    return type.length<80?type:@"";
}
static NSDictionary *MCDBadgeTypedSchema(Class cls){
    if(!cls)return @{};
    NSMutableArray *props=[NSMutableArray array];
    unsigned n=0;objc_property_t *list=class_copyPropertyList(cls,&n);
    for(unsigned i=0;i<n&&props.count<45;i++){
        const char *raw=property_getName(list[i]);NSString *name=raw?[NSString stringWithUTF8String:raw]:@"";
        if(!MCDBadgeModelPropertyName(name))continue;
        [props addObject:@{@"name":name,@"declaredType":MCDBadgePropertyClass(list[i])?:@""}];
    }
    free(list);
    return @{@"class":NSStringFromClass(cls)?:@"",@"declaredProperties":props};
}
static id MCDBadgeReadVerifiedGetter(id object,NSString *name,NSString *requiredType){
    // Explicitly user-armed diagnostics only. Require an actual property
    // declaration with an exact object type and a no-argument object getter.
    if(!MCDBadgeRouteProbeEnabled||!MCDArmed||MCDFinished||!object)return nil;
    objc_property_t prop=class_getProperty(object_getClass(object),name.UTF8String);
    if(!prop||![MCDBadgePropertyClass(prop) isEqualToString:requiredType])return nil;
    SEL getter=NSSelectorFromString(name);
    Method method=class_getInstanceMethod(object_getClass(object),getter);
    if(!method||method_getNumberOfArguments(method)!=2)return nil;
    char ret[16]={0};method_getReturnType(method,ret,sizeof(ret));if(ret[0]!='@')return nil;
    IMP imp=method_getImplementation(method);
    @try {return imp?((id(*)(id,SEL))imp)(object,getter):nil;} @catch(__unused NSException *e){return nil;}
}
static NSArray *MCDBadgeDeclaredDetailRefs(id card){
    if(object_getClass(card)!=NSClassFromString(@"MCDBadgeLibraryInfoView"))return @[];
    NSMutableArray *refs=[NSMutableArray array];unsigned n=0;objc_property_t *list=class_copyPropertyList(object_getClass(card),&n);
    for(unsigned i=0;i<n&&refs.count<6;i++){
        NSString *declared=MCDBadgePropertyClass(list[i]);
        if(!([declared hasPrefix:@"MCDBadge"]&&[declared hasSuffix:@"Model"])&&![declared isEqualToString:@"MCDBadgeInfo"])continue;
        NSString *name=[NSString stringWithUTF8String:property_getName(list[i])];
        if(![@[@"model",@"badgeModel",@"detailModel",@"badgeDetailModel",@"data",@"badgeData",@"infoModel",@"badgeInfoModel",@"badgeInfo"] containsObject:name])continue;
        id model=MCDBadgeReadVerifiedGetter(card,name,declared);
        if(model&&object_getClass(model)==NSClassFromString(declared))
            [refs addObject:@{@"property":name,@"class":declared,@"anonymousModelId":MCDBadgeObjectIdentity(model),@"schema":MCDBadgeTypedSchema(object_getClass(model))}];
    }
    free(list);return refs;
}
static NSDictionary *MCDBadgeListModelSchema(UIViewController *top){
    if(object_getClass(top)!=NSClassFromString(@"MCDBadgeViewController"))return @{};
    id models=MCDBadgeReadVerifiedGetter(top,@"badges",@"NSArray");
    if(!models)models=MCDBadgeReadVerifiedGetter(top,@"badges",@"NSMutableArray");
    if(![models isKindOfClass:NSArray.class])return @{@"status":@"typed_array_not_observed"};
    NSMutableArray *schemas=[NSMutableArray array];NSMutableSet *seen=[NSMutableSet set];
    NSUInteger checked=0;
    for(id model in models){
        if(++checked>40)break;
        NSString *name=NSStringFromClass(object_getClass(model));
        if(![name hasPrefix:@"MCDBadge"]||[seen containsObject:name])continue;
        [seen addObject:name];[schemas addObject:MCDBadgeTypedSchema(object_getClass(model))];
        if(schemas.count>=4)break;
    }
    return @{@"count":@([models count]),@"elementSchemas":schemas};
}
static void MCDBadgeProbeButtons(UIView *v,UIWindow *w,NSMutableArray *out,NSUInteger *budget,NSUInteger depth){
    if(!v||!*budget||depth>24||out.count>=6||!MCDLive(v,w))return;--*budget;
    if([v isKindOfClass:UITableViewCell.class]){
        CGRect row=MCDRect(v,w);UITableViewCell *cell=(UITableViewCell *)v;
        if(!MCDNearRect(row,row,0,0,440,197))return;
        for(UIView *card in cell.contentView.subviews){
            CGRect f=MCDRect(card,w);BOOL fits=NO;
            for(int i=0;i<3;i++)if(MCDNearRect(f,row,(double[]){21,158,296}[i],12,123,162))fits=YES;
            if(!fits||!MCDLive(card,w)||!CGRectIntersectsRect(f,w.bounds)||out.count>=6)continue;
            for(UIView *child in card.subviews)if([child isKindOfClass:UIButton.class]){
                CGRect g=MCDRect(child,w);
                if(!mcd_reference_rect(CGRectGetWidth(row),CGRectGetMinX(g)-CGRectGetMinX(f),CGRectGetMinY(g)-CGRectGetMinY(f),CGRectGetWidth(g),CGRectGetHeight(g),0,0,123,162))continue;
                UIButton *button=(UIButton *)child;NSMutableArray *actions=[NSMutableArray array];
                for(id target in button.allTargets){
                    if(target==NSNull.null||actions.count>=12)continue;
                    NSArray *tap=[button actionsForTarget:target forControlEvent:UIControlEventTouchUpInside]?:@[];
                    NSArray *primary=[button actionsForTarget:target forControlEvent:UIControlEventPrimaryActionTriggered]?:@[];
                    NSMutableArray *names=[NSMutableArray array];
                    for(NSString *name in [tap arrayByAddingObjectsFromArray:primary])
                        if([name isKindOfClass:NSString.class]&&name.length<120&&names.count<8)[names addObject:name];
                    [actions addObject:@{@"targetClass":NSStringFromClass([target class])?:@"",@"selectors":names}];
                }
                [out addObject:@{@"cardClass":NSStringFromClass(card.class),@"buttonClass":NSStringFromClass(button.class),
                    @"cardId":MCDBadgeObjectIdentity(card),@"detailModelRefs":MCDBadgeDeclaredDetailRefs(card),
                    @"controlEvents":@((NSUInteger)button.allControlEvents),@"targets":actions,@"gestureCount":@(button.gestureRecognizers.count)}];
            }
        }
        return;
    }
    for(UIView *child in v.subviews)MCDBadgeProbeButtons(child,w,out,budget,depth+1);
}
static NSDictionary *MCDBadgeRouteProbe(UIWindow *w,UIViewController *top) {
    if(!MCDBadgeRouteProbeEnabled||!w||!top||MCDSensitiveController(top))return nil;
    NSMutableSet *tags=[NSMutableSet set];NSUInteger budget=4000;
    MCDBadgePageTags(top.viewIfLoaded,w,tags,0,&budget);
    BOOL list=budget&&([tags containsObject:@"我的徽章"]||[tags containsObject:@"麦麦徽章"])&&
        [tags containsObject:@"全部徽章"]&&[tags containsObject:@"麦麦24节气"]&&[tags containsObject:@"粉丝成就"]&&[tags containsObject:@"会员纪念"];
    if(!list&&!MCDBadgeProbeSawList)return nil;
    if(!list&&MCDLive(MCDTabs(top).tabBar,w)){MCDBadgeProbeSawList=NO;return nil;}
    NSMutableArray *buttons=[NSMutableArray array];
    if(list){budget=4000;MCDBadgeProbeButtons(top.viewIfLoaded,w,buttons,&budget,0);}
    NSMutableDictionary *data=[@{@"page":list?@"badgeList":@"nextUserCapturedDetailCandidate",
        @"controller":MCDBadgeProbeClass(top.class),@"cardButtonActions":buttons} mutableCopy];
    data[@"detailModelSchema"]=MCDBadgeTypedSchema(NSClassFromString(@"MCDBadgeDetailModel"));
    data[@"actualListInfoSchema"]=MCDBadgeTypedSchema(NSClassFromString(@"MCDBadgeInfo"));
    if(list){
        data[@"cardSchema"]=MCDBadgeTypedSchema(NSClassFromString(@"MCDBadgeLibraryInfoView"));
        data[@"listModelSchema"]=MCDBadgeListModelSchema(top);
    }
    if(top.navigationController)data[@"navigationClass"]=NSStringFromClass(top.navigationController.class);
    if(top.presentingViewController)data[@"presenterClass"]=NSStringFromClass(top.presentingViewController.class);
    MCDBadgeProbeSawList=list;
    return data;
}
// Optional, session-only observation of four already verified selectors.
// No private method is called by us; each original implementation is
// forwarded exactly once. Only types and session-local identity numbers
// are logged, never arbitrary properties, object pointers or credentials.
typedef struct {Class cls;SEL sel;Method method;IMP original;IMP observer;} MCDBadgeRouteHook;
static MCDBadgeRouteHook MCDBadgeHooks[4];
static NSMutableArray<NSDictionary *> *MCDBadgeEvents;
static NSMapTable<id,NSNumber *> *MCDBadgeEventIdentities;
static NSUInteger MCDBadgeIdentitySerial=0;
static NSNumber *MCDBadgeObjectIdentity(id object){
    if(!object)return @0;
    NSNumber *known=[MCDBadgeEventIdentities objectForKey:object];
    if(!known){known=@(++MCDBadgeIdentitySerial);[MCDBadgeEventIdentities setObject:known forKey:object];}
    return known;
}
static void MCDBadgeRouteRecord(NSUInteger slot,id receiver,id argument){
    if(!MCDBadgeRouteProbeEnabled||!MCDArmed||MCDFinished||![NSThread isMainThread]||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||MCDBadgeEvents.count>=40)return;
    MCDBadgeRouteHook hook=MCDBadgeHooks[slot];
    if(!hook.cls||object_getClass(receiver)!=hook.cls)return;
    NSMutableDictionary *event=[@{@"selector":NSStringFromSelector(hook.sel)?:@"",
        @"receiverClass":NSStringFromClass(hook.cls)?:@"",@"receiverId":MCDBadgeObjectIdentity(receiver),
        @"argumentClass":argument?NSStringFromClass([argument class]):@"nil",@"argumentId":MCDBadgeObjectIdentity(argument)} mutableCopy];
    if(slot==0)event[@"detailModelRefs"]=MCDBadgeDeclaredDetailRefs(receiver);
    [MCDBadgeEvents addObject:event];
}
static void MCDBadgeRouteForward(NSUInteger slot,id receiver,SEL cmd,id argument){
    IMP original=MCDBadgeHooks[slot].original;
    @try {MCDBadgeRouteRecord(slot,receiver,argument);} @catch(__unused NSException *error){}
    if(original)((void(*)(id,SEL,id))original)(receiver,cmd,argument);
}
static void MCDBadgeButtonObserve(id a,SEL b,id c){MCDBadgeRouteForward(0,a,b,c);}
static void MCDBadgeTapObserve(id a,SEL b,id c){MCDBadgeRouteForward(1,a,b,c);}
static void MCDBadgeDataObserve(id a,SEL b,id c){MCDBadgeRouteForward(2,a,b,c);}
static void MCDBadgeBindObserve(id a,SEL b,id c){MCDBadgeRouteForward(3,a,b,c);}
static void MCDBadgeRouteObservationStop(void){
    for(NSUInteger i=0;i<4;i++){
        MCDBadgeRouteHook hook=MCDBadgeHooks[i];
        if(hook.method&&hook.original&&method_getImplementation(hook.method)==hook.observer)
            method_setImplementation(hook.method,hook.original);
        // Keep originals if another observer has chained ours; never drop a
        // forwarded action after uninstall. Disabled diagnostics do not log.
    }
}
static void MCDBadgeRouteObservationStart(void){
    MCDBadgeRouteObservationStop();
    MCDBadgeEvents=[NSMutableArray array];
    MCDBadgeEventIdentities=[NSMapTable mapTableWithKeyOptions:NSPointerFunctionsWeakMemory|NSPointerFunctionsObjectPointerPersonality valueOptions:NSPointerFunctionsStrongMemory];
    MCDBadgeIdentitySerial=0;
    NSString *classes[]={@"MCDBadgeLibraryInfoView",@"MCDBadgeViewController",@"MCDBadgeDetailViewController",@"MCDBadgeDetailViewController"};
    NSString *selectors[]={@"buttonClick:",@"handleBadgeTap:",@"setData:",@"bindModel:"};
    IMP observers[]={(IMP)MCDBadgeButtonObserve,(IMP)MCDBadgeTapObserve,(IMP)MCDBadgeDataObserve,(IMP)MCDBadgeBindObserve};
    for(NSUInteger i=0;i<4;i++){
        Class cls=NSClassFromString(classes[i]);SEL sel=NSSelectorFromString(selectors[i]);
        if(!cls)continue;
        // Only hook a method declared by the exact app class (not inherited).
        unsigned count=0;Method *methods=class_copyMethodList(cls,&count);Method own=NULL;
        for(unsigned j=0;j<count;j++)if(method_getName(methods[j])==sel){own=methods[j];break;}free(methods);
        if(!own||method_getNumberOfArguments(own)!=3)continue;
        char returnType[16]={0},argumentType[32]={0};
        method_getReturnType(own,returnType,sizeof(returnType));
        method_getArgumentType(own,2,argumentType,sizeof(argumentType));
        if(returnType[0]!='v'||argumentType[0]!='@'){
            [MCDBadgeEvents addObject:@{@"selector":selectors[i],@"receiverClass":classes[i],@"status":@"signature_not_observed"}];continue;
        }
        IMP current=method_getImplementation(own);
        if(!current||current==observers[i]||(MCDBadgeHooks[i].original&&current!=MCDBadgeHooks[i].original))continue;
        MCDBadgeHooks[i]=(MCDBadgeRouteHook){cls,sel,own,current,observers[i]};
        method_setImplementation(own,observers[i]);
        [MCDBadgeEvents addObject:@{@"selector":selectors[i],@"receiverClass":classes[i],@"status":@"observer_installed"}];
    }
}
static NSArray *MCDBadgeRouteObservationEvents(void){return [MCDBadgeEvents copy]?:@[];}
static void MCDBadgeSaveCache(void){
    NSData *data=[NSPropertyListSerialization dataWithPropertyList:MCDBadgeCache format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil];
    if(data.length&&data.length<MCDBadgeMaxCacheBytes)[data writeToURL:MCDBadgeCacheURL() options:NSDataWritingAtomic|NSDataWritingFileProtectionComplete error:nil];
    MCDBadgeUpdateStatus();
}
// Harvest the complete, genuine card after the application's own setter
// configured it. No navigation, API requests, generic image downloads,
// credentials or badge state changes.
static NSDictionary *MCDBadgeCardEntry(UIView *card){
    if(!MCDBadgeShowcaseEnabled||!card||object_getClass(card)!=NSClassFromString(@"MCDBadgeLibraryInfoView"))return nil;
    CGFloat base=440*CGRectGetWidth(card.bounds)/123;
    if(!isfinite(base)||base<200||!mcd_reference_rect(base,0,0,CGRectGetWidth(card.bounds),CGRectGetHeight(card.bounds),0,0,123,162))return nil;
    UIImageView *mainImage=nil;NSString *name=nil,*date=nil;BOOL button=NO;NSUInteger mains=0;
    for(UIView *child in card.subviews){
        CGRect g=child.frame;
        if(!child.hidden&&child.alpha>=.05&&[child isKindOfClass:UIImageView.class]&&mcd_reference_rect(base,g.origin.x,g.origin.y,g.size.width,g.size.height,0,0,123,123)){mainImage=(UIImageView *)child;++mains;}
        if(!child.hidden&&child.alpha>=.05&&[child isKindOfClass:UILabel.class]&&mcd_reference_rect(base,g.origin.x,g.origin.y,g.size.width,g.size.height,0,126,123,18))name=MCDBadgeSafeName(MCDTitle(child));
        if(!child.hidden&&child.alpha>=.05&&[child isKindOfClass:UIButton.class]&&mcd_reference_rect(base,g.origin.x,g.origin.y,g.size.width,g.size.height,0,0,123,162))button=YES;
        if(!child.hidden&&child.alpha>=.05&&[child isMemberOfClass:UIView.class]&&g.origin.y>CGRectGetHeight(card.bounds)*.86&&g.size.height<22*base/440)
            for(UIView *label in child.subviews)if(!label.hidden&&label.alpha>=.05&&[label isKindOfClass:UILabel.class]&&MCDBadgeLit(MCDTitle(label))){date=MCDTitle(label);break;}
    }
    if(!date.length||!name.length||!button||mains!=1||!mainImage.image)return nil;
    if(!MCDBadgeHasColor(mainImage.image))return nil;
    NSData *thumb=MCDBadgeThumb(mainImage.image);if(!thumb)return nil;
    return @{@"png":thumb,@"name":name,@"date":date};
}
static BOOL MCDBadgeStoreEntry(NSDictionary *entry,BOOL stableUpdate){
    if(!entry)return NO;MCDLoadBadgeCache();
    NSString *name=entry[@"name"],*date=entry[@"date"];NSData *thumb=entry[@"png"];
    if(!name.length||!date.length||!thumb.length)return NO;
    if(MCDBadgeNetCatalog){
        NSDictionary *confirmed=nil;
        for(NSDictionary *item in MCDBadgeNetCatalog)if([item[@"name"] isEqual:name]){if(confirmed)return NO;confirmed=item;}
        if(!confirmed)return NO;
        NSString *material=confirmed[@"material"];
        for(NSUInteger i=0;i<MCDBadgeCache.count;i++){
            NSDictionary *old=MCDBadgeCache[i];
            if([old[@"material"] isEqual:material]){
                if([old[@"date"] isEqual:date])return NO;
                NSMutableDictionary *updated=[old mutableCopy];updated[@"date"]=date;MCDBadgeCache[i]=updated;return YES;
            }
        }
        // A real stable native card can also supply the exact confirmed
        // library item before its independent anonymous image load finishes.
        if(MCDBadgeCache.count<MCDBadgeLimit){
            [MCDBadgeCache addObject:@{@"name":name,@"date":date,@"png":thumb,@"material":material,@"icon":confirmed[@"icon"]}];
            return YES;
        }
        return NO;
    }
    NSUInteger match=NSNotFound;
    for(NSUInteger i=0;i<MCDBadgeCache.count;i++){
        NSDictionary *old=MCDBadgeCache[i];
        if([old[@"name"] isEqualToString:name]&&[old[@"date"] isEqualToString:date]){match=i;break;}
    }
    if(match==NSNotFound)for(NSUInteger i=0;i<MCDBadgeCache.count;i++){
        NSDictionary *old=MCDBadgeCache[i];
        if(![old[@"name"] length]&&([old[@"png"] isEqual:thumb]||MCDBadgeSimilar([UIImage imageWithData:old[@"png"]],[UIImage imageWithData:thumb]))){match=i;break;}
    }
    if(match!=NSNotFound){
        NSDictionary *old=MCDBadgeCache[match];
        if(![old[@"name"] length]||(stableUpdate&&![old[@"png"] isEqual:thumb])){MCDBadgeCache[match]=entry;return YES;}
    }else if(MCDBadgeCache.count<MCDBadgeLimit){[MCDBadgeCache addObject:entry];return YES;}
    return NO;
}
static char MCDBadgeInfoAssignmentKey;
@interface MCDLab25BadgeSample : NSObject
@property(nonatomic,strong) NSDictionary *previous;
@property(nonatomic) CFAbsoluteTime previousTime;
@end
@implementation MCDLab25BadgeSample
@end
// Both the existing foreground list pass and native model-assignment
// sampling share the same stability gate. Two samples must be separated
// in time; a single intermediate/reused frame can never enter the cache.
static BOOL MCDBadgeSampleCard(UIView *card,MCDLab25BadgeSample *sample){
    if(!card||!sample)return NO;
    NSDictionary *entry=MCDBadgeCardEntry(card);
    CFAbsoluteTime now=CFAbsoluteTimeGetCurrent();
    if(!entry){sample.previous=nil;sample.previousTime=now;return NO;}
    if(![sample.previous isEqualToDictionary:entry]){
        sample.previous=entry;sample.previousTime=now;return NO;
    }
    if(now-sample.previousTime<0.12)return NO;
    return MCDBadgeStoreEntry(entry,YES);
}
static BOOL MCDBadgeCacheCard(UIView *card){
    if(object_getClass(card)!=NSClassFromString(@"MCDBadgeLibraryInfoView"))return NO;
    MCDLab25BadgeSample *sample=objc_getAssociatedObject(card,&MCDBadgeInfoAssignmentKey);
    if(!sample){
        sample=[MCDLab25BadgeSample new];
        objc_setAssociatedObject(card,&MCDBadgeInfoAssignmentKey,sample,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    return MCDBadgeSampleCard(card,sample);
}
static void MCDBadgeHarvestRows(UIView *v,UIWindow *w,NSUInteger depth,NSUInteger *budget,BOOL *changed){
    if(!v||depth>28||!*budget||!MCDLive(v,w)||MCDSkipText(v)||MCDBadgeCache.count>=MCDBadgeLimit)return;--*budget;
    if([v isKindOfClass:UITableViewCell.class]){
        UITableViewCell *cell=(UITableViewCell *)v;CGRect row=MCDRect(cell,w);
        if(!MCDNearRect(row,row,0,0,440,197))return;
        for(UIView *card in cell.contentView.subviews){
            CGRect f=MCDRect(card,w);BOOL fits=NO;
            for(int i=0;i<3;i++)if(MCDNearRect(f,row,(double[]){21,158,296}[i],12,123,162))fits=YES;
            if(fits&&MCDLive(card,w)&&CGRectContainsRect(w.bounds,CGRectInset(f,0,3))&&MCDBadgeCacheCard(card))*changed=YES;
        }return;
    }
    for(UIView *child in v.subviews)MCDBadgeHarvestRows(child,w,depth+1,budget,changed);
}
static void MCDBadgeHarvest(UIWindow *w,UIViewController *top){
    if(!MCDBadgeShowcaseEnabled||!w||!top||MCDArmed||MCDSensitiveController(top)||MCDLive(MCDTabs(top).tabBar,w))return;
    MCDLoadBadgeCache();if(MCDBadgeCache.count>=MCDBadgeLimit)return;
    NSMutableSet *tags=[NSMutableSet set];NSUInteger budget=4000;
    MCDBadgePageTags(top.viewIfLoaded,w,tags,0,&budget);
    if(!budget||(![tags containsObject:@"我的徽章"]&&![tags containsObject:@"麦麦徽章"])||
       ![tags containsObject:@"全部徽章"]||![tags containsObject:@"麦麦24节气"]||![tags containsObject:@"粉丝成就"]||![tags containsObject:@"会员纪念"])return;
    budget=4000;BOOL changed=NO;MCDBadgeHarvestRows(top.viewIfLoaded,w,0,&budget,&changed);
    if(changed)MCDBadgeSaveCache();else MCDBadgeUpdateStatus();
}
static IMP MCDBadgeInfoSetterOriginal;

static void MCDBadgeInfoSetter(id receiver,SEL cmd,id model){
    IMP original=MCDBadgeInfoSetterOriginal;
    if(original)((void(*)(id,SEL,id))original)(receiver,cmd,model);
    if(![NSThread isMainThread]||object_getClass(receiver)!=NSClassFromString(@"MCDBadgeLibraryInfoView"))return;
    // Invalidate scheduled work even when the next assignment is nil or disabled.
    objc_setAssociatedObject(receiver,&MCDBadgeInfoAssignmentKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if(!MCDBadgeShowcaseEnabled||MCDArmed||object_getClass(model)!=NSClassFromString(@"MCDBadgeInfo"))return;
    // The actual model was assigned by the app. Sample only while that
    // exact assignment remains current; never retain or resurrect a card.
    MCDLab25BadgeSample *generation=[MCDLab25BadgeSample new];
    objc_setAssociatedObject(receiver,&MCDBadgeInfoAssignmentKey,generation,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    __weak UIView *weakCard=receiver;
    for(NSNumber *delay in @[@180,@650,@1500,@2800,@4000]){
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,delay.longLongValue*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
            UIView *card=weakCard;
            if(!card||!MCDBadgeShowcaseEnabled||MCDArmed||
               UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||
               objc_getAssociatedObject(card,&MCDBadgeInfoAssignmentKey)!=generation)return;
            if(MCDBadgeSampleCard(card,generation))MCDBadgeSaveCache();
        });
    }
}
static void MCDBadgeInstallAutoHarvest(void){
    if(MCDBadgeInfoSetterOriginal||!MCDBadgeShowcaseEnabled)return;
    Class cls=NSClassFromString(@"MCDBadgeLibraryInfoView");
    SEL sel=NSSelectorFromString(@"setBadgeInfo:");
    if(!cls)return;
    objc_property_t prop=class_getProperty(cls,"badgeInfo");
    if(!prop||![MCDBadgePropertyClass(prop) isEqualToString:@"MCDBadgeInfo"])return;
    unsigned count=0;Method *methods=class_copyMethodList(cls,&count);Method own=NULL;
    for(unsigned i=0;i<count;i++)if(method_getName(methods[i])==sel){own=methods[i];break;}free(methods);
    if(!own||method_getNumberOfArguments(own)!=3)return;
    char ret[8]={0},arg[16]={0};method_getReturnType(own,ret,sizeof(ret));method_getArgumentType(own,2,arg,sizeof(arg));
    if(ret[0]!='v'||arg[0]!='@')return;
    MCDBadgeInfoSetterOriginal=method_getImplementation(own);
    if(MCDBadgeInfoSetterOriginal)method_setImplementation(own,(IMP)MCDBadgeInfoSetter);
}
#include "MCDBadgeCacheAPI.inc"
static void MCDRestoreBadgePreview(void) {
    [MCDBadgePreview removeFromSuperview];MCDBadgePreview=nil;MCDBadgeAnchor=nil;MCDBadgeDisplayed=nil;MCDBadgeScroll=nil;
}
static NSData *MCDBadgeComparison(UIImage *image) {
    if(!image.CGImage)return nil;
    NSUInteger w=24,h=24;NSMutableData *pixels=[NSMutableData dataWithLength:w*h*4];
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(pixels.mutableBytes,w,h,8,w*4,space,kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);if(!ctx)return nil;
    CGContextSetRGBFillColor(ctx,1,1,1,1);CGContextFillRect(ctx,CGRectMake(0,0,w,h));
    CGImageRef cg=image.CGImage;CGFloat iw=CGImageGetWidth(cg),ih=CGImageGetHeight(cg),scale=MIN(w/iw,h/ih);
    CGContextDrawImage(ctx,CGRectMake((w-iw*scale)/2,(h-ih*scale)/2,iw*scale,ih*scale),cg);
    CGContextRelease(ctx);return pixels;
}
static BOOL MCDBadgeSimilar(UIImage *a,UIImage *b){
    NSData *aa=MCDBadgeComparison(a),*bb=MCDBadgeComparison(b);
    if(aa.length!=bb.length||!aa.length)return NO;
    const unsigned char *p=aa.bytes,*q=bb.bytes;NSUInteger total=0,n=0;
    for(NSUInteger i=0;i<aa.length;i+=4){for(int channel=0;channel<3;channel++){total+=abs((int)p[i+channel]-(int)q[i+channel]);++n;}}
    return n&&((double)total/n)<13;
}
@interface MCDBadgeLocalDetail : UIViewController
@property(nonatomic,strong) NSDictionary *entry;
@end
@implementation MCDBadgeLocalDetail
- (void)viewDidLoad {
    [super viewDidLoad];self.view.backgroundColor=UIColor.systemBackgroundColor;
    self.title=@"徽章本地详情";
    self.navigationItem.rightBarButtonItem=[[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone target:self action:@selector(close)];
    UIImageView *icon=[[UIImageView alloc] initWithImage:[UIImage imageWithData:self.entry[@"png"]]];
    icon.contentMode=UIViewContentModeScaleAspectFit;icon.translatesAutoresizingMaskIntoConstraints=NO;
    UILabel *name=[UILabel new];name.translatesAutoresizingMaskIntoConstraints=NO;name.text=[self.entry[@"name"] length]?self.entry[@"name"]:@"名称待采集";
    name.font=[UIFont preferredFontForTextStyle:UIFontTextStyleTitle2];name.textAlignment=NSTextAlignmentCenter;name.numberOfLines=2;
    UILabel *date=[UILabel new];date.translatesAutoresizingMaskIntoConstraints=NO;
    date.text=[self.entry[@"date"] length]?self.entry[@"date"]:@"点亮日期待采集";
    date.textColor=UIColor.secondaryLabelColor;date.font=[UIFont preferredFontForTextStyle:UIFontTextStyleSubheadline];date.textAlignment=NSTextAlignmentCenter;
    UILabel *note=[UILabel new];note.translatesAutoresizingMaskIntoConstraints=NO;note.text=@"本机缓存预览 · 非麦当劳原生详情页";note.font=[UIFont preferredFontForTextStyle:UIFontTextStyleFootnote];note.textColor=UIColor.secondaryLabelColor;note.textAlignment=NSTextAlignmentCenter;
    for(UIView *v in @[icon,name,date,note])[self.view addSubview:v];
    UILayoutGuide *safe=self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [icon.centerXAnchor constraintEqualToAnchor:safe.centerXAnchor],
        [icon.topAnchor constraintEqualToAnchor:safe.topAnchor constant:20],
        [icon.widthAnchor constraintEqualToConstant:180],[icon.heightAnchor constraintEqualToConstant:180],
        [name.topAnchor constraintEqualToAnchor:icon.bottomAnchor constant:14],[name.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor constant:16],[name.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor constant:-16],
        [date.topAnchor constraintEqualToAnchor:name.bottomAnchor constant:7],[date.leadingAnchor constraintEqualToAnchor:name.leadingAnchor],[date.trailingAnchor constraintEqualToAnchor:name.trailingAnchor],
        [note.topAnchor constraintEqualToAnchor:date.bottomAnchor constant:18],[note.leadingAnchor constraintEqualToAnchor:name.leadingAnchor],[note.trailingAnchor constraintEqualToAnchor:name.trailingAnchor]]];
}
- (void)close{[self.navigationController dismissViewControllerAnimated:YES completion:nil];}
@end
@interface MCDBadgeTapTarget : NSObject
- (void)openBadge:(UIButton *)sender;
@end
@implementation MCDBadgeTapTarget
- (void)openBadge:(UIButton *)sender {
    UIWindow *w=MCDActiveWindow();UIViewController *top=MCDDiagnosticPresenter(w);
    if(!top||!MCDIsMine(top)||MCDSensitiveController(top)||!MCDInside(sender,MCDBadgePreview)||!MCDLive(sender,w)||
       !MCDInside(MCDBadgePreview,top.viewIfLoaded)||sender.tag<0||(NSUInteger)sender.tag>=MCDBadgeDisplayed.count)return;
    MCDBadgeLocalDetail *detail=[MCDBadgeLocalDetail new];detail.entry=MCDBadgeDisplayed[(NSUInteger)sender.tag];
    UINavigationController *nav=[[UINavigationController alloc] initWithRootViewController:detail];
    nav.modalPresentationStyle=UIModalPresentationFormSheet;MCDSettings=nav;
    [top presentViewController:nav animated:YES completion:nil];
}
@end
static MCDBadgeTapTarget *MCDBadgeTap;
@interface MCDBadgeHorizontalScroll : UIScrollView
@end
@implementation MCDBadgeHorizontalScroll
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gestureRecognizer {
    if(gestureRecognizer==self.panGestureRecognizer){
        CGPoint v=[self.panGestureRecognizer velocityInView:self];
        if(fabs(v.x)<=fabs(v.y))return NO;
    }
    return [super gestureRecognizerShouldBegin:gestureRecognizer];
}
@end
static BOOL MCDBadgeInteractionActive(UIWindow *w) {
    return MCDBadgeScroll&&MCDLive(MCDBadgeScroll,w)&&
        (MCDBadgeScroll.tracking||MCDBadgeScroll.dragging||MCDBadgeScroll.decelerating);
}
static void MCDRenderBadgePreview(NSDictionary<NSNumber *,UIView *> *targets) {
    UIView *badge=targets[@0],*prize=targets[@1],*wallet=targets[@2];
    if(!MCDBadgeShowcaseEnabled||!badge||badge.hidden||!prize.hidden||!wallet.hidden||badge.superview!=prize.superview||badge.superview!=wallet.superview){
        MCDRestoreBadgePreview();return;
    }
    MCDLoadBadgeCache(); UIImage *current=nil;
    for(UIView *v in badge.subviews)if([v isKindOfClass:UIImageView.class]&&fabs(v.bounds.size.width-76)<5&&fabs(v.bounds.size.height-76)<5)current=((UIImageView *)v).image;
    NSMutableArray<NSDictionary *> *shown=[NSMutableArray array];
    for(NSDictionary *entry in MCDBadgeCache){UIImage *image=[UIImage imageWithData:entry[@"png"]];if(!image||MCDBadgeSimilar(current,image))continue;[shown addObject:entry];}
    CGRect area=CGRectUnion(prize.frame,wallet.frame);
    if(shown.count==0||CGRectGetWidth(area)<200||CGRectGetHeight(area)<100){MCDRestoreBadgePreview();return;}
    if(MCDBadgeAnchor==badge&&[MCDBadgeDisplayed isEqualToArray:shown]&&MCDBadgePreview.superview==badge.superview&&CGRectEqualToRect(MCDBadgePreview.frame,area))return;
    MCDRestoreBadgePreview();MCDBadgeAnchor=badge;MCDBadgeDisplayed=[shown copy];
    UIView *panel=[[UIView alloc] initWithFrame:area];panel.userInteractionEnabled=YES;panel.backgroundColor=UIColor.secondarySystemBackgroundColor;
    panel.layer.cornerRadius=16;panel.clipsToBounds=YES;
    UILabel *title=[[UILabel alloc] initWithFrame:CGRectMake(10,4,CGRectGetWidth(area)-20,18)];
    title.text=@"已点亮徽章 · 左右滑动";title.font=[UIFont systemFontOfSize:12 weight:UIFontWeightSemibold];title.textAlignment=NSTextAlignmentCenter;
    [panel addSubview:title];
    UIScrollView *scroll=[[MCDBadgeHorizontalScroll alloc] initWithFrame:CGRectMake(0,23,CGRectGetWidth(area),CGRectGetHeight(area)-23)];
    scroll.directionalLockEnabled=YES;scroll.alwaysBounceVertical=NO;scroll.showsVerticalScrollIndicator=NO;
    scroll.showsHorizontalScrollIndicator=YES;scroll.contentInsetAdjustmentBehavior=UIScrollViewContentInsetAdjustmentNever;
    CGFloat cw=CGRectGetWidth(area)/3,ch=CGRectGetHeight(scroll.bounds)/2;
    NSUInteger columns=(shown.count+1)/2;
    scroll.contentSize=CGSizeMake(MAX(CGRectGetWidth(area),columns*cw),CGRectGetHeight(scroll.bounds));
    if(!MCDBadgeTap)MCDBadgeTap=[MCDBadgeTapTarget new];
    for(NSUInteger i=0;i<shown.count;i++){
        NSDictionary *entry=shown[i];NSString *name=[entry[@"name"] length]?entry[@"name"]:@"名称待采集";
        UIButton *tile=[UIButton buttonWithType:UIButtonTypeCustom];tile.frame=CGRectMake((i/2)*cw,(i%2)*ch,cw,ch-2);tile.tag=i;
        tile.accessibilityLabel=name;[tile addTarget:MCDBadgeTap action:@selector(openBadge:) forControlEvents:UIControlEventTouchUpInside];
        UIImageView *iv=[[UIImageView alloc] initWithImage:[UIImage imageWithData:entry[@"png"]]];iv.contentMode=UIViewContentModeScaleAspectFit;
        iv.frame=CGRectMake(7,0,cw-14,MAX(1,ch-17));iv.userInteractionEnabled=NO;[tile addSubview:iv];
        UILabel *label=[[UILabel alloc] initWithFrame:CGRectMake(3,ch-17,cw-6,14)];
        label.text=name;label.textAlignment=NSTextAlignmentCenter;label.font=[UIFont systemFontOfSize:10];label.adjustsFontSizeToFitWidth=YES;label.minimumScaleFactor=.75;label.lineBreakMode=NSLineBreakByTruncatingTail;
        label.userInteractionEnabled=NO;[tile addSubview:label];[scroll addSubview:tile];
    }
    [panel addSubview:scroll];[badge.superview addSubview:panel];MCDBadgePreview=panel;MCDBadgeScroll=scroll;
}
