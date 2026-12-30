// User explicitly saves the currently displayed default app assets while
// offline. Only image objects on the two ordering cards and verified hero
// background; no screenshots, network rules, or changes to ordering actions.
// Generated from the three user-exported PNGs, never from screenshots.
#if __has_include("MCDEmbeddedSkin.inc")
#include "MCDEmbeddedSkin.inc"
#define MCD_HAS_EMBEDDED_SKIN 1
#else
#define MCD_HAS_EMBEDDED_SKIN 0
#endif
static NSData *MCDSkinEmbeddedData(void){
#if MCD_HAS_EMBEDDED_SKIN
    return [NSData dataWithBytesNoCopy:(void *)MCDSkinEmbeddedBytes length:sizeof(MCDSkinEmbeddedBytes) freeWhenDone:NO];
#else
    return nil;
#endif
}
// V48: the native art now exists in one image coordinate space.
// Do not render two separately sized panes for the captured default.
#include "MCDWholeSkin.inc"
static BOOL MCDSkinUseWholeArt=NO;
static UIImage *MCDSkinWholeArt;
static BOOL MCDSkinIsEmbeddedDefault(NSData *data){
    NSData *embedded=MCDSkinEmbeddedData();
    if(!data.length||!embedded.length||data.length>=12000000)return NO;
    if([data isEqualToData:embedded])return YES;
    id local=[NSPropertyListSerialization propertyListWithData:data options:NSPropertyListImmutable format:nil error:nil];
    id original=[NSPropertyListSerialization propertyListWithData:embedded options:NSPropertyListImmutable format:nil error:nil];
    return [local isKindOfClass:NSArray.class]&&[original isKindOfClass:NSArray.class]&&
           [(NSArray *)local isEqualToArray:(NSArray *)original];
}
static UIImage *MCDSkinWholeArtwork(void){
    if(!MCDSkinUseWholeArt)return nil;
    if(!MCDSkinWholeArt){
        NSData *data=[NSData dataWithBytesNoCopy:(void *)MCDSkinWholeArtworkBytes length:sizeof(MCDSkinWholeArtworkBytes) freeWhenDone:NO];
        UIImage *image=[UIImage imageWithData:data];
        if(image.CGImage&&CGImageGetWidth(image.CGImage)==1014&&CGImageGetHeight(image.CGImage)==555)MCDSkinWholeArt=image;
    }
    return MCDSkinWholeArt;
}
static BOOL MCDClassicHeaderEnabled=NO;
static BOOL MCDSkinEnabled=NO,MCDSkinCapturePending=NO,MCDSkinCaptureReady=NO;
static NSString *MCDSkinFinding=@"插件已内置默认首页皮肤";
static CFAbsoluteTime MCDSkinNextSaveAttempt=0;
static NSArray *MCDSkinImages;
static NSMapTable<UIImageView *,id> *MCDSkinOriginals,*MCDSkinReplacements;
static __weak UIImageView *MCDSkinHeader;
static UIImageView *MCDSkinHeaderCover,*MCDClassicArtView;
static UIView *MCDClassicYellowSurface;
static CAShapeLayer *MCDClassicCurveMask,*MCDClassicShadowLayer;
static CALayer *MCDSkinCardShadowLayer;
static UIImage *MCDClassicNativeArt;
static __weak UIImage *MCDClassicCheckedArt;
static BOOL MCDSkinTargetStillApplied(UIImageView *v,UIImage *expected);
// Native app repeatedly replaces the header's image and its height. The
// child cover tracks the exact verified header bounds; it does not intercept
// touch, live outside the header, or change the parent/ordering layout.
static BOOL MCDSkinHeaderCoverValid(void){
    if(!MCDSkinHeader||MCDSkinImages.count!=3)return NO;
    if(!MCDSkinUseWholeArt&&!MCDClassicHeaderEnabled)return MCDSkinTargetStillApplied(MCDSkinHeader,MCDSkinImages[2]);
    return MCDSkinHeaderCover&&MCDSkinHeaderCover.superview==MCDSkinHeader&&
        MCDSkinHeaderCover.image==(MCDClassicHeaderEnabled?nil:MCDSkinImages[2])&&!MCDSkinHeaderCover.hidden&&
        CGRectEqualToRect(MCDSkinHeaderCover.frame,MCDSkinHeader.bounds)&&
        (!MCDClassicHeaderEnabled||(MCDClassicYellowSurface.superview==MCDSkinHeaderCover&&MCDClassicCurveMask.path&&MCDClassicShadowLayer.superlayer==MCDSkinHeaderCover.layer));
}
// The original decorative header may contain the seasonal mascot. Only
// retain an actual yellow native asset, never fabricate or move live controls.
static BOOL MCDClassicYellowAsset(UIImage *image){
    CGImageRef cg=image.CGImage;if(!cg||CGImageGetWidth(cg)<40||CGImageGetHeight(cg)<20)return NO;
    unsigned char pixels[8*8*4]={0};
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(pixels,8,8,8,8*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);if(!ctx)return NO;
    CGContextDrawImage(ctx,CGRectMake(0,0,8,8),cg);CGContextRelease(ctx);
    unsigned n=0;for(unsigned y=1;y<7;y++)for(unsigned x=0;x<3;x++){
        const unsigned char *p=pixels+(y*8+x)*4;
        if(p[3]>220&&p[0]>205&&p[1]>105&&p[1]<235&&p[2]<110)n++;
    }
    return n>=8;
}
static void MCDSkinEnsureHeaderCover(UIImageView *header){
    if((!MCDSkinUseWholeArt&&!MCDClassicHeaderEnabled)||!header||header!=MCDSkinHeader||MCDSkinImages.count!=3)return;
    if(MCDSkinHeaderCover.superview!=header){
        [MCDSkinHeaderCover removeFromSuperview];MCDClassicArtView=nil;MCDClassicYellowSurface=nil;MCDClassicCurveMask=nil;[MCDClassicShadowLayer removeFromSuperlayer];MCDClassicShadowLayer=nil;
        MCDSkinHeaderCover=[[UIImageView alloc] initWithFrame:header.bounds];
        MCDSkinHeaderCover.userInteractionEnabled=NO;MCDSkinHeaderCover.accessibilityElementsHidden=YES;
        MCDSkinHeaderCover.backgroundColor=[UIColor colorWithWhite:240.0/255.0 alpha:1];
        MCDSkinHeaderCover.opaque=YES;MCDSkinHeaderCover.contentMode=UIViewContentModeScaleToFill;
        MCDSkinHeaderCover.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
        [header addSubview:MCDSkinHeaderCover];
        MCDLogRecord(@"skin_header_cover_installed",header,0,0,0,NO);
    }
    MCDSkinHeaderCover.frame=header.bounds;
    UIColor *color=[UIColor colorWithWhite:240.0/255.0 alpha:1];
    if(![MCDSkinHeaderCover.backgroundColor isEqual:color])MCDSkinHeaderCover.backgroundColor=color;
    UIImage *image=MCDClassicHeaderEnabled?nil:MCDSkinImages[2];if(MCDSkinHeaderCover.image!=image)MCDSkinHeaderCover.image=image;
    if(MCDClassicHeaderEnabled){
        // Keep an opaque neutral base below the arc so a seasonal image
        // cannot reappear even if the native header changes its height.
        if(MCDClassicYellowSurface.superview!=MCDSkinHeaderCover){
            MCDClassicYellowSurface=[UIView new];MCDClassicYellowSurface.userInteractionEnabled=NO;
            MCDClassicYellowSurface.accessibilityElementsHidden=YES;
            MCDClassicYellowSurface.backgroundColor=[UIColor colorWithRed:1 green:0.7569 blue:0.0275 alpha:1];
            MCDClassicCurveMask=[CAShapeLayer layer];MCDClassicCurveMask.fillColor=UIColor.blackColor.CGColor;
            MCDClassicYellowSurface.layer.mask=MCDClassicCurveMask;
            [MCDSkinHeaderCover addSubview:MCDClassicYellowSurface];
            MCDClassicShadowLayer=[CAShapeLayer layer];MCDClassicShadowLayer.fillColor=MCDClassicYellowSurface.backgroundColor.CGColor;
            MCDClassicShadowLayer.shadowColor=UIColor.blackColor.CGColor;MCDClassicShadowLayer.shadowOpacity=.11;
            MCDClassicShadowLayer.shadowRadius=4;MCDClassicShadowLayer.shadowOffset=CGSizeMake(0,2);
            [MCDSkinHeaderCover.layer insertSublayer:MCDClassicShadowLayer below:MCDClassicYellowSurface.layer];
        }
        CGRect bounds=MCDSkinHeaderCover.bounds;CGFloat width=CGRectGetWidth(bounds),k=width/440.0;
        if(MCDClassicShadowLayer.superlayer!=MCDSkinHeaderCover.layer)[MCDSkinHeaderCover.layer insertSublayer:MCDClassicShadowLayer below:MCDClassicYellowSurface.layer];
        if(!CGRectEqualToRect(MCDClassicYellowSurface.frame,bounds)||!MCDClassicCurveMask.path){
            [CATransaction begin];[CATransaction setDisableActions:YES];
            MCDClassicYellowSurface.frame=bounds;MCDClassicCurveMask.frame=MCDClassicYellowSurface.bounds;
            UIBezierPath *path=[UIBezierPath bezierPath];[path moveToPoint:CGPointZero];
            [path addLineToPoint:CGPointMake(width,0)];[path addLineToPoint:CGPointMake(width,180*k)];
            [path addCurveToPoint:CGPointMake(0,180*k) controlPoint1:CGPointMake(width-30*k,244*k) controlPoint2:CGPointMake(30*k,244*k)];
            [path closePath];MCDClassicCurveMask.path=path.CGPath;MCDClassicShadowLayer.frame=bounds;MCDClassicShadowLayer.path=path.CGPath;MCDClassicShadowLayer.shadowPath=path.CGPath;[CATransaction commit];
        }
        if(header.image&&header.image!=MCDClassicCheckedArt){
            MCDClassicCheckedArt=header.image;if(MCDClassicYellowAsset(header.image)){MCDClassicNativeArt=header.image;MCDLogRecord(@"skin_classic_native_art",header,1,0,0,NO);}
        }
        if(MCDClassicNativeArt){
            if(MCDClassicArtView.superview!=MCDClassicYellowSurface){
                MCDClassicArtView=[UIImageView new];MCDClassicArtView.userInteractionEnabled=NO;
                MCDClassicArtView.accessibilityElementsHidden=YES;MCDClassicArtView.contentMode=UIViewContentModeScaleToFill;
                MCDSkinHeaderCover.clipsToBounds=YES;[MCDClassicYellowSurface addSubview:MCDClassicArtView];
            }
            CGRect f=CGRectOffset(MCDSkinHeaderCover.bounds,-16.0*CGRectGetWidth(header.bounds)/440.0,0);
            if(!CGRectEqualToRect(MCDClassicArtView.frame,f))MCDClassicArtView.frame=f;
            if(MCDClassicArtView.image!=MCDClassicNativeArt)MCDClassicArtView.image=MCDClassicNativeArt;
        }
    }else{[MCDClassicYellowSurface removeFromSuperview];MCDClassicArtView=nil;MCDClassicYellowSurface=nil;MCDClassicCurveMask=nil;[MCDClassicShadowLayer removeFromSuperlayer];MCDClassicShadowLayer=nil;}
    if(header.subviews.lastObject!=MCDSkinHeaderCover)[header bringSubviewToFront:MCDSkinHeaderCover];
}
static CGRect MCDSkinOriginalHeaderFrame,MCDSkinAppliedHeaderFrame;
static CALayer *MCDSkinPairLayer;
static __weak UIView *MCDSkinPairHost;
static __weak UIImageView *MCDSkinPairLeft,*MCDSkinPairRight;
static CGRect MCDSkinPairLeftFrame,MCDSkinPairRightFrame;
static NSArray *MCDSkinPairStamp;
// V59: approved A emblem, native vector art with a restrained metallic
// sweep. It is decorative only; no order data or network requests.
// The original app's real order/status controls are never replaced.
static BOOL MCDHomeEmblemEnabled=NO;
static UIView *MCDHomeEmblemView;
static CAGradientLayer *MCDHomeEmblemGradient;
static __weak UIViewController *MCDHomeEmblemRoot;
static void MCDHomeEmblemPause(void){
    [MCDHomeEmblemGradient removeAnimationForKey:@"mcd.gold.sweep"];
}
static void MCDHomeEmblemRemove(void){
    MCDHomeEmblemPause();[MCDHomeEmblemView removeFromSuperview];
    MCDHomeEmblemView=nil;MCDHomeEmblemGradient=nil;MCDHomeEmblemRoot=nil;
}
static UIBezierPath *MCDHomeEmblemArtwork(CGSize size){
    UIBezierPath *p=[UIBezierPath bezierPath];
    // Large golden arches behind the grouped food illustrations.
    [p moveToPoint:CGPointMake(70,70)];
    [p addCurveToPoint:CGPointMake(95,12) controlPoint1:CGPointMake(75,36) controlPoint2:CGPointMake(83,12)];
    [p addCurveToPoint:CGPointMake(116,70) controlPoint1:CGPointMake(108,12) controlPoint2:CGPointMake(114,42)];
    [p addCurveToPoint:CGPointMake(137,12) controlPoint1:CGPointMake(118,42) controlPoint2:CGPointMake(124,12)];
    [p addCurveToPoint:CGPointMake(160,63) controlPoint1:CGPointMake(150,12) controlPoint2:CGPointMake(158,39)];
    // Fries sticks and folded paper carton, left of hamburger.
    [p moveToPoint:CGPointMake(13,76)];[p addLineToPoint:CGPointMake(10,61)];[p addQuadCurveToPoint:CGPointMake(17,59) controlPoint:CGPointMake(10,57)];[p addLineToPoint:CGPointMake(19,81)];
    [p moveToPoint:CGPointMake(22,82)];[p addLineToPoint:CGPointMake(22,53)];[p addQuadCurveToPoint:CGPointMake(29,53) controlPoint:CGPointMake(26,48)];[p addLineToPoint:CGPointMake(29,85)];
    [p moveToPoint:CGPointMake(33,85)];[p addLineToPoint:CGPointMake(34,46)];[p addQuadCurveToPoint:CGPointMake(42,46) controlPoint:CGPointMake(38,42)];[p addLineToPoint:CGPointMake(42,85)];
    [p moveToPoint:CGPointMake(47,84)];[p addLineToPoint:CGPointMake(49,55)];[p addQuadCurveToPoint:CGPointMake(56,55) controlPoint:CGPointMake(53,50)];[p addLineToPoint:CGPointMake(55,81)];
    [p moveToPoint:CGPointMake(60,79)];[p addLineToPoint:CGPointMake(63,62)];[p addQuadCurveToPoint:CGPointMake(69,65) controlPoint:CGPointMake(69,58)];[p addLineToPoint:CGPointMake(66,75)];
    [p moveToPoint:CGPointMake(7,72)];[p addCurveToPoint:CGPointMake(68,73) controlPoint1:CGPointMake(20,90) controlPoint2:CGPointMake(51,96)];
    [p addLineToPoint:CGPointMake(72,72)];[p addLineToPoint:CGPointMake(68,83)];
    [p moveToPoint:CGPointMake(7,72)];[p addLineToPoint:CGPointMake(18,128)];[p addQuadCurveToPoint:CGPointMake(59,128) controlPoint:CGPointMake(37,125)];
    // Small arches on carton, kept intentionally understated.
    [p moveToPoint:CGPointMake(30,113)];[p addQuadCurveToPoint:CGPointMake(37,97) controlPoint:CGPointMake(32,96)];[p addQuadCurveToPoint:CGPointMake(43,113) controlPoint:CGPointMake(42,97)];[p addQuadCurveToPoint:CGPointMake(48,97) controlPoint:CGPointMake(44,97)];[p addQuadCurveToPoint:CGPointMake(55,113) controlPoint:CGPointMake(52,96)];
    // Hamburger, with filled-looking but open outline bun and stacked layers.
    [p moveToPoint:CGPointMake(65,98)];[p addCurveToPoint:CGPointMake(97,76) controlPoint1:CGPointMake(64,85) controlPoint2:CGPointMake(78,76)];
    [p addCurveToPoint:CGPointMake(130,98) controlPoint1:CGPointMake(117,76) controlPoint2:CGPointMake(132,85)];[p addLineToPoint:CGPointMake(65,98)];
    [p appendPath:[UIBezierPath bezierPathWithRoundedRect:CGRectMake(63,100,69,8) cornerRadius:4]];
    [p moveToPoint:CGPointMake(66,112)];[p addLineToPoint:CGPointMake(88,112)];[p addLineToPoint:CGPointMake(99,117)];[p addLineToPoint:CGPointMake(110,112)];[p addLineToPoint:CGPointMake(130,112)];
    [p appendPath:[UIBezierPath bezierPathWithRoundedRect:CGRectMake(62,116,72,7) cornerRadius:3.5]];
    [p moveToPoint:CGPointMake(65,124)];[p addQuadCurveToPoint:CGPointMake(74,133) controlPoint:CGPointMake(66,133)];[p addLineToPoint:CGPointMake(121,133)];[p addQuadCurveToPoint:CGPointMake(132,124) controlPoint:CGPointMake(131,133)];
    // Cola cup, lid, and a bent straw, right of hamburger.
    [p moveToPoint:CGPointMake(132,79)];[p addLineToPoint:CGPointMake(137,70)];[p addLineToPoint:CGPointMake(169,70)];[p addLineToPoint:CGPointMake(174,79)];
    [p moveToPoint:CGPointMake(153,70)];[p addLineToPoint:CGPointMake(160,52)];[p addLineToPoint:CGPointMake(176,48)];[p addLineToPoint:CGPointMake(178,53)];[p addLineToPoint:CGPointMake(165,57)];[p addLineToPoint:CGPointMake(161,70)];
    [p appendPath:[UIBezierPath bezierPathWithRoundedRect:CGRectMake(128,80,48,7) cornerRadius:3]];
    [p moveToPoint:CGPointMake(135,88)];[p addLineToPoint:CGPointMake(140,131)];[p addLineToPoint:CGPointMake(167,131)];[p addLineToPoint:CGPointMake(173,88)];
    [p applyTransform:CGAffineTransformMakeScale(size.width/180.0,size.height/140.0)];
    return p;
}
static BOOL MCDHomeEmblemOccupied(UIView *view,UIView *root,UIWindow *w,CGRect region,NSUInteger depth,NSUInteger *budget){
    if(!view||view==MCDHomeEmblemView||!MCDLive(view,w)||depth>25||!(*budget))return NO;--*budget;
    CGRect f=[view convertRect:view.bounds toView:root];
    if(!CGRectIntersectsRect(f,region))return NO;
    CGRect intersect=CGRectIntersection(f,region);
    BOOL intersects=intersect.size.width>3&&intersect.size.height>3;
    if(intersects&&view!=root){
        if([view isKindOfClass:UILabel.class]&&((UILabel *)view).text.length)return YES;
        if([view isKindOfClass:UIControl.class]&&view.userInteractionEnabled)return YES;
        if([view isKindOfClass:UITextView.class]||[view isKindOfClass:UITextField.class])return YES;
        // Full-width decorative backgrounds are not content. Bounded live
        // images (including order/status icons) must stay unobstructed.
        if([view isKindOfClass:UIImageView.class]&&((UIImageView *)view).image&&f.size.width<root.bounds.size.width*.8)return YES;
    }
    for(UIView *child in view.subviews)if(MCDHomeEmblemOccupied(child,root,w,region,depth+1,budget))return YES;
    return NO;
}
static void MCDHomeEmblemApply(UIWindow *w,UIViewController *root){
    if(!MCDHomeEmblemEnabled||!MCDSkinEnabled||!MCDSkinPairHost||!MCDSkinPairLayer||
       MCDSkinPairLayer.superlayer!=MCDSkinPairHost.layer||!w||!root||MCDTop(w.rootViewController)!=root||
       !MCDSafeEndpointRoot(w,root)||MCDSafeEndpointRoot(w,root).selectedIndex!=0||
       !MCDInside(MCDSkinPairHost,root.viewIfLoaded)||
       !MCDShortcutsEnabled||!MCDMarketingEnabled||!MCDYellowEnabled||
       !MCDShortcutsApplied||!MCDMarketingApplied||!MCDYellowApplied||
       !MCDShortcutsContent.hidden||!MCDMarketingContent.hidden||!MCDYellowContent.hidden){
        MCDHomeEmblemRemove();return;
    }
    UIView *view=root.viewIfLoaded;
    CGRect card=[MCDSkinPairHost convertRect:MCDSkinPairLayer.frame toView:view];
    CGFloat width=MIN(146.0,view.bounds.size.width*.32),height=width*140.0/180.0;
    CGFloat bottom=MIN(CGRectGetMaxY(view.bounds),CGRectGetMaxY([w convertRect:w.safeAreaLayoutGuide.layoutFrame toView:view])-92);
    CGFloat top=CGRectGetMaxY(card)+32;
    if(bottom-top<height+26||width<90){MCDHomeEmblemRemove();return;}
    CGRect frame=CGRectMake(CGRectGetMidX(view.bounds)-width/2,(top+bottom-height)/2,width,height);
    NSUInteger budget=2800;
    if(MCDHomeEmblemOccupied(view,view,w,CGRectInset(frame,-10,-10),0,&budget)||!budget){
        MCDHomeEmblemRemove();MCDLogRecord(@"home_emblem_occupied",root,1,0,0,YES);return;
    }
    if(MCDHomeEmblemRoot!=root||MCDHomeEmblemView.superview!=view){MCDHomeEmblemRemove();}
    if(!MCDHomeEmblemView){
        MCDHomeEmblemRoot=root;MCDHomeEmblemView=[[UIView alloc] initWithFrame:frame];
        MCDHomeEmblemView.userInteractionEnabled=NO;MCDHomeEmblemView.accessibilityElementsHidden=YES;
        MCDHomeEmblemView.backgroundColor=UIColor.clearColor;
        MCDHomeEmblemGradient=[CAGradientLayer layer];MCDHomeEmblemGradient.startPoint=CGPointMake(0,.7);MCDHomeEmblemGradient.endPoint=CGPointMake(1,.25);
        UIColor *dark=[UIColor colorWithRed:.64 green:.43 blue:.13 alpha:1],*gold=[UIColor colorWithRed:.82 green:.61 blue:.24 alpha:1],*shine=[UIColor colorWithRed:.96 green:.84 blue:.55 alpha:1];
        MCDHomeEmblemGradient.colors=@[(__bridge id)dark.CGColor,(__bridge id)gold.CGColor,(__bridge id)shine.CGColor,(__bridge id)gold.CGColor,(__bridge id)dark.CGColor];
        MCDHomeEmblemGradient.locations=@[@0,@.25,@.50,@.75,@1];[MCDHomeEmblemView.layer addSublayer:MCDHomeEmblemGradient];
        [view addSubview:MCDHomeEmblemView];
        MCDLogRecord(@"home_emblem_installed",root,0,0,0,NO);
    }
    [CATransaction begin];[CATransaction setDisableActions:YES];
    if(!CGRectEqualToRect(MCDHomeEmblemView.frame,frame)||!MCDHomeEmblemGradient.mask){
        MCDHomeEmblemView.frame=frame;MCDHomeEmblemGradient.frame=MCDHomeEmblemView.bounds;
        CAShapeLayer *mask=[CAShapeLayer layer];mask.frame=MCDHomeEmblemView.bounds;
        mask.path=MCDHomeEmblemArtwork(frame.size).CGPath;mask.fillColor=UIColor.clearColor.CGColor;
        mask.strokeColor=UIColor.blackColor.CGColor;mask.lineWidth=2.5*width/180.0;mask.lineCap=kCALineCapRound;mask.lineJoin=kCALineJoinRound;
        MCDHomeEmblemGradient.mask=mask;
    }
    [CATransaction commit];
    if(UIAccessibilityIsReduceMotionEnabled()||UIApplication.sharedApplication.applicationState!=UIApplicationStateActive)MCDHomeEmblemPause();
    else if(![MCDHomeEmblemGradient animationForKey:@"mcd.gold.sweep"]){
        CABasicAnimation *sweep=[CABasicAnimation animationWithKeyPath:@"locations"];
        sweep.fromValue=@[@0,@0,@.02,@.05,@1];sweep.toValue=@[@0,@.95,@.98,@1,@1];
        sweep.duration=5.8;sweep.repeatCount=HUGE_VALF;sweep.timingFunction=[CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionEaseInEaseOut];
        [MCDHomeEmblemGradient addAnimation:sweep forKey:@"mcd.gold.sweep"];
    }
}
static void MCDSkinRemovePair(void){
    MCDHomeEmblemRemove();
    [MCDSkinCardShadowLayer removeFromSuperlayer];MCDSkinCardShadowLayer=nil;
    if(MCDSkinPairLayer)MCDLogRecord(@"skin_pair_removed",MCDSkinPairHost,0,0,0,NO);
    [MCDSkinPairLayer removeFromSuperlayer];MCDSkinPairLayer=nil;MCDSkinPairHost=nil;MCDSkinPairStamp=nil;MCDSkinPairLeft=nil;MCDSkinPairRight=nil;MCDSkinPairLeftFrame=CGRectZero;MCDSkinPairRightFrame=CGRectZero;
}
// V42: app-support data survives cache eviction and in-place updates.
// The legacy cache is retained as a migration fallback, never cleared.
static NSURL *MCDSkinLegacyURL(void){
    NSURL *base=[NSFileManager.defaultManager URLsForDirectory:NSCachesDirectory inDomains:NSUserDomainMask].firstObject;
    return [base URLByAppendingPathComponent:@"MCDUILab-default-home-skin.plist"];
}
static NSURL *MCDSkinURL(void){
    NSURL *base=[NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject;
    NSURL *folder=[base URLByAppendingPathComponent:@"MCDUILab" isDirectory:YES];
    return [folder URLByAppendingPathComponent:@"MCDUILab-default-home-skin.plist"];
}
static NSData *MCDSkinRead(NSURL *url){
    NSNumber *length=nil;
    if(!url||![url getResourceValue:&length forKey:NSURLFileSizeKey error:nil]||
       !length||length.unsignedLongLongValue==0||length.unsignedLongLongValue>=12000000)return nil;
    NSData *data=[NSData dataWithContentsOfURL:url options:0 error:nil];
    return data.length&&data.length<12000000?data:nil;
}
// Only the exact three PNGs created by the original capture are accepted.
// Bound encoded size and PNG IHDR dimensions before decoding.
static NSArray *MCDSkinDecode(NSData *data){
    if(!data.length||data.length>=12000000)return nil;
    id raw=[NSPropertyListSerialization propertyListWithData:data options:NSPropertyListImmutable format:nil error:nil];
    if(![raw isKindOfClass:NSArray.class]||[raw count]!=3)return nil;
    NSMutableArray *images=[NSMutableArray array];
    for(id item in raw){
        if(![item isKindOfClass:NSData.class]||[item length]<24||[item length]>=4000000)return nil;
        const uint8_t *b=[item bytes];
        const uint8_t magic[]={137,80,78,71,13,10,26,10};
        if(memcmp(b,magic,sizeof(magic))||memcmp(b+12,"IHDR",4))return nil;
        uint32_t width=((uint32_t)b[16]<<24)|((uint32_t)b[17]<<16)|((uint32_t)b[18]<<8)|b[19];
        uint32_t height=((uint32_t)b[20]<<24)|((uint32_t)b[21]<<16)|((uint32_t)b[22]<<8)|b[23];
        if(!width||!height||width>8192||height>8192||(uint64_t)width*height>16000000)return nil;
        UIImage *i=[UIImage imageWithData:item];
        if(!i.CGImage||CGImageGetWidth(i.CGImage)!=width||CGImageGetHeight(i.CGImage)!=height)return nil;
        [images addObject:i];
    }
    return [images copy];
}
static BOOL MCDSkinWrite(NSData *data){
    NSURL *url=MCDSkinURL();
    if(!url||![NSFileManager.defaultManager createDirectoryAtURL:[url URLByDeletingLastPathComponent]
        withIntermediateDirectories:YES attributes:nil error:nil])return NO;
    return [data writeToURL:url options:NSDataWritingAtomic|NSDataWritingFileProtectionComplete error:nil];
}
static void MCDLoadSkin(void){
    if(MCDSkinImages)return;
    NSData *stored=MCDSkinRead(MCDSkinURL());
    NSArray *images=MCDSkinDecode(stored);
    if(images){MCDSkinUseWholeArt=MCDSkinIsEmbeddedDefault(stored);MCDSkinImages=images;MCDSkinFinding=@"默认皮肤已长期保存在本机";return;}
    NSData *legacy=MCDSkinRead(MCDSkinLegacyURL());
    images=MCDSkinDecode(legacy);
    if(images){
        MCDSkinUseWholeArt=MCDSkinIsEmbeddedDefault(legacy);MCDSkinImages=images;
        MCDSkinFinding=MCDSkinWrite(legacy)?@"已迁移旧皮肤至长期存储":@"旧皮肤仍可用，长期保存需重试";
        return;
    }
    images=MCDSkinDecode(MCDSkinEmbeddedData());
    if(images){MCDSkinUseWholeArt=YES;MCDSkinImages=images;MCDSkinFinding=@"已加载插件内置默认皮肤";}
}
static NSURL *MCDSkinExportURL(void){
    MCDLoadSkin();
    NSData *data=MCDSkinRead(MCDSkinURL());
    if(MCDSkinDecode(data))return MCDSkinURL();
    data=MCDSkinRead(MCDSkinLegacyURL());
    if(MCDSkinDecode(data))return MCDSkinWrite(data)?MCDSkinURL():MCDSkinLegacyURL();
    data=MCDSkinEmbeddedData();
    return MCDSkinDecode(data)&&MCDSkinWrite(data)?MCDSkinURL():nil;
}
static void MCDRestoreSkin(void);
static BOOL MCDSkinImportURL(NSURL *url){
    BOOL scoped=[url startAccessingSecurityScopedResource];
    NSData *data=MCDSkinRead(url);
    if(scoped)[url stopAccessingSecurityScopedResource];
    NSArray *images=MCDSkinDecode(data);
    if(!images||!MCDSkinWrite(data))return NO;
    MCDRestoreSkin();
    MCDSkinUseWholeArt=MCDSkinIsEmbeddedDefault(data);MCDSkinImages=images;MCDSkinCapturePending=NO;MCDSkinCaptureReady=NO;MCDSkinNextSaveAttempt=0;
    MCDSkinEnabled=YES;MCDSkinFinding=@"已从备份恢复默认皮肤";MCDSavePreferences();
    return YES;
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

// V43: the photographed offline home has two 205pt square cards
// at x15/220 and y114 (the former layout used y132 within its hero).
// Do not require the image to be an immediate interactive parent of
// the title, or require a decorative UIImageView when the default has
// only a solid neutral background. Capture only on exact offline subtitles.
static NSString *MCDSkinCaptureDetail=@"等待默认点餐副标题";
static void MCDSkinOfflineScan(UIView *v,UIWindow *w,NSMutableArray<UIView *> *markers,
                               NSMutableArray<UIImageView *> *pictures,NSUInteger depth,NSUInteger *budget){
    if(!v||!*budget||depth>32||!MCDLive(v,w)||MCDSkipText(v))return;
    --*budget;
    CGRect r=MCDRect(v,w);
    if(!CGRectIntersectsRect(r,w.bounds)||CGRectGetMinY(r)>CGRectGetHeight(w.bounds)*0.55)return;
    NSString *text=MCDTitle(v);
    if(text.length){
        NSString *t=[[text componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet] componentsJoinedByString:@""];
        if([@[@"麦乐送",@"到店取餐",@"30分钟送达",@"无接触收取餐"] containsObject:t])[markers addObject:v];
    }
    if([v isKindOfClass:UIImageView.class]&&((UIImageView *)v).image)[pictures addObject:(UIImageView *)v];
    for(UIView *child in v.subviews)MCDSkinOfflineScan(child,w,markers,pictures,depth+1,budget);
}
static BOOL MCDSkinMarkerIn(NSArray<UIView *> *markers,NSString *title,CGRect frame,UIWindow *w){
    NSUInteger count=0;
    for(UIView *v in markers){
        NSString *text=[[MCDTitle(v) componentsSeparatedByCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet] componentsJoinedByString:@""];
        CGRect q=MCDRect(v,w);
        if([text isEqualToString:title]&&CGRectContainsPoint(frame,CGPointMake(CGRectGetMidX(q),CGRectGetMidY(q))))count++;
    }
    return count==1;
}
static NSArray *MCDSkinOfflineTargets(UIWindow *w,UIViewController *top){
    if(!w||!top||!MCDHomeState(w,top,NO)||MCDSensitiveController(top))return nil;
    UITabBarController *tabs=MCDTabs(top);if(tabs&&tabs.selectedIndex!=0)return nil;
    NSMutableArray<UIView *> *markers=[NSMutableArray array];
    NSMutableArray<UIImageView *> *pictures=[NSMutableArray array];
    NSUInteger budget=6000;
    MCDSkinOfflineScan(top.viewIfLoaded,w,markers,pictures,0,&budget);
    if(!budget){MCDSkinCaptureDetail=@"默认首页扫描超限";return nil;}
    CGRect screen=w.bounds;
    CGFloat k=CGRectGetWidth(screen)/440.0;
    NSMutableArray<UIImageView *> *left=[NSMutableArray array],*right=[NSMutableArray array],*backgrounds=[NSMutableArray array];
    for(UIImageView *v in pictures){
        CGRect r=MCDRect(v,w);CGFloat y=(CGRectGetMinY(r)-CGRectGetMinY(screen))/k;
        BOOL size=fabs(r.size.width/k-205)<8&&fabs(r.size.height/k-205)<8;
        if(size&&y>=100&&y<=150){
            CGRect q=CGRectInset(r,-3*k,-3*k);
            CGFloat x=(CGRectGetMinX(r)-CGRectGetMinX(screen))/k;
            if(fabs(x-15)<7&&MCDSkinMarkerIn(markers,@"麦乐送",q,w)&&MCDSkinMarkerIn(markers,@"30分钟送达",q,w))[left addObject:v];
            if(fabs(x-220)<7&&MCDSkinMarkerIn(markers,@"到店取餐",q,w)&&MCDSkinMarkerIn(markers,@"无接触收取餐",q,w))[right addObject:v];
        }
        if(!v.userInteractionEnabled&&fabs(r.size.width/k-440)<6&&
           fabs((CGRectGetMinX(r)-CGRectGetMinX(screen))/k)<4&&
           y>=-20&&y<=20&&fabs(r.size.height/k-168)<12)[backgrounds addObject:v];
    }
    MCDSkinCaptureDetail=[NSString stringWithFormat:@"离线点餐图 左%lu 右%lu 背景%lu · 标签%lu",
        (unsigned long)left.count,(unsigned long)right.count,(unsigned long)backgrounds.count,(unsigned long)markers.count];
    if(left.count!=1||right.count!=1||backgrounds.count>1)return nil;
    UIImageView *a=left.firstObject,*b=right.firstObject;
    CGRect x=MCDRect(a,w),y=MCDRect(b,w);
    if(a==b||fabs(CGRectGetMaxX(x)-CGRectGetMinX(y))>7*k||
       fabs(CGRectGetMinY(x)-CGRectGetMinY(y))>4*k||
       !CGRectContainsRect(screen,CGRectUnion(x,y)))return nil;
    // The two exact title+subtitle pairs and both independent pane
    // geometries must be present. Zero decorative-image candidates is
    // the observed plain gray offline background, not a capture failure.
    return @[a,b,backgrounds.firstObject?:NSNull.null];
}
static UIImage *MCDSkinNeutralBackground(void){
    // The default screenshot has a plain light gray header. The
    // original two images are still captured without screenshot pixels.
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat defaultFormat];
    format.scale=1;format.opaque=YES;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(2,2) format:format];
    return [renderer imageWithActions:^(UIGraphicsImageRendererContext *ctx){
        CGContextSetFillColorWithColor(ctx.CGContext,[UIColor colorWithWhite:240.0/255.0 alpha:1].CGColor);
        CGContextFillRect(ctx.CGContext,CGRectMake(0,0,2,2));
    }];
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
// V58: exact owned header controls normalize incoming native style writes
// synchronously. No global UILabel/UIImageView hooks or delayed repaint.
@interface MCD58HeaderLock : NSObject
@property(nonatomic,weak) UIView *hero;
@property(nonatomic,weak) UIViewController *root;
@property(nonatomic) Class originalClass;
@property(nonatomic) Class scopedClass;
@property(nonatomic) NSInteger role;
@property(nonatomic,strong) UIColor *nativeColor;
@property(nonatomic,strong) UIColor *nativeTint;
@property(nonatomic,strong) NSAttributedString *nativeAttributed;
@property(nonatomic,strong) UIImage *nativeImage;
@property(nonatomic) BOOL writing;
@end
@implementation MCD58HeaderLock
@end
static char MCD58HeaderKey;
static NSHashTable<UIView *> *MCD58HeaderViews;
static __weak UIViewController *MCDSkinContrastRoot;
static UIColor *MCDSkinDarkText(void){return [UIColor colorWithWhite:0.10 alpha:1];}
static BOOL MCD60ImageRole(NSInteger role){return role==3||role==4;}
static BOOL MCDSkinContrastEnabled(void){return MCDClassicHeaderEnabled||(MCDSkinEnabled&&MCDSkinUseWholeArt);}
static BOOL MCD58HeaderOwned(UIView *v,MCD58HeaderLock *lock){
    if(!lock||!MCDSkinContrastEnabled()||MCDSkinCapturePending||!lock.root||!lock.hero||
       MCDSkinHeader.superview!=lock.hero||!MCDInside(v,lock.hero)||!MCDInside(lock.hero,lock.root.viewIfLoaded))return NO;
    CGRect r=[v convertRect:v.bounds toView:lock.hero];CGFloat scale=lock.hero.bounds.size.width/440.0;
    if(scale<=0)return NO;CGFloat x=CGRectGetMinX(r)/scale,y=CGRectGetMidY(r)/scale;
    return y>=34&&y<=124&&(lock.role==1?x>=0&&x<145:((lock.role==4||lock.role==5)?x>=30&&x<295:x>=250&&x<415));

}
static NSAttributedString *MCD58DarkAttributed(NSAttributedString *value){
    if(!value.length)return value;
    NSMutableAttributedString *next=[value mutableCopy];
    [next addAttribute:NSForegroundColorAttributeName value:MCDSkinDarkText() range:NSMakeRange(0,next.length)];
    return next;
}
static void MCDSkinStatusRefresh(UIViewController *root){
    for(UIViewController *vc=root;vc;vc=vc.parentViewController)[vc setNeedsStatusBarAppearanceUpdate];
}
static void MCD58Release(UIView *v){
    MCD58HeaderLock *s=objc_getAssociatedObject(v,&MCD58HeaderKey);if(!s)return;
    if(object_getClass(v)==s.scopedClass){
        object_setClass(v,s.originalClass);
        if(MCD60ImageRole(s.role)){UIImageView *icon=(UIImageView *)v;icon.image=s.nativeImage;icon.tintColor=s.nativeTint;}
        else{UILabel *label=(UILabel *)v;
            if(s.nativeAttributed&&[s.nativeAttributed.string isEqual:label.text])label.attributedText=s.nativeAttributed;
            label.textColor=s.nativeColor;
        }
    }
    objc_setAssociatedObject(v,&MCD58HeaderKey,nil,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    [MCD58HeaderViews removeObject:v];
}
static void MCDSkinRestoreContrast(void){
    for(UIView *v in MCD58HeaderViews.allObjects)MCD58Release(v);
    UIViewController *previous=MCDSkinContrastRoot;MCDSkinContrastRoot=nil;
    if(previous)MCDSkinStatusRefresh(previous);
}
static BOOL MCD58CoinImageSafe(UIImage *image){
    if(!image)return NO;
    if(image.renderingMode==UIImageRenderingModeAlwaysTemplate||image.isSymbolImage)return YES;
    CGImageRef cg=image.CGImage;if(!cg)return NO;
    unsigned char px[8*8*4]={0};CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef c=CGBitmapContextCreate(px,8,8,8,8*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);if(!c)return NO;CGContextDrawImage(c,CGRectMake(0,0,8,8),cg);CGContextRelease(c);
    unsigned transparent=0,visible=0;for(unsigned i=0;i<64;i++){if(px[i*4+3]<32)transparent++;if(px[i*4+3]>128)visible++;}
    return transparent>=8&&visible>=4;
}
static Class MCD58HeaderSubclass(Class base,BOOL image){
    if(!base)return Nil;
    NSString *name=[NSString stringWithFormat:@"MCD58Header_%@_%p",image?@"Icon":@"Label",base];
    Class sub=NSClassFromString(name);if(sub)return class_getSuperclass(sub)==base?sub:Nil;
    sub=objc_allocateClassPair(base,name.UTF8String,0);if(!sub)return Nil;
    if(image){
        SEL im=@selector(setImage:),tint=@selector(setTintColor:);
        Method a=class_getInstanceMethod(base,im),b=class_getInstanceMethod(base,tint);
        if(!a||!b){objc_disposeClassPair(sub);return Nil;}
        void(*origImage)(id,SEL,UIImage *)=(void(*)(id,SEL,UIImage *))method_getImplementation(a);
        void(*origTint)(id,SEL,UIColor *)=(void(*)(id,SEL,UIColor *))method_getImplementation(b);
        IMP hi=imp_implementationWithBlock(^(UIImageView *v,UIImage *value){
            MCD58HeaderLock *s=objc_getAssociatedObject(v,&MCD58HeaderKey);
            if(MCD58HeaderOwned(v,s)&&!s.writing){
                s.nativeImage=value;s.writing=YES;
                origImage(v,im,MCD58CoinImageSafe(value)?[value imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate]:value);
                origTint(v,tint,MCDSkinDarkText());s.writing=NO;
                MCDLogRecord(@"skin_icon_native_write",v,1,0,0,YES);
            }else origImage(v,im,value);
        });
        IMP ht=imp_implementationWithBlock(^(UIImageView *v,UIColor *value){
            MCD58HeaderLock *s=objc_getAssociatedObject(v,&MCD58HeaderKey);
            if(MCD58HeaderOwned(v,s)&&!s.writing){s.nativeTint=value;origTint(v,tint,MCDSkinDarkText());}
            else origTint(v,tint,value);
        });
        if(!class_addMethod(sub,im,hi,method_getTypeEncoding(a))||!class_addMethod(sub,tint,ht,method_getTypeEncoding(b))){objc_disposeClassPair(sub);return Nil;}
    }else{
        SEL tc=@selector(setTextColor:),at=@selector(setAttributedText:),tx=@selector(setText:);
        Method a=class_getInstanceMethod(base,tc),b=class_getInstanceMethod(base,at),c=class_getInstanceMethod(base,tx);
        if(!a||!b||!c){objc_disposeClassPair(sub);return Nil;}
        void(*origColor)(id,SEL,UIColor *)=(void(*)(id,SEL,UIColor *))method_getImplementation(a);
        void(*origAttr)(id,SEL,NSAttributedString *)=(void(*)(id,SEL,NSAttributedString *))method_getImplementation(b);
        void(*origText)(id,SEL,NSString *)=(void(*)(id,SEL,NSString *))method_getImplementation(c);
        IMP hc=imp_implementationWithBlock(^(UILabel *v,UIColor *value){
            MCD58HeaderLock *s=objc_getAssociatedObject(v,&MCD58HeaderKey);
            if(MCD58HeaderOwned(v,s)&&!s.writing){
                s.nativeColor=value;s.writing=YES;[CATransaction begin];[CATransaction setDisableActions:YES];origColor(v,tc,MCDSkinDarkText());[CATransaction commit];s.writing=NO;
                MCDLogRecord(@"skin_label_native_color",v,s.role,0,0,YES);
            }else origColor(v,tc,value);
        });
        IMP ha=imp_implementationWithBlock(^(UILabel *v,NSAttributedString *value){
            MCD58HeaderLock *s=objc_getAssociatedObject(v,&MCD58HeaderKey);
            if(MCD58HeaderOwned(v,s)&&!s.writing){
                s.nativeAttributed=value;s.writing=YES;[CATransaction begin];[CATransaction setDisableActions:YES];origAttr(v,at,MCD58DarkAttributed(value));origColor(v,tc,MCDSkinDarkText());[CATransaction commit];s.writing=NO;
                MCDLogRecord(@"skin_label_native_attributed",v,s.role,0,0,YES);
            }else origAttr(v,at,value);
        });
        IMP hx=imp_implementationWithBlock(^(UILabel *v,NSString *value){
            MCD58HeaderLock *s=objc_getAssociatedObject(v,&MCD58HeaderKey);
            if(MCD58HeaderOwned(v,s)&&!s.writing){
                s.writing=YES;[CATransaction begin];[CATransaction setDisableActions:YES];origText(v,tx,value);s.nativeAttributed=v.attributedText;if(s.nativeAttributed.length)origAttr(v,at,MCD58DarkAttributed(s.nativeAttributed));origColor(v,tc,MCDSkinDarkText());[CATransaction commit];s.writing=NO;
            }else origText(v,tx,value);
        });
        if(!class_addMethod(sub,tc,hc,method_getTypeEncoding(a))||!class_addMethod(sub,at,ha,method_getTypeEncoding(b))||!class_addMethod(sub,tx,hx,method_getTypeEncoding(c))){objc_disposeClassPair(sub);return Nil;}
    }
    objc_registerClassPair(sub);return sub;
}
static BOOL MCD58Lock(UIView *v,UIView *hero,UIViewController *root,NSInteger role){
    MCD58HeaderLock *s=objc_getAssociatedObject(v,&MCD58HeaderKey);
    if(s&&s.hero==hero&&s.root==root&&s.role==role&&object_getClass(v)==s.scopedClass&&MCD58HeaderOwned(v,s)){
        // A native direct ivar change or a color supplied while the view had
        // zero geometry can bypass a setter. Correct only a real mismatch.
        BOOL repair=NO;s.writing=YES;[CATransaction begin];[CATransaction setDisableActions:YES];
        if(MCD60ImageRole(role)){
            UIImageView *icon=(UIImageView *)v;UIImage *image=icon.image;
            if(MCD58CoinImageSafe(image)&&image.renderingMode!=UIImageRenderingModeAlwaysTemplate){s.nativeImage=image;icon.image=[image imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];repair=YES;}
            if(![icon.tintColor isEqual:MCDSkinDarkText()]){s.nativeTint=icon.tintColor;icon.tintColor=MCDSkinDarkText();repair=YES;}
        }else{
            UILabel *label=(UILabel *)v;NSAttributedString *value=label.attributedText;
            NSAttributedString *dark=MCD58DarkAttributed(value);
            if(value.length&&![value isEqual:dark]){s.nativeAttributed=value;label.attributedText=dark;repair=YES;}
            if(![label.textColor isEqual:MCDSkinDarkText()]){s.nativeColor=label.textColor;label.textColor=MCDSkinDarkText();repair=YES;}
        }
        [CATransaction commit];s.writing=NO;if(repair)MCDLogRecord(@"skin_header_lock_repair",v,role,0,0,YES);return YES;
    }
    if(s)MCD58Release(v);
    Class base=object_getClass(v); NSString *name=NSStringFromClass(base);
    // Fail open for pre-existing dynamic/KVO subclasses.
    if([name hasPrefix:@"NSKVONotifying_"]||[name hasPrefix:@"MCD58Header_"])return NO;
    if(base!=(MCD60ImageRole(role)?UIImageView.class:UILabel.class)&&MCDExactAppClass(name,MCD60ImageRole(role)?UIImageView.class:UILabel.class)!=base)return NO;
    Class scoped=MCD58HeaderSubclass(base,MCD60ImageRole(role));if(!scoped)return NO;
    s=[MCD58HeaderLock new];s.hero=hero;s.root=root;s.originalClass=base;s.scopedClass=scoped;s.role=role;s.writing=YES;
    if(MCD60ImageRole(role)){UIImageView *icon=(UIImageView *)v;s.nativeImage=icon.image;s.nativeTint=icon.tintColor;}
    else {UILabel *label=(UILabel *)v;s.nativeColor=label.textColor;s.nativeAttributed=label.attributedText;}
    objc_setAssociatedObject(v,&MCD58HeaderKey,s,OBJC_ASSOCIATION_RETAIN_NONATOMIC);
    object_setClass(v,scoped);
    [CATransaction begin];[CATransaction setDisableActions:YES];
    if(MCD60ImageRole(role)){UIImageView *icon=(UIImageView *)v;icon.image=[s.nativeImage imageWithRenderingMode:UIImageRenderingModeAlwaysTemplate];icon.tintColor=MCDSkinDarkText();}
    else {UILabel *label=(UILabel *)v;if(s.nativeAttributed.length)label.attributedText=MCD58DarkAttributed(s.nativeAttributed);label.textColor=MCDSkinDarkText();}
    [CATransaction commit];s.writing=NO;
    if(!MCD58HeaderViews)MCD58HeaderViews=[NSHashTable weakObjectsHashTable];[MCD58HeaderViews addObject:v];
    MCDLogRecord(@"skin_header_lock",v,role,0,0,NO);return YES;
}
static void MCDSkinHeaderLabels(UIView *v,UIWindow *w,CGRect hero,CGFloat scale,NSMutableArray *restaurants,NSMutableArray *points,NSMutableArray *icons,NSMutableArray *glyphs,NSUInteger depth,NSUInteger *budget){
    if(!v||!(*budget)||depth>22||!MCDLive(v,w)||MCDSkipText(v))return;--*budget;
    CGRect f=MCDRect(v,w);CGFloat y=(CGRectGetMidY(f)-CGRectGetMinY(hero))/scale;
    if(y>=42&&y<=115&&f.size.height>=4*scale&&f.size.height<=38*scale){
        CGFloat x=(CGRectGetMinX(f)-CGRectGetMinX(hero))/scale;
        if([v isKindOfClass:UILabel.class]){
            UILabel *label=(UILabel *)v;NSString *title=label.text?:@"";
            if(x>=5&&x<135&&f.size.width>=50*scale&&f.size.width<=270*scale&&([title hasSuffix:@"餐厅"]||[title isEqualToString:@"请选择餐厅"]))[restaurants addObject:label];
            if(x>=275&&x<410&&f.size.width>=8*scale&&f.size.width<=100*scale&&[title rangeOfString:@"^[0-9]+([.,][0-9]+)?$" options:NSRegularExpressionSearch].location!=NSNotFound)[points addObject:label];
            if(x>=30&&x<295&&f.size.width<=28*scale&&f.size.height<=28*scale&&
               [@[@"⇄",@"⇆",@"⇌",@"↔",@"↔︎",@"↔️",@"⇋",@"⟷"] containsObject:title])[glyphs addObject:label];
        }else if([v isKindOfClass:UIImageView.class]&&x>=30&&x<405&&f.size.width>=4*scale&&f.size.width<=28*scale&&f.size.height<=28*scale&&MCD58CoinImageSafe(((UIImageView *)v).image))
            [icons addObject:v];
    }
    for(UIView *child in v.subviews)MCDSkinHeaderLabels(child,w,hero,scale,restaurants,points,icons,glyphs,depth+1,budget);
}
static UIImageView *MCD58Coin(NSArray<UIImageView *> *icons,UILabel *points,UIWindow *w,CGFloat scale){
    if(!points)return nil;CGRect p=MCDRect(points,w);NSMutableArray *matches=[NSMutableArray array];
    for(UIImageView *v in icons){
        CGRect f=MCDRect(v,w);CGFloat gap=(CGRectGetMinX(p)-CGRectGetMaxX(f))/scale;
        if(gap>=-2&&gap<=12&&fabs(CGRectGetMidY(f)-CGRectGetMidY(p))<=5*scale)
            [matches addObject:v];
    }
    return matches.count==1?matches.firstObject:nil;
}
static UIView *MCD59RestaurantArrow(NSArray<UIView *> *icons,UILabel *restaurant,UIWindow *w,CGFloat scale){
    if(!restaurant)return nil;CGRect p=MCDRect(restaurant,w);NSMutableArray *matches=[NSMutableArray array];
    for(UIView *v in icons){CGRect f=MCDRect(v,w);CGFloat gap=(CGRectGetMinX(f)-CGRectGetMaxX(p))/scale;
        if(gap>=-3&&gap<=20&&fabs(CGRectGetMidY(f)-CGRectGetMidY(p))<=7*scale&&
           CGRectGetMinX(f)<CGRectGetWidth(w.bounds)*0.67)[matches addObject:v];}
    return matches.count==1?matches.firstObject:nil;
}
static void MCDSkinApplyContrast(UIWindow *w,UIViewController *root){
    if(!w||!root||!MCDSkinContrastEnabled()||!MCDSkinHeaderCoverValid()||
       MCDMenuPending||MCDSettings.presentingViewController||MCDTop(w.rootViewController)!=root||
       !MCDSafeEndpointRoot(w,root)||MCDSafeEndpointRoot(w,root).selectedIndex!=0||!MCDInside(MCDSkinHeader,root.viewIfLoaded))return;
    UIView *hero=MCDSkinHeader.superview;CGRect frame=MCDRect(hero,w);CGFloat scale=frame.size.width/440.0;
    if(scale<=0||fabs(frame.size.width-w.bounds.size.width)>6)return;
    NSMutableArray *restaurants=[NSMutableArray array],*points=[NSMutableArray array],*icons=[NSMutableArray array],*glyphs=[NSMutableArray array];NSUInteger budget=1400;
    MCDSkinHeaderLabels(hero,w,frame,scale,restaurants,points,icons,glyphs,0,&budget);if(!budget)return;
    UILabel *restaurant=restaurants.count==1?restaurants.firstObject:nil,*point=points.count==1?points.firstObject:nil;
    UIImageView *coin=MCD58Coin(icons,point,w,scale);
    NSMutableArray *arrowCandidates=[[icons arrayByAddingObjectsFromArray:glyphs] mutableCopy];if(coin)[arrowCandidates removeObjectIdenticalTo:coin];
    UIView *arrow=MCD59RestaurantArrow(arrowCandidates,restaurant,w,scale);
    UIView *arrowImage=[arrow isKindOfClass:UIImageView.class]?arrow:nil,*arrowLabel=[arrow isKindOfClass:UILabel.class]?arrow:nil;
    // Keep an owned control across temporary nil candidates. Only replace on a
    // positively identified different object or actual ownership change.
    NSArray *targets=@[restaurant?:NSNull.null,point?:NSNull.null,coin?:NSNull.null,arrowImage?:NSNull.null,arrowLabel?:NSNull.null];
    for(UIView *old in MCD58HeaderViews.allObjects){MCD58HeaderLock *s=objc_getAssociatedObject(old,&MCD58HeaderKey);
        id candidate=(s.role>=1&&s.role<=5)?targets[s.role-1]:NSNull.null;
        if(!MCD58HeaderOwned(old,s)||(candidate!=NSNull.null&&candidate!=old))MCD58Release(old);
    }
    NSUInteger locked=0;for(NSUInteger i=0;i<5;i++)if(targets[i]!=NSNull.null&&MCD58Lock(targets[i],hero,root,i+1))locked|=1U<<i;
    MCDLogRecord(@"skin_header_contrast",hero,restaurants.count,points.count,locked,YES);
    MCDLogRecord(@"skin_coin_match",point,icons.count,coin!=nil,(locked&4)!=0,YES);
    MCDLogRecord(@"skin_arrow_match",restaurant,arrowCandidates.count,arrow!=nil,(locked&24)!=0,YES);
    MCDLogRecord(@"skin_arrow_candidates",hero,icons.count,glyphs.count,restaurants.count,YES);
    if(MCDSkinContrastRoot!=root){
        MCDSkinContrastRoot=root;
        static BOOL installed=NO;Class cls=MCDExactAppClass(@"MCDHomePageViewController",UIViewController.class);
        if(!installed&&cls&&object_getClass(root)==cls){
            SEL sel=@selector(preferredStatusBarStyle);Method method=class_getInstanceMethod(cls,sel);
            if(method&&method_getNumberOfArguments(method)==2){
                UIStatusBarStyle (*original)(id,SEL)=(UIStatusBarStyle(*)(id,SEL))method_getImplementation(method);
                IMP hook=imp_implementationWithBlock(^UIStatusBarStyle(UIViewController *vc){
                    UIWindow *window=vc.viewIfLoaded.window;
                    if(vc==MCDSkinContrastRoot&&MCDSkinContrastEnabled()&&window&&
                       MCDSkinHeaderCoverValid()&&MCDTop(window.rootViewController)==vc&&!MCDMenuPending&&
                       !MCDSettings.presentingViewController)return UIStatusBarStyleDarkContent;
                    return original(vc,sel);
                });
                if(class_addMethod(cls,sel,hook,method_getTypeEncoding(method)))installed=YES;
                else {Method own=class_getInstanceMethod(cls,sel);if(own){method_setImplementation(own,hook);installed=YES;}else imp_removeBlock(hook);}
            }
        }
        MCDSkinStatusRefresh(root);
    }
}
static void MCDRestoreSkinHeader(void){
    [MCDSkinCardShadowLayer removeFromSuperlayer];MCDSkinCardShadowLayer=nil;
    MCDSkinRestoreContrast();
    [MCDSkinHeaderCover removeFromSuperview];MCDSkinHeaderCover=nil;MCDClassicArtView=nil;MCDClassicYellowSurface=nil;MCDClassicCurveMask=nil;[MCDClassicShadowLayer removeFromSuperlayer];MCDClassicShadowLayer=nil;MCDClassicNativeArt=nil;MCDClassicCheckedArt=nil;
    if(MCDSkinHeader&&MCDSkinFrameEqual(MCDSkinHeader.frame,MCDSkinAppliedHeaderFrame))
        MCDSkinHeader.frame=MCDSkinOriginalHeaderFrame;
    MCDSkinHeader=nil;
}
static void MCDRestoreSkin(void){
    MCDSkinRemovePair();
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
        if(!image&&i==2)image=MCDSkinNeutralBackground();
        if(!image)return NO;
        NSData *bytes=UIImagePNGRepresentation(image);if(!bytes.length||bytes.length>=4000000)return NO;
        [encoded addObject:bytes];[images addObject:image];
    }
    NSData *data=[NSPropertyListSerialization dataWithPropertyList:encoded format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil];
    if(!MCDSkinDecode(data)||!MCDSkinWrite(data))return NO;
    MCDSkinUseWholeArt=MCDSkinIsEmbeddedDefault(data);MCDSkinImages=images;return YES;
}
static void MCDCaptureSkinPending(UIWindow *w,UIViewController *top) {
    if(!MCDSkinCapturePending||!w||!top||MCDArmed||MCDKeyboard||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||MCDSensitiveController(top))return;
    if(!MCDSkinCaptureReady){MCDSkinFinding=@"已预约，断网后重开应用采集";return;}
    MCDRestoreSkin();
    NSArray *targets=MCDSkinTargets(w,top);
    if(!targets||!MCDSkinIsDefaultGeometry(targets,w)){
        targets=MCDSkinOfflineTargets(w,top);
        if(!targets){if(MCDHomeState(w,top,NO))MCDSkinFinding=MCDSkinCaptureDetail;return;}
    }
    CFAbsoluteTime now=CFAbsoluteTimeGetCurrent();if(now<MCDSkinNextSaveAttempt)return;
    MCDSkinNextSaveAttempt=now+3.0;
    if(MCDSaveCurrentSkin(targets)){
        MCDSkinCapturePending=NO;MCDSkinCaptureReady=NO;MCDSkinNextSaveAttempt=0;MCDSkinEnabled=YES;
        MCDSkinFinding=@"默认皮肤已长期保存，联网后可使用";MCDSavePreferences();
        UIAlertController *notice=[UIAlertController alertControllerWithTitle:@"默认首页皮肤已保存" message:@"恢复联网后将使用刚刚保存的图像。建议在插件设置中导出一份备份，卸载重装后可以直接导入。" preferredStyle:UIAlertControllerStyleAlert];
        [notice addAction:[UIAlertAction actionWithTitle:@"确定" style:UIAlertActionStyleDefault handler:nil]];
        dispatch_async(dispatch_get_main_queue(), ^{
            if(MCDDiagnosticPresenter(w)==top&&!top.presentedViewController)[top presentViewController:notice animated:YES completion:nil];
        });
    }else MCDSkinFinding=@"已匹配默认首页，等待图像加载后自动重试保存";
}
// V46: sample the ACTUAL already resampled row at both OUTSIDE
// boundaries of the feather band, not the original PNG edge columns.
// The first/last composited pixels are exactly the adjacent source
// pixels; this eliminates the artificial discontinuity at both edges.
static void MCDSkinFeatherJoin(CGContextRef cg,UIImage *base,CGSize size,
                               CGFloat half,CGFloat k,CGFloat scale){
    CGImageRef src=base.CGImage;
    if(!src||scale<=0)return;
    NSInteger pixelWidth=(NSInteger)CGImageGetWidth(src);
    NSInteger start=(NSInteger)floor((half-3*k)*scale),end=(NSInteger)ceil((half+3*k)*scale);
    NSInteger n=end-start;
    if(n<2||n>100||start<1||end>=pixelWidth||end/scale>size.width)return;
    size_t h=CGImageGetHeight(src);
    CGImageRef lc=CGImageCreateWithImageInRect(src,CGRectMake(start-1,0,1,h));
    CGImageRef rc=CGImageCreateWithImageInRect(src,CGRectMake(end,0,1,h));
    if(!lc||!rc){if(lc)CGImageRelease(lc);if(rc)CGImageRelease(rc);return;}
    UIImage *le=[UIImage imageWithCGImage:lc],*re=[UIImage imageWithCGImage:rc];
    CGImageRelease(lc);CGImageRelease(rc);
    CGContextSaveGState(cg);
    CGContextSetShouldAntialias(cg,false);
    [le drawInRect:CGRectMake(start/scale,0,n/scale,size.height)];
    for(NSInteger i=0;i<n;i++){
        CGFloat t=(CGFloat)i/(n-1);
        CGFloat mix=t*t*(3-2*t);
        [re drawInRect:CGRectMake((start+i)/scale,0,1/scale,size.height)
             blendMode:kCGBlendModeNormal alpha:mix];
    }
    CGContextRestoreGState(cg);
}
// V47: a root may retain the art only while the exact displayed
// replacements AND both separately proved pane geometries still match.
// The map may be absent for a native image already identical to the
// intended asset; in that case no original/replacement ownership exists.
static BOOL MCDSkinTargetStillApplied(UIImageView *v,UIImage *expected){
    if(!v||!expected||v.image!=expected)return NO;
    id replacement=[MCDSkinReplacements objectForKey:v],original=[MCDSkinOriginals objectForKey:v];
    if(replacement||original)return replacement==expected&&original!=nil;
    return YES;
}
static BOOL MCDSkinPaneGeometryCurrent(UIView *host){
    if(!host||!MCDSkinPairLeft||!MCDSkinPairRight||!MCDSkinPairLayer)return NO;
    CGRect a=[MCDSkinPairLeft convertRect:MCDSkinPairLeft.bounds toView:host];
    CGRect b=[MCDSkinPairRight convertRect:MCDSkinPairRight.bounds toView:host];
    return MCDSkinFrameEqual(a,MCDSkinPairLeftFrame)&&MCDSkinFrameEqual(b,MCDSkinPairRightFrame)&&
           CGRectGetMidX(a)<CGRectGetMidX(b)&&MCDSkinFrameEqual(CGRectUnion(a,b),MCDSkinPairLayer.frame);
}
static BOOL MCDSkinPairGeometryCurrent(UIView *host){
    return MCDSkinPaneGeometryCurrent(host)&&MCDSkinHeader&&MCDSkinFrameEqual(MCDSkinHeader.frame,MCDSkinAppliedHeaderFrame);
}
// The opaque canvas belongs to exact, independently confirmed pane objects.
// Offscreen image refresh is not an ownership failure. Never reparent the
// canvas or retain it after the host/panes/geometry actually change.
static BOOL MCDSkinCanvasIdentity(UIViewController *root){
    UIView *view=root.viewIfLoaded,*host=MCDSkinPairHost;
    if(!MCDSkinEnabled||MCDSkinCapturePending||!view||!host||!MCDSkinPairLayer||MCDSkinImages.count!=3||
       !MCDInside(host,view)||!MCDInside(MCDSkinHeader,view)||
       !MCDSkinPairLeft||!MCDSkinPairRight||MCDSkinPairLeft.superview!=host||MCDSkinPairRight.superview!=host||
       MCDSkinPairLeft.layer.superlayer!=host.layer||MCDSkinPairRight.layer.superlayer!=host.layer||
       (MCDSkinPairLayer.superlayer&&MCDSkinPairLayer.superlayer!=host.layer))return NO;
    for(UIImageView *target in MCDSkinOriginals.keyEnumerator.allObjects)
        if(!MCDInside(target,view))return NO;
    return MCDSkinPaneGeometryCurrent(host);
}
static BOOL MCDSkinCanRetainRoot(UIViewController *root){
    if(!MCDSkinCanvasIdentity(root))return NO;
    UIView *host=MCDSkinPairHost;
    return MCDSkinTargetStillApplied(MCDSkinPairLeft,MCDSkinImages[0])&&
           MCDSkinTargetStillApplied(MCDSkinPairRight,MCDSkinImages[1])&&
           MCDSkinHeaderCoverValid()&&MCDSkinPairGeometryCurrent(host);
}
static BOOL MCDSkinHoldOwnedPair(UIViewController *root){
    if(!MCDSkinCanvasIdentity(root))return NO;
    UIView *host=MCDSkinPairHost;
    if(!MCDSkinPaneGeometryCurrent(host))return NO;
    // Preserve only the previously verified opaque decorative canvas.
    // Do not write any UIImage or header geometry from a stale match.
    if(!MCDSkinCanRetainRoot(root))MCDLogRecord(@"skin_hold_volatile_images",host,
        MCDSkinTargetStillApplied(MCDSkinPairLeft,MCDSkinImages[0]),
        MCDSkinTargetStillApplied(MCDSkinPairRight,MCDSkinImages[1]),
        MCDSkinTargetStillApplied(MCDSkinHeader,MCDSkinImages[2]),YES);
    // A detached layer can only be reattached at the still-verified
    // individual pane positions and above the same row's native layers.
    if(!MCDSkinPairLayer.superlayer){
        MCDLogRecord(@"skin_pair_detached",host,0,0,0,NO);
        CGFloat highest=0;
        for(CALayer *layer in host.layer.sublayers)highest=MAX(highest,layer.zPosition);
        if(!isfinite(highest)||highest>1000)return NO;
        [CATransaction begin];[CATransaction setDisableActions:YES];
        MCDSkinPairLayer.zPosition=highest+0.01;[host.layer addSublayer:MCDSkinPairLayer];
        [CATransaction commit];
    }
    return MCDSkinPairLayer.superlayer==host.layer;
}
// V44: the captured artwork is image-only. Some seasonal skins paint
// titles into their own image. Recreate the two original default captions
// in one inert, equal-width row plane. No UIKit overlay or new hit target.
static BOOL MCDSkinDressPair(NSArray *targets,UIWindow *w){
    if(targets.count!=3||MCDSkinImages.count!=3)return NO;
    UIImageView *left=targets[0],*right=targets[1];UIView *host=left.superview;
    if(!host||host!=right.superview||host.window!=w||left.layer.superlayer!=host.layer||right.layer.superlayer!=host.layer)
        return NO;
    CGRect a=[left convertRect:left.bounds toView:host],b=[right convertRect:right.bounds toView:host];
    CGRect span=CGRectUnion(a,b);
    CGFloat unit=CGRectGetWidth(w.bounds)/440.0;
    if(!(unit>0)||!isfinite(span.size.width)||!isfinite(span.size.height)||
       fabs(a.size.width-b.size.width)>3*unit||fabs(a.size.height-b.size.height)>3*unit||
       fabs(CGRectGetMaxX(a)-CGRectGetMinX(b))>4*unit||
       fabs(CGRectGetMinY(a)-CGRectGetMinY(b))>3*unit||
       fabs(span.size.width/unit-410)>10||fabs(span.size.height/unit-205)>10||
       !CGRectContainsRect(CGRectInset(host.bounds,-1,-1),span))return NO;
    UIImage *leftArt=MCDSkinImages[0],*rightArt=MCDSkinImages[1];
    if(!leftArt.CGImage||!rightArt.CGImage)return NO;
    CGFloat scale=MAX(1,w.screen.scale);
    UIImage *whole=MCDSkinWholeArtwork();
    NSArray *stamp=@[[NSValue valueWithCGRect:span],leftArt,rightArt,whole?:NSNull.null,@(scale)];
    CGFloat highest=0;
    for(CALayer *layer in host.layer.sublayers)if(layer!=MCDSkinPairLayer)highest=MAX(highest,layer.zPosition);
    if(!isfinite(highest)||highest>1000)return NO;
    if(MCDSkinPairLayer&&MCDSkinPairHost==host&&MCDSkinPairLeft==left&&MCDSkinPairRight==right&&[MCDSkinPairStamp isEqual:stamp]){
        [CATransaction begin];[CATransaction setDisableActions:YES];
        if(MCDSkinPairLayer.superlayer!=host.layer)[host.layer addSublayer:MCDSkinPairLayer];
        MCDSkinPairLayer.zPosition=highest+0.01;
        MCDSkinPairLeftFrame=a;MCDSkinPairRightFrame=b;
        [CATransaction commit];
        return YES;
    }
    CGSize size=span.size;
    CGFloat half=size.width/2,k=half/205.0;
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat defaultFormat];format.scale=scale;format.opaque=YES;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:size format:format];
    // Draw both panes once to a device-scale opaque raster; sample its
    // actual pixels for seam smoothing. The caption pass uses that same raster.
    UIImage *base=[renderer imageWithActions:^(UIGraphicsImageRendererContext *ctx){
        CGContextSetFillColorWithColor(ctx.CGContext,UIColor.whiteColor.CGColor);
        CGContextFillRect(ctx.CGContext,(CGRect){CGPointZero,size});
        if(whole)[whole drawInRect:(CGRect){CGPointZero,size}];
        else{
            [leftArt drawInRect:CGRectMake(0,0,half,size.height)];
            [rightArt drawInRect:CGRectMake(half,0,half,size.height)];
        }
    }];
    if(!base.CGImage)return NO;
    UIImage *image=[renderer imageWithActions:^(UIGraphicsImageRendererContext *ctx){
        CGContextRef cg=ctx.CGContext;
        [base drawInRect:(CGRect){CGPointZero,size}];
        if(!whole)MCDSkinFeatherJoin(cg,base,size,half,k,scale);
        NSArray *titles=@[@"麦乐送",@"到店取餐"];
        NSArray *subtitles=@[@"30分钟送达",@"无接触收取餐"];
        NSDictionary *headline=@{NSFontAttributeName:[UIFont systemFontOfSize:20*k weight:UIFontWeightSemibold],
                                 NSForegroundColorAttributeName:UIColor.blackColor};
        NSDictionary *subline=@{NSFontAttributeName:[UIFont systemFontOfSize:12*k weight:UIFontWeightRegular],
                                NSForegroundColorAttributeName:[UIColor colorWithWhite:.20 alpha:1]};
        for(NSUInteger i=0;i<2;i++){
            CGRect pane=CGRectMake(i*half,0,half,size.height);
            NSString *title=titles[i],*sub=subtitles[i];
            CGSize t=[title sizeWithAttributes:headline],u=[sub sizeWithAttributes:subline];
            CGFloat mark=6*k,gap=4*k,center=CGRectGetMidX(pane);
            CGFloat x=center-(t.width+gap+mark)/2;
            [title drawAtPoint:CGPointMake(x,21*k) withAttributes:headline];
            UIBezierPath *arrow=[UIBezierPath bezierPath];
            [arrow moveToPoint:CGPointMake(x+t.width+gap,29*k)];
            [arrow addLineToPoint:CGPointMake(x+t.width+gap+mark,32*k)];
            [arrow addLineToPoint:CGPointMake(x+t.width+gap,35*k)];
            [arrow closePath];
            [[UIColor colorWithRed:.85 green:.08 blue:.16 alpha:1] setFill];[arrow fill];
            [sub drawAtPoint:CGPointMake(center-u.width/2,49*k) withAttributes:subline];
        }
    }];
    if(!image.CGImage)return NO;
    CALayer *next=[CALayer layer];next.frame=span;next.contentsScale=scale;
    next.contents=(__bridge id)image.CGImage;next.opaque=YES;next.cornerRadius=14*k;
    next.masksToBounds=YES;next.zPosition=highest+0.01;
    [CATransaction begin];[CATransaction setDisableActions:YES];
    [host.layer addSublayer:next];[MCDSkinPairLayer removeFromSuperlayer];
    MCDSkinPairLayer=next;MCDLogRecord(@"skin_pair_installed",host,0,0,0,NO);MCDSkinPairHost=host;MCDSkinPairStamp=stamp;MCDSkinPairLeft=left;MCDSkinPairRight=right;MCDSkinPairLeftFrame=a;MCDSkinPairRightFrame=b;
    [CATransaction commit];return YES;
}
// Shadow is a separate noninteractive layer below the verified card host.
 // Keep the actual card raster clipped and unchanged; do not alter native
 // clipping settings, hit areas, frames, or any business controls.
static void MCDSkinApplyCardShadow(void){
    UIView *hero=MCDSkinHeader.superview,*host=MCDSkinPairHost;
    if(!MCDClassicHeaderEnabled||!MCDSkinEnabled||!hero||!host||MCDSkinPairLayer.superlayer!=host.layer||!MCDInside(host,hero)){
        [MCDSkinCardShadowLayer removeFromSuperlayer];MCDSkinCardShadowLayer=nil;return;
    }
    UIView *branch=host;while(branch.superview&&branch.superview!=hero)branch=branch.superview;
    if(branch.superview!=hero||branch==MCDSkinHeader)return;
    CGRect frame=[host convertRect:MCDSkinPairLayer.frame toView:hero];
    if(CGRectIsEmpty(frame)||CGRectGetWidth(frame)<CGRectGetWidth(hero.bounds)*.85||CGRectGetWidth(frame)>CGRectGetWidth(hero.bounds))return;
    CGFloat k=CGRectGetWidth(frame)/410.0;
    if(MCDSkinCardShadowLayer.superlayer!=hero.layer){
        [MCDSkinCardShadowLayer removeFromSuperlayer];MCDSkinCardShadowLayer=[CALayer layer];
        MCDSkinCardShadowLayer.backgroundColor=UIColor.whiteColor.CGColor;MCDSkinCardShadowLayer.zPosition=branch.layer.zPosition;MCDSkinCardShadowLayer.shadowColor=UIColor.blackColor.CGColor;
        MCDSkinCardShadowLayer.shadowOpacity=.14;MCDSkinCardShadowLayer.shadowRadius=7*k;MCDSkinCardShadowLayer.shadowOffset=CGSizeMake(0,3*k);
        [hero.layer insertSublayer:MCDSkinCardShadowLayer below:branch.layer];
    }
    if(!CGRectEqualToRect(MCDSkinCardShadowLayer.frame,frame)||!MCDSkinCardShadowLayer.shadowPath){
        [CATransaction begin];[CATransaction setDisableActions:YES];MCDSkinCardShadowLayer.frame=frame;
        MCDSkinCardShadowLayer.cornerRadius=14*k;
        MCDSkinCardShadowLayer.shadowPath=[UIBezierPath bezierPathWithRoundedRect:MCDSkinCardShadowLayer.bounds cornerRadius:14*k].CGPath;
        [CATransaction commit];
    }
}
static BOOL MCDClassicHeaderIdentity(UIViewController *root){
    return MCDClassicHeaderEnabled&&root&&MCDSkinHeader&&MCDInside(MCDSkinHeader,root.viewIfLoaded)&&MCDSkinHeaderCover.superview==MCDSkinHeader;
}
static void MCDApplyClassicHeaderOnly(UIWindow *w,UIViewController *top){
    UITabBarController *tabs=MCDSafeEndpointRoot(w,top);
    if(!tabs||tabs.selectedIndex!=0){if(!MCDClassicHeaderIdentity(MCDSkinContrastRoot))MCDRestoreSkinHeader();return;}
    NSArray *targets=MCDSkinTargets(w,top);
    if(targets.count!=3){if(!MCDClassicHeaderIdentity(top))MCDRestoreSkinHeader();return;}
    MCDLoadSkin();if(MCDSkinImages.count!=3)return;
    UIImageView *background=targets[2];
    if(MCDSkinHeader!=background){MCDRestoreSkinHeader();MCDSkinHeader=background;MCDSkinOriginalHeaderFrame=background.frame;}
    CGRect f=background.frame;CGFloat height=CGRectGetWidth(background.superview.bounds)*250.0/440.0;
    if(fabs(f.size.height-height)>1){if(!MCDSkinFrameEqual(f,MCDSkinAppliedHeaderFrame))MCDSkinOriginalHeaderFrame=f;f.size.height=height;background.frame=f;}
    MCDSkinAppliedHeaderFrame=f;
    MCDSkinEnsureHeaderCover(background);MCDSkinApplyContrast(w,top);
    MCDSkinFinding=@"经典黄色顶栏已应用";
}
static void MCDApplySkin(UIWindow *w,UIViewController *top){
    if(MCDSkinCapturePending){MCDCaptureSkinPending(w,top);return;}
    if(!MCDSkinEnabled){if(MCDClassicHeaderEnabled){MCDApplyClassicHeaderOnly(w,top);return;}MCDRestoreSkin();return;}
    UITabBarController *tabs=MCDSafeEndpointRoot(w,top);
    if(!tabs||tabs.selectedIndex!=0){
        MCDLogRecord(@"skin_context_invalid",top,tabs!=nil,tabs?(NSInteger)tabs.selectedIndex:-1,MCDSkinPairLayer!=nil,YES);
        if(MCDSkinHoldOwnedPair(top)){MCDSkinFinding=@"保留已验证首页皮肤，等待转场重验";return;}
        MCDRestoreSkin();return;
    }
    NSArray *targets=MCDSkinTargets(w,top);
    if(!targets){
        MCDLogRecord(@"skin_targets_missing",top,MCDSkinPairLayer!=nil,0,0,YES);
        if(MCDSkinHoldOwnedPair(top)){MCDSkinFinding=@"保留已验证首页皮肤，等待控件重验";return;}
        MCDRestoreSkin();if(MCDSkinEnabled)MCDSkinFinding=@"未匹配到当前首页皮肤控件";return;
    }
    if(!MCDSkinEnabled)return;MCDLoadSkin();if(MCDSkinImages.count!=3){MCDSkinFinding=@"无法加载默认皮肤";return;}
    if(!MCDSkinDressPair(targets,w)){
        MCDLogRecord(@"skin_pair_rejected",top,targets.count,MCDSkinPairLayer!=nil,0,YES);
        if(targets.count==3&&targets[0]==MCDSkinPairLeft&&targets[1]==MCDSkinPairRight&&targets[2]==MCDSkinHeader&&MCDSkinHoldOwnedPair(top))return;
        MCDRestoreSkin();MCDSkinFinding=@"未匹配完整等宽点餐卡片，保留原生";return;
    }
    if(!MCDSkinOriginals){MCDSkinOriginals=[NSMapTable weakToStrongObjectsMapTable];MCDSkinReplacements=[NSMapTable weakToStrongObjectsMapTable];}
    for(UIImageView *old in MCDSkinOriginals.keyEnumerator.allObjects)if(![targets containsObject:old]){
        id r=[MCDSkinReplacements objectForKey:old],o=[MCDSkinOriginals objectForKey:old];
        if(old.image==(r==NSNull.null?nil:r))old.image=o==NSNull.null?nil:o;
        [MCDSkinOriginals removeObjectForKey:old];[MCDSkinReplacements removeObjectForKey:old];
    }
    UIImageView *background=targets[2];
    if(MCDSkinHeader!=background){MCDRestoreSkinHeader();MCDSkinHeader=background;MCDSkinOriginalHeaderFrame=background.frame;}
    MCDSkinEnsureHeaderCover(background);
    CGRect f=background.frame;
    CGFloat expected=CGRectGetWidth(background.superview.bounds)*(MCDClassicHeaderEnabled?250.0:168.0)/440.0;
    // Shrink only the decorative image view, never the parent/ordering cards.
    if(fabs(f.size.height-expected)>1){
        if(!MCDSkinFrameEqual(f,MCDSkinAppliedHeaderFrame))MCDSkinOriginalHeaderFrame=f;
        MCDLogRecord(@"skin_header_geometry",background,(NSInteger)llround(f.size.height),(NSInteger)llround(expected),0,NO);
        f.size.height=expected;MCDSkinAppliedHeaderFrame=f;background.frame=f;
    }else MCDSkinAppliedHeaderFrame=f;
    MCDSkinEnsureHeaderCover(background);
    for(NSUInteger i=0;i<3;i++){
        if(i==2&&MCDClassicHeaderEnabled)continue;
        id obj=targets[i];if(![obj isKindOfClass:UIImageView.class])continue;
        UIImageView *v=obj;id image=MCDSkinImages[i];
        if(v.image!=(image==NSNull.null?nil:image)){
            MCDLogRecord(@"skin_image_replaced",v,i,[MCDSkinReplacements objectForKey:v]!=nil,v.image!=nil,NO);
            [MCDSkinOriginals setObject:v.image?:NSNull.null forKey:v];
            [MCDSkinReplacements setObject:image forKey:v];
            v.image=image==NSNull.null?nil:image;
        }
    }
    MCDSkinApplyCardShadow();MCDSkinApplyContrast(w,top);MCDHomeEmblemApply(w,top);
    MCDColdMark(&MCDColdSkin);
    MCDSkinFinding=MCDSkinUseWholeArt?@"默认皮肤已应用 · 整张无缝画布":@"默认皮肤已应用 · 无中线双卡";
}
