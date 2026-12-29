// A local, opt-in showcase of real, previously seen earned badge images.
// No network requests, screenshot upload, credentials, or badge modification.
static BOOL MCDBadgeShowcaseEnabled=NO;
static NSMutableArray<NSData *> *MCDBadgeCache;
static NSHashTable<UIImage *> *MCDBadgeSeen;
static UIView *MCDBadgePreview;
static __weak UIView *MCDBadgeAnchor;
static NSArray<NSData *> *MCDBadgeDisplayed;
static NSString *MCDBadgeFinding=@"开启后浏览我的徽章以填充展柜";
static NSURL *MCDBadgeCacheURL(void) {
    NSURL *base=[NSFileManager.defaultManager URLsForDirectory:NSCachesDirectory inDomains:NSUserDomainMask].firstObject;
    return [base URLByAppendingPathComponent:@"MCDUILab-earned-badges-v1.plist"];
}
static void MCDLoadBadgeCache(void) {
    if(MCDBadgeCache)return;
    MCDBadgeCache=[NSMutableArray array];MCDBadgeSeen=[NSHashTable weakObjectsHashTable];
    NSData *raw=[NSData dataWithContentsOfURL:MCDBadgeCacheURL()];
    if(!raw.length||raw.length>1500000)return;
    id arr=[NSPropertyListSerialization propertyListWithData:raw options:NSPropertyListImmutable format:nil error:nil];
    if(![arr isKindOfClass:NSArray.class])return;
    for(id x in arr)if([x isKindOfClass:NSData.class]&&[x length]>0&&[x length]<180000&&MCDBadgeCache.count<8&&[UIImage imageWithData:x])
        [MCDBadgeCache addObject:x];
}
static NSData *MCDBadgeThumb(UIImage *image) {
    if(!image||image.size.width<24||image.size.height<24)return nil;
    UIGraphicsImageRendererFormat *format=[UIGraphicsImageRendererFormat defaultFormat];format.scale=1;format.opaque=NO;
    UIGraphicsImageRenderer *renderer=[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(112,112) format:format];
    NSData *png=[renderer PNGDataWithActions:^(__unused UIGraphicsImageRendererContext *ctx){
        CGFloat scale=MIN(112/image.size.width,112/image.size.height),ww=image.size.width*scale,hh=image.size.height*scale;
        [image drawInRect:CGRectMake((112-ww)/2,(112-hh)/2,ww,hh)];
    }];
    return png.length<=180000?png:nil;
}
static NSData *MCDBadgeComparison(UIImage *image);
static BOOL MCDBadgeHasColor(UIImage *image){
    NSData *data=MCDBadgeComparison(image);const unsigned char *p=data.bytes;NSUInteger color=0,total=0;
    for(NSUInteger i=0;i+3<data.length;i+=4){int hi=MAX(p[i],MAX(p[i+1],p[i+2])),lo=MIN(p[i],MIN(p[i+1],p[i+2]));
        ++total;if(hi-lo>=20)++color;}
    return total && color*100>=total*3;
}
static BOOL MCDBadgeLit(NSString *text) {
    if(!text||text.length>24)return NO;
    NSString *label=[text stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    static NSRegularExpression *regex;
    if(!regex)regex=[NSRegularExpression regularExpressionWithPattern:@"^20[0-9]{2}\\.[0-9]{2}\\.[0-9]{2}\\s*点亮$" options:0 error:nil];
    return [regex firstMatchInString:label options:0 range:NSMakeRange(0,label.length)]!=nil;
}
static void MCDBadgePageTags(UIView *v,UIWindow *w,NSMutableSet<NSString *> *tags,NSUInteger depth,NSUInteger *budget){
    if(!v||depth>28||!*budget||!MCDLive(v,w)||MCDSkipText(v))return;--*budget;
    if([v isKindOfClass:UILabel.class]){NSString *t=MCDTitle(v);if([@[@"我的徽章",@"麦麦徽章",@"全部徽章",@"麦麦24节气",@"粉丝成就",@"会员纪念"] containsObject:t])[tags addObject:t];}
    for(UIView *child in v.subviews)MCDBadgePageTags(child,w,tags,depth+1,budget);
}
static void MCDBadgeHarvestRows(UIView *v,UIWindow *w,NSUInteger depth,NSUInteger *budget,BOOL *changed) {
    if(!v||depth>28||!*budget||!MCDLive(v,w)||MCDSkipText(v)||MCDBadgeCache.count>=8)return;--*budget;
    if([v isKindOfClass:UITableViewCell.class]){
        UITableViewCell *cell=(UITableViewCell *)v;CGRect row=MCDRect(cell,w);
        if(!MCDNearRect(row,row,0,0,440,197))return;
        for(UIView *card in cell.contentView.subviews){
            CGRect f=MCDRect(card,w);BOOL fits=NO;
            for(int i=0;i<3;i++)if(MCDNearRect(f,row,(double[]){21,158,296}[i],12,123,162))fits=YES;
            if(!fits||!MCDLive(card,w)||!CGRectContainsRect(w.bounds,CGRectInset(f,0,3)))continue;
            UIImageView *mainImage=nil;BOOL lit=NO,title=NO,button=NO;NSUInteger mains=0;
            for(UIView *child in card.subviews){
                CGRect g=MCDRect(child,w);
                if([child isKindOfClass:UIImageView.class]&&mcd_reference_rect(CGRectGetWidth(row),CGRectGetMinX(g)-CGRectGetMinX(f),CGRectGetMinY(g)-CGRectGetMinY(f),CGRectGetWidth(g),CGRectGetHeight(g),0,0,123,123)){mainImage=(UIImageView *)child;++mains;}
                if([child isKindOfClass:UILabel.class]&&mcd_reference_rect(CGRectGetWidth(row),CGRectGetMinX(g)-CGRectGetMinX(f),CGRectGetMinY(g)-CGRectGetMinY(f),CGRectGetWidth(g),CGRectGetHeight(g),0,126,123,18))title=YES;
                if([child isKindOfClass:UIButton.class]&&mcd_reference_rect(CGRectGetWidth(row),CGRectGetMinX(g)-CGRectGetMinX(f),CGRectGetMinY(g)-CGRectGetMinY(f),CGRectGetWidth(g),CGRectGetHeight(g),0,0,123,162))button=YES;
                if([child isMemberOfClass:UIView.class]&&CGRectGetMinY(g)>CGRectGetMinY(f)+140&&CGRectGetHeight(g)<22)
                    for(UIView *label in child.subviews)if([label isKindOfClass:UILabel.class]&&MCDBadgeLit(MCDTitle(label))){lit=YES;break;}
            }
            if(!lit||!title||!button||mains!=1||!mainImage.image||[MCDBadgeSeen containsObject:mainImage.image]||!MCDBadgeHasColor(mainImage.image))continue;
            [MCDBadgeSeen addObject:mainImage.image];NSData *thumb=MCDBadgeThumb(mainImage.image);
            if(thumb&&![MCDBadgeCache containsObject:thumb]&&MCDBadgeCache.count<8){[MCDBadgeCache addObject:thumb];*changed=YES;}
        }
        return;
    }
    for(UIView *child in v.subviews)MCDBadgeHarvestRows(child,w,depth+1,budget,changed);
}
static void MCDBadgeHarvest(UIWindow *w,UIViewController *top) {
    if(!MCDBadgeShowcaseEnabled||!w||!top||MCDArmed||MCDSensitiveController(top)||MCDLive(MCDTabs(top).tabBar,w))return;
    MCDLoadBadgeCache();if(MCDBadgeCache.count>=8)return;
    NSMutableSet *tags=[NSMutableSet set];NSUInteger budget=4000;
    MCDBadgePageTags(top.viewIfLoaded,w,tags,0,&budget);
    if(!budget||(![tags containsObject:@"我的徽章"]&&![tags containsObject:@"麦麦徽章"])||
        ![tags containsObject:@"全部徽章"]||![tags containsObject:@"麦麦24节气"]||
        ![tags containsObject:@"粉丝成就"]||![tags containsObject:@"会员纪念"])return;
    budget=4000;BOOL changed=NO;MCDBadgeHarvestRows(top.viewIfLoaded,w,0,&budget,&changed);
    if(changed){
        NSData *data=[NSPropertyListSerialization dataWithPropertyList:MCDBadgeCache format:NSPropertyListBinaryFormat_v1_0 options:0 error:nil];
        if(data.length&&data.length<1500000)[data writeToURL:MCDBadgeCacheURL() options:NSDataWritingAtomic|NSDataWritingFileProtectionComplete error:nil];
    }
    MCDBadgeFinding=[NSString stringWithFormat:@"本机已缓存 %lu 枚已点亮徽章",(unsigned long)MCDBadgeCache.count];
}
static void MCDRestoreBadgePreview(void) {
    [MCDBadgePreview removeFromSuperview];MCDBadgePreview=nil;MCDBadgeAnchor=nil;MCDBadgeDisplayed=nil;
}
static NSData *MCDBadgeComparison(UIImage *image) {
    if(!image.CGImage)return nil;
    NSUInteger w=24,h=24;NSMutableData *pixels=[NSMutableData dataWithLength:w*h*4];
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    CGContextRef ctx=CGBitmapContextCreate(pixels.mutableBytes,w,h,8,w*4,space,kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);if(!ctx)return nil;
    CGContextSetRGBFillColor(ctx,1,1,1,1);CGContextFillRect(ctx,CGRectMake(0,0,w,h));
    CGImageRef cg=image.CGImage;CGFloat iw=CGImageGetWidth(cg),ih=CGImageGetHeight(cg),scale=MIN(w/iw,h/ih);
    CGContextDrawImage(ctx,CGRectMake((w-iw*scale)/2,(h-ih*scale)/2,iw*scale,ih*scale),cg);
    CGContextRelease(ctx);return pixels;
}
static BOOL MCDBadgeSimilar(UIImage *a,UIImage *b){
    NSData *aa=MCDBadgeComparison(a),*bb=MCDBadgeComparison(b);
    if(aa.length!=bb.length||!aa.length)return NO;
    const unsigned char *p=aa.bytes,*q=bb.bytes;NSUInteger total=0,n=0;
    for(NSUInteger i=0;i<aa.length;i+=4){for(int channel=0;channel<3;channel++){total+=abs((int)p[i+channel]-(int)q[i+channel]);++n;}}
    return n&&((double)total/n)<13;
}
static void MCDRenderBadgePreview(NSDictionary<NSNumber *,UIView *> *targets) {
    UIView *badge=targets[@0],*prize=targets[@1],*wallet=targets[@2];
    if(!MCDBadgeShowcaseEnabled||!badge||badge.hidden||!prize.hidden||!wallet.hidden||badge.superview!=prize.superview||badge.superview!=wallet.superview){
        MCDRestoreBadgePreview();return;
    }
    MCDLoadBadgeCache(); UIImage *current=nil;
    for(UIView *v in badge.subviews)if([v isKindOfClass:UIImageView.class]&&fabs(v.bounds.size.width-76)<5&&fabs(v.bounds.size.height-76)<5)current=((UIImageView *)v).image;
    NSMutableArray<NSData *> *shown=[NSMutableArray array];
    for(NSData *data in MCDBadgeCache){UIImage *image=[UIImage imageWithData:data];if(!image||MCDBadgeSimilar(current,image))continue;[shown addObject:data];if(shown.count>=6)break;}
    CGRect area=CGRectUnion(prize.frame,wallet.frame);
    if(shown.count==0||CGRectGetWidth(area)<200||CGRectGetHeight(area)<100){MCDRestoreBadgePreview();return;}
    if(MCDBadgeAnchor==badge&&[MCDBadgeDisplayed isEqualToArray:shown]&&MCDBadgePreview.superview==badge.superview&&CGRectEqualToRect(MCDBadgePreview.frame,area))return;
    MCDRestoreBadgePreview();MCDBadgeAnchor=badge;MCDBadgeDisplayed=[shown copy];
    UIView *panel=[[UIView alloc] initWithFrame:area];panel.userInteractionEnabled=NO;panel.backgroundColor=UIColor.secondarySystemBackgroundColor;
    panel.layer.cornerRadius=16;panel.clipsToBounds=YES;
    UILabel *title=[[UILabel alloc] initWithFrame:CGRectMake(10,4,CGRectGetWidth(area)-20,18)];
    title.text=@"已点亮徽章";title.font=[UIFont systemFontOfSize:12 weight:UIFontWeightSemibold];title.textAlignment=NSTextAlignmentCenter;
    [panel addSubview:title];CGFloat cw=CGRectGetWidth(area)/3,ch=(CGRectGetHeight(area)-23)/2;
    for(NSUInteger i=0;i<shown.count;i++){
        UIImageView *iv=[[UIImageView alloc] initWithImage:[UIImage imageWithData:shown[i]]];iv.contentMode=UIViewContentModeScaleAspectFit;
        iv.frame=CGRectMake((i%3)*cw+7,23+(i/3)*ch,cw-14,ch-3);[panel addSubview:iv];
    }
    [badge.superview addSubview:panel];MCDBadgePreview=panel;
}
