#ifndef MCD_POLICY_H
#define MCD_POLICY_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

typedef enum { MCD_UNKNOWN, MCD_HOME, MCD_MINE, MCD_DRAW, MCD_GOLD, MCD_MALL } MCDTabKind;
static inline MCDTabKind mcd_tab_kind(const char *title) {
    if (!title) return MCD_UNKNOWN;
    if (!strcmp(title, "首页") || !strcmp(title, "Home")) return MCD_HOME;
    if (!strcmp(title, "我的") || !strcmp(title, "Mine") || !strcmp(title, "My Account")) return MCD_MINE;
    if (!strcmp(title, "积分抽奖") || !strcmp(title, "奖励计划")) return MCD_DRAW;
    if (!strcmp(title, "麦金卡") || !strcmp(title, "My Gold")) return MCD_GOLD;
    if (!strcmp(title, "麦麦商城") || !strcmp(title, "M-Mall")) return MCD_MALL;
    return MCD_UNKNOWN;
}
static inline bool mcd_can_filter(const MCDTabKind *kinds, size_t count, size_t selected) {
    if (!kinds || (count != 4 && count != 5) || selected != 0) return false;
    if (kinds[0] != MCD_HOME || kinds[1] != MCD_DRAW || kinds[count-2] != MCD_MALL || kinds[count-1] != MCD_MINE) return false;
    return count==4 || kinds[2]==MCD_GOLD;
}
static inline bool mcd_keep(MCDTabKind k) { return k==MCD_HOME||k==MCD_MINE; }
#endif
