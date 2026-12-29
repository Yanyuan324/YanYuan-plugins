#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>
#import <math.h>
#import <QuartzCore/QuartzCore.h>
#import "MCDPolicy.h"

// Build with exact expected Bundle ID and version. Never run in other apps.
#ifndef MCD_TARGET_BUNDLE_ID
#error Define MCD_TARGET_BUNDLE_ID with the authorized exact app Bundle ID.
#endif
#ifndef MCD_TARGET_VERSION
#error Define MCD_TARGET_VERSION with the authorized exact app version.
#endif
#ifndef MCD_TARGET_BUILD
#error Define MCD_TARGET_BUILD with the authorized exact app build.
#endif

static MCDPromptState MCDPrompt = {0};
static __weak UIAlertController *MCDPendingPrompt;
static id MCDObserver = nil;

static MCDTabKind MCDKind(NSString *title) {
    return mcd_tab_kind(title.UTF8String);
}

static UIWindow *MCDActiveWindow(void) {
    UIWindow *found=nil;
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:UIWindowScene.class] || scene.activationState != UISceneActivationStateForegroundActive) continue;
        for (UIWindow *w in ((UIWindowScene *)scene).windows) {
            if (!w.isKeyWindow || w.hidden || !w.rootViewController) continue;
            if (found || w.windowLevel!=UIWindowLevelNormal || w.alpha<0.05) return nil;
            found=w;
        }
    }
    return found;
}
static UIViewController *MCDTop(UIViewController *vc) {
    if (!vc) return nil;
    for (NSUInteger i = 0; i < 16; i++) {
        UIViewController *next = vc.presentedViewController;
        if (!next && [vc isKindOfClass:UITabBarController.class]) next = ((UITabBarController *)vc).selectedViewController;
        if (!next && [vc isKindOfClass:UINavigationController.class]) next = ((UINavigationController *)vc).visibleViewController;
        if (!next || next == vc) break;
        vc = next;
    }
    return vc;
}
static BOOL MCDInside(UIView *a, UIView *b) {
    return a && b && (a==b || [a isDescendantOfView:b]);
}
static BOOL MCDLive(UIView *v, UIWindow *w) {
    if (!v || !w || (v!=w && v.window!=w)) return NO;
    for (UIView *p=v;p;p=p.superview) {
        if (p.hidden || p.alpha<0.05) return NO;
        if (p==w) return YES;
    }
    return NO;
}
static CGRect MCDRect(UIView *v, UIWindow *w) { return [v convertRect:v.bounds toView:w]; }
static NSString *MCDTitle(UIView *v) {
    if ([v isKindOfClass:UILabel.class]) return ((UILabel *)v).text;
    if ([v isKindOfClass:UIButton.class]) return ((UIButton *)v).currentTitle ?: v.accessibilityLabel;
    return v.accessibilityLabel;
}
static BOOL MCDVisibleLabel(UIView *v, UIWindow *w) {
    if (!MCDLive(v,w)) return NO;
    CGRect r=CGRectIntersection(MCDRect(v,w),w.bounds);
    if (CGRectIsEmpty(r) || CGRectIsNull(r)) return NO;
    UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r)) withEvent:nil];
    if (MCDInside(hit,v)) return YES;
    // UILabel is often non-interactive. Only accept a nearby, bounded ancestor.
    NSUInteger ancestors=0;
    for (UIView *p=v.superview; p && p!=w && ancestors<4; p=p.superview,ancestors++) {
        if (p!=hit) continue;
        CGRect q=MCDRect(p,w);
        return CGRectGetWidth(q)<=CGRectGetWidth(w.bounds) &&
               CGRectGetHeight(q)<CGRectGetHeight(w.bounds)*0.50;
    }
    return NO;
}
static void MCDHomeMarkers(UIView *v, UIWindow *w, unsigned *mask, NSUInteger *budget, NSUInteger depth, BOOL sample, NSMutableArray<UIView *> *anchors) {
    if (!v || !*budget || depth>24 || *mask==3 || !MCDLive(v,w)) return;
    --*budget;
    NSString *s=MCDTitle(v);
    unsigned flag=[s isEqualToString:@"麦乐送"]?1:([s isEqualToString:@"到店取餐"]?2:0);
    if (flag) {
        CGRect r=MCDRect(v,w);
        if (CGRectGetMidY(r)<CGRectGetMinY(w.bounds)+CGRectGetHeight(w.bounds)*0.7 && CGRectIntersectsRect(r,w.bounds) && (!sample || MCDVisibleLabel(v,w))) {
            if (!(*mask & flag)) [anchors addObject:v];
            *mask|=flag;
        }
    }
    for (UIView *child in v.subviews) MCDHomeMarkers(child,w,mask,budget,depth+1,sample,anchors);
}
static BOOL MCDHomeState(UIWindow *w, BOOL sample) {
    unsigned mask=0; NSUInteger budget=6000;
    MCDHomeMarkers(w,w,&mask,&budget,0,sample,nil);
    return mask==3;
}
static BOOL MCDAtHome(UIWindow *w) { return MCDHomeState(w,YES); }
static NSString *MCDLabelName(MCDTabKind k) {
    switch(k) {
        case MCD_HOME:return @"首页"; case MCD_MINE:return @"我的";
        case MCD_DRAW:return @"奖励/抽奖"; case MCD_GOLD:return @"麦金卡"; case MCD_MALL:return @"麦麦商城";
        default:return @"未知";
    }
}
// Only the public view hierarchy observed in the V4 report is eligible.
static void MCDCollectBars(UIView *v, UIWindow *w, NSMutableArray<UITabBar *> *bars,
                           NSUInteger *budget, NSUInteger depth) {
    if (!*budget || bars.count>1 || !MCDLive(v,w)) return;
    if (depth>48) { *budget=0; return; }
    --*budget;
    if ([v isKindOfClass:UITabBar.class] && CGRectIntersectsRect(MCDRect(v,w),w.bounds)) {
        [bars addObject:(UITabBar *)v];
    }
    for (UIView *child in v.subviews) MCDCollectBars(child,w,bars,budget,depth+1);
}
static MCDTabKind MCDItemLabel(UIView *item, UIWindow *w) {
    MCDTabKind result=MCD_UNKNOWN;
    for (UIView *box in item.subviews) {
        if (![box isMemberOfClass:UIView.class] || !MCDLive(box,w)) continue;
        for (UIView *v in box.subviews) {
            if (![v isMemberOfClass:UILabel.class] || !MCDLive(v,w)) continue;
            NSString *text=((UILabel *)v).text;
            if (!text.length) continue;
            CGRect r=MCDRect(v,w);
            if (result!=MCD_UNKNOWN || !CGRectContainsRect(CGRectInset(MCDRect(item,w),-2,-2),r) ||
                CGRectIsEmpty(r)) return MCD_UNKNOWN;
            result=MCDKind(text);
            if (result==MCD_UNKNOWN) return MCD_UNKNOWN;
        }
    }
    return result;
}
// When our own modal is up, hit-testing would measure the alert. Recheck structure only.
static NSArray<UIView *> *MCDVerifiedRow(UIWindow *w, BOOL sample, NSMutableString *info) {
    NSMutableArray<UITabBar *> *bars=[NSMutableArray array];
    NSUInteger budget=6000;
    MCDCollectBars(w,w,bars,&budget,0);
    [info appendFormat:@"可见底栏 %lu，遍历%@。",(unsigned long)bars.count,budget?@"完成":@"超限"];
    if (!budget || bars.count!=1) return nil;
    UITabBar *bar=bars.firstObject;
    CGRect b=MCDRect(bar,w);
    if (![bar isMemberOfClass:UITabBar.class] || !bar.userInteractionEnabled ||
        fabs(CGRectGetMinX(b)-CGRectGetMinX(w.bounds))>2 ||
        fabs(CGRectGetMaxX(b)-CGRectGetMaxX(w.bounds))>2 ||
        fabs(CGRectGetMaxY(b)-CGRectGetMaxY(w.bounds))>2 ||
        CGRectGetHeight(b)<47 || CGRectGetHeight(b)>110) {
        [info appendString:@"底栏类型或位置不符。"]; return nil;
    }
    NSMutableArray<UIView *> *row=[NSMutableArray array];
    NSUInteger shortOnly=0;
    for (UIView *v in bar.subviews) {
        NSString *cls=NSStringFromClass(v.class);
        if (!mcd_item_class(cls.UTF8String)) {
            if ([cls hasSuffix:@".MCDTabItemView"]) ++shortOnly;
            continue;
        }
        if (!MCDLive(v,w)) { [info appendString:@"存在不可见的目标项。"]; return nil; }
        [row addObject:v];
    }
    NSUInteger n=row.count;
    [info appendFormat:@"直属精确类 %lu，带模块前缀 %lu。",(unsigned long)n,(unsigned long)shortOnly];
    if (shortOnly || (n!=4 && n!=5)) return nil;
    [row sortUsingComparator:^NSComparisonResult(UIView *a,UIView *c) {
        CGFloat x=CGRectGetMinX(MCDRect(a,w)),y=CGRectGetMinX(MCDRect(c,w));
        return x<y?NSOrderedAscending:(x>y?NSOrderedDescending:NSOrderedSame);
    }];
    MCDTabKind kinds[5]={0};
    BOOL ok=YES;
    for (NSUInteger i=0;i<n;i++) {
        UIView *v=row[i];
        CGRect r=MCDRect(v,w);
        BOOL geometry=mcd_slot(n,i,CGRectGetWidth(b),CGRectGetMinX(r)-CGRectGetMinX(b),
                               CGRectGetMinY(r)-CGRectGetMinY(b),CGRectGetWidth(r),CGRectGetHeight(r));
        kinds[i]=MCDItemLabel(v,w);
        if (!geometry || kinds[i]==MCD_UNKNOWN || v.superview!=bar ||
            mcd_middle(n,i)==mcd_keep(kinds[i])) ok=NO;
        if (sample) {
            if (mcd_middle(n,i) && (v.maskView || v.layer.mask)) {
                [info appendString:@"已有遮罩。"]; ok=NO;
            }
            UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r)) withEvent:nil];
            NSString *where=hit==bar?@"栏":MCDInside(hit,v)?@"本项":MCDInside(hit,bar)?@"栏内其他":@"栏外";
            if (!MCDInside(hit,bar)) ok=NO;
            for (UIView *sibling in row) if (sibling!=v && MCDInside(hit,sibling)) ok=NO;
            [info appendFormat:@"\n%lu. %@ %.0fx%.0f %@，中心命中%@",
                (unsigned long)(i+1),MCDLabelName(kinds[i]),CGRectGetWidth(r),CGRectGetHeight(r),
                geometry?@"位置符合":@"位置异常",where];
        }
    }
    UITabBarItem *selected=bar.selectedItem;
    NSUInteger index=selected?[bar.items indexOfObjectIdenticalTo:selected]:NSNotFound;
    if (selected && (!bar.items.count || index==NSNotFound)) ok=NO;
    [info appendFormat:@"\n系统选中项%@。",!selected?@"未知":index==0?@"为首项":@"不是首项"];
    if (!mcd_at_home_row(kinds,n,selected!=nil,index)) {
        [info appendString:@"标签顺序或选中项不符。"]; return nil;
    }
    return ok?[row copy]:nil;
}

static void MCDScan(UIWindow *expected, NSUInteger retries);
static void MCDReady(void);
static void MCDAfterScan(UIWindow *expected, NSUInteger seconds) {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)seconds*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDScan(expected,5); });
}
static UIViewController *MCDPresenter(UIWindow *w) {
    UIViewController *root=w.rootViewController,*top=MCDTop(root);
    if (!w || !w.isKeyWindow || !top || top.viewIfLoaded.window!=w ||
        root.presentedViewController || [top isKindOfClass:UIAlertController.class]) return nil;
    for (UIViewController *p=top;p;p=p.parentViewController) {
        if (p.presentedViewController || p.isBeingPresented || p.isBeingDismissed ||
            p.isMovingToParentViewController || p.isMovingFromParentViewController ||
            p.transitionCoordinator) return nil;
        if (p==root) return top;
    }
    return nil;
}
static BOOL MCDSameItems(NSArray *before, NSArray *after) {
    if (!before || before.count!=after.count) return NO;
    for (NSUInteger i=0;i<before.count;i++) if (before[i]!=after[i]) return NO;
    return YES;
}
static void MCDStopped(UIWindow *w, UIViewController *original, NSString *reason) {
    // Never follow the user to another page or retry a failure notice.
    if (!original || MCDActiveWindow()!=w || MCDPresenter(w)!=original) return;
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 6：已停止"
        message:reason preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"知道了" style:UIAlertActionStyleCancel handler:nil]];
    [original presentViewController:a animated:YES completion:nil];
}
// Only this temporary opaque sibling swallows touches. Nothing is added to
// the bar, the app's recognizers or the existing responder implementations.
@interface MCDLab6Shield : UIView
@end
@implementation MCDLab6Shield
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {}
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {}
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {}
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {}
@end

static NSUInteger MCDGestures(UIView *v) {
    NSUInteger count=0;
    for (UIGestureRecognizer *g in v.gestureRecognizers) if (g.enabled) ++count;
    return count;
}
static NSUInteger MCDSharedGestures(UIView *bar) {
    NSUInteger n=0;
    for (UIView *p=bar.superview;p;p=p.superview) n+=MCDGestures(p);
    return n;
}
static BOOL MCDAssistive(void) {
    return UIAccessibilityIsVoiceOverRunning() || UIAccessibilityIsSwitchControlRunning();
}
static CGRect MCDBand(NSArray<UIView *> *row, UIWindow *w) {
    NSUInteger n=row.count;
    if (n!=4 && n!=5) return CGRectNull;
    UIView *bar=row.firstObject.superview;
    CGRect b=MCDRect(bar,w);
    CGFloat x=CGRectGetMinX(b),width=CGRectGetWidth(b);
    CGFloat l=CGRectGetMaxX(MCDRect(row.firstObject,w)),r=CGRectGetMinX(MCDRect(row.lastObject,w));
    if (!mcd_cover_band(n,width,l-x,r-x) ||
        fabs(l-CGRectGetMinX(MCDRect(row[1],w)))>0.01 ||
        fabs(r-CGRectGetMaxX(MCDRect(row[n-2],w)))>0.01 ||
        !CGAffineTransformIsIdentity(bar.transform) || !CGRectContainsRect(w.bounds,b)) return CGRectNull;
    return CGRectMake(l,CGRectGetMinY(b),r-l,CGRectGetHeight(b));
}
// A hit test reads ownership only. No event is sent. Preserve outer object
// identity at nine points on each side and test the entire height in the middle.
static BOOL MCDSamples(UIWindow *w, NSArray<UIView *> *row, UIView *cover,
                       NSMutableArray<UIView *> *edges, NSMutableString *info, BOOL *blocked) {
    UIView *bar=row.firstObject.superview;
    CGRect b=MCDRect(bar,w);
    NSUInteger cursor=0;
    if (blocked) *blocked=(cover!=nil);
    BOOL ok=YES;
    for (NSUInteger i=0;i<row.count;i++) {
        CGRect r=MCDRect(row[i],w);
        BOOL middle=mcd_middle(row.count,i);
        CGFloat xs[]={CGRectGetMinX(r)+1,CGRectGetMidX(r),CGRectGetMaxX(r)-1};
        CGFloat ys[]={CGRectGetMinY(b)+1,CGRectGetMidY(r),CGRectGetMaxY(r)-1,CGRectGetMaxY(b)-1};
        unsigned own=0,shared=0,other=0,outside=0;
        for (unsigned x=0;x<3;x++) for (unsigned y=0;y<(middle?4u:3u);y++) {
            UIView *hit=[w hitTest:CGPointMake(xs[x],ys[y]) withEvent:nil];
            if (middle && cover) { if (hit!=cover && blocked) *blocked=NO; continue; }
            if (hit==bar) ++shared;
            else if (MCDInside(hit,row[i])) ++own;
            else if (MCDInside(hit,bar)) ++other;
            else { ++outside; ok=NO; }
            for (UIView *v in row) if (v!=row[i] && MCDInside(hit,v)) ok=NO;
            if (!middle) {
                if (!cover && hit) [edges addObject:hit];
                if (cover && (cursor>=edges.count || hit!=edges[cursor])) ok=NO;
                ++cursor;
            }
        }
        if (!cover) [info appendFormat:@"\n槽%lu 本项%u 栏%u 栏内其他%u 栏外%u",
            (unsigned long)(i+1),own,shared,other,outside];
    }
    return ok && cursor==18 && edges.count==18;
}
static BOOL MCDSessionAllowed(UIWindow *w, NSArray<UIView *> *row,
                              NSMutableArray<UIView *> *edges, NSMutableString *info) {
    UIView *bar=row.firstObject.superview;
    NSUInteger shared=MCDSharedGestures(bar);
    BOOL assistive=MCDAssistive(), band=!CGRectIsNull(MCDBand(row,w));
    BOOL samples=MCDSamples(w,row,nil,edges,info,NULL);
    CGRect b=MCDRect(bar,w);
    for (NSUInteger i=0;info && i<2;i++) {
        CGPoint p=CGPointMake(CGRectGetMinX(b)+mcd_preview_center(CGRectGetWidth(b),i!=0),
                              CGRectGetMidY(MCDRect(row.firstObject,w)));
        UIView *hit=[w hitTest:p withEvent:nil];
        UIView *end=i?row.lastObject:row.firstObject;
        NSString *owner=hit==bar?@"栏":MCDInside(hit,end)?@"对应端点":MCDInside(hit,bar)?@"栏内其他":@"栏外";
        [info appendFormat:@"\n%@位置命中%@",i?@"3/4":@"1/4",owner];
    }
    [info appendFormat:@"\n栏手势%lu，共同上层%lu（含窗口%lu）。边界%@，采样%@。",
        (unsigned long)MCDGestures(bar),(unsigned long)shared,(unsigned long)MCDGestures(w),
        band?@"符合":@"异常",samples?@"符合":@"异常"];
    return band && samples && !shared && !assistive;
}
static BOOL MCDAnchorsLive(NSArray<UIView *> *anchors, UIWindow *w) {
    if (anchors.count!=2) return NO;
    unsigned mask=0;
    for (UIView *v in anchors) {
        if (!MCDVisibleLabel(v,w) || CGRectGetMidY(MCDRect(v,w))>=CGRectGetMinY(w.bounds)+CGRectGetHeight(w.bounds)*0.7) return NO;
        NSString *s=MCDTitle(v);
        if ([s isEqualToString:@"麦乐送"]) mask|=1;
        if ([s isEqualToString:@"到店取餐"]) mask|=2;
    }
    return mask==3;
}
static BOOL MCDStillBound(UIWindow *w, UITabBar *bar, NSArray<UIView *> *row) {
    if (!MCDLive(bar,w) || !bar.userInteractionEnabled) return NO;
    NSUInteger seen=0;
    for (UIView *v in bar.subviews) {
        NSString *cls=NSStringFromClass(v.class);
        if ([cls hasSuffix:@".MCDTabItemView"]) return NO;
        if (mcd_item_class(cls.UTF8String)) ++seen;
    }
    if (seen!=row.count || (seen!=4 && seen!=5)) return NO;
    MCDTabKind kinds[5]={0};
    CGRect b=MCDRect(bar,w);
    for (NSUInteger i=0;i<row.count;i++) {
        UIView *v=row[i];
        if (v.superview!=bar || !MCDLive(v,w)) return NO;
        CGRect f=MCDRect(v,w);
        if (!mcd_slot(row.count,i,CGRectGetWidth(b),CGRectGetMinX(f)-CGRectGetMinX(b),
                      CGRectGetMinY(f)-CGRectGetMinY(b),CGRectGetWidth(f),CGRectGetHeight(f))) return NO;
        kinds[i]=MCDItemLabel(v,w);
    }
    UITabBarItem *selected=bar.selectedItem;
    return mcd_at_home_row(kinds,row.count,selected!=nil,
        selected && bar.items.count?[bar.items indexOfObjectIdenticalTo:selected]:NSNotFound);
}
static void MCDSession(UIWindow *w, UIViewController *top, NSArray<UIView *> *row) {
    UITabBar *bar=(UITabBar *)row.firstObject.superview;
    UIView *parent=bar.superview;
    UIViewController *root=w.rootViewController;
    NSMutableArray<UIView *> *edges=[NSMutableArray array], *anchors=[NSMutableArray array];
    unsigned mask=0; NSUInteger budget=6000;
    MCDHomeMarkers(w,w,&mask,&budget,0,YES,anchors);
    if (!MCDAnchorsLive(anchors,w) || !MCDSessionAllowed(w,row,edges,nil)) {
        MCDStopped(w,top,@"触摸归属或首页标记不稳定，未遮挡底栏。"); return;
    }
    CGRect band=MCDBand(row,w);
    MCDLab6Shield *cover=[[MCDLab6Shield alloc] initWithFrame:[parent convertRect:band fromView:w]];
    cover.backgroundColor=UIColor.systemBackgroundColor;
    cover.opaque=YES;
    cover.isAccessibilityElement=NO;
    [parent insertSubview:cover aboveSubview:bar];
    __block BOOL ended=NO;
    __block id inactive=nil;
    void (^stop)(void)=^{
        if (ended) return;
        ended=YES;
        [cover removeFromSuperview];
        if (inactive) { [NSNotificationCenter.defaultCenter removeObserver:inactive]; inactive=nil; }
    };
    BOOL (^valid)(void)=^BOOL{
        if (ended || MCDActiveWindow()!=w || w.rootViewController!=root || MCDPresenter(w)!=top ||
            cover.superview!=parent || bar.superview!=parent || !MCDLive(cover,w) ||
            !CGRectEqualToRect(MCDRect(cover,w),band)) return NO;
        BOOL bound=MCDStillBound(w,bar,row) && CGRectEqualToRect(MCDBand(row,w),band);
        BOOL blocked=NO;
        BOOL sampled=bound && MCDSamples(w,row,cover,edges,nil,&blocked);
        return mcd_session_ok(MCDAnchorsLive(anchors,w),bound,MCDSharedGestures(bar)>0,
                              MCDAssistive(),sampled,blocked);
    };
    if (!valid()) {
        stop();
        MCDStopped(w,top,@"中间遮挡或两端复核失败，已恢复。"); return;
    }
    inactive=[NSNotificationCenter.defaultCenter addObserverForName:UIApplicationWillResignActiveNotification
        object:nil queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note){ stop(); }];
    NSTimer *timer=[NSTimer timerWithTimeInterval:0.15 repeats:YES block:^(NSTimer *t){
        if (!valid()) { [t invalidate]; stop(); }
    }];
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
}

// A separate, non-navigable mock-up using only two in-memory UIKit views.
// The underlying bar, its items, masks, frames and handlers are never changed.
static void MCDPreview(UIWindow *w, UIViewController *top, NSArray<UIView *> *row) {
    UITabBar *bar=(UITabBar *)row.firstObject.superview;
    UIView *parent=bar.superview;
    UIViewController *root=w.rootViewController;
    __block MCDLab6Shield *mock=nil;
    __block id inactive=nil;
    __block BOOL done=NO;
    void (^stop)(void)=^{
        if (done) return;
        done=YES;
        [mock removeFromSuperview]; mock=nil;
        if (inactive) { [NSNotificationCenter.defaultCenter removeObserver:inactive]; inactive=nil; }
    };
    UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 6：均分预览"
        message:@"仅看布局，不可点击。关闭或约 12 秒后恢复原状。"
        preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"恢复并关闭" style:UIAlertActionStyleCancel
        handler:^(__unused UIAlertAction *act){ stop(); }]];
    __weak UIAlertController *weakAlert=alert;
    [top presentViewController:alert animated:YES completion:^{
        UIAlertController *shown=weakAlert;
        if (done || !shown.presentingViewController || shown.viewIfLoaded.window!=w ||
            MCDActiveWindow()!=w || w.rootViewController!=root || top.viewIfLoaded.window!=w ||
            parent!=bar.superview || bar!=row.firstObject.superview ||
            !MCDSameItems(row,MCDVerifiedRow(w,NO,nil)) || !MCDHomeState(w,NO)) {
            stop(); shown.message=@"页面或底栏已变化，未应用预览。"; return;
        }
        CGRect b=MCDRect(bar,w);
        mock=[[MCDLab6Shield alloc] initWithFrame:[parent convertRect:b fromView:w]];
        mock.backgroundColor=UIColor.systemBackgroundColor;
        mock.opaque=YES;
        mock.accessibilityElementsHidden=YES;
        for (NSUInteger i=0;i<2;i++) {
            UIView *source=i?row.lastObject:row.firstObject;
            CGRect r=MCDRect(source,w);
            CGFloat x=mcd_preview_center(CGRectGetWidth(b),i!=0);
            CGPoint q=CGPointMake(CGRectGetMinX(b)+x,CGRectGetMidY(r));
            UIView *hit=[w hitTest:q withEvent:nil];
            if (!hit || MCDInside(hit,bar) || MCDInside(hit,parent)) {
                stop(); shown.message=@"未确认弹窗隔离，已取消预览。"; return;
            }
            UIView *visual=[source snapshotViewAfterScreenUpdates:NO];
            if (!visual || visual==source || visual.superview) {
                stop(); shown.message=@"未取得端点视图，已取消预览。"; return;
            }
            visual.center=CGPointMake(x,CGRectGetMidY(r)-CGRectGetMinY(b));
            visual.userInteractionEnabled=NO;
            [mock addSubview:visual];
        }
        [parent insertSubview:mock aboveSubview:bar];
        inactive=[NSNotificationCenter.defaultCenter addObserverForName:UIApplicationWillResignActiveNotification
            object:nil queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note){ stop(); }];
        NSTimeInterval deadline=NSProcessInfo.processInfo.systemUptime+12.0;
        NSTimer *timer=[NSTimer timerWithTimeInterval:0.15 repeats:YES block:^(NSTimer *t){
            UIAlertController *current=weakAlert;
            if (done || !current.presentingViewController || current.isBeingDismissed ||
                current.viewIfLoaded.window!=w || MCDActiveWindow()!=w ||
                w.rootViewController!=root || top.viewIfLoaded.window!=w || bar.superview!=parent ||
                mock.superview!=parent || !CGRectEqualToRect(MCDRect(bar,w),b) ||
                !MCDStillBound(w,bar,row) || NSProcessInfo.processInfo.systemUptime>=deadline) {
                [t invalidate]; stop();
                if (current.presentingViewController && !current.isBeingDismissed)
                    current.message=@"均分预览已结束。";
            }
        }];
        [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
    }];
}
static void MCDScan(UIWindow *expected, NSUInteger retries) {
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDPresenter(w);
    if (w && w!=expected) return;
    if (!top) {
        if (retries) dispatch_after(dispatch_time(DISPATCH_TIME_NOW,1*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDScan(expected,retries-1); });
        return;
    }
    BOOL home=MCDAtHome(w);
    NSMutableString *report=[NSMutableString stringWithFormat:@"UI实验6：首页标记%@。",home?@"有":@"未确认"];
    NSArray<UIView *> *row=MCDVerifiedRow(w,YES,report);
    UIViewController *originalRoot=w.rootViewController;
    UIView *bar=row.firstObject.superview;
    BOOL ready=home && row!=nil;
    BOOL allowed=ready && MCDSessionAllowed(w,row,[NSMutableArray array],report);
    NSString *diagnostic=[report copy];
    NSString *message=ready?(allowed ?
        @"原位模式保留首页和我的，中央不响应普通触摸。离开首页或切到后台恢复。均分仅为限时预览。" :
        @"当前触摸条件未通过，原位模式已停用。可以查看均分预览或复制诊断。") :
        (home?@"底栏结构或触达检查未通过，未修改。可复制诊断。":@"请停在首页顶部，确认麦乐送与到店取餐可见后重新扫描。");
    UIAlertController *a=[UIAlertController alertControllerWithTitle:ready?@"麦当劳 UI 实验 6：已识别":@"麦当劳 UI 实验 6：诊断"
        message:message preferredStyle:UIAlertControllerStyleAlert];
    if (ready) {
        void (^apply)(BOOL)=^(BOOL session){
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(0.65*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
                if (MCDActiveWindow()!=w || MCDPresenter(w)!=top || w.rootViewController!=originalRoot) return;
                NSArray<UIView *> *live=MCDVerifiedRow(w,YES,nil);
                if (!mcd_target_unchanged(row.count,live.count,MCDSameItems(row,live),
                                          bar==live.firstObject.superview,MCDAtHome(w))) {
                    MCDStopped(w,top,@"首页、底栏或命中位置已变化，未修改。"); return;
                }
                if (session) MCDSession(w,top,live);
                else MCDPreview(w,top,live);
            });
        };
        if (allowed) [a addAction:[UIAlertAction actionWithTitle:@"本次首页原位精简" style:UIAlertActionStyleDefault
            handler:^(__unused UIAlertAction *act){ apply(YES); }]];
        [a addAction:[UIAlertAction actionWithTitle:@"均分视觉预览（12 秒）" style:UIAlertActionStyleDefault
            handler:^(__unused UIAlertAction *act){ apply(NO); }]];
    } else {
        [a addAction:[UIAlertAction actionWithTitle:@"5 秒后重新扫描" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ MCDAfterScan(w,5); }]];
    }
    [a addAction:[UIAlertAction actionWithTitle:@"复制诊断（不修改）" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ UIPasteboard.generalPasteboard.string=diagnostic; }]];
    [a addAction:[UIAlertAction actionWithTitle:@"不修改" style:UIAlertActionStyleCancel handler:nil]];
    [top presentViewController:a animated:YES completion:nil];
}
static void MCDSchedule(void) {
    if (!mcd_queue_prompt(&MCDPrompt)) return;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if (mcd_begin_prompt(&MCDPrompt)) MCDReady();
    });
}
static void MCDReady(void) {
    // Arm one bounded retry even if UIKit never calls the presentation completion.
    MCDSchedule();
    UIAlertController *pending=MCDPendingPrompt;
    if (pending && (pending.isBeingPresented || pending.presentingViewController ||
                    pending.viewIfLoaded.window)) return;
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDPresenter(w);
    if (!top) return;
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 6：注入成功"
        message:@"停在首页顶部，等页面加载完成。扫描不改界面，可选择原位精简或均分预览。"
        preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"5 秒后扫描" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ mcd_prompt_visible(&MCDPrompt,true); MCDAfterScan(w,5); }]];
    [a addAction:[UIAlertAction actionWithTitle:@"15 秒后扫描" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ mcd_prompt_visible(&MCDPrompt,true); MCDAfterScan(w,15); }]];
    [a addAction:[UIAlertAction actionWithTitle:@"不修改" style:UIAlertActionStyleCancel handler:^(__unused UIAlertAction *act){ mcd_prompt_visible(&MCDPrompt,true); }]];
    MCDPendingPrompt=a;
    [top presentViewController:a animated:YES completion:^{
        mcd_prompt_visible(&MCDPrompt,a.presentingViewController!=nil && a.viewIfLoaded.window==w);
    }];
}
__attribute__((constructor)) static void MCDStart(void) {
    @autoreleasepool {
        NSString *bundle=NSBundle.mainBundle.bundleIdentifier;
        NSString *version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
        NSString *build=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
        if (![bundle isEqualToString:@MCD_TARGET_BUNDLE_ID] || ![version isEqualToString:@MCD_TARGET_VERSION] || ![build isEqualToString:@MCD_TARGET_BUILD]) return;
        dispatch_async(dispatch_get_main_queue(), ^{
            MCDObserver=[NSNotificationCenter.defaultCenter addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note) {
                MCDSchedule();
            }];
            MCDSchedule();
        });
    }
}
