// V64 independent visual-only menu promotion banner candidate.
// Original 7.0.480 metadata proves both exact controllers and their
// typed content/banner/category/product/top ivars. No model mutation,
// native selection callbacks, table data source, network or cart hooks.
static __weak UIViewController *MCDMenuBannerRoot;
static __weak UIView *MCDMenuBannerParent,*MCDMenuBannerView,*MCDMenuCategoryView,*MCDMenuProductView,*MCDMenuTopView;
static CGRect MCDMenuOriginalBanner,MCDMenuOriginalCategory,MCDMenuOriginalProduct,MCDMenuOriginalParentBounds,MCDMenuOriginalTop;
static CGRect MCDMenuAppliedCategory,MCDMenuAppliedProduct;
static __weak NSArray *MCDMenuBannerData;
static NSUInteger MCDMenuBannerCount;
static BOOL MCDMenuBannerBusy=NO,MCDMenuRestorePending=NO;
static BOOL MCDMenuEqualRect(CGRect a,CGRect b){
    return fabs(a.origin.x-b.origin.x)<0.5&&fabs(a.origin.y-b.origin.y)<0.5&&
           fabs(a.size.width-b.size.width)<0.5&&fabs(a.size.height-b.size.height)<0.5;
}
static NSArray *MCDMenuNativeBannerData(UIView *banner){
    Class bc=MCDExactAppClass(@"MCDProductListBanner",UIView.class);
    id data=MCDReadExactObjectIvar(banner,bc,"_banner","@\"NSMutableArray\"");
    return [data isKindOfClass:NSArray.class]?data:nil;
}
static void MCDMenuClearRecord(void){
    MCDMenuBannerRoot=nil;MCDMenuBannerParent=nil;MCDMenuBannerView=nil;MCDMenuCategoryView=nil;
    MCDMenuProductView=nil;MCDMenuTopView=nil;MCDMenuBannerData=nil;MCDMenuBannerCount=0;MCDMenuRestorePending=NO;
}
static BOOL MCDMenuRestoreFrame(CGRect current,CGRect before,CGRect applied,CGFloat bannerEnd,CGRect *out){
    if(!out||!isfinite(bannerEnd))return NO;
    CGFloat y=CGRectGetMinY(current),bottom=CGRectGetMaxY(current);
    if(!isfinite(y)||!isfinite(bottom)||!isfinite(current.size.width)||current.size.width<=0||bottom<=y)return NO;
    if(y>=bannerEnd-0.5){*out=current;return YES;} // native already placed below banner
    // Native can update a list's height while our origin remains in place.
    // Undo only the proven origin delta, preserving the current native bottom.
    if(fabs(y-applied.origin.y)>=0.5||fabs(current.origin.x-applied.origin.x)>=0.5||
       fabs(current.size.width-applied.size.width)>=0.5||fabs(before.origin.y-bannerEnd)>2||
       bottom<=before.origin.y+20)return NO;
    *out=CGRectMake(current.origin.x,before.origin.y,current.size.width,bottom-before.origin.y);
    return YES;
}
static void MCDRestoreMenuBanner(void){
    if(MCDMenuBannerBusy)return;
    UIView *parent=MCDMenuBannerParent,*banner=MCDMenuBannerView,*category=MCDMenuCategoryView,*product=MCDMenuProductView;
    if(!parent||!banner||banner.superview!=parent){MCDMenuClearRecord();return;}
    NSArray *data=MCDMenuNativeBannerData(banner);
    if(!data.count){
        // No native promotion to restore. Do not recreate its blank slot;
        // retain weak ownership until native replaces the view or supplies
        // new data, so our retired hidden flag cannot become permanent.
        if(!MCDMenuRestorePending){MCDMenuRestorePending=YES;[parent setNeedsLayout];}
        return;
    }
    CGRect c=CGRectZero,p=CGRectZero;
    CGFloat bannerEnd=CGRectGetMaxY(banner.frame);
    BOOL pair=category&&product&&category.superview==parent&&product.superview==parent&&
        MCDMenuRestoreFrame(category.frame,MCDMenuOriginalCategory,MCDMenuAppliedCategory,bannerEnd,&c)&&
        MCDMenuRestoreFrame(product.frame,MCDMenuOriginalProduct,MCDMenuAppliedProduct,bannerEnd,&p)&&
        CGRectGetMinY(c)>=bannerEnd-0.5&&CGRectGetMinY(p)>=bannerEnd-0.5;
    if(!pair){
        // Do not reveal above either list while native is midway through a
        // layout or replacing objects. Ask native to lay out; keep the
        // weak record until the full pair is again safe.
        if(!MCDMenuRestorePending){MCDMenuRestorePending=YES;[parent setNeedsLayout];}
        return;
    }
    MCDMenuBannerBusy=YES;
    __block BOOL revealed=NO;
    @try{[UIView performWithoutAnimation:^{
        if(!CGRectEqualToRect(category.frame,c))category.frame=c;
        if(!CGRectEqualToRect(product.frame,p))product.frame=p;
        // Native setters can synchronously move the banner/replace a list.
        // Re-read the current bottom AND exact parent identity, never the
        // pre-write bannerEnd. Do not expose a promotional hit region over food.
        CGFloat liveEnd=CGRectGetMaxY(banner.frame);
        BOOL stillPair=banner.superview==parent&&category.superview==parent&&product.superview==parent;
        if(stillPair&&isfinite(liveEnd)&&MCDMenuNativeBannerData(banner).count&&
           CGRectGetMinY(category.frame)>=liveEnd-0.5&&CGRectGetMinY(product.frame)>=liveEnd-0.5){
            banner.hidden=NO;revealed=YES;
        }else if(stillPair&&!banner.hidden)banner.hidden=YES;
    }];}@finally{MCDMenuBannerBusy=NO;}
    if(!revealed){if(!MCDMenuRestorePending){MCDMenuRestorePending=YES;[parent setNeedsLayout];}return;}
    MCDMenuClearRecord();
}
static BOOL MCDMenuBannerFrameLayout(UIView *parent,UIView *banner,UIView *category,UIView *product){
    if(!banner.translatesAutoresizingMaskIntoConstraints||!category.translatesAutoresizingMaskIntoConstraints||
       !product.translatesAutoresizingMaskIntoConstraints)return NO;
    // Layout engines may otherwise reassert constraints. Refuse instead
    // of masking the banner and leaving its slot empty.
    NSArray<UIView *> *views=@[parent,banner,category,product];
    for(UIView *view in views)for(NSLayoutConstraint *c in view.constraints){
        if(!c.active)continue;
        id a=c.firstItem,b=c.secondItem;
        BOOL concerns=a==banner||a==category||a==product||b==banner||b==category||b==product;
        if(concerns&&(view==parent||!b))return NO;
    }
    return YES;
}
static BOOL MCDMenuFrameFinite(CGRect r){
    return isfinite(r.origin.x)&&isfinite(r.origin.y)&&isfinite(r.size.width)&&isfinite(r.size.height)&&
        r.size.width>0&&r.size.height>0;
}
static BOOL MCDMenuBannerNewStripSafe(UIView *parent,UIView *banner,UIView *category,UIView *product,CGRect cr,CGRect pr,CGFloat delta){
    CGRect stripC=CGRectMake(cr.origin.x,cr.origin.y-delta,cr.size.width,delta);
    CGRect stripP=CGRectMake(pr.origin.x,pr.origin.y-delta,pr.size.width,delta);
    for(UIView *v in parent.subviews){
        if(v==banner||v==category||v==product||v.hidden||v.alpha<0.05||!v.userInteractionEnabled)continue;
        if(CGRectIntersectsRect(v.frame,stripC)||CGRectIntersectsRect(v.frame,stripP))return NO;
    }
    return YES;
}
// V68: original delivery native layout is not the standalone DT banner.
// MCDProductListContentView.perpareListReload: adds a mixed
// MCDProductLisCardCell, with category.top constrained to couponView.bottom.
// Never infer that the whole card is marketing: secondCard can also contain
// native coupons, McCafe points and sweet-service content. Read-only,
// scalar diagnostics distinguish the two native promotion subclasses.
// Only an in-memory latest successful scan; settings displays it even after
// leaving the menu. No payload, identity, text, network or persistent storage.
static __weak UIView *MCDMenuDeliveryProbeOwner;
static CFTimeInterval MCDMenuDeliveryProbeAt;
static NSString *MCDMenuDeliveryCardSummary;
static NSInteger MCDMenuDeliveryMeasure(CGFloat n){
    return isfinite(n)&&fabs(n)<=2048?(NSInteger)llround(n):9999;
}
static void MCDMenuDeliveryProbe(UIWindow *w,UIView *content,Class cc){
    if(!w||!content||object_getClass(content)!=cc)return;
    CFTimeInterval now=CACurrentMediaTime();
    BOOL sameOwner=MCDMenuDeliveryProbeOwner==content;
    if(sameOwner&&now-MCDMenuDeliveryProbeAt<0.5)return;
    if(!sameOwner){
        MCDMenuDeliveryCardSummary=nil;MCDMenuDeliveryProbeOwner=content;
        MCDMenuDeliveryFinding=@"麦乐送结构：等待原生布局";
    }
    MCDMenuDeliveryProbeAt=now;
    UITableView *product=MCDReadExactObjectIvar(content,cc,"_productList","@\"MCDProductListTableView\"");
    UIView *category=MCDReadExactObjectIvar(content,cc,"_categoryList","@\"MCDCategoryListView\"");
    UIView *coupon=MCDReadExactObjectIvar(content,cc,"_couponView","@\"UIView\"");
    Class pc=MCDExactAppClass(@"MCDProductListTableView",UITableView.class);
    Class kc=MCDExactAppClass(@"MCDCategoryListView",UIView.class);
    if(!pc||!kc||object_getClass(product)!=pc||object_getClass(category)!=kc||
       !MCDInside(product,content)||!MCDInside(category,content)||!MCDLive(product,w)||!MCDLive(category,w))return;
    BOOL couponExact=coupon&&object_getClass(coupon)==UIView.class&&coupon.superview==content;
    // Only fixed flags: no address, store, product name, text, data source
    // payload or customer information. No reload, scrolling or layout writes.
    unsigned structure=(product.superview==content?1:0)|(category.superview==content?2:0)|
        (couponExact?4:0)|(product.translatesAutoresizingMaskIntoConstraints?8:0)|
        (category.translatesAutoresizingMaskIntoConstraints?16:0)|
        (product.delegate==content?32:0)|(product.dataSource==content?64:0);
    BOOL categoryCouponAnchor=NO;
    NSUInteger constraintBudget=128;
    if(couponExact)for(NSLayoutConstraint *c in content.constraints){
        if(!constraintBudget--)break;
        if(c.active&&c.relation==NSLayoutRelationEqual&&fabs(c.multiplier-1)<0.0001&&
           ((c.firstItem==category&&c.firstAttribute==NSLayoutAttributeTop&&c.secondItem==coupon&&c.secondAttribute==NSLayoutAttributeBottom)||
            (c.secondItem==category&&c.secondAttribute==NSLayoutAttributeTop&&c.firstItem==coupon&&c.firstAttribute==NSLayoutAttributeBottom)))categoryCouponAnchor=YES;
    }
    UIView *standalone=MCDReadExactObjectIvar(content,cc,"_banner","@\"MCDProductListBanner\"");
    BOOL standaloneExact=standalone&&object_getClass(standalone)==MCDExactAppClass(@"MCDProductListBanner",UIView.class);
    BOOL standaloneAttached=standaloneExact&&MCDInside(standalone,content)&&standalone.superview!=nil;
    BOOL standaloneSibling=standaloneAttached&&standalone.superview==product.superview&&standalone.superview==category.superview;
    BOOL standaloneVisible=standaloneAttached&&MCDLive(standalone,w);
    NSUInteger count=standaloneExact?MCDMenuNativeBannerData(standalone).count:0;
    unsigned stand=(standaloneExact?1:0)|(standaloneAttached?2:0)|(standaloneSibling?4:0)|(standaloneVisible?8:0)|
        ((count>0&&count<=64)?16:0)|((standaloneSibling&&MCDMenuBannerFrameLayout(standalone.superview,standalone,category,product))?32:0);
    NSInteger couponH=couponExact?MCDMenuDeliveryMeasure(coupon.frame.size.height):9999;
    NSInteger couponGap=(couponExact&&category.superview==content)?
        MCDMenuDeliveryMeasure(CGRectGetMinY(category.frame)-CGRectGetMaxY(coupon.frame)):9999;
    // The numeric relationship is a view's size and spacing only, never
    // screen contents. Sentinel 9999 indicates unknown/nonfinite.
    MCDLogRecord(@"menu_delivery_structure",content,structure,categoryCouponAnchor,stand,YES);
    MCDLogRecord(@"menu_delivery_coupon",content,couponH,couponGap,0,YES);
    NSString *structureSummary=[NSString stringWithFormat:@"麦乐送 S%u A%d B%u C%ld/%ld",structure,categoryCouponAnchor,stand,(long)couponH,(long)couponGap];
    if(!MCDMenuDeliveryCardSummary)
        MCDMenuDeliveryFinding=[structureSummary stringByAppendingString:@"\n混合卡 R未知"];
    Class cellClass=MCDExactAppClass(@"MCDProductLisCardCell",UITableViewCell.class);
    Class mainClass=MCDExactAppClass(@"MCDProductListMainCard",UIView.class);
    Class secondClass=MCDExactAppClass(@"MCDProductListSecondCard",UIView.class);
    Class adClass=MCDExactAppClass(@"MCDProductListCardBanner",UIView.class);
    Class sweetClass=MCDExactAppClass(@"MCDSweetServiceBannerView",UIView.class);
    if(!cellClass||!mainClass||!secondClass||!adClass||!sweetClass)return;
    NSUInteger inspected=0,adCandidates=0;
    NSString *best=nil;CGFloat bestTop=CGFLOAT_MAX;
    for(UITableViewCell *cell in product.visibleCells){
        if(++inspected>24)break;
        if(object_getClass(cell)!=cellClass||!MCDInside(cell,product)||!MCDLive(cell,w))continue;
        UIView *main=MCDReadExactObjectIvar(cell,cellClass,"_mainCard","@\"MCDProductListMainCard\"");
        UIView *second=MCDReadExactObjectIvar(cell,cellClass,"_secondCard","@\"MCDProductListSecondCard\"");
        if(object_getClass(second)!=secondClass||!MCDInside(second,cell.contentView))continue;
        UIView *ad=MCDReadExactObjectIvar(second,secondClass,"_banner","@\"MCDProductListCardBanner\"");
        UIView *sweet=MCDReadExactObjectIvar(second,secondClass,"_sweetServiceView","@\"MCDSweetServiceBannerView\"");
        UIView *coupons=MCDReadExactObjectIvar(second,secondClass,"_couponView","@\"MCDProductListCouponView\"");
        UIView *points=MCDReadExactObjectIvar(second,secondClass,"_pointView","@\"MccafePointView\"");
        BOOL adVisible=ad&&object_getClass(ad)==adClass&&ad.superview==second&&MCDLive(ad,w);
        BOOL sweetVisible=sweet&&object_getClass(sweet)==sweetClass&&sweet.superview==second&&MCDLive(sweet,w);
        unsigned visible=(adVisible?1:0)|(sweetVisible?2:0)|
            ((main&&object_getClass(main)==mainClass&&MCDInside(main,cell.contentView)&&MCDLive(main,w))?4:0)|
            ((coupons&&coupons.superview==second&&MCDLive(coupons,w))?8:0)|
            ((points&&points.superview==second&&MCDLive(points,w))?16:0);
        unsigned others=0;NSUInteger subviewBudget=64;
        for(UIView *sub in second.subviews){
            if(!subviewBudget--){others=8;break;}
            if(sub==ad||sub==sweet||sub==coupons||sub==points||!MCDLive(sub,w))continue;
            if(++others>=8)break;
        }
        // Coarse geometry only: does the live second card fill its native
        // row, and is it made solely of a visible exact marketing view?
        BOOL fills=second.bounds.size.height>0&&fabs(second.bounds.size.height-cell.contentView.bounds.size.height)<=3;
        MCDLogRecord(@"menu_delivery_card",cell,visible,others,fills,YES);
        // Only choose a currently visible exact marketing view. Do not
        // conflate bits from separate mixed rows. Keep the latest actual
        // promo evidence even if a later native scroll moves it offscreen.
        CGRect visibleRect=CGRectIntersection([second convertRect:second.bounds toView:product],product.bounds);
        if((adVisible||sweetVisible)&&!CGRectIsEmpty(visibleRect)&&!CGRectIsNull(visibleRect)){
            adCandidates++;
            CGFloat candidateTop=CGRectGetMinY(visibleRect);
            if(!best||candidateTop<bestTop){
                bestTop=candidateTop;
                best=[NSString stringWithFormat:@"混合卡 R%u/%u/%d H%ld/%ld",visible,others,fills,
                    (long)MCDMenuDeliveryMeasure(cell.contentView.bounds.size.height),
                    (long)MCDMenuDeliveryMeasure(second.bounds.size.height)];
            }
        }
    }
    if(best){
        MCDMenuDeliveryCardSummary=[best stringByAppendingFormat:@" N%lu",(unsigned long)adCandidates];
        MCDMenuDeliveryFinding=[structureSummary stringByAppendingFormat:@"\n%@",MCDMenuDeliveryCardSummary];
    }
    // If only scroll/offscreen changed, retain the entire last matching
    // structure/card observation as one pair, not mismatched measurements.
}
static void MCDApplyMenuBanner(UIWindow *w,UIViewController *root){
    if(MCDMenuBannerBusy)return;
    if(!MCDMenuBannerEnabled){MCDRestoreMenuBanner();MCDMenuBannerFinding=@"菜单营销横幅：未开启";return;}
    if(!w||!root||!w.isKeyWindow||root.viewIfLoaded.window!=w||MCDArmed||MCDKeyboard||
       UIApplication.sharedApplication.applicationState!=UIApplicationStateActive||MCDSensitiveController(root)||
       UIAccessibilityIsVoiceOverRunning()||UIAccessibilityIsSwitchControlRunning()){
        MCDRestoreMenuBanner();return;
    }
    Class vcA=MCDExactAppClass(@"MCDProductListViewController",UIViewController.class);
    Class vcB=MCDExactAppClass(@"MCDDTProductListViewController",UIViewController.class);
    Class rootClass=object_getClass(root);BOOL dt=rootClass==vcB;
    if(rootClass!=vcA&&rootClass!=vcB){MCDRestoreMenuBanner();return;}
    Class cc=MCDExactAppClass(dt?@"MCDDTProductListContentView":@"MCDProductListContentView",UIView.class);
    UIView *content=MCDReadExactObjectIvar(root,rootClass,"_contentView",
        dt?"@\"MCDDTProductListContentView\"":"@\"MCDProductListContentView\"");
    if(!content||object_getClass(content)!=cc||!MCDInside(content,root.viewIfLoaded)||!MCDLive(content,w)){
        MCDRestoreMenuBanner();MCDMenuBannerFinding=@"菜单营销横幅：等待菜单原生结构";return;
    }
    if(!dt)MCDMenuDeliveryProbe(w,content,cc);
    UIView *banner=MCDReadExactObjectIvar(content,cc,"_banner","@\"MCDProductListBanner\"");
    UIView *category=MCDReadExactObjectIvar(content,cc,"_categoryList","@\"MCDCategoryListView\"");
    UITableView *product=MCDReadExactObjectIvar(content,cc,"_productList","@\"MCDProductListTableView\"");
    UIView *top=MCDReadExactObjectIvar(content,cc,"_topView",dt?"@\"MCDDTTopView\"":"@\"MCDTopStoreView\"");
    UIView *parent=banner.superview;
    NSArray *data=MCDMenuNativeBannerData(banner);
    BOOL exact=object_getClass(banner)==MCDExactAppClass(@"MCDProductListBanner",UIView.class)&&
        object_getClass(category)==MCDExactAppClass(@"MCDCategoryListView",UIView.class)&&
        object_getClass(product)==MCDExactAppClass(@"MCDProductListTableView",UITableView.class)&&
        object_getClass(top)==MCDExactAppClass(dt?@"MCDDTTopView":@"MCDTopStoreView",UIView.class)&&parent&&parent==category.superview&&parent==product.superview&&
        MCDInside(parent,content)&&MCDInside(top,content)&&MCDLive(top,w)&&MCDLive(category,w)&&MCDLive(product,w)&&
        product.superview!=banner&&data.count>0&&data.count<=64;
    if(!exact){MCDRestoreMenuBanner();MCDMenuBannerFinding=@"菜单营销横幅：等待精确控件";return;}
    if(MCDMenuBannerParent||MCDMenuBannerView){
        if(MCDMenuRestorePending){MCDRestoreMenuBanner();if(MCDMenuRestorePending)return;}
        BOOL owned=MCDMenuBannerRoot==root&&MCDMenuBannerParent==parent&&MCDMenuBannerView==banner&&
            MCDMenuCategoryView==category&&MCDMenuProductView==product&&MCDMenuTopView==top&&
            MCDMenuBannerData==data&&MCDMenuBannerCount==data.count&&
            MCDMenuEqualRect([top convertRect:top.bounds toView:parent],MCDMenuOriginalTop)&&
            MCDMenuBannerNewStripSafe(parent,banner,category,product,MCDMenuOriginalCategory,MCDMenuOriginalProduct,MCDMenuOriginalBanner.size.height)&&
            banner.hidden&&MCDMenuEqualRect(parent.bounds,MCDMenuOriginalParentBounds)&&MCDMenuEqualRect(banner.frame,MCDMenuOriginalBanner)&&
            MCDMenuEqualRect(category.frame,MCDMenuAppliedCategory)&&MCDMenuEqualRect(product.frame,MCDMenuAppliedProduct)&&
            MCDMenuBannerFrameLayout(parent,banner,category,product);
        if(owned)return;
        MCDRestoreMenuBanner(); // recover the whole pair before fresh native proof
        if(MCDMenuRestorePending)return;
    }
    if(!MCDLive(banner,w)||!MCDMenuBannerFrameLayout(parent,banner,category,product)||
       product.dragging||product.tracking||product.decelerating||product.editing||product.hasUncommittedUpdates){
        MCDMenuBannerFinding=@"菜单营销横幅：保留原生布局，等待安全时机";return;
    }
    CGRect br=banner.frame,cr=category.frame,pr=product.frame,tr=[top convertRect:top.bounds toView:parent];
    CGFloat width=CGRectGetWidth(parent.bounds),scale=width/440.0;
    if(!MCDMenuFrameFinite(br)||!MCDMenuFrameFinite(cr)||!MCDMenuFrameFinite(pr)||!MCDMenuFrameFinite(tr)||
       br.size.width<width*.80||CGRectGetMinX(cr)>CGRectGetMinX(pr)||CGRectGetMaxX(cr)>CGRectGetMinX(pr)+4||
       CGRectGetMaxX(pr)>CGRectGetMaxX(parent.bounds)+4||CGRectGetMaxY(cr)>CGRectGetMaxY(parent.bounds)+10||
       CGRectGetMaxY(pr)>CGRectGetMaxY(parent.bounds)+10){
        MCDMenuBannerFinding=@"菜单营销横幅：保留原生布局，几何未匹配";return;
    }
    CGFloat delta=mcd_menu_banner_delta(CGRectGetMaxY(tr),CGRectGetMinY(br),br.size.height,
        CGRectGetMinY(cr),CGRectGetMinY(pr),cr.size.height,pr.size.height,scale);
    if(!isfinite(delta)||!MCDMenuBannerNewStripSafe(parent,banner,category,product,cr,pr,delta)){
        MCDMenuBannerFinding=@"菜单营销横幅：保留原生布局，无法安全填空";return;
    }
    CGRect newC=CGRectMake(cr.origin.x,cr.origin.y-delta,cr.size.width,cr.size.height+delta);
    CGRect newP=CGRectMake(pr.origin.x,pr.origin.y-delta,pr.size.width,pr.size.height+delta);
    // Same inverse and no-overlap predicate used by restoration. Never
    // acquire ownership of a layout that cannot restore immediately.
    CGRect roundC=CGRectZero,roundP=CGRectZero;
    CGFloat bannerEnd=CGRectGetMaxY(br);
    if(!MCDMenuRestoreFrame(newC,cr,newC,bannerEnd,&roundC)||
       !MCDMenuRestoreFrame(newP,pr,newP,bannerEnd,&roundP)||
       !MCDMenuEqualRect(roundC,cr)||!MCDMenuEqualRect(roundP,pr)||
       CGRectGetMinY(roundC)<bannerEnd-0.5||CGRectGetMinY(roundP)<bannerEnd-0.5){
        MCDMenuBannerFinding=@"菜单营销横幅：原生布局不可安全还原";return;
    }
    MCDMenuBannerRoot=root;MCDMenuBannerParent=parent;MCDMenuBannerView=banner;
    MCDMenuCategoryView=category;MCDMenuProductView=product;MCDMenuTopView=top;MCDMenuBannerData=data;MCDMenuBannerCount=data.count;
    MCDMenuOriginalBanner=br;MCDMenuOriginalCategory=cr;MCDMenuOriginalProduct=pr;MCDMenuOriginalParentBounds=parent.bounds;MCDMenuOriginalTop=tr;
    MCDMenuAppliedCategory=newC;MCDMenuAppliedProduct=newP;MCDMenuBannerBusy=YES;
    @try{[UIView performWithoutAnimation:^{
        category.frame=newC;product.frame=newP;banner.hidden=YES;
    }];}@finally{MCDMenuBannerBusy=NO;}
    if(!banner.hidden||!MCDMenuEqualRect(category.frame,newC)||!MCDMenuEqualRect(product.frame,newP)){
        MCDRestoreMenuBanner();MCDMenuBannerFinding=@"菜单营销横幅：布局未稳定，已还原";return;
    }
    MCDMenuBannerFinding=@"菜单营销横幅：已隐藏并收起空间";
}
