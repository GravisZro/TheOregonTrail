# Release automation

`release.yml` builds release packages on `v*` tags and can also be
started with `workflow_dispatch`.  The matrix produces:

- Linux, built in `debian:bookworm-slim`: Debian packages for the GLFW/OpenGL
  (`oregontrail`), X11 (`oregontrail-x11`) and SDL2 (`oregontrail-sdl2`)
  backends, plus matching x86-64 tarballs.
- Windows: native GDI `oregontrail.exe` for x86_64 and i686 using MSVC, with
  the static MSVC runtime.
- macOS: x86_64 Core Graphics `.app`, `.zip` and `.dmg`.
- FreeBSD and OpenBSD: native X11 builds using OSS and sndio.
- NetBSD: SDL2 build; the native X11/audio(4) target remains available on a
  full NetBSD install.
- A source tarball.

The BSD jobs run in `vmactions` virtual machines and are marked
`continue-on-error`; a VM outage does not block a release, and their artifacts
are published when the build succeeds.

Debian packages are built with `tools/package-deb.sh`.  The script generates
`Depends` from the binary's ELF dependencies with `dpkg-shlibdeps`; the Linux
GL and X11 packages add `libasound2` because miniaudio loads ALSA at runtime.
The default `oregontrail` package also installs `packaging/linux/`.

The release body is rendered from `packaging/release-notes.md`; the workflow
fills in the version and the asset links.
