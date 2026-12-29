#ifndef MCD_AD_POLICY_H
#define MCD_AD_POLICY_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
typedef enum { MCD_AD_NONE=0, MCD_AD_SPLASH=1, MCD_AD_POPUP=2, MCD_AD_HOT=4 } MCDAdKind;
static inline bool mcd_ad_host(const char *host,bool anyDigits) {
    if(!host||strncmp(host,"api",3))return false;
    const char *p=host+3;
    if(anyDigits){while(*p>='0'&&*p<='9')++p;}
    else if(*p=='2'||*p=='3')++p;
    return !strcmp(p,".mcd.cn");
}
static inline bool mcd_ad_path_prefix_ci(const char *s,const char *prefix) {
    if(!s||!prefix)return false;
    for(;*prefix;++prefix,++s){
        char a=*s,b=*prefix;
        if(a>='A'&&a<='Z')a=(char)(a+('a'-'A'));
        if(a!=b||!a)return false;
    }
    return true;
}
static inline MCDAdKind mcd_ad_match(const char *host,const char *path) {
    if(!path)return MCD_AD_NONE;
    // Splash follows the existing Loon case-insensitive prefix exactly.
    if(mcd_ad_host(host,true)&&mcd_ad_path_prefix_ci(path,"/bff/portal/home/splash"))return MCD_AD_SPLASH;
    if(!mcd_ad_host(host,false))return MCD_AD_NONE;
    if(!strcmp(path,"/bff/portal/home/hotActivity"))return MCD_AD_HOT;
    const char *rich="/bff/portal/richpop";size_t n=strlen(rich);
    if(strncmp(path,rich,n))return MCD_AD_NONE;
    const char *p=path+n;
    if(!*p)return MCD_AD_POPUP;
    // One or more nonempty path segments; no trailing slash.
    while(*p){
        if(*p++!='/')return MCD_AD_NONE;
        const char *start=p;
        while(*p&&*p!='/'){
            if(*p=='?'||*p=='#'||*p==' '||*p=='\t'||*p=='\r'||*p=='\n')return MCD_AD_NONE;
            ++p;
        }
        if(p==start)return MCD_AD_NONE;
    }
    return MCD_AD_POPUP;
}
#endif
