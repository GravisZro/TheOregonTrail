# Packaging metadata

- `linux/oregontrail.desktop` — desktop entry installed by the default
  `oregontrail` Debian package.
- `macos/Info.plist` — application-bundle metadata for the macOS Core
  Graphics build; `@VERSION@` is replaced by the release workflow.
- `release-notes.md` — release body template.  The release workflow fills in
  `@VERSION@`, `@ASSET_URL@` and `@ALL_ASSETS_URL@`.

The Debian package builder is `../tools/package-deb.sh`.  The release matrix that
consumes these files is `../.github/workflows/release.yml`.
