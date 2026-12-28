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
    if (!strcmp(title, "积分抽奖")) return MCD_DRAW;
    if (!strcmp(title, "麦金卡") || !strcmp(title, "My Gold")) return MCD_GOLD;
    if (!strcmp(title, "麦麦商城") || !strcmp(title, "M-Mall")) return MCD_MALL;
    return MCD_UNKNOWN;
}
static inline bool mcd_can_filter(const MCDTabKind *kinds, size_t count, size_t selected) {
    if (!kinds || count != 5 || selected >= count || kinds[selected] != MCD_HOME) return false;
    unsigned mask=0;
    for (size_t i=0;i<count;i++) {
        if (kinds[i] < MCD_HOME || kinds[i] > MCD_MALL) return false;
        unsigned b=1u<<(unsigned)kinds[i];
        if (mask & b) return false;
        mask |= b;
    }
    return mask == ((1u<<MCD_HOME)|(1u<<MCD_MINE)|(1u<<MCD_DRAW)|(1u<<MCD_GOLD)|(1u<<MCD_MALL));
}
static inline bool mcd_keep(MCDTabKind k) { return k==MCD_HOME||k==MCD_MINE; }
#endif
