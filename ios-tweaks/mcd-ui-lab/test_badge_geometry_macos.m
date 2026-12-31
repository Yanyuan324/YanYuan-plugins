#import <Foundation/Foundation.h>
#import <SceneKit/SceneKit.h>
#include "MCDBadgeGeometryPolicy.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    @autoreleasepool {
        // Same public constructors as the native glTF conversion. No app
        // data, assets, renderer, GPU context, network or signer required.
        uint16_t indices[]={0,1,2,0,2,3};
        NSData *data=[NSData dataWithBytes:indices length:sizeof(indices)];
        SCNGeometryElement *element=[SCNGeometryElement geometryElementWithData:data primitiveType:SCNGeometryPrimitiveTypeTriangles primitiveCount:2 bytesPerIndex:sizeof(uint16_t)];
        assert(element!=nil);
        NSRange actual=element.primitiveRange;
        printf("SceneKit actual native default range: %lu/%lu (NSNotFound=%lu)\n",(unsigned long)actual.location,(unsigned long)actual.length,(unsigned long)NSNotFound);
        assert(MCDBadgePrimitiveRangeValid(actual.location,actual.length,element.primitiveCount,NSNotFound));
        // The canonical Apple default, regardless of SDK getter normalization.
        assert(MCDBadgePrimitiveRangeIsFull(NSNotFound,0,NSNotFound));
        assert(MCDBadgePrimitiveRangeValid(NSNotFound,0,2,NSNotFound));
        assert(!MCDBadgePrimitiveRangeValid(NSNotFound,1,2,NSNotFound));
        SCNGeometryElement *copy=[SCNGeometryElement geometryElementWithData:[NSData dataWithBytes:element.data.bytes length:element.data.length] primitiveType:element.primitiveType primitiveCount:element.primitiveCount bytesPerIndex:element.bytesPerIndex];
        assert(copy!=nil);
        if(!MCDBadgePrimitiveRangeIsFull(actual.location,actual.length,NSNotFound))copy.primitiveRange=actual;
        assert(NSEqualRanges(copy.primitiveRange,actual));
        element.primitiveRange=NSMakeRange(1,1);
        NSRange explicit=element.primitiveRange;
        assert(MCDBadgePrimitiveRangeValid(explicit.location,explicit.length,2,NSNotFound));
        copy.primitiveRange=explicit;assert(NSEqualRanges(copy.primitiveRange,explicit));
        assert(!MCDBadgePrimitiveRangeValid(1,2,2,NSNotFound));
        puts("V69 SceneKit default and explicit primitive-range roundtrip passed");
    }
    return 0;
}
