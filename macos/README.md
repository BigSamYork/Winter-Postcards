# Winter Postcards for Mac

The player and screensaver are separate downloads of the same silent, offline
show. Each bundle contains both Apple silicon (`arm64`) and Intel (`x86_64`)
code, all the artwork and the compiled Metal shaders. Both require macOS 13
Ventura or later and a Metal-capable graphics device. Neither uses Wine,
Rosetta on Apple silicon, a video loop, or a separately installed copy of the
Windows player.

- **Player:** extract the player ZIP, move **Winter Postcards.app** to
  Applications and open it. It opens full screen. Press **Esc** to close,
  **P** to pause, **Space/Right** to fade to the next scene, **N** to cut,
  **G** for projector framing, **B/Y** for the bear/Yeti calls, and
  **A / 0–9** for the original/variable/fixed holds. **Control–Command–F**
  switches between full screen and a window. From Terminal, for example:
  `open -a "Winter Postcards" --args --window` or
  `open -a "Winter Postcards" --args --garage`.
- **Idle screensaver:** extract the screensaver ZIP, double-click
  **Winter Postcards.saver** and follow macOS's installation prompt. Select
  Winter Postcards in System Settings' **Screen Saver** settings. macOS manages
  preview, idle activation and dismissal. You don't need the app for this.

**Signing:** the GitHub builds use an ad-hoc code signature for bundle
integrity. They are **not Apple Developer ID signed or notarized**. Gatekeeper
or a managed Mac can block them. Don't disable system protections. You can
build from the published source or sign and notarize your own build using your
organization's approved process. [Apple's guidance](https://support.apple.com/en-us/102445).

## Rebuild on macOS

Use Xcode with Apple's macOS SDK and Metal compiler, Python 3, zlib from the
system SDK, and the two build-only shader tools shown below. In the repository
root, with the [official 1.4.4 Windows EXE](https://github.com/BigSamYork/Winter-Postcards/releases/download/v1.4.4/WinterPostcards.exe)
saved in Downloads:

```sh
brew install glslang spirv-cross
python3 macos/build.py "$HOME/Downloads/WinterPostcards.exe"
bash macos/verify.sh macos/build
```

The build checks the EXE's pinned SHA-256, reads its resources **as data**
(it never executes the EXE), and compiles the original HLSL to Metal libraries.
Use `--out /path/to/new/output` for a subsequent build. The two
`WinterPostcards-macOS-universal-*.zip` files are distributable; `WPVerify`
is a developer test executable and is not required for playback.

The verification checks both binary slices and signatures in the **unpacked
downloads**, runs the four-hour route in accelerated time, loads the real
ScreenSaver.framework principal class and exercises the live renderer.
The [native build workflow](../.github/workflows/macos.yml) builds on Intel
and tests the same archives on Apple silicon. The existing [software and
artwork terms](../ASSET-NOTICES.md) also apply on Mac.

Maintainers can run that workflow manually against the published Windows
release tag with **publish** selected. The release step checks the archived
digests and does not replace existing downloads. If GitHub cannot allocate
an ARM runner, an Intel-tested universal build is labeled as a preview;
an actual renderer or bundle test failure prevents publication.
If GitHub cancels a queued runner and skips the release job, a maintainer
can dispatch **publish** from `main` with **verified_run** set to that
tag's run ID. It promotes the existing checked archives without rebuilding
them and applies the same source, runtime-test and checksum requirements.
