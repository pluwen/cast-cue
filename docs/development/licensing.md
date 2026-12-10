# Licensing

CastCue uses a two-layer license structure:

- **Source code** written for CastCue is MIT-licensed. `LICENSE` at the repository root covers it, and every source file carries an `SPDX-License-Identifier: MIT` header.
- **Binaries** link JUCE 9. JUCE is dual-licensed: GNU AGPLv3, or a paid commercial JUCE license. CastCue uses JUCE under AGPLv3, which makes the whole published binary AGPLv3. That combination is intentional: CastCue stays open source and reusable, and anyone who wants a closed-source fork must buy a JUCE commercial license or replace JUCE.

`MIT` and `GPLv3` are both compatible with being combined into an AGPLv3 work, so this structure is legal and keeps every piece licensed clearly.

## Practical rules

1. Every new file under `src/` or `tests/` starts with the SPDX header:

   ```cpp
   // SPDX-License-Identifier: MIT
   // SPDX-FileCopyrightText: <year> CastCue contributors
   ```

   CI enforces this with `scripts/check_spdx.cmake`.

2. Before adding any third-party dependency: check that its license fits (MIT or permissive for our code; AGPLv3-compatible for anything linked into binaries), pin an exact version, add its license text under `resources/licenses/`, and record it in [`THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md).

3. Never copy code from sources with unclear or incompatible licenses.

When ASIO support is enabled on Windows, the GPLv3 option of the ASIO code bundled with JUCE will be used; GPLv3 is compatible with the AGPLv3 binary requirement.

License texts shipped with the project live in `resources/licenses/`.
