#!/bin/bash
# Buduje program i instalator Windows. Wymaga: g++-mingw-w64-x86-64-posix, nsis.
set -euo pipefail; cd "$(dirname "$0")"; V=$(cat VERSION); rm -rf dist; mkdir -p dist/program
grep -q "#define VER L\"$V\"" src/main.cpp && grep -q "\"FileVersion\",\"$V\"" src/app.rc || { echo "Niezgodna wersja"; exit 1; }
python3 tools/teksty.py > dist/i18n.inc && mv dist/i18n.inc src/i18n.inc
x86_64-w64-mingw32-windres -I src src/app.rc -O coff -o dist/app.res
x86_64-w64-mingw32-g++-posix -std=c++17 -O2 -Wall -Wextra -Wno-missing-field-initializers -Wno-misleading-indentation -municode -mwindows -static src/main.cpp dist/app.res -o dist/program/MenuStart.exe -lgdiplus -lgdi32 -lmsimg32 -lcomctl32 -lshlwapi -lole32 -loleaut32 -luuid -ldwmapi -lpowrprof -lshell32 -luser32 -ladvapi32 -lwinhttp -lwinmm -s
cp NOTICE.md dist/program/; rm dist/app.res
(cd installer && makensis -V2 -DVERSION="$V" -DSRCDIR=../dist/program menustart.nsi)
(cd dist && sha256sum MenuStart-Windows.exe > SHA256SUMS.txt && cat SHA256SUMS.txt)
