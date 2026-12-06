The Incredibles: Rise of the Underminer (GameCube)  
[![Build Status]][actions] [![GIQE78 Progress]][treemap] <!--[![Code Progress]][progress] [![Data Progress]][progress]--> [![Discord Badge]][discord]
=============

[Build Status]: https://github.com/seilc/rotu/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/seilc/rotu/actions/workflows/build.yml
[GIQE78 Progress]: https://img.shields.io/endpoint?url=https%3A%2F%2Fseilc.github.io%2Frotu%2FGIQE78.json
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

A work-in-progress matching decompilation of *The Incredibles: Rise of the Underminer* for the GameCube,
built on Heavy Iron's EvilEngine. Much of the engine is shared with the
[Ratatouille prototype decomp](https://github.com/seilc/rat), which this project ports matched code from.

![Progress treemap][treemap]

This repository does **not** contain any game assets or assembly whatsoever. An existing copy of the game is required.

Full disclosure: this project is AI-assisted. It was set up with the help of an LLM, and new code is decompiled with
its help, then reviewed and checked against the original binary. Most of the code ported from Rat was
decompiled by hand there, before Rat started using AI on October 21, 2026. Matching code is byte-identical to the
original, but names, types and source structure beyond what the binary and its debug info prove may be guesses.

Supported versions:

- `GIQE78` - Rise of the Underminer (USA), retail (SHA-1 `ef1087df2c1f04bf820b975483adf0d0d3f4d8bf`)
- `GIQX78` - Rise of the Underminer (Europe), retail (SHA-1 `a1d7029b04a15ebf664d63f0867e33bc2f69c1dd`); the
  `GIQY78` disc has the same `main.dol`

Building
========

- Install Python 3 and ninja (on Linux/macOS also [wibo](https://github.com/decompals/wibo) or wine; `configure.py`
  downloads wibo automatically).
- Copy `sys/main.dol` from the disc to `orig/<version>/sys/main.dol` (its SHA-1 is listed above).
- Run `python configure.py`, then `ninja`. To build a version other than `GIQE78`, pass it with `--version`.

The project is built with [decomp-toolkit](https://github.com/encounter/decomp-toolkit) on the
[dtk-template](https://github.com/encounter/dtk-template) layout; [objdiff](https://github.com/encounter/objdiff)
reads the generated `objdiff.json`.

Credits
=======

Most of the code here is ported from the [Ratatouille prototype decomp](https://github.com/seilc/rat), whose
contributors are credited there.
