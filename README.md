# D1 · iPhone 动态库真机测试源码

这是标准 UIKit 宿主的调试版，不是原版 3.5.3 完整替换版。请在自有或获授权的测试 App 中使用，不要与原版同名类混载。可直接用 GitHub Actions 编译，不要求你有 Mac 或模拟器。不要上传第三方 IPA、证书或签名私钥。

## 云编译

解压后，将内容放到仓库根目录（不要套额外目录），确认 `.github/workflows/iphone.yml` 存在。建议用空的私有仓库；若手机文件管理器隐藏了 `.github`，可用根目录 `iphone-workflow.txt` 的内容在 GitHub 网页创建 `.github/workflows/iphone.yml`。Actions → D1 iPhone dylib → Run workflow。也会在推送到 main 或 master 时运行。

先做源码检查，然后使用 Xcode 的 iphoneos SDK 编译 arm64 和 arm64e 并核对导出接口，另用同一套源码编译模拟器库。云端测试 App 链接模拟器库，不自己创建设置入口，检查自动按钮、菜单、三种模式、恢复。测试执行的是 UIKit 控件动作，不是物理触屏。任一步失败都不发布产物。成功后在 Artifacts 下载 `fanqiefn-D1-iphone-运行编号`，其中有 `fanqiefn.dylib` 和 `build.txt`，后者包含提交号、UUID、摘要和云测试结果。库未使用你的发行证书签名；需由合法宿主工程嵌入并随 App 一起签名。模拟器结果不代表你的 App 已加载真机库。

## 真机核对

1. 进入测试 App 主界面，关闭弹窗，等待约 2 秒。D1 入口是屏幕右侧中部偏下橙色「番茄净化」按钮，不是 App 原设置列表项。仅在测试构建启用，无法替代原版所有功能。
2. 打开按钮，查看标题上方提示。若显示「D1 · 底栏未连接，仅预览」，说明入口已运行但未匹配底栏。自动模式只适配可见的 UIKit 标准标签控制器、五个不同的标题书城/短剧/福利/书架/我的，按标题映射，不按下标猜测。嵌套自定义底栏、无标题、改名或缺少标签时不自动适配。切回首页再开入口可重试。没有按钮不能单凭截图判定库没加载。
3. 开启总开关及液态玻璃，进入「液态玻璃参数调节」，点预览下方「Dock 栏显示方式」，选择图标、文字或图文。点完成保存，再点设置页完成关闭。直接返回不提交。在已连接时检查五个标签的普通与选中状态，关闭玻璃看是否恢复原样。重启再确认。此版仅验证入口、图文和预览，不提供原版完整的玻璃材质、折射及其他净化功能。
4. 反馈请提供构建编号、iOS 版本、入口是否出现、D1 提示原文和底栏截图。云编译失败只需提供首条报错与所在步骤，不要发送签名材料。

## 以下为上一阶段的独立样例说明（不必在本地运行）

这是独立 UIKit 样例，不是替换版插件。**请勿用此工程覆盖已安装的插件。** 只验证可编辑宿主显式创建入口之后的流程，不会向番茄小说添加入口。需在 Mac 上使用 Xcode 和已启动的 iPhone 模拟器（iOS 15+）。

1. 在解压后的工程目录运行 `sh test-entry-ios.sh`。它只安装 `local.fanqiefn.entrylab`。点页面中央「设置」→「番茄净化」→ 开启液态玻璃 →「液态玻璃参数调节」。
2. 点击预览下方的「Dock 栏显示方式」。先选图标再直接返回；重进应保留原值。再选图标并点完成，返回设置查看计数；关闭设置目视检查底栏。保持五个标签都未隐藏，依次核对图标/文字计数：图标 5/0、文字 0/5、图文 5/5。计数读取 UITabBarItem 属性，不替代目视检查。
3. 保存图标模式后重新启动样例，应为 5/0。关闭液态玻璃后应恢复初始 0/5，再开启应为 5/0。此样例专测入口与图文，未还原原版折射效果。
4. 运行 `sh test-entry-ios.sh -SettingsOnly` 模拟未连接底栏。应显示「仅设置可用 · 底栏未连接」，仍可进入菜单。再次运行不带参数的命令恢复正常模式。
5. `sh test-bindings-ios.sh` 运行原生断言，包括重复安装、无效映射、移除、按钮动作、草稿放弃、保存和重新打开。动作回放不等于实机点击。当前交付环境没有 Xcode，尚未执行上述原生步骤。

正式宿主在主线程创建纵向 UIStackView 并设置完标签页后，调用 `FNConnectSettings(list, presenter, tabs, slots)`。传入稳定的呈现控制器与实际槽位映射，不能按可见位置猜测。仅移除设置行用 `FNRemoveSettingsRow(list)`；重建底栏前另调 `FNUnbindBottomTabs(tabs)`。连接失败不会自动撤销此前有效的底栏绑定。

## Dock 栏显示方式 · 参数页菜单版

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

## 早期基线

从 GlassIcons/Original 按 recovered/OriginalBaseline.md 独立复制。单一 fanqiefn 目标只编译清单中的 17 个类，滤镜沿用原版 Bundle ID。未包含原二进制、额外首页宿主、图标模块或发行资源。请勿与原版同名类混载。

镜片手势使用 UIView 遮罩，快照保存在手势处理器上，另一个仅转发帧回调的处理器实例弱引用手势所有者。此项为重建逻辑，待核实释放、取消及切后台行为。桥接文件删除了未来功能注释。其余实现按源文件复制。

- `python3 check.py`：检查目标、源码清单、实现类名、引号引用的本地依赖和已知图标标识。
- `sh test.sh`：编译并执行七组 C 规则断言，需要可执行的临时目录。
- `sh check-ios.sh`：在完整 Xcode 环境对两个架构分别编译和临时链接；Theos 工程另用 `make clean all` 验证。

此工程仅为源码基线。类名齐全不等于接口或行为一致。原设置入口、宿主接线、资源、配置往返及真机交互均需逐项对照。

## 方法级复核

`python3 audit.py` 根据 arm64-353.json 及当前源码更新 Methods.md。`python3 audit.py --check` 比对已记录的报告，已纳入两条检查脚本。它检查清单是否变化，不验证方法体。

已将 FNBookExportOperation.cancelled 对齐为原子属性及默认 getter。书籍导出任务的释放、数量校验、分享与启动流程仍待还原。

## 设置与配置 · settings6

详见 [Settings.md](Settings.md)。复刻版使用独立存储及 JSON v3，兼容复刻版 v1/v2 导入；原版 FQCF 仅识别。见 [截图状态表](Screenshot.md)。`sh test-store.sh` 用 macOS Foundation 执行文件内容与偏好读写测试；`sh test.sh` 包含配置更新规则编译期断言。`sh check-ios.sh` 检查 iOS 两个架构。


## settings6 续作

保留 settings5 后的顶部导航、隐藏项、启动页与五页独立验收改动，补齐接入契约、纯规则断言及模拟器绑定回归。`FNReadSettings()` 现在按总开关返回生效值，同时保留强度。

- `TEST_RUNNER=/lib/ld-musl-aarch64.so.1 sh test.sh`：Alpine/iSH 本机完整回归；其他环境用 `sh test.sh`。
- `sh test-bindings-ios.sh`：Xcode + 已启动模拟器的生产绑定回归，待在 macOS 执行。
- `sh test-tabs-ios.sh`：五页样例界面，手动步骤见 Settings.md。

这是源码续作包；本轮未生成 iOS dylib/deb，私有宿主接线和原版行为对照仍待验收。
