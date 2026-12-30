# 爪爪光标 · Windows 预览版

面向 Windows 10 和 11 的 x64 桌面。一个 EXE 内置小奶蛙、美叽、大鼠、双鼠搭档、黏糕动画、黏糕写实六个系列，52 款造型可用于八个场景。双鼠搭档的八个默认图案里都能看到两位角色。

**双鼠角色与表情原作 [@美叽和大鼠（砂糖仙贝）](https://www.bilibili.com/opus/956647258743373847)，禁止商用。** 小奶蛙造型参考小红书 @汤圆。更多信息见[图案来源](../CREDITS.md)。

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/settings-dark.png">
  <img src="docs/settings.png" width="850" alt="双鼠搭档的八个场景、大小滑块和图案选择">
</picture>

[浅色界面](docs/settings.png)　·　[深色界面](docs/settings-dark.png)　·　[点击位置编辑器](docs/hotspot.png)

## 双击使用

1. [下载 Windows x64 预览版](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/MilkFrogCursor-Windows-x64.zip)，在 Windows 电脑上右键选择「全部提取」。退出其他正在替换指针的工具，普通账号双击「爪爪光标.exe」即可启用。这个预览版没有数字签名，请核对文件来源和 SHA-256，保留系统安全检查。
2. 顶部切换系列，左侧选择场景。下方的角色菜单可以跨系列搭配。例如先选小奶蛙，再选左侧「链接指针」，下方菜单切到黏糕动画，点「肉垫击掌」。此时链接用猫爪，普通指针仍是小奶蛙。
3. 将鼠标移到大图预览区试用。拖动滑块后松开生效。大小范围 12–100，普通指针默认 25，文本默认 20。右侧显示根据设置窗口所在显示器缩放换算出的像素，最高 256 像素。勾选「仅调当前场景」后该项可独立调节，取消后重新跟随系列大小。
4. 「收起到托盘」可让角色继续工作。单击托盘图标打开设置，右键菜单可以换整套、暂停或退出。关闭窗口、Alt+F4 和「退出并恢复系统光标」都会请求恢复 Windows 保存的指针方案。
5. 想保留某个原生指针，选对应场景后点「系统原样」。左下「恢复默认设置」可重置当前场景或整个系列。Ctrl+1 到 Ctrl+8 按左栏顺序切换场景，Tab 和 Shift+Tab 移动焦点，空格或 Enter 确认。

## 添加新角色

- **整套导入**　先解压素材包，点顶部「导入系列」，选择与八张透明 PNG 同目录的 character.json。可以直接[下载桃桃示例包](https://github.com/checkuredu/MilkFrogCursor/releases/latest/download/Peach-cursors.zip)。第七个位置留给自定义系列。再次点击「更换导入」会先检查新包，再询问是否替换，引用旧系列的场景也会换成新图。请保留原素材。
- **单项导入**　点「导入图片…」，选择一张 PNG，拖动准星标出真正的点击位置，用方向键微调。每个系列的每个场景能保存一张自选图。切换其他造型后可用「上次导入」取回，用「校准点击点」重新定位。
- **角色工坊**　见 [Skill 安装与使用](../README.md#安装与使用-skill)。在源码根目录中用 Python 3.9 及以上版本运行以下命令，成品图可直接打包。清单用 UTF-8，点击坐标范围 0–199，左上为原点。图形建议使用 200 或 400 像素的透明正方形 PNG，宽高各不超过 4096，单张不超过 16 MiB。压缩包保留原图元数据，分享前核对来源和隐私。

```powershell
$kit = '.agents\skills\zhuazhua-cursor'
py -3 "$kit\scripts\paw.py" pack-win "$kit\assets\example" --out 桃桃-Windows.zip
```

## 运行边界

- 双击默认会直接应用上次选好的造型。首次想以暂停状态打开，可在已解压的目录用 PowerShell 运行 `.\爪爪光标.exe --preview`。这个模式可以保存本地设置，点启用开关后才会替换指针。若已有实例运行，只会唤出原窗口。
- 使用 [CreateIconIndirect](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createiconindirect) 和 [SetSystemCursor](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setsystemcursor) 生成并替换系统指针。八个场景覆盖九个 Windows 指针槽，等待和后台启动共用造型。角色图为静态造型，系统和部分程序的自绘指针可能保持原样。多显示器上以设置窗口所在屏幕的缩放比例生成光标。
- 程序不写指针方案注册表，不添加服务和开机启动项。启用时从同一个 EXE 启动一个恢复进程，等待主进程退出。暂停、退出或异常断开时尝试用 [SPI_SETCURSORS](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-systemparametersinfow) 重新载入已保存方案。其他工具临时设置的指针可能无法恢复。避免同时强制结束两个进程。若有残留，先退出其他光标工具，再按 Win+R 输入 `main.cpl`，到「指针」页重新应用原来的方案。
- 设置和处理后的导入图保存在 `%LOCALAPPDATA%\ZhuaZhuaCursor\settings.paw`。程序无联网功能。退出后删除 EXE 即可移除程序，用户设置可单独保留。
- 这是预览版。已在 64 位 Windows 的普通账号下做过离线验证，包含 2,080 个临时光标句柄、图像与点击位置、清单校验、内存读写、模拟回滚和离屏绘制。真实桌面指针替换、托盘交互、异常恢复及混合 DPI 多屏仍需在交互式桌面验证。

## 构建与自检

使用 [LLVM-MinGW UCRT](https://github.com/mstorsjo/llvm-mingw) 的 x64 目标，将工具链 bin 目录放进 PATH。开发时使用 20261215 版本。保留项目根目录的 Sources、.agents 和 Windows，内置资源已随源码提供，正常编译无需 Mac。以下命令从项目根目录开始。

```powershell
.\Windows\build.cmd
.\Windows\tools\check.cmd
py -3 .\Windows\tools\package.py
```

macOS 交叉编译使用 `./Windows/build.zsh`，打包使用 `python3 Windows/tools/package.py`。生成物在 `Build/Windows/`。如果修改了 Mac 原画或点击位置，先在有 Command Line Tools 的 Mac 执行 `./Windows/tools/export.zsh`，再重新编译。资源文件包括 164 张复用图及 416 条图案与点击位置映射。

Windows 自检命令是 `ZhuaZhua.exe --self-test`，成功返回 0。通过 stdout 输出报告。追加 `--light`、`--dark`、`--compact` 或 `--editor` 时只绘制指定的界面示例，stdout 为 PNG 数据。自检不打开窗口，不读写偏好，不执行桌面光标切换。示例图由同一套窗口绘制代码在内存中生成。
