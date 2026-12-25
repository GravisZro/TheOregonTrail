# Packaging metadata

- `linux/oregontrail.desktop` — desktop entry installed by the default
  `oregontrail` Debian package.
- `macos/Info.plist` — application-bundle metadata for the macOS Core
  Graphics build; `@VERSION@` is replaced by the release workflow.

The Debian package builder is `../tools/package-deb.sh`.  The release matrix that
consumes these files is `../.github/workflows/release.yml`.
