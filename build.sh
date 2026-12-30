#!/bin/bash
# Buduje oba programy i jeden instalator. ./build.sh program = same programy.
set -euo pipefail; cd "$(dirname "$0")"; mkdir -p dist/program; V=$(cat VERSION)
for p in src/main.cpp:src/app.rc pasek/src/base.h:pasek/src/app.rc; do grep -q "#define VER L\"$V\"" "${p%%:*}" && grep -q "\"FileVersion\",\"$V\"" "${p##*:}" || { echo "Niezgodna wersja: $p"; exit 1; }; done
CXX="x86_64-w64-mingw32-g++-posix -std=c++17 -O2 -Wall -Wextra -Wno-missing-field-initializers -Wno-misleading-indentation -municode -mwindows -static -Isrc"
python3 tools/teksty.py > dist/i18n.inc && mv dist/i18n.inc src/i18n.inc
python3 pasek/tools/teksty.py > dist/i18n.inc && mv dist/i18n.inc pasek/src/i18n.inc
x86_64-w64-mingw32-windres -c 65001 -I src src/app.rc -O coff -o dist/app.res
x86_64-w64-mingw32-windres -c 65001 -I pasek/src pasek/src/app.rc -O coff -o dist/pasek.res
$CXX src/main.cpp dist/app.res -o dist/program/MenuStart.exe -lgdiplus -lgdi32 -lmsimg32 -lcomctl32 -lshlwapi -lole32 -loleaut32 -luuid -ldwmapi -lpowrprof -lshell32 -luser32 -ladvapi32 -lwinhttp -lwinmm -s
$CXX pasek/src/main.cpp dist/pasek.res -o dist/program/PasekZadan.exe -lgdiplus -lgdi32 -lole32 -loleaut32 -luuid -lwinhttp -lshlwapi -ldwmapi -lpropsys -lversion -lsetupapi -liphlpapi -lws2_32 -lwbemuuid -lcrypt32 -lwinmm -s
rm dist/app.res dist/pasek.res; [ "${1:-}" = program ] && exit 0
cp NOTICE.md dist/program/; (cd installer && makensis -V2 -DVERSION="$V" -DSRCDIR=../dist/program menustart.nsi)
(cd dist && sha256sum MenuStart-Windows.exe > SHA256SUMS.txt && cat SHA256SUMS.txt)
