# 爪爪光标

给 Mac 和 Windows 换一套会抱住箭头的角色光标。小奶蛙托着文本竖线，美叽和大鼠一起坐泳圈，黏糕伸爪点链接。

**免费使用 · 6 个系列 · 52 款造型 · 8 种场景**　双击打开就能用，应用在本机离线运行。

| 你的电脑 | 下载安装包 | 使用指南 |
| --- | --- | --- |
| macOS 13 及以上，Apple 芯片或 Intel | **[下载 Mac 版](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/MilkFrogCursor-macOS.zip)** · 约 2 MB | [安装、调大小与退出](#macos) |
| Windows 10 / 11，x64 | **[下载 Windows 预览版](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/MilkFrogCursor-Windows-x64.zip)** · 约 5 MB | [解压、启用与还原](#windows) |

日常使用只需下载对应系统的 ZIP。想做自己的角色，可以另选 [角色工坊 Skill](#安装与使用-skill) 或 [桃桃示例包](#试用桃桃)。[查看发布说明](https://github.com/checkuredu/MilkFrogCursor/releases/latest) · [下载 SHA-256 校验值](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/SHA256SUMS.txt)

> **美叽、大鼠、双鼠搭档的角色与表情原作均为 [@美叽和大鼠（砂糖仙贝）](https://www.bilibili.com/video/BV17BbJeDEoU/)。禁止商用。** 请阅读[原作者说明](https://www.bilibili.com/opus/956647258743373847)。
>
> 小奶蛙造型参考小红书 [@汤圆 的光标笔记](https://www.xiaohongshu.com/explore/6b1fa96400000000280136a1)。黏糕动画和黏糕写实画的是同一只猫。详见[图案来源与使用范围](CREDITS.md)。

![六个系列在普通指针、文本、链接、等待和四种缩放场景的默认搭配](docs/gallery.png)

[双鼠搭档的 8 种造型](docs/partners.png) · [美叽和大鼠](docs/duo.png) · [黏糕的 20 种造型](docs/cats.png)

## macOS

1. **下载安装**　[下载 MilkFrogCursor-macOS.zip](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/MilkFrogCursor-macOS.zip)。在访达里双击解压，把「爪爪光标.app」拖进「应用程序」。如果正在运行旧版「小奶蛙光标」或其他光标工具，先正常退出。
2. **开始使用**　双击「爪爪光标」。在顶部选系列，把鼠标移到中间的预览区试用。左侧选场景，也可以按 ⌘1 到 ⌘8 切换。下方选择造型。
3. **调节大小**　统一大小可调 12–100 pt，默认 25 pt，文本默认 20 pt。只想调一项时，选好场景并勾选「单独设置此场景」。
4. **保留效果**　点「收起到菜单栏」，光标会继续生效。点屏幕顶部的菜单栏图标，可重开设置或暂停。
5. **退出还原**　点窗口左上角红色关闭按钮、按 ⌘Q，或从菜单栏选择「退出并还原光标」。

Mac 版采用本地临时签名，未经 Apple 公证。如果系统提示无法验证开发者，请先确认来源和文件完整性，参考 [Apple 的安全打开说明](https://support.apple.com/zh-cn/102445)。

<details>
<summary>查看 Mac 设置界面</summary>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/settings-dark.png">
  <img src="docs/settings.png" alt="Mac 设置窗口，左侧选场景，右侧调大小和选择造型" width="784">
</picture>

</details>

## Windows

1. **下载解压**　[下载 MilkFrogCursor-Windows-x64.zip](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/MilkFrogCursor-Windows-x64.zip)。在文件资源管理器中右键选择「全部提取」，打开解压后的文件夹。无需运行安装程序，也无需管理员权限。
2. **开始使用**　先退出其他光标工具，再双击「爪爪光标.exe」直接启用。顶部切换系列，左侧选场景，或按 Ctrl+1 到 Ctrl+8。把鼠标移入预览区试用。
3. **调节大小**　拖动滑块，松开后生效。范围为 12–100，默认 25，文本默认 20。勾选「仅调当前场景」可单独设置一项。预览区显示按屏幕缩放换算的像素大小。
4. **保留效果**　点「收起到托盘」。单击任务栏通知区域的图标可重开设置，右键可换系列、暂停或退出。
5. **退出还原**　点窗口右上角 ×、按 Alt+F4，或在托盘菜单点「退出并恢复系统光标」。程序会尝试重新加载 Windows 已保存的指针方案。

**预览版尚未签名。** 已通过 Windows 离线自检，检查了 2,080 个临时光标的尺寸与点击位置。真实桌面的切换、托盘交互与退出还原尚未实测。请核对下载来源和校验值，保留系统安全检查。

只想先看界面时，先退出已有实例，在解压目录打开 PowerShell，运行 `.\爪爪光标.exe --preview`。程序以暂停状态打开，点「启用」后才会替换指针。

<details>
<summary>查看 Windows 设置界面和点击位置编辑器</summary>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="Windows/docs/settings-dark.png">
  <img src="Windows/docs/settings.png" alt="Windows 设置窗口，双鼠搭档八个造型与导入系列按钮" width="850">
</picture>

[浅色界面](Windows/docs/settings.png) · [深色界面](Windows/docs/settings-dark.png) · [校准点击位置](Windows/docs/hotspot.png) · [Windows 详细说明](Windows/README.md)

</details>

## 自己搭配

例如想让小奶蛙当普通指针，遇到链接时换成黏糕的猫爪，在顶部选「小奶蛙」，左侧选「链接指针」，下方角色菜单选「黏糕动画」，再点「肉垫击掌」。现在只有链接指针换成猫爪，点击位置在星星中心。

- **保留系统指针**　选中某个场景，点「系统原样」。左下角「恢复默认设置」可以重置单项或整套。
- **导入一张图片**　选择场景，点「导入图片…」，拖动准星对准箭头尖或实际接触点，再点「使用图片」。两个版本都支持透明 PNG，Mac 版还可读取 JPEG、HEIC、TIFF 和 WebP。每个系列的每个场景保留一张自选图，请保留原文件。

### 试用桃桃

[下载桃桃八场景示例包](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/Peach-cursors.zip) 并解压。使用这个示例无需安装 Skill。

| 系统 | 导入方式 |
| --- | --- |
| macOS | 先选要自定义的系列，再按场景逐张导入 PNG。普通指针选 `Arrow.png`，链接选 `Finger.png`。参照 `preview.png` 的红色准星设置点击位置。 |
| Windows | 点顶部「导入系列」，选择解压后的 `character.json`，八张图和点击位置一起载入。预览版有一个自定义系列位置，再导入时会提示替换。 |

<details>
<summary>查看桃桃的八个动作和点击位置</summary>

![桃桃校样，红色十字只用于定位](.agents/skills/zhuazhua-cursor/assets/example/preview.png)

</details>

## 安装与使用 Skill

[爪爪光标 · 角色工坊](.agents/skills/zhuazhua-cursor/SKILL.md) 是给 Codex 等 Agent 使用的可选工具。能帮你调大小、校准点击位置，或用宠物照片设计新角色。制作插画需要 Agent 具备绘图能力，也可以提供已经画好的透明 PNG。

**只在本项目使用**　克隆本仓库或[下载项目源码](https://github.com/checkuredu/MilkFrogCursor/archive/refs/tags/v2.1.1.zip)并解压。在 Codex 中打开包含 `README.md` 和 `Windows` 的项目根目录。项目已内置 [`.agents/skills/zhuazhua-cursor/`](.agents/skills/zhuazhua-cursor/)，无需重复安装。

**跨项目使用**　[下载最新版 zhuazhua-cursor.zip](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/zhuazhua-cursor.zip) 并解压。找到直接包含 `SKILL.md` 的 `zhuazhua-cursor` 文件夹，保留同级的 `agents`、`assets`、`references` 和 `scripts`。若已装旧版，请先备份个人修改。

| 系统 | 放置整个 `zhuazhua-cursor` 文件夹的位置 |
| --- | --- |
| macOS | 在访达按 ⇧⌘G，前往 `~/.agents/skills/`。目录不存在时，在终端运行 `mkdir -p "$HOME/.agents/skills"`。 |
| Windows | 在文件资源管理器地址栏输入 `%USERPROFILE%\.agents\skills\`。目录不存在时，在 PowerShell 运行 `New-Item -ItemType Directory -Force -Path "$HOME\.agents\skills"`。 |

在 Codex 中输入 `$zhuazhua-cursor` 选择技能。若未出现，检查是否多套了一层文件夹，再重启 Codex。详见 [OpenAI 技能指南](https://learn.chatgpt.com/docs/build-skills)。

### 可以直接发给 Agent 的话

> 使用 $zhuazhua-cursor，帮我把普通指针调到 25，文本选择单独设为 20，其他场景保持原样。

> 使用 $zhuazhua-cursor，参考我的宠物照片做一套光标。让前爪真正搭在箭杆上。先给我看普通指针和斜向缩放的大小对照图，暂时不要改系统光标。

> 使用 $zhuazhua-cursor，把八张成品 PNG 和点击位置打包成 Windows 版能直接导入的角色包，保留署名，排除原始照片。

<details>
<summary>自己运行角色工坊脚本</summary>

以下命令从源码根目录执行，需要 Python 3.9 或更高版本。只使用 App 或导入现成角色包无需 Python。

**Windows PowerShell**　`pack-win` 打包八张现成的透明正方形 PNG 和清单，保留文件元数据。分享前请检查图片和署名。

```powershell
$kit = '.agents\skills\zhuazhua-cursor'
py -3 "$kit\scripts\paw.py" pack-win "$kit\assets\example" --out 桃桃-Windows.zip
```

**Mac 终端**　生成带点击位置的校样和两端可用的素材包，还需要 Xcode 或 Apple Command Line Tools。

```sh
kit=".agents/skills/zhuazhua-cursor"
python3 "$kit/scripts/paw.py" proof "$kit/assets/example" --out 桃桃校样.png
python3 "$kit/scripts/paw.py" pack "$kit/assets/example" --out 桃桃素材.zip
```

若已生成同名文件，请为新的输出换个名字。[使用与排错](.agents/skills/zhuazhua-cursor/references/use.md) · [角色与动作设计](.agents/skills/zhuazhua-cursor/references/design.md) · [素材工具](.agents/skills/zhuazhua-cursor/references/kit.md) · [Mac 源码接入](.agents/skills/zhuazhua-cursor/references/integration.md)

</details>

## 常见问题

**为什么部分窗口的光标没有变化？**　先确认已启用，并退出其他光标替换工具。应用、游戏和网页自行绘制的指针可能保持原样。Mac 版使用非公开图形接口，系统更新可能影响兼容性。「黏糕动画」指卡通画风，当前造型为静态图案。

**退出后仍有残留怎么办？**　先关闭其他光标工具，避免同时强制结束应用和恢复进程。Windows 可按 Win+R，输入 `main.cpl`，在「指针」页重新应用原方案。Mac 如需注销重新登录，请先保存工作。

**设置和照片放在哪里？**　两个版本均离线运行。Mac 将导入图保存在 `~/Library/Application Support/io.github.checkuredu.MilkFrogCursor/`，Windows 将设置和导入图保存在 `%LOCALAPPDATA%\ZhuaZhuaCursor\settings.paw`。仓库和发布包不含原始宠物照片。向 Agent 提供照片前，请了解所用服务的图片处理方式。

<details>
<summary>核对下载包的 SHA-256</summary>

在下载目录运行对应命令，将结果与[同一版的校验文件](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/SHA256SUMS.txt)中对应文件名的整行哈希值比较。若不一致，请停止使用该文件。

```sh
# macOS
shasum -a 256 MilkFrogCursor-macOS.zip
```

```powershell
# Windows
Get-FileHash -Algorithm SHA256 .\MilkFrogCursor-Windows-x64.zip
```

</details>

## 从源码构建与反馈

- **Mac**　安装 Xcode 或 Command Line Tools 后，在仓库根目录运行 `./build.command` 和 `./Scripts/check.zsh`，生成 `Build/爪爪光标.app`。详见[开发与验证](docs/DEVELOPMENT.md)。
- **Windows**　使用 LLVM-MinGW UCRT，在源码根目录运行 `.\Windows\build.cmd`，生成 `Build\Windows\ZhuaZhua.exe`。离线自检和交叉编译见 [Windows 构建说明](Windows/README.md)。

源码公开供查看和本机构建。各角色和素材的权利归相应权利人。项目未取得针对软件再分发的单独书面许可，请勿商用。欢迎在 [Issues](https://github.com/checkuredu/MilkFrogCursor/issues) 反馈系统版本、芯片类型和复现步骤，或提交署名纠正与素材移除请求。
