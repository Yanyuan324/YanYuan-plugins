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
    if (!strcmp(title, "麦麦商城") || !strcmp(title, "麦有礼") || !strcmp(title, "M-Mall")) return MCD_MALL;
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
    return known && mcd_can_filter(k,n,index);
}
static inline bool mcd_middle(size_t n, size_t i) {
    return (n==4 || n==5) && i>0 && i<n-1;
}
static inline bool mcd_keep(MCDTabKind k) { return k==MCD_HOME||k==MCD_MINE; }

// Validated native tab entry, specifically the original five-item layout.
static inline bool mcd_native_entry_allowed(const MCDTabKind *k,size_t n,size_t selected,
    bool mapped,bool geometry,bool hit) {
    return (n==4||n==5) && (selected==0 || selected==n-1) && mapped && geometry && hit && mcd_row_order(k,n);
}
// For explicit hide-middle, changing marketing labels do not define the
// target. All slot geometry/controls/item identities must already match;
// endpoints must be verified, and no extra Home/Mine may occur in the middle.
static inline bool mcd_native_compact_allowed(const MCDTabKind *k,size_t n,size_t selected,
    bool mapped,bool geometry,bool hit) {
    if(!k||(n!=4&&n!=5)||(selected!=0&&selected!=n-1)||!mapped||!geometry||!hit||
       k[0]!=MCD_HOME||k[n-1]!=MCD_MINE)return false;
    for(size_t i=1;i<n-1;i++)if(mcd_keep(k[i]))return false;
    return true;
}
static inline bool mcd_compact_progress(size_t previous,size_t current,unsigned pass) {
    return pass<13&&current>previous&&current<=13;
}
// Entry and request policy. A request is local to one foreground window.
enum { MCD_SETTINGS_COUNT=7, MCD_MAX_POLLS=36 };
static inline unsigned mcd_settings_label(const char *s) {
    static const char *const known[]={"语言","缓存","隐私","隐私政策摘要",
                                     "个人信息共享清单","联系客服","关于麦当劳"};
    if (!s) return 0;
    if (!strcmp(s,"关于麦当劳APP") || !strcmp(s,"关于麦当劳 APP")) return 1u<<6;
    for (unsigned i=0;i<MCD_SETTINGS_COUNT;i++) if (!strcmp(s,known[i])) return 1u<<i;
    return 0;
}
// Exact ordered screenshot markers; separate rows, no missing/skipped entries.
static inline bool mcd_settings_match(bool title,unsigned mask) {
    return title && mask==((1u<<MCD_SETTINGS_COUNT)-1);
}
static inline bool mcd_settings_order(const double *ys,double titleY,double bottom) {
    if (!ys || !isfinite(titleY) || !isfinite(bottom)) return false;
    double prior=titleY;
    for (unsigned i=0;i<MCD_SETTINGS_COUNT;i++) {
        if (!isfinite(ys[i]) || ys[i]-prior<24 || ys[i]>=bottom) return false;
        prior=ys[i];
    }
    return true;
}
static inline bool mcd_settings_slot(double lastBottom,double buttonTop,double buttonHeight,double safeBottom) {
    return isfinite(lastBottom) && isfinite(buttonTop) && isfinite(buttonHeight) &&
           isfinite(safeBottom) && buttonTop-lastBottom>=24 &&
           buttonHeight>=44 && buttonHeight<=60 && buttonTop+buttonHeight<=safeBottom-8;
}
typedef enum { MCD_NO_ENTRY, MCD_CUSTOM_ENTRY } MCDEntry;
static inline MCDEntry mcd_entry(bool settings,bool safeCustom) {
    return settings && safeCustom ? MCD_CUSTOM_ENTRY : MCD_NO_ENTRY;
}
typedef enum { MCD_IDLE, MCD_READ, MCD_PREVIEW } MCDMode;
typedef struct { MCDMode mode; double deadline; unsigned polls; bool candidate; } MCDRequest;
static inline void mcd_arm(MCDRequest *s, MCDMode mode,double now) {
    *s=(MCDRequest){mode,now+45.0,0,false};
}
static inline bool mcd_pending(const MCDRequest *s,double now) {
    return (s->mode==MCD_READ || s->mode==MCD_PREVIEW) &&
           now<s->deadline && s->polls<MCD_MAX_POLLS;
}
static inline MCDMode mcd_step(MCDRequest *s,double now,bool sameWindow,
                                bool onSettings,bool eligible,bool sameRow) {
    if (!mcd_pending(s,now) || !sameWindow) { *s=(MCDRequest){0}; return MCD_IDLE; }
    ++s->polls;
    bool ok=!onSettings && eligible;
    if (ok && sameRow && s->candidate) {
        MCDMode mode=s->mode;
        *s=(MCDRequest){0}; return mode;
    }
    s->candidate=ok;
    return MCD_IDLE;
}
// No gesture outside a verified foreground home, during editing or accessibility modes.
static inline bool mcd_gesture_allowed(bool active,bool home,bool sameHost,bool quiet,
                                        bool keyboard,bool assistive) {
    return active && home && sameHost && quiet && !keyboard && !assistive;
}
static inline bool mcd_three_finger_eligible(unsigned touches,bool safePoint) {
    return touches==3 && safePoint;
}
enum { MCD_DIAG_MAX_PAGES=5, MCD_DIAG_MAX_NODES=900 };
static inline bool mcd_diagnostic_capacity(size_t pages,size_t nodes) {
    return pages<MCD_DIAG_MAX_PAGES && nodes<MCD_DIAG_MAX_NODES;
}
// Manual diagnosis never proceeds without an explicit action and eligible context.
static inline bool mcd_manual_can_capture(bool armed,bool finished,bool exporting,bool eligible,size_t pages) {
    return armed && !finished && !exporting && eligible && mcd_diagnostic_capacity(pages,0);
}
static inline bool mcd_manual_can_export(bool armed,bool exporting,bool eligible,size_t pages) {
    return armed && !exporting && eligible && pages>0 && pages<=MCD_DIAG_MAX_PAGES;
}
// Never report arbitrary text: fixed user-visible feature categories only.
static inline int mcd_ui_label(const char *s) {
    if (!s) return 0;
    MCDTabKind tab=mcd_tab_kind(s);
    if (tab!=MCD_UNKNOWN) return (int)tab;
    unsigned setting=mcd_settings_label(s);
    if (setting) for(unsigned i=0;i<MCD_SETTINGS_COUNT;i++) if(setting==(1u<<i)) return 10+i;
    static const char *const known[]={"设置","麦乐送","到店取餐","甜品站","麦咖啡","麦麦日历","亲子乐园",
        "车道取餐","派对预定","派对预订","企业团餐","更多优惠","去领取","领券","会员日领券",
        "麦当劳APP更便宜！","麦当劳APP更便宜!","麦当劳APP更便宜","我的优惠券",
        "我的徽章","我的奖品","麦当劳钱包","我的订单","我的收藏","发票管理","我的地址","车辆管理","小组件","学生专属","宝贝管理","送卡券","兑换券","投诉与建议","经营证照公示","条款与规则","今日可用","明天","后天"};
    for(unsigned i=0;i<sizeof known/sizeof *known;i++) if(!strcmp(s,known[i])) return 30+i;
    return 0;
}
// Match a known rect relative to its row, using the verified 440pt layout.
static inline bool mcd_reference_rect(double baseWidth,double dx,double dy,double actualW,double actualH,
                                      double x,double y,double expectedW,double expectedH) {
    double k=baseWidth/440.0;
    return isfinite(k) && k>=0.85 && k<=1.15 &&
        fabs(dx-x*k)<=5 && fabs(dy-y*k)<=5 && fabs(actualW-expectedW*k)<=5 && fabs(actualH-expectedH*k)<=5;
}
static inline double mcd_preview_center(double width, bool mine) {
    return width*(mine ? 0.75 : 0.25);
}
// Independent settings entry: primary tab root only, no middle-slot check.
static inline bool mcd_entry_context_allowed(size_t count,size_t selected) {
    return (count==4||count==5)&&(selected==0||selected==count-1);
}
static inline bool mcd_mine_position(double home,double mine,double width) {
    return isfinite(width)&&isfinite(home)&&isfinite(mine)&&width>0&&
        home>0&&home<width/2&&mine>width/2&&mine<width&&mine>home;
}
static inline bool mcd_recovery_needed(bool bound,bool onMine,bool tabExperiment) {
    return !bound||(onMine&&tabExperiment);
}
// A failed full-width attempt may retain original native button dimensions;
// a failed compact attempt must return to original edge positions.
typedef enum { MCD_BALANCE_EDGE, MCD_BALANCE_FULL, MCD_BALANCE_COMPACT } MCDBalanceMode;
static inline MCDBalanceMode mcd_balance_fallback(MCDBalanceMode mode) {
    return mode==MCD_BALANCE_FULL?MCD_BALANCE_COMPACT:MCD_BALANCE_EDGE;
}
// Independent surface may select only the already verified endpoints.
static inline size_t mcd_standalone_target(size_t count,bool mine){
    return (count==4||count==5)?(mine?count-1:0):count;
}
static inline bool mcd_standalone_allowed(size_t count,size_t index,bool compact){
    return (count==4||count==5)&&index<count&&(!compact||index==0||index==count-1);
}
// Suppress only the single proven original bar while glass owns the
// visible root. No global or unrelated tab bar is affected.
static inline bool mcd_bar_lock_eligible(bool activeLock,bool enabled,bool ownsHidden,bool sameBar,bool sameRoot,bool sameModel,bool panel) {
    return activeLock&&enabled&&ownsHidden&&sameBar&&sameRoot&&sameModel&&panel;
}
#endif
