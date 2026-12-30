#ifndef MCD_POLICY_H
#define MCD_POLICY_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <math.h>

// Stable feature IDs: 0 stays reserved for native badge-card recognition,
// but never participates in user-hide settings. Do not renumber 1...17.
static inline bool mcd_my_hide_kind_allowed(size_t kind) {
    return kind>=1 && kind<=17;
}

// Home scroll lock may engage only at the real top, never in a drag or
// after a live content/layout change. Hidden trailing rows are separately
// proven against their exact UITableViewCell ownership.
static inline bool mcd_home_scroll_top(double offset,double topInset,double bottomInset,double viewport) {
    return isfinite(offset)&&isfinite(topInset)&&isfinite(bottomInset)&&isfinite(viewport)&&
        topInset>=0&&bottomInset>=0&&viewport>topInset+bottomInset&&fabs(offset+topInset)<=1.0;
}
static inline bool mcd_home_scroll_row_allowed(double minY,double maxY,double visibleBottom,bool ownedHidden) {
    return isfinite(minY)&&isfinite(maxY)&&isfinite(visibleBottom)&&minY>=-1&&maxY>minY&&
        visibleBottom>0&&(maxY<=visibleBottom+1||ownedHidden);
}

// Menu top banner replacement is permitted only for the verified adjacent
// pair of native list frames. The same amount removed from their origin is
// added to each height so both bottom edges and the cart remain unchanged.
static inline double mcd_menu_banner_delta(double topEnd,double bannerTop,double bannerHeight,
        double categoryTop,double productTop,double categoryHeight,double productHeight,double scale) {
    if(!isfinite(topEnd)||!isfinite(bannerTop)||!isfinite(bannerHeight)||!isfinite(categoryTop)||
       !isfinite(productTop)||!isfinite(categoryHeight)||!isfinite(productHeight)||!isfinite(scale)||
       scale<0.7||scale>1.4||bannerHeight<65*scale||bannerHeight>260*scale||
       categoryHeight<60*scale||productHeight<60*scale||topEnd>bannerTop+4*scale||bannerTop-topEnd>12*scale||
       fabs(categoryTop-productTop)>5*scale)return NAN;
    double bannerEnd=bannerTop+bannerHeight;
    if(categoryTop<bannerEnd-1*scale||categoryTop>bannerEnd+2*scale||
       productTop<bannerEnd-1*scale||productTop>bannerEnd+2*scale||
       categoryTop-bannerHeight<topEnd-1*scale||productTop-bannerHeight<topEnd-1*scale)return NAN;
    return bannerHeight;
}

// The promotion carousel can show two dates after midnight or all three.
enum { MCD_COUPON_TODAY=1u, MCD_COUPON_TOMORROW=2u, MCD_COUPON_AFTER_TOMORROW=4u };
static inline bool mcd_coupon_dates_match(unsigned mask) {
    return mask==(MCD_COUPON_TODAY|MCD_COUPON_TOMORROW)||
           mask==(MCD_COUPON_TODAY|MCD_COUPON_TOMORROW|MCD_COUPON_AFTER_TOMORROW);
}
// Only a proven, adjacent native coupon row can extend the Mine header
// exclusion. The caller separately verifies exact row/control geometry.
static inline double mcd_mine_visible_coupon_cut(double profileEnd,double couponStart,double couponEnd,double scale) {
    if(!isfinite(profileEnd)||!isfinite(couponStart)||!isfinite(couponEnd)||!isfinite(scale)||
       scale<0.55||scale>1.5||fabs(couponStart-profileEnd)>20*scale||couponEnd<=couponStart)return NAN;
    return couponEnd+32*scale;
}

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
// Dirty events are consumed only on the two original endpoint slots.
static inline unsigned mcd_dirty_endpoint(size_t n,size_t selected){
    if(n!=4&&n!=5)return 0;
    return selected==0?1u:selected==n-1?2u:0u;
}
// V27. A selection between opposite original endpoints only. No intermediate
// item or re-selection may open the brief visual repair window.
static inline bool mcd_endpoint_switch(size_t n,size_t from,size_t to){
    return from!=to && mcd_dirty_endpoint(n,from) && mcd_dirty_endpoint(n,to);
}
static inline bool mcd_endpoint_live(double elapsed,unsigned ticks,bool sameContext){
    return sameContext && elapsed>=0 && elapsed<0.100 && ticks<12;
}
// An early callback has no authority to change the width or hit geometry.
typedef enum { MCD_PAIR_RECHECK, MCD_PAIR_REHIDE, MCD_PAIR_DEFER, MCD_PAIR_KEEP } MCDPairVisual;
static inline MCDPairVisual mcd_pair_visual(bool exact,bool hidden,bool geometryIntact){
    if(!exact)return MCD_PAIR_RECHECK;
    if(!hidden)return MCD_PAIR_REHIDE;
    return geometryIntact?MCD_PAIR_KEEP:MCD_PAIR_DEFER;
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
// Independent settings entry: primary tab root only, no middle-slot check.
static inline bool mcd_entry_context_allowed(size_t count,size_t selected) {
    return (count==4||count==5)&&(selected==0||selected==count-1);
}
static inline bool mcd_mine_position(double home,double mine,double width) {
    return isfinite(width)&&isfinite(home)&&isfinite(mine)&&width>0&&
        home>0&&home<width/2&&mine>width/2&&mine<width&&mine>home;
}
static inline bool mcd_recovery_needed(bool bound,bool onMine,bool tabExperiment) {
    (void)onMine;(void)tabExperiment;
    return !bound;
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

// V50 cold-start / first-entry bounded observation. One 600ms window per
// page per process; event callbacks do the work, a short display link only
// merges checks of an already confirmed attached table. Success, leaving
// the page, background, modal or timeout all stop it for good.
typedef enum { MCD_DIAG_HOME=0, MCD_DIAG_MINE=1, MCD_DIAG_TABS=2, MCD_DIAG_PAGE_COUNT=3 } MCDDiagPage;
typedef enum {
    MCD_DIAG_ZERO=0, MCD_DIAG_ROOT, MCD_DIAG_LAYOUT, MCD_DIAG_TABLE,
    MCD_DIAG_SHAPE, MCD_DIAG_HIDDEN, MCD_DIAG_REEXPOSED, MCD_DIAG_READY,
    MCD_DIAG_CLICKABLE, MCD_DIAG_STOP, MCD_DIAG_EVENT_COUNT
} MCDDiagEvent;
typedef enum {
    MCD_OBSERVE_STOP_NONE=0, MCD_OBSERVE_STOP_SUCCESS, MCD_OBSERVE_STOP_TIMEOUT,
    MCD_OBSERVE_STOP_LEAVE, MCD_OBSERVE_STOP_MODAL, MCD_OBSERVE_STOP_BACKGROUND,
    MCD_OBSERVE_STOP_IDENTITY, MCD_OBSERVE_STOP_DISABLED
} MCDObserveStop;
enum { MCD_OBSERVE_MAX_TICKS=80 };
static inline bool mcd_observe_can_start(bool armed,bool consumed,bool active,bool context,bool enabled) {
    return armed && !consumed && !active && context && enabled;
}
static inline bool mcd_observe_live(double elapsed,unsigned ticks,bool sameGeneration,bool context,bool done) {
    return sameGeneration && context && !done && isfinite(elapsed) &&
           elapsed>=0 && elapsed<0.600 && ticks<MCD_OBSERVE_MAX_TICKS;
}
// A presenter lookup returning nil is not one state. Modal, keyboard and
// inactive suspend standalone attempts without burning their retry budget;
// a plain tab transition may still receive visual-only pre-display work on
// an explicitly verified selected root, never structural changes.
typedef enum {
    MCD_PRESENTER_READY=0, MCD_PRESENTER_NO_WINDOW, MCD_PRESENTER_NON_KEY,
    MCD_PRESENTER_KEYBOARD, MCD_PRESENTER_INACTIVE, MCD_PRESENTER_ALERT,
    MCD_PRESENTER_MODAL, MCD_PRESENTER_TRANSITION, MCD_PRESENTER_DETACHED
} MCDPresenterReason;
typedef enum {
    MCD_PRESENTER_ACT_ALLOW=0, MCD_PRESENTER_ACT_RETRY,
    MCD_PRESENTER_ACT_SUSPEND, MCD_PRESENTER_ACT_VISUAL_ONLY
} MCDPresenterAction;
static inline MCDPresenterAction mcd_presenter_action(MCDPresenterReason reason) {
    switch(reason) {
        case MCD_PRESENTER_READY: return MCD_PRESENTER_ACT_ALLOW;
        case MCD_PRESENTER_TRANSITION: return MCD_PRESENTER_ACT_VISUAL_ONLY;
        case MCD_PRESENTER_KEYBOARD:
        case MCD_PRESENTER_INACTIVE:
        case MCD_PRESENTER_ALERT:
        case MCD_PRESENTER_MODAL: return MCD_PRESENTER_ACT_SUSPEND;
        default: return MCD_PRESENTER_ACT_RETRY;
    }
}
static inline bool mcd_presenter_visual_allowed(MCDPresenterReason reason,bool selectedRoot,bool sensitive) {
    return !sensitive && selectedRoot &&
           (reason==MCD_PRESENTER_READY || reason==MCD_PRESENTER_TRANSITION);
}
// Standalone install/verify attempts are single-flight: a ready event
// supersedes the queued 120ms fallback instead of running beside it.
static inline bool mcd_attempt_current(unsigned long long scheduled,unsigned long long current,bool sameGeneration) {
    return scheduled!=0 && scheduled==current && sameGeneration;
}
// Glass button frames are only a ready signal when the complete set is
// finite, at least 44pt, ordered without overlap and vertically aligned.
// The Objective-C side still revalidates window hit delivery itself.
static inline bool mcd_glass_frames_legal(size_t count,size_t expected,bool finite,bool minSize,bool ordered,bool aligned) {
    return expected>=2 && expected<=5 && count==expected && finite && minSize && ordered && aligned;
}
#endif
