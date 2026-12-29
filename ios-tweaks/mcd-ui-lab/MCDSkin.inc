// User explicitly saves the currently displayed default app assets while
// offline. Only image objects on the two ordering cards and verified hero
// background; no screenshots, network rules, or changes to ordering actions.
static BOOL MCDSkinEnabled=NO,MCDSkinCapturePending=NO,MCDSkinCaptureReady=NO;
static NSString *MCDSkinFinding=@"无网默认首页保存后可启用";
static CFAbsoluteTime MCDSkinNextSaveAttempt=0;
static NSArray *MCDSkinImages;
static NSMapTable<UIImageView *,id> *MCDSkinOriginals,*MCDSkinReplacements;
static __weak UIImageView *MCDSkinHeader;
static CGRect MCDSkinOriginalHeaderFrame,MCDSkinAppliedHeaderFrame;
static NSURL *MCDSkinURL(void){
    NSURL *base=[NSFileManager.defaultManager URLsForDirectory:NSCachesDirectory inDomains:NSUserDomainMask].firstObject;
    return [base URLByAppendingPathComponent:@"MCDUILab-default-home-skin.plist"];
}
static void MCDLoadSkin(void){
    if(MCDSkinImages)return;
    NSData *data=[NSData dataWithContentsOfURL:MCDSkinURL()];if(!data.length||data.length>12000000)return;
    id raw=[NSPropertyListSerialization propertyListWithData:data options:NSPropertyListImmutable format:nil error:nil];
    if(![raw isKindOfClass:NSArray.class]||[raw count]!=3)return;
    NSMutableArray *images=[NSMutableArray array];
    for(id item in raw){
        if([item isEqual:@"none"]){[images addObject:NSNull.null];continue;}
        UIImage *i=[item isKindOfClass:NSData.class]&&[item length]<4000000?[UIImage imageWithData:item]:nil;
        if(!i)return;[images addObject:i];
    }
    if(images[0]==NSNull.null||images[1]==NSNull.null||images[2]==NSNull.null)return;
    MCDSkinImages=[images copy];MCDSkinFinding=@"默认皮肤已保存在本机";
}
// Offline V17 diagnostic: direct, full-width hero view, not a table cell.
// Both ordering image views are siblings 205x205 in a 410x205 group.
// Default hero is 319 points tall with a 168-point decorative background;
// seasonal hero uses the same ordering positions and a full 341pt background.
static void MCDSkinFindLabels(UIView *v,UIWindow *w,NSMutableArray<UIImageView *> *left,NSMutableArray<UIImageView *> *right,NSUInteger depth,NSUInteger *budget){
    if(!v||depth>24||!*budget||!MCDLive(v,w)||MCDSkipText(v))return;--*budget;
    if([v isKindOfClass:UILabel.class]){
        NSString *title=MCDTitle(v);
        if([title isEqualToString:@"麦乐送"]||[title isEqualToString:@"到店取餐"]){
            CGFloat expected=CGRectGetWidth(w.bounds)*205.0/440.0;
            for(UIView *p=v.superview;p&&p!=w;p=p.superview){
                CGRect f=MCDRect(p,w);
                if(fabs(f.size.width-expected)>10||fabs(f.size.height-expected)>12)continue;
                NSMutableArray *matched=[NSMutableArray array];
                if([p isKindOfClass:UIImageView.class]&&MCDHasTap(p))[matched addObject:p];
                else if(MCDHasTap(p)){
                    for(UIView *child in p.subviews)if([child isKindOfClass:UIImageView.class]){
                        CGRect g=MCDRect(child,w);
                        if(fabs(g.size.width-f.size.width)<4&&fabs(g.size.height-f.size.height)<4&&
                           fabs(CGRectGetMidX(g)-CGRectGetMidX(f))<3&&fabs(CGRectGetMidY(g)-CGRectGetMidY(f))<3)
                            [matched addObject:child];
                    }
                }
                if(matched.count==1){
                    NSMutableArray *out=[title isEqualToString:@"麦乐送"]?left:right;UIView *image=matched.firstObject;
                    if(![out containsObject:image])[out addObject:(UIImageView *)image];break;
                }
                if(matched.count>1)break;
            }
        }
    }
    for(UIView *child in v.subviews)MCDSkinFindLabels(child,w,left,right,depth+1,budget);
}
static NSArray *MCDSkinTargets(UIWindow *w,UIViewController *top) {
    if(!w||!top||!MCDHomeState(w,top,NO)||MCDSensitiveController(top))return nil;
    UITabBarController *tabs=MCDTabs(top);if(tabs&&tabs.selectedIndex!=0)return nil;
    NSMutableArray *left=[NSMutableArray array],*right=[NSMutableArray array];NSUInteger budget=4000;
    MCDSkinFindLabels(top.viewIfLoaded,w,left,right,0,&budget);
    if(!budget||left.count!=1||right.count!=1)return nil;
    UIImageView *a=left[0],*b=right[0];if(a==b||a.superview!=b.superview)return nil;
    UIView *pair=a.superview;
    NSMutableArray<UIImageView *> *matches=[NSMutableArray array];
    // Both observed layouts may contain one redundant 410x205 wrapper.
    // Accept only a unique direct background and exact common hero geometry.
    for(UIView *hero=pair.superview;hero&&hero!=w;hero=hero.superview){
        if(hero!=pair.superview&&hero!=pair.superview.superview)break;
        if(!MCDInside(hero,top.viewIfLoaded))continue;
        CGRect h=MCDRect(hero,w),x=MCDRect(a,w),y=MCDRect(b,w);
        if(!MCDNearRect(x,h,15,132,205,205)||!MCDNearRect(y,h,220,132,205,205)||
           !MCDNearRect(MCDRect(pair,w),h,15,132,410,205)||
           (hero!=pair.superview&&!MCDNearRect(MCDRect(pair.superview,w),h,15,132,410,205))||
           fabs(CGRectGetWidth(h)-CGRectGetWidth(w.bounds))>6)continue;
        for(UIView *v in hero.subviews){
            CGRect f=MCDRect(v,w);
            if([v isKindOfClass:UIImageView.class]&&!v.userInteractionEnabled&&
               fabs(CGRectGetWidth(f)-CGRectGetWidth(h))<5&&fabs(CGRectGetMinX(f)-CGRectGetMinX(h))<3&&
               fabs(CGRectGetMinY(f)-CGRectGetMinY(h))<3)[matches addObject:(UIImageView *)v];
        }
    }
    return matches.count==1?@[a,b,matches.firstObject]:nil;
}

static BOOL MCDSkinIsDefaultGeometry(NSArray *targets,UIWindow *w) {
    if(targets.count!=3)return NO;
    UIImageView *a=targets[0],*background=targets[2];UIView *hero=background.superview;
    return hero&&MCDInside(a,hero)&&MCDNearRect(MCDRect(hero,w),MCDRect(hero,w),0,0,440,319)&&
        MCDNearRect(MCDRect(background,w),MCDRect(hero,w),0,0,440,168);
}
static BOOL MCDSkinFrameEqual(CGRect a,CGRect b){
    return fabs(a.origin.x-b.origin.x)<1&&fabs(a.origin.y-b.origin.y)<1&&
           fabs(a.size.width-b.size.width)<1&&fabs(a.size.height-b.size.height)<1;
}
static void MCDRestoreSkinHeader(void){
    if(MCDSkinHeader&&MCDSkinFrameEqual(MCDSkinHeader.frame,MCDSkinAppliedHeaderFrame))
        MCDSkinHeader.frame=MCDSkinOriginalHeaderFrame;
    MCDSkinHeader=nil;
}
static void MCDRestoreSkin(void){
    MCDRestoreSkinHeader();
    for(UIImageView *v in MCDSkinOriginals.keyEnumerator.allObjects){
        id replacement=[MCDSkinReplacements objectForKey:v];id old=[MCDSkinOriginals objectForKey:v];
        if(v.image==(replacement==NSNull.null?nil:replacement))v.image=old==NSNull.null?nil:old;
    }
    [MCDSkinOriginals removeAllObjects];[MCDSkinReplacements removeAllObjects];
}
static BOOL MCDSaveCurrentSkin(NSArray *targets){
    NSMutableArray *encoded=[NSMutableArray array],*images=[NSMutableArray array];
    for(NSUInteger i=0;i<3;i++){
        id target=targets[i];UIImage *image=[target isKindOfClass:UIImageView.class]?((UIImageView *)target).image:nil;
        if(!image)return NO;
        NSData *bytes=UIImagePNGRepresentation(image);if(!bytes.length||bytes.length>=4000000)return NO;
        [encoded addObject:bytes];[images addObject:image];
    }
    NSData *data=[NSPropertyListSerialization dataWithPropertyList:encoded format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil];
    if(!data.length||data.length>=12000000||![data writeToURL:MCDSkinURL() options:NSDataWritingAtomic|NSDataWritingFileProtectionComplete error:nil])return NO;
    MCDSkinImages=images;return YES;
}
static void MCDCaptureSkinPending(UIWindow *w,UIViewController *top) {
    if(!MCDSkinCapturePending||!w||!top||MCDArmed||MCDKeyboard||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||MCDSensitiveController(top))return;
    if(!MCDSkinCaptureReady){MCDSkinFinding=@"已预约，断网后重开应用采集";return;}
    MCDRestoreSkin();
    NSArray *targets=MCDSkinTargets(w,top);
    if(!targets){if(MCDHomeState(w,top,NO))MCDSkinFinding=@"等待匹配真实首页点餐图及顶部背景";return;}
    if(!MCDSkinIsDefaultGeometry(targets,w)){MCDSkinFinding=@"已匹配首页，等待默认319/168点背景结构";return;}
    CFAbsoluteTime now=CFAbsoluteTimeGetCurrent();if(now<MCDSkinNextSaveAttempt)return;
    MCDSkinNextSaveAttempt=now+3.0;
    if(MCDSaveCurrentSkin(targets)){
        MCDSkinCapturePending=NO;MCDSkinCaptureReady=NO;MCDSkinNextSaveAttempt=0;MCDSkinEnabled=YES;
        MCDSkinFinding=@"已保存当前默认首页图像，联网后可使用";MCDSavePreferences();
        UIAlertController *notice=[UIAlertController alertControllerWithTitle:@"默认首页皮肤已保存" message:@"恢复联网后将使用刚刚保存的图像。" preferredStyle:UIAlertControllerStyleAlert];
        [notice addAction:[UIAlertAction actionWithTitle:@"确定" style:UIAlertActionStyleDefault handler:nil]];
        dispatch_async(dispatch_get_main_queue(), ^{
            if(MCDDiagnosticPresenter(w)==top&&!top.presentedViewController)[top presentViewController:notice animated:YES completion:nil];
        });
    }else MCDSkinFinding=@"已匹配默认首页，等待图像加载后自动重试保存";
}
static void MCDApplySkin(UIWindow *w,UIViewController *top){
    if(MCDSkinCapturePending){MCDCaptureSkinPending(w,top);return;}
    if(!MCDSkinEnabled){MCDRestoreSkin();return;}
    UITabBarController *tabs=MCDEntryContext(w,top);
    if(!tabs||tabs.selectedIndex!=0){MCDRestoreSkin();return;}
    NSArray *targets=MCDSkinTargets(w,top);
    if(!targets){MCDRestoreSkin();if(MCDSkinEnabled)MCDSkinFinding=@"未匹配到当前首页皮肤控件";return;}
    if(!MCDSkinEnabled)return;MCDLoadSkin();if(MCDSkinImages.count!=3){MCDSkinFinding=@"尚未保存默认图片，请先执行离线采集";return;}
    if(!MCDSkinOriginals){MCDSkinOriginals=[NSMapTable weakToStrongObjectsMapTable];MCDSkinReplacements=[NSMapTable weakToStrongObjectsMapTable];}
    for(UIImageView *old in MCDSkinOriginals.keyEnumerator.allObjects)if(![targets containsObject:old]){
        id r=[MCDSkinReplacements objectForKey:old],o=[MCDSkinOriginals objectForKey:old];
        if(old.image==(r==NSNull.null?nil:r))old.image=o==NSNull.null?nil:o;
        [MCDSkinOriginals removeObjectForKey:old];[MCDSkinReplacements removeObjectForKey:old];
    }
    UIImageView *background=targets[2];
    if(MCDSkinHeader!=background){MCDRestoreSkinHeader();MCDSkinHeader=background;MCDSkinOriginalHeaderFrame=background.frame;}
    CGRect f=background.frame;
    CGFloat expected=CGRectGetWidth(background.superview.bounds)*168.0/440.0;
    // Shrink only the decorative image view, never the parent/ordering cards.
    if(fabs(f.size.height-expected)>1){
        if(!MCDSkinFrameEqual(f,MCDSkinAppliedHeaderFrame))MCDSkinOriginalHeaderFrame=f;
        f.size.height=expected;MCDSkinAppliedHeaderFrame=f;background.frame=f;
    }else MCDSkinAppliedHeaderFrame=f;
    for(NSUInteger i=0;i<3;i++){
        id obj=targets[i];if(![obj isKindOfClass:UIImageView.class])continue;
        UIImageView *v=obj;id image=MCDSkinImages[i];
        if(v.image!=(image==NSNull.null?nil:image)){
            [MCDSkinOriginals setObject:v.image?:NSNull.null forKey:v];
            [MCDSkinReplacements setObject:image forKey:v];
            v.image=image==NSNull.null?nil:image;
        }
    }
}
