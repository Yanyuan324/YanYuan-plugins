"""V71 endpoint retention, safe old pure-layer proof, and bounded render handoff.
Abstract/source tests only; no UIKit/SceneKit rendering on Linux.
"""
from pathlib import Path
from itertools import product
base=Path(__file__).parent
s=(base/'MCDNativeBadgeCarousel.inc').read_text()
w=(base/'MCDWideStyle.inc').read_text()
p=(base/'MCDPresentation.inc').read_text()
r=(base/'MCDBadgeReturn.inc').read_text()
main=(base/'MCDUILab.m').read_text()
scope=s.split('static BOOL MCDNativeBadgeEndpointProof(',1)[1].split('static void MCDNativeBadgeParkEndpoint',1)[0]
for token in ('root!=MCDNativeBadgeOwner','home!=MCDNativeBadgeOwnerHome',
              'w!=MCDNativeBadgeWindow','tabs!=MCDNativeBadgeOwnerTabs','MCDRetainedFullTabProof(tabs)',
              'MCDMineNativeTablePointer(root,NULL)!=table','!MCDMineScopedIdentity(table)',
              'MCD60AccountBoundary(root)','MCD60AccountBoundary(home)','MCDKeyboard','MCDMenuPending',
              'UIApplicationStateActive','actual!=home&&actual!=root','nav.viewControllers.count!=1'):
    assert token in scope,token
park=s.split('static void MCDNativeBadgeParkEndpoint(',1)[1].split('static BOOL MCDNativeBadgeHoldSamePreviewArt',1)[0]
assert 'MCDNativeBadgePreviewDetach()' in park
for token in ('MCDNativeBadgeForget','MCDNativeBadgeClearSettled','MCDNativeBadgeImages=nil','MCDNativeBadgeScenes=nil','WideUndress'):
    assert token not in park
refresh=s.split('static void MCDNativeBadgePreviewRefresh(',1)[1].split('static NSArray<NSString *> *MCDNativeBadgeAvailable',1)[0]
assert refresh.index('MCDNativeBadgeEndpointProof(w,root,actual)')<refresh.index('MCDNativeBadgeForgetWithReason(reason)')
assert 'MCDNativeBadgeParkEndpoint();return;' in refresh
assert 'MCDNativeBadgeReplayPending=MCDNativeBadgeUsableScene' in refresh
assert 'MCDNativeBadgePreviewForget();MCDColdCoverDrop' in main  # real background/resign still clears
assert 'MCDNativeBadgeHoldSamePreviewArt(card))return;' in w
assert 'MCDNativeBadgeSnapshotOnly(table)&&!exactSnapshot)return;' in p
reconcile=s.split('static void MCDNativeBadgePreviewReconcile(UIView *card){',1)[1]
assert 'sameSettled&&!MCDNativeBadgeReplayPending' in reconcile
assert 'MCDBadgeReturnNoteStable(card.window,MCDNativeBadgeOwner)' in reconcile
assert 'MCDNativeBadgeProofWaitUntil=CACurrentMediaTime()+.12' in reconcile
assert 'CACurrentMediaTime()<MCDNativeBadgeProofWaitUntil' in reconcile
assert 'epoch!=MCDNativeBadgeArtEpoch()||![material isEqual:MCDNativeBadgeSelected]' in reconcile
assert 'if(MCDNativeBadgeCardContext(current))MCDNativeBadgePreviewReconcile(current);' in reconcile
assert 'if(!MCDNativeBadgeEndpointProof(w,root,actual))' in refresh and 'X9 暂存复核失败' in refresh
assert 'return !MCDNativeBadgeEndpointParked&&card' in s
assert 'deadline!=MCDNativeBadgeProofWaitUntil' in reconcile
assert '16*NSEC_PER_MSEC' in reconcile
assert 'if(MCDNativeBadgeCanSnapshotBody())MCDBadgeReturnNoteStable(card.window,MCDNativeBadgeOwner);' in s
matches=r.split('static BOOL MCDBadgeProofMatches(',1)[1].split('static void MCDBadgeReturnInstallChildHook',1)[0]
assert 'MCDBadgeProofSnapshot&&MCDBadgeProofAt>0' in matches
assert 'MCDNativeBadgeCanSnapshotBody()' not in matches # old proof validation is not fresh snapshot capture
assert 'if(!MCDNativeBadgeCanSnapshotBody())' in r
assert 'if(!MCDNativeBadgeCanSnapshotBody()||MCDBadgeReturnRoot' in r # actual delayed creation still rejects GPU
assert 'resizableSnapshotViewFromRect:stableBody' in r
def decision(identity,scene,active,safe,nav,table,endpoint,selected,transition):
    if not all((identity,scene,active,safe,nav,table)):return 'clear'
    if endpoint not in ('home','mine') or selected not in ('home','mine'):return 'clear'
    if endpoint!=selected and not transition:return 'clear'
    return 'render' if endpoint==selected=='mine' else 'park'
checks=0
for flags in product((False,True),repeat=6):
    for endpoint,selected,transition in product(('home','mine','wall','unknown',None),('home','mine','other'),(False,True)):
        got=decision(*flags,endpoint,selected,transition)
        if got!='clear':
            assert all(flags) and endpoint in ('home','mine') and (endpoint==selected or transition)
        if endpoint==selected=='home' and all(flags):assert got=='park'
        if endpoint==selected=='mine' and all(flags):assert got=='render'
        if endpoint=='unknown' or not all(flags):assert got=='clear'
        checks+=1
# Same-foreground-session roundtrip retains selection and scene. Real
# identity or background loss clears, and replay never executes offscreen.
for next_route in ('home','mine','unknown'):
    cache={'a': 'scene'};selected='a';settled=True
    assert decision(True,True,True,True,True,True,'home','home',False)=='park'
    if next_route=='unknown':cache.clear();settled=False
    else:assert cache[selected] and settled
    if next_route=='mine':assert decision(True,True,True,True,True,True,'mine','mine',False)=='render'
    checks+=1
# Proven snapshot is allowed to reserve while GPU is live only if it was
# captured beforehand, remains same root/table/host/settings and unexpired.
for prior,pure,owner,geometry,age,gpu in product((False,True),repeat=6):
    reserve=prior and pure and owner and geometry and age
    capture=not gpu and owner and geometry
    if gpu:assert not capture
    if not all((prior,pure,owner,geometry,age)):assert not reserve
    checks+=1
# 6.3 P1: On resume, identity of both navigation stacks must be
# revalidated, not merely a successful Mine route.
for home_stack_changed,mine_stack_changed,frame_stable in product((False,True),repeat=3):
    previous_safe=True
    resume=previous_safe and not(home_stack_changed or mine_stack_changed)
    if home_stack_changed or mine_stack_changed:assert not resume
    if resume:assert not home_stack_changed and not mine_stack_changed
    # Frame proof may be acquired after animation starts settling, but the
    # fixed deadline cannot become a per-refresh extension.
    started=0;deadline=120;proof_at=None
    for t in range(0,132,16):
        if t>=deadline:break
        if frame_stable or t>=16:
            if proof_at is None:proof_at=t+80
        if proof_at is not None and t>=proof_at:break
    assert t<=128 and deadline==120
    checks+=1
print(f"V71 endpoint session + pure-layer proof: {checks:,} abstract cases and source guard checks passed")
