static NSString * const MCDPreferenceKey=@"com.yanyuan.mcd-ui.preferences.v1";
static BOOL MCDPreferencesLoaded=NO;
static BOOL MCDBadgeEligible(void){
    return [MCDMyEnabled containsIndex:1]&&[MCDMyEnabled containsIndex:2]&&![MCDMyEnabled containsIndex:0];
}
static void MCDSavePreferences(void){
    NSMutableArray *my=[NSMutableArray array];
    [MCDMyEnabled enumerateIndexesUsingBlock:^(NSUInteger idx,__unused BOOL *stop){if(idx<=17)[my addObject:@(idx)];}];
    [NSUserDefaults.standardUserDefaults setObject:@{
      @"homeShortcuts":@(MCDShortcutsEnabled),@"homeMarketing":@(MCDMarketingEnabled),@"homeYellow":@(MCDYellowEnabled),
      @"adSplash":@(MCDAdEnabled(MCD_AD_SPLASH)),@"adPopup":@(MCDAdEnabled(MCD_AD_POPUP)),@"adHot":@(MCDAdEnabled(MCD_AD_HOT)),
      @"tabsHide":@(MCDTwoTabEnabled),@"standaloneGlass":@(MCDStandaloneEnabled),
      @"badgeShowcase":@(MCDBadgeShowcaseEnabled),@"skin":@(MCDSkinEnabled),@"skinPending":@(MCDSkinCapturePending),@"my":my
    } forKey:MCDPreferenceKey];
}
static BOOL MCDPreferenceFlag(NSDictionary *d,NSString *key){id v=d[key];return [v isKindOfClass:NSNumber.class]&&[v boolValue];}
static void MCDLoadPreferences(void){
    if(MCDPreferencesLoaded)return;MCDPreferencesLoaded=YES;
    id raw=[NSUserDefaults.standardUserDefaults objectForKey:MCDPreferenceKey];NSDictionary *d=[raw isKindOfClass:NSDictionary.class]?raw:@{};
    MCDAdLoad(d);
    MCDShortcutsEnabled=MCDPreferenceFlag(d,@"homeShortcuts");MCDMarketingEnabled=MCDPreferenceFlag(d,@"homeMarketing");MCDYellowEnabled=MCDPreferenceFlag(d,@"homeYellow");
    MCDTwoTabEnabled=MCDPreferenceFlag(d,@"tabsHide");MCDStandaloneEnabled=MCDPreferenceFlag(d,@"standaloneGlass");
    MCDBadgeShowcaseEnabled=MCDPreferenceFlag(d,@"badgeShowcase");MCDSkinEnabled=MCDPreferenceFlag(d,@"skin");MCDSkinCapturePending=MCDPreferenceFlag(d,@"skinPending");
    if(MCDSkinCapturePending){MCDSkinCaptureReady=YES;MCDSkinFinding=@"等待默认319/168点背景结构";}
    else MCDLoadSkin();
    MCDMyEnabled=[NSMutableIndexSet indexSet];id list=d[@"my"];
    if([list isKindOfClass:NSArray.class])for(id x in list)if([x isKindOfClass:NSNumber.class]&&[x integerValue]>=0&&[x unsignedIntegerValue]<=17)[MCDMyEnabled addIndex:[x unsignedIntegerValue]];
    if(!MCDBadgeEligible())MCDBadgeShowcaseEnabled=NO;
    MCDBadgeNetSetEnabled(MCDBadgeShowcaseEnabled);
    if(MCDBadgeShowcaseEnabled){MCDLoadBadgeCache();MCDBadgeInstallAutoHarvest();MCDAdInstall();}
    if(d[@"tabsBalance"]||d[@"glass"])MCDSavePreferences(); // migrate obsolete experiments
}
static void MCDSuspendAll(void){
    MCDRestoreHome();MCDRestoreMy();MCDRestoreTabs();MCDRestoreSkin();MCDRestoreStandalone();
    for(UIView *v in MCDHiddenRecords.keyEnumerator.allObjects)MCDVisualRestore(v);
}
static void MCDResetAll(void){
    atomic_store(&MCDAdFlags,0);MCDMarketingEnabled=NO;MCDYellowEnabled=NO;MCDShortcutsEnabled=NO;MCDTwoTabEnabled=NO;
    MCDStandaloneEnabled=NO;MCDStandaloneFailed=NO;MCDStandalonePreflightFailures=0;MCDStandaloneFinding=@"未开启";MCDBadgeShowcaseEnabled=NO;MCDBadgeNetDeactivate();MCDSkinEnabled=NO;MCDSkinCapturePending=NO;
    [MCDMyEnabled removeAllIndexes];MCDSuspendAll();MCDSavePreferences();MCDLastFinding=@"已还原";MCDTabFinding=@"未开启";MCDHomeStatus=@"已全部还原";
}
@interface MCDLab14Settings : UITableViewController
@end
@implementation MCDLab14Settings
- (void)viewDidLoad {
    [super viewDidLoad];self.title=@"麦当劳 UI 实验 26：原生刷新防闪回";
    self.navigationItem.rightBarButtonItem=[[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone target:self action:@selector(closeSettings)];
    self.tableView.rowHeight=52;
}
- (void)closeSettings{[self.navigationController dismissViewControllerAnimated:YES completion:^{MCDRefreshBinding();}];}
- (NSInteger)numberOfSectionsInTableView:(__unused UITableView *)tableView{return 5;}
- (NSInteger)tableView:(__unused UITableView *)tableView numberOfRowsInSection:(NSInteger)section{
    if(section==0)return 4;if(section==1)return 2;if(section==2)return 2+(NSInteger)MCDMyLabels().count;if(section==3)return 3;return 4;
}
- (NSString *)tableView:(__unused UITableView *)tableView titleForHeaderInSection:(NSInteger)section{
    return @[@"首页隐藏与皮肤",@"底栏设置",@"我的页独立隐藏",@"内置去广告",@"诊断与还原"][section];
}
- (NSString *)tableView:(__unused UITableView *)tableView titleForFooterInSection:(NSInteger)section{
    if(section==0)return [NSString stringWithFormat:@"仅隐藏视图，暂保留原高度。关闭设置后生效；上次首页状态：%@。%@。%@",MCDHomeStatus,MCDModuleContextFinding,MCDSkinFinding];
    if(section==1)return [NSString stringWithFormat:@"精简开关选择两项或完整底栏。独立玻璃栏不可用时安全回退原栏。%@。独立底栏：%@；已使用独立矢量图标，支持横向拖动选项。",MCDTabFinding,MCDStandaloneFinding];
    if(section==2)return [NSString stringWithFormat:@"展柜需保留我的徽章并隐藏奖品、钱包。开启后自动缓存真实徽章列表与个人徽章袋确认的图标，无需逐个浏览；若 App 尚未发出原生签名请求，仍需加载一次徽章页。左右滑动，点击为本地预览。顶部优惠行独立收起；列表位置逐项校验。%@；%@；%@。刷新事件 %lu / 合并处理 %lu / 原生重载 %lu",MCDMyLayoutFinding,MCDBadgeFinding,MCDMyPairFinding,(unsigned long)MCDDirtyEvents,(unsigned long)MCDDirtyPasses,(unsigned long)MCDReloadEvents];
    if(section==3)return [NSString stringWithFormat:@"迁移自原 Loon 插件；新请求应用；首次启用或重新开启建议重启 App，热门活动可能减少优惠入口。%@",MCDAdFinding()];
    return @"所有开关保存在本机。诊断暂时还原显示，不清空配置。保存默认皮肤需自己断网并打开默认首页，并识别真实离线首页背景结构；不屏蔽网络。";
}
- (void)changed:(UISwitch *)control{
    NSInteger tag=control.tag;BOOL on=control.on;
    if(tag==1){MCDShortcutsEnabled=on;if(!on)MCDRestoreShortcuts();}
    else if(tag==2){MCDMarketingEnabled=on;if(!on&&MCDMarketingApplied){MCDVisualRestore(MCDMarketingContent);MCDMarketingApplied=NO;}}
    else if(tag==3){MCDYellowEnabled=on;if(!on&&MCDYellowApplied){MCDVisualRestore(MCDYellowContent);MCDYellowApplied=NO;}}
    else if(tag==4){if(MCDStandaloneEnabled){MCDRestoreStandalone();MCDStandaloneFailed=NO;MCDStandalonePreflightFailures=0;MCDStandaloneFinding=@"等待重新排列";}MCDTwoTabEnabled=on;if(!on){MCDRestoreTabs();MCDTabFinding=@"未开启";}[self.tableView reloadData];}
    else if(tag==6){MCDBadgeShowcaseEnabled=on&&MCDBadgeEligible();MCDBadgeNetSetEnabled(MCDBadgeShowcaseEnabled);
        if(!MCDBadgeShowcaseEnabled){MCDBadgeNetDeactivate();MCDRestoreBadgePreview();}
        else{MCDLoadBadgeCache();MCDBadgeInstallAutoHarvest();MCDAdInstall();}control.on=MCDBadgeShowcaseEnabled;}
    else if(tag==9){MCDStandaloneEnabled=on;MCDStandaloneFailed=NO;MCDStandalonePreflightFailures=0;MCDStandaloneFinding=on?@"等待主页验证":@"未开启";if(!on)MCDRestoreStandalone();[self.tableView reloadData];}
    else if(tag==8){MCDSkinEnabled=on;if(!on){MCDSkinCapturePending=NO;MCDRestoreSkin();}}
    else if(tag>=20&&tag<=22){MCDAdSet((MCDAdKind)(1U<<(tag-20)),on);if(on)MCDAdInstall();}
    else if(tag>=100&&tag<=117){
        if(!MCDMyEnabled)MCDMyEnabled=[NSMutableIndexSet indexSet];NSUInteger kind=(NSUInteger)(tag-100);
        if(on)[MCDMyEnabled addIndex:kind];
        else{[MCDMyEnabled removeIndex:kind];for(UIView *v in MCDMyHidden.keyEnumerator.allObjects)
            if([[MCDMyHidden objectForKey:v] unsignedIntegerValue]==kind){MCDVisualRestore(v);[MCDMyHidden removeObjectForKey:v];}}
    }
    if(tag>=1&&tag<=3&&!MCDShortcutsEnabled&&!MCDMarketingEnabled&&!MCDYellowEnabled)MCDRestoreHomeTableObservation();
    if(tag>=100&&tag<=102){
        if(!MCDBadgeEligible()){MCDBadgeShowcaseEnabled=NO;MCDBadgeNetDeactivate();MCDRestoreBadgePreview();}
        [self.tableView reloadData];
    }
    MCDSavePreferences();
}
- (UITableViewCell *)tableView:(UITableView *)tableView cellForRowAtIndexPath:(NSIndexPath *)path{
    UITableViewCell *cell=[tableView dequeueReusableCellWithIdentifier:@"MCD23"];
    if(!cell)cell=[[UITableViewCell alloc] initWithStyle:UITableViewCellStyleDefault reuseIdentifier:@"MCD23"];
    cell.textLabel.textColor=UIColor.labelColor;cell.textLabel.font=[UIFont systemFontOfSize:16];cell.accessoryView=nil;
    cell.selectionStyle=UITableViewCellSelectionStyleNone;cell.accessoryType=UITableViewCellAccessoryNone;
    NSString *title=nil;BOOL on=NO;NSInteger tag=0;
    if(path.section==0){
        title=@[@"甜品站等五项快捷入口",@"整块营销／餐厅区域",@"底部黄色点餐条",@"使用已保存默认首页皮肤"][path.row];
        tag=path.row==3?8:path.row+1;on=path.row==0?MCDShortcutsEnabled:path.row==1?MCDMarketingEnabled:path.row==2?MCDYellowEnabled:MCDSkinEnabled;
    }else if(path.section==1){
        title=@[@"底栏仅保留首页和我的",@"独立液态玻璃底栏"][path.row];
        tag=path.row==0?4:9;on=path.row==0?MCDTwoTabEnabled:MCDStandaloneEnabled;
    }else if(path.section==2){
        if(path.row==0){title=@"顶部优惠活动";on=[MCDMyEnabled containsIndex:17];tag=117;}
        else if(path.row==1){title=@"已点亮徽章展柜";on=MCDBadgeShowcaseEnabled;tag=6;}
        else {NSUInteger i=(NSUInteger)path.row-2;title=MCDMyLabels()[i];on=[MCDMyEnabled containsIndex:i];tag=100+(NSInteger)i;}
    }else if(path.section==3){
        title=@[@"去除开屏广告",@"去除首页弹窗",@"屏蔽热门活动"][path.row];tag=20+path.row;on=MCDAdEnabled((MCDAdKind)(1U<<path.row));
    }else{
        title=@[@"开始手动诊断",@"下次离线首页保存默认皮肤",@"全部还原",@"徽章原生跳转专项诊断"][path.row];
        cell.selectionStyle=UITableViewCellSelectionStyleDefault;cell.textLabel.textColor=path.row==2?UIColor.systemRedColor:UIColor.systemBlueColor;
        cell.accessoryType=UITableViewCellAccessoryDisclosureIndicator;
    }
    cell.textLabel.text=title;
    if(tag){UISwitch *sw=[UISwitch new];sw.tag=tag;sw.on=on;sw.enabled=(tag!=6||MCDBadgeEligible());sw.accessibilityLabel=title;[sw addTarget:self action:@selector(changed:) forControlEvents:UIControlEventValueChanged];cell.accessoryView=sw;}
    return cell;
}
- (void)tableView:(UITableView *)tableView didSelectRowAtIndexPath:(NSIndexPath *)path{
    [tableView deselectRowAtIndexPath:path animated:YES];if(path.section!=4)return;
    if(path.row==0){MCDSuspendAll();[self.navigationController dismissViewControllerAnimated:YES completion:^{MCDArm();}];}
    else if(path.row==1){MCDSkinCapturePending=YES;MCDSkinCaptureReady=NO;MCDSkinFinding=@"已预约，断网后重开应用采集";MCDSavePreferences();[self.navigationController dismissViewControllerAnimated:YES completion:nil];}
    else if(path.row==2){MCDResetAll();[self.tableView reloadData];}
    else{MCDSuspendAll();[self.navigationController dismissViewControllerAnimated:YES completion:^{MCDArm();MCDBadgeRouteProbeEnabled=YES;MCDBadgeRouteObservationStart();MCDSetStatus(@"先采徽章列表，再点一枚徽章采详情");}];}
}
@end
