// Shared verified native material adapters; no UIKit, app account, or renderer.
// GLTFKit2 emits immutable CGColorRef for untextured material factors.
static CGColorRef MCDNativeBadgeDirectCGColor(id value){
    static Class colorClass=Nil;
    static dispatch_once_t once;
    dispatch_once(&once,^{
        CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
        const CGFloat components[]={0,0,0,1};
        CGColorRef color=space?CGColorCreate(space,components):NULL;
        if(space)CGColorSpaceRelease(space);
        if(color){colorClass=object_getClass((__bridge id)color);CGColorRelease(color);}
    });
    if(!colorClass||object_getClass(value)!=colorClass)return NULL;
    CFTypeRef type=(__bridge CFTypeRef)value;
    return CFGetTypeID(type)==CGColorGetTypeID()?(CGColorRef)type:NULL;
}
static BOOL MCDNativeBadgeCopyCGColor(CGColorRef color,id *out){
    if(!color||CGColorGetPattern(color))return NO;
    CGColorSpaceRef space=CGColorGetColorSpace(color);
    CGColorSpaceModel model=space?CGColorSpaceGetModel(space):kCGColorSpaceModelUnknown;
    size_t count=CGColorGetNumberOfComponents(color);
    const CGFloat *v=CGColorGetComponents(color);
    if(!v||!((model==kCGColorSpaceModelRGB&&count==4)||(model==kCGColorSpaceModelMonochrome&&count==2)))return NO;
    for(size_t i=0;i<count;i++)if(!isfinite(v[i])||fabs(v[i])>16)return NO;
    if(v[count-1]<0||v[count-1]>1)return NO;
    CGColorRef independent=CGColorCreate(space,v);
    if(!independent)return NO;*out=CFBridgingRelease(independent);return *out!=nil;
}
static BOOL MCDNativeBadgeCopyMaterialShaders(SCNMaterial *source,SCNMaterial *dest){
    NSDictionary *modifiers=source.shaderModifiers;
    if(!modifiers)return YES;
    if(![modifiers isKindOfClass:NSDictionary.class]||modifiers.count>2)return NO;
    if(!modifiers.count)return YES;
    NSString *surface=nil,*fragment=nil;
    for(id key in modifiers){
        id code=modifiers[key];
        if(![key isKindOfClass:NSString.class]||![code isKindOfClass:NSString.class]||
           ![code length]||[code length]>256||![code canBeConvertedToEncoding:NSASCIIStringEncoding])return NO;
        if([key isEqual:SCNShaderModifierEntryPointSurface])surface=code;
        else if([key isEqual:SCNShaderModifierEntryPointFragment])fragment=code;
        else return NO;
    }
    // Reject embedded NUL and any non-ASCII content before C-string parse.
    const char *s=surface?surface.UTF8String:NULL,*f=fragment?fragment.UTF8String:NULL;
    if((surface&&(!s||strlen(s)!=surface.length))||(fragment&&(!f||strlen(f)!=fragment.length)))return NO;
    MCDBadgeMaterialPolicy policy={0};char rebuiltSurface[256],rebuiltFragment[128];
    if(!MCDBadgeParseMaterialPolicy(s,f,&policy)||!MCDBadgeMakeMaterialShaders(&policy,rebuiltSurface,sizeof(rebuiltSurface),rebuiltFragment,sizeof(rebuiltFragment)))return NO;
    NSMutableDictionary *safe=[NSMutableDictionary dictionary];
    if(rebuiltSurface[0])safe[SCNShaderModifierEntryPointSurface]=[NSString stringWithUTF8String:rebuiltSurface];
    if(rebuiltFragment[0])safe[SCNShaderModifierEntryPointFragment]=[NSString stringWithUTF8String:rebuiltFragment];
    // Assign only strings generated from fixed operations and bounded scalars.
    dest.shaderModifiers=[safe copy];return YES;
}
