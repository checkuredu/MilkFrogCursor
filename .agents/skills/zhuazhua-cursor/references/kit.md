# 八场景素材工具

`SKILL` 指向含 SKILL.md 的目录。用工作区内的新路径存放每个版本。工具拒绝覆盖已有输出。生成清单和打包 Windows 成品图需 Python 3.9+。校样、Mac 规范化导出和 Mac 源码接入另需 macOS 及 Apple Command Line Tools 或 Xcode。

## 从空白开始

```sh
P="$SKILL/scripts/paw.py"
python3 "$P" new 云朵 --name 云朵 --credit '小林的原创角色，个人试用'
```

改成用户实际提供的名字和真实来源。来源未说明时可省略 `--credit`，默认会提示公开前核对。把 PNG 放在生成的 `云朵/` 内，与 `character.json` 同级。只需参考时，直接打开 [示例清单](../assets/example/character.json) 和 [校样](../assets/example/preview.png)。

- 清单中的 `name` 是系列名，`credit` 会随包公开，用简短的单行署名，勿填隐私信息。不要把角色设定、参考照片路径和模型提示词塞进署名。
- `roles` 含八个固定英文键，每个键对应同名 PNG。用 `title` 表达动作，`tip` 是两个 0–199 的整数。比如 `"Arrow": {"title": "抱箭头", "tip": [10, 10]}`。保持八个键，即使只画了一个场景也能出草稿。
- 将正方形边长 S 上的点击点 (u,v) 分别乘 200/S，取最接近的整数并限制在 0–199。例如 400 像素图中 (20,20) 对应 [10,10]。坐标基于整个透明画布左上角，勿从可见色块开始算。裁边、移动和旋转后重算。

## Windows 成品图包

在项目根目录的 PowerShell 中运行以下命令。已备好清单时跳过第一行创建命令。填写自己的系列名和署名。

```powershell
py -3 .agents\skills\zhuazhua-cursor\scripts\paw.py new 云朵 --name 云朵 --credit "小林的原创角色"
# 将八张透明正方形 PNG 放入云朵文件夹，再核对清单的点击位置
py -3 .agents\skills\zhuazhua-cursor\scripts\paw.py pack-win 云朵 --out 云朵-Windows.zip
```

`pack-win` 检查文件名、清单、PNG 文件结构与尺寸，直接打包八张成品图和清单。它保留 PNG 内的元数据，交付前先核对隐私和来源。它不生成校样，透明区域和实际图像解码由 App 导入时检查。用户只需自己试用时，直接选未压缩的清单即可。详细步骤见 [Windows 操作](use.md#windows)。

## Mac 校样与导出

```sh
# 一张或多张图就可以先看草稿
python3 "$P" proof 云朵 --draft --out 云朵-草稿.png
# 八张齐全后看完整校样，修图或改坐标后用新的输出名重试
python3 "$P" proof 云朵 --out 云朵-校样.png
python3 "$P" pack 云朵 --out 云朵-素材.zip
```

工具验证正方形、单帧 PNG、透明背景、可见面积、准星范围和缺图。接受正向 12–2048 像素、单图至多 16 MiB。素材按 sRGB 重新绘制后导出。缺图、全透明、无透明背景、坐标越界等会阻止正式导出。注意贴边、过小和准星附近没有可见像素的提醒。环心留空可能是合理的。

**逐张看输出。** 红色十字是检查标记。每格底部按 12、25、40 像素绘制浅色与深色对照，文本中档 20 像素。查看器会缩放整张校样，不能代替实机试用。工具无法自动判断手脚是否自然、图像是否相似或方向画反。透明点和边界警告要结合画面判断。

`pack` 输出八张完整光标、校样、清单和逐张导入说明。解压后按 [导入步骤](use.md) 使用。Mac 2.1 逐张导入图片。Windows 预览版可直接读解压后的 JSON。只需要一个光标时交付该 PNG 和它的点击坐标即可。要增加顶部独立系列时使用 [源码接入](integration.md)。
