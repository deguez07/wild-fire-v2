---
name: trainer-teams
description: Build competitive Gen 3 trainer teams for this FireRed hack and write them into src/data/trainers.h, src/data/trainer_parties.h, the map scripts and documentation/trainers.md. Use when the user asks to set, build, buff, redo or theme the team(s) of one or more trainers (e.g. "/trainer-teams Rock Tunnel hikers, level 55").
argument-hint: <trainers or area> [level] [size] [overrides...]
---

# Trainer teams

Build strong, legal Gen 3 double-battle teams for a set of trainers and write
them into the game. Every default below can be overridden by the user's
request; an explicit instruction always wins (e.g. "single battle", "AI 9",
"no items", "Gengar with HP Fire", "6 mons", "level 40", "allow legendaries").

## Defaults

| Setting | Default |
|---|---|
| Battle type | Double battle |
| AI | `AI_LEVEL(7)` |
| Team size | 4 Pokémon |
| Level | The trainer's current level (highest level in its current party), same for every mon |
| Species | Chosen to fit the trainer class (see [reference/gen3-doubles.md](reference/gen3-doubles.md#trainer-class-themes)); fully evolved where the level allows |
| IVs | `.iv = 255` (31 in every stat). A mon with Hidden Power gets `.hiddenPowerType = TYPE_*` instead, which sets its IVs |
| EVs | Purposeful spread, total ≤ 510, each stat ≤ 255 (usually 252 / 252 / 4 or a bulk spread) |
| Nature | The one that fits the spread, always set with `TRAINER_NATURE(NATURE_*)` |
| Ability | Best of the species' two Gen 3 abilities (`.abilityNum = 1` for the second) |
| Item | Best held item for the set (team uses `ITEM_CUSTOM_MOVES`) |
| Moves | Best four for the team as a whole, legal for the species in this ROM |
| Banned | Legendary and semi-legendary species (see list below). Pseudo-legendaries (Dragonite, Tyranitar, Salamence, Metagross) are allowed |
| Friendship | Omitted (max 255, Return at full power). Frustration users get `TRAINER_FRIENDSHIP(0)` |

Banned species: Articuno, Zapdos, Moltres, Mewtwo, Mew, Raikou, Entei,
Suicune, Lugia, Ho-Oh, Celebi, Regirock, Regice, Registeel, Latias, Latios,
Kyogre, Groudon, Rayquaza, Jirachi, Deoxys.

## Workflow

### 1. Pin down the request

- Resolve the trainers to their `TRAINER_*` constants (search
  `src/data/trainers.h` by name/class, and `data/maps/<Map>/scripts.inc` for an
  area). Note each trainer's class, current level and party.
- Apply defaults for anything not stated; list the overrides the user gave.
- Ask only if a trainer name is ambiguous (several matches) and you cannot
  tell which one is meant.

### 2. Gather data

- Read [reference/gen3-doubles.md](reference/gen3-doubles.md): Gen 3 mechanics,
  doubles strategy, items, abilities, class themes.
- For reference sets, fetch Smogon's Gen 3 set data into the scratchpad once per
  session (do not commit it; the data is Smogon's):
  - Doubles: `https://pkmn.github.io/smogon/data/sets/gen3doublesou.json`
  - All Gen 3 tiers: `https://pkmn.github.io/smogon/data/sets/gen3.json`
    (species → tier → set name → `{moves, item, ability, nature, evs}`; a nested
    array in `moves` lists alternatives for that slot).
  Use these as a starting point, never as gospel: Smogon sets assume level 100
  and legal Gen 3 movepools, this ROM has edited learnsets, and the AI plays
  differently from a human.
- Check each candidate's real learnset in this ROM:
  `python3 .claude/skills/trainer-teams/scripts/check_trainer_teams.py --learnset SPECIES_X`
  (includes level-up, TM/HM, tutor and egg moves, and its pre-evolutions').
- Read base stats, types and abilities in `src/data/pokemon/species_info.h`.

### 3. Build each team

Work team by team, then look at the whole set of trainers.

1. **Pick species** that fit the class theme and work together in doubles:
   - Lead pair = party slots 1 and 2 (no team preview in Gen 3). Make it a
     strong pair: e.g. Intimidate + spread attacker, Fake Out + sweeper,
     weather setter + abuser.
   - Cover each other's weaknesses; avoid three or more mons sharing a
     weakness. No duplicate species in one team.
   - Use Earthquake / Explosion users next to partners that are immune
     (Flying, Levitate) or Protect.
   - Respect the level: avoid species the player could not meet that evolved at
     that level (e.g. no Tyranitar below 55) unless the user asks; the checker
     warns about this.
   - Vary teams across the trainers in one area so the player faces different
     threats.
2. **Moves** (4 per mon): STAB + coverage that hits what the team needs, plus
   doubles tools (Protect, Fake Out, Follow Me, Helping Hand, spread moves,
   weather). Remember the Gen 3 type-based physical/special split: match the
   move's *type* to the stronger attacking stat. Every move must be legal in
   this ROM (checker enforces it).
3. **Hidden Power**: pick a type only when it gives needed coverage; set
   `.hiddenPowerType = TYPE_*` and omit nothing else (`.iv = 255` stays; the
   field overrides it). If the user names an HP type, use exactly that.
4. **Ability**: choose the better slot for the set (`.abilityNum = 0/1`).
5. **Item**: from the Gen 3 item list in the reference. Avoid giving the same
   item to every mon unless it is clearly best (Leftovers usually is for bulky
   mons).
6. **Nature + EVs**: boost the stat the set uses, lower one it never uses. EVs in
   multiples of 4, total ≤ 510 and each ≤ 252. Order in the array is
   **HP, Atk, Def, Speed, SpAtk, SpDef**.

Don't stop to show drafts; build and write the teams in one go. If a request
is impossible under the rules (e.g. a move the species cannot learn), pick the
closest legal alternative and say so in the report.

### 4. Write the code

**`src/data/trainer_parties.h`** — replace the trainer's party array. Use
`TrainerMonItemCustomMoves` (or another struct if the user turned items/moves
off). Field order follows the struct:

```c
static const struct TrainerMonItemCustomMoves sParty_HikerLenny[] = {
    {
        .iv = 255,
        .lvl = 55,
        .species = SPECIES_TYRANITAR,
        .heldItem = ITEM_LEFTOVERS,
        .moves = {MOVE_ROCK_SLIDE, MOVE_EARTHQUAKE, MOVE_CRUNCH, MOVE_PROTECT},
        .evs = {4, 252, 0, 0, 0, 252},
        .abilityNum = 0,
        .nature = TRAINER_NATURE(NATURE_ADAMANT),
    },
    {
        .iv = 255,
        .lvl = 55,
        .species = SPECIES_GENGAR,
        .heldItem = ITEM_SALAC_BERRY,
        .moves = {MOVE_THUNDERBOLT, MOVE_ICE_PUNCH, MOVE_HIDDEN_POWER, MOVE_WILL_O_WISP},
        .evs = {4, 0, 0, 252, 252, 0},
        .nature = TRAINER_NATURE(NATURE_TIMID),
        .hiddenPowerType = TYPE_GRASS,
    },
};
```

(`.abilityNum = 0` can be omitted; shown here only for the shape.)

**`src/data/trainers.h`** — in the trainer's entry set:

```c
        .doubleBattle = TRUE,
        .aiFlags = AI_LEVEL(7),
        .party = ITEM_CUSTOM_MOVES(sParty_HikerLenny),
```

The macro must match the struct: `NO_ITEM_DEFAULT_MOVES`,
`NO_ITEM_CUSTOM_MOVES`, `ITEM_DEFAULT_MOVES`, `ITEM_CUSTOM_MOVES`. Keep the
trainer's `.items` (bag items) as they are unless asked.

**Map scripts** — find every `trainerbattle_*` line for the trainer in
`data/maps/*/scripts.inc` (and `data/scripts/*.inc`):

- `trainerbattle_single T, Intro, Defeat` →
  `trainerbattle_double T, Intro, Defeat, <Map>_Text_<Name>NotEnoughMons`
  (keep any extra `event_script` / `music` arguments in the same position after
  the new text argument).
- `trainerbattle_rematch T, Intro, Defeat` →
  `trainerbattle_rematch_double T, Intro, Defeat, <Map>_Text_<Name>NotEnoughMons`.
- Add the text to the map's `text.inc`:

  ```
  <Map>_Text_<Name>NotEnoughMons::
      .string "You need two POKéMON to\n"
      .string "battle me.$"
  ```

  Reuse an existing `NotEnoughMons` label if the trainer already has one.
- Switching back to singles reverses this (remove the unused text label).
- **Rematches use the same team by default.** Some trainers have extra rematch
  entries in `src/data/trainers.h` (`TRAINER_X_2`, `TRAINER_X_3`, listed in
  `sRematches` in `src/vs_seeker.c`) with their own party arrays. For each one,
  set `.doubleBattle`, `.aiFlags` and `.party = ITEM_CUSTOM_MOVES(...)` to the
  same values as the base trainer, point it at the base trainer's party array,
  and delete its now-unused `sParty_<Name>2` / `3` array in
  `trainer_parties.h`. Trainers whose rematch uses the base constant need
  nothing extra. Skip this only if the user asks for different rematch teams.

**`documentation/trainers.md`** — add or update the area section: one line on
the shared rules (battle type, AI level, IVs/EVs), then a table of trainer,
level and team. Whenever moves are set explicitly (any `*_CUSTOM_MOVES`
party, i.e. not the level-up default moveset), list every mon's four moves.
Each mon goes on its own line (`<br>` inside the table cell) as
`Species (Nature, [non-default ability,] Item): Move / Move / Move / Move`, with
the Hidden Power type in parentheses after the move, e.g.
`Raichu (Timid, Salac Berry): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect`.
See the `## Route 8` section for the format. If a trainer keeps default moves,
no move list is needed. Rematch entries share the team, so don't list them
separately.

### 5. Verify

1. Run the checker on every trainer you touched:

   ```bash
   python3 .claude/skills/trainer-teams/scripts/check_trainer_teams.py TRAINER_A TRAINER_B ...
   ```

   Fix every `ERROR` (illegal move, rematch entry that differs from the base trainer, EVs > 510, legendary, missing Hidden Power
   type, struct/macro mismatch, single/double script mismatch). Read each
   `WARN` and fix it or be ready to explain it.
2. Build: `make -j8` (must succeed with no new warnings in the touched files).
3. Do not commit unless the user asks.

### 6. Report

Give the user a compact table per trainer: species, item, ability, nature, EVs,
moves (and HP type), plus one line on the team's plan (e.g. "rain: Rain Dance
+ Fake Out lead into Swift Swim Kingdra/Ludicolo"). List any defaults you could
not honour and any checker warnings left on purpose.

## Notes

- `.iv` is scaled: `255` → 31, `0` → 0. `.hiddenPowerType` overrides it with
  30/31 IVs that give the type (and max power). `.iv = TRAINER_IV_RANDOM`
  rolls random IVs each battle (so a Hidden Power user's type is random); it
  needs no `.hiddenPowerType`.
- `TRAINER_NATURE(n)` and `TRAINER_FRIENDSHIP(n)` add 1 internally; always use
  the macros, never raw numbers.
- A species with a single ability ignores `.abilityNum = 1` (the checker flags
  it).
- AI level details: `documentation/ai-levels.md`. Level 7 predicts the player's
  move and switches; level 8+ keeps the last party slot as its ace, so put the
  strongest mon last when using 8+.
