#!/usr/bin/env python3
# Renders src/app/icons/CastCue.png (1024x1024) from the CastCue app icon
# SVG in resources/icons/castcue-icon-macos.svg (single source of truth).
# JUCE's CMake consumes the PNG via the JUCE_ICON_BIG target property and
# builds the platform icon itself. Requires a Chromium-based browser
# (Chrome or Edge) for the SVG rasterization.
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image

REPO = Path(__file__).resolve().parent.parent
SVG = REPO / "resources/icons/castcue-icon-macos.svg"
OUT = REPO / "resources/icons/CastCue.png"
BROWSERS = [
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    "/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge",
    "/Applications/Chromium.app/Contents/MacOS/Chromium",
    "/Applications/Brave Browser.app/Contents/MacOS/Brave Browser",
]


def rasterize(svg: Path, png: Path) -> None:
    browser = next((b for b in BROWSERS if Path(b).exists()), None)
    if browser is None:
        sys.exit("no Chromium-based browser found for SVG rasterization")

    # Transparent canvas so the plate's drop shadow keeps its alpha.
    subprocess.run([
        browser, "--headless=new", "--disable-gpu", "--hide-scrollbars",
        "--screenshot=" + str(png), "--window-size=1024,1024",
        "--default-background-color=00000000",
        "file://" + str(svg),
    ], check=True, capture_output=True)


def main() -> None:
    with tempfile.TemporaryDirectory() as tmp:
        raw = Path(tmp) / "raw.png"
        rasterize(SVG, raw)
        image = Image.open(raw).convert("RGBA")
        if image.size != (1024, 1024):
            image = image.resize((1024, 1024), Image.LANCZOS)
        OUT.parent.mkdir(parents=True, exist_ok=True)
        image.save(OUT)
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
