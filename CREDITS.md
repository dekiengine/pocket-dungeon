# Credits

Who made what Pocket Dungeon is made of.

- **monogram** by datagoblin: the pixel font of the title, the HUD and the
  numbers, baked into `src/render/Font.gen.h` by `tools/bake_font.py`.
  Licence: [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- **JetBrains Mono** by JetBrains: `assets/fonts/JetBrainsMono-Regular.ttf`,
  and the smooth text of the menus and messages, baked into
  `src/render/SmoothFont.gen.h` by `tools/bake_smooth_font.py`.
  Licence: SIL Open Font License 1.1, in `licenses/OFL-JetBrainsMono.txt`
  (<https://github.com/JetBrains/JetBrainsMono>).
- **The pictures** (walls, floors, monsters, things, the town): made by
  Kirbyrawr with AI assistance ([PixelLab](https://www.pixellab.ai)), then
  worked into the game's tiles by `tools/make_tiles.py`, `tools/make_walls.py`
  and `tools/make_used.py`, and baked into `src/render/Textures.gen.h` by
  `tools/bake_textures.py`.
- **The sounds and the title tune**: made by Kirbyrawr with AI assistance,
  written as notes in `src/sound/Chip.cpp` and played by the game's own code
  as it runs: there are no sound files.

## Licence

Pocket Dungeon's code and art are under the Apache License 2.0, the same as
the Deki engine: see [`LICENSE`](LICENSE). The fonts keep their own licences,
above.
