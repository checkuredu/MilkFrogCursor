# 加入独立的顶部系列

Windows 预览版优先使用 [导入系列](use.md#windows)，可直接载入八个造型。本页的源码模板与构建命令仅适用于 macOS。

## 生成候选源码

`stage` 将一套带工具符号的八张成品 PNG 和点击位置写入一个**新的本机源码副本**，同时接好系列选择、单场景换装、菜单、渲染、编译资源、预览图、署名和测试。以源码目录为输入，不能拿已签名的 .app 代替源码。只想换图时直接用 [App 导入](use.md)。

支持 [MilkFrogCursor v2.1.1](https://github.com/checkuredu/MilkFrogCursor/tree/v2.1.1)、[v2.1.0](https://github.com/checkuredu/MilkFrogCursor/tree/v2.1.0) 和 [v2.0.0](https://github.com/checkuredu/MilkFrogCursor/tree/v2.0.0) 的六系列源码。优先使用用户已有仓库。要获取与当前技能匹配的 2.1 源码，可在工作区运行 `git clone --branch v2.1.1 --depth 1 https://github.com/checkuredu/MilkFrogCursor.git MilkFrogCursor`。尊重离线要求。

先按 [素材工具](kit.md) 检查图、确认热点。一套八个动作，标题栏建议四个汉字以内，动作名六个汉字以内。下列命令以技能自带示例为输入，将 `SRC` 和 `SKILL` 换成实际目录。目标须在源码树外、父目录存在且目标自身尚不存在。

```sh
SRC="$PWD/MilkFrogCursor"
PACK="$SKILL/assets/example"
python3 "$SKILL/scripts/paw.py" stage "$PACK" --source "$SRC" --out "$PWD/PeachPreview"
cd PeachPreview
./build.command
./Scripts/check.zsh
./Scripts/preview.zsh
```

- 脚本先按 `scripts/layouts.json` 核对源码文件清单和代码摘要，只复制已知的构建输入。不会复制 Git 历史、其他技能、原来的构建目录或未列出的文件。来源和目标均需可信。它不会执行原项目代码，后面三条命令由 Agent 在审阅来源后执行。
- 输出是开发预览副本，沿用原版应用名、标识和原系列顺序。不会覆盖源目录、已安装 App 或偏好。**启动该副本时同一标识会共享用户设置**，避免与原版同时启动。升级正式项目时审阅差异，在用户指定分支按需合入，保留原项目其他文档、素材和用户改动。
- 同一候选副本只自动追加一个系列。修图后从原始基线生成新目录。需要保留自定义源码、一次加多套、更多造型或不同版本时按下节手动集成。遇到不匹配先保留当前代码和已生成的素材包，不要改指纹绕过检查。
- 检查 `docs/guest.png` 与 `docs/gallery.png` 最后一行。构建结果在 `Build/小奶蛙光标.app`（2.0）或 `Build/爪爪光标.app`（2.1）。默认用户选中项会保留，新系列在顶部最后一个。仅用户要求时启动试用。

## 手动接入和复核

1. 阅读当前分支的 `Sources/Settings.h` 和构建脚本。**界面显示顺序和内部索引不同。** 始终按名字绑定。当前 C 枚举顺序为 `Arrow, Text, Busy, Diagonal, Horizontal, Finger, Vertical, Mirror`。UI 第三项链接指针对应内部索引 5。第七项 ↘ 对应 3。不要直接按表格列号写数组。
2. 在现有系列末尾、`ProfileCount` 前新增系列，八个造型追加到 `ArtworkCount` 前。同步 `names[]`、`profilePose`、`artProfile`，限制旧的猫、双鼠等区间上界，保留旧造型编号。保留 `diskPose/readPose` 中旧的系统和自选图编号。公开六系列 2.0 的系统、自选分别为 45、46，2.1 六系列也保留该映射。其他分支重新读取，勿照抄。检查 Assignment 的 uint8_t 容量。
3. `Sources/Studio.m` 负责 `seriesTitle`、`artTitle`、`duoImage`、`clickPoint`。`Sources/Main.m` 负责默认系列、标题栏和场景选项。确保八图系列走八格，猫的两项额外姿势只在猫系列显示；检查宽度、长标题、下拉菜单、菜单栏和辅助功能名称。不要给通用触点显示「点击金色星星」的提示。
4. 成品图已含符号，App 和 `Sources/Session.c` 应走整图渲染。用 `Sources/Pointer.h` 的 `artworkTip` 按造型返回 (x/200, y/200)，跨场景选同一图时热点跟图走。若要同一张角色图搭配随场景变化的工具，可参考 `Pointer.h`、`Grips.h` 的分层做法，此时符号和热点都应跟随实际场景。避免引入追随鼠标的悬浮窗口。
5. 在 `build.command` 明确列出新资源，写入 `CREDITS.md`，同步 `Tools/Preview.m` 的系列、动作名、配色、画布高度和计数。常规构建无需 `--art`。该参数会重建已有素材，只在需要时使用。
6. `Checks/ArtworkTest.c` 检查所有造型 × 8 场景 × 12/25/100 pt 以及 1×、2× 和导入热点。完整八图系列应新增 192 个组合。补测旧编号往返、互换造型和新系列归属。查看校样并在需要时检查实际窗口，确认老系列、系统原样、自选图片及大小设置正常。
7. `./Scripts/check.zsh --live` 会暂时修改当前桌面的系统光标。仅在用户需要实机测试、图形会话可用且其他光标工具已正常退出时执行。验证暂停、恢复与辅助进程断开后的还原。默认离线检查不会启动 App。正式交付前区分本地临时签名与 Apple 公证，核对包内全部角色的来源和分享范围。
