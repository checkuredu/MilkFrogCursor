# 小奶蛙光标

一款免费的 macOS 菜单栏应用。小奶蛙抱住箭头，美叽趴在缩放杆上，奶牛猫伸爪点链接。双击打开即生效，退出时恢复原来的光标。

**[下载 Mac 版 · 约 1.7 MB](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/MilkFrogCursor-macOS.zip)**　·　[版本说明与校验文件](https://github.com/checkuredu/MilkFrogCursor/releases/latest)　·　[从源码构建](#从源码构建)

> **美叽、大鼠、双鼠搭档的角色与表情原作均为 [@美叽和大鼠（砂糖仙贝）](https://www.bilibili.com/video/BV17BbJeDEoU/)。** 仅限非商业分享，禁止商用。请阅读[原作者说明](https://www.bilibili.com/opus/956647258743373847)。
>
> 小奶蛙参考小红书 [@汤圆 的光标笔记](https://www.xiaohongshu.com/explore/6b1fa96400000000280136a1)。两套奶牛猫参考同一只猫的照片制作。本项目由爱好者独立制作，未获得官方背书。详见[图案来源与使用范围](CREDITS.md)。

![六个系列在指针、选字、链接、等待和四种缩放场景的默认搭配](docs/gallery.png)

[放大看美叽和大鼠](docs/duo.png)　·　[查看奶牛猫的 20 种造型](docs/cats.png)

## 安装与退出

1. 下载 **MilkFrogCursor-macOS.zip** 并解压，将「小奶蛙光标.app」拖入「应用程序」文件夹。请先退出正在运行的光标替换工具。
2. 双击打开，点击窗口顶部的系列。把指针移到中间预览区，可以试用当前造型。右侧圆圈显示实际大小。
3. 想保留效果时，点「收起到菜单栏」。点击菜单栏的小图标可重新打开设置或暂停。
4. 点击红色关闭按钮、按 ⌘Q 或在菜单栏选择「退出并还原光标」即可退出。

**首次打开请留意**　本版本采用本地临时签名，未经 Apple 公证，macOS 可能提示无法验证开发者。请仅在确认来源可信且文件完整时使用。查看 [Apple 关于安全打开 App 的说明](https://support.apple.com/zh-cn/102445)，也可以在本机从源码构建。

## 自己搭配

顶部切换整套光标，左侧选择要修改的场景。比如，先选择「小奶蛙」，再点左侧的「链接指针」，从角色下拉菜单选择「奶牛猫动画」，点「肉垫击掌」。这样只有链接光标会换成猫爪，点击位置在金色星星的中心。

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/settings-dark.png">
  <img src="docs/settings.png" alt="小奶蛙光标设置窗口，左侧选择场景，右侧调节大小和选择造型" width="784">
</picture>

| 想调整的内容 | 操作 |
| --- | --- |
| 大小 | 可在 12–100 pt 间调节。默认 25 pt，文本选择默认 20 pt。勾选「单独设置此场景」可锁定大小。 |
| 造型 | 六个系列共 45 款造型。美叽和大鼠会随场景更换光标符号，奶牛猫另有「乖乖坐」和「翻肚睡」。 |
| 自己的图片 | 点「导入图片…」，拖动准星设定实际点击位置。支持 PNG、JPEG、HEIC、TIFF 和 WebP，推荐透明 PNG。 |
| 恢复原样 | 选「系统原样」可保留某个场景的原始指针。左下角「恢复默认设置」可还原当前场景或重置本系列。 |

## 兼容性与隐私

- 构建目标为 macOS 13 及以上，下载包包含 Apple 芯片和 Intel 两种架构。应用使用 macOS 非公开图形接口，系统更新可能影响兼容性。
- 光标是随使用场景切换的静态图案。「动画」指奶牛猫的绘画风格。应用和网页自绘的指针、系统旋转彩球等可能保持原样。
- 应用离线运行，无需账号。设置保存在本机，导入的图片按系列和场景存为处理后的 PNG，位于 `~/Library/Application Support/io.github.checkuredu.MilkFrogCursor/`。应用不会上传图片。仓库和安装包均不含原始宠物照片。
- 辅助进程在内存中保留原光标，主程序退出或管道断开时尝试还原。请避免同时强制结束两个进程。若出现残留，先退出光标工具，必要时保存工作后注销并重新登录 Mac。

## 从源码构建

安装 Xcode 或 Command Line Tools 后，可直接双击源码目录中的 `build.command`，也可以在终端执行以下命令。

```sh
git clone https://github.com/checkuredu/MilkFrogCursor.git
cd MilkFrogCursor
./build.command
./Scripts/check.zsh
```

生成的应用位于 `Build/小奶蛙光标.app`。默认测试会检查签名、内置图案、1× 和 2× 渲染、点击位置及导入图片，不改变桌面光标。更多构建、实机测试和打包方法见[开发说明](docs/DEVELOPMENT.md)。

## 使用范围与反馈

源码公开供查看和本机构建。各角色、原图及第三方素材的权利归相应权利人。本项目未取得针对软件再分发的单独书面许可。请勿将第三方素材用于商业用途。

遇到问题请在 [Issues](https://github.com/checkuredu/MilkFrogCursor/issues) 说明 macOS 版本、芯片类型和复现步骤。署名纠正和素材移除请求也可通过该入口提交。
