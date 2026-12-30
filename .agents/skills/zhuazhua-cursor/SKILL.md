---
name: zhuazhua-cursor
description: 使用和扩展 macOS 和 Windows 版「爪爪光标」（旧名小奶蛙光标，项目 MilkFrogCursor）。当用户想切换系列、调大小、导入自制光标、修正点击偏移、根据宠物照片或角色设计互动光标、制作可分享的 PNG 包或给源码加入新系列时使用。适用于这款 App，普通宠物插画、桌宠和其他工具的鼠标主题另行处理。
---

# 爪爪光标 · 角色工坊

先核对操作系统与版本。Windows 预览版可直接导入角色清单，见 [Windows 操作](references/use.md#windows)。按用户想得到的结果选最短路径。以下相对路径均从本文件所在目录算起。把新文件放进用户的工作区，保留技能原件。

| 用户想做什么 | 直接执行 |
| --- | --- |
| 试用、切换、调大小、单独换链接图、修复点偏、退出还原 | 读 [使用与排错](references/use.md)。能操作本机且用户要求代办时，按实际版本操作并检查结果。 |
| 用照片做角色，做一张或一套图，改得更像、改爪子、加互动 | 读 [角色与构图](references/design.md)。查看参考，提取辨识特征，按场景画出带功能符号的完整透明光标。 |
| 校准热点、预览、交付可逐张导入的图片包 | 读 [素材工具](references/kit.md)。用 `scripts/paw.py` 生成清单、校样和 ZIP。 |
| 要在顶部新增一个独立系列，或改源码和构建应用 | Windows 版先考虑「导入系列」。Mac 版先确认有源码，读 [接入与验证](references/integration.md)。可在支持的干净源码副本上自动接入一套八图。 |

## 先判断现有材料

- 找用户指定的 App、仓库或图片，识别版本和目标。已提供的信息直接用。Mac 2.1 可以逐场景导入，新增顶部系列需要源码。Windows 预览版有一个独立的整套导入位，可以用清单加八张透明图直接换装。只有素材时先交付可用图片和校样。
- 用户只要求一个场景就完成该场景。需要整套时先把普通箭头和最难的动作缩小检查，确定辨识度后继续。用户明确要求先看样稿时再停在预览阶段。
- 每张图都要解决两个问题。用户能看出是谁吗？能一眼看出点在哪里、向哪边拖吗？角色要接触工具，保留可用的尖端和方向。动画形象指卡通画风，当前 2.x 使用静态光标。
- 针对本机试用、分享图包和发布应用分别处理。原照片留在素材工作区，导出仅收录选定成品。署名记录真实来源，遇到不确定的分发范围如实说明。只在用户要求时发布或发送。

## 立刻看一个完整例子

[桃桃校样](assets/example/preview.png) 和 [八场景清单](assets/example/character.json) 可直接读。红色准星只出现在校样，导入时使用同目录下单张 PNG。可复用 [绘制示例](assets/Peach.c) 中的前后遮挡、旋转和描边方法。

在 Windows 的 PowerShell 中进入已下载的项目根目录，执行下列命令即可打包示例。若技能安装在用户目录，请把 `$kit` 换成实际路径。只想导入时，直接选择 `assets/example/character.json`。

```powershell
$kit = '.agents\skills\zhuazhua-cursor'
py -3 "$kit\scripts\paw.py" pack-win "$kit\assets\example" --out 桃桃-Windows.zip
```

在 Mac 上将 `SKILL` 设为本技能的实际路径，进入可写工作目录运行下列命令即可试做。无需启动 App。

```sh
SKILL=".agents/skills/zhuazhua-cursor"  # 在本仓库根目录执行
# 若按用户安装方式使用，可改为 SKILL="$HOME/.agents/skills/zhuazhua-cursor"
python3 "$SKILL/scripts/paw.py" proof "$SKILL/assets/example" --out 桃桃校样.png
```

交付时给出能打开的文件或结果，说明哪些场景已完成、如何使用、做过哪些验证。区分样稿、逐张导入包、已编译的 App 和已在系统上启用的光标。
