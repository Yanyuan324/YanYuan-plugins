#include <assert.h>
#include <stdio.h>
#include "MCDBadgeNetPolicy.h"
int main(void){
    assert(mcd_badge_net_route("api.mcd.cn","/bff/journey/badge/library","GET")==MCD_BADGE_NET_LIBRARY);
    assert(mcd_badge_net_route("api.mcd.cn","/bff/journey/badge/bag/v2","GET")==MCD_BADGE_NET_BAG);
    assert(mcd_badge_net_route("api.mcd.cn","/bff/journey/badge/detail/BGL_ABCDEFGHIJKLMNOPQRSTUVWXYZ","GET")==MCD_BADGE_NET_DETAIL);
    assert(!mcd_badge_net_route("api.mcd.cn","/bff/journey/badge/detail/BGL_ABCDEFGHIJKLMNOPQRSTUVWXYZ/extra","GET"));
    assert(!mcd_badge_net_route("api.mcd.cn","/bff/journey/badge/detail/BGL_ABCDEFGHIJKLMNOPQRSTUVWXYZ","POST"));
    assert(!mcd_badge_net_route("api.mcd.cn.evil.invalid","/bff/journey/badge/library","GET"));
    assert(!mcd_badge_net_route("api.mcd.cn","/bff/journey/badge/library?token=x","GET"));
    assert(mcd_badge_net_route("api.mcd.cn","/bff/member/user/portal/v3","GET")==MCD_BADGE_NET_IDENTITY);
    assert(!mcd_badge_net_route("api.mcd.cn","/bff/member/user/portal/v2","GET"));
    assert(!mcd_badge_net_route("api.mcd.cn","/bff/passport/login/wx","GET"));
    assert(!mcd_badge_net_route("api.mcd.cn","/bff/journey/badge/activate","POST"));
    assert(mcd_badge_icon_path("img.mcd.cn","/gallery/0123456789ABCDEF.png"));
    assert(!mcd_badge_icon_path("img.mcd.cn","/gallery/0123456789ABCDEF.png?x=1"));
    assert(!mcd_badge_icon_path("img.mcd.cn","/gallery/0123456789ABCDEF.jpg"));
    assert(!mcd_badge_icon_path("api.mcd.cn","/gallery/0123456789ABCDEF.png"));
    assert(!mcd_badge_icon_path("img.mcd.cn","/gallery/0123456/89ABCDEF.png"));
    puts("badge exact route and anonymous image allowlist passed");
}
