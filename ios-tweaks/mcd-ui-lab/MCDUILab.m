#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>
#import <math.h>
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

static BOOL MCDAsked = NO;
static id MCDObserver = nil;

static MCDTabKind MCDKind(NSString *title) {
    return mcd_tab_kind(title.UTF8String);
}

static UIWindow *MCDActiveWindow(void) {
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:UIWindowScene.class] || scene.activationState != UISceneActivationStateForegroundActive) continue;
        for (UIWindow *w in ((UIWindowScene *)scene).windows) {
            if (w.isKeyWindow && !w.hidden && w.rootViewController) return w;
        }
    }
    return nil;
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
static UITabBarController *MCDNativeTab(UIViewController *vc, NSUInteger depth) {
    if (!vc || depth > 10) return nil;
    if ([vc isKindOfClass:UITabBarController.class]) return (UITabBarController *)vc;
    for (UIViewController *child in vc.childViewControllers) {
        UITabBarController *t = MCDNativeTab(child,depth+1);
        if (t) return t;
    }
    return nil;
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
static BOOL MCDTouchable(UIView *v, UIWindow *w) {
    if (!MCDLive(v,w)) return NO;
    CGRect r=CGRectIntersection(MCDRect(v,w),w.bounds);
    if (CGRectIsEmpty(r) || CGRectIsNull(r)) return NO;
    CGPoint points[]={CGPointMake(CGRectGetMidX(r),CGRectGetMidY(r)),
                      CGPointMake(CGRectGetMidX(r),CGRectGetMinY(r)+CGRectGetHeight(r)*0.25),
                      CGPointMake(CGRectGetMidX(r),CGRectGetMinY(r)+CGRectGetHeight(r)*0.75)};
    for (NSUInteger i=0;i<3;i++) if (MCDInside([w hitTest:points[i] withEvent:nil],v)) return YES;
    return NO;
}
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
static void MCDHomeMarkers(UIView *v, UIWindow *w, unsigned *mask, NSUInteger *budget, NSUInteger depth) {
    if (!v || !*budget || depth>24 || *mask==3 || !MCDLive(v,w)) return;
    --*budget;
    NSString *s=MCDTitle(v);
    unsigned flag=[s isEqualToString:@"麦乐送"]?1:([s isEqualToString:@"到店取餐"]?2:0);
    if (flag) {
        CGRect r=MCDRect(v,w);
        if (CGRectGetMidY(r)<CGRectGetMinY(w.bounds)+CGRectGetHeight(w.bounds)*0.7 && MCDVisibleLabel(v,w)) *mask|=flag;
    }
    for (UIView *child in v.subviews) MCDHomeMarkers(child,w,mask,budget,depth+1);
}
static BOOL MCDAtHome(UIWindow *w) {
    unsigned mask=0; NSUInteger budget=6000;
    MCDHomeMarkers(w,w,&mask,&budget,0);
    return mask==3;
}
static BOOL MCDCheckNativeTabs(UITabBarController *tab, UIWindow *w, NSArray<UIViewController *> **keptOut) {
    NSArray<UIViewController *> *controllers=tab.viewControllers;
    NSUInteger n=controllers.count;
    if ((n!=4 && n!=5) || !MCDTouchable(tab.tabBar,w)) return NO;
    MCDTabKind kinds[5]={0};
    for (NSUInteger i=0;i<n;i++) kinds[i]=MCDKind(controllers[i].tabBarItem.title);
    if (!mcd_can_filter(kinds,n,tab.selectedIndex)) return NO;
    NSMutableArray<UIViewController *> *kept=[NSMutableArray arrayWithCapacity:2];
    for (NSUInteger i=0;i<n;i++) if (mcd_keep(kinds[i])) [kept addObject:controllers[i]];
    if (kept.count!=2) return NO;
    if (keptOut) *keptOut=[kept copy];
    return YES;
}
static void MCDSubtreeKinds(UIView *v, UIWindow *w, unsigned *mask, NSUInteger *budget, NSUInteger depth) {
    if (!v || !*budget || depth>15 || !MCDLive(v,w)) return;
    --*budget;
    MCDTabKind k=MCDKind(MCDTitle(v));
    if (k==MCD_UNKNOWN) k=MCDKind(v.accessibilityLabel);
    if (k!=MCD_UNKNOWN && CGRectIntersectsRect(MCDRect(v,w),w.bounds)) *mask|=1u<<(unsigned)k;
    for (UIView *child in v.subviews) MCDSubtreeKinds(child,w,mask,budget,depth+1);
}
static BOOL MCDRowItemGeometry(CGRect r, CGRect b) {
    CGFloat width=CGRectGetWidth(b),height=CGRectGetHeight(b),bottom=CGRectGetMaxY(b);
    return CGRectGetWidth(r)>=width*.105 && CGRectGetWidth(r)<=width*.42 &&
           CGRectGetHeight(r)>=25 && CGRectGetHeight(r)<=MIN(122,height*.20) &&
           CGRectGetMinY(r)>=bottom-MIN(160,height*.24) &&
           CGRectGetMaxY(r)>=bottom-MIN(100,height*.15) &&
           CGRectGetMinX(r)>=CGRectGetMinX(b)-2 && CGRectGetMaxX(r)<=CGRectGetMaxX(b)+2;
}
static NSArray<UIView *> *MCDRowAt(UIView *parent, UIWindow *w) {
    if (!MCDLive(parent,w) || parent.subviews.count<4 || parent.subviews.count>24) return nil;
    CGRect b=w.bounds;
    NSMutableArray<UIView *> *items=[NSMutableArray array];
    for (UIView *child in parent.subviews) {
        if (!MCDLive(child,w) || !MCDRowItemGeometry(MCDRect(child,w),b)) continue;
        // A potential row item must really be touchable, not underneath another page.
        if (!MCDTouchable(child,w)) continue;
        [items addObject:child];
    }
    if (items.count!=4 && items.count!=5) return nil;
    [items sortUsingComparator:^NSComparisonResult(UIView *a,UIView *c) {
        CGFloat x=CGRectGetMinX(MCDRect(a,w)),y=CGRectGetMinX(MCDRect(c,w));
        return x<y?NSOrderedAscending:(x>y?NSOrderedDescending:NSOrderedSame);
    }];
    MCDTabKind kinds[5]={0};
    CGRect first=MCDRect(items.firstObject,w),last=MCDRect(items.lastObject,w);
    if (CGRectGetMaxX(last)-CGRectGetMinX(first)<CGRectGetWidth(b)*0.70) return nil;
    CGFloat previousRight=-CGFLOAT_MAX,y=CGRectGetMidY(first);
    for (NSUInteger i=0;i<items.count;i++) {
        UIView *v=items[i]; CGRect r=MCDRect(v,w);
        if (fabs(CGRectGetMidY(r)-y)>16 || CGRectGetMinX(r)<previousRight-2) return nil;
        previousRight=CGRectGetMaxX(r);
        unsigned mask=0; NSUInteger budget=180; MCDSubtreeKinds(v,w,&mask,&budget,0);
        if (!budget || !mask || (mask&(mask-1))) return nil;
        for (unsigned k=MCD_HOME;k<=MCD_MALL;k++) if (mask==(1u<<k)) kinds[i]=(MCDTabKind)k;
    }
    return mcd_can_filter(kinds,items.count,0)?[items copy]:nil;
}
static void MCDCollectRows(UIView *v, UIWindow *w, NSMutableArray<NSArray<UIView *> *> *rows, NSUInteger *budget, NSUInteger depth) {
    if (!v || !*budget || depth>24 || rows.count>1 || !MCDLive(v,w)) return;
    --*budget;
    NSArray<UIView *> *items=MCDRowAt(v,w);
    if (items) [rows addObject:items];
    if (rows.count>1) return;
    for (UIView *child in v.subviews) MCDCollectRows(child,w,rows,budget,depth+1);
}
static NSArray<UIView *> *MCDCustomRow(UIWindow *w) {
    NSMutableArray<NSArray<UIView *> *> *rows=[NSMutableArray array];
    NSUInteger budget=6000;
    MCDCollectRows(w,w,rows,&budget,0);
    return rows.count==1 && budget>0 ? rows.firstObject:nil;
}

static NSString *MCDLabelName(MCDTabKind k) {
    switch(k) {
        case MCD_HOME:return @"首页"; case MCD_MINE:return @"我的";
        case MCD_DRAW:return @"奖励/抽奖"; case MCD_GOLD:return @"麦金卡"; case MCD_MALL:return @"麦麦商城";
        default:return @"未知";
    }
}
static NSString *MCDShortClass(UIView *v) {
    NSString *s=NSStringFromClass(v.class);
    NSArray<NSString *> *parts=[s componentsSeparatedByString:@"."];
    s=parts.lastObject ?: s;
    return s.length>36?[s substringToIndex:36]:s;
}
static void MCDTrace(UIView *v, UIWindow *w, NSMutableDictionary<NSNumber *,NSString *> *lines,
                     NSMutableIndexSet *visible, NSUInteger *budget, NSUInteger depth) {
    if (!v || !*budget || depth>24 || !MCDLive(v,w)) return;
    --*budget;
    CGRect f=MCDRect(v,w),b=w.bounds;
    if (CGRectIntersectsRect(f,b) && CGRectGetMaxY(f)>=CGRectGetMaxY(b)-170) {
        MCDTabKind k=MCDKind(MCDTitle(v));
        if (k==MCD_UNKNOWN) k=MCDKind(v.accessibilityLabel);
        if (k!=MCD_UNKNOWN) {
            BOOL accessible=MCDVisibleLabel(v,w);
            if (!lines[@(k)] || (accessible && ![visible containsIndex:(NSUInteger)k])) {
                NSMutableArray<NSString *> *chain=[NSMutableArray array];
                NSUInteger lev=0;
                for (UIView *p=v;p && p!=w && lev<5;p=p.superview,lev++) {
                    CGRect r=MCDRect(p,w);
                    [chain addObject:[NSString stringWithFormat:@"%@ %.0fx%.0f%@",MCDShortClass(p),CGRectGetWidth(r),CGRectGetHeight(r),MCDTouchable(p,w)?@"*":@""]];
                }
                lines[@(k)]=[NSString stringWithFormat:@"%@：%@%@",MCDLabelName(k),accessible?@"可触达 ":@"未确认 ",[chain componentsJoinedByString:@" > "]];
                if (accessible) [visible addIndex:(NSUInteger)k];
            }
        }
    }
    for (UIView *child in v.subviews) MCDTrace(child,w,lines,visible,budget,depth+1);
}
static NSString *MCDDiagnostic(UIWindow *w) {
    NSMutableDictionary<NSNumber *,NSString *> *lines=[NSMutableDictionary dictionary];
    NSMutableIndexSet *visible=[NSMutableIndexSet indexSet]; NSUInteger budget=6000;
    MCDTrace(w,w,lines,visible,&budget,0);
    NSMutableArray<NSString *> *report=[NSMutableArray arrayWithObject:[NSString stringWithFormat:
        @"UI实验3：首页标记 %@；匹配底部标签 %lu/5；* 表示触达该视图。",MCDAtHome(w)?@"有":@"未确认",(unsigned long)lines.count]];
    for (unsigned k=MCD_HOME;k<=MCD_MALL;k++) {
        [report addObject:lines[@(k)] ?: [NSString stringWithFormat:@"%@：未找到",MCDLabelName((MCDTabKind)k)]];
    }
    return [report componentsJoinedByString:@"\n"];
}
static BOOL MCDScheduled=NO;
static void MCDScan(NSUInteger retries);
static void MCDReady(NSUInteger retries);
static void MCDAfterScan(NSUInteger seconds) {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)seconds*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDScan(5); });
}
static UIViewController *MCDPresenter(UIWindow *w) {
    UIViewController *root=w.rootViewController,*top=MCDTop(root);
    if (!w || !top || !top.viewIfLoaded.window || root.presentedViewController ||
        top.presentedViewController || [top isKindOfClass:UIAlertController.class]) return nil;
    return top;
}
static void MCDScan(NSUInteger retries) {
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDPresenter(w);
    if (!top) {
        if (retries) dispatch_after(dispatch_time(DISPATCH_TIME_NOW,1*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDScan(retries-1); });
        return;
    }
    UITabBarController *tab=MCDNativeTab(w.rootViewController,0);
    NSArray<UIViewController *> *keep=nil;
    BOOL nativeSafe=tab && MCDCheckNativeTabs(tab,w,&keep);
    NSArray<UIView *> *row=nativeSafe?nil:MCDCustomRow(w);
    NSUInteger count=nativeSafe?tab.viewControllers.count:row.count;
    NSString *diagnostic=MCDDiagnostic(w);
    if (!nativeSafe && !row) {
        UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 3：诊断"
            message:@"注入成功，但未找到唯一、可触达且顺序正确的底栏组合，没有修改。可复制诊断发给开发者（仅控件类型、尺寸与已知标签）。"
            preferredStyle:UIAlertControllerStyleAlert];
        [a addAction:[UIAlertAction actionWithTitle:@"复制诊断" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ UIPasteboard.generalPasteboard.string=diagnostic; }]];
        [a addAction:[UIAlertAction actionWithTitle:@"5 秒后重新扫描" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ MCDAfterScan(5); }]];
        [a addAction:[UIAlertAction actionWithTitle:@"关闭" style:UIAlertActionStyleCancel handler:nil]];
        [top presentViewController:a animated:YES completion:nil];
        return;
    }
    NSString *message=[NSString stringWithFormat:@"检测到%@底栏（%lu 项），可尝试隐藏中间 %lu 项，仅保留首页和我的。请确认当前停在首页，试验后先不要实际点餐付款。重启恢复，自定义布局可能留空。",nativeSafe?@"原生":@"自定义",(unsigned long)count,(unsigned long)(count-2)];
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 3：已识别" message:message preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"确认在首页，试验隐藏" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(0.65*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
            UIWindow *active=MCDActiveWindow(); UIViewController *p=MCDPresenter(active);
            if (!active || active!=w || !p) return;
            if (nativeSafe) {
                UITabBarController *liveTab=MCDNativeTab(active.rootViewController,0);
                NSArray<UIViewController *> *safeKeep=nil;
                if (liveTab!=tab || liveTab.viewControllers.count!=count || !MCDCheckNativeTabs(liveTab,active,&safeKeep)) return;
                UIViewController *selected=liveTab.selectedViewController;
                [liveTab setViewControllers:safeKeep animated:NO];
                if ([safeKeep containsObject:selected]) liveTab.selectedViewController=selected;
            } else {
                NSArray<UIView *> *live=MCDCustomRow(active);
                if (live.count!=count || ![live isEqualToArray:row]) return;
                NSMutableArray<UIView *> *changed=[NSMutableArray array];
                NSMutableArray<NSNumber *> *wasEnabled=[NSMutableArray array];
                for (NSUInteger i=1;i+1<count;i++) {
                    UIView *v=live[i]; [changed addObject:v]; [wasEnabled addObject:@(v.userInteractionEnabled)];
                    v.userInteractionEnabled=NO; v.hidden=YES;
                }
                [live.firstObject.superview layoutIfNeeded];
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)(0.3*NSEC_PER_SEC)),dispatch_get_main_queue(),^{
                    if (!MCDTouchable(live.firstObject,active) || !MCDTouchable(live.lastObject,active)) {
                        for (NSUInteger i=0;i<changed.count;i++) { changed[i].hidden=NO; changed[i].userInteractionEnabled=wasEnabled[i].boolValue; }
                        [live.firstObject.superview layoutIfNeeded];
                    }
                });
            }
        });
    }]];
    [a addAction:[UIAlertAction actionWithTitle:@"复制诊断（不修改）" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ UIPasteboard.generalPasteboard.string=diagnostic; }]];
    [a addAction:[UIAlertAction actionWithTitle:@"不修改" style:UIAlertActionStyleCancel handler:nil]];
    [top presentViewController:a animated:YES completion:nil];
}
static void MCDSchedule(NSUInteger retries, NSUInteger seconds) {
    if (MCDAsked || MCDScheduled) return;
    MCDScheduled=YES;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,(int64_t)seconds*NSEC_PER_SEC),dispatch_get_main_queue(),^{ MCDScheduled=NO; MCDReady(retries); });
}
static void MCDReady(NSUInteger retries) {
    if (MCDAsked) return;
    UIWindow *w=MCDActiveWindow(); UIViewController *top=MCDPresenter(w);
    if (!top) { if (retries) MCDSchedule(retries-1,2); return; }
    MCDAsked=YES;
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"麦当劳 UI 实验 3：注入成功"
        message:@"先让网络加载完成，停在首页，再进行扫描。扫描阶段只读取底栏结构，不修改界面。"
        preferredStyle:UIAlertControllerStyleAlert];
    [a addAction:[UIAlertAction actionWithTitle:@"5 秒后扫描" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ MCDAfterScan(5); }]];
    [a addAction:[UIAlertAction actionWithTitle:@"15 秒后扫描" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *act){ MCDAfterScan(15); }]];
    [a addAction:[UIAlertAction actionWithTitle:@"不修改" style:UIAlertActionStyleCancel handler:nil]];
    [top presentViewController:a animated:YES completion:nil];
}
__attribute__((constructor)) static void MCDStart(void) {
    @autoreleasepool {
        NSString *bundle=NSBundle.mainBundle.bundleIdentifier;
        NSString *version=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
        NSString *build=[NSBundle.mainBundle objectForInfoDictionaryKey:@"CFBundleVersion"];
        if (![bundle isEqualToString:@MCD_TARGET_BUNDLE_ID] || ![version isEqualToString:@MCD_TARGET_VERSION] || ![build isEqualToString:@MCD_TARGET_BUILD]) return;
        dispatch_async(dispatch_get_main_queue(), ^{
            MCDObserver=[NSNotificationCenter.defaultCenter addObserverForName:UIApplicationDidBecomeActiveNotification object:nil queue:NSOperationQueue.mainQueue usingBlock:^(__unused NSNotification *note) {
                MCDSchedule(30,2);
            }];
            MCDSchedule(30,2);
        });
    }
}
