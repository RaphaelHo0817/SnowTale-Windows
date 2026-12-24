#!/bin/sh
set -eu
python -m ziglang rc /fo icon.res icon.rc
python -m ziglang cc -target x86_64-windows-gnu -O2 -fno-rtti -fno-exceptions -nostdinc++ -c gpu.cpp -o gpu.obj
python -m ziglang cc -target x86_64-windows-gnu -O2 -s -municode -Wl,--subsystem,windows main.c gpu.obj icon.res -ld2d1 -ld3d11 -ldxguid -lgdi32 -luser32 -lshell32 -lwinmm -ldwmapi -lcomdlg32 -ladvapi32 -lpsapi -o SnowTale.exe
