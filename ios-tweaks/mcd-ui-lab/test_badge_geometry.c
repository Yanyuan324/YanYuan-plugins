#include "MCDBadgeGeometryPolicy.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
int main(void) {
    const size_t not_found=INT64_MAX;
    size_t checks=0;
    for(size_t n=0;n<=128;n++) {
        assert(MCDBadgePrimitiveRangeValid(not_found,0,n,not_found)==(n>0));
        assert(!MCDBadgePrimitiveRangeValid(not_found,1,n,not_found));
        assert(!MCDBadgePrimitiveRangeValid(SIZE_MAX,0,n,not_found));
        for(size_t l=0;l<=130;l++) for(size_t r=0;r<=130;r++) {
            assert(MCDBadgePrimitiveRangeValid(l,r,n,not_found)==(n>0&&l+r<=n));
            ++checks;
        }
        assert(!MCDBadgePrimitiveRangeValid(1,SIZE_MAX,n,not_found));
    }
    printf("V69 geometry: %zu explicit range checks and default sentinel / overflow negatives passed\n",checks);
    return 0;
}
