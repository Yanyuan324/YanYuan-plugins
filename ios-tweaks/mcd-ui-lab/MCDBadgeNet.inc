// V26: passively inspect only the three owner-verified, read-only badge
// API responses. No request construction, signing, credential extraction,
// replays, raw payload persistence, or mutation of original responses.
#import "MCDBadgeNetPolicy.h"
#import <stdatomic.h>
#import <CommonCrypto/CommonDigest.h>
static atomic_bool MCDBadgeNetOn=false;
static atomic_uint MCDBadgeNetEpoch=1;
static const NSUInteger MCDBadgeNetMaxBody=256*1024;
static unsigned MCDBadgeNetBumpEpoch(void){return atomic_fetch_add(&MCDBadgeNetEpoch,1)+1;}
static BOOL MCDBadgeNetEnabled(void){return atomic_load(&MCDBadgeNetOn);}
static void MCDBadgeNetSetEnabled(BOOL on){
    bool before=atomic_exchange(&MCDBadgeNetOn,(bool)on);
    if(before!=(bool)on)MCDBadgeNetBumpEpoch();
}
static NSURLComponents *MCDBadgeNetURLParts(NSURL *url){
    if(!url)return nil;
    NSURLComponents *c=[NSURLComponents componentsWithURL:url resolvingAgainstBaseURL:NO];
    return [c.scheme isEqualToString:@"https"]&&!c.user&&!c.password&&!c.fragment&&!c.port&&!c.query?c:nil;
}
static MCDBadgeNetKind MCDBadgeNetURL(NSURL *url,NSString *method){
    NSURLComponents *c=MCDBadgeNetURLParts(url);
    return c?mcd_badge_net_route(c.host.lowercaseString.UTF8String,c.percentEncodedPath.UTF8String,method.UTF8String):MCD_BADGE_NET_NONE;
}
static unsigned MCDBadgeNetTicket(NSURL *url,NSString *method){
    return MCDBadgeNetEnabled()&&MCDBadgeNetURL(url,method)!=MCD_BADGE_NET_NONE?atomic_load(&MCDBadgeNetEpoch):0;
}
static NSString *MCDBadgeNetName(id value){
    if(![value isKindOfClass:NSString.class]||![value length]||[value length]>40)return nil;
    return value;
}
static BOOL MCDBadgeNetValidMaterial(id value){
    return [value isKindOfClass:NSString.class]&&mcd_badge_material_code([value UTF8String]);
}
static NSURL *MCDBadgeNetIconURL(id value){
    if(![value isKindOfClass:NSString.class]||[value length]>160)return nil;
    NSURL *url=[NSURL URLWithString:value];NSURLComponents *c=MCDBadgeNetURLParts(url);
    return c&&mcd_badge_icon_path(c.host.lowercaseString.UTF8String,c.percentEncodedPath.UTF8String)?url:nil;
}
static BOOL MCDBadgeNetTrue(id v){return v&&CFGetTypeID((__bridge CFTypeRef)v)==CFBooleanGetTypeID()&&[v boolValue];}
static BOOL MCDBadgeNetBool(id v){return v&&CFGetTypeID((__bridge CFTypeRef)v)==CFBooleanGetTypeID();}
static NSString *MCDBadgeNetOwnerHash(id value){
    // Locally partition the cache without persisting the account identifier.
    if(![value isKindOfClass:NSString.class]||![value length]||[value length]>128)return nil;
    NSData *d=[value dataUsingEncoding:NSUTF8StringEncoding];if(!d.length||d.length>512)return nil;
    unsigned char hash[CC_SHA256_DIGEST_LENGTH];CC_SHA256(d.bytes,(CC_LONG)d.length,hash);
    NSMutableString *out=[NSMutableString stringWithCapacity:64];
    for(NSUInteger i=0;i<sizeof(hash);i++)[out appendFormat:@"%02x",hash[i]];
    return out;
}
static NSDictionary *MCDBadgeNetExtract(NSData *bytes,MCDBadgeNetKind kind,NSString *material){
    if(!bytes.length||bytes.length>MCDBadgeNetMaxBody)return nil;
    id obj=[NSJSONSerialization JSONObjectWithData:bytes options:0 error:nil];
    if(![obj isKindOfClass:NSDictionary.class]||!MCDBadgeNetTrue(obj[@"success"])||
       ![obj[@"code"] isKindOfClass:NSNumber.class]||[obj[@"code"] integerValue]!=200)return nil;
    id data=obj[@"data"];if(![data isKindOfClass:NSDictionary.class])return nil;
    if(kind==MCD_BADGE_NET_IDENTITY){
        // This exact field was verified equal to the badge bag userId in
        // both genuine portal responses. Hash locally; do not inspect or
        // retain any other account profile field.
        id portal=data[@"portalUserInfo"];
        if(![portal isKindOfClass:NSDictionary.class])return nil;
        NSString *owner=MCDBadgeNetOwnerHash(portal[@"meddyId"]);
        return owner?@{@"identity":owner}:@{@"identityAbsent":@YES};
    }
    if(kind==MCD_BADGE_NET_LIBRARY){
        id list=data[@"badgeInfoList"],total=data[@"totalBadgeCount"],earned=data[@"activatedBadgeCount"];
        if(![list isKindOfClass:NSArray.class]||[list count]>100||![total isKindOfClass:NSNumber.class]||
           ![earned isKindOfClass:NSNumber.class]||[total integerValue]!=(NSInteger)[list count]||
           [earned integerValue]<0||[earned integerValue]>40)return nil;
        NSMutableArray *items=[NSMutableArray array];NSMutableSet *codes=[NSMutableSet set],*names=[NSMutableSet set];
        for(id item in list){
            if(![item isKindOfClass:NSDictionary.class]||!MCDBadgeNetBool(item[@"unlocked"]))return nil;
            if(!MCDBadgeNetTrue(item[@"unlocked"]))continue;
            NSString *name=MCDBadgeNetName(item[@"badgeName"]),*code=item[@"materialCode"];NSURL *icon=MCDBadgeNetIconURL(item[@"picUrl"]);
            if(!name||!MCDBadgeNetValidMaterial(code)||!icon||[codes containsObject:code]||[names containsObject:name])return nil;
            [codes addObject:code];[names addObject:name];[items addObject:@{@"name":name,@"material":code,@"icon":icon.absoluteString}];
        }
        if(items.count!=(NSUInteger)[earned integerValue])return nil;
        return @{@"library":items};
    }
    if(kind==MCD_BADGE_NET_BAG){
        id infos=data[@"badgeInfos"];NSString *owner=MCDBadgeNetOwnerHash(data[@"userId"]);
        if(!owner||![infos isKindOfClass:NSArray.class]||[infos count]>40)return nil;
        NSMutableDictionary *codes=[NSMutableDictionary dictionary];
        for(id item in infos){
            if(![item isKindOfClass:NSDictionary.class])return nil;
            NSString *name=MCDBadgeNetName(item[@"badgeName"]),*code=item[@"materialCode"];
            if(!name||!MCDBadgeNetValidMaterial(code)||codes[code])return nil;
            codes[code]=name;
        }
        return @{@"bag":codes,@"owner":owner};
    }
    if(kind==MCD_BADGE_NET_DETAIL){
        NSString *name=MCDBadgeNetName(data[@"badgeName"]),*time=data[@"lightTime"];
        if(!name||!MCDBadgeNetValidMaterial(material)||![time isKindOfClass:NSString.class]||[time length]!=10||
           [time rangeOfString:@"^20[0-9]{2}-[0-9]{2}-[0-9]{2}$" options:NSRegularExpressionSearch].location==NSNotFound)return nil;
        return @{@"detail":@{@"material":material,@"name":name,@"date":[[time stringByReplacingOccurrencesOfString:@"-" withString:@"."] stringByAppendingString:@" 点亮"]}};
    }
    return nil;
}
static void MCDBadgeNetReceive(NSDictionary *clean,unsigned ticket);
static void MCDBadgeNetObserveResponse(NSURL *url,NSString *method,NSData *bytes,NSURLResponse *response,NSError *error,unsigned ticket){
    if(!ticket||ticket!=atomic_load(&MCDBadgeNetEpoch)||!MCDBadgeNetEnabled()||error||
       ![response isKindOfClass:NSHTTPURLResponse.class]||((NSHTTPURLResponse *)response).statusCode!=200||
       ![url isEqual:response.URL]||!bytes.length||bytes.length>MCDBadgeNetMaxBody)return;
    MCDBadgeNetKind kind=MCDBadgeNetURL(url,method);if(kind==MCD_BADGE_NET_NONE)return;
    NSString *material=kind==MCD_BADGE_NET_DETAIL?url.lastPathComponent:nil;
    NSData *copy=[bytes copy];
    // Decode off the request callback; the original app receives its exact
    // response regardless of parse success. No raw JSON reaches main/cache.
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0),^{
        if(ticket!=atomic_load(&MCDBadgeNetEpoch)||!MCDBadgeNetEnabled())return;
        NSDictionary *clean=nil;
        @try{clean=MCDBadgeNetExtract(copy,kind,material);}@catch(__unused NSException *e){}
        if(clean)dispatch_async(dispatch_get_main_queue(),^{if(ticket==atomic_load(&MCDBadgeNetEpoch)&&MCDBadgeNetEnabled())MCDBadgeNetReceive(clean,ticket);});
    });
}
@interface MCDLab26BadgeBody : NSObject
@property(nonatomic,strong) NSMutableData *data;
@property(nonatomic) unsigned ticket;
@property(nonatomic) BOOL bypass;
@end
@implementation MCDLab26BadgeBody
@end
static char MCDBadgeNetBodyKey,MCDBadgeNetTaskTicketKey;
static void MCDBadgeNetAttachTaskTicket(NSURLSessionTask *task,unsigned ticket){
    if(task&&ticket)objc_setAssociatedObject(task,&MCDBadgeNetTaskTicketKey,@(ticket),OBJC_ASSOCIATION_RETAIN_NONATOMIC);
}
static void MCDBadgeNetObserveChunk(NSURLSessionTask *task,NSData *data){
    if(!task||!data.length)return;
    MCDLab26BadgeBody *state=objc_getAssociatedObject(task,&MCDBadgeNetBodyKey);
    if(!state){
        unsigned t=[objc_getAssociatedObject(task,&MCDBadgeNetTaskTicketKey) unsignedIntValue];
        if(t!=atomic_load(&MCDBadgeNetEpoch)||!MCDBadgeNetEnabled())return;
        if(!t||![task.response isKindOfClass:NSHTTPURLResponse.class]||((NSHTTPURLResponse *)task.response).statusCode!=200||
           ![task.originalRequest.URL isEqual:task.response.URL])return;
        state=[MCDLab26BadgeBody new];state.ticket=t;state.data=[NSMutableData data];
        objc_setAssociatedObject(task,&MCDBadgeNetBodyKey,state,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    }
    if(state.bypass)return;
    if(state.ticket!=atomic_load(&MCDBadgeNetEpoch)||!MCDBadgeNetEnabled()||data.length>MCDBadgeNetMaxBody-state.data.length){
        state.bypass=YES;state.data=nil;return;
    }
    [state.data appendData:data];
}
static void MCDBadgeNetObserveDone(NSURLSessionTask *task,NSError *error){
    MCDLab26BadgeBody *state=objc_getAssociatedObject(task,&MCDBadgeNetBodyKey);
    objc_setAssociatedObject(task,&MCDBadgeNetTaskTicketKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if(!state)return;
    objc_setAssociatedObject(task,&MCDBadgeNetBodyKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    if(!state.bypass)MCDBadgeNetObserveResponse(task.originalRequest.URL,task.originalRequest.HTTPMethod,state.data,task.response,error,state.ticket);
}
