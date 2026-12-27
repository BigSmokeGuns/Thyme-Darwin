/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Thyme 1.0.thy, Android PvZ2 10.0.1. These values are tied to the libPVZ2.so
 * digest in data/game-1.0.thy.json. The relocation evidence lives in Thyme-AT
 * docs/reports/f1-guest-map.md. Other mods require a separate address map. */
#ifndef HUSK_TL_PVZ2_THYME_GUEST_H
#define HUSK_TL_PVZ2_THYME_GUEST_H

#define GUEST_CLIP_DRAW_POLYGON              0x17ddb6c
#define GUEST_DRAW_PRIMITIVES                0x17dd6f8
#define GUEST_SHOVEL_ON_MOUSE_DOWN           0x1412478
#define GUEST_LOW_MEMORY_WARNING             0x98310c
#define GUEST_BOARD_GETTER                   0xd2c330
#define GUEST_SEED_BANK                      0xae7f1c
#define GUEST_SEED_BANK_ITEM                 0x133b0e0
#define GUEST_UI_REGISTRY                    0x1563c38
#define GUEST_UI_REF_RESOLVE                 0x156c874
#define GUEST_UI_REF_IS_NULL                 0x1552114
#define GUEST_UI_REF_TYPE                    0x1552020
#define GUEST_UI_POOL                        0x156c04c
#define GUEST_UI_POOL_ITEM                   0x1566ca8
#define GUEST_UI_REF_RELEASE                 0x1551ffc
#define GUEST_CURSOR_RELEASE                 0x79efac
#define GUEST_SHOVEL_CURSOR_VTABLE           0x2629170
#define GUEST_ANY_PAUSED                     0x81dc50
#define GUEST_COLLECTABLE_ITERATOR           0x1222c40
#define GUEST_ITERATOR_HAS_NEXT              0x1563274
#define GUEST_ITERATOR_REFERENCE             0x156320c
#define GUEST_ITERATOR_NEXT                  0x1563258
#define GUEST_ITERATOR_DESTROY               0x15630a4
#define GUEST_COLLECT_REQUEST                0x68bc8c
#define GUEST_SUN_VALUE                      0x7988a4
#define GUEST_SUN_VTABLE                     0x24e1078
#define GUEST_COIN_VTABLE                    0x2508048
#define GUEST_GEM_VTABLE                     0x24e5c38
#define GUEST_PLANTFOOD_VTABLE               0x2571a38
#define GUEST_SPROUT_VTABLE                  0x2625f10
#define GUEST_FAST_FORWARD_VTABLE            0x26028b0
#define GUEST_FAST_FORWARD_TOGGLE            0x88
#define GUEST_FAST_FORWARD_STATE             0x19a
#define GUEST_PAUSE_DIALOG_VTABLE            0x260ca70
#define GUEST_FIND_WIDGET                    0x5f9b70
#define GUEST_ANCHORED_RECT                  0x5fc7b4
#define GUEST_DRIVER_GLOBAL                  0x26fb488    /* the driver's own global */
#define GUEST_ORIENTATION_CACHE              0x26ab6b8    /* the orientation the guest believes in */
#define GUEST_SET_WIDTH_HEIGHT               0x981efc     /* LawnApp::SetWidthHeight(app, height) */
#define GUEST_BOARD_PAUSE_REGISTRY          0x6d0

#endif
