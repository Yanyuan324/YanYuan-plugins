# 麦当劳 UI 精简 · V57 实验

适用目标：麦当劳中国 iOS 7.0.480（202612152023），Bundle ID `com.mcdonalds.gma.cn`。

- 首页：独立隐藏快捷入口、营销区域、黄色点餐条；可选内置默认浅色首页皮肤。
- 我的页：独立隐藏入口、收起列表、徽章样式。
- 底栏：可选精简和独立系统液态玻璃栏；长按「我的」打开设置。
- 内置诊断：用于本机排查，按需导出；不上传到公开仓库。

V57 为实验版本，真机最终效果待验证。保留原生点餐、订单及支付交互。

## 构建

需要 macOS、Xcode 26 SDK。执行：

```sh
bash build-ios.sh com.mcdonalds.gma.cn 7.0.480 202612152023
```

GitHub Actions 使用标准 macOS 构建节点，输出 ad-hoc 签名的 arm64 dylib；不包含账号或用户签名证书。

[分类公告](../ANNOUNCEMENTS.md) · [更新日志](../CHANGELOG.md)
