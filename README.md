# CastCue

English | [简体中文](README.zh-CN.md)

CastCue is a simple, native, open-source desktop audio player. It exists for two jobs:

- **Everyday listening.** Drag files or folders in and press play. It keeps a playlist, remembers where you left off, and offers the classic play modes: in order, repeat one, repeat all and shuffle.
- **Live playback for shows.** For gigs, school events, parties and small theatres, CastCue runs your backing tracks cue by cue: a big GO button, per-cue fades, panic stop, keyboard shortcuts, MIDI control and a lock mode against accidental touches.

CastCue deliberately has no lyrics view, no skins, no online streaming, no media library and no plugin effects. It plays local files, stays out of your way, and keeps working on stage.

## Status

CastCue is under active development. Version 0.3.0 puts show mode front and centre: the cue table gained auditions, renaming, drag reordering, folder import and drag-and-drop, keyboard shortcuts (Space/Esc/1-9/P) drive the transport, and each cue offers volume/fade editing with click-to-seek waveforms. Everyday playback (playlist, transport, gapless transitions, output device selection, level meters) ships alongside on Windows and macOS. MIDI control is the next milestone.

- Platforms: Windows 10 (1809+) and Windows 11 on x64; macOS 11 Big Sur or newer, Apple silicon and Intel.
- Source: C++20, [JUCE 9](https://github.com/juce-framework/JUCE), CMake 3.24+.

## Building from source

You need git, CMake 3.24 or newer, and a C++20 toolchain:

- **Windows:** Visual Studio 2019 or 2022 with the “Desktop development with C++” workload.
- **macOS:** Xcode 12.4 or newer (or the Command Line Tools).

```bash
git clone https://github.com/pluwen/cast-cue.git
cd CastCue
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release          # Windows: add -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The first configure downloads the pinned JUCE and Catch2 release tarballs. The app lands in `build/src/app/CastCue_artefacts/<Config>/` — `CastCue.app` on macOS, `CastCue.exe` on Windows. Full instructions, including a macOS universal build, are in [docs/development/building.md](docs/development/building.md).

## Documentation

- [Architecture overview](docs/architecture/overview.md)
- [Building](docs/development/building.md)
- [Testing](docs/development/testing.md)
- [Licensing](docs/development/licensing.md)

## License

CastCue's own code is released under the MIT license — see [LICENSE](LICENSE).

The official binaries link JUCE 9, a framework dual-licensed under the GNU AGPLv3 and a commercial JUCE license. CastCue uses JUCE under AGPLv3, so binaries built from this repository are distributed as a whole under the **GNU AGPLv3**. The source remains MIT for everything written for CastCue itself. Details and the full third-party list: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
