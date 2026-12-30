#!/bin/sh
# Paket bauen: PRISM=<entpacktes prism-windows-x64> ./package.sh <version>
set -e
V=$1; R=$(cd "$(dirname "$0")" && pwd); P=$R/dist/pkg; PR="${PRISM:-$R/thirdparty/prism}"
rm -rf "$P" && mkdir -p "$P/KOF98Access/licenses/prism"
cp "$R/build/XInput1_4.dll" "$P/"
cp "$R/build/KOF98AccessSpeech.exe" "$R/build/KOF98AccessSpeech64.exe" "$PR/dynamic/release/bin/prism.dll" \
  "$R/build/KOF98AccessScene.exe" "$R/build/catalog.json" "$P/KOF98Access/"
cp -r "$PR/LICENSES" "$PR/NOTICE" "$P/KOF98Access/licenses/prism/"
python3 - "$R" "$P" <<'PY'
import sys
R,P=sys.argv[1],sys.argv[2]
def w(src,dst,bom):
    s=open(src,encoding='utf-8-sig').read().replace('\r\n','\n').replace('\n','\r\n')
    open(dst,'w',encoding='utf-8-sig' if bom else 'utf-8',newline='').write(s)
for f in ['KOF98Access_README.txt']: w(R+'/dist_src/'+f,P+'/'+f,True)
w(R+'/LICENSE',P+'/KOF98Access/LICENSE.txt',False)
w(R+'/src/Scene/LICENSE',P+'/KOF98Access/licenses/AGPL-3.0.txt',False)
w(R+'/dist_src/THIRD_PARTY_NOTICES.txt',P+'/KOF98Access/THIRD_PARTY_NOTICES.txt',False)
s=open(R+'/dist_src/KOF98Access_Daten_sammeln.bat').read().replace('\r\n','\n').replace('\n','\r\n')
open(P+'/KOF98Access_Daten_sammeln.bat','w',newline='').write(s)
PY
mkdir -p "$R/dist"
cd "$P" && rm -f "$R/dist/KOF98Access_$V.zip" && zip -qr9 "$R/dist/KOF98Access_$V.zip" XInput1_4.dll KOF98Access_README.txt KOF98Access_Daten_sammeln.bat KOF98Access
cd "$R" && rm -f "dist/KOF98Access_${V}_Quellcode.zip" && zip -qr9 "dist/KOF98Access_${V}_Quellcode.zip" src build.sh package.sh dist_src LICENSE README.md THIRD_PARTY_NOTICES.md -x "*/__pycache__/*"
echo "Paket: dist/KOF98Access_$V.zip"
