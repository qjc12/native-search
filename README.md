# NativeSearch

轻量、原生的 Windows 11 全局搜索工具。以 Win32 C 实现，不常驻 .NET、Electron 或 Python；本地文件检索复用 Everything 的索引。

## 功能
- Ctrl+Alt+Space：读取剪贴板并打开搜索；Ctrl+Alt+Shift+Space：空白搜索。
- `--primary` 模式使用 Alt+Space 和 Alt+Shift+Space。请先退出冲突的启动器。
- 本机应用真实图标、系统设置、Everything 文件/文件夹搜索；精确的本地应用和设置优先。
- Google、Bing、小红书搜索，HTTP(S) 链接打开。结果按输入类型和本机匹配程度自动排序，精确应用/设置/链接优先；句子优先翻译；只保存六类操作使用次数（不保存查询文本、文件路径或应用名称），同类结果逐步根据使用偏好排序。
- 谷歌翻译：一级搜索始终提供入口（空白搜索也有），**只在点击或选中回车之后**发送待译文本，不在搜索时自动联网。不需要 API Key，不打开浏览器；使用与 Madify 相同的 Google 网页端接口，第三方接口稳定性不保证。
- 本地翻译：命中的中英文词条即时使用原生文件映射二分查找（无需启动 Python）；未命中或长句停顿 600ms 后按需运行本地引擎，在一级搜索实时显示离线释义/译文（空白、链接、文件路径等不显示本地翻译入口）；精确本机匹配、路径、链接不自动查词。点击展开完整内容。离线模型子进程按需启动、结束退出；修改查询取消旧任务。
- 两种翻译共用原生分区：上方可编辑原文、下方可选择译文，默认置顶，可取消置顶，标题处拖动移动；Ctrl+V 或粘贴按钮替换内容并继续翻译，Alt+Space 在翻译页也可重新粘贴；输入后 Enter/翻译按钮提交（本地页输入后自动翻译）。Esc 回到原搜索；一级有输入时 Esc 清空，空白时再按 Esc 关闭窗口；点击窗口外也退出。复制按钮复制译文。
- 本地搜索：独立可置顶结果页，输入/粘贴连续查找文件和文件夹，打开文件后可继续查；图钉图标切换置顶，Esc 回原搜索，一级有内容时 Esc 清空，空白时 Esc 关闭；点击窗口外退出。
- 翻译缓存仅 RAM 内保留最近 12 条、本地和谷歌分开；谷歌缓存有效 15 分钟，退出程序销毁，不持久化。词库生成一次紧凑的只读索引，执行 Setup-Translation.ps1 后自动生成。
- 不保存搜索历史，不上传普通搜索内容，不重建文件索引。谷歌翻译仅发送用户明确选择的文本，私密资料请用本地翻译。Everything 未安装时其余功能仍可使用。

- 窗口默认显示在鼠标所在屏幕的工作区正中央；一级按结果自动增高（默认最多10行，可滚动），文件页默认530 DIP，翻译页430 DIP，已保存的自定义尺寸优先。拖动边缘或右下角调整大小，拖动一级放大镜附近或二级标题移动位置，当前打开期间保持手动位置，下次打开恢复居中；各页面分别记住大小，一级记住高度上限并随结果自动收缩。

- 单词发音和收藏：英文单词的离线查词卡及翻译页面提供发音、收藏按钮。使用 Windows 本地英语 SAPI 语音；收藏统一加入欧路默认生词本，首次在托盘菜单完成欧路授权。授权通过 Windows DPAPI 加密保存在本机，Madify 定制版可共用，组件仅按需启动；仅收藏明确选择的英文单词。

## 安装 (Windows x64)
从 Releases 下载 ZIP，解压后保留目录结构；运行 `安装包/v0.1.12/NativeSearch.exe`。Everything 文件检索需要已运行的 standard 版 Everything（[官方](https://www.voidtools.com/)；Lite 无 SDK IPC）。
离线翻译可选：安装 Python 3.12 x64，然后运行 `源码/Setup-Translation.ps1`。它校验并下载 Argos 模型、ECDICT 公开词库及依赖，生成本地资源。建议保留项目根目录下的 `离线翻译`；机器翻译的专业术语需要人工核对。

## 二次开发
按以下布局放置源码（例如从 GitHub clone 到 NativeSearch/源码），让安装包和模型目录同级：

    NativeSearch/
      源码/           Git checkout
      安装包/v0.1.12/  executable + Everything.dll + icons
      离线翻译/       optional local models + runtime + dictionary

安装 Zig 0.15.2，运行 `源码/Build.ps1 -Zig C:\path\zig.exe`，脚本从官方地址取得并校验 Everything SDK；也可通过 PATH 找到 zig。运行 `源码/Setup-Translation.ps1` 准备可选离线翻译（首次联网），之后翻译离线运行；`-SkipDictionary` 可只使用句子模型。运行 exe 的 `--self-test <report-path>` 会检查链接编码、应用图标、Everything IPC、离线词句、双翻译入口和取消流程；完全通过需要 Everything 和词库/模型已配置。也可使用 --live-test <report-path> 以固定合成中英文句子测试谷歌连通性和解析；--panel-test <report-path> 运行隔离的原生窗口交互测试，包括本地自动预览、谷歌手动翻译、连续翻译、置顶、Esc 返回/清空/关闭、长按防连退、点击外部退出，不读取用户剪贴板。安装包不包含用户应用清单、模型权重、凭据或任何搜索历史。

## 许可
本项目采用 MIT；第三方组件和商标见 THIRD_PARTY.md。Google/Bing 图标源自 Flow Launcher 的 WebSearch 图像，标识仅用于指示相应搜索服务。感谢 voidtools、Flow Launcher、ECDICT、Argos Translate、CTranslate2、SentencePiece、Zig 和 mingw-w64 项目。
