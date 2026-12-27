# NativeSearch

轻量、原生的 Windows 11 全局搜索工具。以 Win32 C 实现，不常驻 .NET、Electron 或 Python；本地文件检索复用 Everything 的索引。

## 功能
- Ctrl+Alt+Space：读取剪贴板并打开搜索；Ctrl+Alt+Shift+Space：空白搜索。
- `--primary` 模式使用 Alt+Space 和 Alt+Shift+Space。请先退出冲突的启动器。
- 本机应用真实图标、系统设置、Everything 文件/文件夹搜索；精确的本地应用和设置优先。
- Google、Bing、小红书搜索，HTTP(S) 链接打开，Bing 在线翻译。
- 谷歌实时翻译（可选）：使用与 Madify 网页翻译相同的 Google 网页端接口，不需要 API Key 或打开浏览器。中英自动互译，长译文点结果展开，支持复制；每次输入仅保留最新请求，内存缓存四条且隐藏窗口即清除，网络失败保留原搜索和离线翻译。不保证第三方网页服务永久可用。
- 离线中英词典与整句机器翻译；点击才启动本地翻译子进程，结束自动退出。仅明确选择网页操作时会打开默认浏览器。
- 单行紧凑结果，支持系统亮/暗主题；方向键、Enter、Esc、点击及滚轮操作。
- 不保存搜索历史，不重建文件索引。默认不开启实时联网翻译；托盘右键可开启或关闭。开启后，仅在搜索窗口内停顿输入 400ms 时，将符合自然语言句子条件的文本通过 HTTPS 发送给 Google；不发送整个剪贴板历史，链接、常见文件路径和敏感字符串由启发式规则过滤（并非安全识别保证）。私密内容请关闭实时功能或用离线翻译。Everything 未安装时其余功能仍可使用。

## 安装 (Windows x64)
从 Releases 下载 ZIP，解压后保留目录结构；运行 `安装包/v0.1.5/NativeSearch.exe`。Everything 文件检索需要已运行的 standard 版 Everything（[官方](https://www.voidtools.com/)；Lite 无 SDK IPC）。
离线翻译可选：安装 Python 3.12 x64，然后运行 `源码/Setup-Translation.ps1`。它校验并下载 Argos 模型、ECDICT 公开词库及依赖，生成本地资源。建议保留项目根目录下的 `离线翻译`；机器翻译的专业术语需要人工核对。

## 二次开发
按以下布局放置源码（例如从 GitHub clone 到 NativeSearch/源码），让安装包和模型目录同级：

    NativeSearch/
      源码/           Git checkout
      安装包/v0.1.5/  executable + Everything.dll + icons
      离线翻译/       optional local models + runtime + dictionary

安装 Zig 0.15.2，运行 `源码/Build.ps1 -Zig C:\path\zig.exe`，脚本从官方地址取得并校验 Everything SDK；也可通过 PATH 找到 zig。运行 `源码/Setup-Translation.ps1` 准备可选离线翻译（首次联网），之后翻译离线运行；`-SkipDictionary` 可只使用句子模型。运行 exe 的 `--self-test <report-path>` 会检查链接编码、应用图标、Everything IPC、离线词句、双翻译入口和取消流程；完全通过需要 Everything 和词库/模型已配置。也可使用 --live-test <report-path> 以固定合成中英文句子测试谷歌连通性和解析。安装包不包含用户应用清单、模型权重、凭据或任何搜索历史。

## 许可
本项目采用 MIT；第三方组件和商标见 THIRD_PARTY.md。Google/Bing 图标源自 Flow Launcher 的 WebSearch 图像，标识仅用于指示相应搜索服务。感谢 voidtools、Flow Launcher、ECDICT、Argos Translate、CTranslate2、SentencePiece、Zig 和 mingw-w64 项目。
