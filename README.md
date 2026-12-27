# Thyme-Darwin

[简体中文](README.zh-CN.md)

![Game version](https://img.shields.io/badge/PvZ2%20Thyme-1.0.thy-2ea44f)

PvZ2 Thyme 1.0.thy for iPhone and iPad (iOS 15.5+) and Windows x64.

- Original mod authors: 某个Tony, 千亿_JK, 华人天下游
- Port: BigSmokeGuns
- Port version: 0.3.0
- Runtime foundation: [Reflourished-Darwin](https://github.com/oenderg/Reflourished-Darwin), with the later [LegendEX-Darwin](https://github.com/BigSmokeGuns/PvZ2LegendEX-Darwin) port at `e6ddd6a` as the reference.

**Status:** This branch is a fresh port. The APK and OBB hashes and native layout have been verified. Windows and iOS build and device validation are in progress.

## Install

Obtain your own Thyme 1.0.thy APK and OBB from the author's official QQ group or official announcement ([author's Bilibili page](https://space.bilibili.com/164579608)). Both packages are Slim.

1. **Windows:** extract the ZIP and use `PvZ2 Thyme Settings.exe` → Files to import the two files. Alternatively use `Game/pvz2.apk` and `Game/main.713.com.ea.game.pvz2_thy.obb`. Start `PvZ2 Thyme.exe`; the first launch recompiles the native game library. Saves and settings are kept in `data/` beside the programs.
2. **iPhone/iPad:** sign and install the IPA with your sideloading tool, then import the APK followed by the OBB. Alternatively use Files or Finder to put them in the app's Documents folder at `pvz2.apk` and `obb/main.713.com.ea.game.pvz2_thy.obb`.

The exact input sizes and SHA-256 are in [the game configuration](data/game-1.0.thy.json). Esc pauses, F11 toggles fullscreen and Ctrl+, opens Windows settings. Keyboard shortcuts can be edited in Settings.

## Build

Use GitHub Actions, or macOS with Xcode for the iOS build. Supply the exact Thyme 1.0.thy APK in the authorized `build-inputs` draft. Windows CI also uses the OBB for smoke testing.

```bash
./build.sh --ios --slim --apk PvZ2-Thyme-1.0.thy.apk
```

Windows cross-build: `runtime/win/build-x64-cross.sh game-portable`.

See [guest address evidence](docs/reports/f1-guest-map.md). The port is GPL-2.0; game assets are owned by EA and PopCap.