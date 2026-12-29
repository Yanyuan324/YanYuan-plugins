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
    puts("V4: 23 base assertions, bounded prompt tests and 392 target cases passed");
}
