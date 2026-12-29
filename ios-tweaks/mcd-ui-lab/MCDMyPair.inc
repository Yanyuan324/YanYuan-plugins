// The original app can validate a gesture's local point against its
// original half-width geometry. Keep that coordinate space unchanged:
// expand the real card via transform, counter-scale the actual content,
// and preserve its own existing recognizer and navigation.
static __weak UIView *MCDPairParent,*MCDPairExpanded,*MCDPairHidden,*MCDPairDivider;
static __weak UITableViewCell *MCDPairCell;
static NSIndexPath *MCDPairPath;
static NSArray<UIView *> *MCDPairChangedViews;
static NSArray<NSValue *> *MCDPairOldCenters,*MCDPairNewCenters,*MCDPairBounds,*MCDPairTransforms;
static NSUInteger MCDPairExpandedKind;
static BOOL MCDPairDividerWasHidden;
static CFAbsoluteTime MCDPairRetryAfter=0;
static NSString *MCDMyPairFinding=@"订单／收藏单项等待匹配";
static BOOL MCDPairPointEqual(CGPoint a,CGPoint b){return fabs(a.x-b.x)<1&&fabs(a.y-b.y)<1;}
static BOOL MCDPairRectEqual(CGRect a,CGRect b){return MCDPairPointEqual(a.origin,b.origin)&&fabs(a.size.width-b.size.width)<1&&fabs(a.size.height-b.size.height)<1;}
static BOOL MCDPairAnchor(UIView *v){return fabs(v.layer.anchorPoint.x-.5)<.001&&fabs(v.layer.anchorPoint.y-.5)<.001;}
static BOOL MCDPairIdentity(UIView *v){return CGAffineTransformIsIdentity(v.transform)&&MCDPairAnchor(v);}
static void MCDRestoreMyPair(void){
    for(NSUInteger i=0;i<MCDPairChangedViews.count;i++){
        UIView *v=MCDPairChangedViews[i];UIView *parent=i==0?MCDPairParent:MCDPairExpanded;
        CGAffineTransform owned=[MCDPairTransforms[i] CGAffineTransformValue];
        if(CGAffineTransformEqualToTransform(v.transform,owned)){
            // Undo the transform we own, but do not replace unknown bounds.
            v.transform=CGAffineTransformIdentity;
        }
        if(v.superview==parent&&MCDPairRectEqual(v.bounds,[MCDPairBounds[i] CGRectValue])&&MCDPairPointEqual(v.center,[MCDPairNewCenters[i] CGPointValue]))
            v.center=[MCDPairOldCenters[i] CGPointValue];
    }
    if(MCDPairDivider.superview==MCDPairExpanded&&MCDPairDivider.hidden)MCDPairDivider.hidden=MCDPairDividerWasHidden;
    MCDPairParent=nil;MCDPairExpanded=nil;MCDPairHidden=nil;MCDPairDivider=nil;MCDPairCell=nil;MCDPairPath=nil;
    MCDPairChangedViews=nil;MCDPairOldCenters=nil;MCDPairNewCenters=nil;MCDPairBounds=nil;MCDPairTransforms=nil;
}
static BOOL MCDPairHasName(UIView *card,NSUInteger kind){
    for(UIView *v in card.subviews)if([v isKindOfClass:UILabel.class]&&[MCDTitle(v) isEqualToString:MCDMyLabels()[kind]])return YES;
    return NO;
}
static BOOL MCDPairValid(UIWindow *w){
    NSUInteger other=MCDPairExpandedKind==3?4:3;
    UITableView *table=MCDTableForCell(MCDPairCell);
    if(!w||!MCDPairExpanded||!MCDPairHidden||!table||!MCDPairPath||![[table indexPathForCell:MCDPairCell] isEqual:MCDPairPath]||
        MCDPairExpanded.superview!=MCDPairParent||MCDPairHidden.superview!=MCDPairParent||
        !MCDPairHasName(MCDPairExpanded,MCDPairExpandedKind)||!MCDPairHasName(MCDPairHidden,other)||!MCDHasTap(MCDPairExpanded)||
        ![MCDMyEnabled containsIndex:other]||[MCDMyEnabled containsIndex:MCDPairExpandedKind]||!MCDVisualBound(MCDPairHidden))return NO;
    for(NSUInteger i=0;i<MCDPairChangedViews.count;i++){
        UIView *v=MCDPairChangedViews[i];UIView *parent=i==0?MCDPairParent:MCDPairExpanded;
        CGAffineTransform owned=[MCDPairTransforms[i] CGAffineTransformValue];
        if(v.superview!=parent||!MCDPairRectEqual(v.bounds,[MCDPairBounds[i] CGRectValue])||
           !MCDPairAnchor(v)||
           (!CGAffineTransformIsIdentity(v.transform)&&!CGAffineTransformEqualToTransform(v.transform,owned))||
           (!MCDPairPointEqual(v.center,[MCDPairOldCenters[i] CGPointValue])&&!MCDPairPointEqual(v.center,[MCDPairNewCenters[i] CGPointValue])))return NO;
    }
    for(NSUInteger i=0;i<MCDPairChangedViews.count;i++){
        UIView *v=MCDPairChangedViews[i];CGAffineTransform t=[MCDPairTransforms[i] CGAffineTransformValue];
        CGPoint c=[MCDPairNewCenters[i] CGPointValue];
        if(!CGAffineTransformEqualToTransform(v.transform,t))v.transform=t;
        if(!MCDPairPointEqual(v.center,c))v.center=c;
    }
    if(MCDPairDivider)MCDPairDivider.hidden=YES;
    CGRect f=MCDRect(MCDPairExpanded,w),group=MCDRect(MCDPairParent,w);
    if(!MCDPairRectEqual(f,group)||!CGRectContainsRect(w.bounds,f))return NO;
    CGFloat samples[]={0.10,0.30,0.50,0.70,0.90};
    for(int i=0;i<5;i++){
        CGPoint p=CGPointMake(CGRectGetMinX(f)+CGRectGetWidth(f)*samples[i],CGRectGetMidY(f));
        if(!CGRectContainsPoint(MCDPairExpanded.bounds,[MCDPairExpanded convertPoint:p fromView:w])||
           !MCDInside([w hitTest:p withEvent:nil],MCDPairExpanded))return NO;
    }
    return YES;
}
static void MCDMyPairCached(UIWindow *w,NSMutableDictionary<NSNumber *,UIView *> *targets){
    if(!MCDPairExpanded)return;
    if(!MCDPairValid(w)){MCDRestoreMyPair();MCDPairRetryAfter=CFAbsoluteTimeGetCurrent()+1.5;MCDMyPairFinding=@"订单／收藏原生坐标扩宽未匹配";return;}
    targets[@(MCDPairExpandedKind)]=MCDPairExpanded;
    targets[@(MCDPairExpandedKind==3?4:3)]=MCDPairHidden;
}
static void MCDApplyMyPair(UIWindow *w,NSDictionary<NSNumber *,UIView *> *targets){
    if(MCDPairExpanded||CFAbsoluteTimeGetCurrent()<MCDPairRetryAfter)return;
    BOOL hideOrder=[MCDMyEnabled containsIndex:3],hideFavorite=[MCDMyEnabled containsIndex:4];
    if(hideOrder==hideFavorite){MCDMyPairFinding=@"未选择单项扩宽";return;}
    NSUInteger keep=hideOrder?4:3;UIView *card=targets[@(keep)],*other=targets[@(hideOrder?3:4)];
    if(!card||card.hidden||!other||!MCDVisualBound(other)||card.superview!=other.superview||!MCDHasTap(card)||!MCDPairIdentity(card))return;
    UIView *group=card.superview;CGRect orig=card.bounds,groupBounds=group.bounds;
    if(fabs(orig.size.width-205)>6||fabs(groupBounds.size.width-410)>8||fabs(orig.size.height-72)>6||
       !MCDPairPointEqual(orig.origin,CGPointZero)||!MCDPairPointEqual(groupBounds.origin,CGPointZero))return;
    UITableViewCell *cell=MCDCell(card);UITableView *table=MCDTableForCell(cell);NSIndexPath *path=[table indexPathForCell:cell];
    if(!path||!CGRectContainsRect(w.bounds,MCDRect(group,w)))return;
    CGFloat scale=groupBounds.size.width/orig.size.width;
    if(!isfinite(scale)||scale<1.9||scale>2.1)return;
    NSMutableArray<UIView *> *views=[NSMutableArray arrayWithObject:card];
    NSMutableArray *old=[NSMutableArray arrayWithObject:[NSValue valueWithCGPoint:card.center]];
    NSMutableArray *desired=[NSMutableArray arrayWithObject:[NSValue valueWithCGPoint:CGPointMake(CGRectGetMidX(groupBounds),CGRectGetMidY(groupBounds))]];
    NSMutableArray *bounds=[NSMutableArray arrayWithObject:[NSValue valueWithCGRect:orig]];
    NSMutableArray *transforms=[NSMutableArray arrayWithObject:[NSValue valueWithCGAffineTransform:CGAffineTransformMakeScale(scale,1)]];
    UIView *divider=nil;NSUInteger icons=0,labels=0;
    for(UIView *v in card.subviews){
        CGRect f=v.frame;CGFloat x=0;BOOL update=NO;
        if([v isKindOfClass:UIImageView.class]&&fabs(f.size.width-48)<5&&fabs(f.size.height-48)<5){x=groupBounds.size.width-f.size.width/2-10;update=YES;icons++;}
        else if([v isKindOfClass:UILabel.class]){x=CGRectGetMidX(f);update=YES;labels++;}
        else if([v isMemberOfClass:UIView.class]&&f.size.width<=2&&f.size.height>30)divider=v;
        if(update){
            if(!MCDPairIdentity(v)||v.userInteractionEnabled)return;
            [views addObject:v];[old addObject:[NSValue valueWithCGPoint:v.center]];
            [desired addObject:[NSValue valueWithCGPoint:CGPointMake(x/scale,v.center.y)]];
            [bounds addObject:[NSValue valueWithCGRect:v.bounds]];
            [transforms addObject:[NSValue valueWithCGAffineTransform:CGAffineTransformMakeScale(1/scale,1)]];
        }
    }
    if(icons!=1||labels!=2){MCDMyPairFinding=@"未匹配订单／收藏的原生图标和两行文字";return;}
    MCDPairParent=group;MCDPairExpanded=card;MCDPairHidden=other;MCDPairCell=cell;MCDPairPath=path;MCDPairExpandedKind=keep;
    MCDPairChangedViews=views;MCDPairOldCenters=old;MCDPairNewCenters=desired;MCDPairBounds=bounds;MCDPairTransforms=transforms;MCDPairDivider=divider;MCDPairDividerWasHidden=divider.hidden;
    if(!MCDPairValid(w)){MCDRestoreMyPair();MCDPairRetryAfter=CFAbsoluteTimeGetCurrent()+1.5;MCDMyPairFinding=@"原生坐标扩宽验证失败，保留原入口";}
    else MCDMyPairFinding=@"原生坐标扩宽命中校验通过，仍须验证实际点击";
}
