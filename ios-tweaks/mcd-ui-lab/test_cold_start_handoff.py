"""Source contract and abstract policy model only; no UIKit execution."""
from pathlib import Path
import random,sys
base=Path(__file__).parent
p=Path(sys.argv[1]).read_text() if len(sys.argv)>1 else (base/"MCDPresentation.inc").read_text()
m=Path(sys.argv[2]).read_text() if len(sys.argv)>2 else (base/"MCDUILab.m").read_text()
start=p.split("// Mine table handoff.",1)[0]
# Independent Mine regression: visible native coupons never create a gray body shield.
assert "if(!hidesCoupon)" in p.split("// Mine table handoff.",1)[1]
# Constructor matched guard and early hook call before queued binding.
ctor=m.split("__attribute__((constructor)) static void MCDStart(void)",1)[1]
assert ctor.index("MCD_TARGET_BUILD")<ctor.index("MCDColdArmPrelaunch(prefs)")<ctor.index("dispatch_async(dispatch_get_main_queue()")
assert start.count("[[MCDLab64LaunchSurface alloc] initWithFrame:frame]")==1
promotion=start.split("static void MCDColdCoverConsider(",1)[1].split("static void MCDColdCoverRaise",1)[0]
assert "if(!MCDColdCover||MCDColdCoverConsumed" in promotion and "[w addSubview:MCDColdCover]" in promotion
assert "alloc" not in promotion and "MCDColdCoverStart=" not in promotion and "MCDColdCoverConsumed=NO" not in promotion
assert "MCDColdCoverConsider(w,tabs,home)" in m # notification only promotes now
creation=start.split("static void MCDColdPrecompose(",1)[1].split("static Method MCDColdOwnLifecycle(",1)[0]
for x in ("MCDColdInitialVisibleLayoutSeen","(w&&!w.hidden&&!firstWillAppear)","MCDColdExactTabModel(tabs,home)",
          "CACurrentMediaTime()-MCDColdPrelaunchAt>1.20","950*NSEC_PER_MSEC","expected==MCDColdCover",
          "MCDColdCoverConsumed","[host addSubview:cover]"):
    assert x in creation,x
assert "class_copyMethodList(cls,&count)" in start and "method_getNumberOfArguments(found)!=arguments" in start
assert "MCDTabBarController" in start and "MCDHomePageViewController" in start and "MCDUserCenterViewController" in start
assert start.count("method_setImplementation(")==3 and "UIWindow.class" not in start
appearance=start.split("IMP appearHook=",1)[1].split("if(!loadHook",1)[0]
assert appearance.index("MCDColdInitialHomeWillAppear=YES")<appearance.index("MCDColdPrecompose(tabs,home,YES)")<appearance.index("originalAppear(home,appearSel,animated)")
layout=start.split("IMP layoutHook=",1)[1].split("IMP appearHook=",1)[0]
assert "MCDColdInitialVisibleLayoutSeen=YES" in layout and "MCDColdPrecompose" not in layout
assert "originalLayout(tabs,layoutSel)" in layout
assert "elapsed>=0.95" in start and "MCDColdCoverStable>=3" in start
assert "if(!event||self.hidden" in start and "MCDColdCoverDrop(5)" in start
assert "MCDStandaloneNativeGone(MCDColdCoverTabs,MCDColdCoverWindow)" in start
assert "MCDColdCoverWindow&&MCDColdCoverWindow!=w" in start
assert "if(MCDColdCoverWindow&&w!=MCDColdCoverWindow){MCDColdCoverDrop(2);return;}" in start
assert "MCDColdCoverHost" in start
# Reference state machine models the one-shot cover: exact load -> compose
# at initial detached layout or first willAppear -> same cover promotion.
class Cover:
    def __init__(self,opted=True):
        self.opted=opted;self.initial=False;self.visible=False;self.first_home=False
        self.start=None;self.host=None;self.consumed=False;self.creations=0;self.stable=0
    def load(self, t, previsible, exact=True):
        if self.opted and not self.initial and exact and previsible and t<=1.2:self.initial=True
    def create(self,t,exact=True,safe=True,previsible=True,appearance=False):
        if self.opted and self.initial and exact and safe and not self.consumed and self.start is None and not self.visible and t<=1.2 and (previsible or appearance):
            self.start=t;self.host='tabs';self.creations+=1
    def appear(self,t,exact=True,safe=True,previsible=False):
        if self.initial and not self.first_home:
            self.first_home=True;self.create(t,exact,safe,previsible,True)
    def layout(self,visible=True):
        if visible:self.visible=True
    def window(self,t,exact=True,safe=True):
        # Promotion no creation or clock reset; invalid unrelated window
        # never repurposes the cover.
        if self.start is not None and exact and safe and t-self.start<0.95:self.host='window'
    def drop(self):
        if self.start is not None:
            self.start=None;self.host=None;self.consumed=True;self.stable=0
    def tick(self,t,ready=False,safe=True,active=True,attached=True):
        if self.start is None:return
        if t-self.start>=0.95 or not safe:self.drop();return
        if attached:self.window(t,True,True)
        if self.host=='window' and ready and active and t-self.start>=0.12:
            self.stable+=1
            if self.stable>=3:self.drop()
        else:self.stable=0
# cold load despite detached view; same object promotion; release after 3 stable frames.
a=Cover();a.load(.1,True);a.create(.12)
assert a.host=='tabs' and a.creations==1
a.window(.2);assert a.start==.12 and a.host=='window'
for t in (.25,.267,.284):a.tick(t,ready=True)
assert a.consumed and a.host is None
a.window(.3);a.appear(.4);assert a.creations==1
# missed early creation: old late window notification must never create.
a=Cover();a.load(.1,True);a.layout();a.window(.3);a.appear(.4)
assert a.creations==0
# no eligible initial model, disabled, after deadline, unknown/sensitive.
for opt,exact,safe,t in ((False,True,True,.1),(True,False,True,.1),(True,True,False,.1),(True,True,True,1.21)):
    a=Cover(opt);a.load(.01,True);a.create(t,exact,safe);assert a.creations==0
# timeout even when detached / app not active / never ready.
for attached,active in ((False,False),(True,False),(True,True)):
    a=Cover();a.load(.1,True);a.create(.11);a.tick(1.08,False,True,active,attached);assert a.consumed
# touch/cancel, changed scope, unrelated window do not create another cover
a=Cover();a.load(.01,True);a.create(.02);a.window(.03,False);assert a.host=='tabs'
a.drop();a.appear(.10);a.window(.11);assert a.creations==1 and a.host is None
a=Cover();a.load(.01,True);a.create(.02);a.tick(.11,True,False);assert a.consumed
# deterministic fuzz of mixed lifecycle/timeout/cancellation events.
rng=random.Random(64)
for _ in range(20000):
    a=Cover(rng.choice([True,True,False]));t=0
    for _ in range(30):
        t+=rng.random()/10
        e=rng.randrange(7);before=a.creations;start=a.start
        exact=rng.choice([True,True,False]);safe=rng.choice([True,True,False]);visible=rng.choice([True,False])
        if e==0:a.load(t,not visible,exact)
        elif e==1:a.create(t,exact,safe,not visible)
        elif e==2:a.appear(t,exact,safe,not visible)
        elif e==3:a.layout(visible)
        elif e==4:a.window(t,exact,safe)
        elif e==5:a.tick(t,rng.choice([True,False]),safe,rng.choice([True,False]),rng.choice([True,False]))
        else:a.drop()
        assert a.creations<=1
        if e==4:assert a.creations==before and a.start==start
        if a.consumed:assert a.start is None and a.host is None
        if e==5 and start is not None and t-start>=.95:assert a.consumed
print("Cold handoff source guards, directed lifecycle/timeout/user-cancel/one-shot and 20,000 model sequences passed; no UIKit execution.")
