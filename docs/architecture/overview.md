# Architecture overview

CastCue is a native desktop application built on the JUCE framework (version 9, pinned by release-tarball hash from `CMakeLists.txt`). The build is plain CMake; there is no Projucer step.

## Modules

The code base is organised into libraries with one-way dependencies, so the rule-heavy parts (audio, control) stay testable without a user interface:

| Module | Responsibility | Depends on |
| --- | --- | --- |
| `castcue_model` | Show/Cue/Track data model, project file serialisation, undo/redo (command pattern) | JUCE core modules |
| `castcue_audio` | Audio engine: device management, playback graph, gain ramps, fades, resampling, limiter, metering | JUCE audio modules |
| `castcue_formats` | Format registration and decoding, tag reading | `castcue_audio` |
| `castcue_control` | Transport state machine (standby, GO, stops), MIDI mapping, shortcut dispatch | `castcue_model`, `castcue_audio` |
| `castcue_ui` | All interface components and the shared LookAndFeel | JUCE GUI modules, `castcue_control` |
| `castcue_app` | Entry point, main window, settings persistence, platform integration | all of the above |

At the current stage the everyday-mode path is complete end to end, and the show-mode path has landed its first iteration: `castcue_model` (playlist data, natural ordering, Show/Cue editing with undo/redo and JSON project serialisation), `castcue_formats` (decoders via JUCE plus TagLib metadata), `castcue_audio` (gain ramps, buffering voices, gapless hand-over, multi-voice show playback, metering, device management), `castcue_control` (the playlist controller and the show transport state machine) and `castcue_ui`/`castcue_app` (interface and persistence). MIDI mapping and shortcut dispatch arrive with the next milestones.

## Input flow

Every control input — mouse buttons, keyboard shortcuts, MIDI messages — is normalised into the same command vocabulary and dispatched from `castcue_control`. The interface never drives the audio engine directly. This keeps MIDI, keyboard and on-screen controls behaving identically, and makes the control logic testable headlessly.

## Audio engine shape (planned)

- Each playing cue is a *voice* holding one or more track voices: decoder → pre-buffer → resampler → gain envelope.
- Voices sum on the main bus, pass through master gain and an optional limiter, then go to the configured output channel pair.
- Preview playback uses its own voice and mixer bus routed to the monitor output.
- One gain-ramp implementation handles every volume change, so starts, stops and fades cannot click.

## Threading model

- The audio callback runs on a real-time thread: no memory allocation, no locks, no file IO, no logging there.
- Audio ↔ UI communication uses lock-free queues and atomics.
- Decoding runs on background threads feeding ring buffers.
- Level meters write atomics from the audio side; the UI reads them at roughly 30 fps.

## Repository layout

```
CastCue/
├── CMakeLists.txt              # build entry; pins third-party versions
├── LICENSE                     # MIT, covers CastCue's own code
├── THIRD_PARTY_NOTICES.md      # dependency list and binary license status
├── README.md / README.zh-CN.md
├── CONTRIBUTING.md  CODE_OF_CONDUCT.md  SECURITY.md  CHANGELOG.md
├── .github/                    # CI workflow, issue and PR templates
├── .clang-format  .clang-tidy
├── src/app/                    # application shell: entry point + main window
├── tests/                      # Catch2 unit tests
├── scripts/                    # build and CI helper scripts
├── docs/                       # architecture, development, user guide (as milestones land)
├── resources/                  # icons, language resources, license texts
└── packaging/                  # installers and bundles (later milestones)
```

## Where things are heading

Development proceeds in milestones — playback first, then show mode, show control, professional output, and finally packaging and localisation. What has landed is described in [CHANGELOG](../../CHANGELOG.md); how everything is verified is described in [docs/development/testing.md](../development/testing.md).
