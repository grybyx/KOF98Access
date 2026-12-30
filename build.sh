#!/bin/sh
# KOF98Access bauen: XInput1_4.dll (64 Bit, MinGW-w64 x86_64), KOF98AccessSpeech.exe (Go 386, SAPI),
# KOF98AccessSpeech64.exe (Go amd64, Prism fuer OneCore und Screenreader), KOF98AccessScene.exe (C#, Szenenbeschreibung).
# Umgebungsvariablen: OUT (Ausgabe, Standard ./build), CXX (Standard x86_64-w64-mingw32-g++), GO (Standard go)
set -e
ROOT="$(cd "$(dirname "$0")" && pwd)"
OUT="${OUT:-$ROOT/build}"
CXX="${CXX:-x86_64-w64-mingw32-g++}"
GO="${GO:-go}"
SRC="$ROOT/src/dll"
mkdir -p "$OUT/obj"
FLAGS="-std=c++17 -O2 -fno-exceptions -fno-rtti -Wall -Wno-unused-function -Wno-unused-variable -Wno-missing-braces -Wno-class-memaccess -Wno-format -Wno-misleading-indentation"
OBJS=""
for f in rt core input speech duck menu names shell select fight fix controls scene game; do
  $CXX $FLAGS -c "$SRC/$f.cpp" -o "$OUT/obj/$f.o"
  OBJS="$OBJS $OUT/obj/$f.o"
done
$CXX -shared -o "$OUT/XInput1_4.dll" $OBJS "$SRC/xinput1_4.def" -static -static-libgcc -static-libstdc++ \
  -Wl,-Map,"$OUT/XInput1_4.map" -Wl,--image-base,0x6f000000 \
  -lole32 -luser32 -lshell32 -lkernel32 -ladvapi32 -luuid -lgdi32
( cd "$ROOT/src/speech" && GOOS=windows GOARCH=386 CGO_ENABLED=0 "$GO" build -trimpath -ldflags "-s -w -H windowsgui" -o "$OUT/KOF98AccessSpeech.exe" . )
( cd "$ROOT/src/speech" && GOOS=windows GOARCH=amd64 CGO_ENABLED=0 "$GO" build -trimpath -ldflags "-s -w -H windowsgui" -o "$OUT/KOF98AccessSpeech64.exe" . )
# Szenenbeschreibung: C#-Hilfsprogramm (.NET Framework 4, liegt jedem Windows 10/11 bei)
API="${MONO_API:-/usr/lib/mono/4.5-api}"
mcs -nologo -nostdlib -noconfig -target:exe -optimize+ -langversion:5 -warn:1 -codepage:utf8 -out:"$OUT/KOF98AccessScene.exe" \
  -r:"$API/mscorlib.dll" -r:"$API/System.dll" -r:"$API/System.Core.dll" -r:"$API/System.Drawing.dll" \
  -r:"$API/System.Web.Extensions.dll" -r:"$API/System.IO.Compression.dll" -r:"$API/System.IO.Compression.FileSystem.dll" \
  -recurse:"$ROOT/src/Scene/*.cs"
cp "$ROOT/src/Scene/catalog.json" "$OUT/catalog.json"
echo "Fertig: $OUT"
