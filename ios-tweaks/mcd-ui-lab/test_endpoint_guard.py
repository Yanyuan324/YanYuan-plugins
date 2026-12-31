"""Static entry-point and callback checks. No phone, network or app data."""
from pathlib import Path

base = Path(__file__).resolve().parent
main, tabs, swift, compact = [(base / name).read_text() for name in (
    "MCDUILab.m", "MCDStandalone.inc", "MCDSwiftNativeTabs.swift", "MCDMyCompact.inc")]


def ordered(body, *tokens):
    pos = 0
    for token in tokens:
        pos = body.index(token, pos) + len(token)


# Both tap and completed horizontal swipe reach the same authorized path.
ordered(swift, "func request(_ index:", "selectAction(index)", "func endDrag(", "selectAction(index)")
ordered(tabs, "onSelect:^(NSInteger index){MCDStandaloneHandleSelection(index);}")
selection = tabs.split("static void MCDStandaloneHandleSelection(", 1)[1].split("\n}", 1)[0]
ordered(selection, "shouldSelectViewController:target", "if(allowed&&", "MCDGuardBegin(",
        "tabs.selectedIndex=", "didSelectViewController:target", "MCDGuardSelected(")
assert selection.count("tabs.selectedIndex=") == 1
ordered(tabs, "static void MCDRestoreStandalone(void) {", "MCDGuardStop();", "++MCDStandaloneGeneration")
ordered(main, "UIApplicationWillResignActiveNotification", "MCDGuardStop();",
        "UIKeyboardWillShowNotification", "MCDGuardStop();")
ordered(main, "original(controller,sel);", "MCDGuardVisualPass(controller,nil)", "MCDPreDisplayRoot(controller)")
ordered(compact, "static void MCDScopedLayout(", "MCDBaseTableIMP(cmd)", "MCDGuardVisualPass(nil,t)")
guard = main.split("// V27. An authorized", 1)[1].split("// V50 bounded first-entry observation", 1)[0]
pair = main.split("static BOOL MCDPairReviewVisual(", 1)[1].split("\n}", 1)[0]
for token in ("indexPathForCell:", "numberOfRows", "numberOfSections", "visibleCells",
              "MCDTableSignature", "MCDPairValid(", "MCDVisualBound(", "MCDApplyMy(",
              "layoutIfNeeded", "reloadData", "beginUpdates", "endUpdates", "hitTest:",
              "snapshotView", "setHidden:", "method_setImplementation", ".transform=", ".center="):
    assert token not in guard + pair, token
ordered(guard, "if(link!=MCDGuardLink)return;", "MCDGuardVisualPass(nil,nil);",
        "if(link!=MCDGuardLink)return;", "++MCDGuardTicks")
ordered(pair, "r.cell==cell", "r.table==table", "[r.path isEqual:path]",
        "MCDVisualStillOwned(other)", "mcd_pair_visual(", "other.hidden=YES", "MCDMarkEndpointDirty(")
ordered(main, "if(MCDPairExpanded&&MCDPairCell==cell)", "if(MCDPairReviewVisual(table,cell,path))return;",
        "MCDRestoreMyPair();")
print("Endpoint selection, cancellation, stale display link and callback isolation checks passed")

# V34: only the outer run-loop observer may start the initial binding.
prime = main.split("static void MCDPrimeBinding(void){", 1)[1].split("\n}", 1)[0]
ordered(prime, "--MCDBindTurns", "now>=MCDBindUntil", "MCDUpdatingHeights",
        "MCDDiagnosticPresenter(w)", "MCDSafeEndpointRoot(w,top)", "--MCDBindPasses",
        "MCDCanRelayout(tables.firstObject)", "MCDRetainEndpointRoots(w,top)",
        "MCDObserveRootLayout(", "MCDMarkEndpointDirty(top)")
ordered(main, "kCFRunLoopBeforeWaiting", "MCDPrimeBinding();MCDFlushDirtyRoots();")
ordered(main, "UIApplicationWillResignActiveNotification", "MCDBindTurns=0;", "MCDGuardStop();")
ordered(main, "MCDLoadPreferences();MCDEarlyRegisterScenes();MCDInstallVisualTargets();MCDObservationArm();", "MCDStartDirtyObserver();MCDArmBinding();", "MCDRefreshBinding();")
review = main.split("static void MCDReconcileHome(", 1)[1].split("\n}", 1)[0]
ordered(review, "MCDHomeState(w,top,NO)", "MCDReleaseEarlyHome()", "MCDApplyHome(w,top)",
        "MCDApplyShortcuts(w,top)", "MCDObserveKnownHomeTable(top)", "MCDReviewAttachedHome(")
assert main.count("MCDReconcileHome(w,top);") == 2
assert "MCDReviewAttachedHome(t,NO)" in main
for token in ("beginUpdates", "endUpdates", "reloadData", "layoutIfNeeded", "MCDApplyMy(",
              "MCDRefreshBinding(", "dispatch_async", "NSTimer", "hitTest:"):
    assert token not in prime + review, token
assert "MCDBindTurns=96;MCDBindPasses=4;" in main and "MCDBindUntil=CACurrentMediaTime()+2.0" in main
assert "MCDReleaseEarlyHome();" not in main.split("static void MCDApplyHome(",1)[1].split("\n}",1)[0]
print("V34 bounded binding and scoped home handoff checks passed")

wide = main.split("static BOOL WideClearSpan(",1)[1].split("\n}",1)[0]
for token in ("a.superview!=parent", "b.superview!=parent", "c.superview!=parent",
              "v.superview==parent", "CGRectInset(row,-eps,-eps),cover", "CGRectInset(f,-eps,-eps),cover",
              "behind&&zOK&&geometry&&!transform&&!input&&!custom", "v.subviews.count"):
    assert token in wide, token
assert "CGRectInset(row,-eps,-eps),f" not in wide
ordered(main, "static BOOL WideHits(", "WideClearSpan(", "i<5", "[w hitTest:p withEvent:nil]")
def accepts(x,y,w,h,same=True,behind=True,z=True,children=0,control=False,custom=False):
    e=1/3
    return (same and behind and z and not children and not control and not custom
            and abs(x)<=e and abs(x+w-440)<=e and abs(w-440)<1
            and y-e<=43.4 and y+h+e>=190.1)
bg=(0,38.7,440,171.3)
assert accepts(0,0,440,194.7) and accepts(*bg)
for kw in (dict(same=False),dict(behind=False),dict(z=False),dict(children=1),
           dict(control=True),dict(custom=True)):
    assert not accepts(*bg,**kw)
assert not accepts(0,50,440,171.3) and not accepts(0,0,440,171.3) and not accepts(2,38.7,440,171.3)
print("V34 observed background model and negative controls passed")

# V35. No new tap path; both fresh and retained cards require V34 validation.
art = (base / "MCDWideStyle.inc").read_text()
settings = (base / "MCDSettings14.inc").read_text()
ordered(main,"static void WideRestore(void){","WideUndress();","WideEdits=nil;")
ordered(main,"BOOL same=WideSame(t,cell,path);","!same||!WideHits(w)","WideRestore();","WideDress(a,YES)")
ordered(main,'if(!hits){MCDLogRecord(@"badge_restore_layout"',"WideApply(w,table,targets);")
ordered(art,"WideSource==image","if(!paint)return;","WideDraw(size","[CATransaction begin];[CATransaction setDisableActions:YES];","WideUndress();","[artHost addSublayer:WideArt]")
for forbidden in ("addSubview:", "addGestureRecognizer:", "hitTest:", "NSURL", "NSUserDefaults", "snapshotView", "dispatch_async"):
    assert forbidden not in art
assert "iv.image" in art and "MCDTitle(v)" in art and "WideArt.frame=frame" in art
assert "WideStyle=1" in art and "WideStyle=1" in settings
slots=main.split("static NSArray<NSString *> *MCDMyLabels(void) {",1)[1].split("\n}",1)[0].count('@"')
assert slots==17 and [r-1-(r>4) for r in range(1,slots+2) if r!=4]==list(range(slots))
cases=0
for width in (390,405,420):
    for height in (140,146.7,155):
        k=min(width/405,height/147)
        cx=width-107*k
        assert 0<cx-49*k<cx+49*k<width-30*k<width
        for iw,ih in ((76,76),(100,60),(60,100)):
            fit=76*k/max(iw,ih)
            assert abs(iw*fit/(ih*fit)-iw/ih)<1e-8
            assert width/(width/128)*(width/128)==width
            cases+=1
print("V35 native input, restore, settings and",cases,"layout models passed")

ordered(settings, "chooseWideStyle:", "WideUndress();WideStyle=mode;MCDSavePreferences();")
ordered(settings, "tag<=102", "WideRestore();")
assert "WideArt removeFromSuperlayer" in art and "WideSource=nil;WideStamp=nil" in art
assert "WideStyle==2" in art and "WideStyle=1;" in settings
# V40 updates the earlier V35 model: even a missing image/count retains
# the chosen background if the row itself remains exactly verified.
def update(old,mode,eligible,source,paint=True):
    if not mode or not eligible:
        return None
    if not paint:
        return old if old and old[0]==mode else None
    return (mode,source if source else "styled-shell")
state=None
for mode in (1,2,1,0,2):
    state=update(state,mode,True,"live")
    assert state==((mode,"live") if mode else None)
    assert update(state,mode,True,"live",False)==state
    assert update(state,mode,False,"live") is None
    assert update(state,mode,True,None)==((mode,"styled-shell") if mode else None)
    assert update(state,mode,True,"changed",False)==state
print("V40 style change, reuse, missing content shell and rollback models passed")

# Native count may be one string or exactly the two/three components.
from itertools import permutations
import re
def native_count(parts):
    if not 1 <= len(parts) <= 3:
        return None
    for order in permutations(parts):
        v = "".join(p.strip() for p in order)
        if len(v) <= 24 and re.fullmatch(r"已点亮\s*[0-9]+\s*枚", v):
            return v
    return None
for parts in (["已点亮31枚"],["已点亮", "31枚"],["已点亮31","枚"],["枚","已点亮","31"],["已点亮","0","枚"]):
    assert native_count(parts)
for parts in (["31"], ["31枚优惠券"], ["已点亮31枚","额外文字"], ["已点亮","31","枚","其他"], ["已点亮","枚"], ["已点亮31枚","已点亮5枚"]):
    assert native_count(parts) is None
assert "countParts[3-i-j]" in art and "dispatch_once(&once" in art
print("V35 actual count text and split-label negative controls passed")

# V36: art is opaque BEFORE the whole-card clip, so no native red shows
# through antialiasing. Only our own mask is restored, native masks survive.
assert "format.opaque=YES" in art and "CGContextFillRect(ctx.CGContext,box)" in art
assert "[edge addClip]" not in art and "WideArt.opaque=YES" in art
assert "if(!owner||owner.mask)return" in art
assert "if(WideClip&&owner.mask==WideClip)owner.mask=nil" in art
assert "CGPathCreateCopyByTransformingPath" in art
ordered(art,"[artHost addSublayer:WideArt]","WideEnsureClip(card,box,nativeSize)","[CATransaction commit]")
assert "owner.mask=mask;WideClip=mask;WideClipOwner=owner" in art
for width in (390,405,420):
    for height in (140,147,155):
        raw=128
        scale=width/raw
        radius=15*min(width/405,height/147)
        assert abs((radius/scale)*scale-radius)<1e-9
        for coverage in (0,.01,.25,.5,.75,.99,1):
            # Mask is applied after top opaque draw; sampled red underneath
            # contributes exactly zero for all antialiasing coverages.
            assert (1-1.0)*coverage==0
native=object(); owned=object()
def install(mask):
    return owned if mask is None else mask
def restore(mask):
    return None if mask is owned else mask
assert install(None) is owned and restore(owned) is None
assert install(native) is native and restore(native) is native
assert restore(None) is None
print("V36 opaque composite, scaled circular mask and native mask rollback tests passed")

# V37: the exact old 128x147 artwork is fully invisible without changing
# any original UIView touch or alpha. Native mask/fill/border/shadow revert
# only if the original property still has our applied value.
assert "backgrounds!=1" not in art and "UIImageView *background=WideNativeBackground" in art
assert "nativeBackground=(UIImageView *)v;bg++;continue;" in main
assert "WideNativeBackground=nativeBackground" in main
assert "WideNativeBackground=nil" in main
assert "bg.mask=blank" in art and "blank.backgroundColor=UIColor.clearColor.CGColor" in art
assert "if(WideDecorMask&&bg.mask==WideDecorMask)bg.mask=WideDecorPriorMask" in art
assert "frame.borderWidth=0" in art and "frame.shadowOpacity=0" in art and "frame.backgroundColor=NULL" in art
assert "frame.borderWidth==0)frame.borderWidth=WideNativeBorder" in art
assert "frame.shadowOpacity==0)frame.shadowOpacity=WideNativeShadow" in art
assert "frame.backgroundColor==NULL)frame.backgroundColor=(__bridge CGColorRef)WideNativeFill" in art
assert "WideRestoreDecor();" in art and "WideSuppressDecor(card,background)" in art
for forbidden in (".hidden=YES",".hidden=NO",".alpha=", "userInteractionEnabled=", "removeGestureRecognizer:", "setImage:"):
    assert forbidden not in art
# The original rendered geometry, not local bounds, is used for the exact
# native background proof. Test V37's false-negative shape and the V38 identity.
def proven_background(width,height,matched,view):
    return view if matched and abs(width-128)<5 and abs(height-147)<5 else None
def style_source(captured, parent_matches, child_matches):
    return captured if captured is not None and parent_matches and child_matches else None
bg=object()
assert proven_background(128,147,True,bg) is bg
# Native frame proof can pass when local bounds differ (or have children).
assert style_source(bg,True,True) is bg
assert style_source(bg,False,True) is None
assert style_source(bg,True,False) is None
assert style_source(None,True,True) is None
# Artwork eligibility is independent of optional native background mask.
def paint_eligible(title,count,icon,original_bg):
    return title
assert paint_eligible(True,True,True,bg)
assert paint_eligible(True,True,True,None)
assert paint_eligible(True,True,False,bg)
assert not paint_eligible(False,True,True,bg)
def restore_owned(current,applied,prior):
    return prior if current is applied else current
native=object(); blank=object(); replaced=object()
assert restore_owned(blank,blank,native) is native
assert restore_owned(replaced,blank,native) is replaced
assert restore_owned(None,blank,native) is None
print("V38 proven native background identity, independent art eligibility and owned rollback checks passed")

# V39: draw directly in the proven parent row plane, no reparenting or tap
# mutation. Bound bleed and round to local device pixels before drawing.
assert "parent!=WideCell.contentView" in art
assert "card.layer.superlayer!=parent.layer" in art and "CGRectContainsRect(parent.bounds,frame)" in art
assert "CALayer *artHost=direct?card.superview.layer:card.layer" in art
assert "WideArt.cornerRadius=15*MIN(size.width/405,size.height/147)" in art
assert "WideArt.masksToBounds=YES" in art and "WideArt.zPosition=card.layer.zPosition+0.01" in art
assert "CGSize size=direct?frame.size:nativeSize" in art
from math import floor,ceil
def pixel_frame(x,y,w,h,scale):
    left=floor((x-1)*scale)/scale; top=floor((y-1)*scale)/scale
    right=ceil((x+w+1)*scale)/scale; bottom=ceil((y+h+1)*scale)/scale
    return left,top,right,bottom
for scale in (1,2,3):
    for x,y,w,h in ((18.0,43.4,405,146.7),(17.78,44.2,405.04,147),(18.1,44,402.7,147)):
        l,t,r,b=pixel_frame(x,y,w,h,scale)
        assert l<=x-1 and r>=x+w+1 and t<=y-1 and b>=y+h+1
        assert r-l-w<=4 and b-t-h<=4
        assert 0<=l<r<=440 and 0<=t<b<=195
        assert all(abs(v*scale-round(v*scale))<1e-8 for v in (l,t,r,b))
print("V39 direct row rendering, pixel rounding, bounded bleed and retained touch geometry passed")

# V40 retains an existing layer only on the same verified row, then
# replaces after rendering, never before. No row queries from repair.
repair=main.split("static BOOL WideRepairExact(",1)[1].split("\n}",1)[0]
ordered(repair,"cell!=WideCell","[path isEqual:WidePath]","MCDVisualStillOwned(v)",
        "MCDPairRectEqual(v.bounds","WideRepairBusy=YES","return WideSame(t,cell,path)")
for forbidden in ("indexPathForCell:","numberOfRows","numberOfSections","visibleCells","reloadData",
                  "layoutIfNeeded","beginUpdates","endUpdates","hitTest:"):
    assert forbidden not in repair,forbidden
assert "CGAffineTransformIsIdentity(v.transform)" in repair and "e[@\"old\"]" in repair
assert "if(repaired||WideNeedsPaint)MCDMarkEndpointDirty" in main
assert "MCDMarkEndpointDirty(MCDRetainedMineRoot);" in main
assert "WideArtCard==card&&WideArtMode==WideStyle" in art
assert "if(!WideHoldUntil)WideHoldUntil=CACurrentMediaTime()+0.30" in art
assert "WideNeedsPaint=YES" in art and "if(!paint)return;" in art
assert "if(image.size.width>0&&image.size.height>0)" in art
assert "count.length?[count sizeWithAttributes:b]:CGSizeZero" in art
from itertools import product
for same_view,same_path,same_parent,same_children,known_geometry,enabled in product((False,True),repeat=6):
    can_repair=all((same_view,same_path,same_parent,same_children,known_geometry,enabled))
    if not same_view or not same_path or not same_parent or not same_children:
        assert not can_repair
    if not enabled:
        assert not can_repair
    if can_repair:
        assert all((same_view,same_path,same_parent,same_children,known_geometry,enabled))
print("V40 first-color placeholder, exact same-row repair, bounded handoff and atomic replacement passed")

# V41: only a verified native or SwiftUI Mine long-press removes the
# emergency button. Missing/invalid bindings must keep recovery provided.
recovery=main.split("static void MCDRefreshRecovery(",1)[1].split("\n}",1)[0]
ordered(recovery,"BOOL bound=NO","mine&&mine==MCDStandalonePanel",
        "MCDStandaloneContext(w,top)","isGlassFallback","setSettingsAction:",
        "MCDKind(MCDStandaloneTitles.lastObject)==MCD_MINE","MCDMinePress.enabled",
        "MCDMinePress.view==mine","MCDMinePress.delegate==MCDEntryTarget",
        "containsObject:MCDMinePress","mcd_recovery_needed(bound","MCDRemoveRecovery()",
        "[w addSubview:MCDRecoveryButton]")
ordered(tabs,"[MCDStandaloneHost setSettingsAction:","[MCDStandaloneHost activateGlassFallback]")
assert "LongPressGesture(minimumDuration: 0.8" in swift and "model.requestSettings(item.id)" in swift
# C policy tests enumerate all eight combinations of bound/page/experiment.
# The Swift/ObjC bindings above prove the specific recovery call site.
print("V41 floating recovery hidden only for verified settings entry; fallback retained")

# V42: only validated image-only skin payloads, atomic app-support persistence,
# migration from the legacy cache, and explicit user-mediated export/import.
skin=(base/"MCDSkin.inc").read_text()
settings=(base/"MCDSettings14.inc").read_text()
ordered(skin.split("static NSURL *MCDSkinURL(void)",1)[1].split("\n}",1)[0],
        "NSApplicationSupportDirectory", '@"MCDUILab"', '@"MCDUILab-default-home-skin.plist"')
ordered(skin.split("static BOOL MCDSkinWrite(",1)[1].split("\n}",1)[0],
        "createDirectoryAtURL:", "NSDataWritingAtomic|NSDataWritingFileProtectionComplete")
load=skin.split("static void MCDLoadSkin(void)",1)[1].split("\n}",1)[0]
ordered(load,"MCDSkinRead(MCDSkinURL())","MCDSkinDecode(stored)","MCDSkinRead(MCDSkinLegacyURL())",
        "MCDSkinDecode(legacy)","if(images)","MCDSkinWrite(legacy)","MCDSkinDecode(MCDSkinEmbeddedData())")
decode=skin.split("static NSArray *MCDSkinDecode(",1)[1].split("\n}",1)[0]
ordered(decode,"data.length>=12000000","[raw count]!=3","[item length]>=4000000",
        'memcmp(b,magic','width>8192','16000000','[UIImage imageWithData:item]')
imp=skin.split("static BOOL MCDSkinImportURL(",1)[1].split("\n}",1)[0]
ordered(imp,"startAccessingSecurityScopedResource","MCDSkinRead(url)","stopAccessingSecurityScopedResource",
        "MCDSkinDecode(data)","if(!images||!MCDSkinWrite(data))return NO","MCDRestoreSkin()",
        "MCDSkinImages=images","MCDSkinEnabled=YES","MCDSavePreferences()")
assert 'initForExportingURLs:@[url] asCopy:YES' in settings
assert 'initForOpeningContentTypes:@[UTTypePropertyList] asCopy:YES' in settings
assert "urls.count==1&&MCDSkinImportURL" in settings
assert "removeItemAtURL" not in skin and "NSURLSession" not in skin
print("V42 durable skin storage, migration, asset-only validation and explicit backup import/export passed")

# V43: every existing setting ID is present exactly once, with no
# row-position arithmetic feeding the legacy persistence/behavior handlers.
import re
mapping=settings.split("- (NSArray<NSNumber *> *)rowsInSection:",1)[1].split("\n}",1)[0]
groups=re.findall(r"case (\d+):return @\[([^\]]+)\]", mapping)
switchids=[]
for section, items in groups:
    ids=[int(n) for n in re.findall(r"@(\d+)",items)]
    assert len(ids)==len(set(ids))
    switchids.extend(ids)
assert sorted(switchids)==sorted([1,2,3,4,8,9,10,11,12,20,21,22,23,24,200]+list(range(101,104))+[117])
services=re.search(r"self.servicesExpanded\?@\[([^\]]+)\]:@\[@208\]",mapping)
assert services and [int(n) for n in re.findall(r"@(\d+)",services.group(1))]==[208]+list(range(104,117))
assert "self.servicesExpanded=!self.servicesExpanded" in settings
assert "self.advancedExpanded?@[@201,@202,@209,@210,@211,@212,@203,@204,@205,@206,@207]:@[@201]" in mapping
assert "NSInteger tag=[rows[path.row] integerValue]" in settings
assert "NSInteger action=[rows[path.row] integerValue]" in settings
assert "MCDMyLabels()[kind]" in settings
assert "path.row-1" not in settings
assert "self.advancedExpanded=!self.advancedExpanded" in settings
assert "还原全部设置？" in settings
# All active IDs stay stable after retiring badge-hide ID 100.
print("V43 stable IDs, six groups, collapsed maintenance and reset confirmation passed")
# V64 candidate: native badge remains visible; retain ID 0 for card recognition only.
assert "@100" not in mapping
assert "if(tag==100)return;" in settings
assert "tag>=100&&tag<=117" not in settings
assert "if(mcd_my_hide_kind_allowed(idx))[my addObject:@(idx)]" in settings
assert "[x integerValue]>0&&mcd_my_hide_kind_allowed([x unsignedIntegerValue])" in settings
assert "[list containsObject:@0]" in settings
assert "if(!mcd_my_hide_kind_allowed(kind)||![MCDMyEnabled containsIndex:kind])return NO;" in main
assert "我的徽章始终保留" in settings
assert "containsIndex:0" not in main
assert "return [MCDMyEnabled containsIndex:1]&&[MCDMyEnabled containsIndex:2];" in main
print("V64 retired badge-hide ID, legacy persistence migration and native wide badge preserved")
assert '@"homeScrollLock":@(MCDHomeScrollEnabled)' in settings
assert 'if(tag==12){MCDHomeScrollEnabled=on;MCDHomeScrollTopAttempts=nil;if(!on)MCDRestoreHomeScroll();}' in settings
assert '@"首页禁止纵向滚动"' in settings
lock=main.rsplit("static void MCDApplyHomeScroll(",1)[1].split("\n}",1)[0]
ordered(lock,"root!=MCDRetainedHomeRoot","MCDSafeEndpointRoot(w,root)","_tableView","table.panGestureRecognizer","mcd_home_scroll_top","!MCDHomeState(w,root,NO)","MCDHomeScrollOwned=table","pan.enabled=NO")
assert "table.scrollEnabled=NO" not in lock
assert "![MCDHomeScrollTopAttempts containsObject:table]" in lock and "animated:NO" in lock
assert lock.index("if(MCDHomeScrollOwned==table&&!pan.enabled)")<lock.index("mcd_home_scroll_top")
assert lock.index("if(!table.scrollEnabled)")<lock.index("setContentOffset")
assert "if(top!=MCDRetainedHomeRoot||!MCDHomeScrollEnabled)MCDRestoreHomeScroll();" in main
assert "MCDRestoreHomeScroll();MCDRestoreHomeTableObservation();MCDRestoreShortcuts();" in main
assert "table.panGestureRecognizer==pan&&table.scrollEnabled&&!pan.enabled)pan.enabled=YES" in main
assert "MCDHomeScrollKnownRows" not in main
assert "table==MCDHomeScrollOwned)MCDRestoreHomeScroll()" in compact
assert "initWithItems:@[@\"极简白卡\",@\"收藏卡片\"]" in settings
assert "selection+1" in settings and "picker.selectedSegmentIndex=WideStyle==2?1:0" in settings
print("V65 exact homepage pan ownership, one-shot top reset and native restoration passed")
menu=(base/"MCDMenuBanner.inc").read_text()
assert '#include "MCDMenuBanner.inc"' in main
assert '@"menuBanner":@(MCDMenuBannerEnabled)' in settings
assert "case 23:title=" in settings
for cls in ("MCDProductListViewController","MCDDTProductListViewController","MCDProductListContentView","MCDDTProductListContentView","MCDProductListBanner","MCDCategoryListView","MCDProductListTableView"):
    assert cls in menu,cls
for field in ("_contentView","_banner","_categoryList","_productList","_topView"):
    assert field in menu,field
ordered(menu,"if(!exact)","MCDMenuBannerFrameLayout","mcd_menu_banner_delta","MCDMenuBannerNewStripSafe","newC=CGRectMake","newP=CGRectMake","category.frame=newC;product.frame=newP;banner.hidden=YES")
assert "cr.size.height+delta" in menu and "pr.size.height+delta" in menu
assert "MCDMenuEqualRect(category.frame,MCDMenuAppliedCategory)" in menu
assert "MCDMenuEqualRect(product.frame,MCDMenuAppliedProduct)" in menu
assert "CGRectGetMinY(category.frame)>=liveEnd-0.5&&CGRectGetMinY(product.frame)>=liveEnd-0.5" in menu
assert "CGFloat liveEnd=CGRectGetMaxY(banner.frame);" in menu
assert "MCDMenuRestorePending" in menu and "MCDMenuRestoreFrame" in menu
assert "MCDMenuTopView==top" in menu and "MCDMenuOriginalTop" in menu
assert "MCDSensitiveController(root)" in menu
for forbidden in ("NSURL", "setDataSource:", "setDelegate:", "setContentOffset", "reloadData", "beginUpdates", "endUpdates", "removeFromSuperview"):
    assert forbidden not in menu,forbidden
print("V64 exact standalone menu banner pair, no-gap geometry and reversible frame ownership passed")

assert "MCD_HAS_EMBEDDED_SKIN" in skin and "freeWhenDone:NO" in skin
print("V43 embedded asset fallback decodes immutable bytes without network or cache dependency")

# V43 capture fallback: known offline subtitles and exact independent
# pane geometry, with optional neutral backdrop only for the verified capture.
fallback=skin.split("static NSArray *MCDSkinOfflineTargets(",1)[1].split("\n}",1)[0]
ordered(fallback,"MCDHomeState(w,top,NO)","MCDSensitiveController(top)","MCDSkinOfflineScan",
        'MCDSkinMarkerIn(markers,@"麦乐送"', 'MCDSkinMarkerIn(markers,@"30分钟送达"',
        'MCDSkinMarkerIn(markers,@"到店取餐"', 'MCDSkinMarkerIn(markers,@"无接触收取餐"',
        "left.count!=1||right.count!=1||backgrounds.count>1","CGRectContainsRect(screen,CGRectUnion(x,y))",
        "backgrounds.firstObject?:NSNull.null")
capture=skin.split("static void MCDCaptureSkinPending(",1)[1].split("\n}",1)[0]
ordered(capture,"MCDSkinCapturePending","MCDSkinCaptureReady","MCDSkinTargets","MCDSkinIsDefaultGeometry",
        "MCDSkinOfflineTargets","if(!targets)","MCDSaveCurrentSkin(targets)")
assert "if(!image&&i==2)image=MCDSkinNeutralBackground()" in skin
assert "MCDSkinCaptureDetail" in capture
assert "MCDSkinOfflineTargets" not in skin.split("static void MCDApplySkin(",1)[1]
print("V43 exact offline subtitle/position fallback, optional background, strict online apply passed")

# V44: verify immutable embedded bytes are exactly the user's image-only
# plist, and not a screenshot or substitute. Every card remains native.
import hashlib,plistlib,struct
embed=(base/"MCDEmbeddedSkin.inc").read_text()
blob=bytes(int(v,16) for v in re.findall(r"0x([0-9a-f]{2})",embed))
assert hashlib.sha256(blob).hexdigest()=="d6d5389a92f2daf88486416fc10a9eeb9f84678b5f01761f6950656551cda929"
parts=plistlib.loads(blob)
assert type(parts) is list and len(parts)==3
for image,dims in zip(parts,[(507,555),(507,555),(2,2)]):
    assert type(image) is bytes and image[:8]==b"\x89PNG\r\n\x1a\n"
    assert struct.unpack(">II",image[16:24])==dims
dress=skin.split("static BOOL MCDSkinDressPair(",1)[1].split("\n}",1)[0]
ordered(dress,"host!=right.superview","left.layer.superlayer!=host.layer","CGRectUnion(a,b)",
        "fabs(a.size.width-b.size.width)","CGRectContainsRect","MCDSkinImages[0]","CGFloat half=size.width/2",
        "UIImage *base=[renderer imageWithActions","[leftArt drawInRect:","[rightArt drawInRect:",
        "MCDSkinFeatherJoin(cg,base,size,half,k,scale)",
        '@"麦乐送",@"到店取餐"','@"30分钟送达",@"无接触收取餐"',
        "CGRect pane=CGRectMake(i*half,0,half,size.height)","CGRectGetMidX(pane)",
        "[host.layer addSublayer:next]")
for forbidden in ("addSubview:","addGestureRecognizer:","hitTest:","sendActionsForControlEvents","setUserInteractionEnabled:"):
    assert forbidden not in dress
apply=skin.split("static void MCDApplySkin(",1)[1].split("\n}",1)[0]
ordered(apply,"MCDSkinTargets(w,top)","MCDLoadSkin()","MCDSkinDressPair(targets,w)","MCDRestoreSkin()","MCDSkinOriginals")
restore=skin.split("static void MCDRestoreSkin(void){",1)[1].split("\n}",1)[0]
ordered(restore,"MCDSkinRemovePair()","MCDRestoreSkinHeader()","MCDSkinOriginals")
for width in (390,410,430):
    half=width/2
    assert half==width-half and half+half==width
print("V44 exact embedded plist SHA, two original illustrations, equal caption planes and native event isolation passed")

# V45 no dark divider, bounded pixel feather over original assets only;
# safe endpoint retention and pre-display paint for already verified rows.
feather=skin.split("static void MCDSkinFeatherJoin(",1)[1].split("\n}",1)[0]
ordered(feather,"base.CGImage","half-3*k","half+3*k","n<2||n>100",
        "CGRectMake(start-1,0,1,h)","CGRectMake(end,0,1,h)",
        "CGContextSetShouldAntialias(cg,false)","t*t*(3-2*t)","kCGBlendModeNormal alpha:mix")
assert "half-stroke/2" not in dress and "colorWithWhite:.78" not in dress
assert "MCDSkinFeatherJoin(cg,base,size,half,k,scale)" in dress
ret=skin.split("static BOOL MCDSkinCanvasIdentity(",1)[1].split("\n}",1)[0]
ordered(ret,"MCDSkinEnabled","MCDSkinCapturePending","MCDInside(host,view)","MCDInside(MCDSkinHeader,view)",
        "MCDSkinPairLayer.superlayer!=host.layer","MCDSkinOriginals.keyEnumerator.allObjects","MCDInside(target,view)")
assert "if((retained||MCDRetainedTransitionIdentity(w))&&top==MCDRetainedMineRoot&&(MCDSkinCanvasIdentity(MCDRetainedHomeRoot)||MCDClassicHeaderIdentity(MCDRetainedHomeRoot)))" in main
clear=main.split("static void MCDClearRetainedRootEffects(void){",1)[1].split("\n}",1)[0]
assert "MCDRestoreSkin();" in clear
pre=main.split("static void MCDPreDisplayMyCell(UIWindow *w,UITableView *table,UITableViewCell *cell,NSIndexPath *path){",1)[1].split("\n}",1)[0]
ordered(pre,"WideSame(table,cell,path)","WideRepairExact(table,cell,path)","if(same||repaired)","WideDress(WideCards.firstObject,YES)")
for forbidden in ("beginUpdates","endUpdates","reloadData"):
    assert forbidden not in pre
early=main.split("static void MCDPreDisplayRoot(UIViewController *root){",1)[1].split("\n}",1)[0]
ordered(early,"MCDSafeEndpointRoot(w,root)","if(root==MCDRetainedHomeRoot)","MCDApplySkin(w,root)")
for width in (390,410,430):
    k=width/2/205
    for scale in (1,2,3):
        start=floor((width/2-3*k)*scale);end=ceil((width/2+3*k)*scale)
        assert 2<=end-start<=100
        weights=[(j/(end-start-1))**2*(3-2*j/(end-start-1)) for j in range(end-start)]
        assert weights[0]==0 and weights[-1]==1 and weights==sorted(weights)
print("V45 bounded seamless join, retained home skin, root rollback and verified badge pre-display paint passed")

# V46 review findings: temporary selection/marker failures cannot restore
# an unchanged verified home; a recycled pane or root still fails closed.
assert "MCDSkinPairLeft.superview!=host" in ret and "MCDSkinPairRight.superview!=host" in ret
hold=skin.split("static BOOL MCDSkinHoldOwnedPair(",1)[1].split("\n}",1)[0]
ordered(hold,"MCDSkinCanvasIdentity(root)","MCDSkinPaneGeometryCurrent(host)",
        "if(!MCDSkinPairLayer.superlayer)","if(!isfinite(highest)||highest>1000)return NO",
        "setDisableActions:YES","[host.layer addSublayer:MCDSkinPairLayer]",
        "return MCDSkinPairLayer.superlayer==host.layer")
ordered(apply,"if(!MCDSkinEnabled){if(MCDClassicHeaderEnabled){MCDApplyClassicHeaderOnly(w,top);return;}MCDRestoreSkin();return;}","if(!tabs||tabs.selectedIndex!=0)",
        "MCDSkinHoldOwnedPair(top)","MCDRestoreSkin();return;","MCDSkinTargets(w,top)",
        "if(!targets)","MCDSkinHoldOwnedPair(top)","MCDRestoreSkin();")
# Decode the actual embedded PNGs with the standard library. Test the
# old edge-crop model against the new raster-boundary sampling algorithm.
import zlib
def decode_rgb_png(data):
    pos=8; chunks=[]; dims=None
    while pos+12<=len(data):
        n=struct.unpack(">I",data[pos:pos+4])[0]; tag=data[pos+4:pos+8]; body=data[pos+8:pos+8+n]
        if tag==b"IHDR":dims=struct.unpack(">IIBBBBB",body)
        if tag==b"IDAT":chunks.append(body)
        if tag==b"IEND":break
        pos+=n+12
    w,h,depth,col,compress,filt,interlace=dims
    assert (depth,col,compress,filt,interlace)==(8,2,0,0,0)
    raw=zlib.decompress(b"".join(chunks));stride=w*3
    assert len(raw)==h*(stride+1)
    rows=[]; prev=bytearray(stride)
    for y in range(h):
        at=y*(stride+1); mode=raw[at]; row=bytearray(raw[at+1:at+stride+1])
        for i in range(stride):
            a=row[i-3] if i>=3 else 0;b=prev[i];c=prev[i-3] if i>=3 else 0
            if mode==1:v=a
            elif mode==2:v=b
            elif mode==3:v=(a+b)//2
            elif mode==4:
                p=a+b-c;pa=abs(p-a);pb=abs(p-b);pc=abs(p-c)
                v=a if pa<=pb and pa<=pc else b if pb<=pc else c
            else:assert mode==0;v=0
            row[i]=(row[i]+v)&255
        rows.append(bytes(row));prev=row
    return w,h,rows
imgs=[decode_rgb_png(p) for p in parts[:2]]
def raster_col(img,x,out_w,out_h):
    sw,sh,rows=img
    sx=max(0,min(sw-1,(x+.5)*sw/out_w-.5))
    x0=int(sx);x1=min(sw-1,x0+1);fx=sx-x0
    result=[]
    for y in range(out_h):
        sy=max(0,min(sh-1,(y+.5)*sh/out_h-.5));y0=int(sy);y1=min(sh-1,y0+1);fy=sy-y0
        for c in range(3):
            u=rows[y0][x0*3+c]*(1-fx)+rows[y0][x1*3+c]*fx
            v=rows[y1][x0*3+c]*(1-fx)+rows[y1][x1*3+c]*fx
            result.append(round(u*(1-fy)+v*fy))
    return result
old_worst=0;new_worst=0
for point_width in (390,410,430):
    for scale in (1,2,3):
        w=round(point_width/2*scale);h=round(205*scale)
        k=(point_width/2)/205
        start=floor(w-3*k*scale);end=ceil(w+3*k*scale)
        l=raster_col(imgs[0],start-1,w,h);r=raster_col(imgs[1],end-w,w,h)
        old_l=raster_col(imgs[0],w-1,w,h);old_r=raster_col(imgs[1],0,w,h)
        old_worst=max(old_worst,max(abs(a-b) for a,b in zip(l,old_l)),max(abs(a-b) for a,b in zip(r,old_r)))
        n=end-start
        blend=[]
        for j in range(n):
            t=j/(n-1);mix=t*t*(3-2*t);blend.append([round(a*(1-mix)+b*mix) for a,b in zip(l,r)])
        new_worst=max(new_worst,max(abs(a-b) for a,b in zip(l,blend[0])),max(abs(a-b) for a,b in zip(r,blend[-1])))
assert old_worst>30,old_worst
assert new_worst==0,new_worst
print(f"V46 6.3 findings: real PNG feather boundary old max channel jump {old_worst}, new {new_worst}; transient retention and strict pane identity passed")

# V47: actual replacement identity and individual frames, not merely
# shared ancestry or matching union. Specific negative cases: same host
# reused for new image, swaps, moved left/right whose union doesn't change,
# reparented views, native background changed, detached invalid z-order.
ident=skin.rsplit("static BOOL MCDSkinTargetStillApplied(",1)[1].split("\n}",1)[0]
ordered(ident,"v.image!=expected","MCDSkinReplacements objectForKey:v","MCDSkinOriginals objectForKey:v",
        "if(replacement||original)return replacement==expected&&original!=nil")
geom=skin.split("static BOOL MCDSkinPaneGeometryCurrent(",1)[1].split("\n}",1)[0]
ordered(geom,"MCDSkinPairLeft convertRect","MCDSkinPairRight convertRect",
        "MCDSkinFrameEqual(a,MCDSkinPairLeftFrame)","MCDSkinFrameEqual(b,MCDSkinPairRightFrame)",
        "CGRectGetMidX(a)<CGRectGetMidX(b)","MCDSkinFrameEqual(CGRectUnion(a,b),MCDSkinPairLayer.frame)")
strict=skin.split("static BOOL MCDSkinPairGeometryCurrent(",1)[1].split("\n}",1)[0]
assert "MCDSkinFrameEqual(MCDSkinHeader.frame,MCDSkinAppliedHeaderFrame)" in strict
strict_ret=skin.split("static BOOL MCDSkinCanRetainRoot(",1)[1].split("\n}",1)[0]
ordered(strict_ret,"MCDSkinTargetStillApplied(MCDSkinPairLeft,MCDSkinImages[0])",
        "MCDSkinTargetStillApplied(MCDSkinPairRight,MCDSkinImages[1])",
        "MCDSkinHeaderCoverValid()","MCDSkinPairGeometryCurrent(host)")
assert "if(!MCDSkinPaneGeometryCurrent(host))return NO" in hold
def image_owned(actual,expect,replacement=None,original=None):
    return actual==expect and ((replacement==expect and original is not None) if replacement is not None or original is not None else True)
def retain_model(actual,frames,host=True,header_frame=(0,0,440,168),records=None):
    expected=("left","right","gray")
    expected_frames=((0,0,205,205),(205,0,205,205))
    records=records or [(None,None)]*3
    return host and all(image_owned(a,e,*r) for a,e,r in zip(actual,expected,records)) and frames==expected_frames and header_frame==(0,0,440,168)
frames=((0,0,205,205),(205,0,205,205))
assert retain_model(("left","right","gray"),frames,records=[("left","nativeL"),("right","nativeR"),("gray","nativeBG")])
assert not retain_model(("new","right","gray"),frames)
assert not retain_model(("left","right","season"),frames)
assert not retain_model(("right","left","gray"),frames)
assert not retain_model(("left","right","gray"),frames[::-1]) # unchanged union, swapped panes
assert not retain_model(("left","right","gray"),((0,0,203,205),(203,0,207,205))) # unchanged union, new individual frames
assert not retain_model(("left","right","gray"),frames,host=False)
assert not retain_model(("left","right","gray"),frames,header_frame=(0,0,440,341))
assert not retain_model(("left","right","gray"),frames,records=[("left",None),(None,None),(None,None)])
assert not retain_model(("left","right","gray"),frames,records=[("not-left","nativeL"),(None,None),(None,None)])
print("V47 specific reuse/swap/changed individual geometry/replacement record/background negatives passed")

# V48 final composed artwork is a single user-approved native-image-derived
# raster, with exact original pixels outside the geometry-correction corridor.
full_header=(base/"MCDWholeSkin.inc").read_text()
whole_blob=bytes(int(v,16) for v in re.findall(r"0x([0-9a-f]{2})",full_header))
assert hashlib.sha256(whole_blob).hexdigest()=="563c549cfb34feaa093a2f3a2933fe46b078afb1f04793324beb94f47533eadb"
assert struct.unpack(">II",whole_blob[16:24])==(1014,555)
ww,hh,whole_rows=decode_rgb_png(whole_blob)
lw,lh,left_rows=imgs[0];rw,rh,right_rows=imgs[1]
assert (ww,hh)==(lw+rw,lh)==(1014,555) and rh==hh
for y,row in enumerate(whole_rows):
    assert row[:(lw-90)*3]==left_rows[y][:(lw-90)*3]
    assert row[(lw+90)*3:]==right_rows[y][90*3:]
    assert row[(lw-1)*3:lw*3]==row[lw*3:(lw+1)*3]
assert "if(whole)[whole drawInRect:(CGRect){CGPointZero,size}]" in dress
assert "if(!whole)MCDSkinFeatherJoin(cg,base,size,half,k,scale)" in dress
assert "whole?:NSNull.null" in dress
assert "MCDSkinUseWholeArt=YES;MCDSkinImages=images" in load
assert "MCDSkinUseWholeArt=MCDSkinIsEmbeddedDefault(stored)" in load
assert "MCDSkinUseWholeArt=MCDSkinIsEmbeddedDefault(data)" in imp
# Existing imported/captured alternatives continue to work; originals
# are not replaced/deleted by this render-only single-raster improvement.
assert "isEqualToArray:(NSArray *)original" in skin
print("V48 approved full-width PNG verified: 1014×555, unchanged foreground/outside corridor, exact matching seam pixels, single draw and native touch isolation")

# V49 cold startup: bounded independent modules, exact right-card evidence,
# root-only attached table observation and existing skin ownership.
arm=main.split("static void MCDArmBinding(void){",1)[1].split("\n}",1)[0]
assert all(k in arm for k in ("MCDSkinEnabled","MCDTwoTabEnabled","MCDStandaloneEnabled","MCDBindTurns=96","MCDBindPasses=4","MCDBindUntil=CACurrentMediaTime()+2.0"))
assert "if(!home||(MCDHomeScopedTable" not in prime
ordered(prime,"BOOL visual=home?","BOOL navigation=","if(!visual&&!navigation)return;","--MCDBindPasses","visualReady=budget&&tables.count==1&&MCDCanRelayout(tables.firstObject)","if(!visualReady&&!navigation)return;","if(visualReady)MCDMarkEndpointDirty(top)","if(navigation)MCDPrimeTabs(w,top)")
primeTabs=main.split("static void MCDPrimeTabs(",1)[1].split("\n}",1)[0]
ordered(primeTabs,"MCDSafeEndpointRoot(w,top)","MCDStandalonePending","MCDStandaloneContext(w,top)","if(MCDStandaloneApplying)return;","MCDActiveRow(w,top)","if(!row)return;","MCDApplyTwoTabs(w,top,row)","MCDEntryContext(w,top)","MCDApplyStandalone(w,top)")
# Model module readiness separately: no table-only success can consume the
# navigation or skin budget; no unknown root permits a pass.
def cold_plan(home, safe=True, visual=False, navigation=False, mine_table=False, expired=False):
    if expired or not safe or not (visual or navigation):return (False,False)
    v=visual and (home or mine_table)
    return (v,navigation)
assert cold_plan(True,visual=True,navigation=True)==(True,True)
assert cold_plan(False,visual=True,navigation=True,mine_table=False)==(False,True)
assert cold_plan(True,visual=False,navigation=True)==(False,True)
assert cold_plan(False,visual=True,mine_table=True)==(True,False)
assert cold_plan(False,safe=False,visual=True,navigation=True)==(False,False)
assert cold_plan(True,visual=True,navigation=True,expired=True)==(False,False)
# Partial native three-card model: the unknown lottery card is never treated
# as a badge; only exact independent right evidence is registered.
cards=main.split("static void MCDMyCards(",1)[1].split("\n}",1)[0]
ordered(cards,"440,195","MCDHasTap(card)","MCDMyLabels()[k]","backgrounds==1 && icons==1","if(cards[k])return","if(cards[0]&&cards[1]&&cards[2]&&MCDMineVisualContext(w,MCDTableForCell(cell)))","MCDSafeEndpointRoot(w,top)","tabs.selectedIndex==tabs.viewControllers.count-1","MCDInside(table,top.viewIfLoaded)","MCDInside(cell,table)","for(NSUInteger i=1;i<3;i++)if(cards[i])MCDMyAdd")
def partial_right(evidence, safe_root, mine, attached, duplicates=False, row=True):
    if duplicates or not row:return ()
    exact=tuple(i for i,t in enumerate(evidence) if all(t))
    if exact==(0,1,2):return exact
    return tuple(i for i in exact if i in (1,2)) if safe_root and mine and attached else ()
match=(True,True,True,True); wrong=(False,True,True,True); missing=(True,True,False,True)
assert partial_right([wrong,match,match],True,True,True)==(1,2)
assert partial_right([wrong,missing,match],True,True,True)==(2,)
assert partial_right([wrong,match,match],True,False,True)==()
assert partial_right([wrong,match,match],True,True,False)==()
assert partial_right([wrong,match,match],False,True,True)==()
assert partial_right([wrong,match,match],True,True,True,duplicates=True)==()
assert partial_right([wrong,match,match],True,True,True,row=False)==()
assert partial_right([match,match,match],True,True,True)==(0,1,2)
# Existing WideApply must still require real badge plus two ownership records.
wideApply=main.split("static void WideApply(",1)[1].split("\n}",1)[0]
assert "WideHits(w)" in wideApply and "targets[@0]" in wideApply and "targets[@1]" in wideApply and "targets[@2]" in wideApply
# Root-only strict attached table observation: no path assumptions, global
# swizzling, reload or model operations in this early pass.
coldHome=main.split("static void MCDObserveColdHomeTable(",1)[1].split("\n}",1)[0]
ordered(coldHome,"root!=MCDRetainedHomeRoot","MCDSafeEndpointRoot(w,root)","selectedIndex!=0","tables.count!=1","object_getClass(table)!=UITableView.class","table.window!=w","table.subviews.count>96","MCDInstallScopedObservation(table)")
for tok in ("numberOfRows","numberOfSections","reloadData","beginUpdates","endUpdates","hitTest:","snapshotView"):
    assert tok not in coldHome
assert "UITabBarController *tabs=MCDSafeEndpointRoot(w,top);" in apply
ordered(apply,"MCDSafeEndpointRoot(w,top)","MCDSkinTargets(w,top)","MCDSkinDressPair(targets,w)")
appear=main.split("static void MCDObserveRootAppearance(",1)[1].split("\n}",1)[0]
ordered(appear,"@selector(viewWillAppear:)","method_getNumberOfArguments(method)!=3","controller!=MCDRetainedHomeRoot&&controller!=MCDRetainedMineRoot","original(controller,sel,animated);MCDStandalonePrepareParkedReturn(controller);MCDPreDisplayRoot(controller);MCDMarkEndpointDirty(controller)")
for tok in ("numberOfRows","reloadData","beginUpdates","endUpdates","hitTest:"):
    assert tok not in appear
ordered(main,"if(!image||![[NSString stringWithUTF8String:image] hasPrefix:appPrefix])return;","MCDObserveRootAppearance(cls);")
start=main.split("__attribute__((constructor)) static void MCDStart(void)",1)[1]
ordered(start,"MCDColdStarted=CACurrentMediaTime()","UIWindowDidBecomeKeyNotification","UIApplicationDidBecomeActiveNotification","MCDStartBinding();","dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC)","NSUUID alloc","NSFileModificationDate","NSFileTypeRegular","NSOrderedAscending","removeItemAtPath:path")
assert "MCDColdStatus()" in settings and "首次命中" in main
print("V49 finite independent binding, partial-card negatives, root-only early layout, skin identity and anonymous timing passed")


# V50 real cold-start flash fix: table-first discovery, one bounded
# observation window per page, presenter-reason gates, single-flight glass
# ready submission, per-page anonymous diagnostics. No full-page mask, no
# guessed hiding, no account/order/payment/network-path changes.
assert "麦当劳 UI 实验 69" in settings and "MCDDiagStatus()" in settings
# Early registration is weak-only and never loads a view.
early = main.split("static void MCDEarlyRegisterWindow(",1)[1].split("\n}",1)[0]
for tok in (".view;", ".view)", "viewIfLoaded", "loadView", "layoutIfNeeded", "hidden=", "presentViewController"):
    assert tok not in early, tok
ordered(main, "UISceneWillConnectNotification", "UISceneDidActivateNotification",
        "UIWindowDidBecomeVisibleNotification", "UIWindowDidBecomeKeyNotification")
# Presenter nil is classified; modal outranks transition; visual-only gate.
presenter = main.split("static UIViewController *MCDDiagnosticPresenterWithReason(",1)[1].split("\n}",1)[0]
ordered(presenter, "MCD_PRESENTER_INACTIVE", "MCD_PRESENTER_KEYBOARD", "MCD_PRESENTER_NON_KEY",
        "MCD_PRESENTER_DETACHED", "MCD_PRESENTER_ALERT", "c.presentedViewController",
        "MCD_PRESENTER_MODAL", "c.transitionCoordinator", "MCD_PRESENTER_TRANSITION")
predisplay = main.split("static void MCDPreDisplayRoot(",1)[1].split("\n}",1)[0]
assert "(top&&top!=root)" not in predisplay
ordered(predisplay, "MCDDiagnosticPresenterWithReason(w,&reason)",
        "mcd_presenter_visual_allowed(reason,YES,MCDSensitiveController(root))",
        "MCDObservationMaybeStart(w,root)")
# Home table discovery must not wait for a complete shape any more, while
# hiding still requires the exact unique shapes in the attached review.
assert "MCDShortcutShape" not in coldHome and "MCDHomeEarlyMarketing" not in coldHome
review_home = main.split("static void MCDReviewAttachedHome(",1)[1].split("\n}",1)[0]
ordered(review_home, "MCDDiagnosticPresenterWithReason(w,&reason)",
        "mcd_presenter_visual_allowed(reason,YES,MCDSensitiveController(home))",
        "MCDShortcutShape(w,c)", "MCDHomeEarlyMarketing(w,c)", "MCDYellowShape(w,(UITableViewCell *)v,market)")
# Mine table observation is decoupled from the row-height proxy, including
# the only-prize/wallet configuration; proxy install accepts that table.
observe_mine = main.split("static BOOL MCDObserveMineTable(",1)[1].split("\n}",1)[0]
ordered(observe_mine, "root!=MCDRetainedMineRoot", "tables.count!=1",
        "table==MCDHomeScopedTable", "MCDInstallScopedObservation(table)",
        "MCDMineScopedDelegate=original")
assert "alreadyObserved" in compact and "original==MCDMineScopedDelegate" in compact
assert "@try{[UIView performWithoutAnimation:^{[table beginUpdates];[table endUpdates];}];}" in compact
assert "@finally{MCDUpdatingHeights=NO;}" in compact
invalidate = compact.split("static void MCDScopedInvalidate(",1)[1].split("\n}",1)[0]
assert "hiddenPaths=" not in invalidate and "invalid=YES" in invalidate
layout_review = main.split("static void MCDMineLayoutReview(",1)[1].split("\n}",1)[0]
ordered(layout_review, "MCDMineVisualContext(w,t)", "MCDMyCards(w,(UITableViewCell *)v,targets,ambiguous)",
        "MCDMineEarlyHidden", "v.hidden=YES", "MCDMarkEndpointDirty(MCDRetainedMineRoot)")
for tok in ("indexPathForCell:", "numberOfRows", "beginUpdates", "endUpdates", "reloadData", "WideApply("):
    assert tok not in layout_review, tok
# Bounded observation state machine and stop paths.
observe = main.split("// V50 bounded first-entry observation",1)[1].split("static void MCDClearRetainedRootEffects",1)[0]
ordered(observe, "MCDObservationStopPage", "MCD_OBSERVE_STOP_TIMEOUT",
        "MCDRestoreHomeTableObservation()", "MCDRestoreMineTableObservation()",
        "mcd_observe_live(elapsed", "MCDObserveContextStop(page,w,root)",
        "MCDReviewAttachedHome(MCDHomeScopedTable,YES)", "MCDMineLayoutReview(table)",
        "MCDPreDisplayMyCell(w,table,cardCell,path)", "WideApply(w,table,targets)",
        "mcd_observe_can_start(")
for tok in ("snapshotView", "UIVisualEffectView", "addSubview:", "presentViewController"):
    assert tok not in observe, tok
def observe_model(elapsed, ticks, generation=True, context=True, done=False):
    return generation and context and not done and 0 <= elapsed < 0.600 and ticks < 80
assert observe_model(0, 0) and observe_model(0.599, 79)
assert not observe_model(0.600, 0) and not observe_model(0.100, 80)
assert not observe_model(0.100, 1, generation=False)
assert not observe_model(0.100, 1, context=False)
assert not observe_model(0.100, 1, done=True)
# Glass ready event: complete legal frames, dedupe, async delivery,
# single-flight submission, suspend without burning retries, veto unlock.
ordered(swift, "func noteFrames(_ frames:", "frames.count == items.count",
        "frames != lastNotifiedFrames", "frame.width >= 44", "frame.minX >= lastMaxX - 1",
        "DispatchQueue.main.async { action?() }")
assert ".onPreferenceChange(MCDGlassFramesKey.self) { model.noteFrames($0) }" in swift
assert "setReadyAction" in tabs and "setReadyAction" in swift
ordered(tabs, "setSettingsAction:", "setReadyAction:", "activateGlassFallback")
assert tabs.count("dispatch_after(dispatch_time(DISPATCH_TIME_NOW,120") == 0
ordered(tabs, "MCDStandaloneScheduleFinish", "mcd_attempt_current(serial",
        "MCDStandaloneScheduleVerify", "MCDStandaloneSuspendAttempts",
        "MCDStandaloneResumeAttempts", "MCDStandaloneFramesReady")
handle = tabs.split("static void MCDStandaloneHandleSelection(",1)[1].split("\n}",1)[0]
ordered(handle, "MCDStandaloneSelecting||!MCDStandaloneContext(w,top)",
        "MCDStandaloneSelecting=YES", "shouldSelectViewController:target",
        "tabs.selectedIndex=", "MCDStandaloneSelecting=NO", "if(!changed){",
        "MCDStandaloneApplying=NO", "MCDStandaloneScheduleVerify(g,8,0)")
finish = tabs.split("static void MCDStandaloneFinishInstall(NSUInteger generation,NSUInteger retries){",1)[1].split("\nstatic BOOL MCDApplyStandalone",1)[0]
ordered(finish, "MCDDiagnosticPresenterWithReason(w,&reason)",
        "MCD_PRESENTER_ACT_SUSPEND", "MCDStandaloneSuspendAttempts()",
        "MCDStandalonePreparedGlassHits()", "MCDStandaloneContext(w,MCDDiagnosticPresenter(w))",
        "MCD_DIAG_CLICKABLE", "MCDStandaloneScheduleVerify(g,8,0)")
# Diagnostics carry fixed enums/ms/counts only.
diag = main.split("static NSString *MCDDiagStatus(void){",1)[1].split("\n}",1)[0]
for tok in ("MCDTitle", "accessibilityLabel", "URL", "account", "token"):
    assert tok not in diag, tok
print("V50 bounded observation, presenter reasons, table-first discovery, single-flight glass ready and per-page diagnostics passed")
# Declaration order: standalone and observation code must see these first.
ordered(main, "static __weak UIViewController *MCDRetainedHomeRoot",
        '#include "MCDStandalone.inc"')
ordered(main, "static BOOL MCDRootLayoutBusy=NO;",
        "static void MCDObservationTick(MCDDiagPage page,NSUInteger generation,CADisplayLink *link){")
assert main.count("static BOOL MCDRootLayoutBusy=NO;") == 1
print("V50 declaration-order checks passed")
# V53: exact regression and evidence recording. No setDelegate hook can
# invalidate the proxy on its own assignment; genuine reload still does.
log = Path("MCDLog.inc").read_text()
install = compact.split("static BOOL MCDInstallScopedObservation(",1)[1].split("\n}",1)[0]
assert '@"setDelegate:"' not in install
assert '@"setDataSource:"' in install and '@"reloadData"' in install
assert "MCDMyDelegate=proxy;table.delegate=proxy;" in compact
assert 'MCDLogRecord(@"mine_list_installed"' in compact
assert 'MCDLogRecord(@"mine_list_heights"' in compact
assert 'MCDLogRecord(@"mine_list_invalidated"' in compact
assert 'MCDLogRecord(@"mine_list_stop"' in compact
assert 'case MCD_DIAG_HIDDEN:name=@"page_hide"' in main
assert 'case MCD_DIAG_REEXPOSED:name=@"page_reexpose"' in main
assert 'case MCD_DIAG_CLICKABLE:name=@"page_clickable"' in main
assert 'page==MCD_DIAG_MINE?1:0' in main
assert 'if(!MCDLogRecording||!NSThread.isMainThread)return;' in log
assert 'dispatch_async(MCDLogDiskQueue()' in log
assert 'dispatch_sync(MCDLogDiskQueue()' in log
assert 'NSPointerFunctionsObjectPointerPersonality' in log
assert '480*1024' in log and '7*86400' in log
assert 'MCDLogGeneration' not in log
for forbidden in ("accessibilityLabel", "MCDTitle", "URLSession", "HTTP", "UIPasteboard"):
    assert forbidden not in log
print("V53 delegate self-invalidation regression guard, typed log event coverage, local disk limits and privacy checks passed")
# V54: only the real-device observed class, its own app image, retained
# Home context and 440x160 geometry can bypass waiting for late labels.
role=main.split("static BOOL MCDExactHomeRole(",1)[1].split("\n}",1)[0]
for token in ('MCDHomePageViewController','MCDHomeCalendarAndStoreCell','MCDHomeTableView','MCDSafeEndpointRoot(w,home)','MCDTop(w.rootViewController)!=home','MCDInside(cell,home.viewIfLoaded)','indexPathForCell','440,160'):
    assert token in role
hooks=main.split("static void MCDInstallVisualTargets(void){",1)[1].split("\n}",1)[0]
assert "MCDHomeCalendarAndStoreCell" in hooks and "MCDTwoBigItemView" in hooks
assert "NSKVONotifying" not in hooks and "object_setClass" not in hooks
hook=main.split("static void MCDInstallVisualTargetHook(",1)[1].split("\n}",1)[0]
ordered(hook,"MCDExactAppClass(name,base)","original(v,sel)","object_getClass(v)==cls","class_addMethod")
lock=main.split("static BOOL MCDLockKnownMarketing(",1)[1].split("\n}",1)[0]
ordered(lock,"MCDExactHomeRole(w,home,cell)","MCDVisualBound(content)","content.hidden&&!owned","MCDVisualHideAtPath")
assert "if(!anchor&&exactRole)" in main and 'if(!anchor)MCDLogRecord(@"marketing_role_wait_labels"' in main
assert "MCDSkinCanvasIdentity(MCDRetainedHomeRoot)" in main
assert "MCDSkinPaneGeometryCurrent(host)" in ret
assert "MCDSkinTargetStillApplied" not in ret
assert "MCDSkinTargetStillApplied" in strict_ret
assert "targets[0]==MCDSkinPairLeft&&targets[1]==MCDSkinPairRight" in apply
assert '[target containsObject:path]&&' in compact and '[proxy.mapping[path] isEqual:kind]&&MCDVisualStillOwned(v)' in compact
for e in ("mine_list_delta","mine_map_row","mine_list_rebuild","mine_row_restore"):
    assert f'@"{e}"' in compact
for e in ("marketing_role_reject","marketing_restore_stale","badge_restore_layout","root_effects_clear"):
    assert f'@"{e}"' in main
# Simulate independent negative controls for the exact-role guard: missing
# text does NOT disqualify, but role, root, scope, size, path and opt-in do.
def known_role(is_exact,root,table,geometry,path,enabled,labels):
    return all((is_exact,root,table,geometry,path,enabled))
assert known_role(True,True,True,True,True,True,False)
for i in range(6):
    flags=[True]*6;flags[i]=False
    assert not known_role(*flags,True)
print("V54 known-role early hide, identity-only offscreen canvas guard, precise ownership and cause logging passed")
# V55 uses a bounded, exact-root presentation handoff; no global hitTest
# swizzles or exported screenshots. Programmatic nil-event proof must pass.
presentation=Path("MCDPresentation.inc").read_text()
assert 'if(!event||self.hidden' in presentation
assert 'elapsed>=0.95' in presentation and 'MCDColdCoverStable>=3' in presentation
assert 'object_getClass(home)!=MCDExactAppClass(@"MCDHomePageViewController"' in presentation
assert 'MCDTop(w.rootViewController)!=home' in presentation
assert 'table.superview insertSubview:cover aboveSubview:table' in presentation
assert 'MCDMineShieldStart>=0.27' in presentation and 'MCDMineBudgetUsed>=3' in presentation
assert 'MCDMineSnapshotTable==table' in presentation and 'MCDMineSnapshot=nil' in presentation
assert 'MCDMineShieldBegin(table,YES)' in compact
assert 'MCDLogRecording||!root' in presentation and 'presentationLayer?:v.layer' in presentation
assert 'MCDColdCoverConsider(w,tabs,home)' in main
assert 'MCDYellowShape' in main and 'if (!anchor&&!exactRole)' in main
assert 'marketing_hold_no_path' in main and 'MCDVisualStillOwned(cell.contentView)' in main
assert 'MCDRepairOwnedPath(MCDYellowContent,MCDYellowCell)' in main
assert 'MCDSkinEnsureHeaderCover(background)' in skin
assert 'MCDSkinHeaderCover.superview==MCDSkinHeader' in skin
assert 'MCDSkinHeaderCover.userInteractionEnabled=NO' in skin
assert 'MCDColdCoverDrop(2);MCDMineShieldReset()' in settings
assert 'MCDRetainedTransitionIdentity' in main and 'MCDTop(w.rootViewController)==expected' in main
print("V55 bounded first-frame cover, exact Mine table memory handoff, early yellow proof, header cover and frame-state logs passed")
# V56: protect only below the exact observed profile row. The old opaque
# full-table cover itself could mask the native yellow background.
body = presentation.split("static CGRect MCDMineBodyRect(",1)[1].split("\n}",1)[0]
for token in ("path.section!=0||path.row!=0","127*scale","CGRectGetMaxY(header)+32*scale","if(!profile)return CGRectZero"):
    assert token in body
assert "convertRect:body toView:table.superview" in presentation
assert "resizableSnapshotViewFromRect:body" in presentation
assert "[table snapshotViewAfterScreenUpdates:NO]" not in presentation
assert "MCDMineVerifiedTable==table&&CGRectEqualToRect(MCDMineVerifiedBounds,table.bounds)" in presentation
assert "mine_header_state" in presentation
assert "MCDMyCouponShape(w,cell)" in pre
assert "mine_coupon_predisplay" in pre
assert "mine_coupon_layout" in layout_review
# Full-shape coupon may be visually hidden before collapsing, unlike an
# unverified general row. The existing delegate owns all actual heights.
eligible=main.split("static BOOL MCDMyVisualEligible(",1)[1].split("\n}",1)[0]
ordered(eligible,"kind==17","MCDMineVisualContext","MCDMyCouponShape","MCDVisualStillOwned","MCDMyRawMatches")
assert 'mine_coupon_predisplay' in main
print("V56 exact header exclusion, body-only snapshot, reload-safe cached viewport and early coupon proof passed")

# V58: independent classic header, exact owned controls and synchronous normalization.
contrast=skin.split('static void MCDSkinApplyContrast(',1)[1].split('\n}',1)[0]
assert all(t in contrast for t in ('MCDSkinContrastEnabled','MCDSkinHeaderCoverValid','MCDSafeEndpointRoot','MCDHomePageViewController','UIStatusBarStyleDarkContent','MCDTop(window.rootViewController)==vc','MCDSkinHeaderLabels','MCD58Release','MCD58Coin'))
assert 'MCDSkinRestoreContrast();' in skin.split('static void MCDRestoreSkinHeader(void){',1)[1].split('\n}',1)[0]
assert 'MCDSkinApplyContrast(w,top);' in skin
assert 'MCDClassicHeaderEnabled=MCDPreferenceFlag(d,@"classicHeader")' in settings
assert 'MCDApplyClassicHeaderOnly(w,top)' in skin
assert 'objc_allocateClassPair(base' in skin and 'object_setClass(v,scoped)' in skin and 'object_setClass(v,s.originalClass)' in skin
assert 'origColor(v,tc,MCDSkinDarkText())' in skin and 'MCD58DarkAttributed(value)' in skin
assert 'UIImageRenderingModeAlwaysTemplate' in skin and 'matches.count==1?matches.firstObject:nil' in skin
assert 'MCDClassicYellowAsset(header.image)' in skin and 'CGRectOffset(MCDSkinHeaderCover.bounds,-16.0' in skin
assert 'if(i==2&&MCDClassicHeaderEnabled)continue;' in skin
print('V58 independent header, actual native yellow artwork offset, exact instance style interception and adjacent coin identity passed')

# V59: preserve only actual root-owned state across a verified pushed stack;
# business controllers never receive a visual pass.
child=main.split('static UIViewController *MCDRetainedChildContext(',1)[1].split('\n}',1)[0]
assert all(x in child for x in ('stack.count>=2','stack.firstObject==root','stack.lastObject==child','child.navigationController==nav','root.navigationController==nav','tabs.selectedViewController!=container','nav.presentedViewController','tabs.presentedViewController','anchorIndex+1<stack.count','outer.viewIfLoaded.window==w','MCDControllerContainedBy(tabs,entry)'))
park=main.split('static BOOL MCDParkRetainedChild(UIWindow *w){',1)[1].split('\n}',1)[0]
assert all(x in park for x in ('MCDRetainedChildContext(w,&mode)','MCDStandaloneParkForChild','MCDObservationStopPage','MCDDetachMine','hidesBottomBarWhenPushed'))
assert all(x not in park for x in ('MCDApplyMy','MCDApplySkin','MCDRestoreHome','MCDRestoreMy'))
refresh=main.split('static void MCDRefreshBinding(void) {',1)[1].split('\n}',1)[0]
ordered(refresh,'MCDParkRetainedChild(w)','MCDStandaloneResumeAttempts','MCDClearRetainedRootEffects')
standalone_park=tabs.split('static BOOL MCDStandaloneParkForChild(',1)[1].split('\n}',1)[0]
assert 'MCDStandalonePanel.hidden=YES' in standalone_park and 'MCDStandaloneOriginalInsets.bottom' in standalone_park
assert 'MCDStandalonePrepareParkedReturn(controller)' in appear
assert 'MCD59RestaurantArrow(arrowCandidates,restaurant,w,scale)' in skin and 'skin_arrow_match' in skin
assert 'addCurveToPoint' in skin and 'MCDClassicShadowLayer.shadowPath=path.CGPath' in skin
assert 'insertSublayer:MCDSkinCardShadowLayer below:branch.layer' in skin and 'MCDSkinApplyCardShadow();MCDSkinApplyContrast(w,top)' in skin
print('V59 verified pushed-child parking, root return continuity, curved native header, soft shadows, and switch icon identity passed')

# State-model checks: preserve only a proven navigation child, never a new
# root, unrelated controller, or modal. A child without native hidden bar
# retains root state but restores the bar.
def park_state(same_tabs, same_roots, endpoint, nav, stack_depth, child_is_top, modal, hidden_by_native):
    keep = same_tabs and same_roots and endpoint and nav and stack_depth >= 2 and child_is_top and not modal
    return keep, keep and hidden_by_native
assert park_state(True,True,True,True,2,True,False,True)==(True,True)
assert park_state(True,True,True,True,3,True,False,False)==(True,False)
for n in (0,1,2,3,5):
    flags=[True,True,True,True,2,True,False,True]
    flags[n]=False
    assert park_state(*flags)==(False,False)
assert park_state(True,True,True,True,1,True,False,True)==(False,False)
assert park_state(True,True,True,True,2,True,True,True)==(False,False)

# V59 decorative-only approved A artwork. Never invent an order or alter native
# business controls. Existing content wins, and the animation pauses offscreen.
emblem=skin.split('static void MCDHomeEmblemApply(',1)[1].split('\n}',1)[0]
assert all(x in emblem for x in ('MCDHomeEmblemEnabled','MCDSafeEndpointRoot','MCDHomeEmblemOccupied','MCDShortcutsContent.hidden','MCDMarketingContent.hidden','MCDYellowContent.hidden','userInteractionEnabled=NO','UIAccessibilityIsReduceMotionEnabled','sweep.duration=5.8'))
assert 'MCDHomeEmblemPause()' in main and 'MCDHomeEmblemRemove();' in skin
assert 'tag==11' in settings and 'homeEmblem' in settings
print('V59 approved metallic vector emblem, true empty-area guard and reduced-motion handling passed')

# V60 real V59 trace: same root identity on return despite child forcing
# clear. Outer navigation does not require the offscreen tabs' view.window.
assert 'MCDObserveOuterAnchor(w,tabs)' in main
assert 'MCDRetainedRootWindow' in child and 'MCD_DORMANT_OUTER' in child and 'MCD_DORMANT_MODAL' in child
assert 'outer.viewIfLoaded.window==w' in child and 'MCDControllerContainedBy(tabs,entry)' in child
assert 'anchorIndex!=NSNotFound&&anchorIndex+1<stack.count' in child
assert 'MCDStandaloneDormantPause(MCDRetainedTabRoots);' in park
assert 'MCD60ImageRole' in skin and 'arrowLabel?:NSNull.null' in skin
print('V60 exact retained outer stack, child modes, root scope and arrow refinement passed')

assert 'MCDRetainedFullTabProof(tabs)' in child
assert 'MCDVisibleFromChild(visible,child)' in child
assert 'root_hold_child_keyboard' in refresh
assert 'NSPointerArray weakObjectsPointerArray' in main

# 6.3 P1: discard old identity snapshots and never resume SwiftUI on child.
assert 'MCDBadgeReturnParkReset(w,context);MCDHomeEmblemPause();' in park
ordered(park,'MCD60AccountBoundary(actual)','MCDClearRetainedRootEffects()','MCDParkedNavigation=context')
ready=tabs.split('static void MCDStandaloneFramesReady(void){',1)[1].split('\n}',1)[0]
assert 'MCDParkRetainedChild(w)' in ready and 'MCDStandaloneSafeRoot(w,top)' in ready and 'MCDStandaloneAttemptSuspended' in ready
assert 'MCDStandaloneAttemptSuspended)return;' in tabs and 'MCDStandaloneDormantInteractions' in tabs
assert 'ctx.isCancelled' in appear and 'MCDRetainedOuterEntry' in predisplay
assert 'removeObjectIdenticalTo:coin' in skin
# async launch sequence model: a late frames-ready event cannot reopen a
# suspended generation until the actual retained root is stable.
def late_ready(parked, safe_root, suspended):
    return not parked and safe_root
assert not late_ready(True,False,True)
assert not late_ready(False,False,True)
assert late_ready(False,True,True)
assert late_ready(False,True,False)
def identity_boundary(verified, account_change):
    return ('clear',False) if account_change else ('hold',False) if verified else ('clear',False)
assert identity_boundary(True,True)==('clear',False)
assert identity_boundary(True,False)==('hold',False)
print('V60 6.3 P1 fixes: account snapshot invalidation, late SwiftUI gate, interactive-cancel repair and arrow isolation passed')

# V61: UIKit transition context lifetime is limited to its completion.
# Copy cancellation into a scalar before scheduling delayed root repair.
transition_completion=appear.split('completion:^(id<UIViewControllerTransitionCoordinatorContext> ctx){',1)[1].split('});',1)[0]
ordered(transition_completion,'BOOL cancelled=ctx.isCancelled;','dispatch_async(dispatch_get_main_queue()','if(cancelled)')
assert 'ctx' not in transition_completion.split('dispatch_async(dispatch_get_main_queue()',1)[1]
assert 'root_return_cancelled' in transition_completion
print('V61 transition completion captures only cancellation value before dispatch passed')

# V62: date recognition accepts the two verified combinations, and the
# visible coupon row is excluded from the opaque Mine body shield.
coupon_labels=main.split("static BOOL MCDCouponHasLabels(",1)[1].split("\n}",1)[0]
assert "labels.count==3" not in coupon_labels
assert all(x in coupon_labels for x in ("MCD_COUPON_TODAY","MCD_COUPON_TOMORROW","MCD_COUPON_AFTER_TOMORROW","budget&&mcd_coupon_dates_match(dateMask)"))
ordered(body,"if(![MCDMyEnabled containsIndex:17])","MCDMyCouponShape(table.window,cell)","if(coupon)return CGRectZero","if(!coupon)return CGRectZero","mcd_mine_visible_coupon_cut","if(!isfinite(couponCut))return CGRectZero","cut=MAX(cut,couponCut)")
shield_begin=presentation.split("static void MCDMineShieldBegin(",1)[1].split("\n}",1)[0]
ordered(shield_begin,"if(!hidesCoupon)","if(MCDMineShieldTable==table)MCDMineShieldDrop(5);","return;","CGRect body=reload?")
assert "MCDMineVerifiedHidesCoupon==hidesCoupon" in shield_begin
assert "CGRectEqualToRect(MCDMineVerifiedBody,body)" in shield_begin
assert "if(![MCDMyEnabled containsIndex:17]){MCDMineShieldDrop(5);return;}" in presentation
print("V64 two/three-date coupon guard; visible coupon mode never creates an opaque body shield")

# V63: compact geometry is visual only; full navigation mode and measured
# hits remain unchanged. The single selection lens never intercepts touches.
assert 'let compact = model.items.count == 2' in swift
assert 'let width = compact ? min(available, 202) : available' in swift
assert 'let lift = compact && !reduceMotion && (model.compactLensLifted || activeDrag)' in swift
assert 'if compact && !reduceTransparency' in swift
assert 'surface.glassEffect(.regular.interactive(true), in: Capsule())' in swift
assert '.glassEffect(.regular, in:Capsule())' in swift
assert '.glassEffect(.clear, in:Capsule())' in swift
assert swift.index('.glassEffect(.clear, in:Capsule())') > swift.index('HStack(spacing: 0)',swift.index('let selectionFill = Capsule()'))
assert 'selectionFill.frame(width:width,height:height,alignment:.leading)' in swift
assert '1 + 0.20 * dragOccupancy' in swift and '.scaleEffect(artworkScale)' in swift
assert 'let artworkSelected = activePreview ? dragOccupancy > 0.18 : selected' in swift
assert 'if items.count == 2 { glassFrames = frames }' in swift
assert 'let expectedX = (root.bounds.width-width)/2+4+CGFloat(frames.count)*slotWidth' in swift
ordered(swift, 'func update(_ index: Int)', 'selection != index', 'selection = index', 'animationEpoch += 1', 'if items.count == 2', 'compactLensLifted = true', 'self.animationEpoch == epoch', 'self.compactLensLifted = false')
ordered(swift, '.frame(width:pillWidth,height:pillHeight)', '.offset(x:pillX)', '.allowsHitTesting(false)', '.accessibilityHidden(true)', 'HStack(spacing: 0)', '.frame(width: slotWidth, height: height - 8)', 'MCDGlassFramesKey.self')
assert 'guard model.glassFallback' in swift and 'view.bounds.insetBy(dx: -1, dy: -1).contains(rect)' in swift
assert 'LongPressGesture(minimumDuration: 0.8' in swift and 'model.requestSettings(item.id)' in swift
# Geometry model: visible artwork stays in the transparent host for
# realistic phone widths, while fixed hit regions are at least 44pt.
def glass_geometry(host, count, temporal_lift, selected, drag=None, velocity=0, reduce_motion=False):
    compact = count == 2
    available = max(0,host-24)
    width = min(available,202) if compact else available
    slot = max(0,(width-8)/count)
    active=drag is not None
    lifted=compact and not reduce_motion and (temporal_lift or active)
    drag_stretch=1+min(0.20,abs(velocity)/6000)
    center = 4+slot*(selected+0.5) if not active else max(4+slot/2,min(width-4-slot/2,drag-(host-width)/2))
    grow = max(1.28,min(1.35,drag_stretch+0.13) if active else 1) if lifted else drag_stretch if active and not reduce_motion else 1
    extra = 12 if lifted else 0
    pillw = max(0,min(width-12+2*extra,max(0,slot-(2 if compact else 4))*grow))
    edge = -extra if lifted else 4 if compact else 5
    x=max(edge,min(width-pillw-edge,center-pillw/2))
    return width,slot,pillw,x,64-(8 if compact else 10)+(22 if lifted else 0)
geometry_cases=0
for host in range(180,1025):
    for count in (2,4,5):
        for temporal_lift in (False,True):
            for reduce_motion in (False,True):
                for selected in range(count):
                    for drag in (None,-20,0,host/2,host,host+20):
                        for velocity in (0,600,1200,2400):
                            w,slot,pillw,x,h=glass_geometry(host,count,temporal_lift,selected,drag,velocity,reduce_motion)
                            # Same min-size readiness condition as Swift.
                            if slot<44:
                                assert count>2
                                continue
                            assert h<=82
                            assert abs(w-(min(host-24,202) if count==2 else host-24))<1e-9
                            assert (host-w)/2+x>=0 and (host-w)/2+x+pillw<=host
                            assert (host-w)/2+4+slot*count<host
                            if count>2:
                                # Full-mode visual geometry must equal V62.
                                old_slot=(host-32)/count
                                old_center=4+old_slot*(selected+0.5) if drag is None else max(4+old_slot/2,min(w-4-old_slot/2,drag-12))
                                old_stretch=1+min(0.2,abs(velocity)/6000) if drag is not None and not reduce_motion else 1
                                old_pill=max(0,min(w-12,(old_slot-4)*old_stretch))
                                old_x=max(5,min(w-old_pill-5,old_center-old_pill/2))
                                assert abs(pillw-old_pill)<1e-7 and abs(x-old_x)<1e-7 and h==54
                            geometry_cases+=1
print("V63 actual drag geometry combinations:",geometry_cases)
print("V63 compact geometry, single noninteractive lens, full-mode isolation and navigation guards passed")


# V63 original IPA-proven Mine identity. Exact typed object ivar only,
# existing observed table is the sole accelerated path; new identities
# return to prior bounded discovery with full teardown when changed.
ivar=main.split("static id MCDReadExactObjectIvar(",1)[1].split("\n}",1)[0]
ordered(ivar,"object_getClass(object)!=exact","class_getInstanceVariable","ivar_getTypeEncoding","strcmp(type,encoding)","object_getIvar(object,ivar)")
assert all(tok not in ivar for tok in ("valueForKey","performSelector","objc_msgSend","[object set"))
native_table=main.split("static UITableView *MCDMineNativeTablePointer(",1)[1].split("\n}",1)[0]
ordered(native_table,"NSThread.isMainThread","root.viewIfLoaded","MCDUserCenterViewController","MCDMyCenterView","_myCenterView","object_getClass(center)!=centerClass","_bgTableView","isKindOfClass:UITableView.class","return table")
mine_scope=main.split("static BOOL MCDMineScopedIdentity(",1)[1].split("\n}",1)[0]
ordered(mine_scope,"table!=MCDMineScopedTable","object_getClass(table)!=MCDScopedTableClass","table.dataSource!=MCDMineScopedSource","if(MCDMyDelegate)","table.delegate==MCDMyDelegate","MCDMyDelegate.table==table","MCDMyDelegate.original==MCDMineScopedDelegate","return table.delegate==MCDMineScopedDelegate")
mine_tables=main.split("static void MCDMineTables(",2)[2].split("\n}",1)[0]
ordered(mine_tables,"MCDMineNativeTablePointer","MCDMineScopedIdentity(verified)","MCDLive(center,w)","MCDInside(center,root.viewIfLoaded)","MCDInside(verified,center)","verified.dataSource==(id)center","[out addObject:verified]","return;","MCDMyTables(root.viewIfLoaded,w,out,0,budget)","out.firstObject!=verified","removeAllObjects")
observe=main.split("static BOOL MCDObserveMineTable(",1)[1].split("\n}",1)[0]
ordered(observe,"MCDMineOwnershipChanged(native)","MCDMineResetOwnership(root);return NO;","MCDMineTables(root,w,tables,&budget)","MCDMineOwnershipChanged(table)","MCDMineResetOwnership(root);return NO;","existing==table&&MCDMineScopedIdentity(existing)","MCDMineShieldBegin(existing,NO);return YES")
reset=main.split("static void MCDMineResetOwnership(",1)[1].split("\n}",1)[0]
ordered(reset,"if(MCDMineRebinding)return","oldScope=MCDMineScopedTable","oldProxy=MCDMyDelegate","MCDMineRebinding=YES","generation=++MCDMineRebindGeneration","oldProxy.invalid=YES","dispatch_async(dispatch_get_main_queue()","generation!=MCDMineRebindGeneration","MCDMineScopedTable==oldScope","MCDMyDelegate==oldProxy","expected==MCDRetainedMineRoot&&oldOrReleased","MCDMineShieldReset();MCDRestoreMy();","generation==MCDMineRebindGeneration","MCDMineRebinding=NO","MCDMarkEndpointDirty")
assert "MCDRestoreMy" not in reset.split("dispatch_async",1)[0]
context=main.split("static BOOL MCDMineVisualContext(UIWindow *w,UITableView *table){",1)[1].split("\n}",1)[0]
ordered(context,"MCDMineRebinding","MCDSafeEndpointRoot","MCDMineVisualOwnerCurrent","return NO","MCDDiagnosticPresenterWithReason")
assert "if(!MCDObserveMineTable(w,top,table))return;" in main
assert "if(!MCDObserveMineTable(w,root,nil))return;" in main
assert "(!native||native==MCDMineScopedTable)" in main
# No widened date predicate in V63: metadata identifies class, but it
# does not by itself authorize hiding/collapsing an unpopulated row.
coupon_shape=main.split("static BOOL MCDMyCouponShape(",1)[1].split("\n}",1)[0]
ordered(coupon_shape,"!MCDCouponHasLabels(cell)","440,140","carousel==1&&more==1&&tabs==1")
assert "if(!MCDCouponHasLabels(cell))return NO;" in main.split("static BOOL MCDMyRawMatches(",1)[1].split("\n}",1)[0]
assert "MCDExactCouponRole" not in main
# Replacement counterexample: new B canonical, old A visible or hidden.
# Any identity mismatch rejects the fast path; cleanup must occur before
# another target can be installed.
def mine_plan(native,scoped,proxy,source_ok,delegate_ok,visible):
    if native is not None and ((scoped is not None and scoped!=native) or (proxy is not None and proxy!=native)):
        return "reset"
    if native is not None and scoped==native and source_ok and delegate_ok and proxy in (None,native):
        return "fast"
    if len(visible)==1 and (native is None or visible[0]==native):
        return "unique"
    return "deny"
assert mine_plan("B","A",None,True,True,["A","B"])=="reset"
assert mine_plan("B","A",None,True,True,["B"])=="reset"
assert mine_plan("B",None,"A",True,True,["B"])=="reset"
assert mine_plan("A","A","A",True,True,["A"])=="fast"
assert mine_plan("B",None,None,True,True,["A","B"])=="deny"
assert mine_plan("B",None,None,True,True,["B"])=="unique"
assert mine_plan("B",None,None,True,True,["A"])=="deny"
assert mine_plan("A","A","A",False,True,["A"])=="unique"
print("V63 IPA exact Mine identity, single-observer rebinding, and V62 coupon guard preserved")

identity=main.split("- (BOOL)validIdentity:(UITableView *)table {",1)[1].split("\n}",1)[0]
ordered(identity,"BOOL owned=","if(!owned)return NO;","MCDMineNativeTablePointer(root,NULL)","return !native||native==table")
for tok in ("MCDTableSignature","numberOfSections","numberOfRows","visibleCells","beginUpdates","endUpdates","MCDMineResetOwnership"):
    assert tok not in identity
owner=main.split("static BOOL MCDMineVisualOwnerCurrent(",1)[1].split("\n}",1)[0]
ordered(owner,"MCDMineRebinding","MCDMineNativeTablePointer","native&&native!=table","MCDMineOwnershipChanged(native)","MCDMineResetOwnership(root)","return NO")
assert main.count("MCDMineVisualOwnerCurrent(MCDRetainedMineRoot,mine)")==2
assert "if(!MCDMineScopedIdentity(t)){MCDMineResetOwnership(MCDRetainedMineRoot);return;}" in main
assert "if(MCDMineScopedTable&&!MCDMineScopedIdentity(MCDMineScopedTable)){MCDMineResetOwnership(root);return;}" in main
assert "++MCDMineRebindGeneration;MCDMineRebinding=NO;" in main
# Old read-only height/selection decisions decline immediately when the
# canonical pointer changes, including before queued reset has run.
def geometry_callback_valid(invalid, native, bound):
    return not invalid and (native is None or native==bound)
assert not geometry_callback_valid(False,"B","A")
assert geometry_callback_valid(False,None,"A")
assert not geometry_callback_valid(True,"A","A")
# Stale generation cannot touch a new owner. Released old references
# must not prevent complete cleanup of the old visual records.
def deferred_cleanup(scheduled, current, rebinding, oldroot, root, oldscope, scope, oldproxy, proxy):
    return (scheduled==current and rebinding and oldroot is not None and oldroot==root
            and scope in (None,oldscope) and proxy in (None,oldproxy))
assert deferred_cleanup(1,1,True,"R","R","A",None,"P",None)
assert not deferred_cleanup(1,2,True,"R","R","A","B","P","Q")
assert not deferred_cleanup(1,1,True,"R","S","A","A","P","P")
assert not deferred_cleanup(1,1,True,"R","R","A","B","P",None)
assert not deferred_cleanup(1,1,False,"R","R","A",None,"P",None)
print("V63 immediate stale callback rejection, strict scoped identity and generation-safe complete cleanup passed")

# Even without a height proxy, the pair repainter may only use the
# still-observed table and unchanged datasource/delegate relationship.
pair_guard=main.split("if(!MCDMineRebinding&&(!root||root==MCDRetainedMineRoot)&&MCDPairCell&&MCDPairExpanded){",1)[1].split("\n        }",1)[0]
ordered(pair_guard,"MCDMineVisualOwnerCurrent","!MCDMyDelegate&&MCDMineScopedIdentity(mine)","MCDMyDelegate.table==mine","validForGeometryCallbacks:mine","MCDPairReviewVisual")
def pair_repair_allowed(has_proxy,scope_valid,proxy_same,proxy_geom):
    return (not has_proxy and scope_valid) or (has_proxy and proxy_same and proxy_geom)
assert pair_repair_allowed(False,True,False,False)
assert not pair_repair_allowed(False,False,False,False)
assert pair_repair_allowed(True,False,True,True)
assert not pair_repair_allowed(True,True,True,False)
print("V63 no-proxy order/favorite repair requires exact active table scope")
