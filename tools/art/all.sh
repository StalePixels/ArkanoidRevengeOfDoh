#!/bin/sh
# Paints every picture, then writes the palettes and the masks. PYTHON has Pillow.
set -e
cd "$(dirname "$0")/../.."
: "${PYTHON:=python3}"
$PYTHON tools/art/sprites.py
$PYTHON tools/art/layer2.py
$PYTHON tools/art/loading.py
tools/masks.py palette sprites art/ball/normal.png
tools/masks.py palette bricks art/brick/lines.png
tools/masks.py palette boss art/boss/doh.png
tools/masks.py palette common art/font/letters.png
for n in 0 1 2 3 4; do tools/masks.py palette ground$n art/ground/g$n.png; done
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
tools/masks.py check
