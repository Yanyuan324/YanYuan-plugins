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
