"""Focused contract/transition regression model; not UIKit or Swift execution."""
from pathlib import Path
import sys, math, random
file = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).with_name("MCDSwiftNativeTabs.swift")
s = file.read_text()
compact = s.split("private final class MCDCompactTabInput: UIView",1)[1].split("private final class MCDNativeTabsPassthroughView",1)[0]
passive = s.split("if model.items.count == 2 {\n            // Compact interaction",1)[1].split("} else if item.id",1)[0]
assert ".highPriorityGesture" not in passive and "Button {" not in passive
assert ".accessibilityAction" in passive and "model.requestSettings(item.id)" in passive
assert "if model.items.count != 2 {\n            let pan = UIPanGestureRecognizer" in s
assert "return owner.compactHitReceiver(in:self)" in s
assert "frames.contains(where: { $0.cgRectValue.contains(point) })" in s
assert "input.isUserInteractionEnabled = usesCompactInput" in s
assert "slot.flatMap { model.items.indices.contains($0) ? model.items[$0].id : nil }" in s
assert "model.beginOrMoveDrag(local.x, velocity:velocity)" in s
assert "touchesCancelled" in compact and "willResignActive" in compact
assert "zip(frames,current).allSatisfy { sameRect($0.0,$0.1) }" in compact
assert "wrapper.window === window" in compact and "gestureWindowRect,wrapper.convert(wrapper.bounds,to:window)" in compact
assert "if items.count == 2 { glassFrames = frames }" in s and "if items.count != 2 { glassFrames = frames }" in s
assert "let expectedX = (root.bounds.width-width)/2+4+CGFloat(frames.count)*slotWidth" in s
assert "selectionFill.frame(width:width,height:height,alignment:.leading)" in s
assert s.index('HStack(spacing: 0)',s.index('let selectionFill = Capsule()')) < s.index('.glassEffect(.clear, in:Capsule())')
assert "let artworkSelected = activePreview ? dragOccupancy > 0.18 : selected" in s
assert "1 + 0.20 * dragOccupancy" in s and ".scaleEffect(artworkScale)" in s
assert "let activePreview = compact && model.draggingX != nil" in s
assert "let lift = compact && !reduceMotion && (model.compactLensLifted || activeDrag)" in s
assert "let horizontal = abs(dx) >= 6 && abs(dx) > 1.35*abs(dy)" in compact
assert "if abs(dy) > 24" in compact
move_src=compact.split("private func updateMovement(",1)[1]
assert move_src.index("if abs(dy) > 24")<move_src.index("if !dragging")
assert "if dragging { horizontalExcursion = max(horizontalExcursion,abs(dx)) }" in compact
assert "else if !horizontal" not in compact
assert "let netHorizontal = abs(dx) >= 6 && abs(dx) > 1.35*abs(dy)" in compact
assert "horizontalExcursion >= 24 && abs(dx) <= 12 && abs(dy) <= 12" in compact
assert "let target: Int? = abs(dy) <= 24 && (netHorizontal || returnedNearOrigin)" in compact
assert "private var activeTouches: [ObjectIdentifier: Contact] = [:]" in compact
assert "weak var touch: UITouch?" in compact
assert "for touch in touches { activeTouches[ObjectIdentifier(touch)] = Contact(touch) }" in compact
assert "touch.phase == .began && trackedTouch !== touch" in compact
assert "guard trackedTouch == nil, !quarantined, activeTouches.count == 1" in compact
assert "if quarantined || !activeTouches.isEmpty" in compact
assert compact.count("removeContacts(touches)") == 2
assert "quarantined = !activeTouches.isEmpty" in compact and "touch.phase != .ended && touch.phase != .cancelled" in compact
assert "!self.quarantined, self.activeTouches.count == 1" in compact
assert "abortSequence()           // vertical/ambiguous motion isn't a tap" in compact
assert "self.epoch == started, !self.dragging, !self.consumed" in compact
assert "self.owner?.compactRequestSettings(self.slot)" in compact
assert "updateMovement(touch)" in compact
assert compact.index("trackedTouch = nil", compact.index("override func touchesEnded")) < compact.index("owner.compactEndDrag(target)")
assert "owner.compactRequest(oldSlot)" in compact
assert "if model.selection != index { compactInput?.cancelCurrentTouch() }" in s
# Event sequence reference: positions in wrapper, 2 measured hit frames.
frames=((4,13,101,69),(101,13,198,69))
centers=(52.5,149.5)
def inside(p,r): return r[0]<=p[0]<r[2] and r[1]<=p[1]<r[3]
class Track:
    def __init__(self, selected, start):
        self.sel=selected; self.start=start; self.last=start
        self.slot=next((i for i,r in enumerate(frames) if inside(start,r)),None)
        self.anchor=centers[selected]-start[0] if self.slot==selected else 0
        self.active=self.slot is not None
        self.dragging=False; self.consumed=False; self.action=[]; self.lens=None;self.excursion=0
    def abort(self):
        self.dragging=False; self.consumed=True; self.lens=None
    def move(self,p,valid=True):
        if not self.active or self.consumed: return
        if not valid: self.abort(); return
        dx=p[0]-self.start[0];dy=p[1]-self.start[1]
        if abs(dy)>24:self.abort();return
        horizontal=abs(dx)>=6 and abs(dx)>1.35*abs(dy)
        if not self.dragging:
            if horizontal: self.dragging=True
            elif abs(dy)>=8 or math.hypot(dx,dy)>12: self.abort();return
        self.last=p
        if self.dragging:
            self.excursion=max(self.excursion,abs(dx))
            if not -11<=p[1]<=93: self.abort();return
            self.lens=p[0]+self.anchor
    def hold(self,valid=True):
        if self.active and valid and not self.dragging and not self.consumed and self.slot==1 and inside(self.last,frames[self.slot]) and math.dist(self.last,self.start)<=8:
            self.consumed=True;self.action.append('settings')
    def cancel(self):
        self.active=False;self.dragging=False;self.consumed=False;self.lens=None
    def end(self,p,valid=True):
        if not self.active: return
        if not valid: self.cancel();return
        self.move(p)
        if not self.consumed:
            if self.dragging:
                dx=p[0]-self.start[0];dy=p[1]-self.start[1]
                net=abs(dx)>=6 and abs(dx)>1.35*abs(dy)
                returned=self.excursion>=24 and abs(dx)<=12 and abs(dy)<=12
                if abs(dy)<=24 and (net or returned):
                    slot=min((0,1), key=lambda i:abs(centers[i]-p[0]-self.anchor))
                    if slot!=self.sel:self.action.append(('select',slot))
            elif inside(p,frames[self.slot]) and math.dist(p,self.start)<=8:
                self.action.append(('tap',self.slot))
        self.cancel()
# Actual scenario contract: home->mine and mine->home, tap after no movement,
# cancel on vertical/multi/geometry-invalid/app state, long-press exactly once.
for sel in (0,1):
    other=1-sel
    start=(centers[sel],40); target=(centers[other],40)
    a=Track(sel,start)
    for f in range(1,21): a.move((start[0]+(target[0]-start[0])*f/20,40))
    assert a.dragging and abs(a.lens-target[0])<1e-6 and not a.action
    a.end(target);assert a.action==[('select',other)] and a.lens is None
    a=Track(sel,target);a.end(target);assert a.action==[('tap',other)]
    a=Track(sel,start);a.move(target);a.move((target[0],160));a.end(target)
    assert not a.action and a.lens is None
    a=Track(sel,start);a.move(target);a.abort();a.end(target);assert not a.action
    a=Track(sel,start);a.move(target);a.end(target,False);assert not a.action
    a=Track(sel,start);a.move(target);a.cancel();a.end(target);assert not a.action
    a=Track(sel,start);a.end(target);assert a.action==[('select',other)] # coalesced release
    a=Track(sel,(149.5,40));a.hold();a.hold();a.end((149.5,40));assert a.action==['settings']
    a=Track(sel,(149.5,40));a.move((140,40));a.hold();a.end((52.5,40));assert a.action!=['settings']
    a=Track(sel,(52.5,40));a.move((52.5,52));a.end((52.5,40));assert not a.action
    a=Track(sel,(1,40));a.move(target);a.hold();a.end(target);assert not a.action
# 6.3 P1 regression: selected Home, start in unselected Mine so the
# drag follows the finger directly. It would have selected Mine before
# the fix; 45pt vertical net is still inside the y tolerance.
a=Track(0,(120,40));a.move((127,40));assert a.dragging and a.lens==127
a.end((127,85));assert not a.action and a.lens is None
# A drag that returns near its origin without a significant vertical turn
# should release to rollback, never an ordinary tap or off-center route.
a=Track(0,(52.5,40));a.move((150,40));a.move((55,40));a.end((55,40))
assert not a.action
# V65 bug reproduction: crossing initial x while hand drift is 9pt must
# not re-arbitrate/cancel the already-latched horizontal contact.
for sel in (0,1):
    for originating_slot in (0,1):
        x=centers[originating_slot];other=centers[1-originating_slot]
        a=Track(sel,(x,40))
        a.move((other,47));assert a.dragging and not a.action
        a.hold();a.hold() # a stationary touch never collapses or opens settings
        assert a.dragging and a.lens==other and not a.action
        a.move((x,49));assert a.dragging and a.lens==x and not a.action
        a.move((other,48));assert a.dragging and a.lens==other
        a.move((x,48));assert a.dragging and a.lens==x
        a.end((x,48))
        expected=[] if originating_slot==sel else [('select',originating_slot)]
        assert a.action==expected and a.lens is None
        # Another round starts cleanly after the completed release, then
        # again after an intentionally cancelled vertical movement.
        actual=originating_slot
        b=Track(actual,(x,40));b.move((other,40));b.end((other,40))
        assert b.action==[('select',1-originating_slot)]
        b=Track(1-originating_slot,(other,40));b.move((x,40));b.move((x,72));b.end((x,40))
        assert not b.action and b.lens is None
        c=Track(1-originating_slot,(other,40));c.move((x,40));c.end((x,40))
        assert c.action==[('select',originating_slot)]
# The prior 6.3 direction regression still rejects a vertical turn in the
# expanded visual bounds. A return after small non-horizontal excursion
# cannot exploit the reversal-near-origin exception.
a=Track(0,(120,40));a.move((127,40));a.end((123,61));assert not a.action
# Coalesced first move with vertical departure must cancel just like sampled movement.
for samples in (((102.5,70),),((62.5,46),(102.5,70))):
    a=Track(0,(52.5,40))
    for p in samples:a.move(p)
    a.end((149.5,40));assert not a.action
# Fixed real hit areas, visual lens overlap preview and 1.20x artwork at
# endpoint; both icons tinted at middle, neither actual tab selected.
for host in range(180,1025):
    w=min(host-24,202);slot=(w-8)/2;glyph=min(20,slot*.25)
    c0=4+slot/2;c1=4+slot*1.5
    for c in (c0,(c0+c1)/2,c1):
        lensw=(slot-2)*1.28
        x=max(-12,min(w-lensw+12,c-lensw/2))
        occupancy=[max(0,min(i+glyph,x+lensw)-max(i-glyph,x))/(2*glyph) for i in (c0,c1)]
        scales=[1+.20*o for o in occupancy]
        assert all(1<=v<=1.20+1e-8 for v in scales)
        if c==c0: assert occupancy[0]>.99 and occupancy[1]==0
        elif c==c1: assert occupancy[1]>.99 and occupancy[0]==0
        else: assert min(occupancy)>.18
        assert 78<=82 and (host-w)/2+x>=-1e-8 and (host-w)/2+x+lensw<=host+1e-8
# Quarantine all active contacts until actual terminal events. This model is
# separate from slider geometry so we can test contact interleavings.
class ContactGate:
    def __init__(self):
        self.contacts=set();self.primary=None;self.q=False;self.actions=[]
    def down(self,contacts):
        contacts=set(contacts)
        self.contacts |= contacts
        if self.primary is not None or self.q or len(self.contacts)!=1 or len(contacts)!=1:
            self.q=True
        else:self.primary=next(iter(contacts))
    def up(self,contacts):
        contacts=set(contacts);self.contacts-=contacts
        if self.q or self.contacts:
            if self.primary in contacts:self.primary=None
            self.q=bool(self.contacts)
            if not self.contacts:self.primary=None
            return
        if self.primary in contacts:self.actions.append(self.primary)
        self.primary=None;self.q=False
    def cancel(self,contacts):
        self.contacts-=set(contacts)
        self.primary=None;self.q=bool(self.contacts)
    def external_cancel(self):
        self.primary=None;self.q=bool(self.contacts)
# A held, B held, A released, C down/up while B held; C must NEVER click.
for terminal in ("up","cancel"):
    gate=ContactGate();gate.down("A");gate.down("B");getattr(gate,terminal)("A")
    assert gate.q and gate.contacts=={"B"}
    gate.down("C");gate.up("C");assert gate.actions==[] and gate.q
    getattr(gate,terminal)("B");assert not gate.contacts and not gate.q
    gate.down("D");gate.up("D");assert gate.actions==["D"]
# Cancellation of a second contact doesn't resurrect the primary gesture.
gate=ContactGate();gate.down("A");gate.down("B");gate.cancel("B");gate.up("A");assert not gate.actions
gate.down("C");gate.external_cancel();gate.down("D");gate.up("D");gate.up("C");assert not gate.actions
gate.down("E");gate.up("E");assert gate.actions==["E"]
# Simultaneous first contacts are quarantined too.
gate=ContactGate();gate.down("AB");gate.up("A");gate.down("C");gate.up("C");gate.cancel("B");assert not gate.actions
gate.down("D");gate.up("D");assert gate.actions==["D"]
# Random path invariants: a single session must never activate twice; no
# consumed/cancelled movement subsequently turns into tap/selection.
rng=random.Random(63)
for _ in range(20000):
    sel=rng.choice((0,1));start=(rng.uniform(-20,220),rng.uniform(-20,100))
    a=Track(sel,start)
    for _ in range(rng.randrange(1,9)):
        p=(rng.uniform(-100,300),rng.uniform(-100,180))
        event=rng.randrange(6)
        if event==0:a.hold()
        elif event==1:a.abort()
        elif event==2:a.cancel()
        else:a.move(p,valid=event!=3)
    a.end((rng.uniform(-100,300),rng.uniform(-100,180)))
    assert len(a.action)<=1 and a.lens is None
print("V65 continuous reversal, held lens/occupancy, fresh release/cancel rounds, 6.3 P1 vertical and contact quarantine, 845 widths x 3 lens positions, 20,000 transition-model sequences passed (not UIKit execution).")
