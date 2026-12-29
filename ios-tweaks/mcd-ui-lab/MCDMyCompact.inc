static NSHashTable<UITableView *> *MCDPendingHeightTables;
static BOOL MCDCanRelayout(UITableView *table) {
    return table && table.window && UIApplication.sharedApplication.applicationState==UIApplicationStateActive &&
        !table.dragging && !table.decelerating && !table.editing && !table.hasUncommittedUpdates && !MCDUpdatingHeights;
}
static BOOL MCDRecalculateHeights(UITableView *table) {
    if(!MCDCanRelayout(table))return NO;
    MCDUpdatingHeights=YES;
    [UIView performWithoutAnimation:^{[table beginUpdates];[table endUpdates];}];
    MCDUpdatingHeights=NO;return YES;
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
static Class MCDScopedTableClass;
static void MCDScopedInvalidate(UITableView *table) {
    if(MCDMyDelegate.table==table && !MCDUpdatingHeights){
        MCDMyDelegate.invalid=YES;MCDMyDelegate.hiddenPaths=[NSSet set];
    }
}
static IMP MCDBaseTableIMP(SEL cmd){return class_getMethodImplementation(UITableView.class,cmd);}
static void MCDScopedNoArg(UITableView *t,SEL cmd){MCDScopedInvalidate(t);((void(*)(id,SEL))MCDBaseTableIMP(cmd))(t,cmd);}
static void MCDScopedObject(UITableView *t,SEL cmd,id obj){MCDScopedInvalidate(t);((void(*)(id,SEL,id))MCDBaseTableIMP(cmd))(t,cmd,obj);}
static void MCDScopedAnimated(UITableView *t,SEL cmd,id paths,UITableViewRowAnimation anim){MCDScopedInvalidate(t);((void(*)(id,SEL,id,UITableViewRowAnimation))MCDBaseTableIMP(cmd))(t,cmd,paths,anim);}
static void MCDScopedMoveRow(UITableView *t,SEL cmd,NSIndexPath *a,NSIndexPath *b){MCDScopedInvalidate(t);((void(*)(id,SEL,id,id))MCDBaseTableIMP(cmd))(t,cmd,a,b);}
static void MCDScopedMoveSection(UITableView *t,SEL cmd,NSInteger a,NSInteger b){MCDScopedInvalidate(t);((void(*)(id,SEL,NSInteger,NSInteger))MCDBaseTableIMP(cmd))(t,cmd,a,b);}
static void MCDScopedBatch(UITableView *t,SEL cmd,void(^updates)(void),void(^completion)(BOOL)){MCDScopedInvalidate(t);((void(*)(id,SEL,id,id))MCDBaseTableIMP(cmd))(t,cmd,updates,completion);}
static BOOL MCDAddScopedMethod(Class cls,SEL selector,IMP imp){
    Method m=class_getInstanceMethod(UITableView.class,selector);
    return !m||class_addMethod(cls,selector,imp,method_getTypeEncoding(m));
}
static BOOL MCDInstallScopedObservation(UITableView *table) {
    if(!table || object_getClass(table)!=UITableView.class)return NO;
    if(!MCDScopedTableClass){
        Class cls=objc_allocateClassPair(UITableView.class,"MCDLab14ScopedMyTable",0);
        if(!cls)return NO;
        BOOL ok=YES;
        for(NSString *name in @[@"reloadData",@"beginUpdates",@"endUpdates"])ok &= MCDAddScopedMethod(cls,NSSelectorFromString(name),(IMP)MCDScopedNoArg);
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
static void MCDStopMyCollapse(void) {
    if(!MCDMyDelegate)return;
    MCDLab14MyDelegate *proxy=MCDMyDelegate; UITableView *table=proxy.table;
    proxy.invalid=YES;proxy.hiddenPaths=[NSSet set];
    id<UITableViewDelegate> original=proxy.original;
    if(table.delegate==proxy)table.delegate=original;
    if(table && object_getClass(table)==MCDScopedTableClass && proxy.originalTableClass)
        object_setClass(table,proxy.originalTableClass);
    MCDMyDelegate=nil;MCDQueueHeightRestore(table);
}
static NSDictionary<NSIndexPath *,NSNumber *> *MCDMyFullMapping(UIWindow *w,UITableView *table) {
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
// Coupon row can be positively identified independently of the 12-item list.
static NSDictionary<NSIndexPath *,NSNumber *> *MCDMyVisibleMapping(UIWindow *w,UITableView *table) {
    NSMutableDictionary *map=[MCDMyFullMapping(w,table) mutableCopy]?:[NSMutableDictionary dictionary];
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
    proxy.mapping=merged;return YES;
}
static void MCDUpdateMyCollapse(UIWindow *w,UIViewController *top,UITableView *table) {
    // Delegate callbacks never enter here. Only inspect row signatures or
    // mutate the scoped proxy when the foreground table is stable.
    if(!MCDCanRelayout(table)){MCDMyLayoutFinding=@"等待列表停止更新或滚动";return;}
    NSUInteger first=[MCDMyEnabled indexGreaterThanOrEqualToIndex:5];
    if(first==NSNotFound||first>17){MCDStopMyCollapse();MCDMyLayoutFinding=@"未选择需收起的列表项";return;}
    if(MCDMyDelegate&&(![MCDMyDelegate validFor:table]||MCDMyDelegate.tabs!=MCDTabs(top)))MCDStopMyCollapse();
    if(!MCDFlushHeightRestore(table)){MCDMyLayoutFinding=@"等待恢复原行高";return;}
    if(!MCDMyDelegate){
        if(!MCDCanRelayout(table)){MCDMyLayoutFinding=@"等待列表停止滚动";return;}
        NSDictionary *mapping=MCDMyVisibleMapping(w,table);id<UITableViewDelegate> original=table.delegate;
        BOOL requested=NO;
        for(NSNumber *kind in mapping.allValues)if([MCDMyEnabled containsIndex:kind.unsignedIntegerValue]){requested=YES;break;}
        if(!requested){MCDMyLayoutFinding=@"等待所选项目的原生行匹配";return;}
        if(!mapping||!original||!table.dataSource||object_getClass(table)!=UITableView.class){
            MCDMyLayoutFinding=@"等待识别顶部优惠行或完整12项原生列表";return;
        }
        MCDLab14MyDelegate *proxy=[MCDLab14MyDelegate new];
        proxy.original=original;proxy.source=table.dataSource;proxy.table=table;proxy.tabs=MCDTabs(top);
        proxy.mapping=mapping;proxy.signature=MCDTableSignature(table);proxy.hiddenPaths=[NSSet set];
        if(!proxy.signature)return;
        proxy.originalTableClass=object_getClass(table);
        if(!MCDInstallScopedObservation(table))return;
        MCDMyDelegate=proxy;table.delegate=proxy;
    }
    MCDLab14MyDelegate *proxy=MCDMyDelegate;
    NSDictionary *observed=MCDMyVisibleMapping(w,table);
    if(observed&&!MCDMyExtendMapping(proxy,observed)){MCDStopMyCollapse();MCDMyLayoutFinding=@"列表位置改变，已恢复高度";return;}
    for(UITableViewCell *cell in table.visibleCells){
        NSIndexPath *p=[table indexPathForCell:cell];NSNumber *expected=p?proxy.mapping[p]:nil;
        if(expected&&!MCDMyRawMatches(cell,expected.unsignedIntegerValue)){proxy.invalid=YES;break;}
    }
    if(proxy.invalid){MCDStopMyCollapse();MCDMyLayoutFinding=@"列表结构改变，已恢复高度";return;}
    NSMutableSet *target=[NSMutableSet set];
    [proxy.mapping enumerateKeysAndObjectsUsingBlock:^(NSIndexPath *path,NSNumber *kind,__unused BOOL *stop){
        if([MCDMyEnabled containsIndex:kind.unsignedIntegerValue])[target addObject:path];
    }];
    if(![target isEqualToSet:proxy.hiddenPaths]&&MCDCanRelayout(table)){
        for(UIView *v in MCDMyHidden.keyEnumerator.allObjects)if([[MCDMyHidden objectForKey:v] unsignedIntegerValue]>=5){
            MCDVisualRestore(v);[MCDMyHidden removeObjectForKey:v];
        }
        proxy.hiddenPaths=target;MCDRecalculateHeights(table);
    }
    MCDMyLayoutFinding=[NSString stringWithFormat:@"原生列表收起实验：%lu 项",(unsigned long)proxy.hiddenPaths.count];
}
