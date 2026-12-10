# Contributing to CastCue

Thanks for considering a contribution. This document covers development setup, the rules the codebase follows, and how to open pull requests.

## Development setup

Follow [docs/development/building.md](docs/development/building.md) for the full walk-through. The short version:

```bash
git clone https://github.com/pluwen/cast-cue.git
cd CastCue
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build -C Release --output-on-failure
```

Tip for some networks: if git talking to GitHub stalls or dies mid-transfer, `git config --global http.version HTTP/1.1` usually fixes it.

## Ground rules

- C++20. Format with the checked-in `.clang-format` (`clang-format -i <files>`); CI enforces it.
- Every new source file under `src/` or `tests/` starts with:

  ```cpp
  // SPDX-License-Identifier: MIT
  // SPDX-FileCopyrightText: <year> CastCue contributors
  ```

- Features and fixes come with tests. Unit tests live in `tests/unit/` and run with `ctest`; see [docs/development/testing.md](docs/development/testing.md).
- The audio callback runs on a real-time thread: **no memory allocation, no locks, no file IO, no logging** there. Cross-thread communication uses lock-free queues and atomics only.
- User-visible strings live in the language resources, never as bare literals in components; new strings are added for both English and zh-CN.
- Adding a third-party dependency means: check license compatibility, pin an exact version, add the license text under `resources/licenses/`, and update `THIRD_PARTY_NOTICES.md`. See [docs/development/licensing.md](docs/development/licensing.md).

## Commits and the DCO

- Commit messages follow Conventional Commits: `feat:`, `fix:`, `docs:`, `refactor:`, `chore:` …
- Sign your commits with `git commit -s`, which adds a `Signed-off-by` line certifying the Developer Certificate of Origin:

> By making a contribution to this project, I certify that the contribution was created in whole or in part by me and I have the right to submit it under the open source license indicated in the file; or that it is based upon previous work that, to the best of my knowledge, is covered under an appropriate open source license and I have the right under that license to submit that work with modifications; or that it was provided directly to me by some other person who certified the above. I understand and agree that this project and the contribution are public and that a record of the contribution (including my sign-off) is maintained indefinitely.

## Pull requests

1. Branch from `main` and keep changes focused.
2. CI must pass: Windows and macOS builds, tests, format and license-header checks.
3. Describe what changed and how you verified it; call out any user-visible behaviour.
4. At least one review is required before merge.

## Questions and community

[GitHub Discussions](https://github.com/pluwen/cast-cue/discussions) is open for questions, setup advice and show-experience sharing. Issue templates exist for bugs, feature requests and audio-device compatibility reports — the last one feeds the community-tested device list.
