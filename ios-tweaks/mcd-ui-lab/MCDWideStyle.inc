// Drawing only, installed after WideSame + WideHits. No additional UIView.
static NSInteger WideStyle=1; // 0 = native safety fallback only; 1 = white, 2 = collector
static CALayer *WideArt;
static __weak UIImage *WideSource;
static NSArray *WideStamp;
static __weak UIView *WideArtCard;
static NSInteger WideArtMode;
static CFTimeInterval WideHoldUntil;
static BOOL WideArtComplete,WideNeedsPaint;
static BOOL WideArtHasNativePreview;
static NSUInteger WideArtNativeEpoch;
// V36: mask the composited card, not just the new bitmap. A transparent
// bitmap corner otherwise reveals the red stripe of the native background.
static CAShapeLayer *WideClip;
static __weak CALayer *WideClipOwner;
// V37: suppress the proven original decorative picture itself. The mask
// operates on rendering, not UIView.hidden/alpha/gesture/geometry. Preserve
// the native image and its interaction state for original-style restoration.
static __weak CALayer *WideDecorLayer,*WideFrameLayer;
static CALayer *WideDecorMask,*WideDecorPriorMask;
static id WideNativeFill;
static CGFloat WideNativeBorder;
static float WideNativeShadow;
static BOOL WideChangedFill,WideChangedBorder,WideChangedShadow;
static void WideRestoreDecor(void){
    CALayer *bg=WideDecorLayer,*frame=WideFrameLayer;
    if(WideDecorMask&&bg.mask==WideDecorMask)bg.mask=WideDecorPriorMask;
    if(WideChangedFill&&frame&&frame.backgroundColor==NULL)frame.backgroundColor=(__bridge CGColorRef)WideNativeFill;
    if(WideChangedBorder&&frame&&frame.borderWidth==0)frame.borderWidth=WideNativeBorder;
    if(WideChangedShadow&&frame&&frame.shadowOpacity==0)frame.shadowOpacity=WideNativeShadow;
    WideDecorMask=nil;WideDecorPriorMask=nil;WideDecorLayer=nil;WideFrameLayer=nil;
    WideNativeFill=nil;WideNativeBorder=0;WideNativeShadow=0;
    WideChangedFill=NO;WideChangedBorder=NO;WideChangedShadow=NO;
}
static void WideSuppressDecor(UIView *card,UIImageView *background){
    CALayer *bg=background.layer,*frame=card.layer;
    if(!bg||!frame||background.superview!=card)return;
    [CATransaction begin];[CATransaction setDisableActions:YES];
    if((WideDecorLayer&&WideDecorLayer!=bg)||(WideFrameLayer&&WideFrameLayer!=frame))WideRestoreDecor();
    WideDecorLayer=bg;WideFrameLayer=frame;
    if(!WideDecorMask||bg.mask!=WideDecorMask){
        // No alpha in the mask: remove all of this original drawing from
        // compositing, while retaining its view, image and event delivery.
        WideDecorPriorMask=bg.mask;
        CALayer *blank=[CALayer layer];blank.frame=background.bounds;
        blank.backgroundColor=UIColor.clearColor.CGColor;
        WideDecorMask=blank;bg.mask=blank;
    }
    if(frame.backgroundColor){
        WideNativeFill=(__bridge id)frame.backgroundColor;WideChangedFill=YES;
        frame.backgroundColor=NULL;
    }
    if(frame.borderWidth!=0){
        WideNativeBorder=frame.borderWidth;WideChangedBorder=YES;frame.borderWidth=0;
    }
    if(frame.shadowOpacity!=0){
        WideNativeShadow=frame.shadowOpacity;WideChangedShadow=YES;frame.shadowOpacity=0;
    }
    [CATransaction commit];
}
static void WideUndress(void){
    MCDNativeBadgePreviewDetach();
    [CATransaction begin];[CATransaction setDisableActions:YES];
    [WideArt removeFromSuperlayer];WideArt=nil;WideSource=nil;WideStamp=nil;
    WideArtCard=nil;WideArtMode=0;WideHoldUntil=0;WideArtComplete=NO;WideNeedsPaint=NO;
    WideArtHasNativePreview=NO;WideArtNativeEpoch=0;
    WideRestoreDecor();
    // Restore only the mask we installed; never overwrite an app-owned mask.
    CALayer *owner=WideClipOwner;
    if(WideClip&&owner.mask==WideClip)owner.mask=nil;
    WideClip=nil;WideClipOwner=nil;
    [CATransaction commit];
}
static void WideEnsureClip(UIView *card,CGRect box,CGSize physical){
    CALayer *owner=card.layer;
    if(!owner||owner.mask)return; // Respect native clipping, if already present.
    if(!(box.size.width>0&&box.size.height>0&&physical.width>0&&physical.height>0))return;
    CGFloat k=MIN(physical.width/405,physical.height/147);
    // Draw the desired circular corner in full-size points, then compensate
    // for the existing horizontal VG transform. It stays circular on screen.
    UIBezierPath *path=[UIBezierPath bezierPathWithRoundedRect:(CGRect){CGPointZero,physical} cornerRadius:15*k];
    CGAffineTransform inverse=CGAffineTransformMakeScale(box.size.width/physical.width,box.size.height/physical.height);
    CGPathRef clipped=CGPathCreateCopyByTransformingPath(path.CGPath,&inverse);
    if(!clipped)return;
    [CATransaction begin];[CATransaction setDisableActions:YES];
    CAShapeLayer *mask=[CAShapeLayer layer];mask.frame=box;mask.path=clipped;
    mask.fillColor=UIColor.blackColor.CGColor;
    CGPathRelease(clipped);
    owner.mask=mask;WideClip=mask;WideClipOwner=owner;
    [CATransaction commit];
}
static UIColor *WideRGB(unsigned rgb){
    return [UIColor colorWithRed:((rgb>>16)&255)/255.0 green:((rgb>>8)&255)/255.0 blue:(rgb&255)/255.0 alpha:1];
}
static UIImage *WideDraw(CGSize size,BOOL gold,BOOL dark,NSString *name,NSString *count,
                         UIImage *image,UITraitCollection *traits){
    CGFloat w=size.width,h=size.height,k=MIN(w/405,h/147);
    UIFontMetrics *metrics=[UIFontMetrics metricsForTextStyle:UIFontTextStyleBody];
    UIFont *heading=[metrics scaledFontForFont:[UIFont systemFontOfSize:21*k weight:UIFontWeightSemibold] compatibleWithTraitCollection:traits];
    UIFont *body=[metrics scaledFontForFont:[UIFont systemFontOfSize:16*k weight:UIFontWeightMedium] compatibleWithTraitCollection:traits];
    UIColor *ink=WideRGB(dark?(gold?0xFFDE98:0xF6F6F7):(gold?0x533319:0x222326));
    UIColor *sub=WideRGB(dark?(gold?0xE4C495:0xC2C3C8):(gold?0x79512B:0x64666B));
    NSDictionary *a=@{NSFontAttributeName:heading,NSForegroundColorAttributeName:ink};
    NSDictionary *b=@{NSFontAttributeName:body,NSForegroundColorAttributeName:sub};
    CGSize title=[name sizeWithAttributes:a],number=count.length?[count sizeWithAttributes:b]:CGSizeZero;
    CGFloat x=26*k,cx=w-107*k,cy=h/2,r=49*k,gap=count.length?9*k:0,total=title.height+gap+number.height;
    if(x+MAX(title.width,number.width)>cx-r-14*k||total>h-30*k)return nil;
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat preferredFormat];
    format.scale=traits.displayScale;format.opaque=YES;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:size format:format];
    return [renderer imageWithActions:^(UIGraphicsImageRendererContext *ctx){
        CGRect box=(CGRect){CGPointZero,size};
        // Fill every point, including corners; the composited-layer mask
        // defines the rounded silhouette once, without transparent pixels.
        UIColor *start=WideRGB(dark?(gold?0x382B1D:0x242427):(gold?0xFFFAEC:0xFFFFFF));
        UIColor *end=WideRGB(dark?0x524029:0xF8E3B4);
        CGContextSetFillColorWithColor(ctx.CGContext,start.CGColor);
        CGContextFillRect(ctx.CGContext,box);
        UIColor *metal=WideRGB(dark?0xD2AA63:0xC49547);
        if(gold){
            NSArray *colors=@[(__bridge id)start.CGColor,(__bridge id)end.CGColor];
            CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
            CGGradientRef g=CGGradientCreateWithColors(space,(__bridge CFArrayRef)colors,NULL);
            CGColorSpaceRelease(space);
            if(g){CGContextDrawLinearGradient(ctx.CGContext,g,CGPointZero,CGPointMake(w,h),0);CGGradientRelease(g);}
            UIBezierPath *ticket=[UIBezierPath bezierPathWithRoundedRect:CGRectInset(box,6*k,6*k) cornerRadius:11*k];
            CGFloat dash[]={5*k,3*k};[ticket setLineDash:dash count:2 phase:0];
            [metal setStroke];ticket.lineWidth=k;[ticket stroke];
            [WideRGB(0xB84832) setFill];
            [[UIBezierPath bezierPathWithOvalInRect:CGRectMake(x,17*k,5*k,5*k)] fill];
        }
        UIBezierPath *disc=[UIBezierPath bezierPathWithOvalInRect:CGRectMake(cx-r,cy-r,2*r,2*r)];
        [WideRGB(dark?0x63503A:0xFFF4DA) setFill];[disc fill];
        if(gold){[metal setStroke];disc.lineWidth=1.3*k;[disc stroke];}
        if(image.size.width>0&&image.size.height>0&&MCDNativeBadgeIsSettledFrame(image)){
            // Final actual native-model preview frame fills only the
            // proven existing icon circle; surrounding art remains native.
            CGContextSaveGState(ctx.CGContext);
            [disc addClip];[image drawInRect:CGRectMake(cx-r+1,cy-r+1,2*r-2,2*r-2)];
            CGContextRestoreGState(ctx.CGContext);
        }else if(image.size.width>0&&image.size.height>0){
            CGFloat fit=76*k/MAX(image.size.width,image.size.height);
            CGFloat iw=image.size.width*fit,ih=image.size.height*fit;
            [image drawInRect:CGRectMake(cx-iw/2,cy-ih/2,iw,ih)];
        }
        [name drawAtPoint:CGPointMake(x,cy-total/2) withAttributes:a];
        if(count.length)[count drawAtPoint:CGPointMake(x,cy-total/2+title.height+gap) withAttributes:b];
        UIBezierPath *arrow=[UIBezierPath bezierPath];CGFloat p=w-30*k;
        [arrow moveToPoint:CGPointMake(p,cy-7*k)];[arrow addLineToPoint:CGPointMake(p+7*k,cy)];
        [arrow addLineToPoint:CGPointMake(p,cy+7*k)];
        arrow.lineWidth=1.8*k;arrow.lineCapStyle=kCGLineCapRound;arrow.lineJoinStyle=kCGLineJoinRound;
        [WideRGB(dark?0xD1D1D6:0x8D8D93) setStroke];[arrow stroke];
    }];
}
// V39: direct row-plane artwork eliminates the resampling seam from
// putting a full-width image inside a horizontally scaled 128pt card.
// Pixel-rounded 1pt bleed stays inside the already verified row. Native
// card and recognizer remain at precisely the V34 hit-tested geometry.
static BOOL WideRowFrame(UIView *card,CGRect *out){
    UIView *parent=card.superview;UIWindow *w=card.window;
    if(!parent||parent!=WideCell.contentView||!w||card.layer.superlayer!=parent.layer)return NO;
    CGRect native=[card convertRect:card.bounds toView:parent],screen=MCDRect(card,w);
    if(!isfinite(native.origin.x)||!isfinite(native.origin.y)||
       !isfinite(native.size.width)||!isfinite(native.size.height)||
       native.size.width<300||native.size.width>500||native.size.height<110||native.size.height>180||
       fabs(screen.size.width-native.size.width)>0.5||fabs(screen.size.height-native.size.height)>0.5)return NO;
    CGFloat scale=MAX(1,w.screen.scale),bleed=1.0;
    CGRect enlarged=CGRectInset(native,-bleed,-bleed);
    CGFloat left=floor(CGRectGetMinX(enlarged)*scale)/scale;
    CGFloat top=floor(CGRectGetMinY(enlarged)*scale)/scale;
    CGFloat right=ceil(CGRectGetMaxX(enlarged)*scale)/scale;
    CGFloat bottom=ceil(CGRectGetMaxY(enlarged)*scale)/scale;
    CGRect frame=CGRectMake(left,top,right-left,bottom-top);
    if(!CGRectContainsRect(parent.bounds,frame)||frame.size.width-native.size.width>4||
       frame.size.height-native.size.height>4)return NO;
    *out=frame;return YES;
}
static void WideDress(UIView *card,BOOL paint){
    if(!paint&&!WideArt){WideNeedsPaint=WideStyle!=0;return;}
    UITraitCollection *traits=card.traitCollection;
    if(!WideStyle){WideUndress();WideStatus=@"原生整行 · 五点命中通过";return;}
    if(!card||card!=WideCards.firstObject||!card.window||!WideWanted()||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning()||
       UIContentSizeCategoryIsAccessibilityCategory(traits.preferredContentSizeCategory)||
       traits.accessibilityContrast==UIAccessibilityContrastHigh){
        WideUndress();WideStatus=@"保留原生整行与辅助显示";return;
    }
    NSString *name=nil,*count=nil;UIImage *image=nil;
    // The V34 width proof already identified one native artwork. Reuse
    // that view identity, NOT a new inference from potentially different
    // local bounds or its child layers. If unavailable, keep styled art.
    UIImageView *background=WideNativeBackground;
    if(!background||background.superview!=card||![WideChildren containsObject:background])background=nil;
    NSMutableArray<NSString *> *countParts=[NSMutableArray array];
    NSUInteger titles=0,icons=0;
    for(UIView *v in WideChildren){
        if(v.hidden||v.alpha<=.01)continue;
        if(v.superview!=card||v.gestureRecognizers.count||v.interactions.count||v.layer.zPosition>0){
            WideUndress();WideStatus=@"子层变化，保留原生整行";return;
        }
        if([v isKindOfClass:UILabel.class]){
            NSString *text=MCDTitle(v);
            if(!text.length)continue;
            if([text isEqualToString:MCDMyLabels()[0]]){name=text;titles++;}
            else [countParts addObject:[text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet]];
        }else if([v isKindOfClass:UIImageView.class]){
            CGSize s=v.bounds.size;
            if(v==background)continue;
            if(fabs(s.width-76)<5&&fabs(s.height-76)<5){
                UIImageView *iv=(UIImageView *)v;
                image=(iv.highlighted?iv.highlightedImage:nil)?:iv.image;icons++;
                if(iv.isAnimating||image.images.count)image=nil;
            }
        }
    }
    // Native count may be a single label, or an exact set of localized
    // prefix/number/unit labels. Never invent a count or accept other text.
    static NSRegularExpression *full;
    static dispatch_once_t once;
    dispatch_once(&once, ^{full=[NSRegularExpression regularExpressionWithPattern:@"^已点亮\\s*[0-9]+\\s*枚$" options:0 error:nil];});
    if(countParts.count==1){
        NSString *candidate=countParts.firstObject;
        if([full numberOfMatchesInString:candidate options:0 range:NSMakeRange(0,candidate.length)]==1)count=candidate;
    }else if(countParts.count==2||countParts.count==3){
        // The native label insertion order is not guaranteed. The exact
        // permutations are bounded (at most six) and only one semantic
        // string is accepted.
        for(NSUInteger i=0;i<countParts.count&&!count;i++)
            for(NSUInteger j=0;j<countParts.count&&!count;j++){
                if(i==j)continue;
                NSMutableString *candidate=[NSMutableString stringWithString:countParts[i]];
                [candidate appendString:countParts[j]];
                if(countParts.count==3)[candidate appendString:countParts[3-i-j]];
                if([full numberOfMatchesInString:candidate options:0 range:NSMakeRange(0,candidate.length)]==1)count=candidate;
            }
    }
    // The outer WideSame/WideHits proof (or exactly matched willDisplay)
    // already identified this as the genuine native badge card. Absence
    // of a temporarily loading number or image should not expose brown.
    if(titles!=1||icons>1||count.length>24){
        WideUndress();WideStatus=[NSString stringWithFormat:@"整行命中通过，等待图文 t%lu n%d i%lu",
            (unsigned long)titles,count!=nil,(unsigned long)icons];return;
    }
    if(icons!=1||!(image.size.width>0&&image.size.height>0))image=nil;
    BOOL complete=count.length>0&&image!=nil;
    CGRect box=card.bounds,frame=box;
    CGSize nativeSize=CGSizeMake(box.size.width*card.transform.a,box.size.height);
    BOOL direct=WideRowFrame(card,&frame);
    // Static fallback is the genuine original icon or the already observed
    // earned badge image. No preview visual is inferred from a model URL.
    UIImage *nativeIcon=image;
    image=MCDNativeBadgeDisplayImage(card,image,direct);
    BOOL usingPreview=image&&image!=nativeIcon;
    NSUInteger previewEpoch=usingPreview?MCDNativeBadgeArtEpoch():0;
    // Account/session cleanup must never be mistaken for the temporary
    // native image gap that normally retains same-card pixels for 300ms.
    if(WideArtHasNativePreview&&(!usingPreview||WideArtNativeEpoch!=previewEpoch)){
        if(!usingPreview&&MCDNativeBadgeHoldSamePreviewArt(card))return;
        WideUndress();WideNeedsPaint=YES;
    }
    CALayer *artHost=direct?card.superview.layer:card.layer;
    CGSize size=direct?frame.size:nativeSize;
    BOOL dark=traits.userInterfaceStyle==UIUserInterfaceStyleDark;
    NSArray *stamp=@[@(WideStyle),@(dark),@(traits.displayScale),traits.preferredContentSizeCategory?:@"",
        [NSValue valueWithCGRect:box],[NSValue valueWithCGRect:frame],@(direct),@(size.width),name,count?:@"",@(previewEpoch)];
    CGRect previous=WideArt.frame;
    BOOL nearFrame=CGRectEqualToRect(previous,frame)||(direct&&
        fabs(previous.origin.x-frame.origin.x)<=1&&fabs(previous.origin.y-frame.origin.y)<=1&&
        fabs(previous.size.width-frame.size.width)<=1&&fabs(previous.size.height-frame.size.height)<=1);
    BOOL sameCard=WideArt&&WideArtCard==card&&WideArtMode==WideStyle&&
        (WideArt.superlayer==artHost||WideArt.superlayer==nil)&&nearFrame;
    if(sameCard){
        // Native layout can detach the inert decoration. Reattach only
        // the exact same validated layer/geometry, never a reused cell.
        [CATransaction begin];[CATransaction setDisableActions:YES];
        if(!WideArt.superlayer)[artHost addSublayer:WideArt];
        if(!CGRectEqualToRect(WideArt.frame,frame))WideArt.frame=frame;
        WideEnsureClip(card,box,nativeSize);WideSuppressDecor(card,background);
        [CATransaction commit];
        if(WideSource==image&&[WideStamp isEqual:stamp]){WideHoldUntil=0;WideNeedsPaint=NO;return;}
        WideNeedsPaint=YES;
        // Same-card reload: don't remove the old image in willDisplay
        // just because the next image isn't ready. Hold complete prior
        // data for at most one short window; then render the styled shell.
        if(!complete&&WideArtComplete){
            if(!WideHoldUntil)WideHoldUntil=CACurrentMediaTime()+0.30;
            if(CACurrentMediaTime()<WideHoldUntil)return;
        }
        if(!paint)return;
    }else if(!paint){
        // Detached/changed geometry on a still-owned row awaits outer
        // revalidation. Never carry a layer to a different row here.
        WideUndress();WideNeedsPaint=YES;return;
    }
    if(!(size.width>=300&&size.width<=500&&size.height>=110&&size.height<=180)){WideUndress();return;}
    // Render offscreen before releasing anything. The new layer and
    // prior layer swap atomically in a single disabled-actions commit.
    UIImage *drawing=WideDraw(size,WideStyle==2,dark,name,count,image,traits);
    if(!drawing.CGImage){if(!sameCard)WideUndress();WideStatus=@"文字不适合横版，保留安全样式";return;}
    [CATransaction begin];[CATransaction setDisableActions:YES];
    WideUndress();
    WideArt=[CALayer layer];WideArt.frame=frame;WideArt.contentsScale=drawing.scale;
    WideArt.opaque=YES;WideArt.contents=(__bridge id)drawing.CGImage;
    if(direct){
        // This layer has no UIView and cannot intercept the native tap.
        // Place above the card at the same verified row, with its own
        // full-width circle-radius clipping at physical size.
        WideArt.zPosition=card.layer.zPosition+0.01;
        WideArt.cornerRadius=15*MIN(size.width/405,size.height/147);
        WideArt.masksToBounds=YES;
    }
    [artHost addSublayer:WideArt];
    WideEnsureClip(card,box,nativeSize);
    WideSuppressDecor(card,background);
    [CATransaction commit];
    WideSource=image;WideStamp=stamp;WideArtCard=card;WideArtMode=WideStyle;WideArtComplete=complete;WideNeedsPaint=NO;
    WideArtHasNativePreview=usingPreview;WideArtNativeEpoch=previewEpoch;
    WideStatus=[NSString stringWithFormat:@"%@ · 五点命中通过 · %@ · %@",
        WideStyle==2?@"收藏卡片":@"极简白卡",
        direct?@"整行直绘":@"保留卡内绘制",
        complete?@"动态交接":@"已显示设定颜色，等待图文"];
}
