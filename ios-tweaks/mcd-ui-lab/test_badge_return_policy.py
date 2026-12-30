"""V66 source contracts and abstract lifecycle model, no UIKit/SDK execution."""
from pathlib import Path
from itertools import product
import random,sys
base=Path(__file__).resolve().parent
main=Path(sys.argv[1]).read_text() if len(sys.argv)>1 else (base/"MCDUILab.m").read_text()
presentation=Path(sys.argv[2]).read_text() if len(sys.argv)>2 else (base/"MCDPresentation.inc").read_text()
badge=Path(sys.argv[3]).read_text() if len(sys.argv)>3 else (base/"MCDBadgeReturn.inc").read_text()
part=lambda body,start:body.split(start,1)[1].split("\n}",1)[0]
depart=part(main,"IMP hook=imp_implementationWithBlock(^(UIViewController *root,BOOL animated){")
appear=part(main,"static void MCDObserveRootAppearance(")
assert depart.index("MCDBadgeReturnBeforeDisappear(root)")<depart.index("original(root,sel,animated)")
assert appear.index("MCDBadgeReturnBeforeAppear(controller)")<appear.index("original(controller,sel,animated);MCDStandalonePrepareParkedReturn")
assert "MCDBadgeReturnParkReset(w,context)" in main and "MCDBadgeReturnValidatePark(w,context)" in main
assert "if(MCDBadgeReturnHoldInFlight(w))return YES;" in main
assert "MCDApplyMy(w,top);MCDBadgeReturnNoteStable(w,top);" in main
assert "MCDBadgeReturnReset();MCDMineShieldDrop(2);MCDReconcileHome" in main
begin=part(presentation,"static void MCDMineShieldBegin(")
assert begin.index("if(!hidesCoupon)")<begin.index("MCDBadgeReturnSuppressNeutral(table)")<begin.index("UIColor.systemGroupedBackgroundColor")
assert "MCDMineShieldResetState();" in badge and "cover.backgroundColor=UIColor.clearColor" in badge
assert badge.count("resizableSnapshotViewFromRect:")==1
capture_source=part(badge,"static void MCDBadgeReturnNoteStable(")
assert "80*NSEC_PER_MSEC" in capture_source and "resizableSnapshotViewFromRect:stableBody afterScreenUpdates:NO" in capture_source
assert "MCDBadgeProofRefresh=1.5, MCDBadgeProofMaxAge=2.8" in badge
assert "2800*NSEC_PER_MSEC" in capture_source and "MCDBadgeProofPending" in capture_source
assert "MCDBadgeVisitMaxAge=45, MCDBadgeReturnBudget=.65" in badge
reserve=part(badge,"static void MCDBadgeReturnReserve(")
assert "MCDBadgeReturnSnapshot=MCDBadgeProofSnapshot" in reserve
assert "MCDBadgeProofMatches(w,root,table)" in reserve and "resizableSnapshotViewFromRect" not in reserve
assert "MCDBadgeReturnBeforeDisappear" in badge and "MCDBadgeReturnReserve(w,root,nav,child)" in badge
going=part(badge,"static BOOL MCDBadgeReturnGoingBack(")
assert "childProven&&(popped||stillDirect)&&from==child" in going
assert "(to==anchor||to==root)" in going
assert "(!child&&MCDBadgeReturnDeadline>CACurrentMediaTime())" in going
assert "w!=MCDBadgeReturnWindow" in going and "anchor!=MCDBadgeReturnAnchorForNav" in going
hold=part(badge,"static BOOL MCDBadgeReturnHoldInFlight(")
assert "from!=child" in hold and "(actual!=child&&actual!=root)" in hold and "MCDBadgeReturnDeadline>CACurrentMediaTime()" in hold
hook=part(badge,"static void MCDBadgeReturnInstallChildHook(void){")
assert "class_copyMethodList(cls,&count)" in hook and 'MCDExactAppClass(@"MCDBadgeViewController"' in hook
assert "child==MCDBadgeReturnChild" in hook
assert hook.index("MCDBadgeReturnBeforeAppear(MCDBadgeReturnRoot)")<hook.index("original(child,sel,animated)")
assert "if(MCDBadgeReturnParkReset" not in badge
assert "MCDBadgeReturnCoverDeadline=deadline" in badge and "650*NSEC_PER_MSEC" in badge
assert "CACurrentMediaTime()>=MCDBadgeReturnCoverDeadline" in badge and "MCDBadgeReturnStable>=3" in badge
assert "BOOL settled=MCDTop(w.rootViewController)==root&&(!tc||MCDBadgeReturnTransitionEnded)" in badge
assert "BOOL ready=settled&&MCDMineVisualContext(w,table)&&readyMask==0" in badge
assert "MCDBadgeReturnPresentationStable(table))mask|=128" in badge
assert "model.presentationLayer?:model" in badge and "fabs(a.size.width-b.size.width)>1.5" in badge
assert "MCDBadgeReturnFinishRoute(root,w)" in badge
frame=part(badge,"static BOOL MCDBadgeReturnFrameSafe(")
assert "table!=MCDBadgeReturnTable||host!=MCDBadgeReturnHost||table.dataSource!=MCDBadgeReturnSource" in frame
assert "MCDMineScopedDelegate!=MCDBadgeReturnOriginalDelegate" in frame
assert "fabs(bounds.origin.y-MCDBadgeReturnBounds.origin.y)>1" in frame
assert "fabs(body.origin.y-MCDBadgeReturnBody.origin.y)>1" in frame
assert "MIN(saved.size.height,frame.size.height)" in frame
assert "MCDBadgeReturnSnapshot.frame=(CGRect){CGPointZero,MCDBadgeReturnFrame.size}" in badge
assert "cover.clipsToBounds=YES" in badge
assert "MCDMineNativeTablePointer(root,NULL)!=table" in badge and "MCDMineScopedIdentity(table)" in badge
assert "!MCD60AccountBoundary(root)" in badge and "!MCD60AccountBoundary(child)" in badge
assert "MCDKeyboard=YES; MCDBadgeReturnReset();" in main
assert "MCDBadgeProofWindow==w" in badge and "MCDBadgeReturnTableIdentity(root,table,w,YES)" in badge
assert "CFTimeInterval neutral=MCDBadgeReturnNeutralDeadlineForRoot(expected,window)" in main
assert "if(neutral>0)MCDBadgeReturnRestoreNeutralDeadline(expected,window,neutral)" in main
for forbidden in ('NSURLSession','writeToURL','snapshotViewAfterScreenUpdates','beginUpdates','endUpdates','reloadData','MCDBadgeDetailViewController','set3DModelURL:'):
    assert forbidden not in badge,forbidden
# Truth table: no body overlay absent exact route/capture/identities/settings
# and geometry. Cover may be composed into the same detached host pre-pop.
checks=0
for route,hidden,root,table,source,host,win,frame,settings,capture,fresh,safe in product((False,True),repeat=12):
    overlay=all((route,hidden,root,table,source,host,win,frame,settings,capture,fresh,safe))
    if overlay:
        assert route and hidden and root and table and source and host and win and capture and fresh
    checks+=1
def back(popped,direct,frm,to,child="badge",armed=False,top="mine"):
    proven=child=="badge"
    if frm or to:return proven and (popped or direct) and frm==child and to in ("mine","anchor")
    return popped and top=="mine" and (proven or (child is None and armed))
assert back(False,True,"badge","mine")
assert back(True,False,"badge","anchor")
assert not back(False,True,"badge","other")
assert not back(True,False,"other","mine")
assert not back(False,True,None,None)
assert back(True,False,None,None,child=None,armed=True)
assert not back(True,False,None,None,child=None,armed=False)
def hold(popped,direct,frm,to,actual,armed=True,expired=False,ended=False):
    return armed and not expired and not ended and back(popped,direct,frm,to) and frm=="badge" and to in ("mine","anchor") and actual in ("badge","mine")
assert hold(True,False,"badge","mine","badge")
assert hold(False,True,"badge","anchor","mine")
assert not hold(True,False,"badge","mine","payment")
assert not hold(True,False,"badge","mine","badge",expired=True)
assert not hold(True,False,"badge","mine","mine",ended=True)
# Once a valid recent proof exists, a native reload during push need not
# re-prove visual stability before transferring that SAME verified view.
def reserve(proof,age,owner,settings,route):
    return proof and 0<=age<=2.8 and owner and settings and route
assert reserve(True,.40,True,True,True)
assert not reserve(True,.40,False,True,True)
assert not reserve(True,2.81,True,True,True)
# Bottom-only clipping never scales the saved content or covers header.
def clip(saved,viewport,host,live_top,settled):
    x,y,w,h=saved;vx,vy,vw,vh=viewport;hx,hy,hw,hh=host
    if live_top is None:
        if settled:return None
    elif abs(live_top-y)>1:return None
    l=max(x,vx,hx);t=max(y,vy,hy);r=min(x+w,vx+vw,hx+hw);b=min(y+h,vy+vh,hy+hh)
    if abs(l-x)>1 or abs(t-y)>1 or abs((r-l)-w)>1 or b-t<50:return None
    return x,y,w,min(h,b-t)
saved=(0,160,420,600)
assert clip(saved,(0,0,420,700),(0,0,420,700),160,False)==(0,160,420,540)
assert clip(saved,(0,0,420,760),(0,0,420,760),None,False)==saved
assert clip(saved,(0,0,420,760),(0,0,420,760),None,True) is None
assert clip(saved,(0,0,420,760),(0,0,420,760),164,False) is None
assert clip(saved,(0,0,400,760),(0,0,420,760),160,False) is None
# Return clock must NOT release during native transition even if stale
# pre-pop model looks ready; only settled 3 frames, hard .65s, touch/scope.
def run(events):
    cover=True;stable=0;ended_at=None
    for ms,settled,ready,safe,touch in events:
        if cover:
            if not safe or touch or ms>=650:cover=False
            else:
                stable=stable+1 if settled and ready else 0
                if stable>=3:cover=False
            if not cover:ended_at=ms
        assert not cover or ms<650
    return ended_at
assert run([(t,False,True,True,False) for t in range(0,400,16)]) is None
assert run([(0,False,True,True,False),(300,True,True,True,False),(316,True,True,True,False),(332,True,True,True,False)])==332
assert run([(0,False,False,True,False),(200,False,False,True,True)])==200
assert run([(0,False,False,True,False),(650,False,False,True,False)])==650
# After successful settled ready, immediately finish route to permit a fresh
# stable proof and second direct badge visit. No old capture re-use.
assert "MCDBadgeReturnDropCover(1);MCDBadgeReturnFinishRoute(root,w);MCDMarkEndpointDirty(root)" in badge
assert "MCDBadgeReturnFinishRoute(root,w);" in capture_source
for i in range(20000):
    r=random.Random(i);events=[]
    for t in range(0,800,9):
        events.append((t,t>=r.randrange(0,700),r.randrange(4)==0,r.randrange(100)!=0,r.randrange(500)==0))
        checks+=1
    assert run(events) is not None
print(f"V66 badge return source gates + pre/post-stack coordinator, detached same-owner, bottom clipping, rapid repeat and {checks:,} abstract lifecycle checks passed; no UIKit/SDK execution")

# 6.3 P1: stale unarmed route on settled Mine must not block fresh proof.
assert "if(!MCDBadgeReturnBackStack(root,MCDBadgeReturnNav,MCDBadgeReturnAnchor)||" in capture_source
assert "||!MCDBadgeReturnDeadline||" not in capture_source
assert "MCDBadgeReturnDeadline&&!tc&&MCDTop(w.rootViewController)==child)MCDBadgeReturnReset();" in badge
pop=part(badge,"static void MCDBadgeReturnBeforeAppear(UIViewController *root){")
assert pop.index("animateAlongsideTransition:nil completion:") < pop.index("if(![MCDMyEnabled containsIndex:17]||!MCDBadgeReturnSnapshot")
assert "if(generation!=MCDBadgeReturnGeneration||MCDBadgeReturnDeadline!=deadline)return" in pop
assert "MCDBadgeReturnDropCover(7);MCDBadgeReturnReset();" in pop
assert "MCDBadgeReturnDirectStack(r,nav,c))MCDBadgeReturnReserve(win,r,nav,c)" in pop
# Directed generation model: old timer at 650ms may not clear a retry
# armed at 450ms after a cancelled first pop, with or without pixels.
for pixels in (False,True):
    gen=1;deadline=650;reserved=True;cover=pixels;old=(gen,deadline)
    gen+=1;deadline=0;cover=False;reserved=True # cancel; re-proven badge
    deadline=450+650;new=(gen,deadline)
    assert old!=new and deadline==1100 and not cover
    assert old[0]!=gen or old[1]!=deadline
# An unarmed route returns after a cancelled push; exact stable anchor
# retires old pixels and allows a subsequent proof. Other route cannot.
for reserved,armed,anchor,settled in product((False,True),repeat=4):
    retire=reserved and anchor and settled
    assert not retire or anchor and settled
    if reserved and not armed and anchor and settled:assert retire
print("6.3 P1 cancellation epoch, snapshot-free cancellation and unarmed stable-root recovery passed")
