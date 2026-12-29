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
static void MCDHomeMarkers(UIView *v, UIWindow *w, unsigned *mask, NSUInteger *budget, NSUInteger depth, BOOL sample) {
    if (!v || !*budget || depth>24 || *mask==3 || !MCDLive(v,w)) return;
    --*budget;
    NSString *s=MCDTitle(v);
    unsigned flag=[s isEqualToString:@"麦乐送"]?1:([s isEqualToString:@"到店取餐"]?2:0);
    if (flag) {
        CGRect r=MCDRect(v,w);
        if (CGRectGetMidY(r)<CGRectGetMinY(w.bounds)+CGRectGetHeight(w.bounds)*0.7 && CGRectIntersectsRect(r,w.bounds) && (!sample || MCDVisibleLabel(v,w))) *mask|=flag;
    }
    for (UIView *child in v.subviews) MCDHomeMarkers(child,w,mask,budget,depth+1,sample);
}
static BOOL MCDHomeState(UIWindow *w, BOOL sample) {
    unsigned mask=0; NSUInteger budget=6000;
    MCDHomeMarkers(w,w,&mask,&budget,0,sample);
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
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 5：已停止"
        message:reason preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"知道了" style:UIAlertActionStyleCancel handler:nil]];
    [original presentViewController:a animated:YES completion:nil];
}
// A modal preview prevents a blank, still tappable area. Do not remap any touch.
static void MCDPreview(UIWindow *w, UIViewController *top, NSArray<UIView *> *row) {
    UIView *bar=row.firstObject.superview;
    UIViewController *root=w.rootViewController;
    NSMutableArray<UIView *> *masks=[NSMutableArray array];
    __block BOOL finished=NO;
    __block id inactive=nil;
    void (^restore)(void)=^{
        if (finished) return;
        finished=YES;
        if (inactive) { [NSNotificationCenter.defaultCenter removeObserver:inactive]; inactive=nil; }
        for (NSUInteger i=0;i<masks.count;i++) {
            UIView *v=row[i+1];
            if (v.maskView==masks[i]) v.maskView=nil;
        }
    };
    UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 5：仅预览"
        message:@"请观察底栏两端。中间项最多遮住 12 秒，未重排。关闭即恢复原状。"
        preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"恢复并关闭" style:UIAlertActionStyleCancel
        handler:^(__unused UIAlertAction *act){ restore(); }]];
    __weak UIAlertController *weakAlert=alert;
    [top presentViewController:alert animated:YES completion:^{
        UIAlertController *shown=weakAlert;
        if (finished || !shown.presentingViewController || shown.viewIfLoaded.window!=w ||
            MCDActiveWindow()!=w || w.rootViewController!=root || top.viewIfLoaded.window!=w ||
            bar!=row.firstObject.superview || !MCDSameItems(row,MCDVerifiedRow(w,NO,nil)) ||
            !MCDHomeState(w,NO)) {
            restore();
            shown.message=@"页面或底栏已变化，未应用预览。";
            return;
        }
        for (NSUInteger i=1;i+1<row.count;i++) {
            UIView *v=row[i];
            if (!mcd_middle(row.count,i) || v.maskView || v.layer.mask) {
                restore(); shown.message=@"已有遮罩，已停止预览。"; return;
            }
            UIView *mask=[[UIView alloc] initWithFrame:v.bounds];
            mask.backgroundColor=UIColor.clearColor;
            mask.opaque=NO;
            [masks addObject:mask];
            v.maskView=mask;
            if (v.maskView!=mask) {
                restore(); shown.message=@"未能确认遮罩，已停止预览。"; return;
            }
        }
        inactive=[NSNotificationCenter.defaultCenter addObserverForName:UIApplicationWillResignActiveNotification
            object:nil queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note){ restore(); }];
        NSTimeInterval deadline=NSProcessInfo.processInfo.systemUptime+12.0;
        [NSTimer scheduledTimerWithTimeInterval:0.25 repeats:YES block:^(NSTimer *timer){
            if (finished) { [timer invalidate]; return; }
            UIAlertController *current=weakAlert;
            BOOL valid=current.presentingViewController && !current.isBeingDismissed &&
                current.viewIfLoaded.window==w && MCDActiveWindow()==w &&
                w.rootViewController==root && top.viewIfLoaded.window==w && MCDLive(bar,w);
            for (NSUInteger i=0;valid && i<row.count;i++) {
                UIView *v=row[i];
                valid=v.superview==bar && MCDLive(v,w);
                if (valid && mcd_middle(row.count,i)) valid=v.maskView==masks[i-1];
            }
            if (!valid || NSProcessInfo.processInfo.systemUptime>=deadline) {
                [timer invalidate];
                restore();
                if (current.presentingViewController && !current.isBeingDismissed)
                    current.message=@"预览已结束，实验遮罩已撤销。";
            }
        }];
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
    NSMutableString *report=[NSMutableString stringWithFormat:@"UI实验5：首页标记%@。",home?@"有":@"未确认"];
    NSArray<UIView *> *row=MCDVerifiedRow(w,YES,report);
    NSString *diagnostic=[report copy];
    UIViewController *originalRoot=w.rootViewController;
    UIView *bar=row.firstObject.superview;
    BOOL ready=home && row!=nil;
    NSString *message=ready?[NSString stringWithFormat:
        @"识别到 %lu 项。只在预览提示框内遮住中间 %lu 项，保留两端原位。不更改点击逻辑，关闭即恢复。",
        (unsigned long)row.count,(unsigned long)(row.count-2)] :
        (home?@"底栏结构或触达检查未通过，未修改。可复制诊断。":@"请停在首页顶部，确认麦乐送与到店取餐可见后重新扫描。");
    UIAlertController *a=[UIAlertController alertControllerWithTitle:ready?@"麦当劳 UI 实验 5：已识别":@"麦当劳 UI 实验 5：诊断"
        message:message preferredStyle:UIAlertControllerStyleAlert];
    if (ready) {
        [a addAction:[UIAlertAction actionWithTitle:@"确认在首页，预览 12 秒" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(0.65*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
                if (MCDActiveWindow()!=w || MCDPresenter(w)!=top || w.rootViewController!=originalRoot) return;
                NSArray<UIView *> *live=MCDVerifiedRow(w,YES,nil);
                if (!mcd_target_unchanged(row.count,live.count,MCDSameItems(row,live),
                                          bar==live.firstObject.superview,MCDAtHome(w))) {
                    MCDStopped(w,top,@"首页、底栏或命中位置已变化，未应用预览。");
                    return;
                }
                MCDPreview(w,top,live);
            });
        }]];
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
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 5：注入成功"
        message:@"停在首页顶部，等页面加载完成。扫描不改界面，确认后可限时预览。"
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
