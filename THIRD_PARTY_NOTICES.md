# Third-party notices

CastCue's own source code is licensed under the MIT license (see [LICENSE](LICENSE) at the repository root).

The official binaries link [JUCE 9](https://github.com/juce-framework/JUCE), which is available under the GNU AGPLv3 or a commercial JUCE license. CastCue uses JUCE under AGPLv3, therefore binaries built from this repository are distributed as a whole under the **GNU AGPLv3**. Copies of the applicable license texts live in [`resources/licenses/`](resources/licenses/).

| Component | Used for | License | Notes |
| --- | --- | --- | --- |
| [JUCE](https://github.com/juce-framework/JUCE) 9.0.7 | application framework: audio devices, MIDI, GUI, built-in codecs | GNU AGPLv3 or commercial JUCE license (AGPLv3 used) | pinned by release-tarball hash in `CMakeLists.txt`; determines the AGPLv3 status of distributed binaries |
| ASIO support bundled in JUCE (planned, Windows) | professional audio drivers | Steinberg license or GPLv3 | the GPLv3 option will be used, which is compatible with the AGPLv3 binary |
| [Catch2](https://github.com/catchorg/Catch2) 3.16.1 | unit tests | Boost Software License 1.0 | downloaded at build time for tests only; never distributed |
| [TagLib](https://taglib.org) 2.3.2 | tags and durations | LGPL-2.1 or MPL-1.1 (MPL-1.1 used) | pinned to the official release tarball by hash; static-linked |
| Apple ALAC decoder (planned) | ALAC fallback on Windows | Apache-2.0 | not integrated yet |
| [Monkey's Audio SDK](https://monkeysaudio.com) (planned) | APE decoding | BSD-3-Clause | versions 10.18 and newer |
| [r8brain-free-src](https://github.com/avaneev/r8brain-free-src) (planned) | high-quality resampling | MIT | optional; JUCE's built-in resampler is the default |

System audio and MIDI stacks (CoreAudio, WASAPI, Media Foundation, DirectSound, CoreMIDI, WinMM) are components of the operating system and are not distributed by this project.

## Adding a dependency

Before adding any third-party component:

1. Confirm its license is compatible with this project's structure (MIT for CastCue's own code; AGPLv3-compatible for anything that ends up in the binaries).
2. Pin it to an exact version.
3. Add the license text to `resources/licenses/`.
4. Update this file.
