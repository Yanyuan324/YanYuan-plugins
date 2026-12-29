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
static void MCDApplyGlass(UIWindow *w,UIViewController *top) {
    if(!MCDGlassEnabled||!w||!top){MCDRestoreGlass();return;}
    UITabBar *bar=MCDTabs(top).tabBar;
    if(!MCDLive(bar,w)||![bar isMemberOfClass:UITabBar.class]){MCDRestoreGlass();return;}
    if(MCDGlassView && MCDGlassBar==bar && MCDGlassView.superview==bar &&
       MCDGlassOriginalBackground.superview==bar && MCDGlassOriginalBackground.hidden){
        MCDGlassView.frame=bar.bounds;return;
    }
    MCDRestoreGlass();
#if __IPHONE_OS_VERSION_MAX_ALLOWED >= 260000
    if(@available(iOS 26.0,*)){
        NSMutableArray<UIView *> *backgrounds=[NSMutableArray array];
        for(UIView *v in bar.subviews)if([NSStringFromClass(v.class) isEqualToString:@"_UIBarBackground"]&&!v.hidden&&!v.userInteractionEnabled)[backgrounds addObject:v];
        if(backgrounds.count!=1){MCDGlassFinding=@"未找到唯一原底栏背景";return;}
        UIGlassEffect *effect=[UIGlassEffect effectWithStyle:UIGlassEffectStyleRegular];
        effect.interactive=NO;
        UIVisualEffectView *glass=[[UIVisualEffectView alloc] initWithEffect:effect];
        glass.frame=bar.bounds;glass.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
        glass.userInteractionEnabled=NO;glass.accessibilityElementsHidden=YES;
        MCDGlassBar=bar;MCDGlassOriginalBackground=backgrounds.firstObject;MCDGlassOriginalColor=bar.backgroundColor;
        MCDGlassOriginalBackground.hidden=YES;bar.backgroundColor=UIColor.clearColor;
        [bar insertSubview:glass atIndex:0];MCDGlassView=glass;
        MCDGlassFinding=@"已请求原生 Liquid Glass 材质；兼容模式效果待真机确认";
    } else MCDGlassFinding=@"系统不支持 UIGlassEffect";
#else
    MCDGlassFinding=@"当前编译 SDK 不支持 UIGlassEffect";
#endif
}
