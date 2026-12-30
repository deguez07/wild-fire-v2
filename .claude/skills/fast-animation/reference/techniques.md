# How to shorten, and what goes wrong

The timing of the script commands is in the header of `data/battle_anim_scripts_fast.inc`.
This adds the ways that worked on 339 moves, and the mistakes made on the way.

## Contents

- [Scripts](#scripts)
- [Effects in C](#effects-in-c)
- [Sounds](#sounds)
- [What goes wrong](#what-goes-wrong)
- [Versions the viewer doesn't show](#versions-the-viewer-doesnt-show)

## Scripts

| To cut | Do | Look at |
|---|---|---|
| Silence after the hit | `delay N`, `stopsound`, `end`, with N just past the last audible frame | Pound |
| Repeats | Fewer `call`s of the same sub-script | Flamethrower, Thunderbolt |
| A still picture | Shorter `delay`, or start the next effect before `waitforvisualfinish` | Thunderbolt |
| Many sprites, one after another | Shorter delays between them; the same number looks fuller | Fire Punch's spreading fire |
| A slow fade | Another step in `gSimplePaletteBlendSpriteTemplate` or `AnimTask_BlendBattleAnimPal` | Fire Punch |
| A whole part shown twice | Show it once, if both are the same | Hyper Voice |
| Jumps to other moves' scripts | Point to their `_Fast` label when it exists | Secret Power |

- Keep every pair: `monbg`/`clearmonbg`, `setalpha`/`blendoff`, `fadetobg`/`restorebg`,
  `loadspritegfx`/`unloadspritegfx`.
- Moves with two turns or several hits start with a jump (`choosetwoturnanim`,
  `jumpifmoveturn`). A fast script can send one of the parts to the original label.
- A sub-script that another fast move calls changes that move too. Search for its label first.

## Effects in C

```c
if (++sprite->data[0] == (IsFastBattleAnim() ? 10 : 18))
```

`IsFastBattleAnim()` is TRUE only while a fast script runs, so the original keeps its
numbers. It's also TRUE for every *other* fast move that uses the same effect: find them with
`grep` in `battle_anim_scripts_fast.inc`, and check them again or give the script an argument
instead (`AnimBowMon` got a new case).

- **Speed × time = distance.** Twice the speed needs half the frames, or it stops in the
  wrong place.
- **Exact comparisons.** `if (x2 == 0)` or `!= 0xFFB0` only ends if the bigger step lands
  exactly there. Pick a step that divides the distance.
- **Waves.** For sine motion, a bigger angle step and fewer frames; keep whole swings, so
  it ends where it started.
- **Growing and squeezing.** Affine animations need a second table with fewer frames and
  bigger steps that add up to the same (`sFacadeSquishFastAffineAnimCmds`).
- **Templates.** If only the affine animation changes, a second `...FastSpriteTemplate` is
  simpler than a check in the code (`gGustToTargetFastSpriteTemplate`).
- **Off-screen parts** can be skipped by running their steps in a loop within one frame
  (`AnimTask_MonToSubstituteDoll`).
- Blinking every other frame looks the same at any length. Moving 3 steps every 2 frames
  is smoother than doubling.
- agbcc is C89 with warnings as errors: declarations first, no unused variables.

## Sounds

`tools/anim_viewer/dev/shorten_sound.py` has the instructions at its top.

- **Drop ticks** where the sound repeats or holds. **Squeeze** it where it
  sweeps up or down, because a cut makes the pitch jump. So far, 0.6 to 0.8 has been enough.
- Make a shorter sound when the original would keep the animation waiting while it's still
  loud. If what's left is silence or a faint tail, `stopsound` does.
- `show_animation.py` says which sounds already have a `_FAST` copy. The same sound is
  often used by several moves.
- Pokémon cries can't be shortened. `end` waits for them only when the script does.
- A sound's panning is a separate task, which can outlive the sound and hold up the script.
  Its step can be raised.

## What goes wrong

| What | Seen in | How to avoid it |
|---|---|---|
| The battle hangs, from the foe's side only | Will-O-Wisp | `SoundTask_AdjustPanningVar` has to land on its end point, 126 away. Steps of 1, 2, 3 or 6 |
| The Pokémon stays a pixel to the side | Slack Off | An effect that puts it back at a fixed frame ended before that frame |
| A sprite stays on screen | Twinkling stars (`AnimMiniTwinklingStar`) | `waitforvisualfinish` doesn't count all sprites. A single picture can miss one that blinks; `leftovers()` doesn't |
| It ends abruptly | Supersonic, Covet, Zap Cannon | `stopsound` came while the sound was loud. Look at `graph()` |
| It isn't any shorter | Metal Sound, Slam | Something else was holding it up: panning, silence, a fade. `timeline()` shows what is running in each frame |
| A normal animation changed | - | A number was changed without `IsFastBattleAnim()`. `compare_times.py` finds it |
| It works in the viewer but not in battle | - | The battle test. Double battles place things differently, and take longer |

Snatch and Substitute leave the Pokémon somewhere else at normal speed as well. That's the
original game, not a mistake in the fast version.

## Versions the viewer doesn't show

Some moves change with more than the turn (Present healing, Return's friendship, Magnitude's
strength). To film those:

1. Copy `tools/anim_viewer/build/source` to the scratchpad with `cp -Rc`. Never change
   it in place: the next build restores the old file with its old date, so `make` keeps the change.
2. Change what's needed in the copy (`Viewer_PrepareMove` or `Viewer_BattleMain`) and `make` there.
3. Put its `pokefirered.gba` in `tools/anim_viewer/public/anim_viewer.gba`, reload and film.
4. Run `build_rom.py` to get the real one back.
