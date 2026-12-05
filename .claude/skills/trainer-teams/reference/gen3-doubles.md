# Gen 3 doubles team-building reference

Condensed from Smogon's ADV (Gen 3) Doubles resources and this repo's data.
Facts marked *(repo)* were read from this codebase; check them there if the
code changes.

## Sources worth opening

- Smogon, Introduction to ADV Doubles: https://www.smogon.com/articles/adv-doubles-intro
- Smogon ADV Doubles OU thread (sample teams, viability rankings): https://www.smogon.com/forums/threads/adv-doubles-ou.3666831/
- Smogon Gen 3 set data as JSON (via pkmn/smogon):
  - https://pkmn.github.io/smogon/data/sets/gen3doublesou.json (doubles sets)
  - https://pkmn.github.io/smogon/data/sets/gen3.json (every Gen 3 tier, incl. `doublesou`)
  - https://pkmn.github.io/smogon/data/analyses/gen3doublesou.json (prose analyses)
- Smogon Gen 3 dex pages: `https://www.smogon.com/dex/rs/pokemon/<name>/`
- Pokémon Showdown Gen 3 random-battle movepools (good "what does this mon
  actually want" lists): https://github.com/smogon/pokemon-showdown/blob/master/data/random-battles/gen3/sets.json

Smogon sets are for level 100 human play. Rebalance for the trainer's level,
check legality with the checker's `--learnset`, and prefer straightforward
sets the AI can pilot (it handles attacks, Protect, weather and simple setup
well; it does not plan Baton Pass chains or Substitute + pinch-berry tricks).

## Mechanics that shape Gen 3 doubles

- **Physical/special is by type** (no split yet). Physical: Normal, Fighting,
  Flying, Poison, Ground, Rock, Bug, Ghost, Steel. Special: Fire, Water, Grass,
  Electric, Psychic, Ice, Dragon, Dark. So Shadow Ball and Crunch run off
  Attack/Sp. Atk respectively (Ghost = physical, Dark = special) — pick
  coverage that matches the mon's better attacking stat.
- **No team preview**: party slots 1–2 always lead. Build the lead pair first.
- **Spread moves** that hit both foes do half damage to each when they hit
  two targets. Earthquake, Magnitude, Self-Destruct and Explosion hit the
  ally too and are **not** reduced.
  - Hit both foes only *(repo, `MOVE_TARGET_BOTH`)*: Surf, Muddy Water, Rock
    Slide, Heat Wave, Blizzard, Icy Wind, Hyper Voice, Eruption, Water Spout,
    Razor Leaf, Air Cutter, Twister, Swift, Powder Snow, Bubble, Acid,
    Razor Wind, plus Growl / Leer / Tail Whip / String Shot / Sweet Scent.
  - Hit foes and ally *(repo, `MOVE_TARGET_FOES_AND_ALLY`)*: Earthquake,
    Magnitude, Self-Destruct, Explosion, Teeter Dance.
  - Surf does **not** hit the partner in Gen 3.
- **Explosion / Self-Destruct** halve the target's Defense in Gen 3 (huge
  damage) and hit the partner: pair the user with a Ghost, a Protect user, or
  accept the trade.
- **Fainted mons are replaced at the end of the turn**, so fast KOs snowball.
- **Weather**: Rain Dance / Sunny Day / Sandstorm / Hail last 5 turns. Sand
  Stream (Tyranitar) is permanent until replaced. Drizzle and Drought exist
  only on Kyogre / Groudon (banned; Torkoal has White Smoke in Gen 3), so rain
  and sun teams set weather with the move.
  - Rain: Swift Swim *(repo)*: Kingdra, Ludicolo, Kabutops, Omastar, Qwilfish,
    Relicanth, Gorebyss, Huntail, Mantine, Seaking, Luvdisc. Rain Dish,
    Thunder 100% accurate, Water ×1.5, Fire ×0.5.
  - Sun: Chlorophyll *(repo)*: Victreebel, Exeggutor, Vileplume, Bellossom,
    Shiftry, Tropius, Sunflora, Jumpluff, Tangela (not Venusaur in Gen 3).
    Solar Beam in one turn, Fire ×1.5.
  - Sand: Sand Veil, Rock types get **no** Sp. Def boost in Gen 3 (that is
    Gen 4+); sand only chips and helps Sand Veil.
- **Intimidate** hits both foes. Clear Body / Hyper Cutter / White Smoke block
  it. Users *(repo, fully evolved)*: Gyarados, Salamence, Arcanine, Tauros,
  Granbull, Hitmontop, Mightyena, Masquerain, Mawile, Stantler, Arbok.
- **Speed control**: Icy Wind (both foes), Thunder Wave, Scary Face; no
  Trick Room / Tailwind in Gen 3.
- **Hidden Power** is max 70 BP; type comes from IVs. `.hiddenPowerType`
  *(repo)* sets 30/31 IVs that give the type at 70 BP.
- **Critical hits** ×2; **burn** halves Attack; **Will-O-Wisp** cripples
  physical attackers.
- **Lightning Rod** redirects single-target Electric moves to the user but
  gives no immunity in Gen 3. No Storm Drain (Gen 4).
- **Truant** (Slaking) wastes every other turn; the AI cannot play around it
  well. Avoid unless the user asks.
- **Encore** lasts 2–6 turns; Protect-heavy slow mons are Encore bait.

## Doubles tools by role

Learner lists below are fully evolved, non-legendary species, read from this
ROM's learnsets *(repo, 2026-12)*. Re-check with `--learnset` if learnsets
change.

| Tool | Notes / users |
|---|---|
| Fake Out | +1 priority, first turn only, flinches. Ludicolo, Hariyama, Medicham, Dewgong, Persian, Kangaskhan, Sneasel, Jynx, Mr. Mime, Sableye, Shiftry |
| Follow Me | Redirects single-target moves to the user. Togetic, Clefable, Mr. Mime, Furret, Electabuzz, Magmar |
| Helping Hand | +50% to partner's move this turn. Arcanine, Breloom, Hariyama, Hitmontop/-lee/-chan, all five Eeveelutions, Nidoking, Nidoqueen, Rhydon, Pinsir, Poliwrath, Primeape, Plusle, Minun, Sableye, Banette, Miltank, Delcatty, Jumpluff, Sunflora, Volbeat, Illumise, Furret, Lickitung, Nosepass |
| Protect / Detect | Near-mandatory on most mons in doubles; dodges Explosion/Earthquake from the partner |
| Spread attackers | Rock Slide (flinch), Heat Wave, Surf/Muddy Water, Blizzard, Hyper Voice, Icy Wind, Eruption/Water Spout at full HP |
| Earthquake + immune partner | Flying types, Levitate (Gengar, Weezing, Flygon, Claydol, Lunatone, Solrock, Chimecho, Misdreavus), or a Protect partner |
| Will-O-Wisp | Gengar, Houndoom, Ninetales, Weezing, Dusclops, Banette, Gardevoir |
| Spore | Breloom, Parasect |
| Lightning Rod | Marowak, Rhydon, Manectric (pulls single-target Electric moves off the partner) |

Always confirm a move with the checker's `--learnset`; this ROM's learnsets
differ from vanilla.

## Common archetypes (Gen 3 doubles)

- **Metagross + Gengar style**: strong physical attacker with Explosion next to
  a Levitate partner that spreads status and covers Ground.
- **Rain**: Rain Dance setter (often with Fake Out support) + Swift Swim
  sweepers (Kingdra, Ludicolo) + Thunder users.
- **Sun**: Sunny Day/Drought setter + Chlorophyll sweepers + strong Fire
  attackers (Houndoom, Charizard, Arcanine, Blaziken).
- **Sand**: Tyranitar's Sand Stream + Sand Veil users / Ground-Steel attackers
  immune to the chip.
- **Intimidate goodstuff**: two Intimidate users, bulky attackers with spread
  moves and Protect.
- **Trick-free hyper offense**: Choice Band attackers and pinch-berry sweepers
  with spread moves.

Strong non-legendary Gen 3 doubles picks (from Smogon ADV Doubles rankings):
Metagross, Tauros, Ludicolo, Marowak (Thick Club), Salamence, Arcanine,
Blissey, Gyarados, Kingdra, Snorlax, Swampert, Aerodactyl, Exeggutor, Gengar,
Hariyama, Dewgong, Houndoom, Charizard, Blaziken, Vaporeon, Tyranitar,
Breloom, Medicham, Dragonite, Starmie, Alakazam, Skarmory, Milotic,
Heracross, Jolteon, Raichu, Electrode, Shiftry, Venusaur, Cloyster.

## Held items available in Gen 3 *(repo constants)*

| Item | Use |
|---|---|
| `ITEM_LEFTOVERS` | Default for bulky/support mons |
| `ITEM_CHOICE_BAND` | +50% Attack, locked into one move. Physical-type attackers only (see type split). The only Choice item in Gen 3 |
| `ITEM_LUM_BERRY` | Cures any status once; good for setup sweepers and leads |
| `ITEM_SITRUS_BERRY` | Heals 30 HP flat in Gen 3 (weak at high level/HP) |
| `ITEM_SALAC_BERRY` / `ITEM_LIECHI_BERRY` / `ITEM_PETAYA_BERRY` / `ITEM_APICOT_BERRY` / `ITEM_GANLON_BERRY` | +1 Spe / Atk / SpA / SpD / Def at ¼ HP; for frail sweepers |
| `ITEM_CHESTO_BERRY` | Rest users |
| `ITEM_SHELL_BELL` | Heals ⅛ of damage dealt; good on spread attackers |
| `ITEM_WHITE_HERB` | Overheat / Superpower / Psycho Boost users |
| `ITEM_MENTAL_HERB` | Cures Taunt/Attract once (support mons) |
| `ITEM_SCOPE_LENS`, `ITEM_KINGS_ROCK`, `ITEM_QUICK_CLAW`, `ITEM_BRIGHT_POWDER`, `ITEM_FOCUS_BAND` | Luck items; use sparingly |
| Type boosters (+10%): `ITEM_CHARCOAL`, `ITEM_MYSTIC_WATER`, `ITEM_MAGNET`, `ITEM_MIRACLE_SEED`, `ITEM_NEVER_MELT_ICE`, `ITEM_BLACK_BELT`, `ITEM_POISON_BARB`, `ITEM_SOFT_SAND`, `ITEM_SHARP_BEAK`, `ITEM_TWISTED_SPOON`, `ITEM_SILVER_POWDER`, `ITEM_HARD_STONE`, `ITEM_SPELL_TAG`, `ITEM_DRAGON_FANG`, `ITEM_BLACK_GLASSES`, `ITEM_METAL_COAT`, `ITEM_SILK_SCARF`, `ITEM_SEA_INCENSE` | Mons with one dominant attacking type that don't want Leftovers/Band |
| `ITEM_THICK_CLUB` | Marowak/Cubone: doubles Attack — always |
| `ITEM_LIGHT_BALL` | Pikachu: doubles Sp. Atk |
| `ITEM_DEEP_SEA_TOOTH` / `ITEM_DEEP_SEA_SCALE` | Clamperl only |
| `ITEM_METAL_POWDER` | Ditto only |
| `ITEM_STICK`, `ITEM_LUCKY_PUNCH` | Farfetch'd / Chansey crit items |
| `ITEM_LAX_INCENSE` | Evasion; avoid (cheap) |

Not in Gen 3: Life Orb, Choice Specs/Scarf, Focus Sash, Expert Belt, resist
berries, Black Sludge, Assault Vest.

## Ability notes

Gen 3 species have one or two abilities (no hidden abilities). Usually best:

- Intimidate over the alternative (Gyarados, Arcanine, Tauros, Granbull…)
- Levitate always (only ability)
- Swift Swim / Chlorophyll on weather teams; Rain Dish / Own Tempo otherwise
  for Ludicolo depending on team
- Thick Fat for Snorlax (over Immunity) unless Toxic is a big threat
- Huge Power / Pure Power — always (Azumarill: second slot,
  `.abilityNum = 1`; Medicham: its only ability)
- Guts (Heracross, Hariyama, Machamp, Ursaring) on mons that get statused,
  Thick Fat on Hariyama for bulk
- Swift Swim vs Battle Armor (Kabutops, Omastar): Swift Swim only on rain teams
- Volt Absorb / Water Absorb / Flash Fire as partner insurance
- Serene Grace (Togetic, Blissey, Dunsparce) with secondary-effect moves;
  Natural Cure, Rock Head (Double-Edge users: Aerodactyl, Relicanth), Clear
  Body, Shed Skin, Sturdy as situational picks

Always read the species' actual ability pair in `species_info.h`.

## EV / nature patterns

EV array order *(repo)*: **HP, Atk, Def, Speed, SpAtk, SpDef**.

| Role | EVs | Nature |
|---|---|---|
| Fast physical attacker | `{4, 252, 0, 252, 0, 0}` | Jolly (or Adamant if speed is irrelevant) |
| Fast special attacker | `{4, 0, 0, 252, 252, 0}` | Timid (or Modest) |
| Slow physical attacker | `{252, 252, 0, 0, 0, 4}` | Adamant / Brave |
| Slow special attacker | `{252, 0, 0, 0, 252, 4}` | Modest / Quiet |
| Mixed attacker | `{0, 128, 0, 252, 128, 0}` etc. | Naive / Hasty / Lonely / Mild |
| Physically bulky support | `{252, 0, 252, 0, 0, 4}` | Bold / Impish |
| Specially bulky support | `{252, 0, 4, 0, 0, 252}` | Calm / Careful |

Natures: +Atk Adamant (−SpA), Lonely (−Def), Brave (−Spe), Naughty (−SpD);
+SpA Modest (−Atk), Mild (−Def), Quiet (−Spe), Rash (−SpD); +Spe Jolly (−SpA),
Timid (−Atk), Hasty (−Def), Naive (−SpD); +Def Bold (−Atk), Impish (−SpA),
Relaxed (−Spe), Lax (−SpD); +SpD Calm (−Atk), Careful (−SpA), Sassy (−Spe),
Gentle (−Def).

Lower a stat the set never uses (usually the unused attacking stat). Brave /
Quiet / Relaxed / Sassy only for deliberately slow mons.

## Trainer class themes

Pick species whose type or flavour fits the class. Mix in one off-theme mon
only when the team needs it for coverage or doubles support.

| Class | Theme |
|---|---|
| Hiker, Ruin Maniac | Rock, Ground, Fighting, Steel (Golem, Steelix, Tyranitar, Aggron, Rhydon, Marowak, Machamp, Claydol…) |
| Bird Keeper | Flying (Pidgeot, Fearow, Dodrio, Skarmory, Swellow, Altaria, Crobat, Aerodactyl, Salamence, Gyarados as "flying fish"…) |
| Bug Catcher, Bug Maniac | Bug (Scizor, Heracross, Pinsir, Armaldo, Shedinja, Ninjask, Ariados, Forretress…) |
| Swimmer ♂/♀, Fisherman, Sailor, Tuber, Triathlete (swim) | Water (Starmie, Lapras, Gyarados, Kingdra, Ludicolo, Milotic, Swampert, Cloyster, Sharpedo…) ; Sailor adds Fighting |
| Black Belt, Battle Girl, Crush Girl/Kin, Cue Ball | Fighting (Machamp, Hariyama, Medicham, Hitmon-family, Heracross, Breloom, Blaziken); Cue Ball adds Poison/brawn |
| Psychic, Channeler, Hex Maniac | Psychic / Ghost (Alakazam, Espeon, Gardevoir, Metagross, Claydol, Starmie; Gengar, Dusclops, Banette, Sableye, Shedinja) — Channeler: Ghost-heavy |
| Picnicker, Camper, Lass, Youngster, School Kid | Varied cute/Normal/Grass/"childhood favourite" mons (Clefable, Wigglytuff, Raichu, Vileplume, Bellossom, Ninetales, Snorlax, Kangaskhan…) |
| Beauty, Lady, Aroma Lady, Parasol Lady, Painter | Elegant / Grass / cute (Milotic, Vileplume, Bellossom, Roselia, Ninetales, Gardevoir, Wigglytuff, Delcatty; Smeargle for Painter) |
| Biker, Burglar, Rocker, Guitarist | Poison / Fire / Dark / Electric (Weezing, Muk, Arcanine, Houndoom, Magmar, Electabuzz, Crobat, Mightyena) |
| Team Rocket, Team Magma/Aqua | Poison / Dark / Normal (Rocket); Fire/Ground (Magma); Water/Dark (Aqua) |
| Scientist, Super Nerd, Engineer, Gamer | Electric / Steel / Poison / Normal oddities (Magneton, Electrode, Porygon2, Weezing, Muk, Lanturn, Metagross) |
| Juggler | Psychic / tricky (Mr. Mime, Hypno, Slowbro, Xatu, Electrode) |
| Pokémaniac | Rare / "monster" species (Kangaskhan, Lapras, Tyranitar, Aerodactyl, Slowking, Rhydon, Dragonite, Kabutops) |
| Tamer, Dragon Tamer | Tough beasts / Dragons (Arcanine, Ursaring, Tauros, Kingdra, Salamence, Flygon, Dragonite, Altaria) |
| Pkmn Ranger | Nature mix: Grass/Water/Ground/Normal |
| Cooltrainer, Expert, Ace-like (Pkmn Trainer, Rival, Gym Leader, Elite Four, Champion) | Best overall team; leaders/E4 keep their signature type |
| Gentleman, Rich Boy, Pokéfan | Classy or well-bred (Persian, Arcanine, Ninetales, Wigglytuff, Furret, Kangaskhan) |
| Kindler | Fire |
| Ninja Boy | Ninjask, Shedinja, Crobat, Golbat, Ariados, Sneasel… |
| Twins, Young Couple, Sis and Bro, Old Couple, Cool Couple | Paired mons with doubles synergy (same species family or complementary pair) |
| Pkmn Breeder | Evolved babies / egg-move showcases |

If a class isn't listed, pick a theme from its name and say which one you used.
