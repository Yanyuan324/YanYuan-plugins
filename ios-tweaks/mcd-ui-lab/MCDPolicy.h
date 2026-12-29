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

// All calls are on the main queue. Re-activation never resets this budget.
enum { MCD_PROMPT_LIMIT = 31 };
typedef struct { unsigned attempts; bool queued, shown; } MCDPromptState;
static inline bool mcd_queue_prompt(MCDPromptState *p) {
    if (p->shown || p->queued || p->attempts >= MCD_PROMPT_LIMIT) return false;
    p->queued = true;
    return true;
}
static inline bool mcd_begin_prompt(MCDPromptState *p) {
    if (!p->queued) return false;
    p->queued = false;
    if (p->shown || p->attempts >= MCD_PROMPT_LIMIT) return false;
    ++p->attempts;
    return true;
}
static inline void mcd_prompt_visible(MCDPromptState *p, bool visible) {
    if (visible) p->shown = true;
}
static inline bool mcd_target_unchanged(size_t count, size_t current,
                                        bool sameItems, bool matches, bool home) {
    return (count == 4 || count == 5) && current == count && sameItems && matches && home;
}
#endif
