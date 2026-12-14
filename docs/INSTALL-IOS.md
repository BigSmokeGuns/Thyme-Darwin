# Playing it on an iPhone or iPad

The `.ipa` is the whole game: the mod's APK and its OBB are inside it, so there is
nothing to copy onto the phone afterwards. What is *not* inside it is a signature for
your device, because that needs your certificate. Sideloadly, AltStore or Xcode add one
on the way in.

Needs iOS 15.5 or later, and a 64-bit device (anything from the iPhone 6s on).

## 1. Get the .ipa

From the repository's releases: `PvZ2-Thyme-1.0.thy-<version>-iOS.ipa`, about 900 MB, in
the same release as the version's Windows zip.

## 2. Sign and install it

Anything that signs an unsigned `.ipa` works. Sideloadly is the one with the fewest
steps on Windows:

1. Install [Sideloadly](https://sideloadly.io) and the Apple driver it asks for
   (Windows only), then plug the device in and tap **Trust**.
2. Drag the `.ipa` into Sideloadly, type your Apple ID in **Apple account**, press
   **Start**. With a free account Sideloadly makes the certificate itself; with a paid
   one, **Advanced Options** takes the `.p12` and its password.
3. On the device: **Settings > General > VPN & Device Management**, tap your Apple ID,
   **Trust**.

A free Apple ID signs for 7 days. When the app stops opening, sign it again: the saves
stay, they live in the app's container.

## 3. The first start

The port converts nothing ahead of time: the game's own code is already inside the
`.ipa`. The first start is still slower than the rest, because the runtime unpacks and
checks the game's data into the app's container (870 MB, a minute or two on a phone).
A black screen with nothing for two minutes is not normal; send the log.

Later starts are ordinary app launches.

## If it does not start

The log is the only thing worth sending. In order of convenience:

- **On the device**: **Settings > Privacy & Security > Analysis & Improvements >
  Analytics Data**, the newest file starting `PvZ2-Thyme-`. It is a crash report.
- **From a Mac**: open **Console**, pick the device, and filter on `PvZ2`. The app's own
  log lines start with `pvz2:` and `ld:`.
- **From Windows or Linux**: `idevicesyslog -m PvZ2` (libimobiledevice).

What to look for in it, in the order things go wrong:

| In the log | What it means |
|---|---|
| `ld: <lib>: unresolved import <name>` | the runtime lacks a function the game calls |
| `pvz2: ... cannot ...` | the driver gave up on the game's code |
| nothing at all | it died before the runtime started: the crash report is the only source |

Send the log, or the `.ips`, and the device model and iOS version.
