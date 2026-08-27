#!/usr/bin/env python3
"""Apply STELLAR AI Touch UI V2 on top of 78/xiaozhi-esp32.

The script intentionally keeps hardware initialization untouched. It only:
1) copies the STELLAR display files into main/display/stellar/
2) registers those sources in main/CMakeLists.txt
3) changes this one Waveshare board to instantiate StellarDisplay

It fails loudly if upstream structure changes, so GitHub Actions never produces a
mystery firmware with only half of the patch applied.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
from pathlib import Path

BOARD_REL = Path("main/boards/waveshare/esp32-s3-touch-lcd-3.5")


def copy_overlay(overlay: Path, source: Path) -> None:
    if not overlay.is_dir():
        raise SystemExit(f"Overlay directory not found: {overlay}")
    for item in overlay.rglob("*"):
        if item.is_dir():
            continue
        rel = item.relative_to(overlay)
        dst = source / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(item, dst)
        print(f"[copy] {rel}")


def patch_cmake(source: Path) -> None:
    path = source / "main/CMakeLists.txt"
    text = path.read_text(encoding="utf-8")

    additions = [
        '            "display/stellar/stellar_display.cc"',
        '            "display/stellar/stellar_avatar.c"',
    ]
    if all(line in text for line in additions):
        print("[ok] CMake already contains STELLAR sources")
        return

    needle = '            "display/lcd_display.cc"'
    if needle not in text:
        raise SystemExit(
            "Upstream main/CMakeLists.txt changed: display/lcd_display.cc anchor not found. "
            "Stop here instead of building an incomplete firmware."
        )

    insertion = needle + "\n" + "\n".join(additions)
    text = text.replace(needle, insertion, 1)
    path.write_text(text, encoding="utf-8")
    print("[patch] main/CMakeLists.txt")


def patch_board(source: Path) -> None:
    board_file = source / BOARD_REL / "esp32-s3-touch-lcd-3.5.cc"
    if not board_file.exists():
        raise SystemExit(f"Expected xiaozhi board file not found: {board_file}")

    text = board_file.read_text(encoding="utf-8")

    include_line = '#include "display/stellar/stellar_display.h"'
    if include_line not in text:
        anchor = '#include "display/lcd_display.h"'
        if anchor not in text:
            raise SystemExit("Board source changed: lcd_display include anchor not found")
        text = text.replace(anchor, anchor + "\n" + include_line, 1)
        print("[patch] board include -> StellarDisplay")

    # Replace only this board's display class. LCD/touch setup remains exactly upstream.
    pattern = re.compile(r"display_\s*=\s*new\s+SpiLcdDisplay\s*\(")
    if "new StellarDisplay(" not in text:
        text, count = pattern.subn("display_ = new StellarDisplay(", text, count=1)
        if count != 1:
            raise SystemExit(
                "Board source changed: expected exactly one 'new SpiLcdDisplay(' constructor"
            )
        print("[patch] SpiLcdDisplay -> StellarDisplay")

    board_file.write_text(text, encoding="utf-8")


def validate_board_config(source: Path) -> None:
    path = source / BOARD_REL / "config.json"
    data = json.loads(path.read_text(encoding="utf-8"))
    builds = data.get("builds", [])
    target = None
    for build in builds:
        if build.get("name") == "esp32-s3-touch-lcd-3.5":
            target = build
            break
    if target is None:
        raise SystemExit("xiaozhi board config no longer contains build name esp32-s3-touch-lcd-3.5")

    options = target.get("sdkconfig_append", [])
    if "CONFIG_USE_WECHAT_MESSAGE_STYLE=y" not in options:
        raise SystemExit(
            "This V2 expects xiaozhi WeChat message style for the scrollable chat page, "
            "but current upstream board config no longer enables it."
        )
    print("[ok] WeChat message style enabled")


def validate_result(source: Path) -> None:
    expected = [
        source / "main/display/stellar/stellar_display.h",
        source / "main/display/stellar/stellar_display.cc",
        source / "main/display/stellar/stellar_avatar.h",
        source / "main/display/stellar/stellar_avatar.c",
    ]
    missing = [str(p) for p in expected if not p.exists()]
    if missing:
        raise SystemExit("Missing overlay output:\n" + "\n".join(missing))

    stellar_text = (source / "main/display/stellar/stellar_display.cc").read_text(encoding="utf-8")
    if re.search(r"(?m)^\s*lv_obj_set_style_text_font\s*\(", stellar_text):
        raise SystemExit(
            "V2 safety check failed: custom STELLAR labels must not pin a raw runtime font pointer"
        )
    if "星语伴侣" not in stellar_text or "今日提醒" not in stellar_text:
        raise SystemExit("V2 safety check failed: expected Chinese dashboard labels are missing")

    board_text = (source / BOARD_REL / "esp32-s3-touch-lcd-3.5.cc").read_text(encoding="utf-8")
    if "new StellarDisplay(" not in board_text:
        raise SystemExit("Validation failed: board is not using StellarDisplay")

    print("[done] STELLAR AI Touch UI V2 patch applied successfully")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", required=True, type=Path, help="xiaozhi-esp32 source directory")
    parser.add_argument("--overlay", required=True, type=Path, help="STELLAR overlay directory")
    args = parser.parse_args()

    source = args.source.resolve()
    overlay = args.overlay.resolve()
    if not (source / "main" / "CMakeLists.txt").exists():
        raise SystemExit(f"Not a xiaozhi-esp32 checkout: {source}")

    copy_overlay(overlay, source)
    patch_cmake(source)
    patch_board(source)
    validate_board_config(source)
    validate_result(source)


if __name__ == "__main__":
    main()
