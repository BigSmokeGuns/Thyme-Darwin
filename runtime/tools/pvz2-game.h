/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * The one place the game this port hosts is named: the package, the OBB, the
 * program's title. Generated from data/game-1.0.thy.json by
 * scripts/gen-game-header.py; scripts/check-repo.sh fails when the two differ.
 *
 * Every file that used to spell "com.ea.game.pvz2_rfl" or
 * "main.675.com.ea.game.pvz2_rfl.obb" now reads these, so a new game version
 * changes the JSON, this header, and nothing else.
 */
#ifndef PVZ2_GAME_H
#define PVZ2_GAME_H

/* data/game-1.0.thy.json */
#define PVZ2_GAME_VERSION "1.0.thy"
#define PVZ2_GAME_NAME "Thyme"

#define PVZ2_PKG "com.ea.game.pvz2_thy"
#define PVZ2_APP_NAME "PvZ2 Thyme"
#define PVZ2_APP_NAME_W L"PvZ2 Thyme"
#define PVZ2_APP_EXE "PvZ2 Thyme"

/* What the game is told it runs inside: the APK's manifest. */
#define PVZ2_GAME_VERSION_CODE 713
#define PVZ2_GAME_VERSION_NAME "1.0.thy"

/* The game's data, as the Android build names it: versionCode 713. */
#define PVZ2_OBB_NAME "main.713.com.ea.game.pvz2_thy.obb"
#define PVZ2_OBB_SIZE 912113664LL
#define PVZ2_OBB_SHA256 "05e3ad5dadc9bbc288e1c6e3e9c0eb6c9c3e6eba9cf5e06a14737f0e253b61cc"

/* The APK the player imports: its size and sha256, checked before it runs, so a
 * wrong or truncated APK is refused instead of starting and failing later. */
#define PVZ2_APK_SIZE 45379753LL
#define PVZ2_APK_SHA256 "69ceb8f16c558605dab76c3e7a4109c940494290a869d1fdb17879be4915bc14"

/* Runtime CDN used by the guest, independent of any bundled archive. */
#define PVZ2_HAS_CDN 0
#define PVZ2_CDN_BASE ""

#endif
