#ifndef MCD_BADGE_MATERIAL_POLICY_H
#define MCD_BADGE_MATERIAL_POLICY_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>

// The observed GLTFKit2 converter generates only these fixed operations.
// Never forward a shader string from the source scene to the new renderer.
// The parser accepts a closed ASCII grammar with six decimal digits (%f).
#define MCD_BADGE_SHADER_UNPREMUL "if (_surface.diffuse.a > 0.0f) {\n\t_surface.diffuse.rgb /= _surface.diffuse.a;\n}"
#define MCD_BADGE_SHADER_PRAGMA "#pragma transparent\n#pragma body\n"
#define MCD_BADGE_SHADER_FACTOR "_surface.diffuse *= float4("
#define MCD_BADGE_SHADER_MASK "if (_output.color.a < "
#define MCD_BADGE_SHADER_MASK_END ") {\n\tdiscard_fragment();\n}"

typedef struct {
    bool unpremul, transparent, factor, mask;
    uint32_t rgba[4], cutoff; // integer millionths, [0,1]
} MCDBadgeMaterialPolicy;

static inline bool MCDBadgeShaderTake(const char **p,const char *literal){
    size_t n=strlen(literal);
    if(strncmp(*p,literal,n)!=0)return false;
    *p+=n;return true;
}
static inline bool MCDBadgeShaderUnit(const char **p,uint32_t *out){
    const char *s=*p;
    if((*s!='0'&&*s!='1')||s[1]!='.')return false;
    uint32_t v=(uint32_t)(s[0]-'0')*1000000u;s+=2;
    uint32_t frac=0;for(unsigned i=0;i<6;i++){if(*s<'0'||*s>'9')return false;frac=frac*10u+(uint32_t)(*s++-'0');}
    if(v+frac>1000000u)return false;
    *out=v+frac;*p=s;return true;
}
static inline bool MCDBadgeParseMaterialPolicy(const char *surface,const char *fragment,MCDBadgeMaterialPolicy *out){
    if(!out)return false;
    MCDBadgeMaterialPolicy m={0};
    if(surface&&*surface){
        const char *p=surface;
        m.transparent=MCDBadgeShaderTake(&p,MCD_BADGE_SHADER_PRAGMA);
        m.unpremul=MCDBadgeShaderTake(&p,MCD_BADGE_SHADER_UNPREMUL);
        if(MCDBadgeShaderTake(&p,MCD_BADGE_SHADER_FACTOR)){
            m.factor=true;
            for(unsigned i=0;i<4;i++){
                if(!MCDBadgeShaderUnit(&p,&m.rgba[i])||!MCDBadgeShaderTake(&p,i==3?"f);\n":"f, "))return false;
            }
        }
        if(*p||(!m.unpremul&&!m.factor)||(m.transparent&&!m.factor)||
           (m.factor&&m.rgba[3]<1000000u&&!m.transparent))return false;
        // Alpha could round to 1.000000 even when source float was below 1.
    }
    if(fragment&&*fragment){
        const char *p=fragment;
        if(!m.unpremul||!MCDBadgeShaderTake(&p,MCD_BADGE_SHADER_MASK)||!MCDBadgeShaderUnit(&p,&m.cutoff)||
           !MCDBadgeShaderTake(&p,MCD_BADGE_SHADER_MASK_END)||*p)return false;
        m.mask=true;
    }
    *out=m;return true;
}
static inline bool MCDBadgeMakeMaterialShaders(const MCDBadgeMaterialPolicy *m,char *surface,size_t sn,char *fragment,size_t fn){
    if(!m||!surface||!fragment||!sn||!fn)return false;
    int n;
    if(m->factor){
        for(unsigned i=0;i<4;i++)if(m->rgba[i]>1000000u)return false;
        n=snprintf(surface,sn,"%s%s%s%u.%06uf, %u.%06uf, %u.%06uf, %u.%06uf);\n",
            m->transparent?MCD_BADGE_SHADER_PRAGMA:"",m->unpremul?MCD_BADGE_SHADER_UNPREMUL:"",MCD_BADGE_SHADER_FACTOR,
            (unsigned)(m->rgba[0]/1000000u),(unsigned)(m->rgba[0]%1000000u),
            (unsigned)(m->rgba[1]/1000000u),(unsigned)(m->rgba[1]%1000000u),
            (unsigned)(m->rgba[2]/1000000u),(unsigned)(m->rgba[2]%1000000u),
            (unsigned)(m->rgba[3]/1000000u),(unsigned)(m->rgba[3]%1000000u));
    }else n=snprintf(surface,sn,"%s",m->unpremul?MCD_BADGE_SHADER_UNPREMUL:"");
    if(n<0||(size_t)n>=sn)return false;
    if(m->mask){
        if(m->cutoff>1000000u||!m->unpremul)return false;
        n=snprintf(fragment,fn,"%s%u.%06u%s",MCD_BADGE_SHADER_MASK,(unsigned)(m->cutoff/1000000u),(unsigned)(m->cutoff%1000000u),MCD_BADGE_SHADER_MASK_END);
    }else n=snprintf(fragment,fn,"%s","");
    return n>=0&&(size_t)n<fn;
}
#endif
