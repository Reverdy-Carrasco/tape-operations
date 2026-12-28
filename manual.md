# tape operations

Two options for lifting and dropping on the tape. By default, everything works as stock.

![The settings: SHIFT+LIFT on CLIPS, OVERDUB DROP on ON](docs/images/menu-settings.png)

## Choose the settings

`shift` + `COM` then `T1`

Pick PACKS, then TAPE OPERATIONS. Your choices are kept after a restart.

## SHIFT+LIFT

**STOCK**: `shift` + `lift` copies the loop as one block per track.

**CLIPS**: it also remembers the clips.

1. Set the loop around the section.
2. Press `shift` + `lift`.
3. Move the tape and press `drop`.

Every clip comes back in its place. The gaps stay empty: what was recorded under them is kept.

> One undo removes the whole paste. Drop as many times as you like.

## OVERDUB DROP

**OFF**: `drop` replaces what is on the tape.

**ON**: `drop` adds to it. This also works after a plain `lift`.

> Volumes are not reduced: two loud sounds can clip.

## Good to know

After a restart, a section still in the clipboard drops as one block, as stock.

With the 8 tracks pack, tracks 5 to 8 take the section as one block, as stock: its gaps erase what is under them, unless OVERDUB DROP is ON.
