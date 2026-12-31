"""Catalog regression: source entry wiring + synthetic exact typed native lists.
No badge identifiers, app binary, network, credentials or SDK needed.
"""
from pathlib import Path
from itertools import product
import random, re
s=Path(__file__).with_name('MCDNativeBadgeCarousel.inc').read_text()
f=s.split('static BOOL MCDNativeBadgeCatalog(UIView *library,',1)[1].split('static void MCDNativeBadgeFindViews',1)[0]
for token in (
    'object_getClass(library)!=cls',
    'MCDExactAppClass(@"MCDBadgeTabInfo",NSObject.class)',
    'MCDExactAppClass(@"MCDBadgeInfo",NSObject.class)',
    'MCDNativeBadgeCatalogIvar(tabCls,"_badgeInfoList","@\\"NSArray\\"")',
    'MCDNativeBadgeReadScalar(library,cls,"_currentTabIndex","q",&current,sizeof(current))',
    'current<0||(unsigned long long)current>=tabs.count',
    'object_getClass(tab)!=tabCls',
    'if(!items){if(active)currentPending=YES;continue;}',
    'if(![items isKindOfClass:NSArray.class]||items.count>800||rows+items.count>3000)',
    '++loaded;rows+=items.count;',
    'object_getClass(entry)!=infoCls',
    'if(!MCDNativeBadgeMaterial(key))continue;',
    'if(!MCDNativeBadgeUnlocked(entry,infoCls,&on))',
    'flags[key]=@(mask|(on?1:2));',
    'if(!loaded)',
    '[flags[key] unsignedIntegerValue]==1',
    '*currentPendingOut=currentPending;return YES;'
): assert token in f, token
wall=s.split('static void MCDNativeBadgeHarvestWall',1)[1].split('// ---- Independent',1)[0]
assert 'MCDNativeBadgeCatalog(library,&order,&earned,&currentPending)' in wall
assert 'MCDNativeBadgePrune(@[],[NSSet set]);MCDNativeBadgeUpdateFinding();return;' in wall
assert 'MCDNativeBadgePrune(order,earned);' in wall
assert 'W7a 已采集旧分类/等待当前分类' in wall
assert 'W4 目录结构' not in wall
assert '[earned containsObject:key]||!MCDNativeBadgeUnlocked(model,infoCls,&unlocked)||!unlocked' in wall
detail=s.split('static void MCDNativeBadgeHarvestDetail',1)[1].split('// ----- Read-only',1)[0]
assert detail.index('![MCDNativeBadgeEarned containsObject:key]') < detail.index('MCDNativeBadgeCopyNativeScene(')
assert '[MCDNativeBadgeEarned containsObject:key]' in detail
for forbidden in ('NSURL','request','getter','setBadgeInfoList:','_fansCode','_userId','_detail3dModel','_picUrl'):
    assert forbidden not in re.sub(r'//[^\n]*','',f), forbidden
# Each supplied category is a native tab. None = typed nil, [] = a real
# fetched empty array, WRONG = non-array property. No old whitelist input.
WRONG=object()
def catalog(tabs,current):
    if not isinstance(tabs,list) or len(tabs)>80 or not 0<=current<len(tabs):return None
    flags={};rows=0;loaded=0
    for items in tabs:
        if items is None:continue
        if not isinstance(items,list) or len(items)>800 or rows+len(items)>3000:return None
        rows+=len(items);loaded+=1
        for entry in items:
            if not isinstance(entry,tuple) or len(entry)!=2:return None
            key,on=entry
            if key is None:continue
            if type(on)!=bool:return None
            flags.setdefault(key,set()).add(on)
    if not loaded:return None
    return {k for k,m in flags.items() if m=={True}},tabs[current] is None
A=('a',True);B=('b',True);L=('a',False)
assert catalog([[A],None,None],0)==({'a'},False)
assert catalog([[A],None,None],1)==({'a'},True)
assert catalog([[A],[],None],1)==({'a'},False)
assert catalog([[],None,None],1)==(set(),True)
assert catalog([None,None,None],1) is None
assert catalog([[A],[L],None],1)==(set(),False)
assert catalog([[A],[B]],1)==({'a','b'},False)
assert catalog([[A],WRONG],0) is None
assert catalog([[A],[(None,True)]],1)==({'a'},False)
assert catalog([[A],[('a',2)]],1) is None
assert catalog([[A],[WRONG]],1) is None
assert catalog([[A]],-1) is None
# All native pointers overwritten by an authoritative refresh: do not carry
# the old earned set or image/3D caches into a new tab array.
old=catalog([[A],None],0)[0];assert old=={'a'}
new=catalog([[L],None],0)[0];assert not (old&new)
old=catalog([[A],None],1)[0];assert old=={'a'}
new=catalog([None,[B]],1)[0];assert new=={'b'} and not (old&new)
tests=0
states=[None,[],[A],[B],[L],[A,L],[A,A],[A,B],WRONG]
for tabs in product(states,repeat=5):
    tabs=list(tabs)
    for current in (-1,0,1,2,3,4,5):
        result=catalog(tabs,current)
        if WRONG in tabs or not 0<=current<len(tabs) or all(v is None for v in tabs):
            assert result is None
        else:
            records=[e for v in tabs if v is not None for e in v]
            expected={k for k in ('a','b') if (k,True) in records and (k,False) not in records}
            assert result==(expected,tabs[current] is None)
        tests+=1
for size in [0,1,799,800,801]:
    result=catalog([[A]*size,[B]*800,[A]*800,[B]*800],0)
    assert (result is not None)==(size<=600)
    tests+=1
assert catalog([[]]*80,79)==(set(),False)
assert catalog([[]]*81,0) is None
print(f'PASS: V68 source entry + {tests:,} lazy-tab/ownership/conflict/refresh/limit checks; UIKit runtime not executed')

# Refresh still calls the original full cleanup; fixed reason labels cannot
# create a session or retain one across root/path/modal changes.
for reason in ("X1 设置或模态","X2 根页或窗口变化","X3 根页范围不满足","X4 路径不再匹配","X5 原表校验失败","X6 会话所有者变化"):
    assert reason in s
assert 'MCDNativeBadgeForgetWithReason(reason);return;' in s
assert 'if(hadSession)MCDNativeBadgeResetStage=reason;' in s
assert 'MCDNativeBadgeFirstUsableSelected=NO;' in s
assert 'MCDNativeBadgeUsableScene(MCDNativeBadgeSelected)' in s
assert 'if(selectedImage&&MCDNativeBadgeFirstUsableSelected)return;' in s
assert s.count('MCDNativeBadgeSelectDefault();MCDNativeBadgeUpdateFinding();')==2
# Both arrival orders; later user choices survive additional successful scenes.
def choose(sel,seen,earned,images,scenes,failed):
    usable=earned & images & scenes - failed
    selected_image=sel in earned & images
    if selected_image and sel in usable: return sel,True
    if selected_image and seen: return sel,seen
    for key in ('a','b','c'):
        if key in usable: return key,True
    return (sel if selected_image else None),seen
for order in [('image','scene'),('scene','image')]:
    sel,seen='a',False; images={'a'};scenes=set();earned={'a','b','c'}
    for event in order:
        (images if event=='image' else scenes).add('b')
        sel,seen=choose(sel,seen,earned,images,scenes,set())
    assert (sel,seen)==('b',True)
    images.add('c');scenes.add('c')
    assert choose('a',seen,earned,images,scenes,set())==('a',True)
    assert choose('b',seen,earned,images,scenes,set())==('b',True)
    assert choose('a',False,earned,images,scenes,{'b'})==('c',True)
print("PASS: cleanup and arrival-order-independent first usable 3D selection; preserve later user choices")
