#!/bin/sh
# Rebuilds pose_tool.html from pose_tool.cpp and pose_tool.src.html. Only needed after changing
# those or the library. Needs Emscripten (em++) and ZGFX checked out next to the library.
set -e
cd "$(dirname "$0")"
L=../..
Z=${ZGFX:-$L/../ZGFX}
T=$(mktemp -d)
em++ -std=c++17 -O2 -I $L/test/stub -I $L/src -I "$Z/src" pose_tool.cpp $L/src/*.cpp $L/src/canvas/*.cpp \
  $(find "$Z/src" -name '*.cpp') -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=FaceEngine -sENVIRONMENT=web \
  -sFILESYSTEM=0 -sEXPORTED_RUNTIME_METHODS=HEAPF32,HEAPU8 -o "$T/engine.js"
python3 - "$T/engine.js" <<'P'
import sys
engine = open(sys.argv[1], encoding="utf-8").read()
assert "</script" not in engine
page = open("pose_tool.src.html", encoding="utf-8").read()
assert page.count("/*ENGINE*/") == 1
open("pose_tool.html", "w", encoding="utf-8", newline="\n").write(page.replace("/*ENGINE*/", engine))
P
rm -r "$T"
echo "pose_tool.html built"
