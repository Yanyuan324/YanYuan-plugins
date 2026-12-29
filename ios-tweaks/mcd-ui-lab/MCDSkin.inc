// User explicitly saves the currently displayed default app assets while
// offline. Only image objects on the two ordering cards and verified hero
// background; no screenshots, network rules, or changes to ordering actions.
static BOOL MCDSkinEnabled=NO,MCDSkinCapturePending=NO;
static NSString *MCDSkinFinding=@"无网默认首页保存后可启用";
static CFAbsoluteTime MCDSkinNextSaveAttempt=0;
static NSArray *MCDSkinImages;
static NSMapTable<UIImageView *,id> *MCDSkinOriginals,*MCDSkinReplacements;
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
    if(images[0]==NSNull.null||images[1]==NSNull.null)return;
    MCDSkinImages=[images copy];MCDSkinFinding=@"默认皮肤已保存在本机";
}
static void MCDSkinFindLabels(UIView *v,UIWindow *w,NSMutableArray<UIImageView *> *left,NSMutableArray<UIImageView *> *right,NSUInteger depth,NSUInteger *budget){
    if(!v||depth>24||!*budget||!MCDLive(v,w)||MCDSkipText(v))return;--*budget;
    if([v isKindOfClass:UILabel.class]){
        NSString *title=MCDTitle(v);
        if([title isEqualToString:@"麦乐送"]||[title isEqualToString:@"到店取餐"]){
            for(UIView *p=v.superview;p&&p!=w;p=p.superview){
                if(![p isKindOfClass:UIImageView.class])continue;
                CGRect f=MCDRect(p,w);
                if(fabs(f.size.width-205)<10&&fabs(f.size.height-205)<10&&MCDHasTap(p)){
                    NSMutableArray *out=[title isEqualToString:@"麦乐送"]?left:right;
                    if(![out containsObject:p])[out addObject:(UIImageView *)p];break;
                }
            }
        }
    }
    for(UIView *child in v.subviews)MCDSkinFindLabels(child,w,left,right,depth+1,budget);
}
static NSArray *MCDSkinTargets(UIWindow *w,UIViewController *top) {
    if(!w||!top||!MCDTabs(top)||MCDTabs(top).selectedIndex!=0)return nil;
    NSMutableArray *left=[NSMutableArray array],*right=[NSMutableArray array];NSUInteger budget=4000;
    MCDSkinFindLabels(top.viewIfLoaded,w,left,right,0,&budget);
    if(!budget||left.count!=1||right.count!=1)return nil;
    UIImageView *a=left[0],*b=right[0];if(a.superview!=b.superview)return nil;
    CGRect x=MCDRect(a,w),y=MCDRect(b,w);
    if(fabs(CGRectGetMaxX(x)-CGRectGetMinX(y))>10||fabs(CGRectGetMinY(x)-CGRectGetMinY(y))>3)return nil;
    UITableViewCell *cell=MCDCell(a);if(!cell||cell!=MCDCell(b))return nil;
    NSMutableArray *bg=[NSMutableArray array];
    for(UIView *v in cell.subviews)if([v isKindOfClass:UIImageView.class]&&v!=a&&v!=b&&CGRectGetWidth(MCDRect(v,w))>CGRectGetWidth(w.bounds)*0.95)[bg addObject:v];
    for(UIView *v in cell.contentView.subviews)if([v isKindOfClass:UIImageView.class]&&v!=a&&v!=b&&CGRectGetWidth(MCDRect(v,w))>CGRectGetWidth(w.bounds)*0.95)[bg addObject:v];
    if(bg.count>1)return nil;
    return @[a,b,bg.firstObject?:NSNull.null];
}
static void MCDRestoreSkin(void){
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
        if(!image){if(i<2)return NO;[encoded addObject:@"none"];[images addObject:NSNull.null];continue;}
        NSData *bytes=UIImagePNGRepresentation(image);if(!bytes.length||bytes.length>=4000000)return NO;
        [encoded addObject:bytes];[images addObject:image];
    }
    NSData *data=[NSPropertyListSerialization dataWithPropertyList:encoded format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil];
    if(!data.length||data.length>=12000000||![data writeToURL:MCDSkinURL() options:NSDataWritingAtomic|NSDataWritingFileProtectionComplete error:nil])return NO;
    MCDSkinImages=images;return YES;
}
static void MCDApplySkin(UIWindow *w,UIViewController *top){
    if(!MCDSkinEnabled&&!MCDSkinCapturePending){MCDRestoreSkin();return;}
    UITabBarController *tabs=MCDEntryContext(w,top);
    if(!tabs||tabs.selectedIndex!=0){MCDRestoreSkin();return;}
    BOOL offlineCandidate=tabs.viewControllers.count==4 && MCDHomeState(w,top,NO);
    NSArray *targets=MCDSkinTargets(w,top);
    if(MCDSkinCapturePending){
        // The user armed a capture and opened the offline default homepage.
        // Never paint cached images before the new capture has finished.
        MCDRestoreSkin();
        if(!offlineCandidate){MCDSkinFinding=@"等待离线四项底栏的默认首页";return;}
        if(!targets){MCDSkinFinding=@"已识别四项首页，未匹配到默认皮肤的图像控件";return;}
        CFAbsoluteTime now=CFAbsoluteTimeGetCurrent();
        if(now<MCDSkinNextSaveAttempt)return;
        MCDSkinNextSaveAttempt=now+3.0;
        if(MCDSaveCurrentSkin(targets)){
            MCDSkinCapturePending=NO;MCDSkinNextSaveAttempt=0;
            MCDSkinEnabled=YES;MCDSkinFinding=@"已保存当前首页图像，联网后可使用";MCDSavePreferences();
            UIAlertController *notice=[UIAlertController alertControllerWithTitle:@"默认首页皮肤已保存" message:@"恢复联网后将使用刚刚保存的图像。"
                preferredStyle:UIAlertControllerStyleAlert];
            [notice addAction:[UIAlertAction actionWithTitle:@"确定" style:UIAlertActionStyleDefault handler:nil]];
            dispatch_async(dispatch_get_main_queue(), ^{
                if(MCDDiagnosticPresenter(w)==top&&!top.presentedViewController)
                    [top presentViewController:notice animated:YES completion:nil];
            });
            return;
        }
        MCDSkinFinding=@"已找到控件，等待图像加载后自动重试保存";return;
    }
    if(!targets){MCDRestoreSkin();if(MCDSkinEnabled)MCDSkinFinding=@"未匹配到当前首页皮肤控件";return;}
    if(!MCDSkinEnabled)return;MCDLoadSkin();if(MCDSkinImages.count!=3){MCDSkinFinding=@"尚未保存默认图片，请先执行离线采集";return;}
    if(!MCDSkinOriginals){MCDSkinOriginals=[NSMapTable weakToStrongObjectsMapTable];MCDSkinReplacements=[NSMapTable weakToStrongObjectsMapTable];}
    for(UIImageView *old in MCDSkinOriginals.keyEnumerator.allObjects)if(![targets containsObject:old]){
        id r=[MCDSkinReplacements objectForKey:old],o=[MCDSkinOriginals objectForKey:old];
        if(old.image==(r==NSNull.null?nil:r))old.image=o==NSNull.null?nil:o;
        [MCDSkinOriginals removeObjectForKey:old];[MCDSkinReplacements removeObjectForKey:old];
    }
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
