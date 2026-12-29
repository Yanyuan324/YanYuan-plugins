#include <assert.h>
#include <stdio.h>
#include "MCDAdPolicy.h"
int main(void){
    const char *s="/bff/portal/home/splash",*p="/bff/portal/richpop",*h="/bff/portal/home/hotActivity";
    assert(mcd_ad_match("api.mcd.cn",s)==MCD_AD_SPLASH);
    assert(mcd_ad_match("api3.mcd.cn","/BFF/PORTAL/HOME/SPLASHv2")==MCD_AD_SPLASH);
    assert(mcd_ad_match("api12.mcd.cn",s)==MCD_AD_SPLASH);
    assert(mcd_ad_match("api.mcd.cn",p)==MCD_AD_POPUP);
    assert(mcd_ad_match("api2.mcd.cn","/bff/portal/richpop/a/b")==MCD_AD_POPUP);
    assert(mcd_ad_match("api3.mcd.cn",h)==MCD_AD_HOT);
    assert(mcd_ad_match("api4.mcd.cn",p)==MCD_AD_NONE);
    assert(mcd_ad_match("api2.mcd.cn","/bff/portal/richpop/")==MCD_AD_NONE);
    assert(mcd_ad_match("api2.mcd.cn","/bff/portal/richpop/a//b")==MCD_AD_NONE);
    assert(mcd_ad_match("api.mcd.cn","/bff/portal/richpopup")==MCD_AD_NONE);
    assert(mcd_ad_match("api.mcd.cn","/bff/portal/home/hotActivity/v2")==MCD_AD_NONE);
    assert(mcd_ad_match("api.mcd.cn.evil.invalid",s)==MCD_AD_NONE);
    assert(mcd_ad_match("apiX.mcd.cn",s)==MCD_AD_NONE);
    assert(mcd_ad_match("api.mcd.cn","/bff/portal/home/tabBar")==MCD_AD_NONE);
    assert(mcd_ad_match("api.mcd.cn","/bff/order/payment")==MCD_AD_NONE);
    assert(mcd_ad_match("api.mcd.cn","/bff/portal/home/index")==MCD_AD_NONE);
    assert(mcd_ad_match("api.mcd.cn","/bff/portal/badge/list")==MCD_AD_NONE);
    puts("17 exact ad path and fail-open policy assertions passed");
}
