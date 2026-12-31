static NSString * const MCDPreferenceKey=@"com.yanyuan.mcd-ui.preferences.v1";
static BOOL MCDPreferencesLoaded=NO;
static void MCDSavePreferences(void){
    NSMutableArray *my=[NSMutableArray array];
    [MCDMyEnabled enumerateIndexesUsingBlock:^(NSUInteger idx,__unused BOOL *stop){if(mcd_my_hide_kind_allowed(idx))[my addObject:@(idx)];}];
    [NSUserDefaults.standardUserDefaults setObject:@{
      @"wideStyle":@(WideStyle),@"nativeBadgePreview":@(MCDNativeBadgePreviewEnabled),@"homeShortcuts":@(MCDShortcutsEnabled),@"homeMarketing":@(MCDMarketingEnabled),@"homeYellow":@(MCDYellowEnabled),@"homeScrollLock":@(MCDHomeScrollEnabled),@"menuBanner":@(MCDMenuBannerEnabled),
      @"adSplash":@(MCDAdEnabled(MCD_AD_SPLASH)),@"adPopup":@(MCDAdEnabled(MCD_AD_POPUP)),@"adHot":@(MCDAdEnabled(MCD_AD_HOT)),
      @"tabsHide":@(MCDTwoTabEnabled),@"standaloneGlass":@(MCDStandaloneEnabled),
      @"skin":@(MCDSkinEnabled),@"classicHeader":@(MCDClassicHeaderEnabled),@"homeEmblem":@(MCDHomeEmblemEnabled),@"skinPending":@(MCDSkinCapturePending),@"my":my
    } forKey:MCDPreferenceKey];
}
static BOOL MCDPreferenceFlag(NSDictionary *d,NSString *key){id v=d[key];return [v isKindOfClass:NSNumber.class]&&[v boolValue];}
static void MCDLoadPreferences(void){
    if(MCDPreferencesLoaded)return;MCDPreferencesLoaded=YES;
    id raw=[NSUserDefaults.standardUserDefaults objectForKey:MCDPreferenceKey];NSDictionary *d=[raw isKindOfClass:NSDictionary.class]?raw:@{};
    MCDAdLoad(d);
    id style=d[@"wideStyle"];WideStyle=1;MCDNativeBadgePreviewEnabled=MCDPreferenceFlag(d,@"nativeBadgePreview");
    if([style isKindOfClass:NSNumber.class]&&[@[@1,@2] containsObject:style])WideStyle=[style integerValue];
    MCDShortcutsEnabled=MCDPreferenceFlag(d,@"homeShortcuts");MCDMarketingEnabled=MCDPreferenceFlag(d,@"homeMarketing");MCDYellowEnabled=MCDPreferenceFlag(d,@"homeYellow");MCDHomeScrollEnabled=MCDPreferenceFlag(d,@"homeScrollLock");MCDMenuBannerEnabled=MCDPreferenceFlag(d,@"menuBanner");
    MCDTwoTabEnabled=MCDPreferenceFlag(d,@"tabsHide");MCDStandaloneEnabled=MCDPreferenceFlag(d,@"standaloneGlass");
    MCDSkinEnabled=MCDPreferenceFlag(d,@"skin");MCDClassicHeaderEnabled=MCDPreferenceFlag(d,@"classicHeader");MCDHomeEmblemEnabled=d[@"homeEmblem"]?MCDPreferenceFlag(d,@"homeEmblem"):MCDSkinEnabled;MCDSkinCapturePending=MCDPreferenceFlag(d,@"skinPending");
    if(MCDSkinCapturePending){MCDSkinCaptureReady=YES;MCDSkinFinding=@"等待默认319/168点背景结构";}
    else MCDLoadSkin();
    MCDMyEnabled=[NSMutableIndexSet indexSet];id list=d[@"my"];
    if([list isKindOfClass:NSArray.class])for(id x in list)if([x isKindOfClass:NSNumber.class]&&[x integerValue]>0&&mcd_my_hide_kind_allowed([x unsignedIntegerValue]))[MCDMyEnabled addIndex:[x unsignedIntegerValue]];
    if(d[@"tabsBalance"]||d[@"glass"]||([style isKindOfClass:NSNumber.class]&&[style isEqual:@0])||([list isKindOfClass:NSArray.class]&&[list containsObject:@0]))
        MCDSavePreferences(); // migrate obsolete experiments and retired badge-hide ID
}
static void MCDSuspendAll(void){
    MCDNativeBadgePreviewForget();
    MCDColdCoverDrop(2);MCDMineShieldReset();
    MCDRestoreMenuBanner();MCDRestoreHome();MCDRestoreMy();MCDRestoreTabs();MCDRestoreSkin();MCDRestoreStandalone();
    for(UIView *v in MCDHiddenRecords.keyEnumerator.allObjects)MCDVisualRestore(v);
}
static void MCDResetAll(void){
    WideStyle=1;MCDNativeBadgePreviewEnabled=NO;
    atomic_store(&MCDAdFlags,0);MCDMarketingEnabled=NO;MCDYellowEnabled=NO;MCDShortcutsEnabled=NO;MCDTwoTabEnabled=NO;MCDHomeScrollEnabled=NO;MCDMenuBannerEnabled=NO;
    MCDStandaloneEnabled=NO;MCDStandaloneFailed=NO;MCDStandalonePreflightFailures=0;MCDStandaloneFinding=@"未开启";MCDSkinEnabled=NO;MCDClassicHeaderEnabled=NO;MCDHomeEmblemEnabled=NO;MCDSkinCapturePending=NO;
    [MCDMyEnabled removeAllIndexes];MCDLogSetEnabled(NO);MCDSuspendAll();MCDSavePreferences();MCDLastFinding=@"已还原";MCDTabFinding=@"未开启";MCDHomeStatus=@"已全部还原";
}
@interface MCDLab14Settings : UITableViewController <UIDocumentPickerDelegate>
@property(nonatomic) BOOL importingSkin;
@property(nonatomic) BOOL advancedExpanded;
@property(nonatomic) BOOL servicesExpanded;
@end
@implementation MCDLab14Settings
- (void)viewDidLoad {
    [super viewDidLoad];self.title=@"麦当劳 UI 设置";
    self.navigationItem.rightBarButtonItem=[[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone target:self action:@selector(closeSettings)];
    self.tableView.rowHeight=52;
}
- (void)closeSettings{[self.navigationController dismissViewControllerAnimated:YES completion:^{MCDRefreshBinding();}];}
// Stable setting IDs keep every persisted switch independent of row order.
- (NSArray<NSNumber *> *)rowsInSection:(NSInteger)section{
    switch(section){
        case 0:return @[@8,@10,@11,@1,@2,@3,@12]; // homepage
        case 1:return @[@9,@4]; // navigation
        case 2:return @[@117,@200,@24,@101,@102,@103]; // My cards
        case 3:return self.servicesExpanded?@[@208,@104,@105,@106,@107,@108,@109,@110,@111,@112,@113,@114,@115,@116]:@[@208];
        case 4:return @[@20,@21,@22,@23]; // ads
        case 5:return self.advancedExpanded?@[@201,@202,@209,@210,@211,@212,@203,@204,@205,@206,@207]:@[@201];
        default:return @[];
    }
}
- (NSInteger)numberOfSectionsInTableView:(__unused UITableView *)tableView{return 6;}
- (NSInteger)tableView:(__unused UITableView *)tableView numberOfRowsInSection:(NSInteger)section{
    return (NSInteger)[self rowsInSection:section].count;
}
- (NSString *)tableView:(__unused UITableView *)tableView titleForHeaderInSection:(NSInteger)section{
    return @[@"首页",@"底部导航",@"我的 · 卡片",@"我的 · 服务入口",@"广告与弹窗",@"高级与维护"][section];
}
- (NSString *)tableView:(__unused UITableView *)tableView titleForFooterInSection:(NSInteger)section{
    switch(section){
        case 0:return [NSString stringWithFormat:@"默认离线点餐皮肤、经典黄顶栏与暗金图案可独立开关。图案仅在精简后留白处显示。滚动锁定会尝试回到首页顶部，然后禁止主列表滑动；需要浏览下方内容时请关闭。%@",MCDSkinCapturePending?MCDSkinFinding:@""];
        case 1:return @"可在原生底栏与液态玻璃底栏间切换；长按「我的」打开插件设置。";
        case 2:return [NSString stringWithFormat:@"我的徽章始终保留；隐藏奖品和钱包时，徽章自动铺满整行。开启轮播后，仅显示本次会话原生已拥有徽章；自然打开成功加载的 3D 详情才有动画，其余已采集图标静态显示。%@%@",MCDNativeBadgeFinding?:@"",MCDNativeBadgePreviewEnabled?MCDNativeBadgeTrace():@""];
        case 3:return @"开启开关隐藏对应入口，不会删除数据。";
        case 4:return @"开屏与首页弹窗过滤在新请求生效；热门活动可能包含优惠入口。";
        case 5:return @"麦当劳 UI 实验 71 · 3D 徽章与拖拽修复";
        default:return nil;
    }
}
- (void)chooseWideStyle:(UISegmentedControl *)control{
    NSInteger selection=control.selectedSegmentIndex;
    if(selection<0||selection>1)return;
    NSInteger mode=selection+1; // stable persisted styles 1 and 2
    if(mode==WideStyle)return;
    WideUndress();WideStyle=mode;MCDSavePreferences();
    WideStatus=@"关闭设置后应用徽章样式";
}
- (void)changed:(UISwitch *)control{
    NSInteger tag=control.tag;BOOL on=control.on;
    if(tag==100)return; // retired ID, including stale switch callbacks
    if(tag>=1&&tag<=3){MCDRestoreHomeScroll();MCDReleaseEarlyHome();}
    if(tag==1){MCDShortcutsEnabled=on;if(!on)MCDRestoreShortcuts();}
    else if(tag==2){MCDMarketingEnabled=on;if(!on&&MCDMarketingApplied){MCDVisualRestore(MCDMarketingContent);MCDMarketingApplied=NO;}}
    else if(tag==3){MCDYellowEnabled=on;if(!on&&MCDYellowApplied){MCDVisualRestore(MCDYellowContent);MCDYellowApplied=NO;}}
    else if(tag==4){if(MCDStandaloneEnabled){MCDRestoreStandalone();MCDStandaloneFailed=NO;MCDStandalonePreflightFailures=0;MCDStandaloneFinding=@"等待重新排列";}MCDTwoTabEnabled=on;if(!on){MCDRestoreTabs();MCDTabFinding=@"未开启";}[self.tableView reloadData];}
    else if(tag==9){MCDStandaloneEnabled=on;MCDStandaloneFailed=NO;MCDStandalonePreflightFailures=0;MCDStandaloneFinding=on?@"等待主页验证":@"未开启";if(!on)MCDRestoreStandalone();[self.tableView reloadData];}
    else if(tag==8){MCDSkinEnabled=on;if(!on){MCDSkinCapturePending=NO;MCDRestoreSkin();}}
    else if(tag==10){MCDClassicHeaderEnabled=on;MCDRestoreSkin();}
    else if(tag==11){MCDHomeEmblemEnabled=on;if(!on)MCDHomeEmblemRemove();}
    else if(tag==12){MCDHomeScrollEnabled=on;MCDHomeScrollTopAttempts=nil;if(!on)MCDRestoreHomeScroll();}
    else if(tag==23){MCDMenuBannerEnabled=on;if(!on)MCDRestoreMenuBanner();}
    else if(tag==24){MCDNativeBadgePreviewEnabled=on;MCDNativeBadgePreviewForget();MCDNativeBadgeResetTrace();WideNeedsPaint=YES;}
    else if(tag==209){MCDLogSetEnabled(on);}
    else if(tag>=20&&tag<=22){MCDAdSet((MCDAdKind)(1U<<(tag-20)),on);if(on)MCDAdInstall();}
    else if(tag>=101&&tag<=117){
        if(!MCDMyEnabled)MCDMyEnabled=[NSMutableIndexSet indexSet];NSUInteger kind=(NSUInteger)(tag-100);
        if(tag<=102){WideRestore();WideRetry=0;WideStatus=@"关闭设置后重新匹配";}
        if(on)[MCDMyEnabled addIndex:kind];
        else{[MCDMyEnabled removeIndex:kind];for(UIView *v in MCDMyHidden.keyEnumerator.allObjects)
            if([[MCDMyHidden objectForKey:v] unsignedIntegerValue]==kind){MCDVisualRestore(v);[MCDMyHidden removeObjectForKey:v];}}
    }
    if(tag>=1&&tag<=3&&!MCDShortcutsEnabled&&!MCDMarketingEnabled&&!MCDYellowEnabled)MCDRestoreHomeTableObservation();
    if(tag>=101&&tag<=117&&!MCDMyEnabled.count)MCDRestoreMineTableObservation();
    MCDObservationArm();
    MCDSavePreferences();
    if(tag>=104&&tag<=116){NSIndexPath *summary=[NSIndexPath indexPathForRow:0 inSection:3];UITableViewCell *cell=[self.tableView cellForRowAtIndexPath:summary];if(cell)cell.textLabel.text=[NSString stringWithFormat:@"收起服务入口（已隐藏%lu项）",(unsigned long)[MCDMyEnabled countOfIndexesInRange:NSMakeRange(4,13)]];}
}
- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)path{
    UITableViewCell *cell=[tableView dequeueReusableCellWithIdentifier:@"MCD23"];
    if(!cell)cell=[[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:@"MCD23"];
    cell.textLabel.textColor=UIColor.labelColor;cell.textLabel.font=[UIFont systemFontOfSize:16];cell.accessoryView=nil;
    cell.selectionStyle=UITableViewCellSelectionStyleNone;cell.accessoryType=UITableViewCellAccessoryNone;
    NSString *title=nil;BOOL on=NO;NSArray<NSNumber *> *rows=[self rowsInSection:path.section];
    NSInteger tag=[rows[path.row] integerValue];
    if(tag>=101&&tag<=117){
        NSUInteger kind=(NSUInteger)(tag-100);
        title=kind==17?@"隐藏顶部优惠活动":[@"隐藏" stringByAppendingString:MCDMyLabels()[kind]];
        on=[MCDMyEnabled containsIndex:kind];
    }else if(tag==200){
        UISegmentedControl *picker=[[UISegmentedControl alloc] initWithItems:@[@"极简白卡",@"收藏卡片"]];
        picker.selectedSegmentIndex=WideStyle==2?1:0;picker.accessibilityLabel=@"整行徽章样式";
        [picker addTarget:self action:@selector(chooseWideStyle:) forControlEvents:UIControlEventValueChanged];
        [picker sizeToFit];cell.accessoryView=picker;title=@"徽章样式";tag=0;
    }else if(tag==208){
        NSUInteger count=[MCDMyEnabled countOfIndexesInRange:NSMakeRange(4,13)];
        title=[NSString stringWithFormat:@"%@（已隐藏%lu项）",self.servicesExpanded?@"收起服务入口":@"管理服务入口",(unsigned long)count];
        cell.selectionStyle=UITableViewCellSelectionStyleDefault;
        cell.accessoryType=UITableViewCellAccessoryDisclosureIndicator;tag=0;
    }else if(tag>=201&&tag<=212&&tag!=209){
        NSDictionary *names=@{@202:@"查看运行状态",@203:@"开始手动诊断",@204:@"重新采集默认皮肤",
            @205:@"导出皮肤素材",@206:@"导入皮肤备份",@207:@"还原全部设置",
            @210:@"查看/导出详细诊断日志",@211:@"停止记录诊断日志",@212:@"清空诊断日志"};
        title=tag==201?(self.advancedExpanded?@"收起高级工具":@"展开高级工具"):names[@(tag)];
        cell.selectionStyle=UITableViewCellSelectionStyleDefault;
        cell.textLabel.textColor=tag==207?UIColor.systemRedColor:UIColor.systemBlueColor;
        cell.accessoryType=UITableViewCellAccessoryDisclosureIndicator;
        tag=0;
    }else{
        switch(tag){
            case 1:title=@"隐藏快捷入口";on=MCDShortcutsEnabled;break;
            case 2:title=@"隐藏营销及餐厅区域";on=MCDMarketingEnabled;break;
            case 3:title=@"隐藏黄色点餐条";on=MCDYellowEnabled;break;
            case 4:title=@"仅保留「首页」和「我的」";on=MCDTwoTabEnabled;break;
            case 8:title=@"使用默认离线皮肤";on=MCDSkinEnabled;break;
            case 10:title=@"经典黄色顶栏";on=MCDClassicHeaderEnabled;break;
            case 11:title=@"暗金流光图案";on=MCDHomeEmblemEnabled;break;
            case 12:title=@"首页禁止纵向滚动";on=MCDHomeScrollEnabled;break;
            case 9:title=@"液态玻璃底栏";on=MCDStandaloneEnabled;break;
            case 20:title=@"去除开屏广告";on=MCDAdEnabled(MCD_AD_SPLASH);break;
            case 21:title=@"去除首页弹窗";on=MCDAdEnabled(MCD_AD_POPUP);break;
            case 22:title=@"屏蔽热门活动";on=MCDAdEnabled(MCD_AD_HOT);break;
            case 23:title=@"隐藏菜单顶部营销横幅";on=MCDMenuBannerEnabled;break;
            case 24:title=@"本机已拥有徽章 3D 轮播";on=MCDNativeBadgePreviewEnabled;break;
            case 209:title=@"详细诊断日志（下次冷启动记录）";on=MCDLogEnabled;break;
            default:tag=0;break;
        }
    }
    cell.textLabel.text=title;
    if(tag){UISwitch *sw=[UISwitch new];sw.tag=tag;sw.on=on;sw.accessibilityLabel=title;[sw addTarget:self action:@selector(changed:) forControlEvents:UIControlEventValueChanged];cell.accessoryView=sw;}
    return cell;
}
- (void)skinNotice:(NSString *)message{
    UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"默认首页皮肤" message:message preferredStyle:UIAlertControllerStyleAlert];
    [alert addAction:[UIAlertAction actionWithTitle:@"确定" style:UIAlertActionStyleDefault handler:nil]];
    [self presentViewController:alert animated:YES completion:nil];
}
- (void)exportDiagnosticLog{
    NSURL *url=MCDLogExportURL();
    if(!url){[self skinNotice:@"日志导出失败。"];return;}
    UIActivityViewController *share=[[UIActivityViewController alloc]
        initWithActivityItems:@[url] applicationActivities:nil];
    UIViewController *top=self.navigationController.topViewController?:self;
    share.popoverPresentationController.sourceView=top.view;
    [top presentViewController:share animated:YES completion:nil];
}
- (void)documentPicker:(__unused UIDocumentPickerViewController *)controller didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls{
    if(!self.importingSkin)return;
    self.importingSkin=NO;
    BOOL ok=urls.count==1&&MCDSkinImportURL(urls.firstObject);
    [self.tableView reloadData];
    dispatch_async(dispatch_get_main_queue(), ^{
        [self skinNotice:ok?@"已恢复皮肤，关闭设置后生效。":@"无法读取有效的皮肤备份，原有皮肤未更改。"];
    });
}
- (void)documentPickerWasCancelled:(__unused UIDocumentPickerViewController *)controller{self.importingSkin=NO;}
- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)path{
    [tableView deselectRowAtIndexPath:path animated:YES];
    NSArray<NSNumber *> *rows=[self rowsInSection:path.section];
    if(path.row<0||(NSUInteger)path.row>=rows.count)return;
    NSInteger action=[rows[path.row] integerValue];
    if(action==208){
        self.servicesExpanded=!self.servicesExpanded;
        [tableView reloadSections:[NSIndexSet indexSetWithIndex:3] withRowAnimation:UITableViewRowAnimationAutomatic];
    }else if(action==201){
        self.advancedExpanded=!self.advancedExpanded;
        [tableView reloadSections:[NSIndexSet indexSetWithIndex:5] withRowAnimation:UITableViewRowAnimationAutomatic];
    }else if(action==202){
        NSString *status=[NSString stringWithFormat:@"%@\n%@\n%@\n%@\n%@\n%@\n%@\n%@\n%@\n刷新 %lu / 合并 %lu / 重载 %lu",
            MCDHomeStatus,MCDModuleContextFinding,MCDSkinFinding,MCDTabFinding,MCDStandaloneFinding,
            WideStatus,MCDMyLayoutFinding,MCDMyPairFinding,MCDAdFinding(),(unsigned long)MCDDirtyEvents,(unsigned long)MCDDirtyPasses,(unsigned long)MCDReloadEvents];
        status=[status stringByAppendingFormat:@"\n%@\n%@\n%@\n%@",MCDMenuBannerFinding,MCDMenuDeliveryFinding,MCDColdStatus(),MCDDiagStatus()];
        UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"运行状态" message:status preferredStyle:UIAlertControllerStyleAlert];
        [alert addAction:[UIAlertAction actionWithTitle:@"确定" style:UIAlertActionStyleDefault handler:nil]];
        [self presentViewController:alert animated:YES completion:nil];
    }else if(action==210){
        UIViewController *viewer=[UIViewController new];
        viewer.title=@"详细诊断日志";
        UITextView *text=[[UITextView alloc] initWithFrame:viewer.view.bounds];
        text.autoresizingMask=UIViewAutoresizingFlexibleWidth|UIViewAutoresizingFlexibleHeight;
        text.editable=NO;text.font=[UIFont monospacedSystemFontOfSize:11 weight:UIFontWeightRegular];
        text.text=MCDLogSnapshotText();
        [viewer.view addSubview:text];
        viewer.navigationItem.rightBarButtonItem=[[UIBarButtonItem alloc]
            initWithBarButtonSystemItem:UIBarButtonSystemItemAction target:self
            action:@selector(exportDiagnosticLog)];
        [self.navigationController pushViewController:viewer animated:YES];
    }else if(action==211){MCDLogStop();[self skinNotice:@"已停止记录，日志保留可导出。"];}
    else if(action==212){MCDLogClear();[self skinNotice:@"诊断日志已清空。"];}
    else if(action==203){MCDSuspendAll();[self.navigationController dismissViewControllerAnimated:YES completion:^{MCDArm();}];}
    else if(action==204){MCDSkinCapturePending=YES;MCDSkinCaptureReady=NO;MCDSkinFinding=@"已预约，断网后重开应用采集";MCDSavePreferences();[self.navigationController dismissViewControllerAnimated:YES completion:nil];}
    else if(action==207){
        UIAlertController *alert=[UIAlertController alertControllerWithTitle:@"还原全部设置？" message:@"关闭所有修改功能，已保存的皮肤素材不会删除。" preferredStyle:UIAlertControllerStyleAlert];
        [alert addAction:[UIAlertAction actionWithTitle:@"取消" style:UIAlertActionStyleCancel handler:nil]];
        [alert addAction:[UIAlertAction actionWithTitle:@"还原" style:UIAlertActionStyleDestructive handler:^(__unused UIAlertAction *item){MCDResetAll();[self.tableView reloadData];}]];
        [self presentViewController:alert animated:YES completion:nil];
    }else if(action==205){
        NSURL *url=MCDSkinExportURL();if(!url){[self skinNotice:@"还没有采集到有效的默认皮肤。"];return;}
        self.importingSkin=NO;
        UIDocumentPickerViewController *picker=[[UIDocumentPickerViewController alloc] initForExportingURLs:@[url] asCopy:YES];
        picker.delegate=self;[self presentViewController:picker animated:YES completion:nil];
    }else if(action==206){
        self.importingSkin=YES;
        UIDocumentPickerViewController *picker=[[UIDocumentPickerViewController alloc] initForOpeningContentTypes:@[UTTypePropertyList] asCopy:YES];
        picker.delegate=self;picker.allowsMultipleSelection=NO;
        [self presentViewController:picker animated:YES completion:nil];
    }
}

@end
