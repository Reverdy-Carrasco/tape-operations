# How it works

The pack changes five places of the firmware, eight bytes each. The loader checks each place before changing it. Addresses are for the stock `os.ldr` 1.7.3, SHA-256 `d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec`.

Same code as shift-lifting 29, with renamed settings that default to stock. Source: `clips.cpp`, `clips.s`.

| Address | What the pack does there |
|---|---|
| `0x8f00b352` | In the lift of all tracks, after the cuts at the loop's edges and before the audio copy: records the clips |
| `0x8f00ad26` | In the drop of several tracks: calls the firmware's drop once per clip |
| `0x8f00abc6` | In the drop of one track: the same |
| `0x8f02110e` | In the drop's copy: reads the clipboard at the clip's offset |
| `0x8f020eb6` | In the drop's mix: the same, and fades the edges of the added sound |

Clip table, fades, undo and `tape.json` stay the firmware's own work. DROP on OVERDUB calls the mixing routine behind SHIFT+DROP, once per clip. If the clipboard is no longer the one recorded, the section drops as a block, as stock.

**SHIFT+DROP on REPLACE.** The firmware's mix always reads the tape and adds to it. Before it runs, the pack puts an empty clip over the section, which cuts or removes the clips below, and clears the audio with the firmware's own `0x8f01f73c`, one 16,384-frame chunk at a time. The mix then takes the place of that clip. The undo step begins before all this, so one undo brings everything back.

**Tracks 5 to 8.** The 8 tracks pack copies and mixes with its own code when a drop comes from or goes to one of them, so the two clipboard reads above never run and every clip would get the start of the clipboard. Since version 35, `sl_drop` drops the section there as one block, which starts at offset 0. Two effects: the sound added by DROP on OVERDUB is not faded at the block's edges, and a clip edge made by a cut inside the section is dropped without its fade.
