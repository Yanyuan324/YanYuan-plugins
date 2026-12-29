#ifndef MCD_BADGE_NET_POLICY_H
#define MCD_BADGE_NET_POLICY_H
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
typedef enum { MCD_BADGE_NET_NONE, MCD_BADGE_NET_LIBRARY,MCD_BADGE_NET_BAG,MCD_BADGE_NET_DETAIL,MCD_BADGE_NET_IDENTITY } MCDBadgeNetKind;
static inline bool mcd_badge_material_code(const char *s){
    if(!s||strlen(s)!=30||strncmp(s,"BGL_",4))return false;
    for(size_t i=4;i<30;i++)if(!((s[i]>='A'&&s[i]<='Z')||(s[i]>='0'&&s[i]<='9')))return false;
    return true;
}
static inline MCDBadgeNetKind mcd_badge_net_route(const char *host,const char *path,const char *method){
    if(!host||!path||!method||strcmp(host,"api.mcd.cn")||strcmp(method,"GET"))return MCD_BADGE_NET_NONE;
    if(!strcmp(path,"/bff/member/user/portal/v3"))return MCD_BADGE_NET_IDENTITY;
    if(!strcmp(path,"/bff/journey/badge/library"))return MCD_BADGE_NET_LIBRARY;
    if(!strcmp(path,"/bff/journey/badge/bag/v2"))return MCD_BADGE_NET_BAG;
    const char *prefix="/bff/journey/badge/detail/";
    if(!strncmp(path,prefix,strlen(prefix))&&mcd_badge_material_code(path+strlen(prefix)))return MCD_BADGE_NET_DETAIL;
    return MCD_BADGE_NET_NONE;
}
static inline bool mcd_badge_icon_path(const char *host,const char *path){
    if(!host||!path||strcmp(host,"img.mcd.cn")||strncmp(path,"/gallery/",9)||strlen(path)!=29||strcmp(path+25,".png"))return false;
    for(size_t i=9;i<25;i++)if(!((path[i]>='A'&&path[i]<='Z')||(path[i]>='a'&&path[i]<='z')||(path[i]>='0'&&path[i]<='9')||path[i]=='_'||path[i]=='-'))return false;
    return true;
}
#endif
