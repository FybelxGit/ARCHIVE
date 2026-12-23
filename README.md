# ARCHIVE

An instrument that digs up recordings that never existed, engraves them in metal and lets them decay.
VST3, CLAP, Audio Unit (macOS) and standalone.

![Night](docs/night.jpg)
![Day](docs/day.jpg)

## How it works
1. **FIND** digs up one of 10 000 finds: a chord progression, a melody, a key, a tempo and a story. No samples: everything
   is composed and synthesised from the number, so No. 0417 is the same find on every machine.
2. **SOURCE** plays the same notes on another instrument: choir, strings, piano, music box, organ, voice.
3. **DECAY**, on the line of light or the big dial, goes from *today* to *forgotten*. Sound and engraving age together, the end
   of the find first. *How it ages*: tape, copies of copies, dust, gaps, bleach, warp, room.
4. **DRAG** pulls the find as it sounds now into the song, as one seamless WAV loop (a click saves it to `Documents/ARCHIVE/Exports`).
5. **KEEP** puts it on the shelf, next to 48 finds that come along (`Documents/ARCHIVE/Shelf`).

| Notes (MIDI) | |
|---|---|
| 36 to 43 | the eight pieces, for chopping |
| 44 to 51 | the same pieces backwards |
| 52 and up | the whole find, looped and in tune; 60 = as found |

Tempo follows the song (fast songs get a find in half time); key, tempo and length can be changed by clicking on them under the
title. A find is played anew for this, nothing is stretched. The ornament is grown from the number and from the loudness of the find.
The small sun and moon switch between night and day.

## Install
| System | File |
|---|---|
| Windows 10/11 (64-bit) | `ARCHIVE-x.y.z-Windows-Setup.exe` |
| macOS (Apple and Intel) | `ARCHIVE-x.y.z-macOS.pkg` |
| Linux | `ARCHIVE-x.y.z-Linux.tar.gz`, then `./install.sh` |

The installers are not signed. Windows shows "Windows protected your PC": *More info*, then *Run anyway*.
macOS: *System Settings, Privacy & Security, Open Anyway*.

## Build
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ARCHIVE_VST3 ARCHIVE_CLAP ARCHIVE_Standalone
```
| Tool | Use |
|---|---|
| `archive_find_test` | digs up finds: score, no NaN, loudness, ageing (`--wav DIR seed source decay`) |
| `archive_host_test`, `archive_clap_test` | load the plug-ins like a DAW |
| `archive_film` | `test`: plays with the panel like a person; `shots DIR`; `film DIR`: the preview |
| `tools/design/face.py`, `icon.py` | draw the panel by night and day, icon and installer pictures |
| `installer/windows/build_on_linux.sh` | cross-builds the Windows installer on Linux |

Licence: AGPL-3.0, see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
