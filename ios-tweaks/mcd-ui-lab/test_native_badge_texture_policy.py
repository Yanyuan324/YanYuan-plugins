"""Source guards and texture budget model. Does not execute UIKit/CoreGraphics."""
from pathlib import Path
from itertools import product
from math import floor
s=(Path(__file__).parent/'MCDNativeBadgeCarousel.inc').read_text()
a=s.index('static CGImageRef MCDNativeBadgeDirectCGImage')
b=s.index('static BOOL MCDNativeBadgeCopyProperty',a)
body=s[a:b]
assert body.index('object_getClass(value)!=imageClass') < body.index('CFGetTypeID(type)') < body.index('CGImageGetTypeID()')
assert 'CGBitmapContextCreateImage(ctx)' in body and 'imageClass=object_getClass((__bridge id)image)' in body
assert 'source=MCDNativeBadgeDirectCGImage(value);nativeCGImage=source!=NULL' in body
assert 'if(!source)return NO;' in body
assert body.index('MCDNativeBadgeCharge(&state->textureBytes') < body.index('CGContextDrawImage')
assert 'if(nativeCGImage){*out=CFBridgingRelease(copy);return *out!=nil;}' in body
assert 'CGImageRelease(copy);*out=image' in body
assert 'to.textureComponents=from.textureComponents' in s
assert 'n.locksAmbientWithDiffuse=m.locksAmbientWithDiffuse' in s
assert 'm.program||++state->materials>120' in s
native=(Path(__file__).parent/'MCDBadgeMaterialNative.inc').read_text()
assert 'MCDNativeBadgeCopyMaterialShaders(m,n)' in s
assert 'dest.shaderModifiers=[safe copy]' in native
assert 'MCDBadgeParseMaterialPolicy(s,f,&policy)' in native
assert 'MCDNativeBadgeCopyCGColor(nativeColor,out)' in s
assert 'CFGetTypeID(type)==CGColorGetTypeID()' in native
assert 'CGColorGetPattern(color)' in native
assert 'CGColorCreate(space,v)' in native
assert 'u.isFileURL||!allowed.isFileURL||!' in s 
assert 'budget=18*1024*1024' in s
assert 'R9 延时采样末帧非空' in s and 'R9 动画结束' not in s
assert s.count('MCDNativeBadgePrune(@[],[NSSet set]);MCDNativeBadgeUpdateFinding();return;')==2
assert 'D10 已有本机模型' in s and 'C10 复用缓存' in s and 'C0 未尝试' in s
assert '诊断（各阶段最近一次观察）' in s
assert 'python3 -B test_native_badge_texture_policy.py' in (Path(__file__).parent/'build-ios.sh').read_text()
def copy_cost(kind,w,h,spent,match=True):
    if kind not in ('UIImage','CGImage') or (kind=='CGImage' and not match):return None
    if not (0<w<=4096 and 0<h<=4096):return None
    k=min(1,512/max(w,h))
    cost=4*max(1,floor(w*k+.5))*max(1,floor(h*k+.5))
    if spent+cost>10*1024*1024:return None
    return cost
n=0
for kind,w,h,spent,match in product(('UIImage','CGImage','MTLTexture','URL','string','AVPlayer','otherCF'),(0,1,32,511,512,513,4096,4097),(0,1,32,511,512,513,4096,4097),(0,9*1024*1024,10*1024*1024,10*1024*1024+1),(True,False)):
    v=copy_cost(kind,w,h,spent,match)
    if kind not in ('UIImage','CGImage') or (kind=='CGImage' and not match) or w*h==0 or max(w,h)>4096 or spent>=10*1024*1024:
        assert v is None
    elif v is not None:
        assert 4<=v<=512*512*4
        assert spent+v<=10*1024*1024
    n+=1
print(f'PASS: {n} abstract texture whitelist/budget checks and source guards; no CoreGraphics or iOS runtime execution')
