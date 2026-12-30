# 爪爪光标

给 Mac 换一套会抱住箭头的角色光标。小奶蛙托着文本竖线，美叽和大鼠一起坐泳圈，黏糕伸爪点链接。双击打开即可使用，退出时还原系统光标。

**[下载 Mac 版](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/MilkFrogCursor-macOS.zip)**　·　**[下载角色工坊 Skill](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/zhuazhua-cursor.zip)**　·　[安装与使用 Skill](#安装与使用-skill)　·　[更新记录与文件校验](https://github.com/checkuredu/MilkFrogCursor/releases/latest)

免费使用　·　macOS 13+　·　Apple 芯片与 Intel　·　6 个系列　·　52 款造型　·　8 种使用场景

> **美叽、大鼠、双鼠搭档的角色与表情原作均为 [@美叽和大鼠（砂糖仙贝）](https://www.bilibili.com/video/BV17BbJeDEoU/)。** 仅限非商业分享，禁止商用。请阅读[原作者说明](https://www.bilibili.com/opus/956647258743373847)。
>
> 小奶蛙参考小红书 [@汤圆 的光标笔记](https://www.xiaohongshu.com/explore/6b1fa96400000000280136a1)。黏糕是同一只黑白猫的动画和写实两套造型。本项目由爱好者独立制作，未获得官方背书。详见[图案来源与使用范围](CREDITS.md)。

![六个系列在指针、选字、链接、等待和四种缩放场景的默认搭配](docs/gallery.png)

[查看双鼠搭档的 8 种造型](docs/partners.png)　·　[放大看美叽和大鼠](docs/duo.png)　·　[查看黏糕的 20 种造型](docs/cats.png)

## 安装与退出

只想换光标，下载上面的 **Mac 版** 就够了。2.1 版由「小奶蛙光标」更名为「爪爪光标」。从 2.0 升级时，请先正常退出旧版，再打开新版。

1. 下载 **MilkFrogCursor-macOS.zip** 并解压，将「爪爪光标.app」拖入「应用程序」文件夹。请先退出正在运行的光标替换工具。
2. 双击打开，点击窗口顶部的系列。把指针移到中间预览区，可以试用当前造型。预览区右侧显示实际大小。
3. 想保留效果时，点「收起到菜单栏」。点击菜单栏的小图标可重新打开设置或暂停。
4. 点击红色关闭按钮、按 ⌘Q 或在菜单栏选择「退出并还原光标」即可退出。

**首次打开请留意**　本版本采用本地临时签名，未经 Apple 公证，macOS 可能提示无法验证开发者。请仅在确认来源可信且文件完整时使用。查看 [Apple 关于安全打开 App 的说明](https://support.apple.com/zh-cn/102445)，也可以在本机从源码构建。

## 自己搭配

顶部切换整套光标，左侧选择要修改的场景。按 ⌘1 到 ⌘8 也能快速选择场景。双鼠搭档的 8 种默认光标里都有美叽和大鼠。比如，先选择「小奶蛙」，再点左侧的「链接指针」，从角色下拉菜单选择「黏糕动画」，点「肉垫击掌」。这样只有链接光标会换成猫爪，点击位置在金色星星的中心。

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/settings-dark.png">
  <img src="docs/settings.png" alt="爪爪光标设置窗口，左侧选择场景，右侧调节大小和选择造型" width="784">
</picture>

| 想调整的内容 | 操作 |
| --- | --- |
| 大小 | 可在 12–100 pt 间调节。默认 25 pt，文本选择默认 20 pt。勾选「单独设置此场景」可锁定大小。 |
| 造型 | 六个系列共 52 款造型。美叽和大鼠会随场景更换光标符号，黏糕另有「乖乖坐」和「翻肚睡」。 |
| 自己的图片 | 点「导入图片…」，拖动准星设定实际点击位置。支持 PNG、JPEG、HEIC、TIFF 和 WebP，推荐透明 PNG。 |
| 恢复原样 | 选「系统原样」可保留某个场景的原始指针。左下角「恢复默认设置」可还原当前场景或重置本系列。 |

## 安装与使用 Skill

[爪爪光标 · 角色工坊](.agents/skills/zhuazhua-cursor/SKILL.md) 是给 Codex 等 Agent 用的可选工具。你可以让它帮忙调大小、校准点击位置，或用自己的宠物照片做一套光标。制作插画需要 Agent 具备相应的绘图能力，也可以提供画好的透明 PNG。

### 安装

以下方式任选一种。已装过同名技能时，先检查位置和已有改动，避免重复安装。

- **仅在本项目使用**　克隆仓库或解压[项目源码](https://github.com/checkuredu/MilkFrogCursor/archive/refs/tags/v2.1.0.zip)，在 Codex 中打开含 `README.md` 和 `build.command` 的项目根目录。Codex 会从 [`.agents/skills/zhuazhua-cursor/`](.agents/skills/zhuazhua-cursor/) 发现技能。
- **在不同项目使用**　[下载 zhuazhua-cursor.zip](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/zhuazhua-cursor.zip) 并解压。在 Finder 按 ⇧⌘G，前往 `~/.agents/skills/`，若目录不存在可先在终端运行 `mkdir -p "$HOME/.agents/skills"`。放入整个 `zhuazhua-cursor` 文件夹，确认文件位于 `~/.agents/skills/zhuazhua-cursor/SKILL.md`，同级还有 `scripts`、`assets`、`agents` 和 `references`。

在 Codex 中输入 `$zhuazhua-cursor` 选择技能。若没有出现，检查是否多套了一层目录，再重启 Codex。目录和调用规则见 [OpenAI 技能指南](https://learn.chatgpt.com/docs/build-skills)。

### 直接发给 Agent 的示例

**调整正在使用的光标**

> 使用 $zhuazhua-cursor，帮我把普通指针调到 25 pt，文本选择单独设为 20 pt，其他场景保持原样。

**用自己的宠物做光标**　随消息附上宠物照片，正面和全身照有助于还原花纹。

> 使用 $zhuazhua-cursor，参考我上传的照片，为我的狗狗豆包画一套卡通光标。请保留左耳的白斑，让前爪真正搭在箭杆上。先给我看普通指针和斜向缩放的大小对照图，暂时不要改系统光标。

**给 App 增加独立系列**　在源码根目录发起。

> 使用 $zhuazhua-cursor，把技能附带的桃桃示例作为新系列加入独立的源码副本。保留现有六个系列，编译、运行离线检查，再给我看设置窗口和八个动作。先别启动光标替换或发布。

### 试用桃桃

[下载桃桃八场景素材](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/Peach-cursors.zip) 后解压。在 App 顶部选择要自定义的系列，再选左侧场景，点「导入图片…」，导入同名动作的单张 PNG。按校样里的红色准星调整实际点击位置，点「使用图片」。每个系列的每个场景只能保存一张导入图片，替换前请保留需要的旧图。

![桃桃的八个场景及点击位置。红色十字只用于校对](.agents/skills/zhuazhua-cursor/assets/example/preview.png)

桃桃是技能附带的教学示例。App 2.x 逐张导入 PNG，ZIP 和 JSON 留给 Agent 使用。要在顶部增加一个独立系列，需要用源码构建。

<details>
<summary>在终端生成校样和素材包</summary>

在仓库根目录执行。校样、素材打包和源码接入需要 macOS、Python 3.9 或更高版本，以及 Xcode 或 Apple Command Line Tools。脚本只使用 Python 标准库与系统框架。下面的命令不会启动 App 或修改系统光标。

```sh
SKILL=".agents/skills/zhuazhua-cursor"
python3 "$SKILL/scripts/paw.py" proof "$SKILL/assets/example" --out 桃桃校样.png
python3 "$SKILL/scripts/paw.py" pack "$SKILL/assets/example" --out 桃桃素材.zip
```

若按个人目录安装，改用 `SKILL="$HOME/.agents/skills/zhuazhua-cursor"`。输出文件已存在时请换个名称。

</details>

[使用与排错](.agents/skills/zhuazhua-cursor/references/use.md)　·　[角色和动作设计](.agents/skills/zhuazhua-cursor/references/design.md)　·　[素材工具](.agents/skills/zhuazhua-cursor/references/kit.md)　·　[接入新系列](.agents/skills/zhuazhua-cursor/references/integration.md)

## 兼容性与隐私

- 构建目标为 macOS 13 及以上，下载包包含 Apple 芯片和 Intel 两种架构。应用使用 macOS 非公开图形接口，系统更新可能影响兼容性。
- 光标是随使用场景切换的静态图案。「动画」指黏糕的绘画风格。应用和网页自绘的指针、系统旋转彩球等可能保持原样。
- 应用离线运行，无需账号。设置保存在本机，导入的图片按系列和场景存为处理后的 PNG，位于 `~/Library/Application Support/io.github.checkuredu.MilkFrogCursor/`。应用不会上传图片。仓库和安装包均不含原始宠物照片。向 Agent 提供照片时，请先了解所用服务的图片处理方式。
- 辅助进程在内存中保留原光标，主程序退出或管道断开时尝试还原。请避免同时强制结束两个进程。若出现残留，先退出光标工具，必要时保存工作后注销并重新登录 Mac。

## 从源码构建

安装 Xcode 或 Command Line Tools 后，可直接双击源码目录中的 `build.command`，也可以在终端执行以下命令。

```sh
git clone https://github.com/checkuredu/MilkFrogCursor.git
cd MilkFrogCursor
./build.command
./Scripts/check.zsh
```

生成的应用位于 `Build/爪爪光标.app`。默认测试会检查签名、内置图案、1× 和 2× 渲染、点击位置及导入图片，不改变桌面光标。更多构建、实机测试和打包方法见[开发说明](docs/DEVELOPMENT.md)。

## 使用范围与反馈

源码公开供查看和本机构建。各角色、原图及第三方素材的权利归相应权利人。本项目未取得针对软件再分发的单独书面许可。请勿将第三方素材用于商业用途。

遇到问题请在 [Issues](https://github.com/checkuredu/MilkFrogCursor/issues) 说明 macOS 版本、芯片类型和复现步骤。署名纠正和素材移除请求也可通过该入口提交。
