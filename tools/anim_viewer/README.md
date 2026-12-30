# Animation viewer (prototype)

Plays the game's real animations in a web page and times them. The page runs a build
of this ROM inside mGBA, so nothing is redrawn or imitated.

Each kind of animation has its own page:

| Page | What's on it |
|---|---|
| Attack animations | every move |
| Status conditions | poison, sleep, confusion, trapping moves… |
| Battle effects | stat changes, weather, items, HP and EXP bars, Safari Zone, ghosts |
| Poké Balls and switching | every ball, sending out, withdrawing, fainting |
| Battle start | the 18 transitions, the intro on each terrain, whole starts from the map |
| Battle end | running, winning, catching, leveling up, whiting out |
| Menus | start menu, Pokédex, party, bag, PC, shop, key items, naming, help |
| Map changes | doors, stairs, caves, warps, Fly, place names, first looks |
| Field effects | emotes, footprints, surfing, field items, machines, rocks |
| Weather and scenery | map weather, and moving water, flowers and fountains |
| Full-screen scenes | intro, Oak's speech, evolution, eggs, trades, Hall of Fame, credits, slots |

Animations marked **Unused** are in the game's code, but nothing in the game starts them.

```bash
npm install
npm run rom   # builds the viewer ROM; run it again after changing the game
npm run dev   # http://localhost:5178
```

## How it works

- `build_rom.py` copies the source to `build/source`, patches the copy, and builds
  `public/anim_viewer.gba`. The real source is only read. If the game code it
  patches changes, the script stops and says which text it couldn't find.
- `rom/anim_viewer.inc.c` is the added code. It waits to be told what to load, plays
  moves the way a real turn does, and logs the frame counts.
- `scenes.py` lists everything that isn't a move, one line each: where it happens, what
  starts it, which buttons are pressed and when it's over. `rom/scenes.inc.c` runs them.
  They only call the game's own functions or press the buttons a player would.
- `src/viewer.ts` takes the game to where an animation starts, at high speed and out of
  sight, and saves the emulator's state there. To play, it writes the request into that
  state and loads it, so every playback starts from the same moment. All moves share one:
  a battle at rest.
- `npm run rom` also writes the lists for the page: `public/moves.json`, from the game's
  source, and `public/scenes.json`, from `scenes.py`.
  Moves whose animation depends on the turn or hit (Fly, Double Slap, Spit Up) get one
  entry per part.
- "Time the … animations" plays a page's animations unpaced and muted. Times
  are saved to `timings.json` as they come in, through the dev server (`timings-file.ts`).

## Game speed

The **Normal / Fast** switch sets the game's own GAME SPEED option before each playback, so
it shows exactly what the game would. It's on every page that has an animation with a fast
version. For moves, those live in the game's source:

- `data/battle_anim_scripts_fast.inc`: the shorter scripts, with notes on how to write them.
- `src/data/battle_anim_fast.h`: which moves, status conditions and battle effects have one.
  The others play their normal animation at every speed.

Anything else is marked with `fast=True` in `scenes.py` once it has one.

## Adding an animation

Add a line to `scenes.py`; its header explains the fields. If nothing in `rom/scenes.inc.c`
starts it yet, add a short function there. Run `npm run rom`, then check it with
`dev/review.mjs`, which films many scenes into one sheet of pictures. Instructions are at
the top of the file.

## Working on faster versions

In Claude Code, `/fast-animation` followed by the names of animations does all of this. By hand:

- `dev/film.mjs` films an animation frame by frame, records its sound, and checks that it
  leaves the screen as it was and cleans up all its sprites. Instructions are at the top of the file.
- `.claude/skills/fast-animation/scripts/battle_test.py` plays real battles with the moves you name.
- `dev/shorten_sound.py` makes a shorter copy of a sound and registers it, e.g.
  `python3 dev/shorten_sound.py se_m_surf 0.8`.

## timings.json

One line per animation, with a time for each attacking side (`playerFast` and `opponentFast`
are the fast version):

```json
{"move":52,"turn":0,"name":"Ember","player":{"visual":68,"total":69,"rom":"7b12c8a5"},"opponent":{...}}
```

Everything that isn't a move has one count of frames per side and speed, under `scenes`:

```json
{"key":"menus/bag-open","player":{"frames":56,"rom":"7b12c8a5"}}
```

`visual`, `total` and `frames` are frames; divide by `framesPerSecond` for seconds. `rom` says which
build of the game the time was measured in. When the game changes, old times are kept and
marked "older build" until you re-time them. To force a re-time, delete the file.

## What the times mean

Counted inside the ROM, in GBA frames (59.73 per second), from the start of the
move's animation script. Playback speed doesn't affect them.

- **Visuals end**: the script reached its end and no visual effect is still running.
- **Game moves on**: the battle continues. The game waits for the sound to finish
  first, for up to 90 frames.

A few scripts wait for a sound before they end (`waitsound`). That wait counts as
visual time. Text, HP bar movement and the hit flash are not included.

For everything else there is one count, from its start until the screen stops changing and
the player can act, or until the battle moves on. Text and button presses in between are
included, with buttons pressed every 10 frames, and GAME SPEED at FAST for those with one version only. Weather, moving
scenery, the title screen, Oak's speech and the credits have no fixed length.

The autosave indicator stays until the save is written, so its time varies.

## Not included

Anything that needs a second player: link battles and trades, the Union Room and the
wireless minigames. Mystery Gift and the "previously on your quest" replay aren't
included either.

## Moves shown in one version only

These also change with something other than the turn. The viewer plays one case:

| Move | Case shown |
|---|---|
| Return, Frustration | the Pokémon's starting friendship |
| Magnitude | Magnitude 7 |
| Rollout, Ice Ball, Fury Cutter | first hit |
| Seismic Toss | 50 damage |
| Weather Ball | no weather |
| Secret Power | grass |
| Present | damage, not healing |
