#!/usr/bin/env python3
"""Offline pack builder for Zhuazhua Cursor. No app launch or preference writes."""
import argparse
import json
import os
from pathlib import Path
import platform
import subprocess
import struct
import zlib
import sys
import tempfile
import unicodedata
import zipfile

# UI order here. Source order differs and is explicit in stage.py.
SCENES = [
    ("Arrow", "普通指针", "抱箭头", 10, 10),
    ("Text", "文本选择", "探头读字", 44, 100),
    ("Finger", "链接指针", "碰一碰", 36, 42),
    ("Busy", "忙碌等待", "打个盹", 100, 100),
    ("Horizontal", "左右缩放", "趴在横杆", 100, 148),
    ("Vertical", "上下缩放", "爬竖杆", 46, 100),
    ("Diagonal", "斜向缩放 ↘", "滑下去", 74, 126),
    ("Mirror", "斜向缩放 ↗", "往上爬", 126, 126),
]
ROOT = Path(__file__).resolve().parent

def label(v, size):
    if not isinstance(v, str) or not v.strip() or len(v) > size or any(
            unicodedata.category(c).startswith("C") or c in "\u2028\u2029" for c in v):
        raise ValueError(f"请用 1–{size} 个可见字符填写名称、署名或动作")
    return v.strip()

def fresh(p):
    if p.exists() or p.is_symlink():
        raise ValueError(f"目标已存在，请换个新路径以保留原文件：{p}")

def init(folder, name, credit):
    fresh(folder)
    data = dict(name=label(name, 24), credit=label(credit, 160),
                roles={r: dict(title=t, tip=[x, y]) for r, _, t, x, y in SCENES})
    folder.mkdir(parents=True)
    (folder / "character.json").write_text(encode(data), encoding="utf-8")
    print("请按文件名放入完整透明光标，核对 character.json 内的动作名和 200 格点击坐标。")
    print("  ".join(r+".png" for r, *_ in SCENES))

def encode(d):
    return json.dumps(d, ensure_ascii=False, indent=2)+"\n"

def read_pack(folder, draft):
    path = folder / "character.json"
    if path.is_symlink() or path.stat().st_size > 65536:
        raise ValueError("清单须是小于 64 KiB 的普通 JSON 文件")
    def unique(pairs):
        d = dict(pairs)
        if len(d) != len(pairs):
            raise ValueError("清单含重复键")
        return d
    src = json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique)
    if not isinstance(src, dict) or not isinstance(src.get("roles"), dict):
        raise ValueError("缺少角色清单。请先运行 new")
    if set(src["roles"]) != {r for r, *_ in SCENES}:
        raise ValueError("roles 必须包含八个标准场景，请对照示例")
    data = dict(name=label(src["name"], 24), credit=label(src["credit"], 160), roles={})
    missing = []
    for r, scene, *_ in SCENES:
        entry = src["roles"][r]
        tip = entry["tip"]
        if not isinstance(tip, list) or len(tip)!=2 or not all(type(i) is int and 0<=i<=199 for i in tip):
            raise ValueError(f"{r}.tip 应为 [x, y]，取 0–199 的整数")
        data["roles"][r] = dict(title=label(entry["title"], 20), tip=tip)
        p = folder / (r+".png")
        if p.is_symlink():
            raise ValueError(f"不能使用链接：{p}")
        if not p.is_file():
            missing.append(p.name)
        elif p.stat().st_size > 16*1024*1024:
            raise ValueError(f"{p.name} 超过 16 MiB，先导出小尺寸光标")
    if missing and (not draft or len(missing)==8):
        raise ValueError("缺少 " + ", ".join(missing))
    if missing:
        print("草稿未包含 " + ", ".join(missing))
    return data

def render(folder, data, temp):
    if platform.system() != "Darwin":
        raise ValueError("校样工具需要 Mac 和 Apple Command Line Tools。其他平台可以生成清单或查看随包的样图")
    sdk = Path(os.getenv("SDKROOT") or subprocess.check_output(
        ["xcrun", "--sdk", "macosx", "--show-sdk-path"], text=True).strip())
    alt = sdk.with_name("MacOSX26.5.sdk")
    if sdk.name=="MacOSX27.0.sdk" and alt.is_dir():
        sdk=alt
    exe=temp/"proof"
    cmd=["xcrun","clang","-isysroot",str(sdk),"-Oz","-fobjc-arc",str(ROOT/"Proof.m"),"-o",str(exe)]
    for f in ("Foundation","CoreGraphics","ImageIO","CoreText"):
        cmd.extend(["-framework",f])
    subprocess.run(cmd,check=True)
    tasks = [[r,s,data["roles"][r]["title"],*data["roles"][r]["tip"]] for r,s,*_ in SCENES]
    (temp/"render.json").write_text(encode([data["name"], tasks]),encoding="utf-8")
    subprocess.run([str(exe),str(folder.resolve()),str(temp)], check=True)
    return temp/"preview.png"

def pack_windows(folder, data, path):
    """Package finished PNGs as-is, without a Mac graphics toolchain."""
    images = {}
    for r, *_ in SCENES:
        name = r + ".png"
        raw = (folder / name).read_bytes()
        if len(raw) < 45 or not raw.startswith(b"\x89PNG\r\n\x1a\n"):
            raise ValueError(f"{name} 不是 PNG")
        w, h = struct.unpack_from(">II", raw, 16)
        if w != h or not 1 <= w <= 4096:
            raise ValueError(f"{name} 需要正方形画布，边长最高 4096 像素")
        at, pixels, end, alpha = 8, False, False, raw[25] in (4, 6)
        while at + 12 <= len(raw):
            n, kind = struct.unpack_from(">I4s", raw, at)
            tail = at + 8 + n
            if (tail + 4 > len(raw) or
                    zlib.crc32(raw[at+4:tail]) != struct.unpack_from(">I", raw, tail)[0] or
                    (at == 8 and (kind != b"IHDR" or n != 13)) or
                    (at != 8 and kind == b"IHDR") or kind == b"acTL"):
                raise ValueError(f"{name} 需要有效的单帧 PNG")
            at = tail + 4
            alpha |= kind == b"tRNS"
            pixels |= kind == b"IDAT" and n > 0
            if kind == b"IEND":
                end = n == 0 and at == len(raw)
                break
        if not (end and pixels and alpha):
            raise ValueError(f"{name} 需要完整的透明 PNG")
        images[name] = raw
    with zipfile.ZipFile(path, "x", compression=zipfile.ZIP_DEFLATED) as archive:
        archive.writestr("character.json", encode(data))
        for name, raw in images.items():
            archive.writestr(name, raw)
    print("已打包八张原样 PNG 和清单。请核对图片元数据，解压后在 Windows 版用「导入系列」选择 character.json。")

def write_pack(path, data, temp):
    guide = [data["name"]+"  ·  爪爪光标",data["credit"],"",
        "Windows 预览版可直接点「导入系列」，选择解压后的 character.json。",
        "Mac 版在顶部选要自定义的系列。左侧逐个选择场景，导入对应 PNG，按下列位置拖动准星，再点「使用图片」。",
        "坐标以 200 × 200 方格左上角为原点，向右、向下递增。请将 character.json 与八张 PNG 放在同一目录。",
        "每个系列的每个场景保留一张导入图。替换前另存需要的旧图。",""]
    for r,s,*_ in SCENES:
        entry=data["roles"][r]
        guide.append(f'{s}　{r}.png　{entry["title"]}　{entry["tip"]}')
    with zipfile.ZipFile(path, "x", compression=zipfile.ZIP_DEFLATED) as z:
        z.writestr("使用说明.txt","\n".join(guide)+"\n")
        z.writestr("character.json",encode(data))
        for name in ["preview.png"] + [r+".png" for r,*_ in SCENES]:
            z.write(temp/name, name)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    commands=parser.add_subparsers(dest="cmd",required=True)
    for k, helptext in [("new","创建八场景清单"),("proof","检查并输出校样"),("pack","生成逐张导入的素材包"),("pack-win","将成品图和清单打包给 Windows 版"),("stage","在独立源码副本中加入新系列")]:
        p=commands.add_parser(k,help=helptext)
        p.add_argument("folder",type=Path)
        if k=="new":
            p.add_argument("--name",required=True)
            p.add_argument("--credit",default="个人试用，公开前请核对素材来源")
        else:
            p.add_argument("--out",type=Path,required=True)
        if k=="proof":
            p.add_argument("--draft",action="store_true",help="允许部分 PNG 缺失")
        if k=="stage":
            p.add_argument("--source",type=Path,required=True)
    a=parser.parse_args()
    if a.cmd=="new":
        return init(a.folder,a.name,a.credit)
    fresh(a.out)
    if a.cmd in ("proof","pack") and a.out.suffix.lower()!={"proof":".png","pack":".zip"}[a.cmd]:
        raise ValueError("proof 输出 .png，pack 输出 .zip")
    data=read_pack(a.folder, getattr(a,"draft",False))
    if a.cmd == "pack-win":
        if a.out.suffix.lower() != ".zip":
            raise ValueError("pack-win 需要 .zip 输出路径")
        return pack_windows(a.folder, data, a.out)
    with tempfile.TemporaryDirectory(prefix="paw-") as scratch:
        temp=Path(scratch)
        image=render(a.folder,data,temp)
        if a.cmd=="stage":
            from stage import stage
            stage(a.source,a.out,data,temp)
        elif a.cmd=="proof":
            with a.out.open("xb") as stream:
                stream.write(image.read_bytes())
        else:
            write_pack(a.out,data,temp)
    print(f"完成  {a.out}")

if __name__=="__main__":
    sys.dont_write_bytecode=True
    try:
        main()
    except subprocess.CalledProcessError as e:
        sys.exit(f"未完成  {Path(e.cmd[0]).name} 返回 {e.returncode}，请检查上方提示")
    except (ValueError, KeyError, TypeError, OSError) as e:
        sys.exit(f"未完成  {e}")
