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

## Planned categories

As features land, tests follow this structure:

- **Model** — project file serialisation round-trips, undo/redo behaviour.
- **Control** — the transport state machine (standby, GO, all stop paths) driven headlessly.
- **MIDI** — mapping parsing and trigger rules.
- **Audio (offline renders)** — fade curves, click-free transitions, sequential track joins, layered starts; rendered without opening a sound card.
- **Formats** — one short fixture file per supported format, checked for decodability and duration.

Test audio fixtures will live under `tests/audio/`.
