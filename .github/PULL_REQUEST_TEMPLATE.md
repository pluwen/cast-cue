## Summary

<!-- What does this change do, and why? -->

## Change type

- [ ] Feature
- [ ] Bug fix
- [ ] Refactor
- [ ] Documentation
- [ ] Build / CI

## How it was verified

<!-- Build/test commands you ran, and manual steps to see the change. -->

## Checklist

- [ ] Builds and tests pass locally (`cmake --build`, `ctest`)
- [ ] Code follows `.clang-format` (`clang-format -i <files>`)
- [ ] New source files start with the MIT SPDX header
- [ ] New user-visible strings exist in both the English and zh-CN language resources
- [ ] New third-party dependencies are pinned, license-checked and recorded in `THIRD_PARTY_NOTICES.md`
- [ ] Docs under `docs/` updated where behaviour changed
- [ ] Commits are DCO signed (`git commit -s`)

## Audio-path changes

<!-- If the audio callback code was touched: confirm it does no memory
     allocation, no locking, no file IO and no logging. -->
