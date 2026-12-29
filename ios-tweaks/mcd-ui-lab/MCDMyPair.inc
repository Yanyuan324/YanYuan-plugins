// Expand a single surviving order/favourites card inside its existing group.
// The card's existing recognizer remains the actual target.
static __weak UIView *MCDPairParent,*MCDPairExpanded,*MCDPairHidden,*MCDPairDivider;
static __weak UITableViewCell *MCDPairCell;
static NSIndexPath *MCDPairPath;
static NSArray<UIView *> *MCDPairChangedViews;
static NSArray<NSValue *> *MCDPairOldFrames,*MCDPairNewFrames;
static NSUInteger MCDPairExpandedKind;
static BOOL MCDPairDividerWasHidden;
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
    for(NSUInteger i=0;i<MCDPairChangedViews.count;i++)if(!MCDPairFrameEqual(MCDPairChangedViews[i].frame,[MCDPairNewFrames[i] CGRectValue]))return NO;
    CGRect f=MCDRect(MCDPairExpanded,w);if(!CGRectContainsRect(w.bounds,f))return NO;
    for(int i=1;i<=3;i++)if(!MCDInside([w hitTest:CGPointMake(CGRectGetMinX(f)+CGRectGetWidth(f)*i/4,CGRectGetMidY(f)) withEvent:nil],MCDPairExpanded))return NO;
    return YES;
}
static void MCDMyPairCached(UIWindow *w,NSMutableDictionary<NSNumber *,UIView *> *targets){
    if(!MCDPairExpanded)return;
    if(!MCDPairValid(w)){MCDRestoreMyPair();return;}
    targets[@(MCDPairExpandedKind)]=MCDPairExpanded;
    targets[@(MCDPairExpandedKind==3?4:3)]=MCDPairHidden;
}
static void MCDApplyMyPair(UIWindow *w,NSDictionary<NSNumber *,UIView *> *targets){
    if(MCDPairExpanded)return;
    BOOL hideOrder=[MCDMyEnabled containsIndex:3],hideFavorite=[MCDMyEnabled containsIndex:4];
    if(hideOrder==hideFavorite)return;
    NSUInteger keep=hideOrder?4:3;UIView *card=targets[@(keep)],*other=targets[@(hideOrder?3:4)];
    if(!card||card.hidden||!other||!MCDVisualBound(other)||card.superview!=other.superview||!MCDHasTap(card))return;
    UIView *group=card.superview;CGRect orig=card.frame,groupBounds=group.bounds;
    if(fabs(orig.size.width-205)>6||fabs(groupBounds.size.width-410)>8||fabs(orig.size.height-72)>6)return;
    UITableViewCell *cell=MCDCell(card);UITableView *table=MCDTableForCell(cell);NSIndexPath *path=[table indexPathForCell:cell];
    if(!path||!CGRectContainsRect(w.bounds,MCDRect(group,w)))return;
    NSMutableArray<UIView *> *views=[NSMutableArray arrayWithObject:card];NSMutableArray *old=[NSMutableArray arrayWithObject:[NSValue valueWithCGRect:orig]];
    NSMutableArray *desired=[NSMutableArray arrayWithObject:[NSValue valueWithCGRect:groupBounds]];
    UIView *divider=nil;
    for(UIView *v in card.subviews){
        CGRect f=v.frame,g=f;BOOL update=NO;
        if([v isKindOfClass:UIImageView.class]&&fabs(f.size.width-48)<5&&fabs(f.size.height-48)<5){g.origin.x=groupBounds.size.width-f.size.width-10;update=YES;}
        else if([v isKindOfClass:UILabel.class]){g.size.width=groupBounds.size.width-f.origin.x-70;update=YES;}
        else if([v isMemberOfClass:UIView.class]&&f.size.width<=2&&f.size.height>30)divider=v;
        if(update){[views addObject:v];[old addObject:[NSValue valueWithCGRect:f]];[desired addObject:[NSValue valueWithCGRect:g]];}
    }
    MCDPairParent=group;MCDPairExpanded=card;MCDPairHidden=other;MCDPairCell=cell;MCDPairPath=path;MCDPairExpandedKind=keep;
    MCDPairChangedViews=views;MCDPairOldFrames=old;MCDPairNewFrames=desired;MCDPairDivider=divider;MCDPairDividerWasHidden=divider.hidden;
    for(NSUInteger i=0;i<views.count;i++)views[i].frame=[desired[i] CGRectValue];
    divider.hidden=YES;
    if(!MCDPairValid(w))MCDRestoreMyPair();
}
