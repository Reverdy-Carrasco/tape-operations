# tape operations

Three options for lifting and dropping on the tape, as stock by default. `lift` and `drop` also work on mixdowns.

![The settings: SHIFT+LIFT on CLIPS, DROP on OVERDUB, SHIFT+DROP on REPLACE](docs/images/menu-settings.png)

## Choose the settings

`shift` + `COM` then `T1`

Pick PACKS, then TAPE OPERATIONS. Your choices are kept after a restart.

## SHIFT+LIFT

**BLOCKS** (as stock): `shift` + `lift` copies the loop as one block per track.

**CLIPS**: it also remembers the clips.

1. Set the loop around the section.
2. Press `shift` + `lift`.
3. Move the tape and press `drop`.

Every clip comes back in its place. The gaps stay empty: what was recorded under them is kept.

> One undo removes the whole paste. Drop as many times as you like.

## DROP

**REPLACE** (as stock): `drop` replaces what is on the tape.

**OVERDUB**: `drop` adds to it. This also works after a plain `lift`.

## SHIFT+DROP

`shift` + `drop` mixes the lifted tracks into one clip, on the current track.

**OVERDUB** (as stock): that clip is added to what is on the tape.

**REPLACE**: it replaces what is on the tape.

> On OVERDUB, volumes are not reduced: two loud sounds can clip.

## Mixdowns

![After lift, on the COM page](docs/images/mixdown-lifted.png)

1. Press `COM` and select MIXDOWN.
2. Choose the side, then press `lift`. The side stays as it is.
3. Press `drop` on the tape, or on another side in `COM`.

To use another tape, load it before you press `drop`. With the tape mixdowns pack, each tape has its own sides.

> On a side, `drop` replaces the mixdown there. There is no undo.

## Good to know

After a restart, a lifted mixdown only drops on the tape.

A mixdown on the tape plays at the speed of that tape.

After a restart, a section still in the clipboard drops as one block, as stock.

With the 8 tracks pack, tracks 5 to 8 take the section as one block, as stock: its gaps erase what is under them, unless DROP is on OVERDUB.

With the 8 tracks pack, if the loop has sound on any of tracks 5 to 8, SHIFT+LIFT and its DROP work as without this pack, whatever the settings.
