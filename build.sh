#!/usr/bin/env bash
set -euo pipefail

echo "[1/3] Compiling LZHUF tools..."
g++ -O2 -o tools/lzhuf_blob tools/lzhuf_blob.cpp
g++ -O2 -o tools/lzhuf_tool tools/lzhuf_tool.cpp

if [ ! -f orig/PEACH.EXE ] || [ ! -f orig/PEACH.PC ] || [ ! -f orig/PEACH.DAT ]; then
  echo "Place original PEACH.EXE, PEACH.PC, PEACH.DAT in ./orig/ before building."
  exit 1
fi

echo "[2/3] Building English Edition v1.9..."
python3 tools/patch_exe_level1.py --lang en --orig-dir orig --out-dir build/English_v1.9 --font assets/font_vi.ttf --lzhuf tools/lzhuf_blob

echo "[3/3] Building Vietnamese Edition v1.9..."
python3 tools/patch_exe_level1.py --lang vi --orig-dir orig --out-dir build/Vietnamese_v1.9 --font assets/font_vi.ttf --lzhuf tools/lzhuf_blob --pc-override releases/Vietnamese_v1.9/PEACH.PC

echo "Done! Outputs in build/English_v1.9 and build/Vietnamese_v1.9"
