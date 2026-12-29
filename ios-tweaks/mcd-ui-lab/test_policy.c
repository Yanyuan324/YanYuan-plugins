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
    puts("23 conservative policy assertions passed");
}
