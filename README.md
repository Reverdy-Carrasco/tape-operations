# tape operations

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): a set of options for the tape. **By default, the tape works as stock**: you turn on what you want. LIFT and DROP also work on the mixdowns of the COM page.

| By default: as stock | With the options on |
|---|---|
| ![TAPE OPERATIONS menu by default: SHIFT+LIFT BLOCKS, DROP REPLACE, SHIFT+DROP OVERDUB](docs/images/menu-default.png) | ![TAPE OPERATIONS menu with options on: SHIFT+LIFT CLIPS, DROP OVERDUB, SHIFT+DROP REPLACE](docs/images/menu-options-on.png) |

*The menu, captured in the op1emu emulator.*

- **SHIFT+LIFT** can keep the clips of the loop: DROP puts each one back in its place.
- **DROP** can add to what is already on the tape.
- **SHIFT+DROP** can replace what is on the tape with the mixed tracks.
- **LIFT and DROP on a mixdown** (COM page) copy a side to the tape, to the other side or to another tape's side.

It replaces the former shift-lifting pack, whose two options it includes. The TAPE TRICKS setting of versions 30 to 33 is now a pack of its own, [tape tricks](https://github.com/Reverdy-Carrasco/tape-tricks).

## Settings

SHIFT + COM, then T1, PACKS, TAPE OPERATIONS. Settings are kept after a restart.

| Setting | Default | Other choices |
|---|---|---|
| **SHIFT+LIFT** | BLOCKS (as stock) | CLIPS |
| **DROP** | REPLACE (as stock) | OVERDUB |
| **SHIFT+DROP** | OVERDUB (as stock) | REPLACE |

### SHIFT+LIFT

- **BLOCKS** (default, as stock): SHIFT+LIFT copies the loop as one block per track. DROP loses the cuts between clips, and the silences erase what was on the tape.
- **CLIPS**: SHIFT+LIFT also remembers the clips, and DROP puts them back one by one.

With CLIPS:

- every clip comes back at its exact position, with its gaps;
- only the clip zones are written: a recording under a gap stays;
- one SHIFT+LIFT gives as many DROPs as you like, and one undo removes the whole paste;
- a section taken from a single track can be dropped on another track, 1 to 4.

### DROP

- **REPLACE** (default, as stock): the dropped sound replaces what is on the tape.
- **OVERDUB**: it is added to what is on the tape. This applies to every DROP, including after a plain LIFT. The dropped clip stays a separate clip holding both sounds, on its own track.

### SHIFT+DROP

SHIFT+DROP mixes the lifted tracks into one clip, on the current track.

- **OVERDUB** (default, as stock): that clip is added to what is on the tape.
- **REPLACE**: it replaces what is on the tape, over the whole length of the section.

On OVERDUB, volumes are not reduced: two loud sounds can clip.

## LIFT and DROP on a mixdown

![The COM page after LIFT: LIFTED under MIXDOWN](docs/images/mixdown-lifted.png)

On the COM page, with MIXDOWN selected (not the radio). There is no setting.

- **LIFT** copies the side shown. The side stays as it is.
- **DROP on the tape** puts it on the current track, like a clip. You can load another tape first. Undo works as usual.
- **DROP on the COM page** writes it on the side shown, in place of what was there. **There is no undo for a side.**

With [tape mixdowns](https://github.com/Reverdy-Carrasco/tape-mixdowns), each tape has its own sides: load another tape, then DROP on one of its sides. Without it, the unit has two sides for all tapes.

A line shows the progress of the copy. Meanwhile the tape can play, but the COM page's keys and other lifts and drops wait.

| Message | Meaning |
|---|---|
| EMPTY | The side has no mixdown to lift |
| NO MIXDOWN | The clipboard does not hold a mixdown lifted since the unit started |
| TOO LONG | The mixdown does not fit on this side |
| NOT DONE | The side cannot be used now, such as with a vtape tape loaded |

## Install

The pack needs open-field's base 32 or later (`base.pack`).

1. Remove `shift-lifting` and any older `tape-operations` pack from `user/pk/`. `shift-lifting` changes the same places of the firmware.
2. Copy [`out/tape-operations.pack`](out/tape-operations.pack) into `user/pk/`.
3. Restart the unit.
4. For break, reverse and chop, add [tape tricks](https://github.com/Reverdy-Carrasco/tape-tricks) and choose its settings: the former TAPE TRICKS setting is not carried over.
5. Coming from version 32 or earlier: check the settings. The choices of SHIFT+LIFT changed order, so a saved choice is reversed.
6. Coming from version 33 to 35: OVERDUB DROP is now DROP. If it was ON, set DROP to OVERDUB. SHIFT+LIFT keeps its setting.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## State

**Version 38, 1 January 2027. Validated on a real OP-1 Field** without the 8 tracks pack, after tests in the [op1emu](https://github.com/atticusmas/op1emu) emulator. Tracks 5 to 8 were tested in the emulator only.

Checked in the emulator:

- default settings, and CLIPS with OVERDUB: same clips and sound as version 35 with the same choices;
- SHIFT+DROP on REPLACE: exactly the sound of a stock SHIFT+DROP on an empty track; inside a long clip, over many clips, after a lift of one track, on a 30 second section, with CLIPS, and undo;
- with 8 tracks 29: SHIFT+DROP on REPLACE on tracks 1 and 5, and undo.

New in version 38, checked in the emulator:

- a mixdown dropped on the other side, or on a side of another tape: identical, sample for sample, up to 9:30;
- dropped on tracks 1 to 3, on another tape and, with 8 tracks, on track 5: identical apart from the usual fades at both ends;
- undo, restart, REC during the copy, change of tape during the copy;
- alongside tape mixdowns, tape recall, tape tricks, ghost tape fix, mtp mode fix and scratch tape; with vtape; with 8 tracks;
- the lifts and drops of the tape: same sound as version 37.

## Limits

- After a restart, a lifted mixdown can still be dropped on the tape, but no longer on a side.
- A mixdown must fit between the tape's position and its end, as for any clip. Otherwise DROP does nothing, as stock.
- A mixdown dropped on the tape plays at the speed of that tape: at a tape speed other than normal, its speed and pitch change.
- A clip lifted from the tape cannot be dropped on a side.
- If the unit is switched off while a DROP writes a side, that side is empty.
- The clips of a SHIFT+LIFT are held in memory. After a restart, a section still in the clipboard drops as a block, as stock.
- With the 8 tracks pack, tracks 5 to 8 take the section as one block, as stock: its gaps erase what is under them, unless DROP is on OVERDUB. A clip edge made by a cut inside the section has no fade there and may click.
- With the 8 tracks pack, if the loop has sound on any of tracks 5 to 8, SHIFT+LIFT and its DROP work as without this pack, whatever the settings.
- Above 256 clips in the loop, or when the tape has too few free clips left, the drop is also a block, as stock.

## How it works

See [`docs/how-it-works.md`](docs/how-it-works.md). The research notes of shift-lifting are in [`docs/shift-lifting/`](docs/shift-lifting/README.md).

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

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field).
