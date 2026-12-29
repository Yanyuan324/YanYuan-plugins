// Expand a single surviving order/favourites card inside its existing group.
// The card's existing recognizer remains the actual target.
static __weak UIView *MCDPairParent,*MCDPairExpanded,*MCDPairHidden,*MCDPairDivider;
static __weak UITableViewCell *MCDPairCell;
static NSIndexPath *MCDPairPath;
static NSArray<UIView *> *MCDPairChangedViews;
static NSArray<NSValue *> *MCDPairOldFrames,*MCDPairNewFrames;
static NSUInteger MCDPairExpandedKind;
static BOOL MCDPairDividerWasHidden;
static CFAbsoluteTime MCDPairRetryAfter=0;
static NSString *MCDMyPairFinding=@"订单／收藏单项等待匹配";
static BOOL MCDPairFrameEqual(CGRect a,CGRect b){
    return fabs(a.origin.x-b.origin.x)<1&&fabs(a.origin.y-b.origin.y)<1&&fabs(a.size.width-b.size.width)<1&&fabs(a.size.height-b.size.height)<1;
}
static void MCDRestoreMyPair(void){
    for(NSUInteger i=0;i<MCDPairChangedViews.count;i++){
        UIView *v=MCDPairChangedViews[i];UIView *expected=i==0?MCDPairParent:MCDPairExpanded;
        if(v.superview==expected&&MCDPairFrameEqual(v.frame,[MCDPairNewFrames[i] CGRectValue]))v.frame=[MCDPairOldFrames[i] CGRectValue];
    }
    if(MCDPairDivider.superview==MCDPairExpanded&&MCDPairDivider.hidden)MCDPairDivider.hidden=MCDPairDividerWasHidden;
    MCDPairParent=nil;MCDPairExpanded=nil;MCDPairHidden=nil;MCDPairDivider=nil;MCDPairCell=nil;MCDPairPath=nil;
    MCDPairChangedViews=nil;MCDPairOldFrames=nil;MCDPairNewFrames=nil;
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
        !MCDPairHasName(MCDPairExpanded,MCDPairExpandedKind)||!MCDPairHasName(MCDPairHidden,other)||
        ![MCDMyEnabled containsIndex:other]||[MCDMyEnabled containsIndex:MCDPairExpandedKind]||!MCDVisualBound(MCDPairHidden))return NO;
    // The app may restore its original frames on a harmless layout pass.
    // Reapply only to the same verified card and original/new child frames.
    // Never force unknown/recycled geometry or use fake hit targets.
    for(NSUInteger i=0;i<MCDPairChangedViews.count;i++){
        UIView *v=MCDPairChangedViews[i];UIView *expected=i==0?MCDPairParent:MCDPairExpanded;
        if(v.superview!=expected)return NO;
        CGRect old=[MCDPairOldFrames[i] CGRectValue],desired=[MCDPairNewFrames[i] CGRectValue];
        if(!MCDPairFrameEqual(v.frame,desired)&&!MCDPairFrameEqual(v.frame,old))return NO;
    }
    for(NSUInteger i=0;i<MCDPairChangedViews.count;i++){
        UIView *v=MCDPairChangedViews[i];CGRect desired=[MCDPairNewFrames[i] CGRectValue];
        if(!MCDPairFrameEqual(v.frame,desired))v.frame=desired;
    }
    if(MCDPairDivider)MCDPairDivider.hidden=YES;
    CGRect f=MCDRect(MCDPairExpanded,w);if(!CGRectContainsRect(w.bounds,f))return NO;
    CGFloat samples[]={0.10,0.30,0.50,0.70,0.90};
    for(int i=0;i<5;i++)if(!MCDInside([w hitTest:CGPointMake(CGRectGetMinX(f)+CGRectGetWidth(f)*samples[i],CGRectGetMidY(f)) withEvent:nil],MCDPairExpanded))return NO;
    return YES;
}
static void MCDMyPairCached(UIWindow *w,NSMutableDictionary<NSNumber *,UIView *> *targets){
    if(!MCDPairExpanded)return;
    if(!MCDPairValid(w)){MCDRestoreMyPair();MCDPairRetryAfter=CFAbsoluteTimeGetCurrent()+1.5;MCDMyPairFinding=@"订单／收藏整行命中或布局未匹配";return;}
    targets[@(MCDPairExpandedKind)]=MCDPairExpanded;
    targets[@(MCDPairExpandedKind==3?4:3)]=MCDPairHidden;
}
static void MCDApplyMyPair(UIWindow *w,NSDictionary<NSNumber *,UIView *> *targets){
    if(MCDPairExpanded||CFAbsoluteTimeGetCurrent()<MCDPairRetryAfter)return;
    BOOL hideOrder=[MCDMyEnabled containsIndex:3],hideFavorite=[MCDMyEnabled containsIndex:4];
    if(hideOrder==hideFavorite){MCDMyPairFinding=@"未选择单项扩宽";return;}
    NSUInteger keep=hideOrder?4:3;UIView *card=targets[@(keep)],*other=targets[@(hideOrder?3:4)];
    if(!card||card.hidden||!other||!MCDVisualBound(other)||card.superview!=other.superview||!MCDHasTap(card))return;
    UIView *group=card.superview;CGRect orig=card.frame,groupBounds=group.bounds;
    if(fabs(orig.size.width-205)>6||fabs(groupBounds.size.width-410)>8||fabs(orig.size.height-72)>6)return;
    UITableViewCell *cell=MCDCell(card);UITableView *table=MCDTableForCell(cell);NSIndexPath *path=[table indexPathForCell:cell];
    if(!path||!CGRectContainsRect(w.bounds,MCDRect(group,w)))return;
    NSMutableArray<UIView *> *views=[NSMutableArray arrayWithObject:card];NSMutableArray *old=[NSMutableArray arrayWithObject:[NSValue valueWithCGRect:orig]];
    NSMutableArray *desired=[NSMutableArray arrayWithObject:[NSValue valueWithCGRect:groupBounds]];
    UIView *divider=nil;NSUInteger icons=0,labels=0;
    for(UIView *v in card.subviews){
        CGRect f=v.frame,g=f;BOOL update=NO;
        if([v isKindOfClass:UIImageView.class]&&fabs(f.size.width-48)<5&&fabs(f.size.height-48)<5){g.origin.x=groupBounds.size.width-f.size.width-10;update=YES;icons++;}
        else if([v isKindOfClass:UILabel.class]){g.size.width=groupBounds.size.width-f.origin.x-70;update=YES;labels++;}
        else if([v isMemberOfClass:UIView.class]&&f.size.width<=2&&f.size.height>30)divider=v;
        if(update){[views addObject:v];[old addObject:[NSValue valueWithCGRect:f]];[desired addObject:[NSValue valueWithCGRect:g]];}
    }
    if(icons!=1||labels!=2){MCDMyPairFinding=@"未匹配订单／收藏的原生图标和两行文字";return;}
    MCDPairParent=group;MCDPairExpanded=card;MCDPairHidden=other;MCDPairCell=cell;MCDPairPath=path;MCDPairExpandedKind=keep;
    MCDPairChangedViews=views;MCDPairOldFrames=old;MCDPairNewFrames=desired;MCDPairDivider=divider;MCDPairDividerWasHidden=divider.hidden;
    for(NSUInteger i=0;i<views.count;i++)views[i].frame=[desired[i] CGRectValue];
    if(divider)divider.hidden=YES;
    if(!MCDPairValid(w)){MCDRestoreMyPair();MCDPairRetryAfter=CFAbsoluteTimeGetCurrent()+1.5;MCDMyPairFinding=@"整行命中验证失败，保留原入口";}
    else MCDMyPairFinding=@"单项整行命中校验通过，仍须验证实际点击";
}
