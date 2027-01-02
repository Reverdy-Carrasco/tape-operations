# How it works

The pack changes seven places of the firmware, eight bytes each. The loader checks each place before changing it. Addresses are for the stock `os.ldr` 1.7.3, SHA-256 `d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec`.

Source: `clips.cpp`, `clips.s`, and `prompt.cpp` for the question.

| Address | What the pack does there |
|---|---|
| `0x8f00b352` | In the lift of all tracks, after the cuts at the loop's edges and before the audio copy: records the clips |
| `0x8f00ad26` | In the drop of several tracks: calls the firmware's drop once per clip |
| `0x8f00abc6` | In the drop of one track: the same |
| `0x8f02110e` | In the drop's copy: reads the clipboard at the clip's offset |
| `0x8f020eb6` | In the drop's mix: the same, and fades the edges of the added sound |

Clip table, fades, undo and `tape.json` stay the firmware's own work. DROP answered by OVERDUB calls the mixing routine behind SHIFT+DROP, once per clip. If the clipboard is no longer the one recorded, the section drops as a block, as stock.

**The question (version 43).** The firmware's DROP key puts an edit in its queue (`0x84bdd8a8`), with the track and the position. At `0x8f00bd5e`, where its loop takes the edit, the pack looks for clips under what will land, clip by clip, at the position the firmware will use. If there are any, the edit leaves the queue and the window opens. The answer makes the same request again with the firmware's own functions (`0x8f00c254`, `0x8f00c370`) at the first position. Nothing waits in the queue meanwhile. Any other edit closes the window. Only an edit that follows the DROP key on the tape screen is held, so other packs' drops are untouched. The window is drawn in the style of the unit's own DELETE REEL?.

**SHIFT+DROP answered by OVERWRITE.** The firmware's mix always reads the tape and adds to it. Before it runs, the pack puts an empty clip over the section, which cuts or removes the clips below, and clears the audio with the firmware's own `0x8f01f73c`, one 16,384-frame chunk at a time. The mix then takes the place of that clip. The undo step begins before all this, so one undo brings everything back.

**Tracks 5 to 8.** The 8 tracks pack copies and mixes with its own code when a drop comes from or goes to one of them, so the two clipboard reads above never run and every clip would get the start of the clipboard. Since version 35, `sl_drop` drops the section there as one block, which starts at offset 0. Two effects: the sound added by OVERDUB is not faded at the block's edges, and a clip edge made by a cut inside the section is dropped without its fade.

When a section holds one of these tracks, 8 tracks drops it with its own loop. For OVERDUB, the pack does the same steps itself, track by track.

## Mixdowns (version 38)

LIFT and DROP on the COM page go through the firmware's own queue of tape edits (`0x84bdd8a8`), with two job codes of ours, recognised at `0x8f00bd5e` (`op1f_mix_job`). The job stays in the queue until the copy ends, so the firmware refuses any other edit. Each pass of the main loop copies one slice: 16 ms while the tape moves, 80 ms otherwise.

A side is 16 bits, the clipboard 32: the 16 bits are the high ones, so a side copied to a side is identical. Past 6:20, the sound continues in the clipboard's second track, free because only one is taken. The side's length is set to 0 before writing and to its value at the end.

The pack follows the limits and the storage of tape mixdowns 7 for sides over 6:20.

## Tapes (version 39)

LIFT and DROP in the tape list change no place of the firmware: the base hands the two keys to the pack, on the key thread. Source: `tapes.cpp`.

- **Same type**: the list's own clone, on the lifted row.
- **Another type**: the sound is copied block by block to a free place, then `tape.json` is written with the new type, then the label. Until the label is there the place stays free, so a power cut leaves nothing behind.
- **To a MINI or MICRO set**: the pack presses NEW in the list, so the type's own pack makes the tape; its empty files are then replaced. Only free blocks of the set are written.

`tape_type` stays between 0 and 3. OP-1 is type 0 with `op1f_op1_tape`, STUDIO 8-TRACK type 0 with `op1f_8_tracks`. The set files of mini 4-track and micro 4-track are only read, except the names.

The notice is the one of DELETED (`0x8fc60014`). Its title is a drawing: it is hidden while our notice shows, and ours is written in its place in the unit's letters. The copy window is the one of the clone, with its title line set again.

A tape stays loaded during the copy. With none, a pack that keeps a value in `tape.json` (tape recall) stops the unit at `db2.cpp:146`.

## Levels of a copied tape (version 41)

The firmware loads a copy as it loads a new tape: full levels, centred pans, although the copy's `tape.json` holds the original's. At `0x8c0c36ee`, the end of that branch, the pack reads `mixer_params` from the document and then makes the firmware's own call. The template of a new tape has no `mixer_params`, so NEW is unchanged. Source: `op1f_copied` in `clips.s`, `copied_levels` in `tapes.cpp`.
