#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <SceneKit/SceneKit.h>
#import <objc/runtime.h>
#import <dispatch/dispatch.h>
#include <math.h>
#include <assert.h>
#include "MCDBadgeMaterialPolicy.h"
#include "MCDBadgeMaterialNative.inc"
int main(void){
    @autoreleasepool {
        // Framework objects. Synthetic fixed converter operations and
        // colors only: no user assets, renderer, networking or private APIs.
        SCNMaterial *original=[SCNMaterial material],*dest=[SCNMaterial material];
        original.shaderModifiers=@{
          SCNShaderModifierEntryPointSurface:[NSString stringWithUTF8String:MCD_BADGE_SHADER_UNPREMUL],
          SCNShaderModifierEntryPointFragment:[NSString stringWithUTF8String:MCD_BADGE_SHADER_MASK "0.500000" MCD_BADGE_SHADER_MASK_END]
        };
        assert(MCDNativeBadgeCopyMaterialShaders(original,dest));
        assert([dest.shaderModifiers isEqualToDictionary:original.shaderModifiers]);
        original.shaderModifiers=@{SCNShaderModifierEntryPointGeometry:@"arbitrary()"};
        assert(!MCDNativeBadgeCopyMaterialShaders(original,dest));
        original.shaderModifiers=@{SCNShaderModifierEntryPointSurface:[NSString stringWithUTF8String:MCD_BADGE_SHADER_UNPREMUL "discard_fragment();"]};
        assert(!MCDNativeBadgeCopyMaterialShaders(original,dest));
        CGColorSpaceRef rgb=CGColorSpaceCreateWithName(kCGColorSpaceLinearSRGB);
        CGFloat c[]={0.2,0.4,0.6,1.0};
        CGColorRef source=CGColorCreate(rgb,c);CGColorSpaceRelease(rgb);assert(source);
        id value=(__bridge id)source,independent=nil;
        assert(MCDNativeBadgeDirectCGColor(value)==source);
        assert(MCDNativeBadgeCopyCGColor(source,&independent));
        assert(CGColorEqualToColor(source,(__bridge CGColorRef)independent));
        original.diffuse.contents=value;dest.diffuse.contents=independent;
        assert(original.diffuse.contents!=nil&&dest.diffuse.contents!=nil);
        assert(MCDNativeBadgeDirectCGColor(@42)==NULL);
        CGColorRelease(source);
        puts("V70 native SceneKit fixed shader and independent CGColor object roundtrip passed");
    }
    return 0;
}
