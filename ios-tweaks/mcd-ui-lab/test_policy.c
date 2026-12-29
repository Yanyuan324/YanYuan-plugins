#include "MCDPolicy.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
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
    MCDPromptState p={0};
    assert(mcd_queue_prompt(&p));
    assert(!mcd_queue_prompt(&p)); // duplicate activation
    assert(mcd_begin_prompt(&p));
    assert(!mcd_begin_prompt(&p)); // no outstanding timer
    mcd_prompt_visible(&p,false);
    assert(!p.shown && mcd_queue_prompt(&p)); // no completion or no visible window
    mcd_prompt_visible(&p,true); // success while the retry is pending
    mcd_prompt_visible(&p,false);
    assert(p.shown && !mcd_begin_prompt(&p) && !mcd_queue_prompt(&p));
    assert(p.attempts==1);
    MCDPromptState blocked={0};
    for (unsigned i=0;i<MCD_PROMPT_LIMIT;i++) {
        assert(mcd_queue_prompt(&blocked) && !mcd_queue_prompt(&blocked));
        assert(mcd_begin_prompt(&blocked));
        mcd_prompt_visible(&blocked,false);
    }
    assert(blocked.attempts==31 && !mcd_queue_prompt(&blocked));
    assert(!mcd_begin_prompt(&blocked));
    unsigned accepted=0, cases=0;
    for (size_t n=0;n<=6;n++) for (size_t live=0;live<=6;live++)
        for (unsigned bits=0;bits<8;bits++) {
            bool eligible=mcd_target_unchanged(n,live,bits&1,bits&2,bits&4);
            assert(eligible==((n==4 || n==5) && live==n && bits==7));
            accepted+=eligible; ++cases;
        }
    assert(accepted==2 && cases==392);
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
            assert(mcd_at_home_row(k,n,false,(size_t)-1)==exact);
            for (size_t sel=0;sel<=n;sel++) {
                bool pass=mcd_at_home_row(k,n,true,sel);
                assert(pass==(exact && sel==0));
                valid+=pass; ++ordered;
            }
        }
    }
    assert(valid==2 && ordered==53136);
    assert(mcd_cover_band(5,440,88,352));
    assert(mcd_cover_band(4,440,110,330));
    assert(!mcd_cover_band(3,440,88,352));
    assert(!mcd_cover_band(5,440,87,352));
    assert(!mcd_cover_band(5,440,88,353));
    assert(!mcd_cover_band(5,NAN,88,352));
    assert(!mcd_cover_band(5,440,NAN,352));
    assert(!mcd_cover_band(5,440,350,90));
    assert(mcd_preview_center(440,false)==110 && mcd_preview_center(440,true)==330);
    unsigned states=0;
    for (unsigned bits=0;bits<64;bits++) {
        bool gate=mcd_session_ok(bits&1,bits&2,bits&4,bits&8,bits&16,bits&32);
        assert(gate==(bits==51)); states+=gate;
    }
    assert(states==1);
    unsigned checks=0;
    for (unsigned width=320;width<=480;width++) for (unsigned n=4;n<=5;n++) {
        double cell=(double)width/n, left=cell, right=width-cell;
        assert(mcd_cover_band(n,width,left,right));
        for (unsigned x=0;x<width;x++) {
            double mid=x+0.5;
            unsigned i=(unsigned)(mid*n/width);
            assert((mid>=left && mid<right)==mcd_middle(n,i));
            ++checks;
        }
    }
    assert(checks==128800);
    puts("V6: legacy 23 / 392 / 9072 / 53136, 64 session states, 128800 band samples passed");
}
