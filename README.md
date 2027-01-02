# tape operations

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): lifts and drops that keep your clips, and ask before they cover others. LIFT and DROP also work on the mixdowns of the COM page, and on whole tapes in the tape list. There is no setting.

![The question of a DROP on clips: 1 OVERWRITE, 2 OVERDUB](docs/images/drop-prompt.png)

*Captured in the op1emu emulator.*

- **SHIFT+LIFT** keeps the clips of the loop: DROP puts each one back in its place.
- **DROP and SHIFT+DROP over clips** ask first: T1 OVERWRITE, or T2 OVERDUB.
- **LIFT and DROP on a mixdown** (COM page) copy a side to the tape, to the other side or to another tape's side.
- **LIFT and DROP on a tape** (tape list) copy it to another tape type.
- **Fixed: a cloned tape keeps its track levels and pans.** In stock, SHIFT + NEW sets them to full and centre.

It replaces the former shift-lifting pack. Break, reverse and chop are in a pack of their own, [tape tricks](https://github.com/Reverdy-Carrasco/tape-tricks).

## SHIFT+LIFT

SHIFT+LIFT remembers the clips of the loop, and DROP puts them back one by one:

- every clip comes back at its exact position, with its gaps;
- only the clip zones are written: a recording under a gap stays;
- one SHIFT+LIFT gives as many DROPs as you like, and one undo removes the whole paste;
- a section taken from a single track can be dropped on another track, 1 to 4.

In stock, the section is one block per track: the cuts are lost, and its silences erase the tape.

## DROP and SHIFT+DROP over clips

On an empty place, the drop is made at once, as stock. If it would cover a clip, a window asks:

| Key | Answer | DROP | SHIFT+DROP (the lifted tracks, mixed into one clip) |
|---|---|---|---|
| **T1** | OVERWRITE | Replaces what is under the dropped clips (stock) | Replaces what is on the tape, over the whole section |
| **T2** | OVERDUB | Is added to it, clip by clip, on each track | Is added to what is on the tape (stock) |

- The drop goes **where the tape was when you pressed DROP**, even if the tape plays on while you choose.
- Nothing is written before you answer. One undo removes the drop.
- **To cancel**: T3, T4, LIFT, DROP or SPLIT close the window and do nothing else. REC or leaving the tape screen close it too.
- Play, stop, the loop, the encoders and the notes keep working while the window is open.
- A gap of the lifted section does not count as covering a clip. Two edges that overlap by less than 6 ms do not either.
- On OVERDUB, volumes are not reduced: two loud sounds can clip.

## LIFT and DROP on a mixdown

![The COM page after LIFT: LIFTED under MIXDOWN](docs/images/mixdown-lifted.png)

On the COM page, with MIXDOWN selected (not the radio).

- **LIFT** copies the side shown. The side stays as it is.
- **DROP on the tape** puts it on the current track, like a clip. Over a clip, the window asks. You can load another tape first. Undo works as usual.
- **DROP on the COM page** writes it on the side shown, in place of what was there. **There is no undo for a side.**

With [tape mixdowns](https://github.com/Reverdy-Carrasco/tape-mixdowns), each tape has its own sides: load another tape, then DROP on one of its sides. Without it, the unit has two sides for all tapes.

A line shows the progress of the copy. Meanwhile the tape can play, but the COM page's keys and other lifts and drops wait.

| Message | Meaning |
|---|---|
| EMPTY | The side has no mixdown to lift |
| NO MIXDOWN | The clipboard does not hold a mixdown lifted since the unit started |
| TOO LONG | The mixdown does not fit on this side |
| NOT DONE | The side cannot be used now, such as with a vtape tape loaded |

## LIFT and DROP on a tape

![The tape list after LIFT](docs/images/tape-lifted.png)

In the tape list (SHIFT + TAPE).

1. Highlight a tape, press **LIFT**. Nothing is copied yet, and the tape's clipboard is untouched.
2. Turn the blue encoder to the type you want.
3. Press **DROP**. A copy of the tape is made in that type, then loaded.

- The unit's own notice shows LIFTED and the tape's name, and its copy window shows DROPPING. The notice also says why a DROP is refused.
- The lifted tape never changes. You can drop it again, in the same type too: that is the list's own clone (SHIFT + NEW).
- Sound, clips, loop, tempo and track levels are copied. The sound itself is not converted: a type colours what you record from then on.
- **A tape cannot go to a type that lasts less time**, whatever is recorded on it: STUDIO 4-TRACK does not go to MINI 4-TRACK.
- The copy's mixdowns (tape mixdowns) start empty, as with a clone. In a MINI or MICRO set that already exists, it shares the sides of the set.

It works with the types of [op-1 tape](https://github.com/Reverdy-Carrasco/op-1-tape), [mini 4-track](https://github.com/Reverdy-Carrasco/mini-4-track), [micro 4-track](https://github.com/Reverdy-Carrasco/micro-4-track) [disk mini max](https://github.com/Reverdy-Carrasco/disk-mini-max) and [mixtape](https://github.com/Reverdy-Carrasco/mixtape). None of them is needed.

| Message | Meaning |
|---|---|
| TOO SHORT | This type is shorter than the lifted tape |
| NO ROOM | No free place for another tape |
| NO TAPE | Nothing lifted, or that tape was deleted or renamed since |
| 8 TRACKS | The tape has sound on tracks 5 to 8 and this type has four tracks |
| 4 TRACKS | The tape has sound or clips on tracks 3 and 4, and MIXTAPE has two tracks |
| NOT DONE | The copy could not be made; the lifted tape is unchanged |

## Install

The pack needs open-field's base 32 or later (`base.pack`).

1. Remove `shift-lifting` and any older `tape-operations` pack from `user/pk/`. `shift-lifting` changes the same places of the firmware.
2. Copy [`out/tape-operations.pack`](out/tape-operations.pack) into `user/pk/`.
3. Restart the unit.
4. For break, reverse and chop, add [tape tricks](https://github.com/Reverdy-Carrasco/tape-tricks).
5. Coming from version 42 or earlier: the settings are gone. The window takes the place of DROP and SHIFT+DROP, and SHIFT+LIFT is always what CLIPS was.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## State

**Version 43, 2 January 2027. Validated on a real OP-1 Field**, after tests in the [op1emu](https://github.com/atticusmas/op1emu) emulator. Checked in the emulator:

- each answer gives the same clips and the same sound, sample for sample, as the matching setting of version 42, for DROP and SHIFT+DROP;
- no question on an empty place; each way to cancel leaves the tape unchanged; undo;
- the tape playing at the DROP, or while the window is open;
- with 8 tracks 29: DROP on track 5, and a section that holds track 5;
- with 12 other packs, at the unit's speed.

**Versions 39 to 42: LIFT and DROP in the tape list, the unit's own notices, and the levels of a copied tape.** LIFT and DROP in the tape list were validated on a real OP-1 Field in version 39. Checked in the emulator:

- MICRO to every other type, STUDIO to each stock type and OP-1, OP-1 to DISK MINI and back to STUDIO: every block of sound identical, lifted tape unchanged;
- a MICRO tape into a full MINI set: the three other tapes unchanged, their undo kept;
- each refusal, recording on a copy, restart, MTP (`.aif` files of a copy made in OP-1);
- alone, with op-1 tape alone, and with 14 packs at the unit's speed;
- the lifts and drops of the tape: same clips and sound as version 38.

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

- With the 8 tracks pack, the levels of tracks 5 to 8 are kept from its version 32 on. Before, that pack sets them back to full itself.

- After a DROP in the tape list, or its refusal for 8 TRACKS, the tape that was loaded has lost its undo steps, as after a clone.

- After a restart, a lifted mixdown can still be dropped on the tape, but no longer on a side.
- A mixdown must fit between the tape's position and its end, as for any clip. Otherwise DROP does nothing, as stock.
- A mixdown dropped on the tape plays at the speed of that tape: at a tape speed other than normal, its speed and pitch change.
- A clip lifted from the tape cannot be dropped on a side.
- If the unit is switched off while a DROP writes a side, that side is empty.
- The clips of a SHIFT+LIFT are held in memory. After a restart, a section still in the clipboard drops as a block, as stock.
- A drop made by another pack, without the DROP key, never asks: it is made as stock.
- With the 8 tracks pack, tracks 5 to 8 take the section as one block, as stock: its gaps erase what is under them, unless you answer OVERDUB. A clip edge made by a cut inside the section has no fade there and may click.
- With the 8 tracks pack, if the loop has sound on any of tracks 5 to 8, SHIFT+LIFT takes blocks, as stock. The window still asks.
- Above 256 clips in the loop, or when the tape has too few free clips left, the drop is also a block, as stock.

## How it works

See [`docs/how-it-works.md`](docs/how-it-works.md). The research notes of shift-lifting are in [`docs/shift-lifting/`](docs/shift-lifting/README.md).

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/tape-operations/` into its `examples/`, then:

```bash
python3 -I tools/table_build.py --profile examples/tape-operations/profile.json --all
python3 -I tools/pack_build.py card --display <your stock pictures> \
    --recipe examples/tape-operations/recipe.json \
    --out examples/tape-operations/tape-operations_card.s
python3 -I tools/pack_build.py pictures \
    --recipe examples/tape-operations/recipe.json \
    --out examples/tape-operations/tape-operations_pictures.s
python3 -I tools/pack_build.py build3 \
    --recipe examples/tape-operations/recipe.json \
    --profile examples/tape-operations/profile.json \
    --out out/tape-operations.pack
```

Built with open-field commit `16a1918` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field).
