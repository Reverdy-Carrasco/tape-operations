# tape operations

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): a set of options for the tape. **By default, everything works as stock**: you turn on what you want.

| By default: as stock | With the options on |
|---|---|
| ![TAPE OPERATIONS menu by default: SHIFT+LIFT STOCK, OVERDUB DROP OFF, TAPE TRICKS STOCK](docs/images/menu-default.png) | ![TAPE OPERATIONS menu with options on: SHIFT+LIFT CLIPS, OVERDUB DROP ON, TAPE TRICKS IN TIME](docs/images/menu-options-on.png) |

*The menu of version 33, captured in the op1emu emulator.*

- **SHIFT+LIFT** can keep the clips of the loop: DROP puts each one back in its place.
- **OVERDUB DROP** can mix what you drop with what is already on the tape.
- **TAPE TRICKS** lets you choose where the tape resumes after break, reverse and chop.

It replaces [shift-lifting](https://github.com/Reverdy-Carrasco/shift-lifting), whose two options it includes.

## Settings

SHIFT + COM, then T1, PACKS, TAPE OPERATIONS. Settings are kept after a restart.

| Setting | Default | Other choices |
|---|---|---|
| **SHIFT+LIFT** | STOCK (as stock) | CLIPS |
| **OVERDUB DROP** | OFF (as stock) | ON |
| **TAPE TRICKS** | STOCK (as stock) | IN TIME, FREE |

### SHIFT+LIFT

- **STOCK** (default, as stock): SHIFT+LIFT copies the loop as one block per track. DROP loses the cuts between clips, and the silences erase what was on the tape.
- **CLIPS**: SHIFT+LIFT also remembers the clips, and DROP puts them back one by one.

With CLIPS:

- every clip comes back at its exact position, with its gaps;
- only the clip zones are written: a recording under a gap stays;
- one SHIFT+LIFT gives as many DROPs as you like, and one undo removes the whole paste;
- a section taken from a single track can be dropped on another track.

### OVERDUB DROP

- **OFF** (default, as stock): the dropped sound replaces what is on the tape.
- **ON**: it is added to what is on the tape. This applies to every DROP, including after a plain LIFT.

With ON, volumes are not reduced: two loud sounds can clip, as with SHIFT+DROP. The dropped clip stays a separate clip holding both sounds, on its own track.

### TAPE TRICKS

Where the tape resumes when you release number keys 4 (break), 5 (reverse) and 6 (chop) during playback:

| | Break | Reverse | Chop |
|---|---|---|---|
| **STOCK** (default) | As stock: in time | As stock: where reverse took the head | As stock: near where you pressed, once the current repeat ends |
| **IN TIME** | In time | In time | In time, at once |
| **FREE** | Where the head is, after its inertia or a move with the blue knob | As stock | As stock |

"In time" means where the tape would be if you had not touched it, loop included.

In IN TIME, you can also use the arrows (rewind and forward) while holding a trick. The tape still speeds up gradually. Once every key is released, it resumes in time and at normal speed.

- With several keys held, the tape resumes when the last one is released.
- If an arrow was pressed first, time counts from where the head is when the trick key goes down.
- STOP while holding a trick cancels the return.
- With the tape stopped or recording, the three keys work as stock, whatever the setting.

## Install

The pack needs open-field's base 32 or later (`base.pack`).

1. Remove `shift-lifting` and any older `tape-operations` pack from `user/pk/`. `shift-lifting` changes the same places of the firmware.
2. Copy [`out/tape-operations.pack`](out/tape-operations.pack) into `user/pk/`.
3. Restart the unit.
4. Coming from version 32: check the settings. The choices of SHIFT+LIFT changed order, so a saved choice is reversed.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## State

**Version 33, 27 December 2026. Validated on a real OP-1 Field**, after tests in the [op1emu](https://github.com/atticusmas/op1emu) emulator.

Checked in the emulator:

- IN TIME: no drift against untouched playback, even after 16 tricks in a row, with the arrows pressed and released in several orders, and in reverse playback;
- FREE: break resumes within one frame of the head;
- recording with IN TIME: the three keys work as stock;
- default settings: lift and drop give the same clips as without the pack;
- CLIPS and OVERDUB DROP: same clips as shift-lifting 29 with the same choices.

Not checked: running alongside other packs that change the tape, and TAPE TRICKS with an external clock.

## Limits

- IN TIME with a loop: up to 64 frames (1.5 ms) are lost each time the loop wraps while a trick is held. This comes from the firmware's own routine.
- The clips of a SHIFT+LIFT are held in memory. After a restart, a section still in the clipboard drops as a block, as stock.
- Above 256 clips in the loop, or when the tape has too few free clips left, the drop is also a block, as stock.

## How it works

See [`docs/how-it-works.md`](docs/how-it-works.md).

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/tape-operations/` into its `examples/`, then:

```bash
python3 -I tools/table_build.py --profile examples/tape-operations/profile.json --all
python3 -I tools/pack_build.py card \
    --recipe examples/tape-operations/recipe.json \
    --out examples/tape-operations/tape-operations_card.s
python3 -I tools/pack_build.py build3 \
    --recipe examples/tape-operations/recipe.json \
    --profile examples/tape-operations/profile.json \
    --out out/tape-operations.pack
```

Built with open-field commit `c871d99` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.
