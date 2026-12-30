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
assert move_src.index("if !dragging")<move_src.index("if abs(dy) > 24")<move_src.index("if horizontal")
assert "bounds.minY-24" not in move_src.split("override func touchesEnded",1)[0]
assert "horizontalExcursion = max(horizontalExcursion,abs(dx))" in compact
assert "verticalExcursion = max(verticalExcursion,abs(dy))" in compact
assert compact.count("!hasOtherActiveContact(touch,event)") == 3
assert "event?.allTouches" in compact and "other.window === touchWindow" in compact
assert "other.phase != .ended && other.phase != .cancelled" in compact
assert "else if !horizontal" not in compact
assert "let meaningfulDrag = horizontalExcursion >= 24 ||" in compact
assert "verticalExcursion <= 24 && abs(dx) >= 6 && abs(dx) > 1.35*abs(dy)" in compact
assert "let target: Int? = wasDragging && meaningfulDrag" in compact
assert "point.y >= bounds.minY-64 && point.y <= bounds.maxY+64" in compact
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
        self.dragging=False; self.consumed=False; self.action=[]; self.lens=None;self.excursion=0;self.vertical=0
    def abort(self):
        self.dragging=False; self.consumed=True; self.lens=None
    def move(self,p,valid=True,other=False):
        if not self.active or self.consumed: return
        if not valid or other: self.abort(); return
        dx=p[0]-self.start[0];dy=p[1]-self.start[1]
        horizontal=abs(dx)>=6 and abs(dx)>1.35*abs(dy)
        if not self.dragging:
            if abs(dy)>24:self.abort();return
            if horizontal: self.dragging=True
            elif abs(dy)>=8 or math.hypot(dx,dy)>12: self.abort();return
        self.last=p
        if self.dragging:
            self.excursion=max(self.excursion,abs(dx))
            self.vertical=max(self.vertical,abs(dy))
            self.lens=p[0]+self.anchor
    def hold(self,valid=True):
        if self.active and valid and not self.dragging and not self.consumed and self.slot==1 and inside(self.last,frames[self.slot]) and math.dist(self.last,self.start)<=8:
            self.consumed=True;self.action.append('settings')
    def cancel(self):
        self.active=False;self.dragging=False;self.consumed=False;self.lens=None
    def end(self,p,valid=True,other=False):
        if not self.active: return
        if not valid or other: self.cancel();return
        self.move(p)
        if not self.consumed:
            if self.dragging:
                dx=p[0]-self.start[0];dy=p[1]-self.start[1]
                meaningful=self.excursion>=24 or (self.vertical<=24 and abs(dx)>=6 and abs(dx)>1.35*abs(dy))
                if meaningful and -51<=p[1]<=133:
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
    a=Track(sel,start);a.move(target);a.move((target[0],160));assert a.dragging and a.lens==target[0];a.end((target[0],160))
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
        b=Track(1-originating_slot,(other,40));b.move((x,40));b.move((x,72));b.abort();b.end((x,40))
        assert not b.action and b.lens is None
        c=Track(1-originating_slot,(other,40));c.move((x,40));c.end((x,40))
        assert c.action==[('select',originating_slot)]
# The prior 6.3 direction regression still rejects a vertical turn in the
# expanded visual bounds. A return after small non-horizontal excursion
# cannot exploit the reversal-near-origin exception.
a=Track(0,(120,40));a.move((127,40));a.end((123,61));assert not a.action
# Independent strict acquisition: unknown high-dy coalesced first sample
# does not start a drag. Once captured, the same out-of-bar motion instead
# remains latched; subsequent true UIKit cancellation still rolls back.
a=Track(0,(52.5,40));a.move((102.5,70));a.end((149.5,40));assert not a.action
for selected in (0,1):
    start=centers[selected];dest=centers[1-selected]
    # User reported a slight exit interrupts the lens. Test both directions,
    # wide excursions, pauses, reversals and very far drag/re-entry.
    for y in (-80,-12,0,12,70,85,110,160,300):
        a=Track(selected,(start,40));a.move((start+(dest-start)*.12,40));assert a.dragging
        a.move((dest,y));assert a.dragging and a.lens==dest
        a.hold();assert a.dragging and a.lens==dest and not a.action
        a.move((start,y));assert a.dragging and a.lens==start
        a.move((dest,y));assert a.dragging and a.lens==dest
        a.end((dest,40));assert a.action==[('select',1-selected)] and a.lens is None
    for y in (-60,-51,-30,0,70,100,133,140):
        a=Track(selected,(start,40));a.move((start+(dest-start)*.12,40));a.move((dest,y));a.end((dest,y))
        assert a.action==([('select',1-selected)] if -51<=y<=133 else []), (selected,y,a.action)
    a=Track(selected,(start,40));a.move((dest,40));a.move((dest,100));a.end((dest,100),False);assert not a.action
    a=Track(selected,(start,40));a.move((dest,40));a.move((dest,100));a.abort();a.end((dest,40));assert not a.action
# 6.3 V66 P1: short horizontal nudge followed by large vertical history
# cannot commit even after returning to a nearly horizontal final point.
for selected,start,direction in ((0,120,1),(1,80,-1)):
    a=Track(selected,(start,40));a.move((start+7*direction,40));a.move((start+7*direction,-100))
    assert a.dragging and a.lens is not None
    a.end((start+7*direction,40));assert not a.action
    # A real second same-window contact outside bottom-bar input can appear
    # in UIEvent.allTouches without its callbacks reaching this receiver.
    for when in ("move","end"):
        a=Track(selected,(centers[selected],40));a.move((centers[1-selected],40));assert a.dragging
        if when=="move":a.move((centers[1-selected],42),other=True);a.end((centers[1-selected],40))
        else:a.end((centers[1-selected],40),other=True)
        assert not a.action and a.lens is None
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
print("V66 out-of-capsule touch capture, release tolerance and rollback, continuous reversal, held lens/occupancy, strict acquisition and contact quarantine, 845 widths x 3 lens positions, 20,000 transition-model sequences passed (not UIKit execution).")
