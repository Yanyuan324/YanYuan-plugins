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
    UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 7：均分预览"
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
static __weak UINavigationItem *MCDBoundItem;
static UIBarButtonItem *MCDNativeButton;
static UIButton *MCDHeaderButton;
static NSTimer *MCDWatcher;
static __weak UIAlertController *MCDMenu;
static void MCDOpen(id sender);
@interface MCDLab7Entry : NSObject
- (void)open:(id)sender;
@end
@implementation MCDLab7Entry
- (void)open:(id)sender { MCDOpen(sender); }
@end
static MCDLab7Entry *MCDTarget;

static void MCDForgetCandidate(void) {
    MCDPriorRow=nil; MCDPriorBar=nil; MCDPriorTop=nil; MCDJob.candidate=false;
}
static void MCDCancel(void) {
    MCDJob=(MCDRequest){0}; MCDJobWindow=nil; MCDSettingsOrigin=nil;
    MCDForgetCandidate();
    if (MCDUndo) MCDUndo();
}
static void MCDDetach(void) {
    UINavigationItem *item=MCDBoundItem;
    if (item && MCDNativeButton) {
        NSArray *items=item.rightBarButtonItems;
        if ([items indexOfObjectIdenticalTo:MCDNativeButton]!=NSNotFound && items.count) {
            NSMutableArray *kept=[items mutableCopy];
            [kept removeObjectIdenticalTo:MCDNativeButton];
            item.rightBarButtonItems=kept.count?kept:nil;
        } else if (!items.count && item.rightBarButtonItem==MCDNativeButton) {
            item.rightBarButtonItem=nil;
        }
    }
    [MCDHeaderButton removeFromSuperview];
    MCDHeaderButton=nil; MCDNativeButton=nil; MCDBoundItem=nil; MCDBoundTop=nil;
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
// For custom headers inspect only a narrow, centered title band. Never read
// accessibility values, text fields, right-side detail values or cell models.
static BOOL MCDSkipText(UIView *v) {
    return [v isKindOfClass:UITextField.class] || [v isKindOfClass:UITextView.class] ||
           [v isKindOfClass:UISearchBar.class];
}
static UILabel *MCDHeader(UIView *v, UIWindow *w, CGRect band, NSUInteger *left, unsigned d) {
    if (!*left || d>10 || !MCDLive(v,w) || MCDSkipText(v)) return nil;
    --*left;
    CGRect r=MCDRect(v,w);
    if (!CGRectIntersectsRect(r,band)) return nil;
    if ([v isKindOfClass:UILabel.class] && CGRectContainsPoint(band,CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r))) &&
        CGRectGetWidth(r)<=180 && CGRectGetHeight(r)<=52 && [((UILabel *)v).text isEqualToString:@"设置"] && MCDVisibleLabel(v,w)) return (UILabel *)v;
    for (UIView *child in v.subviews.reverseObjectEnumerator) {
        if (!*left) break;
        UILabel *t=MCDHeader(child,w,band,left,d+1);
        if (t) return t;
    }
    return nil;
}
static void MCDMarkers(UIView *v, UIWindow *w, CGFloat below, unsigned *mask,
                       CGFloat *ys, NSUInteger *left, unsigned d) {
    if (!*left || d>20 || mcd_settings_match(true,*mask) || !MCDLive(v,w) || MCDSkipText(v)) return;
    --*left;
    CGRect r=MCDRect(v,w);
    if (!CGRectIntersectsRect(w.bounds,r) || CGRectGetMaxY(r)<=below ||
        CGRectGetMinX(r)>CGRectGetWidth(w.bounds)*0.48) return;
    if ([v isKindOfClass:UILabel.class] && CGRectGetMidY(r)>below) {
        NSString *s=((UILabel *)v).text;
        unsigned bit=s.length<=12?mcd_settings_label(s.UTF8String):0;
        if (bit && !(*mask&bit) && MCDVisibleLabel(v,w)) {
            BOOL distinct=YES;
            for (unsigned i=0;i<MCD_SETTINGS_COUNT;i++)
                if ((*mask&(1u<<i)) && fabs(ys[i]-CGRectGetMidY(r))<18) distinct=NO;
            if (distinct) {
                for (unsigned i=0;i<MCD_SETTINGS_COUNT;i++) if (bit==(1u<<i)) ys[i]=CGRectGetMidY(r);
                *mask|=bit;
            }
        }
    }
    for (UIView *child in v.subviews) {
        if (!*left || mcd_settings_match(true,*mask)) break;
        MCDMarkers(child,w,below,mask,ys,left,d+1);
    }
}
static BOOL MCDBlankHeader(UILabel *title, UIWindow *w, UIView **host, CGRect *slot) {
    UIView *box=title.superview;
    if (![box isMemberOfClass:UIView.class] || !box.userInteractionEnabled ||
        box.gestureRecognizers.count || box.layer.contents || !CGAffineTransformIsIdentity(box.transform)) return NO;
    CGRect r=MCDRect(box,w);
    if (CGRectGetWidth(r)<CGRectGetWidth(w.bounds)*0.92 || CGRectGetHeight(r)<44 ||
        CGRectGetHeight(r)>110 || CGRectGetMaxY(r)>w.safeAreaInsets.top+72) return NO;
    CGRect q=CGRectMake(CGRectGetMaxX(r)-98,CGRectGetMidY(MCDRect(title,w))-22,86,44);
    if (!CGRectContainsRect(w.bounds,q) || !CGRectContainsRect(r,q) || CGRectGetMinY(q)<w.safeAreaInsets.top-1) return NO;
    BOOL back=NO;
    for (UIView *v in box.subviews) {
        if (v==MCDHeaderButton) continue;
        CGRect f=MCDRect(v,w);
        if (CGRectIntersectsRect(CGRectInset(q,-3,-1),f)) return NO;
        if (MCDLive(v,w) && [v isKindOfClass:UIControl.class] && CGRectGetMaxX(f)<CGRectGetWidth(w.bounds)*0.35 &&
            MCDInside([w hitTest:CGPointMake(CGRectGetMidX(f),CGRectGetMidY(f)) withEvent:nil],v)) back=YES;
    }
    if (!back) return NO;
    for (unsigned i=0;i<3;i++) for (unsigned j=0;j<3;j++) {
        CGPoint p=CGPointMake(CGRectGetMinX(q)+2+41*i,CGRectGetMinY(q)+2+20*j);
        UIView *hit=[w hitTest:p withEvent:nil];
        if (hit!=box && !(MCDHeaderButton.superview==box && MCDInside(hit,MCDHeaderButton))) return NO;
    }
    *host=box; *slot=[box convertRect:q fromView:w]; return YES;
}
static MCDEntry MCDDetect(UIWindow *w, UIViewController *top, UIView **host, CGRect *slot, BOOL *settings) {
    *settings=NO;
    if (!top || !w || !MCDLive(top.viewIfLoaded,w)) return MCD_NO_ENTRY;
    UINavigationController *nav=top.navigationController;
    UINavigationBar *bar=nav.navigationBar;
    BOOL native=nav && !nav.navigationBarHidden && MCDLive(bar,w);
    UILabel *label=nil;
    CGFloat below=0;
    if (native) {
        if (nav.topViewController!=top || bar.topItem!=top.navigationItem ||
            !CGRectIntersectsRect(MCDRect(bar,w),w.bounds)) return MCD_NO_ENTRY;
        UIView *title=top.navigationItem.titleView;
        if (title && !MCDLive(title,w)) return MCD_NO_ENTRY;
        if (title ? !([title isKindOfClass:UILabel.class] && [((UILabel *)title).text isEqualToString:@"设置"])
                  : ![top.navigationItem.title isEqualToString:@"设置"]) return MCD_NO_ENTRY;
        below=CGRectGetMaxY(MCDRect(bar,w));
    } else {
        NSUInteger limit=120;
        CGRect zone=CGRectMake(CGRectGetMidX(w.bounds)-44,w.safeAreaInsets.top,88,58);
        label=MCDHeader(top.viewIfLoaded,w,zone,&limit,0);
        if (!label) return MCD_NO_ENTRY;
        below=CGRectGetMaxY(MCDRect(label,w));
    }
    unsigned mask=0; CGFloat ys[MCD_SETTINGS_COUNT]={0}; NSUInteger budget=650;
    MCDMarkers(top.viewIfLoaded,w,below,&mask,ys,&budget,0);
    if (!mcd_settings_match(true,mask)) {
        static __weak UIViewController *reported;
        if (reported!=top) {
            reported=top;
            NSLog(@"[MCD_UI7] 设置标题已识别，未确认足够的独立菜单行。请滚回顶部。");
        }
        return MCD_NO_ENTRY;
    }
    *settings=YES;
    if (native) {
        UINavigationItem *item=top.navigationItem;
        BOOL empty=!item.rightBarButtonItems.count && !item.rightBarButtonItem;
        BOOL ours=MCDNativeButton && item==MCDBoundItem && item.rightBarButtonItems.count==1 &&
                  item.rightBarButtonItems.firstObject==MCDNativeButton;
        return mcd_entry(true,true,empty || ours,false);
    }
    return mcd_entry(true,false,false,MCDBlankHeader(label,w,host,slot));
}
static void MCDInstall(UIViewController *top, MCDEntry mode, UIView *host, CGRect slot) {
    if (MCDBoundTop==top && mode==MCD_NATIVE_ENTRY && MCDNativeButton &&
        MCDBoundItem==top.navigationItem && MCDBoundItem.rightBarButtonItem==MCDNativeButton) return;
    if (MCDBoundTop==top && mode==MCD_CUSTOM_ENTRY && MCDHeaderButton.superview==host &&
        CGRectEqualToRect(MCDHeaderButton.frame,slot)) return;
    MCDDetach();
    if (mode==MCD_NATIVE_ENTRY) {
        UINavigationItem *nav=top.navigationItem;
        if (nav.rightBarButtonItems.count || nav.rightBarButtonItem) return;
        MCDNativeButton=[[UIBarButtonItem alloc] initWithTitle:@"界面精简" style:UIBarButtonItemStylePlain
            target:MCDTarget action:@selector(open:)];
        MCDBoundItem=nav; MCDBoundTop=top;
        nav.rightBarButtonItem=MCDNativeButton;
    } else if (mode==MCD_CUSTOM_ENTRY && host) {
        UIButton *b=[UIButton buttonWithType:UIButtonTypeSystem];
        [b setTitle:@"界面精简" forState:UIControlStateNormal];
        [b addTarget:MCDTarget action:@selector(open:) forControlEvents:UIControlEventTouchUpInside];
        b.frame=slot; MCDHeaderButton=b; MCDBoundTop=top;
        [host addSubview:b];
    }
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
    BOOL native=mode==MCD_NATIVE_ENTRY && sender==MCDNativeButton &&
        MCDBoundItem==top.navigationItem && top.navigationItem.rightBarButtonItem==sender;
    BOOL custom=mode==MCD_CUSTOM_ENTRY && sender==MCDHeaderButton &&
        MCDHeaderButton.superview==host && CGRectEqualToRect(MCDHeaderButton.frame,slot);
    if (!settings || (!native && !custom)) { MCDDetach(); return; }
    MCDForgetCandidate();
    NSString *status=MCDLastReport ?: @"暂无诊断";
    if (mcd_pending(&MCDJob,NSProcessInfo.processInfo.systemUptime))
        status=MCDJob.mode==MCD_READ?@"已预约首页诊断":@"已预约均分预览";
    NSString *message=[NSString stringWithFormat:
        @"预约后请在 45 秒内回到首页顶部，停留约 3 秒。再来这里查看诊断。均分仅预览，不可点击。\n\n%@",status];
    UIAlertController *menu=[UIAlertController alertControllerWithTitle:@"界面精简 · 实验 7"
        message:message preferredStyle:UIAlertControllerStyleAlert];
    __weak UIWindow *window=w;
    __weak UIViewController *origin=top;
    [menu addAction:[UIAlertAction actionWithTitle:@"预约首页诊断" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *a){ MCDRequestHome(MCD_READ,window,origin); }]];
    [menu addAction:[UIAlertAction actionWithTitle:@"预约均分视觉预览（12 秒）" style:UIAlertActionStyleDefault
        handler:^(__unused UIAlertAction *a){ MCDRequestHome(MCD_PREVIEW,window,origin); }]];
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
                NSLog(@"[MCD_UI7] 已确认设置页，右侧已有按钮或无法证明自定义顶栏有安全空位。");
            }
        }
        MCDInstall(top,entry,host,slot);
        return;
    }
    if (MCDBoundTop || MCDNativeButton || MCDHeaderButton) MCDDetach();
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
        MCDTarget=[MCDLab7Entry new];
        NSLog(@"[MCD_UI7] 已启用设置页识别。若无入口，请核对标题、可见菜单行与顶栏空位。");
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
