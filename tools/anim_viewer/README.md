# Animation viewer (prototype)

Plays the game's real move animations in a web page and times them. The page runs
a build of this ROM inside mGBA, so nothing is redrawn or imitated.

```bash
npm install
npm run rom   # builds the viewer ROM; run it again after changing the game
npm run dev   # http://localhost:5178
```

## How it works

- `build_rom.py` copies the source to `build/source`, patches the copy, and builds
  `public/anim_viewer.gba`. The real source is only read. If the game code it
  patches changes, the script stops and says which text it couldn't find.
- `rom/anim_viewer.inc.c` is the added code. It boots into a wild battle, waits for
  a request, plays the move the way a real turn does, and logs the frame counts.
- `src/viewer.ts` saves the emulator's state once the battle is at rest. To play a
  move it writes the request into that state and loads it, so every playback starts
  from the same moment.
- The move list, `public/moves.json`, comes from the game's source during `npm run rom`.
  Moves whose animation depends on the turn or hit (Fly, Double Slap, Spit Up) get one
  entry per part.
- "Time the moves" plays everything unpaced and muted, about a minute per side. Times
  are saved to `timings.json` as they come in, through the dev server (`timings-file.ts`).

## Game speed

The **Normal / Fast** switch sets the game's own GAME SPEED option before each playback, so
it shows exactly what a battle would. Fast versions live in the game's source:

- `data/battle_anim_scripts_fast.inc`: the shorter scripts, with notes on how to write them.
- `src/data/battle_anim_fast.h`: which moves have one. Moves that aren't listed play their
  normal animation at every speed.

Two helpers for working on new ones:

- `dev/film.mjs` films an animation frame by frame, records its sound, and checks that it
  leaves the screen as it was and cleans up all its sprites. Instructions are at the top of the file.
- `dev/shorten_sound.py` makes a shorter copy of a sound and registers it, e.g.
  `python3 dev/shorten_sound.py se_m_surf 0.8`.

## timings.json

One line per animation, with a time for each attacking side (`playerFast` and `opponentFast`
are the fast version):

```json
{"move":52,"turn":0,"name":"Ember","player":{"visual":68,"total":69,"rom":"7b12c8a5"},"opponent":{...}}
```

`visual` and `total` are frames; divide by `framesPerSecond` for seconds. `rom` says which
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
