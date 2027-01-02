# tape operations

`lift` and `drop` keep your clips, and ask before they cover others. They also work on mixdowns and on whole tapes.

## Lift a section

1. Set the loop around the section.
2. Press `shift` + `lift`.
3. Move the tape and press `drop`.

Every clip comes back in its place. The gaps stay empty: what was recorded under them is kept.

> One undo removes the whole paste. Drop as many times as you like.

## Drop over clips

![Drop on clips: 1 overwrite, 2 overdub](docs/images/drop-prompt.png)

When `drop` or `shift` + `drop` would cover a clip, choose:

`T1` **OVERWRITE** replaces what is on the tape.

`T2` **OVERDUB** adds to it.

The drop goes where the tape was when you pressed `drop`, even if it plays on. On an empty place, there is no question.

To cancel, press `T3`, `T4` or `drop` again.

> On OVERDUB, volumes are not reduced: two loud sounds can clip.

## Mixdowns

![After lift, on the COM page](docs/images/mixdown-lifted.png)

1. Press `COM` and select MIXDOWN.
2. Choose the side, then press `lift`. The side stays as it is.
3. Press `drop` on the tape, or on another side in `COM`.

To use another tape, load it before you press `drop`. With the tape mixdowns pack, each tape has its own sides.

> On a side, `drop` replaces the mixdown there. There is no undo.

## Tapes

![After lift, in the tape list](docs/images/tape-lifted.png)

1. Press `shift` + `tape`, highlight a tape and press `lift`.
2. Turn the blue encoder to another type.
3. Press `drop`. A copy is made in that type and loaded. The lifted tape stays as it is.

> A tape cannot go to a type that lasts less time. TOO SHORT appears.

NO ROOM: delete a tape first. 8 TRACKS: the tape has sound on tracks 5 to 8.

## Good to know

A cloned tape keeps its track levels and pans. In stock, they go back to full and centre.

After a restart, a lifted mixdown only drops on the tape.

A mixdown on the tape plays at the speed of that tape.

After a restart, a section still in the clipboard drops as one block, as stock.

With the 8 tracks pack, tracks 5 to 8 take the section as one block, as stock: its gaps erase what is under them, unless you answer OVERDUB.

With the 8 tracks pack, if the loop has sound on any of tracks 5 to 8, SHIFT+LIFT takes one block per track, as stock.
