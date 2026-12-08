# Winter Postcards

Winter Postcards is a silent, offline holiday show and screensaver for Windows and Mac. A family of polar bears plays on the ice, skaters circle a forest pond, and Santa crosses a canyon above a moving river. The player shuffles 30 photographic settings and keeps the animation moving through scene changes.

**[Windows player (.exe)](https://github.com/BigSamYork/Winter-Postcards/releases/download/v1.4.4/WinterPostcards.exe)** · **[Windows screensaver (.scr)](https://github.com/BigSamYork/Winter-Postcards/releases/download/v1.4.4/WinterPostcards.scr)**. Download either file directly; there is no ZIP to extract. Double-click the EXE to play, or right-click the SCR and select **Install**. No internet connection or speakers are needed for playback. Requires Windows 10/11 x64 and a Direct3D 11 feature-level 11.0 hardware driver.

**[Mac player (.app ZIP)](https://github.com/BigSamYork/Winter-Postcards/releases/download/macos-v1.4.4-1/WinterPostcards-macOS-universal-player.zip)** · **[Mac screensaver (.saver ZIP)](https://github.com/BigSamYork/Winter-Postcards/releases/download/macos-v1.4.4-1/WinterPostcards-macOS-universal-screensaver.zip)**. Universal preview builds for macOS 13 or later with Metal. The app, saver and all 23 live stories were tested on Intel; the Apple silicon slice was compiled and verified in each archive, but GitHub could not allocate an ARM runner for playback testing. The bundles are ad-hoc signed, not notarized. See [Mac installation, controls and build instructions](macos/README.md).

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

Use `/w` or `/garage` on Windows, or `--window` or `--garage` on Mac. Scenes can recur; the player does not shut down at four hours. The program and screensaver each contain the full show and the software and media notices.

In [1.4.4](https://github.com/BigSamYork/Winter-Postcards/releases/tag/v1.4.4), the elves decorate the fir all the way down with glass, ribbon, candy canes, bells and 202 lamps. Yellowstone's waterfall drops into moving mist and the river follows the canyon bends. The meadow fire sits on a distant snow shelf and the shoppers have separate routes. Watch the builders crouch to roll snow, admire their snowman and start a playful snowball fight. All sleds descend the same way; a rider who stops hauls the sled back uphill. The baby in the manger has a photo-textured face on infant-age geometry.

In [1.4.3](https://github.com/BigSamYork/Winter-Postcards/releases/tag/v1.4.3), watch the neighbors build a snowman outside the brick houses, Claudia ride the sledding hill, and elves decorate the rebuilt station cabin. Superior Shore can appear as open water or as a frozen skating scene with a different cast. Walkers take quieter steps and occasionally glance, blink and smile. The owl banks into broader turns and the Yeti can top the meadow firs as well as the Cathedral ones.

In 1.4.2 the Banff pedestrians and Candle & Clove shoppers stay on the street and turn at the foreground junction. The snowy owl climbs while flapping and descends while gliding. At Lantern Court, the door-height snowball players can run, duck, fall and get back up; their boots leave tracks. The mother bear wears a Santa hat and her cubs have different Christmas sweaters. The Yeti places a star on each Cathedral fir and leaves them there. At Glacier, the elves install 24 ornaments and 14 strands of nine lights on the taller tree. A campfire sometimes burns on the left, and the automatic fade waits for the finished tree's 30-second light show.

Claudia's winter model has defined cheekbones, a stronger jaw, blue-grey eyes and light freckles, with her Christmas-red streak opposite the gold star. Her AI sweater is paired with black leggings, a black skirt over leggings, or black snow pants, chosen once per visit. The [character gallery](https://claudia.gallery/claudia/) was a visual reference, not a source of player textures.

## Build the player

This repository contains the C++17 player, HLSL shaders, animation rigs, and native scene checks. Original photography, raw art projects, and large runtime packs are not stored in Git. To rebuild with the same art, restore the packed resources locally from the **official 1.4.4 EXE**. The restore tool checks its SHA-256 and reads it as data; it does not run the downloaded program.

On Windows x64, install Visual Studio C++ Build Tools (MSVC x64), a Windows SDK with `fxc.exe` and `rc.exe`, and Python 3 for the restore step. From the repository root:

```powershell
py -3 .\tools\restore_assets.py "C:\Downloads\WinterPostcards.exe"
.\build.cmd
.\out\WinterPostcards.exe /w
```

Select the EXE from the **1.4.4 release**, not an unrelated EXE or your own rebuild. Only runtime artwork is restored; every shader is compiled from source. `build.cmd` also runs the parcel handoff check. Compiler and SDK versions can affect binary hashes. Python is not a playback requirement.

## Licensing

The [MIT License](LICENSE) covers the original player and shader source. The images, character assets, textures, and embedded media are **not relicensed as MIT**. See [asset notices](ASSET-NOTICES.md) and the [credits](credits) for their respective terms. Public distribution of the finished show is not a blanket grant to republish its individual pictures.
