# How it works

The pack changes twelve places of the firmware, eight bytes each. The loader checks each place before changing it. Addresses are for the stock `os.ldr` 1.7.3, SHA-256 `d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec`.

## Clips

Same code as shift-lifting 29, with renamed settings that default to stock. Source: `clips.cpp`, `clips.s`.

| Address | What the pack does there |
|---|---|
| `0x8f00b352` | In the lift of all tracks, after the cuts at the loop's edges and before the audio copy: records the clips |
| `0x8f00ad26` | In the drop of several tracks: calls the firmware's drop once per clip |
| `0x8f00abc6` | In the drop of one track: the same |
| `0x8f02110e` | In the drop's copy: reads the clipboard at the clip's offset |
| `0x8f020eb6` | In the drop's mix: the same, and fades the edges of the added sound |

Clip table, fades, undo and `tape.json` stay the firmware's own work. OVERDUB DROP calls the mixing routine behind SHIFT+DROP, once per clip. If the clipboard is no longer the one recorded, the section drops as a block, as stock.

## Tape tricks

Source: `tricks.cpp`, `tricks.s`.

| Address | What the pack does there |
|---|---|
| `0x11a08110` | In the tape's audio driver, once per block: moves the in-time position, and resumes |
| `0x8c0c1b0c`, `0x8c0c1fe0` | Break pressed, break released |
| `0x8c0c3a18`, `0x8c0c3ab4` | Reverse pressed, reverse released |
| `0x8c0c201a`, `0x8c0c1ada` | Chop pressed, chop released |

On a stock unit, only break is in time. When it goes down, the firmware copies the head's position to `0x11905a48`. The audio driver then moves that copy at playback speed with `0x8f020208`, which also handles the loop. On release, the tape jumps there. Reverse and chop have no such position.

IN TIME keeps a position of its own for the three keys, and moves it with the same firmware routine.

- **One block ahead.** Every jump waits one block of 64 frames for a short fade. Stock break loses that block each time; the pack's position runs one block ahead to make up for it.
- **Arrows.** Rewind and forward change the transport (`0x11905a04`) from 2 to 3. The pack then asks the firmware what the playback speed would be, so the position keeps its pace.
- **No momentum on resume.** An arrow leaves the tape running fast. The pack sets `0x11905a4c`, the firmware's own flag to take the target speed at once.

FREE gives break the head's current position instead of the in-time one.
