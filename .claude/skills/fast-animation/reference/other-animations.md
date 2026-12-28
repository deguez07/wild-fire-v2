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

`GetFastAnimScript` in `src/battle_anim.c` picks them, and knows all four tables.

`General_StatsChange`, `Special_BallThrow` and a few others are one task in C that does all
the work. A fast script that only calls it is still needed, to turn `IsFastBattleAnim()` on.

## C code: everything else

`IsGameSpeedFast()`, from `new_menu_helpers.h`, is true at FAST, except in link battles and on
the Teachy TV. The HP and EXP bars, the hit flash, thrown balls and
switching use it.

Menus have two helpers in the same file:

- `GetMenuFadeDelay()` for `BeginNormalPaletteFade` and `FadeScreen`: -2 at FAST, 0 otherwise.
  `FadeInFromMenu()` is `FadeInFromBlack()` with it, for the map that comes back.
- Outside of battles, text is written 4 letters per frame at FAST (`FAST_LETTERS_PER_FRAME` in
  `text_printer.c`). Battle text goes on at one letter per frame.
- `GetMenuLoadSteps()`: how many loading steps to take per frame, 8 at FAST. Only for screens
  that took one per frame; the party menu, the bag and the map already load at full speed.

Map changes have theirs, which also stay normal while two games are linked:

- `IsFastMapChange()` instead of `IsGameSpeedFast()`. Scripts can ask it too, with
  `specialvar VAR_RESULT, IsFastMapChange` (`data/scripts/hole.inc`).
- `GetWarpFadeDelay()`: -6 at FAST, 5 frames. `FadeInFromBlackAfterWarp()` uses it.
- `IsOldMapMusicDone()` instead of `BGMusicStopped()`: at FAST nobody waits for the old music,
  it goes on fading while the map loads.
- `MapPreview_IsSkipped()`: at FAST a place's picture only shows on the first visit.

Shorten in place, keeping the original's numbers:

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
| Menus: opening and closing | `start_menu.c` fades the map out; each menu's own file loads and fades in (`party_menu.c`, `item_menu.c`, `pokedex_screen.c`, `trainer_card.c`, `option_menu.c`, `pokemon_summary_screen.c`...); `field_fadetransition.c` brings the map back | Done. What is left is black while it really loads: the party menu 37, the map 28 |
| Battle start | `battle_transition.c` (flash, then the pattern), `battle_intro.c` (background), `battle_main.c` (`BattleIntro...`), `pokeball.c`, `battle_interface.c` (row of balls), `battle_controller_*.c` | Done. The transition is gone at FAST (`IsTransitionSkipped`), except the Elite Four's and the Champion's. The sliding in takes 4 steps per frame (`GetBattleSlideSteps`). The balls, the throw and the Pokémon coming out go by `IsFastBattleStart`. A wild battle takes 241 and a trainer's 418; what is left is mostly text, and 35 to 60 of black |
| Battle end | `battle_main.c` (`HandleEndTurn_...`), `battle_script_commands.c` (`Cmd_getexp`, `Cmd_waitmessage`, level-up box), `battle_controller_player.c` (EXP bar), `field_fadetransition.c` | Done. A wild win takes 357 instead of 460, running away 94 instead of 195. What is left is text, and 20 of black while the map loads |
| Balls (done) | `battle_anim_special.c` (throwing, shaking, catching), `pokeball.c` (sending out), `battle_controller_*.c` (`SwitchIn_...`) | A catch, 449: the throw, three shakes with pauses, the click and stars. The jingle already plays behind the text |
| HP and EXP bars, hit flash | `battle_interface.c` (`MoveBattleBar`), `battle_controller_*.c` (`DoHitAnimBlinkSpriteEffect`) | How far the bar moves per frame |
| Map changes | `field_fadetransition.c`, `field_door.c`, `field_effect.c`, `fldeff_flash.c` (caves), `map_preview_screen.c`, `map_name_popup.c`, `seagallop.c` | Done. A house takes 41 instead of 118, and about 20 of those are black while the map really loads |
| Field effects | `field_effect.c`, `field_effect_helpers.c`, `fldeff_*.c`, `data/field_effect_scripts.s` | Varies |
| Scenes | `evolution_scene.c`, `evolution_graphics.c`, `daycare.c` (eggs), `trade_scene.c`, `hall_of_fame.c`, `pokemon_special_anim*.c` (TMs, stones, Rare Candy), `ss_anne.c`, `diploma.c`, `slot_machine.c` | Done, with `IsFastScene` (FALSE when two games are linked). Most of the time went to waiting for a cry or a jingle to end, and to parts that ran one after another. `SkipFanfare` lets a button cut a fanfare short |

Fades: `BeginNormalPaletteFade(palettes, delay, from, to, color)` and `FadeScreen(mode, delay)`.
The color moves 2 of 16 levels every 2 frames, plus `delay` frames each time. A **negative**
delay makes the steps bigger instead: 0 takes about 17 frames, -2 about 9. The menus use -2 at FAST
(`GetMenuFadeDelay`); map changes use -6 (`GetWarpFadeDelay`); coming back from a battle does too; scenes use -2 or -6. With rain, snow or fog the map fades in by
itself, in `field_weather.c`; a negative delay makes that twice as fast too.

Loading: a state machine that does one step per frame, often because the video memory has to
be ready. Several plain steps can run in one frame, as `item_menu.c` does with
`while (1) { ... LoadBagMenuGraphics() ... }`. Steps that wait for a copy, a decompression or a
fade to finish have to keep waiting.

Weather and moving scenery (`loop` in `scenes.py`) never end, so there is nothing to shorten.

## What goes wrong

- **Things that have to stay in step.** When a battle starts, the background (`battle_intro.c`)
  and the Pokémon and trainers (`SpriteCB_MoveWildMonToRight` in `battle_main.c`, `data[0]` of
  `SpriteCB_TrainerSlideIn` in every `battle_controller_*.c`) slide at the same speed from
  different files. All of them take it from `GetBattleSlideSteps`. To speed up something
  like this, run the original's step several times per frame, as `Task_BattleIntroSlide` does:
  every part keeps its proportions and exact ends. Stop at a new part, which the others only
  notice on the next frame.
- **One screen fade at a time.** `gSimplePaletteBlendSpriteTemplate` and a background that fades
  in or out (`fadetobg`, `restorebg`) share one fade, so a blend started during the other never
  happens. The Pokémon stays tinted. To overlap them, use `AnimTask_BlendBattleAnimPal`.
- **Tables hold animations nobody plays.** Look for the constant (`B_ANIM_...`) in
  `data/battle_scripts_*.s` and `src` before working on one.
- **Battle starts share code with switching.** `introAnimActive` is only set once the trainers
  throw their balls, so it covers sending out (`IsFastSwitch` in `pokeball.c`) but not a wild
  Pokémon's shiny stars. Those have their own function for switches.
- **The battle can go on before something has ended**, like a cry or a ball's sparks. Moves then
  start with more tasks than they end with, which isn't a leftover.
- **Exact ends.** `if (sprite->x2 == 0)` never comes true if the step jumps over it.
- **Waiting for music.** Map changes wait for it to fade out (`BGMusicStopped`), so a shorter
  fade alone changes nothing.
- **Waits after text that is gone.** Many battle scripts say `printstring`, `waitmessage` with a
  text that ends by waiting for a button. The player had closed it and then looked at an empty box
  for 64 frames. `HasPlayerClosedLastMessage` skips those at FAST; text without a button waits.
- **Waits nobody sees in a film.** Log the battle's own state every frame (`gBattlescriptCurrInstr`,
  `gBattleMainFunc`, `gBattlerControllerFuncs`) in a test ROM and look for the long ones.
- **Impossible battles in tests.** The first rival battle can't send out a second Pokémon
  (`OakOldManHandleSwitchInAnim` does nothing), because the player has only one there. Give the
  test's party one too, or it freezes in the next move at any speed.
- **Trades inside the game use the wireless scene** (`DoTradeAnim_Wireless`). The cable one is only
  for two linked games, so leave it alone.
- **Several steps per frame** is the easiest way through a long part made of many small steps, as
  the GBAs of a trade: call the step function, `RunTasks` and `AnimateSprites` again. Sounds that a
  sprite plays every few steps then need a longer interval.
- **Holding a button skips an item's animation** (stones, Rare Candy), so `mash:A` only shows it
  being skipped. `used` in `scenes.py` waits until it no longer can.
- **The throw at the start of a battle has an order to keep.** The trainer's picture has to be gone
  before the Pokémon comes out, because the player's Pokémon uses the same video memory
  (`SpriteCB_FreePlayerSpriteLoadMonSprite`). So the trainer (26), the wait before the ball (17)
  and its flight get shorter together, in every controller that throws. In double battles, wait
  until the second cry has at least begun (`IsReleaseCryPending`).
- **What the player does during a warp.** At FAST the player walks through the door while the
  screen fades, so the end has to wait for both. After changing warps, arrive through every
  warp of the game at both speeds and compare the map, position, music and tasks (a test ROM
  with the list from the `warp_events` in `data/maps/*/map.json` does it in a minute).
- **Never move the player on the first frame of a new map.** The camera only starts to follow the
  player at the end of that frame, so it misses those pixels and stays 2 off the grid. Later,
  turning up or down makes it a column off, and old tiles stay at the right edge of the screen
  (house exits, 2026-12-26). `gFieldCamera.x` and `.y` have to be 0 when the player stands still.
- **Fanfares have a fixed length**, in `sFanfares` in `src/sound.c` (healing 160, level up
  80). Cutting one short needs a shorter song and its own entry.
- **Two players.** In link battles and trades both games have to do the same at the same time.
  Leave everything two consoles show together at its normal speed.
- **The Teachy TV** plays a recorded battle with fixed button presses. Keep its battles normal.
- **Before the save is loaded**, on the copyright screen, GAME SPEED isn't known yet.
- **A step can end the screen it belongs to.** When several run per frame, check before each
  one that the screen is still there (`gMain.callback2`, the task's function): its memory may
  be gone, or the fade may have started, which has to go on at one step per frame.
- **Buttons.** Nothing may skip or swallow a button the player presses, and text that waits
  for A still has to.
- **Text isn't an animation.** GAME SPEED already sets its speed. Don't cut waits that give time
  to read, unless asked.
- **Black that isn't loading.** Not every pause is an animation or real work. In Pokémon
  Centers the game searched for a wireless adapter each time the map came back, 34 frames of
  black. That search is gone (`InitUnionRoom`), but there may be more like it. Creating a
  trainer's team took up to 184 frames, because every single read of a Pokémon's data decrypted
  it with eight divisions (`GetBoxMonData`, `GiveBoxMonInitialMoveset` in `pokemon.c`); now it
  takes 4. When frames are missing from a film, the game is calculating: measure it with a timer.
