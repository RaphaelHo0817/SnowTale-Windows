$ErrorActionPreference = 'Stop'
python -m ziglang rc /fo icon.res icon.rc
if ($LASTEXITCODE -ne 0) { throw 'Resource compilation failed' }
python -m ziglang cc -target x86_64-windows-gnu -O2 -fno-rtti -fno-exceptions -nostdinc++ -c gpu.cpp -o gpu.obj
if ($LASTEXITCODE -ne 0) { throw 'GPU compilation failed' }
python -m ziglang cc -target x86_64-windows-gnu -O2 -s -municode '-Wl,--subsystem,windows' main.c gpu.obj icon.res -ld2d1 -ld3d11 -ldxguid -lgdi32 -luser32 -lshell32 -lwinmm -ldwmapi -lcomdlg32 -ladvapi32 -lpsapi -o SnowTale.exe
if ($LASTEXITCODE -ne 0) { throw 'Link failed' }
