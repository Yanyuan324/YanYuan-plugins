#include "MCDBadgeMaterialPolicy.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void expect(const char *s,const char *f) {
    MCDBadgeMaterialPolicy m={0};char a[256],b[128];
    assert(MCDBadgeParseMaterialPolicy(s,f,&m));
    assert(MCDBadgeMakeMaterialShaders(&m,a,sizeof(a),b,sizeof(b)));
    assert(strcmp(s?s:"",a)==0&&strcmp(f?f:"",b)==0);
}
int main(void){
    expect(NULL,NULL);expect(MCD_BADGE_SHADER_UNPREMUL,NULL);
    expect(MCD_BADGE_SHADER_UNPREMUL,MCD_BADGE_SHADER_MASK "0.500000" MCD_BADGE_SHADER_MASK_END);
    const char *bad[]={"arbitrary()",MCD_BADGE_SHADER_UNPREMUL "\nreturn;",MCD_BADGE_SHADER_PRAGMA,
        MCD_BADGE_SHADER_FACTOR "0.1f, 0.500000f, 0.500000f, 1.000000f);\n",
        MCD_BADGE_SHADER_FACTOR "0.100000f, 0.500000f, 0.500000f, 0.500000f);\n",
        MCD_BADGE_SHADER_FACTOR "1.100000f, 0.500000f, 0.500000f, 1.000000f);\n",
        MCD_BADGE_SHADER_UNPREMUL "#include \"x\"\n"};
    MCDBadgeMaterialPolicy m={0};
    for(size_t i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(!MCDBadgeParseMaterialPolicy(bad[i],NULL,&m));
    assert(!MCDBadgeParseMaterialPolicy(NULL,MCD_BADGE_SHADER_MASK "0.500000" MCD_BADGE_SHADER_MASK_END,&m));
    assert(!MCDBadgeParseMaterialPolicy(MCD_BADGE_SHADER_UNPREMUL,MCD_BADGE_SHADER_MASK "0.500000" MCD_BADGE_SHADER_MASK_END "discard_fragment();",&m));
    assert(!MCDBadgeParseMaterialPolicy(MCD_BADGE_SHADER_UNPREMUL,MCD_BADGE_SHADER_MASK "nan" MCD_BADGE_SHADER_MASK_END,&m));
    unsigned checks=0;
    // Test all quantized scalar endpoints and seeded combinations of alpha,
    // mask, factors and opacity. Regenerated strings must roundtrip exactly.
    for(unsigned x=0;x<=1000000;x+=10){
        MCDBadgeMaterialPolicy p={.unpremul=(x%30)!=0,.transparent=x<1000000,.factor=true,.rgba={x,1000000-x,(x*7)%1000001,x},.mask=false,.cutoff=x};
        p.mask=p.unpremul&&(x%40)==0;
        char a[256],b[128];assert(MCDBadgeMakeMaterialShaders(&p,a,sizeof(a),b,sizeof(b)));
        expect(a,b);++checks;
        // Appended injection cannot be accepted even with a valid prefix.
        size_t len=strlen(a);assert(len+2<sizeof(a));a[len]=';';a[len+1]='\0';
        assert(!MCDBadgeParseMaterialPolicy(a,b,&m));++checks;
    }
    // Prefix/suffix truncation must fail for any not semantically complete
    // material shader; use a required factor as the complete operation.
    const char *full=MCD_BADGE_SHADER_FACTOR "0.100000f, 0.200000f, 0.300000f, 1.000000f);\n";
    for(size_t i=1;i<strlen(full);i++){char a[256];memcpy(a,full,i);a[i]='\0';assert(!MCDBadgeParseMaterialPolicy(a,NULL,&m));++checks;}
    printf("V70 fixed shader: %u grammar/roundtrip/rejection checks passed\n",checks);
}
