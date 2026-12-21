#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# Make the portable Windows zip for Thyme: the x86-64 program, ANGLE, the DLLs the
# program imports, the licence texts and a README. The game itself is not in the zip:
# the player puts their own APK and OBB in Game/ (the program copies the OBB where the
# game looks for it on its first start).
#
#   runtime/win/package-thyme.sh --exe "out/win-x64-portable/PvZ2 Thyme x64.exe" \
#       --x64-runtime out/win-x64-runtime --out out/win-release
#
# Options:
#   --exe FILE          the game-portable x64 program (required)
#   --settings-tool F   the settings program (default: "PvZ2 Thyme Settings.exe" beside --exe)
#   --angle DIR         libEGL.dll, libGLESv2.dll and d3dcompiler_47.dll
#                       (default prebuilt/win-x64; runtime/win/fetch-angle.sh x64)
#   --x64-runtime DIR   the other DLLs the program imports (libwinpthread-1.dll)
#   --out DIR           where the zip lands (default out/win-release)
set -e
H="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$H/../.." && pwd)"
VERSION="$(cat "$REPO/VERSION" 2>/dev/null || echo dev)"
GAME_JSON="$(ls "$REPO"/data/game-*.json | head -1)"
GAME_VERSION="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["version"])' "$GAME_JSON")"
EXE=""; TOOL=""; ANGLE="$REPO/prebuilt/win-x64"; X64_RUNTIME=""; OUT="$REPO/out/win-release"

while [ $# -gt 0 ]; do
    case "$1" in
    --exe) EXE="$2"; shift 2 ;;
    --settings-tool) TOOL="$2"; shift 2 ;;
    --angle) ANGLE="$2"; shift 2 ;;
    --x64-runtime) X64_RUNTIME="$2"; shift 2 ;;
    --out) OUT="$2"; shift 2 ;;
    -h|--help) sed -n '2,20p' "$0"; exit 0 ;;
    *) echo "unknown option $1" >&2; exit 2 ;;
    esac
done

[ -n "$EXE" ] || { echo "package-thyme: --exe is required" >&2; exit 2; }
[ -f "$EXE" ] || { echo "package-thyme: no program at $EXE" >&2; exit 2; }
[ -n "$TOOL" ] || TOOL="$(dirname "$EXE")/PvZ2 Thyme Settings.exe"
[ -f "$ANGLE/libEGL.dll" ] && [ -f "$ANGLE/libGLESv2.dll" ] || {
    echo "package-thyme: no libEGL.dll and libGLESv2.dll in $ANGLE (runtime/win/fetch-angle.sh x64)" >&2; exit 2; }

# The version before the platform, and the platform last: that is the shape
# scripts/release-notes.py reads a release's files by ("-Windows-x64.zip").
NAME="PvZ2-Thyme-$GAME_VERSION-$VERSION-Windows-x64"
WORK="$REPO/out/zip-work-thyme"
DIR="$WORK/x64"
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"

rm -rf "$DIR"
mkdir -p "$DIR/Game"

cp "$EXE" "$DIR/PvZ2 Thyme.exe"
if [ -f "$TOOL" ]; then
    cp "$TOOL" "$DIR/PvZ2 Thyme Settings.exe"
else
    echo "package-thyme: no settings program at $TOOL; the zip ships without it" >&2
fi
cp "$ANGLE"/*.dll "$DIR/" 2>/dev/null || true
[ -f "$ANGLE/LICENSE" ] && cp "$ANGLE/LICENSE" "$DIR/LICENSE-ANGLE.txt" || true
[ -n "$X64_RUNTIME" ] && cp "$X64_RUNTIME"/*.dll "$DIR/" 2>/dev/null || true
: > "$DIR/portable"

LIC="$DIR/licenses"
mkdir -p "$LIC"
cp "$REPO/LICENSE" "$LIC/PvZ2-Thyme.txt"
[ -f "$REPO/runtime/win/licenses/README.txt" ] && cp "$REPO/runtime/win/licenses/"*.txt "$LIC/" 2>/dev/null || true
[ -d "$REPO/runtime/win/licenses/x64" ] && cp "$REPO/runtime/win/licenses/x64/"*.txt "$LIC/" 2>/dev/null || true

cat > "$DIR/README.txt" <<EOF
PvZ2: Thyme Windows 版（便携版，64 位）
==========================================

这是游戏自己的 Android 代码，为你的电脑重新编译而成：不是模拟器，不需要手机，
不需要 Android。运行 "PvZ2 Thyme.exe" 即可。

首次启动前，把游戏放进程序旁的 "Game" 文件夹：

  Game\\pvz2.apk                           Thyme APK（43 MB）
  Game\\main.713.com.ea.game.pvz2_thy.obb  它的 OBB（870 MB）

Game 里放任何 *.obb 都可以，只要是 Thyme 的 OBB：程序会把它复制到游戏寻找它的
位置。只复制一次，复制到本构建在程序旁生成的 "data" 文件夹（这正是那个名为
"portable" 的文件的作用：不向 %APPDATA% 写入任何内容）。

首次启动会把游戏代码翻译成这台电脑能运行的形式，需要几分钟，期间会有一个窗口
显示进度。之后每次启动都使用 data\\ 里保存好的翻译结果，像普通程序一样直接打开。
换一台电脑会为它自己再翻译一次。

可以期待什么：游戏在窗口中打开，按 F11 切换全屏。存档和 Android 版一样，
保存在 data\\ 里。

默认按键（每一个都可以在"设置"里改成你喜欢的）：
  1 2 3 4 Q W E R 5 T   种子包，从上到下
  S                     铲子
  Tab                   快进
  F                     植物食物
  Z X C                 关卡强化道具，从左到右
  Space                 收集阳光、金币、钻石和植物食物
  Esc                   暂停 / 继续（在其他界面返回）
  F11                   切换全屏
  Ctrl+,                设置：按键、窗口、声音
  Alt+F4                保存并退出（会先询问）

游戏旁的 "PvZ2 Thyme Settings.exe" 就是同一个设置窗口，可以单独打开而不用启动
游戏：在那里设置按键、把窗口锁定为你选择的大小（画面就一一对应绘制、不会被拉伸）、
调整抗锯齿强度（常规 → 画质，数值越高画面越平滑、越吃显卡，默认"自动"），
并写入 data\\settings.ini，游戏下次启动时会读取它。

这里没有任何来自 EA 的东西：程序不附带任何游戏文件，游戏资源是你自己的。负责
通过 Direct3D 11 绘图的 ANGLE，其许可条款见 LICENSE-ANGLE.txt。本程序采用
GPL-2.0；licenses 文件夹里有各许可文本，并注明了每个源码的出处。

日志：data\\pvz2.log，每次启动都会写入。如果游戏没能启动，这个文件会写明
它进行到了哪一步。
EOF

rm -f "$OUT/$NAME.zip"
(cd "$DIR" && zip -q -r -9 "$OUT/$NAME.zip" .)
echo "made $OUT/$NAME.zip"
ls -lh "$OUT/$NAME.zip"
