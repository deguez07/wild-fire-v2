# Animations that aren't moves

Status conditions, battle effects, balls, battle starts and endings, menus, map changes,
field effects and full-screen scenes. The rules and the steps are the same as for moves; this
is what's different.

If nothing of a kind has a fast version yet, connecting it to GAME SPEED is the first step.
Check with:

```bash
grep -n "GetFastAnimScript\|IsGameSpeedFast" src/*.c include/*.h
```

## Contents

- [Scripts: status and battle effects](#scripts-status-and-battle-effects)
- [C code: everything else](#c-code-everything-else)
- [Tell the viewer](#tell-the-viewer)
- [Checking](#checking)
- [Where the time goes](#where-the-time-goes)
- [What goes wrong](#what-goes-wrong)

## Scripts: status and battle effects

`Status_X`, `General_X` and `Special_X` in `data/battle_anim_scripts.s` work like moves.
Their fast versions go into `data/battle_anim_scripts_fast.inc` as `Status_Burn_Fast::` and
so on, and `register_fast.py` lists them. Their effects can use `IsFastBattleAnim()`.

The first time, `src/battle_anim.c` has to look in the new table. Replace
`ShouldUseFastMoveAnim` with this, keeping its comment, and only the tables that exist:

```c
static const u8 *GetFastAnimScript(const u8 *const animsTable[], u16 tableId)
{
    if (gSaveBlock2Ptr->optionsTextSpeed != OPTIONS_TEXT_SPEED_FAST)
        return NULL;
    if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_POKEDUDE))
        return NULL;
    if (animsTable == gBattleAnims_Moves)
        return sBattleAnims_MovesFast[tableId];
    if (animsTable == gBattleAnims_StatusConditions)
        return sBattleAnims_StatusFast[tableId];
    if (animsTable == gBattleAnims_General)
        return sBattleAnims_GeneralFast[tableId];
    return NULL;
}
```

`DoMoveAnim` then only calls `LaunchBattleAnimation(gBattleAnims_Moves, move, TRUE)`, and in
`LaunchBattleAnimation`:

```c
    sBattleAnimScriptPtr = GetFastAnimScript(animsTable, tableId);
    sIsFastAnim = (sBattleAnimScriptPtr != NULL);
    if (!sIsFastAnim)
        sBattleAnimScriptPtr = animsTable[tableId];
```

The next kind only needs its own two lines. `register_fast.py` says when they're missing.

`General_StatsChange`, `Special_BallThrow` and a few others are one task in C that does all
the work. A fast script that only calls it is still needed, to turn `IsFastBattleAnim()` on.

## C code: everything else

The first time, add this to `src/new_menu_helpers.c`, after `GetTextSpeedSetting` (it needs
`#include "battle.h"`), and declare it in `include/new_menu_helpers.h`:

```c
// GAME SPEED: FAST. For anything that has a shorter version besides the battle
// animation scripts, which use IsFastBattleAnim.
bool8 IsGameSpeedFast(void)
{
    if (gMain.inBattle && (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_POKEDUDE)))
        return FALSE;
    return gSaveBlock2Ptr->optionsTextSpeed == OPTIONS_TEXT_SPEED_FAST;
}
```

Then shorten in place, keeping the original's numbers:

```c
FadeScreen(FADE_TO_BLACK, IsGameSpeedFast() ? -2 : 0);
```

`show_animation.py menus/bag-open` prints the function that starts a scene and how it knows
that it's over. Follow the game's code from there: callbacks (`CB2_...`), tasks and states.

## Tell the viewer

In `tools/anim_viewer/scenes.py`, add `fast=True` to the line of every animation that got
shorter. The page then plays and times it at both speeds, and `sweep()` checks it.

**That includes the ones that share the code.** The gray flash before a battle is the same in
all transitions, the Elite Four's and every whole battle start. `compare_times.py` names the
ones you missed, under "Everything else".

An animation without `fast=True` always plays at FAST, because its times include text.

## Checking

| Moves | Here |
|---|---|
| `restored('fast')` | `difference('normal', 'fast')`: both end on the same screen, or it says where they don't. Blinking arrows, bouncing icons and the options screen's own GAME SPEED line are fine |
| `leftovers('fast')` is `[0, 0]` | It's the same as `leftovers('normal')`, since opening a menu creates and removes things |
| `battle_test.py` | Only covers moves. Run it anyway if you touched anything battles use. For the rest, the viewer plays the real thing with real buttons, but one case of each |
| Both sides | Only those marked `sides` |

- `await sweep(['menus/bag-open'])` takes keys as well. Without a list it does everything.
- `dev/review.mjs` films many scenes into one sheet, for a first look at a whole page.
- **Compare FAST with FAST.** Text is slower at normal speed, so the page's "was" time
  overstates the gain wherever there is text. `compare_times.py` shows the honest one:
  "fast before" is the time at FAST before your change.
- Whole battle starts and endings last up to 50 seconds: start `film()` without `await`.
- Try what one case doesn't show, or name it in the report: another weather or terrain,
  a full party, a double battle, a trainer with a mugshot, coming back out of the menu,
  a button pressed in the middle.

## Where the time goes

Measured in the viewer, in frames. Study the one that was asked for; this only says where to look.

| What | Files | What takes the time |
|---|---|---|
| Menus: opening and closing | `start_menu.c` fades the map out; each menu's own file loads and fades in (`party_menu.c`, `item_menu.c`, `pokedex_screen.c`, `trainer_card.c`, `option_menu.c`, `pokemon_summary_screen.c`...); `field_fadetransition.c` brings the map back | A fade, black while it loads one step per frame, a fade. The party menu: 10 + 37 + 12 |
| Battle start | `battle_transition.c` (flash, then the pattern), `battle_intro.c` (background), `battle_main.c` (`BattleIntro...`), `pokeball.c`, `battle_controller_*.c` | A wild battle, 458: transition 57, black 43, sliding in 155, then text, throw, boxes and menu |
| Battle end | `battle_main.c` (`HandleEndTurn_...`), `battle_controller_player.c` (EXP bar), `battle_setup.c`, `evolution_scene.c` | Text, EXP bar, level-up box, fade |
| Balls | `battle_anim_special.c` (throwing, shaking, catching), `pokeball.c` (sending out) | A catch, 449: the throw, three shakes with pauses, the click and stars |
| HP and EXP bars, hit flash | `battle_interface.c` (`MoveBattleBar`), `battle_controller_*.c` (`DoHitAnimBlinkSpriteEffect`) | How far the bar moves per frame |
| Map changes | `field_fadetransition.c`, `field_door.c`, `field_effect.c`, `fldeff_flash.c` (caves), `map_preview_screen.c`, `map_name_popup.c`, `seagallop.c` | A house, 118: the door, walking in, fades of 20 or more, and loading |
| Field effects | `field_effect.c`, `field_effect_helpers.c`, `fldeff_*.c`, `data/field_effect_scripts.s` | Varies |
| Scenes | `evolution_scene.c`, `evolution_graphics.c`, `daycare.c` (eggs), `trade_scene.c`, `hall_of_fame.c`, `pokemon_special_anim*.c`, `intro.c`, `oak_speech.c`, `slot_machine.c` | Text, music and long holds |

Fades: `BeginNormalPaletteFade(palettes, delay, from, to, color)` and `FadeScreen(mode, delay)`.
The color moves 2 of 16 levels every 2 frames, plus `delay` frames each time. A **negative**
delay makes the steps bigger instead: 0 takes about 17 frames, -2 about 9. The party menu and
the bag already use -2; the map, the Pokédex, the options and the trainer card use 0.

Loading: a state machine that does one step per frame, often because the video memory has to
be ready. Several plain steps can run in one frame, as `item_menu.c` does with
`while (1) { ... LoadBagMenuGraphics() ... }`. Steps that wait for a copy, a decompression or a
fade to finish have to keep waiting.

Weather and moving scenery (`loop` in `scenes.py`) never end, so there is nothing to shorten.

## What goes wrong

- **Things that have to stay in step.** When a battle starts, the background (`battle_intro.c`)
  and the Pokémon and trainers (`SpriteCB_MoveWildMonToRight` in `battle_main.c`,
  `SpriteCB_TrainerSlideIn` in `battle_gfx_sfx_util.c`) slide at the same speed from different
  files. Change them together, and all three kinds of slide.
- **Exact ends.** `if (sprite->x2 == 0)` never comes true if the step jumps over it.
- **Waiting for music.** Map changes wait for it to fade out (`BGMusicStopped`), so a shorter
  fade alone changes nothing.
- **Fanfares have a fixed length**, in `sFanfares` in `src/sound.c` (healing 160, level up
  80). Cutting one short needs a shorter song and its own entry.
- **Two players.** In link battles and trades both games have to do the same at the same time.
  Leave everything two consoles show together at its normal speed.
- **The Teachy TV** plays a recorded battle with fixed button presses. Keep its battles normal.
- **Before the save is loaded**, on the copyright screen, GAME SPEED isn't known yet.
- **Buttons.** Nothing may skip or swallow a button the player presses, and text that waits
  for A still has to.
- **Text isn't an animation.** GAME SPEED already sets its speed. Don't cut waits that give time
  to read, unless asked.
