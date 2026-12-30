#include "MCDPolicy.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    for(unsigned dates=0;dates<16;++dates)
        assert(mcd_coupon_dates_match(dates)==(dates==3||dates==7));
    assert(mcd_mine_visible_coupon_cut(127,127,267,1)==299);
    assert(mcd_mine_visible_coupon_cut(127,137,277,1)==309);
    assert(mcd_mine_visible_coupon_cut(127,127,267,0.8)==267+32*0.8);
    assert(isnan(mcd_mine_visible_coupon_cut(127,180,320,1)));
    assert(isnan(mcd_mine_visible_coupon_cut(127,127,127,1)));
    assert(isnan(mcd_mine_visible_coupon_cut(127,127,267,0)));
    assert(isnan(mcd_mine_visible_coupon_cut(NAN,127,267,1)));
    assert(mcd_tab_kind("首页")==MCD_HOME);
    assert(mcd_tab_kind("我的")==MCD_MINE);
    assert(mcd_tab_kind("积分抽奖")==MCD_DRAW);
    assert(mcd_tab_kind("麦金卡")==MCD_GOLD);
    assert(mcd_tab_kind("My Gold")==MCD_GOLD);
    assert(mcd_tab_kind("麦麦商城")==MCD_MALL);
    assert(mcd_tab_kind("M-Mall")==MCD_MALL);
    assert(mcd_tab_kind("点餐")==MCD_UNKNOWN);
    assert(mcd_tab_kind("支付")==MCD_UNKNOWN);
    assert(mcd_tab_kind("更多优惠")==MCD_UNKNOWN);
    MCDTabKind a[]={MCD_HOME,MCD_DRAW,MCD_GOLD,MCD_MALL,MCD_MINE};
    assert(mcd_can_filter(a,5,0));
    assert(!mcd_can_filter(a,5,1));
    assert(!mcd_can_filter(a,4,0));
    assert(mcd_keep(MCD_HOME)&&mcd_keep(MCD_MINE));
    assert(!mcd_keep(MCD_DRAW)&&!mcd_keep(MCD_GOLD)&&!mcd_keep(MCD_MALL));
    a[2]=MCD_UNKNOWN;
    assert(!mcd_can_filter(a,5,0));
    a[2]=MCD_DRAW;
    assert(!mcd_can_filter(a,5,0));
    MCDTabKind four[]={MCD_HOME,MCD_DRAW,MCD_MALL,MCD_MINE};
    assert(mcd_tab_kind("奖励计划")==MCD_DRAW);
    assert(mcd_can_filter(four,4,0));
    assert(!mcd_can_filter(four,4,3));
    four[1]=MCD_GOLD;
    assert(!mcd_can_filter(four,4,0));
    four[1]=MCD_DRAW; four[2]=MCD_UNKNOWN;
    assert(!mcd_can_filter(four,4,0));
    MCDTabKind swapped[]={MCD_HOME,MCD_MALL,MCD_GOLD,MCD_DRAW,MCD_MINE};
    assert(!mcd_can_filter(swapped,5,0));
    assert(mcd_item_class("MCDTabItemView"));
    assert(!mcd_item_class(NULL) && !mcd_item_class("Other.MCDTabItemView"));
    assert(!mcd_item_class("MCDTabItemView2") && !mcd_item_class("UITabBar"));
    assert(!mcd_slot(0,0,440,0,0,88,49) && !mcd_slot(5,5,440,440,0,88,49));
    assert(!mcd_slot(5,0,440,0,0,88,16) && !mcd_slot(5,0,440,0,0,88,83));
    assert(!mcd_slot(5,0,440,3,0,88,49) && !mcd_slot(5,0,440,0,3,88,49));
    assert(!mcd_slot(5,0,440,0,0,92,49) && !mcd_slot(5,0,NAN,0,0,88,49));
    assert(!mcd_middle(3,1) && !mcd_middle(6,3) && !mcd_middle(5,5));
    unsigned ordered=0, valid=0;
    for (size_t n=4;n<=5;n++) {
        unsigned total=1, hidden=0;
        for (size_t i=0;i<n;i++) {
            double width=440.0/n;
            assert(mcd_slot(n,i,440,width*i,0,width,49));
            assert(mcd_middle(n,i)==(i>0 && i+1<n));
            hidden+=mcd_middle(n,i);
            total*=6;
        }
        assert(hidden==n-2);
        for (unsigned packed=0;packed<total;packed++) {
            MCDTabKind k[5]={0};
            unsigned seq=packed;
            for (size_t j=0;j<n;j++) { k[j]=(MCDTabKind)(seq%6); seq/=6; }
            bool exact=k[0]==MCD_HOME && k[1]==MCD_DRAW && k[n-2]==MCD_MALL &&
                       k[n-1]==MCD_MINE && (n==4 || k[2]==MCD_GOLD);
            assert(!mcd_at_home_row(k,n,false,(size_t)-1));
            for (size_t sel=0;sel<=n;sel++) {
                bool pass=mcd_at_home_row(k,n,true,sel);
                assert(pass==(exact && sel==0));
                valid+=pass; ++ordered;
            }
        }
    }
    assert(valid==2 && ordered==53136);
    assert(mcd_settings_label("语言")==1 && mcd_settings_label("缓存")==2);
    assert(mcd_settings_label("隐私")==4 && mcd_settings_label("隐私政策摘要")==8);
    assert(mcd_settings_label("个人信息共享清单")==16 && mcd_settings_label("联系客服")==32);
    assert(mcd_settings_label("关于麦当劳")==64);
    assert(mcd_settings_label("关于麦当劳APP")==64 && mcd_settings_label("关于麦当劳 APP")==64);
    assert(!mcd_settings_label(NULL) && !mcd_settings_label("其他设置") && !mcd_settings_label("关于麦当劳 "));
    for (unsigned mask=0;mask<128;mask++) {
        unsigned count=0;
        for (unsigned j=mask;j;j&=(j-1)) ++count;
        assert(!mcd_settings_match(false,mask));
        assert(mcd_settings_match(true,mask)==(count==7));
    }
    for (unsigned bits=0;bits<4;bits++) {
        MCDEntry e=mcd_entry(bits&1,bits&2);
        assert((e==MCD_CUSTOM_ENTRY)==(bits==3));
    }
    double ys[]={130,207,282,334,387,439,491};
    assert(mcd_settings_order(ys,80,920));
    for (unsigned i=0;i<7;i++) {
        double orig=ys[i]; ys[i]=NAN;
        assert(!mcd_settings_order(ys,80,920)); ys[i]=orig;
        ys[i]=i?ys[i-1]:80; assert(!mcd_settings_order(ys,80,920)); ys[i]=orig;
    }
    assert(mcd_settings_slot(500,526,52,920));
    assert(!mcd_settings_slot(500,510,52,920));
    assert(!mcd_settings_slot(500,526,52,580));
    assert(!mcd_settings_slot(500,526,40,920));
    for (MCDMode mode=MCD_READ;mode<=MCD_PREVIEW;mode++) {
        for (unsigned b=0;b<32;b++) {
            MCDRequest r={0}; mcd_arm(&r,mode,100);
            r.candidate=(b&16)!=0;
            MCDMode result=mcd_step(&r,101,b&1,b&2,b&4,b&8);
            assert(result==(b==29?mode:MCD_IDLE));
            if (!(b&1) || b==29) assert(!mcd_pending(&r,102));
            else assert(r.candidate==((b&6)==4));
        }
        MCDRequest job={0};
        assert(mcd_step(&job,1,true,false,true,true)==MCD_IDLE);
        mcd_arm(&job,mode,1);
        assert(mcd_step(&job,2,true,true,true,true)==MCD_IDLE);
        assert(mcd_step(&job,3,true,false,true,false)==MCD_IDLE);
        assert(mcd_step(&job,4,true,false,false,false)==MCD_IDLE);
        assert(mcd_step(&job,5,true,false,true,true)==MCD_IDLE);
        assert(mcd_step(&job,6,true,false,true,false)==MCD_IDLE);
        assert(mcd_step(&job,7,true,false,true,true)==mode);
        assert(mcd_step(&job,8,true,false,true,true)==MCD_IDLE);
        mcd_arm(&job,mode,10);
        assert(mcd_step(&job,54,true,false,true,false)==MCD_IDLE);
        assert(mcd_step(&job,55,true,false,true,true)==MCD_IDLE && !job.mode);
        mcd_arm(&job,mode,10);
        for (int i=0;i<MCD_MAX_POLLS;i++) assert(!mcd_step(&job,11,true,false,true,false));
        assert(!mcd_step(&job,12,true,false,true,true) && !job.mode);
        mcd_arm(&job,mode,10);
        job=(MCDRequest){0};
        assert(!mcd_step(&job,11,true,false,true,true));
    }
    unsigned pass=0;
    for (unsigned i=0;i<64;i++) {
        bool ok=mcd_gesture_allowed(i&1,i&2,i&4,i&8,i&16,i&32);
        assert(ok==(i==15)); pass+=ok;
    }
    assert(pass==1);
    for (unsigned i=0;i<7;i++) {
        assert(mcd_three_finger_eligible(i,true)==(i==3));
        assert(!mcd_three_finger_eligible(i,false));
    }
    assert(mcd_ui_label("首页")==MCD_HOME && mcd_ui_label("关于麦当劳APP")==16);
    assert(mcd_ui_label("麦乐送")==31 && mcd_ui_label("企业团餐")==40);
    assert(!mcd_ui_label("用户13800138000") && !mcd_ui_label("登录") && !mcd_ui_label(NULL));
    assert(mcd_diagnostic_capacity(4,899) && !mcd_diagnostic_capacity(5,0) && !mcd_diagnostic_capacity(0,900));
    for (unsigned flags=0;flags<16;flags++) for (size_t pages=0;pages<7;pages++) {
        assert(mcd_manual_can_capture(flags&1,flags&2,flags&4,flags&8,pages)==(flags==9 && pages<5));
        assert(mcd_manual_can_export(flags&1,flags&4,flags&8,pages)==((flags==9 || flags==11) && pages>0 && pages<=5));
    }
    MCDTabKind realRow[]={MCD_HOME,MCD_DRAW,MCD_GOLD,MCD_MALL,MCD_MINE};
    for (unsigned selected=0;selected<6;selected++) for(unsigned flags=0;flags<8;flags++)
        assert(mcd_native_entry_allowed(realRow,5,selected,flags&1,flags&2,flags&4)==(flags==7&&(selected==0||selected==4)));
    assert(!mcd_native_entry_allowed(realRow,4,0,true,true,true));
    realRow[4]=MCD_MALL; assert(!mcd_native_entry_allowed(realRow,5,0,true,true,true));
    assert(mcd_ui_label("我的徽章")==49 && mcd_ui_label("条款与规则")==64 && mcd_ui_label("后天")==67);
    assert(!mcd_my_hide_kind_allowed(0) && !mcd_my_hide_kind_allowed((size_t)-1));
    assert(mcd_home_scroll_top(-44,44,34,770));
    assert(!mcd_home_scroll_top(90,44,34,770));
    assert(!mcd_home_scroll_top(-44,44,34,70));
    assert(!mcd_home_scroll_top(NAN,44,34,770));
    for(unsigned y=0;y<1000;y++)for(unsigned h=1;h<1000;h+=11){
        assert(mcd_home_scroll_row_allowed(y,y+h,700,false)==(y+h<=701));
        assert(mcd_home_scroll_row_allowed(y,y+h,700,true));
    }
    assert(!mcd_home_scroll_row_allowed(20,10,700,true));
    assert(!mcd_home_scroll_row_allowed(20,20,700,true));
    assert(!mcd_home_scroll_row_allowed(740,790,720,false));
    assert(!mcd_home_scroll_row_allowed(NAN,10,700,true));
    assert(mcd_menu_banner_delta(130,138,150,289,289,550,550,1)==150);
    assert(isnan(mcd_menu_banner_delta(160,138,150,300,300,550,550,1)));
    assert(isnan(mcd_menu_banner_delta(100,140,100,240,240,550,550,1)));
    assert(isnan(mcd_menu_banner_delta(130,138,150,300,330,550,550,1)));
    assert(isnan(mcd_menu_banner_delta(130,138,150,600,600,550,550,1)));
    assert(isnan(mcd_menu_banner_delta(130,138,NAN,300,300,550,550,1)));
    for(unsigned size=70;size<=240;size++)for(unsigned gap=0;gap<=40;gap++){
        double top=130+size+gap,delta=mcd_menu_banner_delta(120,130,size,top,top,400,400,1);
        assert((gap<=2&&delta==size)||(gap>2&&isnan(delta)));
        if(isfinite(delta))assert(fabs((top-delta)+(400+delta)-(top+400))<1e-9);
    }
    for(size_t k=1;k<64;k++) assert(mcd_my_hide_kind_allowed(k)==(k<=17));
    for(unsigned mask=0;mask<(1u<<18);mask++){
        unsigned accepted=0;
        for(size_t k=0;k<18;k++) if((mask&(1u<<k))&&mcd_my_hide_kind_allowed(k)) accepted|=1u<<k;
        assert(accepted==(mask&~1u));
    }
    assert(mcd_reference_rect(440,258,48,164,112,258,48,164,112));
    assert(mcd_reference_rect(440,293,1,129,53,293,1,129,53));
    assert(mcd_reference_rect(440,0,159,440,401,0,159,440,401));
    assert(!mcd_reference_rect(440,0,0,440,401,0,159,440,401));
    assert(!mcd_reference_rect(440,258,48,229,112,258,48,164,112));
    assert(!mcd_reference_rect(800,258,48,164,112,258,48,164,112));
    assert(mcd_reference_rect(440,15,15,410,386,15,15,410,386));
    assert(mcd_reference_rect(440,0,0,440,91,0,0,440,91));
    assert(mcd_reference_rect(440,156,44,128,147,156,44,128,147));
    assert(mcd_reference_rect(440,0,0,440,57,0,0,440,57));
    MCDTabKind offlineRow[]={MCD_HOME,MCD_DRAW,MCD_MALL,MCD_MINE};
    assert(mcd_native_entry_allowed(offlineRow,4,0,true,true,true));
    assert(mcd_native_entry_allowed(offlineRow,4,3,true,true,true));
    assert(!mcd_native_entry_allowed(offlineRow,4,2,true,true,true));
    assert(mcd_reference_rect(440,0,126,123,18,0,126,123,18));
    for(size_t n=0;n<=6;n++) for(size_t index=0;index<7;index++)
        assert(mcd_entry_context_allowed(n,index)==((n==4||n==5)&&(index==0||index==n-1)));
    assert(mcd_mine_position(44,396,440)); assert(mcd_mine_position(110,330,440));
    assert(mcd_mine_position(55,385,440)); assert(!mcd_mine_position(330,110,440));
    assert(!mcd_mine_position(44,220,440)); assert(!mcd_mine_position(44,440,440));
    for(unsigned flags=0;flags<8;flags++)
        assert(mcd_recovery_needed(flags&1,flags&2,flags&4)==!(flags&1));
    for(size_t n=0;n<=7;n++){
        assert(mcd_standalone_target(n,false)==((n==4||n==5)?0:n));
        assert(mcd_standalone_target(n,true)==((n==4||n==5)?n-1:n));
    }
    for(size_t n=0;n<=7;n++)for(size_t i=0;i<=7;i++)for(unsigned compact=0;compact<2;compact++)
        assert(mcd_standalone_allowed(n,i,compact)==((n==4||n==5)&&i<n&&(!compact||i==0||i==n-1)));
    MCDTabKind dynamicRow[]={MCD_HOME,MCD_UNKNOWN,MCD_GOLD,MCD_UNKNOWN,MCD_MINE};
    assert(mcd_native_compact_allowed(dynamicRow,5,0,true,true,true));
    assert(mcd_native_compact_allowed(dynamicRow,5,4,true,true,true));
    assert(!mcd_native_compact_allowed(dynamicRow,5,2,true,true,true));
    assert(!mcd_native_compact_allowed(dynamicRow,5,0,false,true,true));
    assert(!mcd_native_compact_allowed(dynamicRow,5,0,true,false,true));
    assert(!mcd_native_compact_allowed(dynamicRow,5,0,true,true,false));
    dynamicRow[2]=MCD_MINE;assert(!mcd_native_compact_allowed(dynamicRow,5,0,true,true,true));
    assert(mcd_tab_kind("麦有礼")==MCD_MALL);
    assert(mcd_native_compact_allowed(offlineRow,4,3,true,true,true));
    for(size_t a=0;a<=14;a++)for(size_t b=0;b<=14;b++)for(unsigned k=0;k<=14;k++)
      assert(mcd_compact_progress(a,b,k)==(k<13&&b>a&&b<=13));
    for(unsigned flags=0;flags<128;flags++)
        assert(mcd_bar_lock_eligible(flags&1,flags&2,flags&4,flags&8,flags&16,flags&32,flags&64)==(flags==127));
    for(size_t n=0;n<=7;n++)for(size_t i=0;i<=7;i++)
        assert(mcd_dirty_endpoint(n,i)==((n==4||n==5)?i==0?1u:i==n-1?2u:0u:0u));
    for(size_t n=0;n<=7;n++)for(size_t from=0;from<=7;from++)for(size_t to=0;to<=7;to++)
        assert(mcd_endpoint_switch(n,from,to)==((n==4||n==5)&&
            ((from==0&&to==n-1)||(to==0&&from==n-1))));
    assert(!mcd_endpoint_switch(5,(size_t)-1,0));
    assert(mcd_endpoint_live(0,0,true)&&mcd_endpoint_live(.099,11,true));
    assert(!mcd_endpoint_live(.100,0,true)&&!mcd_endpoint_live(.020,12,true));
    assert(!mcd_endpoint_live(.01,1,false)&&!mcd_endpoint_live(-.1,1,true));
    assert(!mcd_endpoint_live(NAN,0,true)&&!mcd_endpoint_live(INFINITY,0,true));
    for(unsigned bits=0;bits<8;bits++)
        assert(mcd_pair_visual(bits&1,bits&2,bits&4)==(!(bits&1)?MCD_PAIR_RECHECK:
            !(bits&2)?MCD_PAIR_REHIDE:!(bits&4)?MCD_PAIR_DEFER:MCD_PAIR_KEEP));
    // V50 bounded observation: one window, hard 600ms/tick/generation stops.
    for(unsigned bits=0;bits<32;bits++)
        assert(mcd_observe_can_start(bits&1,bits&2,bits&4,bits&8,bits&16)==(bits==25));
    assert(mcd_observe_live(0,0,true,true,false));
    assert(mcd_observe_live(.599,MCD_OBSERVE_MAX_TICKS-1,true,true,false));
    assert(!mcd_observe_live(.600,0,true,true,false));
    assert(!mcd_observe_live(.601,0,true,true,false));
    assert(!mcd_observe_live(.100,MCD_OBSERVE_MAX_TICKS,true,true,false));
    assert(!mcd_observe_live(.100,1,false,true,false));
    assert(!mcd_observe_live(.100,1,true,false,false));
    assert(!mcd_observe_live(.100,1,true,true,true));
    assert(!mcd_observe_live(-.001,0,true,true,false));
    assert(!mcd_observe_live(NAN,0,true,true,false));
    assert(!mcd_observe_live(INFINITY,0,true,true,false));
    // Presenter nil is classified; modal/keyboard/inactive never allow work.
    assert(mcd_presenter_action(MCD_PRESENTER_READY)==MCD_PRESENTER_ACT_ALLOW);
    assert(mcd_presenter_action(MCD_PRESENTER_TRANSITION)==MCD_PRESENTER_ACT_VISUAL_ONLY);
    for(int reason=MCD_PRESENTER_KEYBOARD;reason<=MCD_PRESENTER_MODAL;reason++)
        assert(mcd_presenter_action((MCDPresenterReason)reason)==MCD_PRESENTER_ACT_SUSPEND);
    assert(mcd_presenter_action(MCD_PRESENTER_NO_WINDOW)==MCD_PRESENTER_ACT_RETRY);
    assert(mcd_presenter_action(MCD_PRESENTER_NON_KEY)==MCD_PRESENTER_ACT_RETRY);
    assert(mcd_presenter_action(MCD_PRESENTER_DETACHED)==MCD_PRESENTER_ACT_RETRY);
    for(int reason=0;reason<=MCD_PRESENTER_DETACHED;reason++)for(unsigned bits=0;bits<4;bits++)
        assert(mcd_presenter_visual_allowed((MCDPresenterReason)reason,bits&1,bits&2)==
               (bits==1&&(reason==MCD_PRESENTER_READY||reason==MCD_PRESENTER_TRANSITION)));
    // Single-flight attempts: superseded or stale-generation work is dead.
    assert(mcd_attempt_current(7,7,true));
    assert(!mcd_attempt_current(6,7,true));
    assert(!mcd_attempt_current(7,7,false));
    assert(!mcd_attempt_current(0,0,true));
    // Glass ready frames need the complete, aligned, ordered set.
    for(size_t count=0;count<=6;count++)for(size_t expected=0;expected<=6;expected++)
      for(unsigned bits=0;bits<16;bits++)
        assert(mcd_glass_frames_legal(count,expected,bits&1,bits&2,bits&4,bits&8)==
               (bits==15&&count==expected&&expected>=2&&expected<=5));
    // The lottery placeholder label can never become the badge kind.
    assert(mcd_tab_kind("积分抽奖")==MCD_DRAW && mcd_tab_kind("积分抽奖")!=MCD_HOME);
    puts("V50 bounded observation, presenter reasons, single-flight attempts and glass-frame legality passed; V27 endpoint switch (512 routes), timeout, pair visibility + coalesced refresh + independent vector artwork + independent target + compact fallback + independent entry + home/My fixed geometry + labels + confirmed native entry + manual diagnostic passed: 50 mapping cases; 112 manual capture/export cases; 64 eligibility states;  53136 tab cases, 256 title/row masks, exact row order and safe gap tests, 64 request states + lifecycle sequences");
}
