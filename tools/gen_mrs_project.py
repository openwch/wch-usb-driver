#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""根据芯片系列生成 MRS 工程，输出到 mrs/<系列>/。

用法：python tools/gen_mrs_project.py ch32v4x7

生成结构：
    mrs/<系列>/SRC/                         芯片 sdk 完整副本
    mrs/<系列>/USB_Stack/wch-usb-driver/    驱动 include、src、port
    mrs/<系列>/USB_Stack/<类别>/<示例>/     MRS 工程（src、board、mrs 工程文件）

已存在的 mrs/<系列> 会被整体删除后重新生成。
"""

import argparse
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DRIVER_DIRS = ("include", "src", "port")
TEMPLATE_KEY = "mrs_project"


def supported_chips(makefile):
    text = makefile.read_text(encoding="utf-8")
    match = re.search(r"^SUPPORTED_CHIPS\s*:=((?:[^\n]*\\\n)*[^\n]*)", text, re.M)
    return set(re.findall(r"\w+", match.group(1))) if match else set()


def generate(series):
    chip_dir = ROOT / "chips" / series
    if not (chip_dir / "sdk").is_dir():
        sys.exit(f"error: chips/{series}/sdk not found")
    template_dir = chip_dir / "mrs"
    if not template_dir.is_dir():
        print(f"skip: chips/{series}/mrs not found")
        return

    out = ROOT / "mrs" / series
    if out.exists():
        shutil.rmtree(out)
    shutil.copytree(chip_dir / "sdk", out / "SRC")

    usb_stack = out / "USB_Stack"
    for name in DRIVER_DIRS:
        shutil.copytree(ROOT / name, usb_stack / "wch-usb-driver" / name)

    count = 0
    for makefile in sorted((ROOT / "examples").glob("*/*/makefile")):
        if not any((chip_dir / f"{chip}.mk").is_file() for chip in supported_chips(makefile)):
            continue
        example = makefile.parent
        proj = usb_stack / example.parent.name / example.name
        shutil.copytree(example / "src", proj / "src")
        shutil.copytree(chip_dir / "board", proj / "board")
        for template in template_dir.iterdir():
            if not template.is_file():
                continue
            content = template.read_bytes().replace(TEMPLATE_KEY.encode(), example.name.encode())
            (proj / template.name.replace(TEMPLATE_KEY, example.name)).write_bytes(content)
        count += 1

    print(f"generated {count} MRS projects in {out.relative_to(ROOT)}")


def main():
    parser = argparse.ArgumentParser(description="生成 MRS 工程")
    parser.add_argument("chip", help="芯片系列，例如 ch32v4x7")
    args = parser.parse_args()
    generate(args.chip)


if __name__ == "__main__":
    main()
