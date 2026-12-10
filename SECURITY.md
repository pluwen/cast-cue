# Security policy

## Supported versions

Only the latest tagged release of CastCue receives security fixes.

## Reporting a vulnerability

Please use GitHub's private vulnerability reporting: open the repository's **Security** tab and choose “Report a vulnerability”. Do not open a public issue for anything you believe is exploitable.

We aim to acknowledge reports within 7 days and will work with you on a fix and coordinated disclosure. Credit is given in the release notes unless you prefer to stay anonymous.

## Scope notes

CastCue processes untrusted input in a few places; issues there are especially relevant:

- Audio file decoding (the app parses files of many formats, some via system codecs)
- `.castcue` project files (JSON) and saved application settings
- MIDI input handling

CastCue itself never connects to the network and collects no telemetry. Automatic update checks, if ever added, would be off by default and only query GitHub Releases.
