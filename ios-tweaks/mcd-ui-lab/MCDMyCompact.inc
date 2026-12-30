static NSHashTable<UITableView *> *MCDPendingHeightTables;
static BOOL MCDCanRelayout(UITableView *table) {
    return table && table.window && UIApplication.sharedApplication.applicationState==UIApplicationStateActive &&
        !table.dragging && !table.decelerating && !table.editing && !table.hasUncommittedUpdates && !MCDUpdatingHeights;
}
static BOOL MCDRecalculateHeights(UITableView *table) {
    if(!MCDCanRelayout(table))return NO;
    MCDUpdatingHeights=YES;
    @try{[UIView performWithoutAnimation:^{[table beginUpdates];[table endUpdates];}];}
    @finally{MCDUpdatingHeights=NO;}
    return YES;
}
static void MCDQueueHeightRestore(UITableView *table) {
    if(!table)return;
    if(!MCDPendingHeightTables)MCDPendingHeightTables=[NSHashTable weakObjectsHashTable];
    if(!MCDRecalculateHeights(table))[MCDPendingHeightTables addObject:table];
    else [MCDPendingHeightTables removeObject:table];
}
static BOOL MCDFlushHeightRestore(UITableView *table) {
    if(![MCDPendingHeightTables containsObject:table])return YES;
    if(!MCDRecalculateHeights(table))return NO;
    [MCDPendingHeightTables removeObject:table];return YES;
}
// V26: reuse the exact-instance UITableView subclass for the known home
// table; the original IMP is always forwarded and no global hook is used.
static __weak UITableView *MCDHomeScopedTable;
static __weak id<UITableViewDataSource> MCDHomeScopedSource;
static __weak id<UITableViewDelegate> MCDHomeScopedDelegate;
static BOOL MCDHomeScopedVerified=NO;
// V50: the Mine table may be observed before (or without) the row-height
// proxy, so first-entry card arrival is an event, not a timer phase. The
// delegate snapshot is the app's original delegate; the proxy, when it
// later installs on this same table, must wrap exactly that delegate.
static __weak UITableView *MCDMineScopedTable;
static __weak id<UITableViewDataSource> MCDMineScopedSource;
static __weak id<UITableViewDelegate> MCDMineScopedDelegate;
static BOOL MCDMineScopedVerified=NO;
static NSHashTable<UIView *> *MCDMineEarlyHidden;
static void MCDReleaseMineEarly(void){
    NSHashTable *old=MCDMineEarlyHidden;MCDMineEarlyHidden=nil;
    for(UIView *v in old.allObjects)
        if(v.hidden&&![MCDHiddenRecords objectForKey:v])v.hidden=NO;
}
// Same-pass handoff from provisional layout hiding to a recorded hide:
// unhide and re-hide inside one main-thread pass, so no frame can show it.
static void MCDMineEarlyFormalize(UIView *v){
    if(v&&[MCDMineEarlyHidden containsObject:v]){
        [MCDMineEarlyHidden removeObject:v];
        if(v.hidden&&![MCDHiddenRecords objectForKey:v])v.hidden=NO;
    }
}
static void MCDMarkScopedDirty(UITableView *table,BOOL reload);
static void MCDHomeEarlyPass(UITableView *t);
static void MCDMineLayoutReview(UITableView *t);
static void MCDRestoreHomeTableObservation(void){
    MCDRestoreHomeScroll();MCDReleaseEarlyHome();
    UITableView *table=MCDHomeScopedTable;
    MCDHomeScopedTable=nil;MCDHomeScopedSource=nil;MCDHomeScopedDelegate=nil;
    MCDHomeScopedVerified=NO;
    if(table&&object_getClass(table)==MCDScopedTableClass&&table!=MCDMyDelegate.table&&table!=MCDMineScopedTable)
        object_setClass(table,UITableView.class);
}
static void MCDRestoreMineTableObservation(void){
    MCDReleaseMineEarly();
    UITableView *table=MCDMineScopedTable;
    MCDMineScopedTable=nil;MCDMineScopedSource=nil;MCDMineScopedDelegate=nil;
    MCDMineScopedVerified=NO;
    if(table&&object_getClass(table)==MCDScopedTableClass&&table!=MCDMyDelegate.table&&table!=MCDHomeScopedTable)
        object_setClass(table,UITableView.class);
}
static void MCDScopedInvalidate(UITableView *table,SEL cmd) {
    if(NSThread.isMainThread&&table==MCDHomeScrollOwned)MCDRestoreHomeScroll();
    // invalid alone makes every height/selection callback fall back to the
    // original delegate; keeping hiddenPaths avoids state churn while the
    // outer stable pass rebuilds the mapping atomically.
    if(NSThread.isMainThread&&MCDMyDelegate.table==table && !MCDUpdatingHeights){
        MCDMineShieldBegin(table,YES);
        NSInteger cause=cmd==@selector(reloadData)?1:cmd==@selector(setDataSource:)?2:
            cmd==@selector(reconfigureRowsAtIndexPaths:)?3:cmd==@selector(performBatchUpdates:completion:)?4:5;
        MCDLogRecord(@"mine_list_invalidated",table,MCDMyDelegate.mapping.count,MCDMyDelegate.hiddenPaths.count,cause,YES);
        MCDMyDelegate.invalid=YES;
    }
}
static IMP MCDBaseTableIMP(SEL cmd){return class_getMethodImplementation(UITableView.class,cmd);}
static void MCDScopedLayout(UITableView *t,SEL cmd){
    ((void(*)(id,SEL))MCDBaseTableIMP(cmd))(t,cmd);
    // Update only the already-owned inert background after UIKit layout.
    // Never trigger beginUpdates/reloadData, row queries or delegate changes.
    if(MCDMyDelegate.table==t&&t.delegate==MCDMyDelegate)MCDRefreshMyBottomFillGeometry(t);
    if(t==MCDHomeScopedTable)MCDHomeEarlyPass(t);
    if(t==MCDMineScopedTable)MCDMineLayoutReview(t);
    MCDGuardVisualPass(nil,t);
    MCDMarkScopedDirty(t,NO);
}
static void MCDScopedNoArg(UITableView *t,SEL cmd){MCDScopedInvalidate(t,cmd);((void(*)(id,SEL))MCDBaseTableIMP(cmd))(t,cmd);MCDMarkScopedDirty(t,YES);}
static void MCDScopedObject(UITableView *t,SEL cmd,id obj){MCDScopedInvalidate(t,cmd);((void(*)(id,SEL,id))MCDBaseTableIMP(cmd))(t,cmd,obj);MCDMarkScopedDirty(t,YES);}
static void MCDScopedAnimated(UITableView *t,SEL cmd,id paths,UITableViewRowAnimation anim){MCDScopedInvalidate(t,cmd);((void(*)(id,SEL,id,UITableViewRowAnimation))MCDBaseTableIMP(cmd))(t,cmd,paths,anim);MCDMarkScopedDirty(t,YES);}
static void MCDScopedMoveRow(UITableView *t,SEL cmd,NSIndexPath *a,NSIndexPath *b){MCDScopedInvalidate(t,cmd);((void(*)(id,SEL,id,id))MCDBaseTableIMP(cmd))(t,cmd,a,b);MCDMarkScopedDirty(t,YES);}
static void MCDScopedMoveSection(UITableView *t,SEL cmd,NSInteger a,NSInteger b){MCDScopedInvalidate(t,cmd);((void(*)(id,SEL,NSInteger,NSInteger))MCDBaseTableIMP(cmd))(t,cmd,a,b);MCDMarkScopedDirty(t,YES);}
static void MCDScopedBatch(UITableView *t,SEL cmd,void(^updates)(void),void(^completion)(BOOL)){MCDScopedInvalidate(t,cmd);((void(*)(id,SEL,id,id))MCDBaseTableIMP(cmd))(t,cmd,updates,completion);MCDMarkScopedDirty(t,YES);}
static BOOL MCDAddScopedMethod(Class cls,SEL selector,IMP imp){
    Method m=class_getInstanceMethod(UITableView.class,selector);
    return !m||class_addMethod(cls,selector,imp,method_getTypeEncoding(m));
}
static BOOL MCDInstallScopedObservation(UITableView *table) {
    if(!table || object_getClass(table)!=UITableView.class)return NO;
    if(!MCDScopedTableClass){
        Class cls=objc_allocateClassPair(UITableView.class,"MCDLab14ScopedMyTable",0);
        if(!cls)return NO;
        BOOL ok=MCDAddScopedMethod(cls,@selector(layoutSubviews),(IMP)MCDScopedLayout);
        for(NSString *name in @[@"reloadData"])ok &= MCDAddScopedMethod(cls,NSSelectorFromString(name),(IMP)MCDScopedNoArg);
        for(NSString *name in @[@"setDataSource:",@"reconfigureRowsAtIndexPaths:"])ok &= MCDAddScopedMethod(cls,NSSelectorFromString(name),(IMP)MCDScopedObject);
        for(NSString *name in @[@"reloadRowsAtIndexPaths:withRowAnimation:",@"insertRowsAtIndexPaths:withRowAnimation:",@"deleteRowsAtIndexPaths:withRowAnimation:",
             @"reloadSections:withRowAnimation:",@"insertSections:withRowAnimation:",@"deleteSections:withRowAnimation:"])
            ok &= MCDAddScopedMethod(cls,NSSelectorFromString(name),(IMP)MCDScopedAnimated);
        ok &= MCDAddScopedMethod(cls,@selector(moveRowAtIndexPath:toIndexPath:),(IMP)MCDScopedMoveRow);
        ok &= MCDAddScopedMethod(cls,@selector(moveSection:toSection:),(IMP)MCDScopedMoveSection);
        ok &= MCDAddScopedMethod(cls,@selector(performBatchUpdates:completion:),(IMP)MCDScopedBatch);
        if(!ok){objc_disposeClassPair(cls);return NO;}
        objc_registerClassPair(cls);MCDScopedTableClass=cls;
    }
    object_setClass(table,MCDScopedTableClass);return object_getClass(table)==MCDScopedTableClass;
}
static void MCDObserveKnownHomeTable(UIViewController *root){
    if(!root||(!MCDShortcutsEnabled&&!MCDMarketingEnabled&&!MCDYellowEnabled)){
        MCDRestoreHomeTableObservation();return;
    }
    // Only a table containing at least one already shape-verified home cell
    // may be observed. If targets temporarily detach, retain exact ownership.
    UITableView *candidate=nil;
    for(id obj in @[(id)MCDShortcutsCell?:NSNull.null,(id)MCDMarketingCell?:NSNull.null,(id)MCDYellowCell?:NSNull.null]){
        if(![obj isKindOfClass:UITableViewCell.class])continue;
        UITableView *t=MCDTableForCell(obj);
        if(!t||!MCDInside(t,root.viewIfLoaded))continue;
        if(candidate&&candidate!=t){MCDRestoreHomeTableObservation();return;}candidate=t;
    }
    if(MCDHomeScopedTable&&(!MCDInside(MCDHomeScopedTable,root.viewIfLoaded)||
       MCDHomeScopedTable.dataSource!=MCDHomeScopedSource||MCDHomeScopedTable.delegate!=MCDHomeScopedDelegate||
       object_getClass(MCDHomeScopedTable)!=MCDScopedTableClass||
       (candidate&&candidate!=MCDHomeScopedTable)))MCDRestoreHomeTableObservation();
    if(candidate&&candidate==MCDHomeScopedTable)MCDHomeScopedVerified=YES;
    if(MCDHomeScopedTable||!candidate||!candidate.dataSource||!candidate.delegate||
       candidate==MCDMyDelegate.table||object_getClass(candidate)!=UITableView.class)return;
    if(MCDInstallScopedObservation(candidate)){
        MCDHomeScopedTable=candidate;MCDHomeScopedSource=candidate.dataSource;MCDHomeScopedDelegate=candidate.delegate;
        MCDHomeScopedVerified=YES;
    }
}
static void MCDStopMyCollapse(void) {
    if(!MCDMyDelegate)return;
    MCDLab14MyDelegate *proxy=MCDMyDelegate; UITableView *table=proxy.table;
    MCDLogRecord(@"mine_list_stop",table,proxy.mapping.count,proxy.hiddenPaths.count,proxy.invalid,NO);
    proxy.invalid=YES;proxy.hiddenPaths=[NSSet set];
    id<UITableViewDelegate> original=proxy.original;
    if(table.delegate==proxy)table.delegate=original;
    if(table && object_getClass(table)==MCDScopedTableClass && proxy.originalTableClass)
        object_setClass(table,proxy.originalTableClass);
    if(MCDMineScopedTable==table){
        MCDReleaseMineEarly();
        MCDMineScopedTable=nil;MCDMineScopedSource=nil;MCDMineScopedDelegate=nil;
        MCDMineScopedVerified=NO;
    }
    MCDMyDelegate=nil;MCDQueueHeightRestore(table);
}
__attribute__((unused)) static NSDictionary<NSIndexPath *,NSNumber *> *MCDMyFullMapping(UIWindow *w,UITableView *table) {
    NSMutableDictionary<NSNumber *,NSIndexPath *> *byKind=[NSMutableDictionary dictionary];
    for(UITableViewCell *cell in table.visibleCells){
        NSUInteger k=MCDMyListKind(w,cell);NSIndexPath *p=[table indexPathForCell:cell];
        if(k<5||k>=17||!p)continue;
        if(byKind[@(k)])return nil;byKind[@(k)]=p;
    }
    if(byKind.count!=12)return nil;
    NSMutableDictionary *result=[NSMutableDictionary dictionary];
    NSArray<NSNumber *> *counts=MCDTableSignature(table);if(!counts)return nil;
    NSInteger firstFlat=-1;
    for(NSUInteger k=5;k<17;k++){
        NSIndexPath *p=byKind[@(k)];NSInteger flat=p.row;
        if(p.section<0||p.section>=(NSInteger)counts.count||p.row<0||p.row>=counts[(NSUInteger)p.section].integerValue)return nil;
        for(NSInteger section=0;section<p.section;section++)flat+=counts[(NSUInteger)section].integerValue;
        if(k==5)firstFlat=flat;
        if(flat!=firstFlat+(NSInteger)(k-5))return nil;
        result[p]=@(k);
    }
    return result;
}
// Cache only a previously verified full fixed-list mapping; never save
// account data. Check the table signature, data-source class and at least
// two currently visible confirmed anchors before reusing it.
static NSString *const MCDMyListCacheKey=@"com.yanyuan.mcd-ui.my-list-mapping.v1";
static NSInteger MCDMyFlatPath(NSIndexPath *path,NSArray<NSNumber *> *counts){
    if(!path||path.section<0||path.section>=(NSInteger)counts.count||
       path.row<0||path.row>=counts[(NSUInteger)path.section].integerValue)return -1;
    NSInteger flat=path.row;
    for(NSInteger section=0;section<path.section;section++)flat+=counts[(NSUInteger)section].integerValue;
    return flat;
}
static NSDictionary<NSIndexPath *,NSNumber *> *MCDMyObservedList(UIWindow *w,UITableView *table,NSArray<NSNumber *> *signature){
    NSMutableDictionary<NSIndexPath *,NSNumber *> *observed=[NSMutableDictionary dictionary];
    NSMutableSet *kinds=[NSMutableSet set];NSInteger base=NSIntegerMin;
    for(UITableViewCell *cell in table.visibleCells){
        NSUInteger kind=MCDMyListKind(w,cell);if(kind<5||kind>=17)continue;
        NSIndexPath *path=[table indexPathForCell:cell];NSInteger flat=MCDMyFlatPath(path,signature);
        if(flat<0||[kinds containsObject:@(kind)]||observed[path])return nil;
        NSInteger candidate=flat-(NSInteger)(kind-5);
        if(base==NSIntegerMin)base=candidate;else if(base!=candidate)return nil;
        [kinds addObject:@(kind)];observed[path]=@(kind);
    }
    return observed.count?observed:nil;
}
static BOOL MCDMyVerifyComplete(NSDictionary<NSIndexPath *,NSNumber *> *mapping,NSArray<NSNumber *> *sig){
    NSMutableSet *kinds=[NSMutableSet set];NSInteger base=NSIntegerMin;
    for(NSIndexPath *path in mapping){
        NSUInteger kind=mapping[path].unsignedIntegerValue;if(kind<5||kind>=17)continue;
        NSInteger flat=MCDMyFlatPath(path,sig);if(flat<0||[kinds containsObject:@(kind)])return NO;
        NSInteger candidate=flat-(NSInteger)(kind-5);
        if(base==NSIntegerMin)base=candidate;else if(base!=candidate)return NO;
        [kinds addObject:@(kind)];
    }
    return kinds.count==12;
}
static void MCDMySaveListMapping(UITableView *table,NSDictionary<NSIndexPath *,NSNumber *> *map,NSArray<NSNumber *> *sig){
    if(!table.dataSource||!sig||!MCDMyVerifyComplete(map,sig))return;
    NSMutableArray *rows=[NSMutableArray array];
    for(NSUInteger kind=5;kind<17;kind++)for(NSIndexPath *path in map)if(map[path].unsignedIntegerValue==kind)
        [rows addObject:@{@"kind":@(kind),@"section":@(path.section),@"row":@(path.row)}];
    NSDictionary *entry=@{@"source":NSStringFromClass([table.dataSource class]),@"signature":sig,@"rows":rows};
    if(![entry isEqual:[NSUserDefaults.standardUserDefaults objectForKey:MCDMyListCacheKey]])
        [NSUserDefaults.standardUserDefaults setObject:entry forKey:MCDMyListCacheKey];
}
static NSDictionary<NSIndexPath *,NSNumber *> *MCDMyRestoreListMapping(UITableView *table,NSArray<NSNumber *> *sig,NSDictionary<NSIndexPath *,NSNumber *> *observed){
    if(observed.count<2||!table.dataSource)return nil;
    id raw=[NSUserDefaults.standardUserDefaults objectForKey:MCDMyListCacheKey];
    if(![raw isKindOfClass:NSDictionary.class]||![raw[@"source"] isEqual:NSStringFromClass([table.dataSource class])]||
       ![raw[@"signature"] isEqual:sig]||![raw[@"rows"] isKindOfClass:NSArray.class]||[raw[@"rows"] count]!=12)return nil;
    NSMutableDictionary *map=[NSMutableDictionary dictionary];
    for(id row in raw[@"rows"]){
        if(![row isKindOfClass:NSDictionary.class]||![row[@"kind"] isKindOfClass:NSNumber.class]||
           ![row[@"section"] isKindOfClass:NSNumber.class]||![row[@"row"] isKindOfClass:NSNumber.class])return nil;
        NSInteger section=[row[@"section"] integerValue],index=[row[@"row"] integerValue],kind=[row[@"kind"] integerValue];
        if(section<0||index<0||kind<5||kind>=17)return nil;
        NSIndexPath *path=[NSIndexPath indexPathForRow:index inSection:section];if(map[path])return nil;
        map[path]=@(kind);
    }
    if(!MCDMyVerifyComplete(map,sig))return nil;
    for(NSIndexPath *path in observed)if(![map[path] isEqual:observed[path]])return nil;
    return map;
}
// Coupon row remains independently identified by its exact original shape.
static NSDictionary<NSIndexPath *,NSNumber *> *MCDMyVisibleMapping(UIWindow *w,UITableView *table) {
    NSArray *sig=MCDTableSignature(table);if(!sig)return nil;
    NSDictionary *observed=MCDMyObservedList(w,table,sig);
    if(observed.count==12)MCDMySaveListMapping(table,observed,sig);
    // Persisted positions are hints, never authority to collapse an unseen
    // row. Same-count reorder can leave visible anchors unchanged. Only
    // merge paths whose exact labels and geometry were observed now; the
    // live scoped proxy retains prior confirmed paths while structurally valid.
    NSDictionary *cached=MCDMyRestoreListMapping(table,sig,observed);
    NSMutableDictionary *map=[NSMutableDictionary dictionary];
    for(NSIndexPath *path in observed){
        NSNumber *kind=observed[path];
        if(!cached||[cached[path] isEqual:kind])map[path]=kind;
    }
    NSIndexPath *coupon=nil;BOOL ambiguous=NO;
    for(UITableViewCell *cell in table.visibleCells)if(MCDMyCouponShape(w,cell)){
        NSIndexPath *path=[table indexPathForCell:cell];if(!path)continue;
        if(coupon&&!([coupon isEqual:path])){ambiguous=YES;break;}coupon=path;
    }
    if(coupon&&!ambiguous&&!map[coupon])map[coupon]=@17;
    return map.count?map:nil;
}
static BOOL MCDMyExtendMapping(MCDLab14MyDelegate *proxy,NSDictionary<NSIndexPath *,NSNumber *> *observed){
    NSMutableDictionary *merged=[proxy.mapping mutableCopy];
    for(NSIndexPath *path in observed){
        NSNumber *kind=observed[path];
        if(merged[path]&&![merged[path] isEqual:kind])return NO;
        for(NSIndexPath *old in merged)if([merged[old] isEqual:kind]&&![old isEqual:path])return NO;
        merged[path]=kind;
    }
    proxy.mapping=merged;MCDMySaveListMapping(proxy.table,merged,proxy.signature);return YES;
}
static void MCDUpdateMyCollapse(UIWindow *w,UIViewController *top,UITableView *table) {
    // Delegate callbacks never enter here. Only inspect row signatures or
    // mutate the scoped proxy when the foreground table is stable.
    if(!MCDCanRelayout(table)){MCDMyLayoutFinding=@"等待列表停止更新或滚动";return;}
    NSUInteger first=[MCDMyEnabled indexGreaterThanOrEqualToIndex:5];
    if(first==NSNotFound||first>17){MCDStopMyCollapse();MCDMyLayoutFinding=@"未选择需收起的列表项";return;}
    if(MCDMyDelegate&&(![MCDMyDelegate validIdentity:table]||
       MCDMyDelegate.tabs!=MCDTabs(top)||MCDMyDelegate.mineRoot!=top))MCDStopMyCollapse();
    // A structural reload invalidates old paths before UIKit asks for heights.
    // Keep the exact observer attached and rebuild solely from currently
    // confirmed visible cells, rather than detach/reinstall and restore twice.
    if(MCDMyDelegate&&(![MCDMyDelegate validFor:table])){
        MCDLab14MyDelegate *proxy=MCDMyDelegate;
        proxy.invalid=YES;proxy.hiddenPaths=[NSSet set];
        NSArray *sig=MCDTableSignature(table);
        NSMutableDictionary *fresh=[MCDMyVisibleMapping(w,table) mutableCopy]?:[NSMutableDictionary dictionary];
        if(!sig)return;
        for(UITableViewCell *cell in table.visibleCells){
            NSIndexPath *path=[table indexPathForCell:cell];NSNumber *kind=path?proxy.mapping[path]:nil;
            if(!kind||fresh[path]||CGRectGetHeight(cell.bounds)>2.0||!MCDMyRawMatches(cell,kind.unsignedIntegerValue))continue;
            if(MCDMyFlatPath(path,sig)<0||[fresh.allValues containsObject:kind])continue;
            fresh[path]=kind;
        }
        if(!fresh.count){MCDMyLayoutFinding=@"原生刷新中，等待真实行重新校验";return;}
        MCDLogRecord(@"mine_list_rebuild",table,proxy.mapping.count,fresh.count,[sig isEqual:proxy.signature],NO);
        proxy.mapping=fresh;proxy.signature=sig;proxy.invalid=NO;
    }
    if(!MCDFlushHeightRestore(table)){MCDMyLayoutFinding=@"等待恢复原行高";return;}
    if(!MCDMyDelegate){
        if(!MCDCanRelayout(table)){MCDMyLayoutFinding=@"等待列表停止滚动";return;}
        NSDictionary *mapping=MCDMyVisibleMapping(w,table);id<UITableViewDelegate> original=table.delegate;
        BOOL requested=NO;
        for(NSNumber *kind in mapping.allValues)if([MCDMyEnabled containsIndex:kind.unsignedIntegerValue]){requested=YES;break;}
        if(!requested){MCDLogRecord(@"mine_list_wait",table,mapping.count,0,1,YES);MCDMyLayoutFinding=@"等待所选项目的原生行匹配";return;}
        BOOL alreadyObserved=object_getClass(table)==MCDScopedTableClass&&
            table==MCDMineScopedTable&&table.dataSource==MCDMineScopedSource&&
            original==MCDMineScopedDelegate;
        if(!mapping||!original||!table.dataSource||
           (object_getClass(table)!=UITableView.class&&!alreadyObserved)){
            MCDMyLayoutFinding=@"等待识别所选列表行或校验已保存位置";return;
        }
        MCDLab14MyDelegate *proxy=[MCDLab14MyDelegate new];
        proxy.original=original;proxy.source=table.dataSource;proxy.table=table;proxy.tabs=MCDTabs(top);proxy.mineRoot=top;proxy.mineContainer=proxy.tabs.viewControllers.lastObject;
        proxy.mapping=mapping;proxy.signature=MCDTableSignature(table);proxy.hiddenPaths=[NSSet set];
        if(!proxy.signature)return;
        proxy.originalTableClass=UITableView.class;
        if(object_getClass(table)==UITableView.class&&!MCDInstallScopedObservation(table))return;
        if(object_getClass(table)!=MCDScopedTableClass)return;
        MCDMineScopedTable=table;MCDMineScopedSource=table.dataSource;MCDMineScopedDelegate=original;
        MCDMyDelegate=proxy;table.delegate=proxy;
        MCDLogRecord(@"mine_list_installed",table,proxy.mapping.count,proxy.hiddenPaths.count,proxy.invalid,NO);
    }
    MCDLab14MyDelegate *proxy=MCDMyDelegate;
    NSDictionary *observed=MCDMyVisibleMapping(w,table);
    if(observed&&!MCDMyExtendMapping(proxy,observed)){MCDStopMyCollapse();MCDMyLayoutFinding=@"列表位置改变，已恢复高度";return;}
    for(UITableViewCell *cell in table.visibleCells){
        NSIndexPath *p=[table indexPathForCell:cell];NSNumber *expected=p?proxy.mapping[p]:nil;
        if(expected&&!MCDMyRawMatches(cell,expected.unsignedIntegerValue)){proxy.invalid=YES;break;}
    }
    if(proxy.invalid){MCDLogRecord(@"mine_list_invalid",table,proxy.mapping.count,proxy.hiddenPaths.count,1,NO);MCDStopMyCollapse();MCDMyLayoutFinding=@"列表结构改变，已恢复高度";return;}
    NSMutableSet *target=[NSMutableSet set];
    [proxy.mapping enumerateKeysAndObjectsUsingBlock:^(NSIndexPath *path,NSNumber *kind,__unused BOOL *stop){
        if([MCDMyEnabled containsIndex:kind.unsignedIntegerValue])[target addObject:path];
    }];
    if(![target isEqualToSet:proxy.hiddenPaths]&&MCDCanRelayout(table)){
        for(UIView *v in MCDMyHidden.keyEnumerator.allObjects)if([[MCDMyHidden objectForKey:v] unsignedIntegerValue]>=5){
            NSNumber *kind=[MCDMyHidden objectForKey:v];
            MCDLab13HiddenRecord *r=[MCDHiddenRecords objectForKey:v];
            NSIndexPath *path=r.cell?[table indexPathForCell:r.cell]:nil;
            BOOL keep=r.table==table&&path&&[r.path isEqual:path]&&[target containsObject:path]&&
                [proxy.mapping[path] isEqual:kind]&&MCDVisualStillOwned(v)&&MCDMyRawMatches(r.cell,kind.unsignedIntegerValue);
            if(!keep){MCDLogRecord(@"mine_row_restore",v,kind.unsignedIntegerValue,path!=nil,v.hidden,NO);MCDVisualRestore(v);[MCDMyHidden removeObjectForKey:v];}
        }
        MCDLogRecord(@"mine_list_delta",table,proxy.hiddenPaths.count,target.count,proxy.mapping.count,NO);
        if(MCDLogRecording)[proxy.mapping enumerateKeysAndObjectsUsingBlock:^(NSIndexPath *path,NSNumber *kind,__unused BOOL *stop){
            MCDLogRecord(@"mine_map_row",table,kind.integerValue,path.section,path.row,YES);
        }];
        proxy.hiddenPaths=target;MCDRecalculateHeights(table);
        MCDLogRecord(@"mine_list_heights",table,proxy.mapping.count,proxy.hiddenPaths.count,proxy.invalid,NO);
    }
    MCDMyLayoutFinding=[NSString stringWithFormat:@"原生列表收起实验：%lu 项",(unsigned long)proxy.hiddenPaths.count];
    MCDLogRecord(@"mine_list_state",table,proxy.mapping.count,proxy.hiddenPaths.count,proxy.invalid,YES);
}
