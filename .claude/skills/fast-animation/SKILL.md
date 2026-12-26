---
name: fast-animation
description: Make, adjust or redo the shorter version of any animation of this FireRed hack for GAME SPEED FAST - moves, status conditions, battle effects, Poké Balls, battle starts and endings, menus, map changes, field effects and full-screen scenes. Analyzes the animation, cuts it with minimal distortion, shortens its sound when needed, and checks it in the animation viewer and in automatic battles. Use when the user names one or more animations to speed up, shorten, slow down again or fix (e.g. "/fast-animation Hyper Voice, bring back both shouts", "/fast-animation the party menu").
argument-hint: <animations, or "the N longest"> [target or wishes...]
---

# Fast animations

With GAME SPEED at FAST, the game plays a shorter version of an animation when it has
one. At any other speed it plays the original, which must never change.

## The user's rules

An explicit wish in the request always wins ("50% shorter", "keep the sound",
"don't cut the second hit").

- **Study each animation and decide for that one.** No blanket speed-up.
- **Minimal distortion.** It has to still look like itself. Cut parts and skip frames
  before making motion faster. **Not in menus:** there the user prefers speed, even if it
  gets choppy or the movement is dropped completely.
- **What's cut has to fit the sound.** Make a shorter copy of the sound when the original
  would outlast the picture.
- **About 50% shorter is welcome on long ones, never a must.** Take what comes off well.
- **Leave it alone when cutting costs more than it saves**, such as quick hits with 0.1 s
  or less to gain. Always tell the user which ones you left unchanged, and why.
- **The viewer shows only the real game**, never an imitation.

## What can be asked

| Request | What to do |
|---|---|
| `/fast-animation Lick` | Make its fast version. If it has one, see what is still worth cutting |
| `/fast-animation Hyper Voice, both shouts` | Change the existing one as asked |
| `/fast-animation the 10 longest menus` | `show_animation.py --longest 10 menus` picks them |
| `/fast-animation the start of trainer battles` | One of the viewer's other categories: see below |
| `/fast-animation undo Swift` | Remove the script and register again. Its C changes and sounds stay if others use them |

Ask only when a name fits several animations and the request doesn't settle it.
Many at once (more than about 10): same steps, in one go, with the checks run on the
whole list at the end.

## Three kinds, three ways to switch

| Kind | Where it lives | How FAST gets there |
|---|---|---|
| **Moves** | Script `Move_X` in `data/battle_anim_scripts.s`, effects in `src/battle_anim_*.c` | `Move_X_Fast` in `data/battle_anim_scripts_fast.inc`, and `IsFastBattleAnim()` in the effects |
| **Status, battle effects, some switching** | Scripts `Status_X`, `General_X`, `Special_X` in the same file | The same |
| **Everything else**: menus, battle starts and endings, balls, maps, field, scenes | C code | A check of GAME SPEED in that code |

For the second and third kind **read [reference/other-animations.md](reference/other-animations.md)
first**: how to connect them, where each one's time goes, and how checking them differs.

## Workflow

Paths are from the repo's root.

### 1. Look

```bash
python3 .claude/skills/fast-animation/scripts/show_animation.py --effects "fire punch"
```

prints its times, its script with everything it calls, the fast script if there is one,
the length of its sounds, and the C code of its effects. For anything that isn't a move
or a script, it takes the viewer's key or part of it (`menus/bag-open`, `"gym leader"`).

Read the header of `data/battle_anim_scripts_fast.inc`: it has the timing of the script
commands and the known traps. The notes above each fast script say what was cut there;
look at a similar one before writing yours.

Then **watch the original**, from both sides, before deciding anything (see "The viewer").
Keep a copy of the current times for step 5:

```bash
cp tools/anim_viewer/timings.json <scratchpad>/before.json
```

### 2. Decide what to cut

In this order, stopping when it's short enough:

1. **Silence and leftovers** after the last hit, including waits for a sound nobody hears
   any more.
2. **Stretches where nothing moves** (`still()` lists them), and black screens.
3. **Repeats**: 3 flashes instead of 5, 12 flames instead of 22. Keep the first and last
   of a series that grows.
4. **Overlap**: start the next part while the last one fades out.
5. **Parts off screen**, such as a fall from far above.
6. **Faster motion**, last, and rarely over 1.5 times. The key moment (the hit, the beam,
   the explosion) keeps its speed.

Multi-hit moves save on every hit, so even a few frames count there.

[reference/techniques.md](reference/techniques.md) has the ways to do each of these in
scripts, C and sounds, and what goes wrong.

### 3. Write it

For moves:

- Add `Move_X_Fast::` at the end of `data/battle_anim_scripts_fast.inc`, with a note above
  it in plain English: what was cut and why it still fits. The file's older notes are the
  model. Reuse the original's sub-scripts, or add `...Fast` copies next to it.
- In C, shorten waits and steps with `IsFastBattleAnim() ? short : original`, so the
  original keeps its exact numbers. EWRAM is almost full: only `const` data, no new variables.
- Shorter sound: `python3 tools/anim_viewer/dev/shorten_sound.py se_m_surf` lists its
  notes, and with numbers it makes `SE_M_SURF_FAST` and registers it.
- `python3 .claude/skills/fast-animation/scripts/register_fast.py` after adding or removing a script.

### 4. Check it in the viewer

Build the viewer's ROM (`python3 tools/anim_viewer/build_rom.py`, about a minute at most;
show only the end of its output), reload the page and film both versions from both sides:

- `sheets(['normal', 'fast'])`: does it still look like the same animation?
- `graph(['normal', 'fast'])`: has the sound died away where the animation ends (red line)?
  A sound cut while it's loud is audible. One that goes on after the picture is a wait.
- `restored('fast')` is true and `leftovers('fast')` is `[0, 0]`, for both sides.
- `await sweep(['Fire Punch', 'Lick'])` repeats the last check for a list, and compares
  with the normal version.

Go back to step 3 until it's right. The foe's side matters: hangs have shown up only there.

### 5. Check it in the game

```bash
python3 .claude/skills/fast-animation/scripts/battle_test.py "Fire Punch" Lick
```

plays real single and double battles at both speeds and reports hangs, Pokémon left
out of place, stray sprites and versions that never came up. It takes about 15 seconds for a few
moves. If you changed C code or a sub-script that other fast moves use, add those moves too, or
run all of them with `--all --part 1/4` to `4/4` (a minute or two each, in the background, one after another: two runs at once share a folder).
If a move never comes up, give it what it needs in `battle_test.inc.c`.

Then time everything again: on the page, press the "re-time" button, for each of Normal
and Fast and each attacker (about 3.5 minutes for all moves; the other pages have their own
button). Then:

```bash
python3 .claude/skills/fast-animation/scripts/compare_times.py <scratchpad>/before.json "Fire Punch" Lick
```

"Everything else" must say *times unchanged*. If not, a change reached an animation it
wasn't meant for.

Finish with `./build.sh`, which builds `WildFireV2.gba` for the user to play. Don't commit
unless asked.

### 6. Report

Short and in plain words:

- a table with the normal and fast time of each animation, in seconds;
- what was cut, in a line each, where the user would notice it;
- **what was left unchanged and why**;
- new sounds to listen to: you can measure them but not hear them, so ask the user to;
- what couldn't be checked.

## The viewer

`tools/anim_viewer`, explained in its README. Open it with `preview_start` and the name
`anim-viewer` (http://localhost:5178); if it's already running, just open the page. Then in
the page's console:

```js
await import('/dev/film.mjs'); await ready();
await film('normal', 7, 0, 'player', false);   // label, move number, part, side, fast?
await film('fast', 7, 0, 'player', true);
await film('menu', 'menus/bag-open');           // anything that isn't a move, by its key
sheets(['normal', 'fast'], { step: 6 });        // then take a screenshot
```

The top of `dev/film.mjs` lists the rest (`still`, `timeline`, `graph`, `difference`...).

- The Browser pane has to be showing, with this tab in front, or the page slows down.
- Click on the page once before filming, or the browser keeps the sound off.
- One console call can only take about 45 seconds. Start longer ones without `await`,
  keep the result in `window`, and read it later.
- Filming at normal speed can miss frames. A sixth argument of `2` or more slows it down
  and gets them all, without sound.
- Reload after every new ROM, and when done, to give the user the normal page back.

## Left alone on purpose

Don't "finish" these unless the user asks for them by name.

- Never play their own animation: Nature Power, Mirror Move.
- Timed to the Pokémon's cry: Growl.
- Nothing to spare: Helping Hand.
- Quick hits: Headbutt, Bone Club, Cut, Fury Cutter, Vice Grip, Bite, Clamp, Low Kick,
  Vine Whip, Scratch, Quick Attack.
- Status conditions that are just as quick: Burn, Paralysis, and being trapped in Clamp.
- Battle effects: the level-up flash (0.3 s) and throwing a rock in the Safari Zone (only 3
  frames to save).
- Balls and switching: withdrawing (0.5 s), fainting (0.3 s), and a ball that a trainer
  blocks or a ghost dodges (no waiting in them).
- Battle starts: the Elite Four's and the Champion's transitions, and the text, as the user
  asked. "... sent out ...!" still stays for about a second, but now while the Pokémon come out.
  Linked battles and the Poké Dude's lesson keep the original throw.
- Battle endings: messages that go away by themselves ("A critical hit!", where a caught Pokémon
  was sent) keep their time, because that is for reading. The jingle after a catch plays in full
  unless the player presses a button. The evolution itself is under Scenes.
- Scenes: starting the game (copyright, Game Freak, intro, title screen, Oak's speech), which the
  user wants as it is; the last scene and the credits, timed to their music and there to be read;
  the slot machine's spin, which the player times. The evolving Pokémon has to keep about three
  seconds, so that B can still stop it. Trades between two linked games keep the original.
- Menus: only what is drawn in one go (`INSTANT` in `scenes.py`), and the autosave note, which
  stays while the save is being written.
- Map changes: nothing. While two games are linked they stay normal, and so does the screen
  fading in after a battle, which belongs to the battle endings.
- Parts of moves that have a fast version: Fly going up, Dig coming up, Dive's attack,
  Bide's first turn, Frustration above 100 friendship, Return below 92.

Keep this list and the project's notes up to date when one of them changes.
