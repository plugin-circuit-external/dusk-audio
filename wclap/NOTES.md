# The Dusk Audio plugins

WCLAP ports of plugins in [dusk-audio-plugins](https://github.com/dusk-audio/dusk-audio-plugins) (GPL-3.0-or-later). They are not official
builds. The base is the tag `multi-q-v0.10.11` (commit a5c95a56a30cc3af6a61568bf571382362d9f71c). The plugins have versions of their own,
and at this commit some files they share are newer than in the author's releases: 4K EQ 2 says 1.0.6, but eleven files changed since.
TapeMachine 2 is the same as its 1.0.14.

`DryWetMixer.h` and `Oversampling.h` say "All rights reserved."; Dusk Audio is the holder named there and the owner of this GPL repository,
so they count as GPL-3.0 like the rest.

Build: `scripts/build-port.sh ../dusk-audio 4k-eq-2` in `circuit-forge`, or another folder's name. Each plugin is a bundle of its own with a
folder here. Submodule: `external/DAF`. The two others, for DuskAmp and the original's CLAPs, aren't needed.

## DAF

The newer plugins ("2") use DAF, Dusk Audio's fork of DPF with other names. `daf/circuit-forge.patch` teaches `circuit-forge` these names;
`daf/circuit-forge-daf.cmake` applies it to a copy in the build folder, or takes the kit as it is once it has them. The original builds
against the newest DAF, here it is pinned.

4K EQ 2's editor reads meters and spectrum straight from the engine. It is unchanged: `4k-eq-2/editor.cpp` has the functions it calls, with
what `4k-eq-2/module.cpp` sends. The user's presets go the same way (`daf/user_files.h`): the module keeps them in the folder the host gives
it, or in memory as long as the plugin is loaded. `DuskUserPresetStore.hpp` tells the page right after saving. Liberation Sans Bold is the
first font the original looks for.

TapeMachine 2, Tape Echo 2 and Ring Out do the same with less code of their own: `daf/plugin.cmake` builds them, `daf/readings*.h` carry the
meters and the presets.

Dear ImGui sees the mouse once per frame: a drag whose movement and release come within one frame does nothing, and quick clicks wait for
the next ones. The shorter the drag or the slower the drawing, the more often. `daf/DearImGui.cpp` lets the editor go through all waiting
events, one after the other, before it draws.

Ring Out's editor asks a whole engine for its notches, its state and the spectrum. The page has such an engine that never plays, and
`ring-out/frames.h` copies those members into it. The engine declares a friend for its tests, whose name is used for that. Edits go back as
the plugin's own state `edit`, as in the original.

## Spectrum Analyzer

The editor has a processor of its own that gets no audio. The module sends it the samples, already as mono, and the meters' readings; the
original's code does the rest. The size of the window is kept by the module in the original's settings file. The original has no CLAP
version, the id follows the pattern of its other JUCE plugins. DejaVu Sans, the font of the manual's pictures, replaces the system's font:
the gear button needs a character that few fonts have.

## What was changed

- No crash log and no link to its folder: there are no signals to catch here.
- 4K EQ 2, TapeMachine 2, Tape Echo 2, Ring Out: samples that aren't finite numbers become 0 before the engine and after it, the others stay
  below 100 (+40 dBFS). Without it such a sample silenced or spoilt these plugins until they were reset, Ring Out as soon as it has a notch.
  The same guard is in Spectrum Analyzer's `module.cpp`, where the RMS and loudness never recovered.
- Spectrum Analyzer: for every block the loudness meter added up 3.4 seconds of audio and went through up to 6000 blocks several times, and
  it allocated memory on the audio thread. The sums follow the samples now. The readings differ from the original's by up to 0.0035 LU at
  44.1 and 48 kHz and up to 0.02 LU (short-term) at 96 and 192 kHz.
- Spectrum Analyzer: automating the FFT resolution allocated memory on the audio thread. The change waits for the editor now.
- `createEditor()` returns nothing in Spectrum Analyzer's module (`DUSK_HEADLESS`), and its editor's processor has its readings from outside
  (`DUSK_READINGS_FROM_OUTSIDE`).

## As in the original

- Spectrum Analyzer's true peak and clip light stay until the plugin is started again: nothing in the editor resets them.
- A user preset saved under a name that exists replaces it, in all DAF plugins.
