@echo off
setlocal
echo [1/3] Compiling LZHUF tools (requires g++ in PATH)...
g++ -O2 -o tools\lzhuf_blob.exe tools\lzhuf_blob.cpp
if errorlevel 1 exit /b 1

if not exist orig\PEACH.EXE (
  echo Place original PEACH.EXE, PEACH.PC, PEACH.DAT in .\orig\ before building.
  exit /b 1
)

echo [2/3] Building English Edition v1.9...
python tools\patch_exe_level1.py --lang en --orig-dir orig --out-dir build\English_v1.9 --font assets\font_vi.ttf --lzhuf tools\lzhuf_blob.exe

echo [3/3] Building Vietnamese Edition v1.9...
python tools\patch_exe_level1.py --lang vi --orig-dir orig --out-dir build\Vietnamese_v1.9 --font assets\font_vi.ttf --lzhuf tools\lzhuf_blob.exe --pc-override releases\Vietnamese_v1.9\PEACH.PC

echo Done! Outputs in build\English_v1.9 and build\Vietnamese_v1.9
