<h1 align="center">Thyme-Darwin</h1>

<p align="center">
  <img src="title2.png" alt="PvZ2: Thyme on iPhone, iPad, Mac and Windows" width="100%">
</p>

<p align="center"><b>PvZ2: Thyme on iPhone, iPad, Mac and Windows.</b><br>No jailbreak, no JIT, no emulator.</p>

<p align="center">
  <a href="https://github.com/BigSmokeGuns/Thyme-AT"><img alt="Game version" src="https://img.shields.io/badge/PvZ2%20Thyme-1.0.thy-2ea44f"></a>
  <a href="https://github.com/BigSmokeGuns/Thyme-Darwin/actions/workflows/thyme.yml"><img alt="Build" src="https://img.shields.io/github/actions/workflow/status/BigSmokeGuns/Thyme-Darwin/thyme.yml?label=build"></a>
  <a href="https://github.com/BigSmokeGuns/Thyme-Darwin/blob/thyme-1.0.thy/LICENSE"><img alt="Licence" src="https://img.shields.io/badge/licence-GPL--2.0-8a3ffc"></a>
</p>

<p align="center">
The mod's Android code is converted into ordinary code for each system, so the game runs the way
any other app does: full screen, at your display's refresh rate, with sound and saves.
</p>

> **Status: it builds, it has not been played yet.** The Android libraries convert and link into
> an app, and the addresses the runtime holds into the game's code have been recovered for this
> build. Nothing here has been run on a device, so read every claim below as "this is the design",
> not "this works".

---

## What this is

[Thyme](https://github.com/BigSmokeGuns/Thyme-AT) is an Android mod of Plants vs. Zombies 2, built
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

## Play it

Every version's release holds both platforms' files, so pick a version and both are there.

**iPhone or iPad** (iOS 15.5 or later): download the `.ipa` from the release,
sign it with your own certificate in Sideloadly, AltStore or Xcode, and open it. The
game's files are inside the `.ipa`; nothing else has to be copied onto the device.
[docs/INSTALL-IOS.md](docs/INSTALL-IOS.md) has the steps, and what to send back if it
does not start.

**Windows on Intel or AMD** (64-bit): download the `-Windows-x64.zip` from the same
release, unpack it,
put your Thyme APK at `Game\pvz2.apk` and its OBB at
`Game\main.713.com.ea.game.pvz2_thy.obb` beside `PvZ2 Thyme.exe`, and run it. The first
start converts the game's code for your PC (a window shows how far it is, a few minutes
on a fast machine); every start after that opens at once. Windows on ARM uses the ARM64
program, which needs nothing converted and starts straight away.

## Status

| | |
|---|---|
| Converting the game's code | done, see the workflow log of the first green run |
| The 38 addresses the runtime holds | done: 36 by exact match, 2 by argument |
| iOS app | built on CI by `Thyme for iPhone, iPad and Mac` |
| Windows x64 program | built on CI by `Thyme for Windows`, smoke tested on a real Windows runner |
| Windows ARM64 program | built on CI, runs the game's code as it is |
| Running on a phone or tablet | **not yet tried** |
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
./build.sh --ios --apk <the APK> --obb <the OBB> --out out
```

## How it works, in one paragraph

`converter/aot-convert.py` reads the ARM64 ELF, keeps the code at its original offsets, moves the
data into a section of its own, translates the ELF's relocations into assembly for `ld64` so the
linker produces the rebase and bind information, and stubs the two registers that mean something
different on Apple's systems. What comes out is an ordinary arm64 dylib. `runtime/` is a small
operating system for it: a JNI without a Java VM, bionic's libc, EGL and OpenGL ES over ANGLE,
OpenSL ES for sound. The host app is thin.

## Limits

- iOS 15.5 or later, and the IPA has to be signed for your device with whatever you normally use.
- Saves from the Android version are not read. This port starts a new profile.
- The Windows program is ARM64 today. The x64 build translates the game's code on its first start,
  which takes a while.
- Game files are never in this repository and never will be. You need your own copy of the mod.

## Licence

GPL-2.0, because this is a derivative of Reflourished-Darwin, which is GPL-2.0. If you hand out a
build, hand out the source with it.

Plants vs. Zombies 2 and its assets belong to EA and PopCap. This project ships none of them.
