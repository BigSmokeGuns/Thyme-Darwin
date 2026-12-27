<h1 align="center">Thyme-Darwin</h1>

<p align="center"><a href="README.zh-CN.md">中文（简体）</a></p>

<p align="center">
  <img src="title2.png" alt="PvZ2: Thyme on iPhone, iPad, Mac and Windows" width="100%">
</p>

<p align="center"><b>PvZ2: Thyme on iPhone, iPad, Mac and Windows.</b><br>No jailbreak, no JIT, no emulator.</p>

<p align="center">
  <a href="https://github.com/BigSmokeGuns/Thyme-AT"><img alt="Game version" src="https://img.shields.io/badge/PvZ2%20Thyme-1.0.thy-2ea44f"></a>
  <a href="https://github.com/BigSmokeGuns/Thyme-Darwin/actions/workflows/thyme.yml"><img alt="Build" src="https://img.shields.io/github/actions/workflow/status/BigSmokeGuns/Thyme-Darwin/thyme.yml?label=build"></a>
  <a href="https://github.com/BigSmokeGuns/Thyme-Darwin/blob/thyme-0.1.0/LICENSE"><img alt="Licence" src="https://img.shields.io/badge/licence-GPL--2.0-8a3ffc"></a>
</p>

<p align="center">
The mod's Android code is converted into ordinary code for each system, so the game runs the way
any other app does: full screen, at your display's refresh rate, with sound and saves.
</p>

---

## What this is

[Thyme](https://github.com/BigSmokeGuns/Thyme-AT) is an Android mod of Plants vs. Zombies 2, made by **某个Tony，千亿_JK，华人天下游**, built
on the international 10.0.1 release. This is that mod, ported to Apple's systems and to Windows.

It is a fork of [Reflourished-Darwin](https://github.com/oenderg/Reflourished-Darwin) by oenderg,
which does the same for a different mod and did the hard part first: turning an Android `.so` into
a Mach-O library iOS will load, and a runtime that answers the game's Java and OpenGL ES calls
without a Java VM. See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

### Where Thyme differs, and what that changed here

| | Reflourished | Thyme |
|---|---|---|
| The mod's code | a separate `libRFLib.so`, hooked into the game at start-up | patched straight into the game's own `libPVZ2.so` |
| Hooks | 452 of them, baked into the library at build time | none: the patched code is already in the text |
| Content delivery | a CDN archive the app downloads | everything is inside the OBB |
| Base game | a 2022 build of 10.x, compiled 2022-01-05 | 10.0.1, compiled 2022-05-13 |

So this port loads one library instead of two, bakes no hooks, and has no CDN:
`data/game-1.0.thy.json` describes exactly that. The runtime that drives the game is the same,
except that the 38 addresses it holds into the game's code had to be found again for this build.
That work lives in [Thyme-AT](https://github.com/BigSmokeGuns/Thyme-AT): `tools/relocate`, with the
evidence for every address in `docs/reports/f1-guest-map.md` there.

## Status

**0.3.0 is under development.** Windows and iOS are being rebuilt from the same source revision. The following results describe previous releases; the new builds require smoke and device acceptance.

| | |
|---|---|
| Converting the game's code | done, see the workflow log of the first green run |
| The 38 addresses the runtime holds | done: 36 by exact match, 2 by argument |
| iOS app | built on CI by `Thyme for iPhone, iPad and Mac`, with no game inside; import your own APK and OBB on first launch |
| Windows program | x64 portable build, built and smoke-tested on CI; the first start translates the game's code on your PC |
| Running on a device | playable on Windows; full iOS device testing is still in progress |
| Content, saves, frame rate | not yet measured |

## Build it yourself

The build wants macOS with Xcode: the converter links against the iOS SDK, and the Windows program
is cross-built with llvm-mingw. GitHub's macOS runners have both, so the workflow is the normal way
to build.

1. Fork this repository.
2. Put the game files in a **draft release** of your fork, named `build-inputs`:
   - `PvZ2-Thyme-1.0.thy.apk`, the Thyme 1.0.thy APK (43 MB)
   - `main.713.com.ea.game.pvz2_thy.obb`, its OBB (870 MB)
3. Run `Thyme for iPhone, iPad and Mac`. The run reads the two files with its own token, checks
   their SHA-256 against `data/game-1.0.thy.json`, and keeps nothing.

A draft release keeps the game out of the repository and out of the build's history. If you would
rather paste links (a direct URL, Google Drive or MEGA), pick `links` as the run's source instead.

On a Mac you already own, the same thing without the workflow:

```sh
./build.sh --ios --slim --apk <the APK> --obb <the OBB> --out out
```

`--slim` makes an .ipa with no game in it: about 60 MB. Install it, then bring your own APK and OBB,
exactly as the Windows zip asks.

## Installing the game

> This project ships no game files. You need to get the Thyme APK and OBB yourself from the official Thyme community.

### Step 1: download the game files from the official QQ group or Discord

1. Join the official **Thyme QQ group** and download the Thyme APK and OBB from its group files (群文件). If you do not have the group number 687354617 or invite link, check the mod author **某个Tony**'s Bilibili page <https://space.bilibili.com/164579608> or the community announcements for the current entry.
2. Or join the official Discord: [PvZ2: Thyme Official Server](https://discord.gg/3ZQkWzqVU3) and download the same two files from its resources or downloads channel.

You need two files:

- **Thyme APK** (about 43 MB), for example `PvZ2-Thyme-1.0.thy.apk`. The APK filename can be different; the Windows settings tool renames it while importing.
- **Thyme OBB** (about 870 MB). Its filename must be `main.713.com.ea.game.pvz2_thy.obb`.

Both files must match **Thyme 1.0.thy** (international 10.0.1, versionCode 713), which this port is built for. If the version or filenames in the group files look different, make sure the APK and OBB belong together.

### Step 2: install on Windows

1. Download the latest Windows x64 portable zip (`PvZ2-Thyme-1.0.thy-<version>-Windows-x64.zip`) from [Releases](https://github.com/BigSmokeGuns/Thyme-Darwin/releases) and unpack it anywhere.
2. Put the APK and OBB from Step 1 into the `Game` folder beside the program, or open `PvZ2 Thyme Settings.exe`, go to 文件 (Files) → 导入游戏文件, and pick the APK and OBB. The program renames them to `pvz2.apk` and `main.713.com.ea.game.pvz2_thy.obb` in `Game`; the original filenames do not matter.
3. Run `PvZ2 Thyme.exe`. The first start translates the game's code for your PC and takes a moment; later starts open at once.
4. Default keys: `1 2 3 4 Q W E R 5 T` pick seed packets, `S` shovel, `Tab` fast-forward, `F` plant food, `Z X C` power-ups, `Space` collect sun, `Esc` pause/resume, `F11` full screen, `Ctrl+,` settings. Every key can be changed in Settings.
5. Saves live in `data\`. The Files page of the settings tool shows and opens the save folder (the save file is `data\...\No_Backup\pp.dat`) and imports or exports `pp.dat`. Keep `data\` when updating to keep your saves.

### Step 3: install on iPhone and iPad

1. Download an `.ipa` from [Releases](https://github.com/BigSmokeGuns/Thyme-Darwin/releases) (pick the newest release that includes an `.ipa`; some Windows-only releases do not have one).
2. Install it with SideStore, AltStore, Sideloadly or LiveContainer and sign it for your device (iOS 15.5 or later).
3. Open the app. It walks you through importing your own copy of the mod with the system file picker: pick the APK from Step 1 first, then the OBB. Each file is checked against the SHA-256 the build was made for; a wrong file is refused.
4. The game starts once both files are in place. You can also drop the files in yourself through the Files app or Finder (`UIFileSharingEnabled` is on): `Documents/pvz2.apk` and `Documents/obb/main.713.com.ea.game.pvz2_thy.obb`.

## How it works, in one paragraph

`converter/aot-convert.py` reads the ARM64 ELF, keeps the code at its original offsets, moves the
data into a section of its own, translates the ELF's relocations into assembly for `ld64` so the
linker produces the rebase and bind information, and stubs the two registers that mean something
different on Apple's systems. What comes out is an ordinary arm64 dylib. `runtime/` is a small
operating system for it: a JNI without a Java VM, bionic's libc, EGL and OpenGL ES over ANGLE,
OpenSL ES for sound. The host app is thin.

## Limits

- iOS 15.5 or later, and the IPA has to be signed for your device with whatever you normally use.
- The .ipa ships no game: you bring your own APK and OBB (see "Installing the game").
- This save may not be fully compatible with the Android version. Starting a new game is recommended.
- The Windows build is x64 and portable; its first start translates the game's code on your PC,
  which takes a while.
- Game files are never in this repository and never will be. You need your own copy of the mod.

## Licence

GPL-2.0, because this is a derivative of Reflourished-Darwin, which is GPL-2.0. If you hand out a
build, hand out the source with it.

Plants vs. Zombies 2 and its assets belong to EA and PopCap. This project ships none of them.
