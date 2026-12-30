"""Pure input-ownership model and source guards; no UIKit execution."""
from pathlib import Path
import random

class Lock:
    def __init__(self):
        self.owned=None
        self.attempts=set()
        self.resets={}
    def restore(self,tables):
        if self.owned is not None:
            t=tables[self.owned]
            if t["scroll"] and not t["pan"]:t["pan"]=True
        self.owned=None
    def apply(self,ident,tables,enabled=True,exact=True,labels=True,busy=False):
        t=tables[ident]
        if not enabled or not exact or busy:
            self.restore(tables);return False
        if self.owned is not None and self.owned!=ident:self.restore(tables)
        if not t["scroll"]:
            self.restore(tables);return False
        if self.owned==ident and not t["pan"]:return True
        if not t["pan"]:return False
        if ident not in self.attempts:
            self.attempts.add(ident)
            if abs(t["offset"])>1:
                self.resets[ident]=self.resets.get(ident,0)+1
                t["offset"]=0
        if not labels:self.restore(tables);return False
        t["pan"]=False;self.owned=ident
        return True

def new_pan(offset=0,scroll=True,pan=True):return dict(offset=offset,scroll=scroll,pan=pan)
tables={0:new_pan(30),1:new_pan(45)}
l=Lock()
assert l.apply(0,tables) and tables[0]["offset"]==0 and not tables[0]["pan"]
tables[0]["offset"]=3
assert l.apply(0,tables) and not tables[0]["pan"] and l.resets[0]==1
assert l.apply(1,tables) and tables[0]["pan"] and not tables[1]["pan"]
tables[0]["offset"]=12
assert l.apply(0,tables) and l.resets[0]==1 and not tables[0]["pan"]
assert not l.apply(0,tables,enabled=False) and tables[0]["pan"]
tables[1]=new_pan(20,scroll=False,pan=False)
assert not l.apply(1,tables) and tables[1]["offset"]==20 and not tables[1]["pan"]
r=random.Random(0x4d434435)
for _ in range(20000):
    tables={i:new_pan(r.choice([0,3,30])) for i in range(3)};l=Lock()
    for __ in range(12):
        j=r.randrange(3)
        tables[j]["offset"]=r.choice([0,3,30])
        l.apply(j,tables,enabled=bool(r.randrange(2)),labels=bool(r.randrange(2)),busy=bool(r.randrange(5)==0))
        assert all(n<=1 for n in l.resets.values())
        for i,t in tables.items():
            if i!=l.owned:assert t["pan"]
    l.restore(tables);assert all(t["pan"] for t in tables.values())
s=(Path(__file__).parent/"MCDUILab.m").read_text()
lock=s.rsplit("static void MCDApplyHomeScroll(",1)[1].split("\n}",1)[0]
assert 'MCDReadExactObjectIvar(root,cls,"_tableView"' in lock
assert 'if(MCDHomeScrollOwned==table&&!pan.enabled)' in lock
assert lock.index('if(MCDHomeScrollOwned==table&&!pan.enabled)')<lock.index('mcd_home_scroll_top')
assert lock.index('if(!table.scrollEnabled)')<lock.index('setContentOffset')
assert '[MCDHomeScrollTopAttempts addObject:table]' in lock
assert 'table.scrollEnabled=NO' not in lock and 'pan.enabled=NO' in lock
print("Homepage pan ownership: directed offset/rebind and 20,000 randomized scenarios passed (not UIKit)")
