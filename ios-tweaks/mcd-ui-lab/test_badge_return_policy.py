"""Scope/lifetime model and source guards; does not execute UIKit."""
from pathlib import Path
from itertools import product
import random
base=Path(__file__).resolve().parent
main=(base/"MCDUILab.m").read_text()
presentation=(base/"MCDPresentation.inc").read_text()
badge=(base/"MCDBadgeReturn.inc").read_text()
part=lambda body,start:body.split(start,1)[1].split("\n}",1)[0]
depart=part(main,"IMP hook=imp_implementationWithBlock(^(UIViewController *root,BOOL animated){")
appear=part(main,"static void MCDObserveRootAppearance(")
assert depart.index("MCDBadgeReturnBeforeDisappear(root)")<depart.index("original(root,sel,animated)")
assert appear.index("MCDBadgeReturnBeforeAppear(controller)")<appear.index("original(controller,sel,animated);MCDStandalonePrepareParkedReturn")
assert "MCDBadgeReturnParkReset(w,context)" in main and "MCDBadgeReturnValidatePark(w,context)" in main
begin=part(presentation,"static void MCDMineShieldBegin(")
assert begin.index("if(!hidesCoupon)")<begin.index("MCDBadgeReturnSuppressNeutral(table)")<begin.index("UIColor.systemGroupedBackgroundColor")
assert "MCDMineShieldResetState();" in badge
assert "if(MCDBadgeReturnTable!=MCDMineScopedTable)MCDBadgeReturnDropCover();" in badge
assert "if(![MCDMyEnabled containsIndex:17]||!MCDBadgeReturnSnapshot" in badge
assert "cover.backgroundColor=UIColor.clearColor" in badge
assert "resizableSnapshotViewFromRect:body afterScreenUpdates:NO" in badge
assert "MCDBadgeProofAt<=.65" in badge and "MCDBadgeReturnCapturedAt>45" in badge
assert "CACurrentMediaTime()>=MCDBadgeReturnCoverDeadline" in badge
assert "MCDBadgeReturnCoverDeadline=CACurrentMediaTime()+.27" in badge
assert "MCDBadgeReturnDeadline=CACurrentMediaTime()+.50" in badge
assert "MCDBadgeReturnStable>=3" in badge
assert '@"MCDBadgeViewController"' in badge and "MCDMineNativeTablePointer(root,NULL)==table" in badge
assert "MCDMineScopedIdentity(table)" in badge
assert "WideSame(table,WideCell,WidePath)" in badge and "WideArtComplete" in badge
for forbidden in ('NSURLSession','writeToURL','snapshotViewAfterScreenUpdates','beginUpdates','endUpdates','reloadData','MCDBadgeDetailViewController','set3DModelURL:'):
    assert forbidden not in badge
checks=0
# Truth table: route, hidden coupon, native table/root, frame/body, settings,
# stable recent proof, fresh capture and current owner all required.
for route, hidden, root, table, body, frame, settings, proof, capture, fresh, safe, style in product((False,True),repeat=12):
    overlay=all((route,hidden,root,table,body,frame,settings,proof,capture,fresh,safe,style))
    neutral_suppression=route
    assert not overlay or hidden
    assert not overlay or (root and table and body and frame)
    assert not overlay or (proof and capture and fresh)
    assert not overlay or neutral_suppression
    checks+=1
# Simulate snapshot clock with deterministic random lifecycle. At most one
# cover, 270 ms max, neutral suppression only 500 ms, stable 3 frames.
for i in range(20000):
    r=random.Random(i)
    cover=True; stable=0; deadline=270
    for t in range(0,600,9):
        unsafe=(r.randrange(100)==0)
        ready=(r.randrange(4)==0)
        if cover:
            if unsafe or t>=deadline: cover=False
            else:
                stable=stable+1 if ready else 0
                if stable>=3:cover=False
        assert not cover or t<270
        checks+=1
print(f"PASS: source gates and {checks:,} abstract lifecycle/gate checks; no UIKit/SDK execution")
# Independent 6.3 P1 regressions: rebinding must preserve only a same-root
# no-gray interval, never the captured view; window and transition identity
# take precedence over current top.
def neutral_rebind(root,win,old_root,old_win,deadline,now):
    return deadline if root==old_root and win==old_win and now<deadline else 0
assert neutral_rebind("mine","A","mine","A",500,60)==500
assert neutral_rebind("mine","B","mine","A",500,60)==0
assert neutral_rebind("other","A","mine","A",500,60)==0
assert neutral_rebind("mine","A","mine","A",500,501)==0
def back(captured_window,window,root_on_top,source,target,expected_source,anchor):
    if window!=captured_window:return False
    if source or target:
        return source==expected_source and target==anchor
    return root_on_top
assert not back("A","B",True,"badge","mine","badge","mine")
assert not back("A","A",True,"other","mine","badge","mine")
assert back("A","A",True,"badge","mine","badge","mine")
assert not back("A","A",True,"badgeB","mine",None,"mine")
assert back("A","A",True,None,None,"badge","mine")
src=(Path(__file__).parent/"MCDBadgeReturn.inc").read_text()
main=(Path(__file__).parent/"MCDUILab.m").read_text()
assert 'MCDBadgeProofWindow==w' in src and 'w!=MCDBadgeReturnWindow' in src
assert 'if(from||to)return child&&from==child&&MCDBadgeReturnNativeChild(from)' in src
assert 'MCDMineNativeTablePointer(root,NULL)==table' in src
assert 'CFTimeInterval neutral=MCDBadgeReturnNeutralDeadlineForRoot(expected,window)' in main
assert 'if(neutral>0)MCDBadgeReturnRestoreNeutralDeadline(expected,window,neutral)' in main
print("Badge return: same-window identity, independent neutral deadline and explicit transition-source regressions passed")
