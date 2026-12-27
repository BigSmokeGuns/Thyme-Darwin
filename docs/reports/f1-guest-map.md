# Guest map: Thyme 1.0.thy `libPVZ2.so`

Reference: LegendEX 2.2 (local APK). Target: Thyme 1.0.thy (local APK). The prior reference address report is reproduced below because the full target comparison revalidates it.

- functions recovered from `.eh_frame`: ref 76209, guest 76209
- functions matched: **26506**
- anchors resolved: code-only 1, high 35, medium 2

| anchor | ref | guest | kind | evidence |
|---|---|---|---|---|
| `GUEST_CLIP_DRAW_POLYGON` | `0x17ddb6c` | `0x17ddb6c` | code | code 100%; high |
| `GUEST_DRAW_PRIMITIVES` | `0x17dd6f8` | `0x17dd6f8` | code | code 100%; high |
| `GUEST_SHOVEL_ON_MOUSE_DOWN` | `0x1412478` | `0x1412478` | code | code 100%; high |
| `GUEST_LOW_MEMORY_WARNING` | `0x98310c` | `0x98310c` | code | code 100%; high |
| `GUEST_BOARD_GETTER` | `0xd2c330` | `0xd2c330` | code | code 100%; high |
| `GUEST_SEED_BANK` | `0xae7f1c` | `0xae7f1c` | code | code 100%; high |
| `GUEST_SEED_BANK_ITEM` | `0x133b0e0` | `0x133b0e0` | code | code 100%; high |
| `GUEST_UI_REGISTRY` | `0x1563c38` | `0x1563c38` | code | code 100%; high |
| `GUEST_UI_REF_RESOLVE` | `0x156c874` | `0x156c874` | code | code 100%; high |
| `GUEST_UI_REF_IS_NULL` | `0x1552114` | `0x1552114` | code | code 100%; high |
| `GUEST_UI_REF_TYPE` | `0x1552020` | `0x1552020` | code | code 100%; high |
| `GUEST_UI_POOL` | `0x156c04c` | `0x156c04c` | code | code 100%; high |
| `GUEST_UI_POOL_ITEM` | `0x1566ca8` | `0x1566ca8` | code | code 100%; high |
| `GUEST_UI_REF_RELEASE` | `0x1551ffc` | `0x1551ffc` | code | code 100%; high |
| `GUEST_CURSOR_RELEASE` | `0x79efac` | `0x79efac` | code | code 100%; high |
| `GUEST_SHOVEL_CURSOR_VTABLE` | `0x2629170` | `0x2629170` | vtable | RTTI `12ShovelCursor`; vtable 4/4; high |
| `GUEST_ANY_PAUSED` | `0x81dc50` | `0x81dc50` | code | code 100%; high |
| `GUEST_COLLECTABLE_ITERATOR` | `0x1222c40` | `0x1222c40` | code | code 100%; high |
| `GUEST_ITERATOR_HAS_NEXT` | `0x1563274` | `0x1563274` | code | code 100%; high |
| `GUEST_ITERATOR_REFERENCE` | `0x156320c` | `0x156320c` | code | code 100%; high |
| `GUEST_ITERATOR_NEXT` | `0x1563258` | `0x1563258` | code | code 100%; high |
| `GUEST_ITERATOR_DESTROY` | `0x15630a4` | `0x15630a4` | code | code 100%; high |
| `GUEST_COLLECT_REQUEST` | `0x68bc8c` | `0x68bc8c` | code | code 100%; code-only |
| `GUEST_SUN_VALUE` | `0x7988a4` | `0x7988a4` | code | code 100%; high |
| `GUEST_SUN_VTABLE` | `0x24e1078` | `0x24e1078` | vtable | RTTI `14CollectableSun`; vtable 18/18; high |
| `GUEST_COIN_VTABLE` | `0x2508048` | `0x2508048` | vtable | RTTI `15CollectableCoin`; vtable 16/16; high |
| `GUEST_GEM_VTABLE` | `0x24e5c38` | `0x24e5c38` | vtable | RTTI `14CollectableGem`; vtable 16/16; high |
| `GUEST_PLANTFOOD_VTABLE` | `0x2571a38` | `0x2571a38` | vtable | RTTI `20CollectablePlantfood`; vtable 17/17; high |
| `GUEST_SPROUT_VTABLE` | `0x2625f10` | `0x2625f10` | vtable | RTTI `17CollectableSprout`; vtable 17/17; high |
| `GUEST_FAST_FORWARD_VTABLE` | `0x26028b0` | `0x26028b0` | vtable | RTTI `17FastForwardButton`; vtable 8/8; high |
| `GUEST_FAST_FORWARD_TOGGLE` | `0x88` | `0x88` | offset | high |
| `GUEST_FAST_FORWARD_STATE` | `0x19a` | `0x19a` | offset | high |
| `GUEST_PAUSE_DIALOG_VTABLE` | `0x260ca70` | `0x260ca70` | vtable | RTTI `11PauseDialog`; vtable 21/21; high |
| `GUEST_FIND_WIDGET` | `0x5f9b70` | `0x5f9b70` | code | code 100%; high |
| `GUEST_ANCHORED_RECT` | `0x5fc7b4` | `0x5fc7b4` | code | code 100%; high |
| `GUEST_DRIVER_GLOBAL` | `0x26fb488` | `0x26fb488` | data | 13 votes; medium |
| `GUEST_ORIENTATION_CACHE` | `0x26ab6b8` | `0x26ab6b8` | data | 2 votes; medium |
| `GUEST_SET_WIDTH_HEIGHT` | `0x981efc` | `0x981efc` | code | code 100%; high |

## Full byte comparison

Both libraries are 40,569,072 bytes. The only three differing bytes are at file offsets 30,062,648 through 30,062,650, changing the lowercase package suffix `lex` to `thy` (`0x1cab838` through `0x1cab83a`). All instructions, vtables and remaining data bytes are identical. This also verifies the unchanged data anchor locations and the raw guest constants outside the GUEST_ defines.

## Rebuild verification

The target APK and OBB hash exactly to the game description. The three ARM64 runtime libraries share the reference layout. In target libPVZ2.so the instruction at virtual address 0xafb614 is 0xf9436a60 (LDR X0, [X19, #0x6d0]), confirming the board pause registry field. The new branch uses these values and requires actual game input testing.

## Windows cursor placement correction

Compared the working Evolve native routines with the Thyme/LegendEX library pair (the latter differ only in the three package-name bytes). The target Board getter at 0xd2c330 loads GOT 0x26677f8, relocated to the LawnApp global 0x26e9d00, then app+0x9a8. The service initializer at 0x9fed74 writes 0x26c0f60; the allocator PLT stub at 0x5699f0 resolves _Znwm via GOT 0x265ee30. The placement predicate at 0x9ffb20 matches 64/64 normalized instructions of Evolve 0x9f7fe8, and grid check 0x11293c8 matches 40/40. These replace the stale reference-build values in the driver.
