# The Incredibles: Rise of the Underminer

[![Build Status]][actions] [![US Progress]][treemap] [![EU Progress]][treemap] [![JP Progress]][treemap] [![RenderWare Progress]][treemap] [![Dolphin Progress]][treemap] <!--[![Code Progress]][progress] [![Data Progress]][progress]--> [![Discord Badge]][discord]

[Build Status]: https://github.com/seilc/rotu/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/seilc/rotu/actions/workflows/build.yml
[US Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frotu%2FUS.json
[EU Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frotu%2FEU.json
[JP Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frotu%2FJP.json
[RenderWare Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frotu%2FRenderWare.json
[Dolphin Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frotu%2FDolphin.json
[treemap]: https://seilc.github.io/rotu/treemap.png
<!--
decomp.dev progress badges (hidden until the project is registered on decomp.dev)
See https://decomp.dev/api for an API overview.
-->
[Code Progress]: https://decomp.dev/seilc/rotu.svg?mode=shield&measure=code&label=Code
[Data Progress]: https://decomp.dev/seilc/rotu.svg?mode=shield&measure=data&label=Data
[progress]: https://decomp.dev/seilc/rotu
[Discord Badge]: https://img.shields.io/discord/829152115322257436?color=%237289DA&logo=discord&logoColor=%23FFFFFF
[discord]: https://discord.gg/dVbGFdYU6A

A decompilation of *The Incredibles: Rise of the Underminer* for the GameCube. All of Heavy Iron's code is decompiled, the engine included, and each version matches its original executable.

The game runs on [EvilEngine](https://heavyironmodding.org/wiki/EvilEngine), Heavy Iron Studios' (unofficially named) game engine for the PlayStation 2, GameCube, and Xbox. Most of the engine code comes from the [Ratatouille prototype](https://github.com/seilc/rat) decompilation, since both games share the engine. The game can also be built from [evilengine](https://github.com/seilc/evilengine), which merges the decompilations of the EvilEngine games into one source tree.

![Progress treemap][treemap]

This repository does **not** contain any game assets or assembly whatsoever. An existing copy of the game is required.

This project was set up with the help of an LLM. New code is decompiled with its help, then reviewed and checked against the original binaries. Most of the code that comes from Ratatouille was decompiled there by hand, before October 21, 2026. Names, types, and the layout of the source may still be guesses where the binaries don't show them.

## Versions

| Version | Disc ID | What it is |
| --- | --- | --- |
| `US` | `GIQE78` | USA |
| `EU` | `GIQX78`<br>`GIQY78` | Europe (English/French)<br>Europe (French/German) |
| `JP` | `GIQJ8P` | Japan (*Mr. Incredible: Kyouteki Underminer Toujou*) |

## Dependencies

### Windows

On Windows, it's **highly recommended** to use native tooling. WSL or msys2 are **not** required.  
When running under WSL, [objdiff](#diffing) is unable to get filesystem notifications for automatic rebuilds.

- Install [Python](https://www.python.org/downloads/) and add it to `%PATH%`.
  - Also available from the [Windows Store](https://apps.microsoft.com/store/detail/python-311/9NRWMJP3717K).
- Download [ninja](https://github.com/ninja-build/ninja/releases) and add it to `%PATH%`.
  - Quick install via pip: `pip install ninja`

### macOS

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages):

  ```sh
  brew install ninja
  ```

- Install [wine-crossover](https://github.com/Gcenx/homebrew-wine):

  ```sh
  brew install --cask --no-quarantine gcenx/wine/wine-crossover
  ```

After OS upgrades, if macOS complains about `Wine Crossover.app` being unverified, you can unquarantine it using:

```sh
sudo xattr -rd com.apple.quarantine '/Applications/Wine Crossover.app'
```

### Linux

- Install [ninja](https://github.com/ninja-build/ninja/wiki/Pre-built-Ninja-packages).
- For non-x86(_64) platforms: Install wine from your package manager.
  - For x86(_64), [wibo](https://github.com/decompals/wibo), a minimal 32-bit Windows binary wrapper, will be automatically downloaded and used.

## Building

- Clone the repository:

  ```sh
  git clone https://github.com/seilc/rotu.git
  ```

- Using [Dolphin Emulator](https://dolphin-emu.org/), extract your game to `orig/<VERSION>`, such as `orig/US`, with the version from the table above.
  - To save space, the only necessary file is `sys/main.dol`. Any others can be deleted.
- Configure:

  ```sh
  python configure.py          # USA
  python configure.py -v EU    # Europe
  python configure.py -v JP    # Japan
  ```

- Build:

  ```sh
  ninja
  ```

  The game's executable is written to `build/<VERSION>/main.dol`.

## Running

To run a build, copy its executable over `sys/main.dol` in a full extracted copy of the disc, then open that file in Dolphin.

## Code style

The code is formatted by hand, not with clang-format. Most of it comes from the Ratatouille decompilation and keeps its layout, so some of it looks inconsistent on purpose.

Please don't run an auto-formatter over the C/C++ source. New code uses 4-space indents, puts function braces on their own line, and keeps control-statement braces on the same line.

## Source markers

Each disc ships an ELF with the game's symbols, which names every function the game links. A function missing from it was deadstripped. The game's source gives such a function a body only where the body changes the built game, like a string kept in its original place. The RenderWare and Dolphin files in `src/rwsdk` and `src/dolphin` keep the code of most of their deadstripped functions, with no marker.

Comments in the source mark what the original binaries don't fully show:

| Comment | Meaning |
|---|---|
| `// UNUSED` after a declaration | The function isn't in the game's symbols, so it was deadstripped. |
| `// UNUSED (code from Rat GC)` above a body | A deadstripped function whose code another Heavy Iron game kept. The comment names those games, newest first. |
| `// UNUSED (reconstruction)` above a body | Our own body for deadstripped code. Where Ratatouille's map files and debug info describe the function, it is Ratatouille's exact reconstruction, without the debug code. |
| `// GUESSED NAME` | A name we chose, because no binary or debug info gives it. `// GUESSED NAMES` on a line of its own covers the lines below it. |
| `// FAKEMATCH: <kinds>` | Code written only to make the build match, which Heavy Iron most likely didn't write. The kinds say which part. |

## Diffing

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set `Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source files, headers, `configure.py`, `splits.txt` or `symbols.txt`.

## Credits

**[@encounter](https://github.com/encounter)** -
Creating [decomp-toolkit](https://github.com/encounter/decomp-toolkit), [dtk-template](https://github.com/encounter/dtk-template), and [objdiff](https://github.com/encounter/objdiff).

Code from the [Ratatouille prototype](https://github.com/seilc/rat) decompilation is credited in that repository.
