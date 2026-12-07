# Winter Postcards

Winter Postcards is a silent, offline holiday show and Windows screensaver. A family of polar bears plays on the ice, skaters circle a forest pond, and Santa crosses a canyon above a moving river. The player shuffles 30 photographic settings and keeps the animation moving through scene changes.

**[Download Winter Postcards 1.4.1 for Windows x64](https://github.com/BigSamYork/Winter-Postcards/releases/tag/v1.4.1)**. Extract the ZIP, then double-click `WinterPostcards.exe`. To install the idle screensaver instead, right-click `WinterPostcards.scr` and select **Install**. No internet connection or speakers are needed for playback. Requires Windows 10/11 x64 and a Direct3D 11 feature-level 11.0 hardware driver.

| Key | Action |
|---|---|
| Right / Space | Fade to the next scene |
| N / Page Down | Cut to the next scene |
| P / Pause | Pause or resume |
| A | Restore story-specific timing so longer performances can finish |
| 1-9 / 0 | Choose 10-90 second holds / variable 60-120 second holds |
| B / Y | Request bears / the Yeti on a suitable snowy trail |
| G | Toggle garage-door framing: 200 black rows above the active 1280 x 600 picture on a 1280 x 800 projector |
| Esc | Exit |

Use `/w` to open a window or `/garage` to start the full-screen projector layout. The release includes the full user manual, a 39-second preview, and before-and-after motion studies. Scenes can recur; the player does not shut down at four hours.

In 1.4.1, the named-town storefront has a one-in-four chance of a snowy owl flying in, circling and leaving. Trail visitors walk through at full opacity; polar bears stay out of the Nativity. Watch for seeded icicles, the snowman's coal smile, rippling shoreline reflections, and new arrivals at the wreath door and market. At Glacier the automatic fade waits for the finished tree's 30-second light show; manual next-scene keys still work.

## Build the player

This repository contains the C++17 player, HLSL shaders, animation rigs, and native scene checks. Original photography, raw art projects, and large runtime packs are not stored in Git. To rebuild with the same art, restore the packed resources locally from the **official 1.4.1 EXE**. The restore tool checks its SHA-256 and reads it as data; it does not run the downloaded program.

On Windows x64, install Visual Studio C++ Build Tools (MSVC x64), a Windows SDK with `fxc.exe` and `rc.exe`, and Python 3 for the restore step. From the repository root:

```powershell
py -3 .\tools\restore_assets.py "C:\Downloads\WinterPostcards.exe"
.\build.cmd
.\out\WinterPostcards.exe /w
```

Select the EXE from the **extracted release ZIP**, not an unrelated EXE or your own rebuild. Only original runtime resources are restored; every shader is compiled from source. `build.cmd` also runs the parcel handoff check. Compiler and SDK versions can affect binary hashes. Python is not a playback requirement.

## Licensing

The [MIT License](LICENSE) covers the original player and shader source. The images, character assets, textures, and embedded media are **not relicensed as MIT**. See [asset notices](ASSET-NOTICES.md) and the [credits](credits) for their respective terms. Public distribution of the finished show is not a blanket grant to republish its individual pictures.
