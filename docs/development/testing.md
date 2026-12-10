# Testing

CastCue's tests run on [Catch2](https://github.com/catchorg/Catch2) v3. Catch2 is downloaded at configure time, pinned by hash, and is a test-only dependency — it never ships with the application.

## Running tests

With CTest (recommended):

```bash
ctest --test-dir build -C Release --output-on-failure
```

Or run the test binary directly (it is a plain console executable):

```bash
build/tests/castcue_tests                  # run everything
build/tests/castcue_tests "[meta]"         # run one tag
build/tests/castcue_tests --list-tests     # list all test cases
```

CI runs the suite on every pull request on both Windows (x64) and macOS (Universal 2), together with format and license-header checks.

## What is covered today

- `tests/unit/VersionTests.cpp` — the project version string shape (it is the single source of truth for releases, so its format is a build contract).
- `tests/unit/JuceSmokeTests.cpp` — sanity checks that the JUCE core module links and behaves in the test environment.
- `tests/unit/NaturalSortTests.cpp` — digit-aware file name ordering for folder scans.
- `tests/unit/DailyPlaylistTests.cpp` — add/move/remove consistency, play-mode transitions (sequential, repeat all, repeat one, shuffle), JSON round-trips and malformed-file rejection.
- `tests/unit/FormatRegistryTests.cpp` — WAV decoding with correct duration, tag fallback to file names, graceful rejection of non-audio files.
- `tests/unit/GainRampTests.cpp` and `tests/unit/LevelMeterState*` — click-free gain glides, retargeting, peak accumulation and clip latching.
- `tests/unit/DailyPlayerTests.cpp` — offline renders (no sound card): a track plays and reports its end, gapless hand-over fires the track-change callback without sample jumps, pause/resume keeps the position.

## Planned categories

As features land, tests follow this structure:

- **Model** — show-file serialisation round-trips, undo/redo behaviour.
- **Control** — the show transport state machine (standby, GO, all stop paths) driven headlessly.
- **MIDI** — mapping parsing and trigger rules.
- **Audio (offline renders)** — fade curves for cue stops, sequential track joins inside cues, layered start sync.
- **Formats** — fixture files for each remaining supported format (FLAC, MP3, M4A, Ogg, APE).
