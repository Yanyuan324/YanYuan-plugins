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

static void (^MCDUndo)(void);
static BOOL MCDSkipText(UIView *v);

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
    if ([v isKindOfClass:UIButton.class]) return ((UIButton *)v).currentTitle;
    return nil;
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
static void MCDHomeMarkers(UIView *v, UIWindow *w, unsigned *mask, NSUInteger *budget, NSUInteger depth, BOOL sample) {
    if (!v || !*budget || depth>24 || *mask==3 || MCDSkipText(v) || !MCDLive(v,w)) return;
    --*budget;
    CGRect area=MCDRect(v,w);
    if (!CGRectIntersectsRect(area,w.bounds) || CGRectGetMinY(area)>CGRectGetHeight(w.bounds)*0.7) return;
    NSString *s=MCDTitle(v);
    unsigned flag=[s isEqualToString:@"麦乐送"]?1:([s isEqualToString:@"到店取餐"]?2:0);
    if (flag) {
        CGRect r=MCDRect(v,w);
        if (CGRectGetMidY(r)<CGRectGetMinY(w.bounds)+CGRectGetHeight(w.bounds)*0.7 && CGRectIntersectsRect(r,w.bounds) && (!sample || MCDVisibleLabel(v,w))) {
            *mask|=flag;
        }
    }
    for (UIView *child in v.subviews) MCDHomeMarkers(child,w,mask,budget,depth+1,sample);
}
static BOOL MCDHomeState(UIWindow *w, UIViewController *top, BOOL sample) {
    unsigned mask=0; NSUInteger budget=6000;
    MCDHomeMarkers(top.viewIfLoaded,w,&mask,&budget,0,sample);
    return mask==3;
}
static BOOL MCDAtHome(UIWindow *w, UIViewController *top) { return MCDHomeState(w,top,YES); }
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
    if (!selected || !bar.items.count || index!=0) ok=NO;
    [info appendFormat:@"\n系统选中项%@。",!selected?@"未知":index==0?@"为首项":@"不是首项"];
    if (!mcd_at_home_row(kinds,n,selected!=nil,index)) {
        [info appendString:@"标签顺序或选中项不符。"]; return nil;
    }
    return ok?[row copy]:nil;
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
    return selected && mcd_at_home_row(kinds,row.count,true,
        selected && bar.items.count?[bar.items indexOfObjectIdenticalTo:selected]:NSNotFound);
}

// A separate, non-navigable mock-up using only two in-memory UIKit views.
// The underlying bar, its items, masks, frames and handlers are never changed.
static void MCDPreview(UIWindow *w, UIViewController *top, NSArray<UIView *> *row) {
    UITabBar *bar=(UITabBar *)row.firstObject.superview;
    UIView *parent=bar.superview;
    UIViewController *root=w.rootViewController;
    __block UIView *mock=nil;
    __block id inactive=nil;
    __block BOOL done=NO;
    void (^stop)(void)=^{
        if (done) return;
        done=YES; MCDUndo=nil;
        [mock removeFromSuperview]; mock=nil;
        if (inactive) { [NSNotificationCenter.defaultCenter removeObserver:inactive]; inactive=nil; }
    };
    UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 8：均分预览"
        message:@"仅看布局，不可点击。关闭或约 12 秒后恢复原状。"
        preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"恢复并关闭" style:UIAlertActionStyleCancel
        handler:^(__unused UIAlertAction *act){ stop(); }]];
    __weak UIAlertController *weakAlert=alert;
    MCDUndo=[stop copy];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(3*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
        if (!done && !mock) stop();
    });
    [top presentViewController:alert animated:YES completion:^{
        UIAlertController *shown=weakAlert;
        if (done || !shown.presentingViewController || shown.viewIfLoaded.window!=w ||
            MCDActiveWindow()!=w || w.rootViewController!=root || top.viewIfLoaded.window!=w ||
            parent!=bar.superview || bar!=row.firstObject.superview || MCDTop(root)!=shown ||
            !MCDSameItems(row,MCDVerifiedRow(w,NO,nil)) || !MCDHomeState(w,top,NO)) {
            stop(); shown.message=@"页面或底栏已变化，未应用预览。"; return;
        }
        CGRect b=MCDRect(bar,w);
        mock=[[UIView alloc] initWithFrame:[parent convertRect:b fromView:w]];
        mock.backgroundColor=UIColor.systemBackgroundColor;
        mock.opaque=YES; mock.userInteractionEnabled=NO;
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
                MCDTop(root)!=current || current.viewIfLoaded.window!=w || MCDActiveWindow()!=w ||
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

// Foreground-only polling. No method hooks, gesture installation or data-source changes.
static MCDRequest MCDJob;
static NSString *MCDLastReport;
static __weak UIWindow *MCDJobWindow;
static __weak UIViewController *MCDSettingsOrigin, *MCDPriorTop, *MCDBoundTop;
static __weak UIView *MCDPriorBar;
static NSArray<UIView *> *MCDPriorRow;
static UIButton *MCDHeaderButton;
static NSTimer *MCDWatcher;
static __weak UIAlertController *MCDMenu;
static void MCDOpen(id sender);
@interface MCDLab8Entry : NSObject
- (void)open:(id)sender;
@end
@implementation MCDLab8Entry
- (void)open:(id)sender { MCDOpen(sender); }
@end
static MCDLab8Entry *MCDTarget;

static void MCDForgetCandidate(void) {
    MCDPriorRow=nil; MCDPriorBar=nil; MCDPriorTop=nil; MCDJob.candidate=false;
}
static void MCDCancel(void) {
    MCDJob=(MCDRequest){0}; MCDJobWindow=nil; MCDSettingsOrigin=nil;
    MCDForgetCandidate();
    if (MCDUndo) MCDUndo();
}
static void MCDDetach(void) {
    [MCDHeaderButton removeFromSuperview];
    MCDHeaderButton=nil; MCDBoundTop=nil;
}
static UIViewController *MCDPage(UIWindow *w) {
    UIViewController *top=MCDTop(w.rootViewController);
    if (!w || !top || [top isKindOfClass:UIAlertController.class] ||
        top.viewIfLoaded.window!=w || top.presentedViewController) return nil;
    for (UIViewController *p=top;p;p=p.parentViewController)
        if (p.isBeingPresented || p.isBeingDismissed || p.isMovingFromParentViewController ||
            p.isMovingToParentViewController || p.transitionCoordinator) return nil;
    return top;
}
// Read only the exact title and seven known menu labels. Labels need not be
// individually touchable: the real app may route row taps through its container.
static BOOL MCDSkipText(UIView *v) {
    return [v isKindOfClass:UITextField.class] || [v isKindOfClass:UITextView.class] ||
           [v isKindOfClass:UISearchBar.class];
}
static BOOL MCDLabelOnscreen(UIView *v, UIWindow *w) {
    if (!MCDLive(v,w)) return NO;
    CGRect r=MCDRect(v,w);
    if (CGRectIsEmpty(r) || !CGRectContainsRect(w.bounds,r)) return NO;
    for (UIView *p=v.superview;p && p!=w;p=p.superview)
        if (p.clipsToBounds && !CGRectContainsRect(CGRectInset(MCDRect(p,w),-1,-1),r)) return NO;
    return YES;
}
static UILabel *MCDHeader(UIView *v, UIWindow *w, CGRect band, NSUInteger *left, unsigned d) {
    if (!*left || d>16 || !MCDLive(v,w) || MCDSkipText(v)) return nil;
    --*left;
    CGRect r=MCDRect(v,w);
    if (!CGRectIntersectsRect(r,band)) return nil;
    if ([v isKindOfClass:UILabel.class] && CGRectContainsPoint(band,CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r))) &&
        CGRectGetHeight(r)<=52 && [((UILabel *)v).text isEqualToString:@"设置"] &&
        MCDLabelOnscreen(v,w)) return (UILabel *)v;
    for (UIView *child in v.subviews.reverseObjectEnumerator) {
        if (!*left) break;
        UILabel *t=MCDHeader(child,w,band,left,d+1);
        if (t) return t;
    }
    return nil;
}
static void MCDMarkers(UIView *v, UIWindow *w, CGFloat below, unsigned *mask,
                       CGFloat *ys, CGRect *last, BOOL *duplicate, NSUInteger *left, unsigned d) {
    if (!*left || *duplicate || d>24 || !MCDLive(v,w) || MCDSkipText(v) || v==MCDHeaderButton) return;
    --*left;
    CGRect r=MCDRect(v,w);
    if (!CGRectIntersectsRect(w.bounds,r) || CGRectGetMaxY(r)<=below ||
        CGRectGetMinX(r)>CGRectGetWidth(w.bounds)*0.48) return;
    if (([v isKindOfClass:UILabel.class] || [v isKindOfClass:UIButton.class]) &&
        CGRectGetMidY(r)>below && CGRectGetMinX(r)<CGRectGetWidth(w.bounds)*0.20 &&
        MCDLabelOnscreen(v,w)) {
        NSString *s=MCDTitle(v);
        unsigned bit=s.length<=12?mcd_settings_label(s.UTF8String):0;
        if (bit) {
            for (unsigned i=0;i<MCD_SETTINGS_COUNT;i++) if (bit==(1u<<i)) {
                if (*mask&bit) {
                    // A button's title label may duplicate its own title at the same position.
                    if (fabs(ys[i]-CGRectGetMidY(r))>2) *duplicate=YES;
                } else {
                    ys[i]=CGRectGetMidY(r); *mask|=bit;
                    if (i==MCD_SETTINGS_COUNT-1) *last=r;
                }
            }
        }
    }
    for (UIView *child in v.subviews) {
        if (!*left || *duplicate) break;
        MCDMarkers(child,w,below,mask,ys,last,duplicate,left,d+1);
    }
}
// The screenshot has a large blank field under the "关于麦当劳APP" row.
// Reject a candidate intersecting an actual label, image, control, cell or
// decorated leaf view. Plain container views are not treated as content.
static BOOL MCDTapGesture(UIView *v);
static BOOL MCDContentInSlot(UIView *v, UIWindow *w, CGRect q, NSUInteger *budget, unsigned depth) {
    if (!v || v==MCDHeaderButton || !MCDLive(v,w)) return NO;
    if (!*budget || depth>24) return YES;
    --*budget;
    CGRect r=MCDRect(v,w);
    if (!CGRectIntersectsRect(r,q)) return NO;
    if ([v isKindOfClass:UILabel.class] || [v isKindOfClass:UIControl.class] ||
        [v isKindOfClass:UIImageView.class] || [v isKindOfClass:UITableViewCell.class] ||
        [v isKindOfClass:UICollectionViewCell.class] || MCDSkipText(v) ||
        (v.subviews.count==0 && v.layer.contents) ||
        (MCDTapGesture(v) && (CGRectContainsRect(q,r) || !v.subviews.count))) return YES;
    for (UIView *child in v.subviews)
        if (MCDContentInSlot(child,w,q,budget,depth+1)) return YES;
    return NO;
}
static BOOL MCDTapGesture(UIView *v) {
    for (UIGestureRecognizer *g in v.gestureRecognizers)
        if (g.enabled && ([g isKindOfClass:UITapGestureRecognizer.class] ||
                          [g isKindOfClass:UILongPressGestureRecognizer.class])) return YES;
    return NO;
}
static BOOL MCDSlotSamples(UIView *host, UIWindow *w, CGRect q) {
    // Inspect the original hierarchy, not the button we are revalidating.
    UIButton *own=MCDHeaderButton.superview==host?MCDHeaderButton:nil;
    BOOL old=own.userInteractionEnabled;
    own.userInteractionEnabled=NO;
    BOOL safe=YES;
    UIView *base=nil;
    for (unsigned i=0;safe && i<3;i++) for (unsigned j=0;safe && j<3;j++) {
        CGPoint p=CGPointMake(CGRectGetMinX(q)+4+(CGRectGetWidth(q)-8)*i/2,
                              CGRectGetMinY(q)+4+(CGRectGetHeight(q)-8)*j/2);
        UIView *hit=[w hitTest:p withEvent:nil];
        if (!hit || !MCDInside(hit,host) || MCDSkipText(hit) ||
            [hit isKindOfClass:UIControl.class] || MCDTapGesture(hit)) { safe=NO; break; }
        for (UIView *a=hit;a && a!=host;a=a.superview)
            if ([a isKindOfClass:UIControl.class] || [a isKindOfClass:UITableViewCell.class] ||
                [a isKindOfClass:UICollectionViewCell.class] || MCDTapGesture(a)) { safe=NO; break; }
        if (base && base!=hit) safe=NO;
        base=hit;
    }
    own.userInteractionEnabled=old;
    return safe && base!=nil;
}
static BOOL MCDBlankRow(UIView *host, UIWindow *w, CGRect last, CGRect *slot) {
    if (!host || !host.userInteractionEnabled || CGRectIsNull(last) ||
        !CGAffineTransformIsIdentity(host.transform)) return NO;
    CGRect bounds=MCDRect(host,w);
    CGFloat screenWidth=CGRectGetWidth(w.bounds);
    CGFloat left=CGRectGetMinX(w.bounds)+20;
    CGFloat bottom=CGRectGetMaxY(w.bounds)-w.safeAreaInsets.bottom;
    if (screenWidth<240) return NO;
    // If the first candidate overlaps a tall original row, try two lower
    // candidates; every slot must independently pass the same safe checks.
    const CGFloat gaps[]={26,42,58};
    for (unsigned k=0;k<3;k++) {
        CGRect q=CGRectMake(left,ceil(CGRectGetMaxY(last)+gaps[k]),screenWidth-40,52);
        if (!mcd_settings_slot(CGRectGetMaxY(last),CGRectGetMinY(q),CGRectGetHeight(q),bottom) ||
            !CGRectContainsRect(bounds,q) || !CGRectContainsRect(w.bounds,q)) continue;
        NSUInteger budget=1200;
        if (MCDContentInSlot(host,w,q,&budget,0) || !budget || !MCDSlotSamples(host,w,q)) continue;
        *slot=[host convertRect:q fromView:w];
        return YES;
    }
    return NO;
}
static MCDEntry MCDDetect(UIWindow *w, UIViewController *top, UIView **host, CGRect *slot, BOOL *settings) {
    *settings=NO;
    if (!top || !w || !MCDLive(top.viewIfLoaded,w)) return MCD_NO_ENTRY;
    // Native navigation title if available, otherwise a visible centered label
    // in the top safe-area band. Noninteractive title labels are acceptable.
    UINavigationController *nav=top.navigationController;
    UINavigationBar *bar=nav.navigationBar;
    CGFloat safeTop=w.safeAreaInsets.top, below=0;
    BOOL titleOK=nav && !nav.navigationBarHidden && MCDLive(bar,w) &&
        nav.topViewController==top && bar.topItem==top.navigationItem &&
        [top.navigationItem.title isEqualToString:@"设置"];
    if (titleOK) below=CGRectGetMaxY(MCDRect(bar,w));
    else {
        NSUInteger limit=500;
        CGRect zone=CGRectMake(CGRectGetMidX(w.bounds)-66,safeTop-4,132,78);
        UILabel *label=MCDHeader(w,w,zone,&limit,0);
        if (!label) return MCD_NO_ENTRY;
        titleOK=YES;
        below=CGRectGetMaxY(MCDRect(label,w));
    }
    unsigned mask=0; CGFloat ys[MCD_SETTINGS_COUNT]={0}; NSUInteger budget=1800;
    CGRect last=CGRectNull; BOOL duplicate=NO;
    MCDMarkers(top.viewIfLoaded,w,below,&mask,ys,&last,&duplicate,&budget,0);
    if (!budget || duplicate || !mcd_settings_match(titleOK,mask) ||
        !mcd_settings_order(ys,below-12,CGRectGetMaxY(w.bounds)-w.safeAreaInsets.bottom)) {
        static __weak UIViewController *reported;
        if (reported!=top) {
            reported=top;
            NSLog(@"[MCD_UI8] 识别设置标题；固定菜单掩码%u，重复%d，扫描预算%lu。",mask,duplicate,(unsigned long)budget);
        }
        return MCD_NO_ENTRY;
    }
    *settings=YES;
    *host=top.viewIfLoaded;
    return mcd_entry(true,MCDBlankRow(*host,w,last,slot));
}
static void MCDInstall(UIViewController *top, MCDEntry mode, UIView *host, CGRect slot) {
    if (MCDBoundTop==top && mode==MCD_CUSTOM_ENTRY && MCDHeaderButton.superview==host &&
        CGRectEqualToRect(MCDHeaderButton.frame,slot)) return;
    MCDDetach();
    if (mode!=MCD_CUSTOM_ENTRY || !host) return;
    UIButton *b=[UIButton buttonWithType:UIButtonTypeSystem];
    [b setTitle:@"界面精简  ›" forState:UIControlStateNormal];
    b.contentHorizontalAlignment=UIControlContentHorizontalAlignmentLeft;
    b.titleLabel.font=[UIFont systemFontOfSize:17 weight:UIFontWeightMedium];
    b.accessibilityLabel=@"界面精简";
    [b addTarget:MCDTarget action:@selector(open:) forControlEvents:UIControlEventTouchUpInside];
    b.frame=slot; MCDHeaderButton=b; MCDBoundTop=top;
    [host addSubview:b];
}
// Record only an actual UIKit class or a fixed safe category. Never emit
// controller names, item titles, gesture targets or arbitrary app class names.
static NSString *MCDHit(UIView *hit, UITabBar *bar) {
    if (!MCDInside(hit,bar)) return @"栏外";
    NSString *name=NSStringFromClass(hit.class);
    BOOL system=[NSBundle bundleForClass:hit.class]==[NSBundle bundleForClass:UIView.class];
    if (!system || name.length>64 || !([name hasPrefix:@"UI"] || [name hasPrefix:@"_UI"]))
        name=mcd_item_class(name.UTF8String)?@"MCDTabItemView":@"其他视图";
    NSString *kind=@"非控件";
    for (UIView *p=hit;p && p!=bar;p=p.superview) {
        if ([p isKindOfClass:UIControl.class]) {
            kind=p==hit?@"控件":@"上层控件"; break;
        }
    }
    return [NSString stringWithFormat:@"%@·%@",name,kind];
}
static NSString *MCDMapping(UIViewController *top, UITabBar *bar, NSUInteger n) {
    UITabBarController *tabs=top.tabBarController;
    if (!tabs || !tabs.isViewLoaded || tabs.tabBar!=bar) return @"未确认同一系统栏";
    NSArray<UIViewController *> *controllers=tabs.viewControllers;
    NSArray<UITabBarItem *> *items=bar.items;
    if (controllers.count!=n || items.count!=n) return @"数量不一致";
    for (NSUInteger i=0;i<n;i++) {
        if (controllers[i].tabBarItem!=items[i]) return @"按序对象不符";
        if ([controllers indexOfObjectIdenticalTo:controllers[i]]!=i ||
            [items indexOfObjectIdenticalTo:items[i]]!=i) return @"对象重复";
    }
    if (tabs.selectedIndex!=0 || tabs.selectedViewController!=controllers.firstObject ||
        bar.selectedItem!=items.firstObject) return @"首项状态不符";
    return @"按序一一对应，首项选中";
}
static NSString *MCDDetails(UIWindow *w, UIViewController *top, NSArray<UIView *> *row) {
    UITabBar *bar=(UITabBar *)row.firstObject.superview;
    NSMutableString *s=[NSMutableString stringWithFormat:@"系统项与控制器%@。\n启用手势 栏%lu，上层%lu（含窗口）。",
        MCDMapping(top,bar,row.count),(unsigned long)MCDGestures(bar),(unsigned long)MCDSharedGestures(bar)];
    CGRect b=MCDRect(bar,w);
    CGFloat y=CGRectGetMidY(MCDRect(row.firstObject,w));
    for (UIView *v in row) {
        CGRect f=MCDRect(v,w);
        UIView *hit=[w hitTest:CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f)) withEvent:nil];
        [s appendFormat:@"\n%@  %@",MCDLabelName(MCDItemLabel(v,w)),MCDHit(hit,bar)];
    }
    for (unsigned i=0;i<2;i++) {
        CGFloat x=CGRectGetMinX(b)+mcd_preview_center(CGRectGetWidth(b),i!=0);
        [s appendFormat:@"\n%@  %@",i?@"3/4":@"1/4",MCDHit([w hitTest:CGPointMake(x,y) withEvent:nil],bar)];
    }
    [s appendString:@"\n控件指 UIControl。命中与映射不证明点击归属。"];
    return [s copy];
}

static void MCDRequestHome(MCDMode mode, UIWindow *w, UIViewController *origin) {
    if (!origin || !w || MCDActiveWindow()!=w || origin.viewIfLoaded.window!=w ||
        UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) return;
    MCDCancel();
    MCDJobWindow=w; MCDSettingsOrigin=origin;
    mcd_arm(&MCDJob,mode,NSProcessInfo.processInfo.systemUptime);
    MCDLastReport=nil;
}
static void MCDOpen(id sender) {
    if (!sender || MCDMenu.presentingViewController || MCDUndo) return;
    UIWindow *w=MCDActiveWindow();
    UIViewController *top=MCDPage(w);
    if (!top || top!=MCDBoundTop) { MCDDetach(); return; }
    UIView *host=nil; CGRect slot=CGRectZero; BOOL settings=NO;
    MCDEntry mode=MCDDetect(w,top,&host,&slot,&settings);
    BOOL custom=mode==MCD_CUSTOM_ENTRY && sender==MCDHeaderButton &&
        MCDHeaderButton.superview==host && CGRectEqualToRect(MCDHeaderButton.frame,slot);
    if (!settings || !custom) { MCDDetach(); return; }
    MCDForgetCandidate();
    NSString *status=MCDLastReport ?: @"暂无诊断";
    if (mcd_pending(&MCDJob,NSProcessInfo.processInfo.systemUptime))
        status=MCDJob.mode==MCD_READ?@"已预约首页诊断":@"已预约均分预览";
    NSString *message=[NSString stringWithFormat:
        @"预约后请在 45 秒内回到首页顶部，停留约 3 秒。再来这里查看诊断。均分仅预览，不可点击。\n\n%@",status];
    UIAlertController *menu=[UIAlertController alertControllerWithTitle:@"界面精简 · 实验 8"
        message:message preferredStyle:UIAlertControllerStyleAlert];
    __weak UIWindow *window=w;
    __weak UIViewController *origin=top;
    [menu addAction:[UIAlertAction actionWithTitle:@"预约首页诊断" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *a){ MCDRequestHome(MCD_READ,window,origin); }]];
    [menu addAction:[UIAlertAction actionWithTitle:@"预约均分视觉预览（12 秒）" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *a){ MCDRequestHome(MCD_PREVIEW,window,origin); }]];
    if (MCDLastReport.length)
        [menu addAction:[UIAlertAction actionWithTitle:@"复制上次诊断" style:UIAlertActionStyleDefault
            handler:^(__unused UIAlertAction *a){
                NSString *report=MCDLastReport;
                if (report.length) [UIPasteboard.generalPasteboard setItems:@[@{@"public.utf8-plain-text":report}]
                    options:@{UIPasteboardOptionLocalOnly:@YES,
                              UIPasteboardOptionExpirationDate:[NSDate dateWithTimeIntervalSinceNow:180]}];
            }]];
    [menu addAction:[UIAlertAction actionWithTitle:@"还原并取消预约" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *a){ MCDCancel(); MCDLastReport=@"已取消，未保留实验布局。"; }]];
    [menu addAction:[UIAlertAction actionWithTitle:@"关闭" style:UIAlertActionStyleCancel handler:nil]];
    MCDMenu=menu;
    [top presentViewController:menu animated:YES completion:nil];
}

static void MCDTick(void) {
    if (UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) return;
    double now=NSProcessInfo.processInfo.systemUptime;
    UIWindow *w=MCDActiveWindow();
    if (MCDJob.mode!=MCD_IDLE && (!w || w!=MCDJobWindow || !mcd_pending(&MCDJob,now))) {
        MCDLastReport=(!w || w!=MCDJobWindow)?@"窗口变化，预约已取消。":@"未在时限内确认首页和底栏，请重新预约。";
        MCDCancel();
    }
    if (MCDMenu.presentingViewController || MCDUndo) { MCDForgetCandidate(); return; }
    UIViewController *top=MCDPage(w);
    UIView *host=nil; CGRect slot=CGRectZero; BOOL settings=NO;
    MCDEntry entry=MCDDetect(w,top,&host,&slot,&settings);
    if (settings) {
        MCDForgetCandidate();
        if (entry==MCD_NO_ENTRY) {
            static __weak UIViewController *reported;
            if (reported!=top) {
                reported=top;
                NSLog(@"[MCD_UI8] 已确认设置页，但关于项下方的空白区域未通过安全检查。");
            }
        }
        MCDInstall(top,entry,host,slot);
        return;
    }
    if (MCDBoundTop || MCDHeaderButton) MCDDetach();
    if (MCDJob.mode==MCD_IDLE) return;
    NSArray<UIView *> *row=nil;
    UITabBar *bar=nil;
    // Do not scan page labels until the system bar reports its first tab.
    if (top && top!=MCDSettingsOrigin && MCDPresenter(w)==top &&
        (!top.tabBarController || top.tabBarController.selectedIndex==0)) {
        row=MCDVerifiedRow(w,YES,nil);
        bar=(UITabBar *)row.firstObject.superview;
        if (!bar.items.count || bar.selectedItem!=bar.items.firstObject ||
            !MCDAtHome(w,top)) row=nil;
    }
    BOOL same=row && top==MCDPriorTop && bar==MCDPriorBar && MCDSameItems(MCDPriorRow,row);
    MCDMode run=mcd_step(&MCDJob,now,w==MCDJobWindow,settings,row!=nil,same);
    if (!row) { MCDForgetCandidate(); return; }
    if (run==MCD_IDLE) { MCDPriorTop=top; MCDPriorBar=bar; MCDPriorRow=row; return; }
    MCDCancel();
    if (MCDActiveWindow()!=w || MCDPresenter(w)!=top || !MCDStillBound(w,bar,row)) {
        MCDLastReport=@"页面变化，已取消。"; return;
    }
    if (run==MCD_READ) MCDLastReport=MCDDetails(w,top,row);
    if (run==MCD_PREVIEW) {
        MCDLastReport=@"已请求限时预览，只有弹窗显示时才会展示布局。";
        MCDPreview(w,top,row);
    }
}
static void MCDResume(void) {
    if (MCDWatcher || UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) return;
    if (!MCDTarget) {
        MCDTarget=[MCDLab8Entry new];
        NSLog(@"[MCD_UI8] 已启用设置页识别。若无入口，请核对七项菜单和底部空白。");
    }
    MCDWatcher=[NSTimer scheduledTimerWithTimeInterval:1.25 repeats:YES block:^(__unused NSTimer *t){ MCDTick(); }];
}
static void MCDPause(void) {
    [MCDWatcher invalidate]; MCDWatcher=nil;
    if (MCDJob.mode!=MCD_IDLE) MCDLastReport=@"离开前台，预约已取消。";
    MCDCancel(); MCDDetach();
}

__attribute__((constructor)) static void MCDStart(void) {
    @autoreleasepool {
        NSString *bundle=NSBundle.mainBundle.bundleIdentifier;
        NSString *version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
        NSString *build=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
        if (![bundle isEqualToString:@MCD_TARGET_BUNDLE_ID] || ![version isEqualToString:@MCD_TARGET_VERSION] || ![build isEqualToString:@MCD_TARGET_BUILD]) return;
        dispatch_async(dispatch_get_main_queue(), ^{
            NSNotificationCenter *center=NSNotificationCenter.defaultCenter;
            [center addObserverForName:UIApplicationDidBecomeActiveNotification object:nil
                queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note){ MCDResume(); }];
            [center addObserverForName:UIApplicationWillResignActiveNotification object:nil
                queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note){ MCDPause(); }];
            MCDResume();
        });
    }
}
