#ifndef MCD_POLICY_H
#define MCD_POLICY_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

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
static inline bool mcd_row_order(const MCDTabKind *kinds, size_t count) {
    if (!kinds || (count != 4 && count != 5)) return false;
    if (kinds[0] != MCD_HOME || kinds[1] != MCD_DRAW || kinds[count-2] != MCD_MALL || kinds[count-1] != MCD_MINE) return false;
    return count==4 || kinds[2]==MCD_GOLD;
}
static inline bool mcd_can_filter(const MCDTabKind *kinds, size_t count, size_t selected) {
    return selected==0 && mcd_row_order(kinds,count);
}
static inline bool mcd_item_class(const char *name) {
    return name && !strcmp(name,"MCDTabItemView");
}
// Coordinates relative to the bar, in points. No device-specific screen width.
static inline bool mcd_slot(size_t n,size_t i,double width,double x,double y,double w,double h) {
    if ((n!=4 && n!=5) || i>=n || !isfinite(width) || width<=0) return false;
    double cell=width/n;
    return fabs(x-i*cell)<=2 && fabs(w-cell)<=2 && fabs(y)<=2 && fabs(h-49)<=2;
}
static inline bool mcd_at_home_row(const MCDTabKind *k,size_t n,bool known,size_t index) {
    return known ? mcd_can_filter(k,n,index) : mcd_row_order(k,n);
}
static inline bool mcd_middle(size_t n, size_t i) {
    return (n==4 || n==5) && i>0 && i<n-1;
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

// Require the two preserved outer boundaries to coincide with the actual
// middle items. Never extend a cover into the first or last slot.
static inline bool mcd_cover_band(size_t n, double width, double left, double right) {
    return (n==4 || n==5) && isfinite(width) && width>=200 &&
           isfinite(left) && isfinite(right) && left>0 && right>left && right<width &&
           fabs(left-width/n)<=0.5 && fabs(right-(width-width/n))<=0.5;
}
static inline double mcd_preview_center(double width, bool mine) {
    return width*(mine ? 0.75 : 0.25);
}
static inline bool mcd_session_ok(bool home, bool row, bool sharedGesture,
                                  bool assistive, bool edges, bool center) {
    return home && row && !sharedGesture && !assistive && edges && center;
}
#endif
