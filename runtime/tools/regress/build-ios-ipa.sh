#!/bin/bash
# PvZ2 Thyme as an .ipa, with the game inside it and PvZ2 Thyme's icon.
#
#   tools/regress/build-ios-ipa.sh [out-dir]
#
# This is a thin layer over build-ios-app.sh: it works out where the game files and the
# icon are, and passes them on. The bundling, the icon and the signing all happen there,
# in that order, so the bundle is sealed exactly once.
#
#   GAME_APK   the Thyme .apk      (default: the one in the workspace)
#   GAME_OBB   the expansion file         (default: the main tar in /tmp; "none" for the slim
#              app, which downloads it on the first launch from OBB_URLS)
#   OBB_URLS, OBB_SHA256, OBB_SIZE   where the host downloads the expansion file from
#   OBB_NAME   its name (default: 1.5.0's, main.713.com.ea.game.pvz2_thy.obb)
#   SIGN_*     identity, provisioning profile, keychain: as for build-ios-app.sh
set -euo pipefail

R="$(cd "$(dirname "$0")/../.." && pwd)"
W="$(cd "$R/../../.." && pwd)"
OUT="${1:-$R/build/pvz2-ipa}"

GAME_APK="${GAME_APK-$W/user/PvZ2 Thyme 1.5.0.apk}"
GAME_OBB="${GAME_OBB:-/tmp/1.5.0.main.tar}"
export GAME_APK GAME_OBB

if [ -z "${ICON_PNG:-}" ]; then
    icon_dir="$OUT/icon"
    rm -rf "$icon_dir"; mkdir -p "$icon_dir"
    # The icon always comes out of the APK (its res/PVZ_Thyme.png): ICON_APK points at the
    # APK even for a slim app, which keeps the APK out of the bundle but still takes the
    # icon from it. Only when there is no APK at all does it fall back to the repository's
    # picture (docs/banner/icon.png).
    icon_apk="${ICON_APK:-$GAME_APK}"
    if [ -n "$icon_apk" ] && [ -f "$icon_apk" ]; then
        echo "==> taking PvZ2 Thyme's icon out of the apk"
        ICON_PNG="$icon_dir/icon.png"
        bash "$R/../scripts/app-icon.sh" "$icon_apk" "$ICON_PNG"
    elif [ -f "$R/../docs/banner/icon.png" ]; then
        echo "==> no APK: using the repository icon"
        ICON_PNG="$icon_dir/icon.png"
        cp "$R/../docs/banner/icon.png" "$ICON_PNG"
    else
        echo "==> no APK and no repository icon: the app has no icon"
        ICON_PNG=""
    fi
fi
export ICON_PNG

"$R/tools/regress/build-ios-app.sh" "$OUT"

if [ "${IOS_SIM:-0}" = 1 ]; then
    echo
    echo "install the simulator bundle directly:"
    echo "  xcrun simctl install booted \"${IOS_SIM_APP:-$OUT/PvZ2-Thyme-sim.app}\""
    exit 0
fi

echo
echo "install the bundle directly:"
echo "  xcrun devicectl device install app --device <udid> $OUT/PvZ2.app"
echo "or hand the ipa to a sideloader, which re-signs nested code and brings its own profile:"
echo "  $OUT/PvZ2.ipa"
