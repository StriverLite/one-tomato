#!/usr/bin/env python3
"""把上游图标收缩到 Deepin 25 圆形图标规范尺寸（464/512 画布）。

上游 assets/icon/top.yzzi.tomato.svg（本仓库已改名为 com.striverlite.onetomato.svg） 的圆形底板外接框是 472（512 画布，四周留白 20），
比系统「设置」（preferences-system.svg，外接框 464、留白 24）大一圈。
本脚本保持全部图元、层次、渐变与投影不变，只在最外层套一个围绕画布中心的等比缩放，
把最终外接框收到 464，与 Deepin 25 圆形系统图标等大。

用法：
    python3 icons/adjust-icon.py [--in 输入.svg] [--out 输出.svg] [--target 464]
"""

import argparse
import io
import subprocess
import sys

from PIL import Image

CANVAS = 512

WRAPPER = '<g id="deepin-grid-fit" transform="translate({c},{c}) scale({k}) translate(-{c},-{c})">'


def measure_bbox(path: str):
    """用 rsvg 渲染后量取 alpha>128 的外接框。"""
    out = subprocess.run(
        ["rsvg-convert", "-w", str(CANVAS), "-h", str(CANVAS), path],
        capture_output=True, check=True,
    ).stdout
    image = Image.open(io.BytesIO(out)).convert("RGBA")
    alpha = image.split()[3]
    return alpha.point(lambda v: 255 if v > 128 else 0).getbbox()


def with_wrapper(svg_text: str, scale: float) -> str:
    """在 </defs> 之后、</svg> 之前插入等比缩放的包裹组。"""
    marker = "</defs>"
    start = svg_text.index(marker) + len(marker)
    end = svg_text.rindex("</svg>")
    wrapper = WRAPPER.format(c=CANVAS / 2, k=f"{scale:.6f}")
    return svg_text[:start] + "\n" + wrapper + svg_text[start:end] + "</g>\n" + svg_text[end:]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--in", dest="src", default="assets/icon/com.striverlite.onetomato.svg")
    parser.add_argument("--out", dest="dst", default="assets/icon/com.striverlite.onetomato.svg")
    parser.add_argument("--target", type=int, default=464)
    args = parser.parse_args()

    bbox = measure_bbox(args.src)
    width = bbox[2] - bbox[0]
    height = bbox[3] - bbox[1]
    if abs(width - height) > 2:
        print(f"!! 外接框不是正方形（{width}x{height}），请人工确认后再缩放", file=sys.stderr)
        return 1

    scale = args.target / max(width, height)
    text = open(args.src, encoding="utf-8").read()
    if "deepin-grid-fit" in text:
        print("!! 图标已经处理过，请勿重复缩放", file=sys.stderr)
        return 1

    open(args.dst, "w", encoding="utf-8").write(with_wrapper(text, scale))

    new_bbox = measure_bbox(args.dst)
    print(f"原外接框: {bbox} ({width}x{height})")
    print(f"缩放比例: {scale:.6f}")
    print(f"新外接框: {new_bbox} ({new_bbox[2]-new_bbox[0]}x{new_bbox[3]-new_bbox[1]})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
