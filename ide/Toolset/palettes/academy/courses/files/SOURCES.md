# The games course's pictures and models

The Academy's course "Make a game" (`../04-games.txt`) loads these
files with `academyFile`. All of them are Kenney's (https://kenney.nl),
released under CC0 1.0 (public domain).

The 2D platformer's sprite sheets are from the pack Platformer Pack
Redux, copied unchanged from the xTalk Suite's `box2dxt/Spritesheets`.

| File | What the course uses it for |
|---|---|
| `alienGreen.png`, `alienGreen.xml` | the hero: standing, walking and jumping |
| `items_sheet.png`, `items_sheet.xml` | the coins, the spikes and the flag |

The 3D platformer's models are from Kenney's Starter Kit 3D Platformer
and Starter Kit City Builder (the trees), the ones the xTalk Suite's
game Orb Island plays with (`box3dxt/examples/models/`, at the suite's
commit b08e6159ad28edaed71224a3dc36950e1d35b3c0, whose README there
names each kit's commit). `tools/ci/academy-models.py` made each one
an OBJ model (`.obj`) and its colours (`.mtl`) with the suite's own
converter, `box3dxt/tools/build-game-models.py`: each triangle takes
the colour of its cell of Kenney's palette picture, and each model is
fitted to the box the lessons put it on.

| File | Made from | What the course uses it for |
|---|---|---|
| `hero.obj`, `hero.mtl` | `character.glb` | the hero, 1.6 m tall |
| `platform.obj`, `platform.mtl` | `platform.glb` | the platforms, 3 by 0.6 by 3 m |
| `island.obj`, `island.mtl` | `platform-grass-large-round.glb` | the island the hero starts on, 12 by 1 by 12 m |
| `flag.obj`, `flag.mtl` | `flag.glb` | the flag at the end, 2.4 m tall |
| `cloud.obj`, `cloud.mtl` | `cloud.glb` | the clouds |
| `trees.obj`, `trees.mtl` | `grass-trees-tall.glb` (City Builder), its square of ground left out | the trees on the island |
