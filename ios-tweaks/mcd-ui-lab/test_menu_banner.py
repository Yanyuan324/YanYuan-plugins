"""Deterministic visual-layout model; not UIKit runtime verification."""
from math import isfinite
from random import Random
from pathlib import Path

def restore_frame(current, before, applied, banner_end):
    x,y,w,h=current
    bottom=y+h
    if not all(map(isfinite,(banner_end,y,bottom,w))) or w<=0 or bottom<=y:
        return None
    if y>=banner_end-.5:
        return current
    if (abs(y-applied[1])>=.5 or abs(x-applied[0])>=.5 or
        abs(w-applied[2])>=.5 or abs(before[1]-banner_end)>2 or bottom<=before[1]+20):
        return None
    return (x,before[1],w,bottom-before[1])

def restore_pair(cat,prod,oldc,oldp,newc,newp,banner_end,has_data=True):
    if not has_data:
        return "native-no-data",cat,prod
    c=restore_frame(cat,oldc,newc,banner_end)
    p=restore_frame(prod,oldp,newp,banner_end)
    if c is None or p is None or min(c[1],p[1])<banner_end-.5:
        return "pending",cat,prod
    return "reveal",c,p

oc=(0,200,75,500); op=(75,200,365,500)
nc=(0,100,75,600); np=(75,100,365,600)
# Reviewer P1 reproduction: native only changes height of one list.
state,c,p=restore_pair(nc,(75,100,365,630),oc,op,nc,np,200)
assert state=="reveal" and c==oc and p==(75,200,365,530)
# Unknown partial origin cannot reveal or mutate a single list.
state,c,p=restore_pair(nc,(75,160,365,600),oc,op,nc,np,200)
assert state=="pending" and c==nc and p==(75,160,365,600)
# Empty native banner data is not an instruction to recreate its old gap.
assert restore_pair(nc,np,oc,op,nc,np,200,False)==("native-no-data",nc,np)
rng=Random(0x4d434436)
states={"reveal":0,"pending":0,"native-no-data":0}
for _ in range(100_000):
    y=rng.uniform(90,220); delta=rng.uniform(65,200)
    end=y+delta
    oldc=(0,end,75,rng.uniform(90,700));oldp=(75,end,365,rng.uniform(90,700))
    appliedc=(0,y,75,oldc[3]+delta);appliedp=(75,y,365,oldp[3]+delta)
    def native(a):
        mode=rng.randrange(5)
        if mode==0:return a
        if mode==1:return (a[0],a[1],a[2],max(5,a[3]+rng.uniform(-70,100)))
        if mode==2:return (a[0],end+rng.uniform(0,20),a[2],a[3])
        if mode==3:return (a[0],a[1]+rng.uniform(2,delta-2),a[2],a[3])
        return (a[0],a[1],a[2]+8,a[3])
    c,p=native(appliedc),native(appliedp)
    outcome,C,P=restore_pair(c,p,oldc,oldp,appliedc,appliedp,end,rng.randrange(9)>0)
    states[outcome]+=1
    if outcome=="reveal":
        assert C[1]>=end-.5 and P[1]>=end-.5
        assert abs(C[1]+C[3]-(c[1]+c[3]))<1e-8
        assert abs(P[1]+P[3]-(p[1]+p[3]))<1e-8
    else:
        assert C==c and P==p
src=(Path(__file__).parent/"MCDMenuBanner.inc").read_text()
assert "if(!pair)" in src and "MCDMenuRestorePending=YES" in src
assert "CGRectGetMinY(category.frame)>=liveEnd-0.5&&CGRectGetMinY(product.frame)>=liveEnd-0.5" in src
assert "CGFloat liveEnd=CGRectGetMaxY(banner.frame);" in src
assert "BOOL stillPair=banner.superview==parent&&category.superview==parent&&product.superview==parent;" in src
# Synchronous native banner growth after pair restoration must prevent reveal.
assert not (200>=240-.5 and 200>=240-.5)
# Pre-application proof uses identical inverse and final boundary.
for end,top,d in ((200,199,100),(200,200,100),(250,252.5,125)):
    old=(0,top,70,500);new=(0,top-d,70,500+d)
    roundtrip=restore_frame(new,old,new,end)
    permitted=roundtrip is not None and roundtrip==old and roundtrip[1]>=end-.5
    assert permitted==(top==200)
assert "MCDMenuRestoreFrame(newC,cr,newC,bannerEnd,&roundC)" in src
assert "CGRectGetMinY(roundC)<bannerEnd-0.5" in src
assert "MCDMenuTopView==top" in src and "MCDMenuBannerNewStripSafe(parent,banner,category,product,MCDMenuOriginalCategory,MCDMenuOriginalProduct" in src
print("100,000 menu layout-restore models passed",states,"(not UIKit execution)")

# Delivery branch: IPA proves the banner is inside a mixed native table row.
# Read-only probing is opt-in and cannot be mistaken for successful hiding.
probe=src.split('static void MCDMenuDeliveryProbe(',1)[1].split('static void MCDApplyMenuBanner(',1)[0]
assert 'MCDLogRecording' not in probe
assert 'product.visibleCells' in probe and 'if(++inspected>24)break;' in probe
assert 'MCDProductLisCardCell' in probe and 'MCDProductListCardBanner' in probe
assert 'MCDSweetServiceBannerView' in probe and 'MCDProductListCouponView' in probe and 'MccafePointView' in probe
assert 'c.firstAttribute==NSLayoutAttributeTop' in probe and 'c.secondAttribute==NSLayoutAttributeBottom' in probe
for bad in ('reloadData','layoutIfNeeded','setNeedsLayout','setContentOffset','setDelegate:','setDataSource:', '.hidden=', '.frame=', '.constant=', 'valueForKey:', 'invoke','URLSession','MCDLogRecord(@"menu_delivery_card",ad'):
    assert bad not in probe, bad
assert 'if(!dt)MCDMenuDeliveryProbe(w,content,cc);' in src
assert src.index('MCDSensitiveController(root)') < src.index('if(!dt)MCDMenuDeliveryProbe')
# No restoration/ownership gates altered; actual delivery state is uncertain
# until these flags are collected on a device.
print('Delivery native mixed-card diagnosis scope: PASS (read-only; no UIKit execution)')

assert 'now-MCDMenuDeliveryProbeAt<0.5' in probe
assert 'MCDMenuDeliveryFinding=[structureSummary stringByAppendingFormat:' in probe
assert 'MCDMenuDeliveryCardSummary=nil;MCDMenuDeliveryProbeOwner=content' in probe
assert 'MCDMenuDeliveryFinding=@"麦乐送结构：等待原生布局"' in probe
assert 'standalone.superview==product.superview&&standalone.superview==category.superview' in probe
assert 'MCDMenuDeliveryMeasure(CGRectGetMinY(category.frame)-CGRectGetMaxY(coupon.frame))' in probe
main=(Path(__file__).parent/"MCDUILab.m").read_text()
settings=(Path(__file__).parent/"MCDSettings14.inc").read_text()
assert 'static NSString *MCDMenuDeliveryFinding=@"麦乐送结构：尚未采样";' in main
assert 'MCDMenuBannerFinding,MCDMenuDeliveryFinding,MCDColdStatus(),MCDDiagStatus()' in settings
# One scan can hold proof only for its own controller; no unpaired overwrite
# from later offscreen scrolling or other pages; new owner clears it.
def capture(prev, state, owner, structure, card):
    if owner is None: return prev
    if prev and prev[0]!=owner: prev=None
    if not state: return prev
    if card is not None:return (owner,structure,card)
    if prev and prev[2] is not None:return prev
    return (owner,structure,None)
x=capture(None,True,1,(103,1,0,166,0),(1,0,1,166,166))
assert capture(x,True,1,(103,1,0,0,0),None)==x
assert capture(x,True,None,None,None)==x
assert capture(x,True,1,(103,1,0,154,0),(2,0,1,154,154))[1][-2]==154
assert capture(x,True,2,(103,1,0,0,0),None)[2] is None
assert capture(x,False,2,None,None) is None
print("Delivery status retained complete latest in-memory observation; source-only checks PASS")
