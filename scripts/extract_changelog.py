#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 CastCue contributors

"""Extracts one version's release notes from CHANGELOG.md.

Usage: extract_changelog.py <version>

Prints the section body for `## [<version>] - <date>` (English first, then
Chinese), ending before the next `## [` heading. Exits non-zero when the
version has no section, which the release workflow treats as a failure.
"""
import re
import sys


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: extract_changelog.py <version>", file=sys.stderr)
        return 2

    version = sys.argv[1]
    text = open("CHANGELOG.md", encoding="utf-8").read()

    heading = re.compile(r"^## \[" + re.escape(version) + r"\] - \d{4}-\d{2}-\d{2}\s*$", re.M)
    match = heading.search(text)
    if match is None:
        print(f"CHANGELOG.md has no section for version {version}", file=sys.stderr)
        return 1

    section_start = match.start()
    next_heading = re.compile(r"^## \[", re.M).search(text, match.end())
    section_end = next_heading.start() if next_heading else len(text)
    print(text[section_start:section_end].strip())
    return 0


if __name__ == "__main__":
    sys.exit(main())
