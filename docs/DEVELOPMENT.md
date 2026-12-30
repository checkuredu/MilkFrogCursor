# 开发与验证

使用 macOS 自带的 zsh、Apple 开发工具和系统框架，无需下载第三方库。构建目标为 macOS 13，默认生成含 arm64 与 x86_64 的通用程序。可用 `ARCHS=arm64 ./build.command` 只构建 Apple 芯片版本，或用 `SDKROOT` 指定兼容的 SDK 路径。

## 目录

| 路径 | 职责 |
| --- | --- |
| `Sources/Main.m`、`Sources/Studio.m` | 设置、菜单、预览、图片导入和退出 |
| `Sources/Settings.h` | 场景、系列、尺寸和进程间传递的数据结构 |
| `Sources/Pointer.h`、`Sources/Grips.h` | 点击位置、双鼠造型和光标符号的前后遮挡 |
| `Sources/Session.c`、`Sources/Visible.m` | 备份和还原光标、系统注册、按需刷新 |
| `Art/`、`Tools/` | 小奶蛙和黏糕的生成图、光标与图标构建工具 |
| `Assets/` | 运行时图片与图标。17 张双鼠表情的出处见[逐图来源](../CREDITS.md) |
| `Checks/`、`Scripts/` | 离线渲染、实机测试、预览与发布脚本 |

## 构建与检查

在仓库根目录执行。普通构建直接使用仓库内的资源文件。

```sh
./build.command
./Scripts/check.zsh
```

离线检查覆盖每个内置图案在 8 种场景下的 12、25、100 pt 渲染，验证两种分辨率、可见像素、透明背景、点击范围和导入示例。斜向缩放的两支小奶蛙箭头共用一个 PNG，绘制时按方向镜像。

若要测试当前 Mac 的系统光标注册，请先保存工作并退出所有光标工具，再执行 `./Scripts/check.zsh --live`。这项测试会临时更换当前用户的光标，检查系列切换、混搭、导入、暂停、恢复和主程序断开后的还原。它依赖可用的图形会话与非公开系统接口。请让它正常运行结束。

## 重新生成资源

```sh
./build.command --art
./Scripts/preview.zsh
```

第一条命令根据 `Art/` 重建小奶蛙、黏糕、双鼠搭档的光标资源及应用图标。第二条命令从实际渲染代码导出 `docs/gallery.png`、`docs/duo.png` 、`docs/cats.png` 和 `docs/partners.png`。不同版本的系统图形库可能产生略有差异的 PNG。提交前请检查差异，保留各图案的署名和来源。

## 打包

```sh
./Scripts/package.zsh
cd Build
shasum -a 256 -c SHA256SUMS.txt
```

打包脚本使用 Apple 开发工具提供的 Python 3 标准库写入 UTF-8 文件名。脚本重新构建双架构应用，运行离线检查，将应用、使用说明和署名文件装入 `MilkFrogCursor-macOS.zip`，再解压复验签名。脚本仅在本机生成文件。签名采用 ad hoc 方式，未进行 Apple 公证。


## 打包 App 和角色工坊

在仓库根目录执行 `./Scripts/package-release.zsh`，可一次生成三个独立的 ZIP 文件和校验清单。这个脚本先运行 App 打包流程，再按文件清单打包技能，从解压后的技能副本重新生成示例校样。所有产物位于 `Build/`，不会自动上传。

| 文件 | 用途 |
| --- | --- |
| `MilkFrogCursor-macOS.zip` | 六系列通用 App、署名和使用说明 |
| `zhuazhua-cursor.zip` | 完整技能目录，包含脚本、说明和桃桃示例 |
| `Peach-cursors.zip` | 可逐张导入的八个 PNG、清单、校样和说明 |
| `SHA256SUMS.txt` | 在三个 ZIP 所在目录运行 `shasum -a 256 -c SHA256SUMS.txt` 校验 |

[角色工坊](../.agents/skills/zhuazhua-cursor/SKILL.md) 的 `stage` 会比对已适配的源码结构。更改构建脚本或源码后，请按[接入指南](../.agents/skills/zhuazhua-cursor/references/integration.md) 复核匹配规则和所需输入，用桃桃从干净源码生成候选副本并通过构建与检查，再更新支持的版本。
