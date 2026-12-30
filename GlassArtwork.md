# Dock 栏显示方式 · 参数页菜单版

番茄净化 → 液态玻璃 → 液态玻璃参数调节。预览下方只有一行「Dock 栏显示方式」和当前值。轻点整行打开系统菜单，纵向选择「图标」「文字」「图文」，当前项带勾。选中后预览立即变化，点「完成」才保存。直接返回不改已保存模式。主设置页没有三段式选择器。

旧开关配置和 v3 备份：开 → 图文，关 → 文字。v4 数值不变。这里只提供源码和独立测试，不包含截图中原版参数页或自动接入番茄小说的代码。

## 已有参数页的接入方法

同一源码目标中引入 `Original/FNDockModeMenu.h` 和它依赖的 `Original/ConfigRules.h`。在现有参数页的纵向 UIStackView 中，将下面的控件放在预览下方，不需要替换原来的滑块或整页。`currentMode` 是宿主读出的已保存模式；`stack` 是已有的参数容器。

```objc
__block FNGlassMode draftMode = currentMode;
[stack addArrangedSubview:FNMakeDockModeMenu(draftMode, ^(FNGlassMode mode) {
    draftMode = mode;
    // 在这里更新宿主预览；避免强引用持有此菜单的控制器。
})];
```

宿主还需在保存回调中读取同一个 `draftMode`，并更新自己的底栏。若使用复刻工程，示例已在 `Original/SettingsUI.h` 的 `fnParameters` 中实现。若使用原版自定义底栏，需要其实际的渲染与存储代码；仅替换动态库文件不会自动调用上述组件。请勿同时加载同名实现。

## 图标来源与底栏映射

用户提供的 `fanqiefn-tubiao.gz` 里没有独立 PNG 或 SVG。图标来自其 `Icons.m` 的 `defaultSymbol`，使用系统 SF Symbols。此版仅移植映射与选中填充策略，不合并附件的自动发现、运行时接入或图标编辑器。

| 底栏槽位 | 标签 | SF Symbol |
| --- | --- | --- |
| 0 | 书城 | `book` |
| 1 | 短剧 | `play.rectangle` |
| 2 | 福利 | `gift` |
| 3 | 书架 | `books.vertical` |
| 4 | 我的 | `person` |

标准 `UITabBarController` 通过 `FNBindBottomTabs` 显式绑定后，插件总开关与液态玻璃均开启时，已管理的槽位按所选模式显示。仅图标模式隐藏可见标题，但保留 VoiceOver 朗读名称；仅文字模式移除普通与选中图标。隐藏或恢复标签不会导致错位；槽位 `-1` 保持原样。找不到填充变体时使用加粗的普通图标；找不到指定系统符号时回退到圆形。

关闭玻璃、关闭总开关或解绑时恢复受管理的标题与图标，模式偏好仍保留；绑定不覆盖它能辨认的宿主后续修改。这里只接入标准底栏绑定和设置预览，未改动番茄小说 7.5.1 的私有底栏或 IPA。新导出备份为 JSON v4；v1–v3 仍可导入；未含模式或旧开关的备份合并保留现有模式，覆盖时恢复默认「图文」。

## 验收

- 工程静态检查：`python3 check.py`、`python3 audit.py --check`、`python3 tests/catalog.py`。
- 在 Xcode + 已启动的 iOS 模拟器上运行 `sh test-bindings-ios.sh`：检查三档预览和标准底栏、VoiceOver 名称、未管理槽位、总开关和解绑。macOS 上运行 `sh test-store.sh`：检查 v4 往返、旧版导入及拒绝无效模式。
- 在同一环境运行 `sh test-tabs-ios.sh`：开启玻璃后尝试三档；确认预览立即变化、直接返回不保存、按完成后底栏更新、重启后模式仍然保留。关闭玻璃后样例底栏恢复原先的纯文字，再开启则恢复上次模式。重复检查横屏、窄屏和深色模式。

当前工作环境只完成静态检查与归档核对；没有原生编译工具链，未运行模拟器或真机。交付仅含源码，无可安装插件。
