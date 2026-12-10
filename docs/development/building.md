# Building CastCue

## Prerequisites

Common to all platforms:

- git
- CMake 3.24 or newer
- a C++20 toolchain
- network access on the first configure: the pinned JUCE and Catch2 release tarballs are downloaded then (about 27 MB total) and cached inside the build directory

Per platform:

- **Windows:** Visual Studio 2019 or 2022 with the “Desktop development with C++” workload (MinGW is not supported by JUCE).
- **macOS:** Xcode 12.4 or newer, or the matching Command Line Tools. JUCE 9 supports macOS deployment targets down to 10.11; CastCue targets macOS 11 Big Sur and newer.

## Get the source

```bash
git clone https://github.com/pluwen/cast-cue.git
cd CastCue
```

There are no git submodules. Third-party versions are pinned by tarball URL and SHA-256 hash in the root `CMakeLists.txt`.

> Network tip: on some networks git transfers to GitHub stall or die mid-transfer. `git config --global http.version HTTP/1.1` usually fixes it.

## Configure, build, test

macOS or Linux with Ninja:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Windows with the Visual Studio generator:

```bash
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

macOS universal build (Intel + Apple silicon in one binary):

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

The macOS deployment target defaults to 11.0 and can be overridden with `CMAKE_OSX_DEPLOYMENT_TARGET`.

## Where the app ends up

- macOS: `build/src/app/CastCue_artefacts/<Config>/CastCue.app`
- Windows: `build/src/app/CastCue_artefacts/<Config>/CastCue.exe`

(`<Config>` is `Release` or `Debug`; with single-config generators the build type was already fixed at configure time.)

## Offline and mirror builds

If GitHub is slow or unreachable from your machine, point CMake at local copies of the pinned tarballs (unpacked, directories containing their own `CMakeLists.txt`):

```bash
cmake -S . -B build \
    -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE-9.0.7 \
    -DFETCHCONTENT_SOURCE_DIR_CATCH2=/path/to/Catch2-3.16.1 \
    -DFETCHCONTENT_SOURCE_DIR_TAGLIB=/path/to/taglib-2.3.2
```

TagLib must be the official release tarball (`taglib-2.3.2.tar.gz` from its GitHub releases), which bundles its utfcpp dependency; the plain source snapshot does not.

Keep the unpacked versions outside the repository tree; the cache under `build/` means the download only happens once per build tree.

## IDE notes

- CLion and VS Code (CMake Tools) open the repository root directly.
- Visual Studio: open the folder, or generate a solution with the configure command above and open `build/CastCue.sln`.

## Troubleshooting

- **Configure re-downloads after every clean.** The FetchContent cache lives inside the build directory. Reuse a build tree, or set `FETCHCONTENT_BASE_DIR` to a stable location.
- **Xcode version warnings on macOS.** Anything from Xcode 12.4 on works; older Command Line Tools do not ship a full enough SDK.
- **juceaide build errors.** JUCE builds a small helper tool during configure; this needs the same toolchain as the main build, so make sure the compiler works for plain C++ first.
