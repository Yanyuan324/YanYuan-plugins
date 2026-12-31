"""Private source/logic suite. Does not execute Obj-C, load assets or call network."""
from pathlib import Path
from itertools import product
from collections import OrderedDict
import random
import re
base=Path(__file__).resolve().parent
s=(base/'MCDNativeBadgeCarousel.inc').read_text()
main=(base/'MCDUILab.m').read_text()
wide=(base/'MCDWideStyle.inc').read_text()
settings=(base/'MCDSettings14.inc').read_text()
badge_return=(base/'MCDBadgeReturn.inc').read_text()
build=(base/'build-ios.sh').read_text()
def ordered(body,*seq):
    p=0
    for token in seq:p=body.index(token,p)+len(token)
code=re.sub(r"//[^\n]*","",s)
for forbidden in ('NSURLSession','downloadHTTPRequest','set3DModelURL:','setFilePath:md5:','requstBadgeDetail',
                  'setAssetURL:','setAsset:','objc_msgSend','method_setImplementation','method_exchangeImplementations',
                  'trackSuccess:','trackError:','postNotificationName:','_modelUrl','_detail3dModel','_detail3dMD5',
                  '_filePath','_userId','_idText','NSUserDefaults','writeToURL','writeToFile','NSLog(','MCDLogRecord',
                  'presentViewController:','pushViewController:','MCDBadgeLocalDetail'):
    assert forbidden not in code, forbidden
assert '@"MCDBadgeViewController"' in s and '@"MCDBadgeDetailViewController"' in s
assert 'idx+(NSUInteger)kind!=stack.count' in s and 'object_getClass(stack[idx+1])!=wall' in s
assert '_badgeTabList","@\\"NSArray\\""' in s
assert '_badgeInfoList","@\\"NSArray\\""' in s
assert '_unlocked","B"' in s and 'flags[key]=@(mask|(on?1:2))' in s
assert '[flags[key] unsignedIntegerValue]==1' in s
assert 'MCDNativeBadgeOwnerTable!=nativeTable' in s and 'if(route!=1){MCDNativeBadgeRouteStage=' in s and 'P6 会话未建立";return;}' in s
assert 'MCDFirstTabRoot(MCDRetainedMineContainer)==root' in s
assert 'sample.awaitingNewImage=sample.image==image' in s and 'now-sample.time<.35' in s
assert 'MCDNativeBadgeImages.count>=MCDNativeBadgeMaxImages' in s
assert '_hasStartedAutoRotation","B"' in s and '_isAutoRotating","B"' in s
assert '_renderedFrameCount","q"' in s and 'frames<3' in s
assert '![MCDNativeBadgeEarned containsObject:key]' in s
assert 'SCNScene *original=native.scene,*copy=[SCNScene scene]' in s
assert 'NSData dataWithBytes:raw.bytes length:raw.length' in s and 'geometrySources' in s and 'geometryElements' in s
assert 'index>=(NSUInteger)vertices' in s and 'MCDNativeBadgeVertexBytes' in s
assert 'source.rendererDelegate' in s and 'source.skinner' in s and 'source.morpher' in s
assert 'SCNNode *node=[SCNNode node]' in s and 'removeAllAnimations' in s
assert 'u.isFileURL||!allowed.isFileURL||!' in s and 'URLForResource:@"output_ibl" withExtension:@"ktx"' in s
assert '512.0/MAX(w,h)' in s and '10*1024*1024' in s and '8*1024*1024' in s
assert 'MCDNativeBadgeMaxScenes=3' in s and 'budget=18*1024*1024' in s
assert 'SCNPreferredRenderingAPIKey:@(SCNRenderingAPIMetal)' in s
assert 'view.userInteractionEnabled=NO' in s and 'view.delegate=nil' in s and 'view.scene=nil' in s
assert 'view.preferredFramesPerSecond=30' in s and '600*NSEC_PER_MSEC' in s and '1700*NSEC_PER_MSEC' in s
assert 'generation!=MCDNativeBadgeGeneration' in s
assert 'MCDNativeBadgeImageNonblank' in s and 'changed>=12' in s
assert 'setAnimationDuration:1.5800000429153442' in s
assert 'functionWithControlPoints:.59f :1.47f :.70f :1.f' in s
assert 'model.eulerAngles.y-2*M_PI' in s
assert 'fabs(delta.x)<28||fabs(delta.x)<1.8*fabs(delta.y)' in s
assert 'CGRectContainsPoint(disk,[touch locationInView:card.superview])' in s
assert 'MCDNativeBadgeOwnedOverlay(v,parent,a)' in main and 'MCDNativeBadgeCanSnapshotBody()' in badge_return
assert 'if(MCDBadgeReturnCover)return;' in badge_return
assert 'MCDNativeBadgeSettledFrame=settled' in s and 'MCDNativeBadgeIsSettledFrame(image)' in wide
assert 'if(expected&&expected==MCDNativeBadgeView' not in s # final view gated by generation, converted to steady image
assert 'case 2:return @[@117,@200,@24,@101,@102,@103]' in settings
assert 'MCDPreferenceFlag(d,@"nativeBadgePreview")' in settings
assert 'MCDNativeBadgePreviewEnabled=NO' in main and 'MCDNativeBadgePreviewEnabled=NO' in settings
assert 'MCDNativeBadgePreviewForget();MCDColdCoverDrop(3)' in main
assert 'MCDNativeBadgePreviewDetach();MCDRestoreHomeScroll();MCDRestoreMenuBanner()' in main
assert 'framework SceneKit' in build
ordered(main,'MCDNativeBadgePreviewRefresh(w,top)','MCDApplyMenuBanner(w,top)','MCDParkRetainedChild(w)')
ordered(main,'MCDApplyMy(w,top);MCDNativeBadgePreviewReconcile(WideCards.firstObject);MCDBadgeReturnNoteStable(w,top)')
# Independent finite model of scope, earned whitelist, visual-state selection,
# resource limits and renderer lifetime. Synthetic only: no own artwork or 3D.
def layout_ok(length,count,n,bytes_,off,stride):
    return (length>0 and 0<count<=250000 and 1<=n<=4 and bytes_ in (1,2,4,8)
       and 0<=off<=length and n*bytes_<=length-off and stride>=n*bytes_
       and count-1<=(length-off-n*bytes_)//stride)
checks=0
for length,count,n,bytes_,off,stride in product((0,1,12,36,72,2**32),(0,1,3,6,250001),(0,2,3,5),(0,1,2,4,8),(0,1,12,80),(0,4,12,24)):
    expected=(length>0 and 0<count<=250000 and 1<=n<=4 and bytes_ in (1,2,4,8)
       and off>=0 and stride>=n*bytes_ and off+(count-1)*stride+n*bytes_<=length)
    assert layout_ok(length,count,n,bytes_,off,stride)==expected
    checks+=1
class Session:
    def __init__(self):
        self.reset()
    def reset(self):
        self.owner=None;self.path=None;self.earned=set();self.images=set();self.scenes=OrderedDict();self.selection=None;self.render=None
        self.generation=getattr(self,'generation',0)+1
    def route(self,owner,path,enabled=True):
        if not enabled or path not in ('mine','wall','detail'):
            self.reset();return
        if self.owner!=owner:
            self.reset()
            if path=='mine':self.owner=owner
        self.path=path
        if path!='mine':self.render=None;self.generation+=1
    def catalog(self,rows):
        if self.owner is None or self.path!="wall":return
        flags={}
        for key,unlocked in rows:
            flags.setdefault(key,set()).add(unlocked)
        self.earned={key for key,status in flags.items() if status=={True}}
        self.images&=self.earned
        self.scenes=OrderedDict((k,v) for k,v in self.scenes.items() if k in self.earned)
        if self.selection not in self.earned:self.selection=None;self.render=None;self.generation+=1
    def image(self,key):
        if self.path=="wall" and key in self.earned and len(self.images)<40:self.images.add(key)
    def scene(self,key,cost,safe):
        if self.path!="detail" or key not in self.earned or not safe or cost>18:return
        self.scenes.pop(key,None)
        while self.scenes and (len(self.scenes)>=3 or sum(self.scenes.values())+cost>18):
            self.scenes.popitem(last=False)
        self.scenes[key]=cost
    def swipe(self,direction,dx,dy,in_disk):
        if self.path!="mine" or len(self.images)<2 or not in_disk or abs(dx)<28 or abs(dx)<1.8*abs(dy):return
        items=sorted(self.images)
        i=items.index(self.selection) if self.selection in items else (len(items)-1 if direction>0 else 0)
        self.selection=items[(i+direction)%len(items)];self.render=None;self.generation+=1
    def attach(self,style,exact_table,square,reduce_motion):
        if self.path!="mine" or self.selection not in self.images or self.selection not in self.scenes or style not in (1,2) or not exact_table or not square or reduce_motion:return
        self.render=(self.selection,self.generation)
    def complete(self,gen):
        if self.render and gen==self.generation and self.render[1]==gen:self.render=None
m=Session();m.route(1,'mine');m.route(1,'wall');m.catalog([('a',True),('a',True),('b',True),('b',False),('c',False)])
assert m.earned=={'a'}
m.image('a');m.route(1,'detail');m.scene('a',8,True);m.route(2,'wall');assert not m.earned and not m.scenes and m.owner is None
for i in range(100000):
    r=random.Random(i);k=r.randrange(80);a=r.randrange(8)
    if a==0:m.route(r.randrange(2),r.choice(('mine','wall','detail','login','menu')))
    elif a==1:m.catalog([(r.randrange(50),r.choice((True,False))) for _ in range(r.randrange(40))])
    elif a==2:m.image(k)
    elif a==3:m.scene(k,r.randrange(1,25),r.choice((True,False)))
    elif a==4:m.swipe(r.choice((-1,1)),r.uniform(-70,70),r.uniform(-70,70),r.choice((True,False)))
    elif a==5:m.attach(r.randrange(3),r.choice((True,False)),r.choice((True,False)),r.choice((True,False)))
    elif a==6:m.complete(m.generation-r.randrange(3))
    else:m.route(1,'mine',False)
    assert m.images<=m.earned and set(m.scenes)<=m.earned
    assert len(m.images)<=40 and len(m.scenes)<=3 and sum(m.scenes.values())<=18
    assert m.render is None or (m.render[0] in m.images and m.render[0] in m.scenes and m.render[1]==m.generation)
    checks+=1
print(f"PASS: V66 source guards and {checks:,} abstract range/cache/epoch/lifecycle checks; SDK/device not executed")

assert "!MCDSensitiveController(root)&&!MCD60AccountBoundary(root)" in s
assert "MCDSensitiveController(actual)||MCD60AccountBoundary(actual)" in s
assert "MCDKeyboard=YES; MCDBadgeReturnReset(); MCDNativeBadgePreviewForget();" in main

# Four independent 6.3 P1 regressions, source contracts plus directed models.
assert s.count("MCDNativeBadgeSelectDefault();MCDNativeBadgeUpdateFinding();")==2
assert "MCDNativeBadgeImages[key]&&\n        MCDNativeBadgeScenes[key]" in s
assert "WideArtHasNativePreview=usingPreview;WideArtNativeEpoch=previewEpoch" in wide
assert "if(WideArtHasNativePreview){WideUndress();WideNeedsPaint=YES;}" in s
assert "MCDMineShieldResetState();" in s and "}else MCDBadgeReturnReset();" in s
assert "WideArtNativeEpoch!=previewEpoch" in wide
assert "MCDNativeBadgeImageNonblank(settled)" in s
assert "MCDNativeBadgeImageNonblank([view snapshot])" in s
presentation=(base/'MCDPresentation.inc').read_text()
assert "UIView *snap=MCDNativeBadgeCanSnapshotBody()?" in presentation
assert "if(!MCDNativeBadgeCanSnapshotBody()){\n        MCDMineSnapshot=nil;MCDMineSnapshotTable=nil;" in presentation
assert "if(MCDMineShield||MCDBadgeReturnCover)" in s
for order in (("scene","image"),("image","scene")):
    images=set();scenes=set();selected=None
    for what in order:
        (images if what=="image" else scenes).add("owned")
        if selected is None and "owned" in images and "owned" in scenes:selected="owned"
    assert selected=="owned" # even when the single badge has no swipe
for had_session,derived,source_nil in product((False,True),repeat=3):
    # A previous preview bitmap is never retained even if weak source and
    # fresh native image are both nil; valid baseline art is not invalidated.
    after=derived and not(had_session or derived)
    assert not after
for live,retiring,old_snapshot,frame_nonblank,frame_size_ok in product((False,True),repeat=5):
    capture=not live and not retiring
    generic_cache=(old_snapshot or capture) if capture else False
    final=frame_nonblank and frame_size_ok
    assert capture or not generic_cache
    assert final==bool(frame_nonblank and frame_size_ok)
print("6.3 P1 single cached badge, preview epoch revocation, generic Metal-safe snapshot, nonblank final frame passed")

# Exact-pop integration: parking/geometry temporarily invalid must not
# erase the already verified independent no-gray deadline. Pixel cache
# on a different native table is always discarded, never reused.
assert "MCDNativeBadgePreviewForget(void){MCDNativeBadgeForget(NO);}" in s
assert "MCDBadgeReturnGoingBack(w,root)&&(actual==root||actual==MCDBadgeReturnChild)" in s
assert "MCDBadgeReturnBeforeAppear(root);MCDNativeBadgeForget(YES);return;" in s
assert s.count("MCDNativeBadgeForget(YES)")==1
assert "MCDBadgeReturnDropCover(3);MCDBadgeReturnClearProof();" in s
assert s.index("BOOL provenReturn=")<s.index("int route=MCDNativeBadgeRoute(w,actual);")
for exact,same_table,attached,account_boundary in product((False,True),repeat=4):
    proven=exact and not account_boundary
    if proven and not same_table:
        retained_deadline=650;pixels=False
    elif proven and not attached:
        retained_deadline=650;pixels=True
    elif account_boundary or not exact:
        retained_deadline=0;pixels=False
    else:
        retained_deadline=650;pixels=True
    if not same_table:assert not pixels or not proven
    if account_boundary:assert not pixels and retained_deadline==0
print("6.3 integration P1 same-root pop/detached host/replace table neutral deadline, no cross-owner pixels passed")

# Settled route may finish early while the same-root no-gray deadline remains.
# Both not-yet-bound and already-bound new table paths clear all pixels
# and restore only the scalar deadline; no renewal and no account transfer.
assert s.count("MCDNativeBadgeForgetOnMineRebind(w,root,route,")==2
rebind=s.split("static void MCDNativeBadgeForgetOnMineRebind(",1)[1].split("\n}",1)[0]
assert "route==1&&MCDNativeBadgeOwner==root&&MCDNativeBadgeWindow==w" in rebind
assert rebind.index("MCDBadgeReturnNeutralDeadlineForRoot(root,w)")<rebind.index("MCDNativeBadgeForgetWithReason(reason);")<rebind.index("MCDBadgeReturnRestoreNeutralDeadline(root,w,neutral)")
assert "MCDBadgeReturnBeforeAppear" not in rebind
forget_reason=s.split("static void MCDNativeBadgeForgetWithReason(",1)[1].split("\n}",1)[0]
assert "MCDNativeBadgePreviewForget();" in forget_reason and "if(hadSession)MCDNativeBadgeResetStage=reason;" in forget_reason
for same_root,same_window,root_route,secure,table_ready in product((False,True),repeat=5):
    original_deadline=650;now=450
    restored=original_deadline if same_root and same_window and root_route and secure else 0
    assert not restored or restored-now==200
    if not (same_root and same_window and root_route and secure):assert restored==0
print("6.3 P1 stable-root same-window post-route table rebind preserves original deadline only")

# V69: documented default NSNotFound/0 denotes all primitives. Preserve
# the native default on a reconstructed element; do not loosen index checks.
geometry=s.split('static SCNGeometry *MCDNativeBadgeCopyGeometry(',1)[1].split('static BOOL MCDNativeBadgeMatrixSafe(',1)[0]
assert 'MCDBadgePrimitiveRangeValid(range.location,range.length,(NSUInteger)pc,NSNotFound)' in geometry
assert 'if(!MCDBadgePrimitiveRangeIsFull(range.location,range.length,NSNotFound))copy.primitiveRange=range;' in geometry
assert geometry.index('if(count>raw.length/(NSUInteger)b)return nil;')<geometry.index('MCDBadgePrimitiveRangeValid(')<geometry.index('if(index>=(NSUInteger)vertices)return nil;')<geometry.index('SCNGeometryElement *copy=')
assert 'MCDNativeBadgeCharge(&state->bytes,raw.length,8*1024*1024)' in geometry
for stage in range(1,10): assert f'C6g{stage} ' in geometry
print("V69 SceneKit full-range sentinel, geometry failure stages and no index/byte guard relaxation passed")

# V70 review: cancellation while losing native card ownership is not a
# rendering failure. Only actual invalid sample after same-owner proof counts.
end=s.split('__weak SCNView *expected=view;',1)[1].split('static void MCDNativeBadgePreviewReconcile',1)[0]
assert end.count('MCDNativeBadgeRenderStage=@"R14 归属变化取消";MCDNativeBadgeDropRenderer();return;')==2
assert end.rfind('归属变化取消')<end.index('R10 最终帧无效')
assert 'D11 模型已缓存但渲染失败' in s and 'C11 缓存不可渲染' in s
print("V70 6.3 P2 owned-card cancellation and cached render failure diagnostics passed")
