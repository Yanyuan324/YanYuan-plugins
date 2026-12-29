// Apple public UIGlassEffect. Replace the single existing bar background only,
// leaving native tab controls and the original layout/safe-area untouched.
static BOOL MCDGlassEnabled=NO;
static __weak UITabBar *MCDGlassBar;
static __weak UIView *MCDGlassOriginalBackground;
static UIColor *MCDGlassOriginalColor;
static UIVisualEffectView *MCDGlassView;
static NSString *MCDGlassFinding=@"未开启";
static void MCDRestoreGlass(void) {
    [MCDGlassView removeFromSuperview];MCDGlassView=nil;
    if(MCDGlassOriginalBackground.superview==MCDGlassBar)MCDGlassOriginalBackground.hidden=NO;
    if(MCDGlassBar&&[MCDGlassBar.backgroundColor isEqual:UIColor.clearColor])MCDGlassBar.backgroundColor=MCDGlassOriginalColor;
    MCDGlassBar=nil;MCDGlassOriginalBackground=nil;MCDGlassOriginalColor=nil;
}
static CGRect MCDGlassFrame(UITabBar *bar) {
    CGRect bounds=bar.bounds;
    // Keep the single material inside the existing bar, above the safe-area
    // home indicator, and behind the untouched native controls.
    CGFloat height=MIN(CGRectGetHeight(bounds),58.0);
    return CGRectMake(CGRectGetMinX(bounds)+10,CGRectGetMinY(bounds),
                      MAX(0,CGRectGetWidth(bounds)-20),height);
}
static void MCDApplyGlass(UIWindow *w,UIViewController *top) {
    if(!MCDGlassEnabled||!w||!top){MCDRestoreGlass();if(!MCDGlassEnabled)MCDGlassFinding=@"未开启";return;}
    UITabBar *bar=MCDTabs(top).tabBar;
    if(!MCDLive(bar,w)||![bar isMemberOfClass:UITabBar.class]){MCDRestoreGlass();return;}
    if(MCDGlassView && MCDGlassBar==bar && MCDGlassView.superview==bar &&
       MCDGlassOriginalBackground.superview==bar && MCDGlassOriginalBackground.hidden){
        MCDGlassView.frame=MCDGlassFrame(bar);return;
    }
    MCDRestoreGlass();
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 260000
    if(@available(iOS 26.0,*)){
        NSMutableArray<UIView *> *backgrounds=[NSMutableArray array];
        for(UIView *v in bar.subviews)if([NSStringFromClass(v.class) isEqualToString:@"_UIBarBackground"]&&!v.hidden&&!v.userInteractionEnabled)[backgrounds addObject:v];
        if(backgrounds.count!=1){MCDGlassFinding=@"未找到唯一原底栏背景";return;}
        UIGlassEffect *effect=[UIGlassEffect effectWithStyle:UIGlassEffectStyleRegular];
        effect.interactive=NO;
        // A faint neutral tint makes the material distinguishable even above
        // a plain white/gray root background; UIKit still renders actual glass.
        effect.tintColor=[UIColor colorWithWhite:0.72 alpha:0.20];
        UIVisualEffectView *glass=[[UIVisualEffectView alloc] initWithEffect:effect];
        glass.frame=MCDGlassFrame(bar);
        glass.cornerConfiguration=[UICornerConfiguration capsuleConfiguration];
        glass.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleBottomMargin;
        glass.userInteractionEnabled=NO;glass.accessibilityElementsHidden=YES;
        MCDGlassBar=bar;MCDGlassOriginalBackground=backgrounds.firstObject;MCDGlassOriginalColor=bar.backgroundColor;
        MCDGlassOriginalBackground.hidden=YES;bar.backgroundColor=UIColor.clearColor;
        [bar insertSubview:glass atIndex:0];MCDGlassView=glass;
        MCDGlassFinding=@"已请求原生 Liquid Glass 胶囊材质（仍待真机确认）";
    } else MCDGlassFinding=@"系统不支持 UIGlassEffect";
#else
    MCDGlassFinding=@"当前编译 SDK 不支持 UIGlassEffect";
#endif
}
