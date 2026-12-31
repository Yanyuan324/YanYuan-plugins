#ifndef MCD_BADGE_GEOMETRY_POLICY_H
#define MCD_BADGE_GEOMETRY_POLICY_H
#include <stdbool.h>
#include <stddef.h>

// SceneKit's documented default is NSMakeRange(NSNotFound, 0):
// the entire element, not an out-of-bounds explicit subrange.
// https://developer.apple.com/documentation/scenekit/scngeometryelement/primitiverange
static inline bool MCDBadgePrimitiveRangeIsFull(size_t location, size_t length, size_t notFound) {
    return location == notFound && length == 0;
}
static inline bool MCDBadgePrimitiveRangeValid(size_t location, size_t length, size_t primitiveCount, size_t notFound) {
    if (!primitiveCount) return false;
    if (location == notFound) return MCDBadgePrimitiveRangeIsFull(location, length, notFound);
    return location <= primitiveCount && length <= primitiveCount - location;
}
#endif
