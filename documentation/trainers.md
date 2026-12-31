# Trainers

Trainer Pokemon have max friendship (255) unless their party entry sets
`.friendship = TRAINER_FRIENDSHIP(n)` (0-255), so Return hits at full power by default.
Give a Frustration user `TRAINER_FRIENDSHIP(0)`.

## Viridian Forest

All five are Bug Catchers. Party data lives in `src/data/trainer_parties.h`.
All are rematchable with the VS Seeker (see `sRematches` in `src/vs_seeker.c`);
a rematch uses the same team.

Approximate order when travelling from Viridian City to Pewter City
(based on map coordinates, not verified in game): Rick, Doug, Anthony, Charlie, Sammy.

### Rick (`TRAINER_BUG_CATCHER_RICK`) - all level 8

| # | Pokemon |
|---|---------|
| 1 | Vulpix |
| 2 | Snubbull |
| 3 | Charmander |
| 4 | Cyndaquil |

### Doug (`TRAINER_BUG_CATCHER_DOUG`) - all level 8

| # | Pokemon |
|---|---------|
| 1 | Ditto |
| 2 | Squirtle |
| 3 | Mudkip |
| 4 | Totodile |

### Anthony (`TRAINER_BUG_CATCHER_ANTHONY`) - all level 10

| # | Pokemon |
|---|---------|
| 1 | Unown |
| 2 | Bulbasaur |
| 3 | Chikorita |
| 4 | Treecko |

### Charlie (`TRAINER_BUG_CATCHER_CHARLIE`) - all level 10

| # | Pokemon |
|---|---------|
| 1 | Dratini |
| 2 | Larvitar |
| 3 | Machop |
| 4 | Jigglypuff |

### Sammy (`TRAINER_BUG_CATCHER_SAMMY`) - all level 12

| # | Pokemon |
|---|---------|
| 1 | Snorunt |
| 2 | Venonat |
| 3 | Spheal |
| 4 | Chansey |

## Route 22

### Rival Terry, first battle (`TRAINER_RIVAL_ROUTE22_EARLY_SQUIRTLE` / `_BULBASAUR` / `_CHARMANDER`) - all level 12

Single battle, IVs 50, default movesets, no items. The three trainer IDs (one per starter) share the same team.
Not rematchable.

| # | Pokemon |
|---|---------|
| 1 | Bulbasaur |
| 2 | Charmander |
| 3 | Squirtle |
| 4 | Dratini |
| 5 | Abra |
| 6 | Pikachu |


### Rival Terry, second battle (`TRAINER_RIVAL_ROUTE22_LATE_SQUIRTLE` / `_BULBASAUR` / `_CHARMANDER`) - level 93

Double battle at AI level 9 (the last party slot, Aerodactyl, is the ace), 31 IVs (Hidden Power IVs where a type is set), max friendship. Same team as the Silph Co. rival battle (`sParty_RivalRoute22Late`, a copy of `sParty_RivalSilph`) but at level 93. All three starter variants share the party; the battle is scripted with `trainerbattle_no_intro`. Smeargle's moves are Sketched (the trainer-teams checker reports them as illegal).

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Rival Terry | 93 | Smeargle (Timid, Salac Berry): Explosion / Spikes / Spore / Will-O-Wisp<br>Tyranitar (Adamant, Leftovers): Dragon Dance / Rock Slide / Earthquake / Double-Edge<br>Swampert (Timid, Salac Berry): Substitute / Endeavor / Hydro Pump / Roar<br>Metagross (Rash, Leftovers): Psychic / Hidden Power (Fire) / Meteor Mash / Explosion<br>Gengar (Timid, Leftovers): Fire Punch / Hidden Power (Grass) / Will-O-Wisp / Explosion<br>Aerodactyl (Jolly, Liechi Berry): Double-Edge / Earthquake / Substitute / Rock Slide |

## Pewter City Gym

Both are double battles. Party data lives in `src/data/trainer_parties.h`. Neither is in `sRematches`.

### Camper Liam (`TRAINER_CAMPER_LIAM`)

| # | Pokemon | Level | Moves |
|---|---------|-------|-------|
| 1 | Aron | 13 | Tackle, Harden, Metal Claw |
| 2 | Omanyte | 13 | Water Gun, Withdraw, Ancient Power |
| 3 | Kabuto | 14 | Scratch, Harden, Ancient Power |
| 4 | Corsola | 14 | Tackle, Harden, Ancient Power, Bubble Beam |
| 5 | Larvitar | 14 | Bite, Scary Face, Rock Tomb |
| 6 | Shuckle | 15 | Wrap, Withdraw, Rock Tomb, Bide |

### Leader Brock (`TRAINER_LEADER_BROCK`) - all level 16

| # | Pokemon | Level | Moves |
|---|---------|-------|-------|
| 1 | Onix | 16 | Rock Tomb, Bind, Screech, Rock Throw |
| 2 | Solrock | 16 | Rock Throw, Confusion, Harden, Fire Spin |
| 3 | Nosepass | 16 | Rock Tomb, Thunder Wave, Harden, Rock Throw |
| 4 | Rhyhorn | 16 | Stomp, Rock Tomb, Horn Attack, Scary Face |
| 5 | Lunatone | 16 | Rock Throw, Confusion, Hypnosis, Harden |
| 6 | Sudowoodo | 16 | Rock Tomb, Mimic, Flail, Slam |

## Viridian City Gym

The eight gym trainers (Giovanni excluded) are double battles at AI level 7 with level 91 teams of 4, 31 IVs, max happiness and purposeful EV spreads; rematches use the same team.

### Leader Giovanni (`TRAINER_LEADER_GIOVANNI`) - all level 94

Double battle at AI level 10 with 31 IVs and purposeful EV spreads. The rematch uses the same team. Mewtwo is the ace in the last slot.

| Trainer | Level | Team |
|---------|-------|------|
| Giovanni | 94 | Latios (Timid, Soul Dew): Psychic / Dragon Claw / Ice Beam / Protect<br>Groudon (Adamant, Leftovers): Earthquake / Rock Slide / Fire Punch / Protect<br>Skarmory (Impish, Leftovers): Spikes / Roar / Drill Peck / Protect<br>Exeggutor (Timid, Leftovers): Solar Beam / Sleep Powder / Psychic / Sunny Day<br>Snorlax (Adamant, Leftovers): Return / Shadow Ball / Brick Break / Protect<br>Mewtwo (Timid, Leftovers): Psychic / Ice Beam / Thunderbolt / Recover |
| Tamer Jason (`TRAINER_TAMER_JASON`) | 91 | Arcanine (Hasty, Lum Berry): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Ursaring (Adamant, Sitrus Berry): Return / Brick Break / Swords Dance / Protect<br>Tauros (Jolly, Lum Berry): Return / Thunderbolt / Ice Beam / Protect<br>Rhydon (Adamant, Leftovers): Rock Slide / Megahorn / Return / Protect |
| Tamer Cole (`TRAINER_TAMER_COLE`) | 91 | Salamence (Hasty, Salac Berry): Dragon Claw / Aerial Ace / Earthquake / Protect<br>Flygon (Jolly, Sitrus Berry): Earthquake / Dragon Claw / Rock Slide / Protect<br>Kingdra (Modest, Leftovers): Rain Dance / Surf / Ice Beam / Protect<br>Dragonite (Hasty, Lum Berry): Dragon Claw / Aerial Ace / Thunder Wave / Protect |
| Black Belt Atsushi (`TRAINER_BLACK_BELT_ATSUSHI`) | 91 | Hariyama (Adamant, Sitrus Berry): Fake Out / Cross Chop / Rock Slide / Protect<br>Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Return / Protect<br>Blaziken (Hasty, Salac Berry): Flamethrower / Brick Break / Rock Slide / Protect<br>Hitmonlee (Jolly, Leftovers): High Jump Kick / Rock Slide / Return / Protect |
| Black Belt Kiyo (`TRAINER_BLACK_BELT_KIYO`) | 91 | Medicham (Jolly, Salac Berry): High Jump Kick / Brick Break / Thunder Punch / Protect<br>Heracross (Adamant, Leftovers): Megahorn / Brick Break / Return / Protect<br>Poliwrath (Adamant, Lum Berry): Brick Break / Surf / Ice Punch / Protect<br>Hitmonchan (Adamant, Sitrus Berry): Brick Break / Return / Rock Slide / Protect |
| Black Belt Takashi (`TRAINER_BLACK_BELT_TAKASHI`) | 91 | Tyranitar (Hasty, Leftovers): Rock Slide / Crunch / Fire Blast / Protect<br>Primeape (Jolly, Salac Berry): Cross Chop / Return / Rock Slide / Protect<br>Breloom (Adamant, Sitrus Berry): Spore / Brick Break / Helping Hand / Protect<br>Hitmontop (Adamant, Leftovers): Brick Break / Return / Helping Hand / Protect |
| Cooltrainer Samuel (`TRAINER_COOLTRAINER_SAMUEL`) | 91 | Metagross (Adamant, Sitrus Berry): Meteor Mash / Rock Slide / Psychic / Protect<br>Gengar (Timid, Salac Berry): Shadow Ball / Thunderbolt / Will-O-Wisp / Protect<br>Starmie (Timid, Leftovers): Surf / Ice Beam / Thunderbolt / Recover<br>Snorlax (Adamant, Leftovers): Return / Brick Break / Shadow Ball / Protect |
| Cooltrainer Yuji (`TRAINER_COOLTRAINER_YUJI`) | 91 | Gyarados (Jolly, Lum Berry): Return / Thunder Wave / Dragon Dance / Protect<br>Alakazam (Timid, Salac Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect<br>Charizard (Timid, Sitrus Berry): Flamethrower / Aerial Ace / Rock Slide / Protect<br>Jolteon (Timid, Leftovers): Thunderbolt / Hidden Power (Ice) / Thunder Wave / Protect |
| Cooltrainer Warren (`TRAINER_COOLTRAINER_WARREN`) | 91 | Gardevoir (Timid, Lum Berry): Psychic / Thunderbolt / Will-O-Wisp / Protect<br>Houndoom (Timid, Sitrus Berry): Flamethrower / Crunch / Will-O-Wisp / Protect<br>Venusaur (Modest, Leftovers): Solar Beam / Sludge Bomb / Sleep Powder / Protect<br>Skarmory (Impish, Leftovers): Drill Peck / Steel Wing / Toxic / Protect |

## Route 3

All eight are double battles with default movesets and no items. All are rematchable with the VS Seeker
(see `sRematches` in `src/vs_seeker.c`); rematch variants (`_2`, `_3`, `_4`) use the same team as the first battle.

Order when travelling west to east from Pewter City (based on map coordinates, not verified in game): Colton, Ben, Janice, Greg, Calvin, Sally, James, Robin.

### Bug Catcher Colton (`TRAINER_BUG_CATCHER_COLTON`) - all level 14

| # | Pokemon |
|---|---------|
| 1 | Unown |
| 2 | Surskit |
| 3 | Treecko |
| 4 | Nincada |

### Youngster Ben (`TRAINER_YOUNGSTER_BEN`) - all level 15

| # | Pokemon |
|---|---------|
| 1 | Charmander |
| 2 | Squirtle |
| 3 | Treecko |
| 4 | Pikachu |

### Lass Janice (`TRAINER_LASS_JANICE`) - all level 15

| # | Pokemon |
|---|---------|
| 1 | Whismur |
| 2 | Meowth |
| 3 | Ralts |
| 4 | Togepi |

### Bug Catcher Greg (`TRAINER_BUG_CATCHER_GREG`) - all level 15

| # | Pokemon |
|---|---------|
| 1 | Paras |
| 2 | Hoppip |
| 3 | Natu |
| 4 | Kakuna |

### Youngster Calvin (`TRAINER_YOUNGSTER_CALVIN`) - all level 16

| # | Pokemon |
|---|---------|
| 1 | Lotad |
| 2 | Abra |
| 3 | Machop |
| 4 | Jigglypuff |

### Lass Sally (`TRAINER_LASS_SALLY`) - all level 16

| # | Pokemon |
|---|---------|
| 1 | Swablu |
| 2 | Clefairy |
| 3 | Jigglypuff |
| 4 | Slugma |

### Bug Catcher James (`TRAINER_BUG_CATCHER_JAMES`) - all level 16

| # | Pokemon |
|---|---------|
| 1 | Spoink |
| 2 | Grimer |
| 3 | Bellsprout |
| 4 | Shuckle |

### Lass Robin (`TRAINER_LASS_ROBIN`) - all level 17

| # | Pokemon |
|---|---------|
| 1 | Horsea |
| 2 | Pikachu |
| 3 | Magnemite |
| 4 | Growlithe |

## Mt. Moon

All Mt. Moon trainers are double battles (`.doubleBattle = TRUE`, scripted with
`trainerbattle_double`), like Brock's gym. B1F has no trainers.
All except Miguel are rematchable with the VS Seeker (see `sRematches` in
`src/vs_seeker.c`); a rematch uses the same team. Miguel is excluded because
he is a scripted fossil encounter, not a sight-based trainer.

Approximate order (based on map coordinates, not verified in game): 1F Jovan,
Robby, Iris, Kent, Josh, Marcos, Miriam; B2F Grunt 2, Grunt 1, Miguel, Grunt 3, Grunt 4.

### Mt. Moon 1F

#### Super Nerd Jovan (`TRAINER_SUPER_NERD_JOVAN`) - all level 18

| # | Pokemon |
|---|---------|
| 1 | Chinchou |
| 2 | Magnemite |
| 3 | Growlithe |
| 4 | Farfetch'd |

#### Lass Iris (`TRAINER_LASS_IRIS`) - all level 17

| # | Pokemon |
|---|---------|
| 1 | Aipom |
| 2 | Eevee |
| 3 | Doduo |
| 4 | Cacnea |

#### Bug Catcher Robby (`TRAINER_BUG_CATCHER_ROBBY`) - all level 18

| # | Pokemon |
|---|---------|
| 1 | Cacnea |
| 2 | Exeggcute |
| 3 | Mawile |
| 4 | Anorith |

#### Bug Catcher Kent (`TRAINER_BUG_CATCHER_KENT`) - all level 18

| # | Pokemon |
|---|---------|
| 1 | Lileep |
| 2 | Drowzee |
| 3 | Beldum |
| 4 | Smeargle |

#### Youngster Josh (`TRAINER_YOUNGSTER_JOSH`) - all level 19

| # | Pokemon |
|---|---------|
| 1 | Sableye |
| 2 | Qwilfish |
| 3 | Tentacool |
| 4 | Murkrow |

#### Lass Miriam (`TRAINER_LASS_MIRIAM`) - all level 19

| # | Pokemon |
|---|---------|
| 1 | Voltorb |
| 2 | Elekid |
| 3 | Gligar |
| 4 | Wigglytuff |

#### Hiker Marcos (`TRAINER_HIKER_MARCOS`) - all level 19

| # | Pokemon |
|---|---------|
| 1 | Nosepass |
| 2 | Corsola |
| 3 | Koffing |
| 4 | Raticate |

### Mt. Moon B2F

#### Rocket Grunt 2 (`TRAINER_TEAM_ROCKET_GRUNT_2`) - all level 20

| # | Pokemon |
|---|---------|
| 1 | Murkrow |
| 2 | Gligar |
| 3 | Houndour |
| 4 | Koffing |

#### Rocket Grunt 1 (`TRAINER_TEAM_ROCKET_GRUNT`) - all level 20

| # | Pokemon |
|---|---------|
| 1 | Raticate |
| 2 | Forretress |
| 3 | Nidorino |
| 4 | Marowak |

#### Rocket Grunt 3 (`TRAINER_TEAM_ROCKET_GRUNT_3`) - all level 20

| # | Pokemon |
|---|---------|
| 1 | Furret |
| 2 | Nidorina |
| 3 | Teddiursa |
| 4 | Phanpy |

#### Rocket Grunt 4 (`TRAINER_TEAM_ROCKET_GRUNT_4`) - all level 21

| # | Pokemon |
|---|---------|
| 1 | Raichu |
| 2 | Haunter |
| 3 | Loudred |
| 4 | Vibrava |

#### Super Nerd Miguel (`TRAINER_SUPER_NERD_MIGUEL`) - all level 21

| # | Pokemon |
|---|---------|
| 1 | Plusle |
| 2 | Minun |
| 3 | Lickitung |
| 4 | Mightyena |

## Cerulean City

### Rival Terry (`TRAINER_RIVAL_CERULEAN_SQUIRTLE` / `_BULBASAUR` / `_CHARMANDER`) - all level 23

Double battle, AI level 7, IVs 100, no items. The three trainer IDs (one per starter) share the same team.
Not rematchable.

| # | Pokemon | Moves |
|---|---------|-------|
| 1 | Ivysaur | Giga Drain, Sludge Bomb, Sleep Powder |
| 2 | Charmeleon | Flamethrower, Dragon Rage, Dragon Claw |
| 3 | Wartortle | Surf, Waterfall, Ice Beam |
| 4 | Dratini | Ice Beam, Thunderbolt, Flamethrower, Waterfall |
| 5 | Kadabra | Psychic, ThunderPunch, Ice Punch, Fire Punch |

## Cerulean City Gym

All are double battles with IVs 255 (31 in every stat) and EVs 0. No held items.
Luis and Diana are AI level 7; Misty is AI level 8 and carries one Super Potion.
Abilities are the species' first ability unless noted.

### Swimmer Luis (`TRAINER_SWIMMER_MALE_LUIS`) - all level 31

| # | Pokemon | Moves |
|---|---------|-------|
| 1 | Marshtomp | Surf, Waterfall, Earthquake |
| 2 | Dragonair | Thunderbolt, Ice Beam, Fire Blast, Waterfall |
| 3 | Wartortle | Surf, Waterfall, Ice Beam |
| 4 | Lunatone | Psychic, Rock Slide |

### Picnicker Diana (`TRAINER_PICNICKER_DIANA`) - all level 31

| # | Pokemon | Moves |
|---|---------|-------|
| 1 | Castform | Weather Ball, Rain Dance, Shadow Ball, Thunderbolt |
| 2 | Kadabra | Psychic, Thunder Punch, Fire Punch, Ice Punch |
| 3 | Azumarill (Huge Power) | Surf, Body Slam, Perish Song |
| 4 | Metang | Earthquake, Shadow Ball, Metal Claw, Rock Slide |

### Leader Misty (`TRAINER_LEADER_MISTY`) - all level 33

| # | Pokemon | Moves |
|---|---------|-------|
| 1 | Kingdra | Hydro Pump, Ice Beam, Dragon Breath, Rain Dance |
| 2 | Snorlax | Shadow Ball, Body Slam, Earthquake, Rock Slide |
| 3 | Lanturn | Thunderbolt, Waterfall, Confuse Ray, Thunder Wave |
| 4 | Starmie (Natural Cure) | Thunderbolt, Hydro Pump, Ice Beam, Thunder Wave |
| 5 | Whiscash | Hydro Pump, Earthquake, Rain Dance |
| 6 | Slowking | Hydro Pump, Psychic, Flamethrower, Ice Beam |

## Route 24

All are double battles, IVs 0, default movesets, no items. AI level 5, except the Rocket Grunt (7).
All except the Rocket Grunt are rematchable with the VS Seeker (see `sRematches` in
`src/vs_seeker.c`); a rematch uses the same team.

### Bug Catcher Cale (`TRAINER_BUG_CATCHER_CALE`) - all level 22

| # | Pokemon |
|---|---------|
| 1 | Cacnea |
| 2 | Shuppet |
| 3 | Exeggcute |
| 4 | Mawile |

### Lass Ali (`TRAINER_LASS_ALI`) - all level 23

| # | Pokemon |
|---|---------|
| 1 | Slowpoke |
| 2 | Drowzee |
| 3 | Murkrow |
| 4 | Gligar |

### Youngster Timmy (`TRAINER_YOUNGSTER_TIMMY`) - all level 23

| # | Pokemon |
|---|---------|
| 1 | Raticate |
| 2 | Nidorino |
| 3 | Haunter |
| 4 | Dunsparce |

### Lass Reli (`TRAINER_LASS_RELI`) - all level 24

| # | Pokemon |
|---|---------|
| 1 | Vigoroth |
| 2 | Loudred |
| 3 | Vibrava |
| 4 | Lickitung |

### Camper Ethan (`TRAINER_CAMPER_ETHAN`) - all level 24

| # | Pokemon |
|---|---------|
| 1 | Parasect |
| 2 | Linoone |
| 3 | Sealeo |
| 4 | Porygon |

### Rocket Grunt (`TRAINER_TEAM_ROCKET_GRUNT_6`) - all level 26

| # | Pokemon |
|---|---------|
| 1 | Mightyena |
| 2 | Sneasel |
| 3 | Kecleon |
| 4 | Ariados |

### Camper Shane (`TRAINER_CAMPER_SHANE`) - all level 25

| # | Pokemon |
|---|---------|
| 1 | Clefable |
| 2 | Poliwhirl |
| 3 | Gloom |
| 4 | Ledian |

## Route 25

All are double battles at AI level 5, IVs 50, EVs 0, default movesets, no items.
All are rematchable with the VS Seeker; a rematch uses the same team.

### Hiker Franklin (`TRAINER_HIKER_FRANKLIN`) - all level 26

| # | Pokemon |
|---|---------|
| 1 | Graveler |
| 2 | Rhyhorn |
| 3 | Sudowoodo |
| 4 | Skiploom |

### Hiker Wayne (`TRAINER_HIKER_WAYNE`) - all level 26

| # | Pokemon |
|---|---------|
| 1 | Sudowoodo |
| 2 | Quagsire |
| 3 | Jynx |
| 4 | Hitmontop |

### Youngster Joey (`TRAINER_YOUNGSTER_JOEY`) - all level 27

| # | Pokemon |
|---|---------|
| 1 | Delcatty |
| 2 | Venomoth |
| 3 | Mr. Mime |
| 4 | Kirlia |

### Youngster Dan (`TRAINER_YOUNGSTER_DAN`) - all level 27

| # | Pokemon |
|---|---------|
| 1 | Ivysaur |
| 2 | Charmeleon |
| 3 | Croconaw |
| 4 | Lombre |

### Picnicker Kelsey (`TRAINER_PICNICKER_KELSEY`) - all level 28

| # | Pokemon |
|---|---------|
| 1 | Bayleef |
| 2 | Wartortle |
| 3 | Quilava |
| 4 | Wailmer |

### Hiker Nob (`TRAINER_HIKER_NOB`) - all level 28

| # | Pokemon |
|---|---------|
| 1 | Hitmonlee |
| 2 | Hitmonchan |
| 3 | Hitmontop |
| 4 | Combusken |

### Camper Flint (`TRAINER_CAMPER_FLINT`) - all level 29

| # | Pokemon |
|---|---------|
| 1 | Kadabra |
| 2 | Castform |
| 3 | Machoke |
| 4 | Sunflora |

### Youngster Chad (`TRAINER_YOUNGSTER_CHAD`) - all level 29

| # | Pokemon |
|---|---------|
| 1 | Volbeat |
| 2 | Illumise |
| 3 | Arbok |
| 4 | Yanma |

### Lass Haley (`TRAINER_LASS_HALEY`) - all level 30

| # | Pokemon |
|---|---------|
| 1 | Dragonair |
| 2 | Pupitar |
| 3 | Shelgon |
| 4 | Misdreavus |

## Route 6

All are double battles with 31 IVs, 0 EVs, AI level 6, default movesets and no items. Party data lives in `src/data/trainer_parties.h`.
All are rematchable with the VS Seeker (see `sRematches` in `src/vs_seeker.c`); a rematch uses the same team.

### Bug Catcher Keigo (`TRAINER_BUG_CATCHER_KEIGO`) - all level 32

| # | Pokemon | Nature |
|---|---------|--------|
| 1 | Electabuzz | Modest |
| 2 | Ninjask | Adamant |
| 3 | Muk | Adamant |
| 4 | Whiscash | Serious |

### Camper Ricky (`TRAINER_CAMPER_RICKY`) - all level 33

| # | Pokemon | Nature |
|---|---------|--------|
| 1 | Lairon | Adamant |
| 2 | Roselia | Quiet |
| 3 | Azumarill | Brave |
| 4 | Magcargo | Brave |

### Picnicker Nancy (`TRAINER_PICNICKER_NANCY`) - all level 34

| # | Pokemon | Nature |
|---|---------|--------|
| 1 | Beedrill | Adamant |
| 2 | Butterfree | Modest |
| 3 | Piloswine | Serious |
| 4 | Magneton | Modest |

### Bug Catcher Elijah (`TRAINER_BUG_CATCHER_ELIJAH`) - all level 34

| # | Pokemon | Nature |
|---|---------|--------|
| 1 | Butterfree | Modest |
| 2 | Piloswine | Brave |
| 3 | Ninjask | Adamant |
| 4 | Magcargo | Brave |

### Picnicker Isabelle (`TRAINER_PICNICKER_ISABELLE`) - all level 35

| # | Pokemon | Nature |
|---|---------|--------|
| 1 | Dustox | Adamant |
| 2 | Fearow | Adamant |
| 3 | Torkoal | Modest |
| 4 | Slowbro | Modest |

### Camper Jeff (`TRAINER_CAMPER_JEFF`) - all level 35

| # | Pokemon | Nature |
|---|---------|--------|
| 1 | Beautifly | Adamant |
| 2 | Crawdaunt | Modest |
| 3 | Sandslash | Adamant |
| 4 | Pelipper | Brave |

## Route 10

The six trainers are double battles at AI level 7, with 31 IVs (Hidden Power IVs where a type is set),
max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly
and listed below; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Heidi (`TRAINER_PICNICKER_HEIDI`) | 52 | Clefable (Modest, Leftovers): Follow Me / Ice Beam / Fire Blast / Protect<br>Raichu (Timid, Salac Berry): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Wigglytuff (Modest, Lum Berry): Hyper Voice / Shadow Ball / Ice Beam / Protect<br>Delcatty (Jolly, Silk Scarf): Helping Hand / Return / Thunder Wave / Protect |
| Carol (`TRAINER_PICNICKER_CAROL`) | 57 | Pidgeot (Jolly, Lum Berry): Aerial Ace / Return / Quick Attack / Protect<br>Ninetales (Timid, Leftovers): Flamethrower / Heat Wave / Will-O-Wisp / Protect<br>Vileplume (Modest, Leftovers): Solar Beam / Sleep Powder / Sludge Bomb / Protect<br>Snorlax (Adamant, Leftovers): Return / Shadow Ball / Brick Break / Protect |
| Herman (`TRAINER_POKEMANIAC_HERMAN`) | 57 | Kangaskhan (Jolly, Lum Berry): Fake Out / Return / Brick Break / Protect<br>Lapras (Modest, Leftovers): Surf / Ice Beam / Thunderbolt / Protect<br>Aerodactyl (Jolly, Salac Berry): Rock Slide / Earthquake / Aerial Ace / Protect<br>Slowking (Modest, Leftovers): Surf / Psychic / Fire Blast / Protect |
| Mark (`TRAINER_POKEMANIAC_MARK`) | 57 | Dragonite (Adamant, Lum Berry): Dragon Claw / Fire Punch / Thunder Punch / Protect<br>Rhydon (Adamant, Leftovers): Earthquake / Rock Slide / Megahorn / Protect<br>Tyranitar (Naive, Leftovers): Rock Slide / Crunch / Flamethrower / Protect<br>Kabutops (Adamant, Salac Berry): Waterfall / Rock Slide / Aerial Ace / Protect |
| Clark (`TRAINER_HIKER_CLARK`) | 57 | Golem (Adamant, Leftovers): Rock Slide / Earthquake / Explosion / Protect<br>Claydol (Modest, Leftovers): Psychic / Ice Beam / Earthquake / Protect<br>Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Ice Punch / Protect<br>Steelix (Adamant, Leftovers): Earthquake / Rock Slide / Iron Tail / Protect |
| Trent (`TRAINER_HIKER_TRENT`) | 57 | Hitmontop (Adamant, Lum Berry): Mach Punch / Rock Slide / Return / Protect<br>Aggron (Adamant, Leftovers): Iron Tail / Rock Slide / Earthquake / Protect<br>Hariyama (Adamant, Leftovers): Cross Chop / Rock Slide / Helping Hand / Protect<br>Marowak (Jolly, Thick Club): Earthquake / Rock Slide / Fire Blast / Protect |

## Route 11

All are double battles with 31 IVs, 0 EVs, AI level 6, default movesets and no items. Party data lives in `src/data/trainer_parties.h`.
All are rematchable with the VS Seeker (see `sRematches` in `src/vs_seeker.c`); a rematch uses the same team.

### Gamer Hugo (`TRAINER_GAMER_HUGO`) - all level 36

| # | Pokemon |
|---|---------|
| 1 | Swellow |
| 2 | Noctowl |
| 3 | Fearow |
| 4 | Pelipper |

### Youngster Eddie (`TRAINER_YOUNGSTER_EDDIE`) - all level 36

| # | Pokemon |
|---|---------|
| 1 | Slowbro |
| 2 | Slowking |
| 3 | Octillery |
| 4 | Pelipper |

### Youngster Dave (`TRAINER_YOUNGSTER_DAVE`) - all level 37

| # | Pokemon |
|---|---------|
| 1 | Sandslash |
| 2 | Grumpig |
| 3 | Hypno |
| 4 | Stantler |

### Youngster Dillon (`TRAINER_YOUNGSTER_DILLON`) - all level 37

| # | Pokemon |
|---|---------|
| 1 | Breloom |
| 2 | Zangoose |
| 3 | Seviper |
| 4 | Tangela |

### Engineer Bernie (`TRAINER_ENGINEER_BERNIE`) - all level 38

| # | Pokemon |
|---|---------|
| 1 | Magmar |
| 2 | Mantine |
| 3 | Skarmory |
| 4 | Golem |

### Gamer Jasper (`TRAINER_GAMER_JASPER`) - all level 38

| # | Pokemon |
|---|---------|
| 1 | Manectric |
| 2 | Kingdra |
| 3 | Swalot |
| 4 | Tropius |

### Engineer Braxton (`TRAINER_ENGINEER_BRAXTON`) - all level 39

| # | Pokemon |
|---|---------|
| 1 | Golbat |
| 2 | Magneton |
| 3 | Xatu |
| 4 | Lanturn |

### Gamer Darian (`TRAINER_GAMER_DARIAN`) - all level 39

| # | Pokemon |
|---|---------|
| 1 | Seaking |
| 2 | Pidgeot |
| 3 | Weezing |
| 4 | Golduck |

### Youngster Yasu (`TRAINER_YOUNGSTER_YASU`) - all level 40

| # | Pokemon |
|---|---------|
| 1 | Absol |
| 2 | Kangaskhan |
| 3 | Sharpedo |
| 4 | Weezing |

### Gamer Dirk (`TRAINER_GAMER_DIRK`) - all level 40

| # | Pokemon |
|---|---------|
| 1 | Camerupt |
| 2 | Dewgong |
| 3 | Jumpluff |
| 4 | Grumpig |

## S.S. Anne

All are double battles (`.doubleBattle = TRUE`, scripted with `trainerbattle_double`; the rival uses the no-intro battle, which follows the trainer flag) with 31 IVs, AI level 8 and no items. EVs are 0 unless listed. Natures are derived from the trainer and species names unless listed. Party data lives in `src/data/trainer_parties.h`.
None are rematchable: the S.S. Anne trainers have no VS Seeker entries in `src/vs_seeker.c`.

### Rival Terry (`TRAINER_RIVAL_SS_ANNE_SQUIRTLE` / `_BULBASAUR` / `_CHARMANDER`) - all level 45

All three starter variants share the same team.

| # | Pokemon | Nature | Moves | EVs |
|---|---------|--------|-------|-----|
| 1 | Venusaur | Quiet | Giga Drain, Sludge Bomb, Sleep Powder | 252 SpA |
| 2 | Charizard | Modest | Flamethrower, Dragon Claw | 252 SpA |
| 3 | Blastoise | Modest | Surf, Waterfall, Ice Beam | 252 SpA |
| 4 | Dragonair | Modest | Ice Beam, Thunderbolt, Flamethrower, Waterfall | 252 SpA |
| 5 | Alakazam | Modest | Psychic, Thunder Punch, Ice Punch, Fire Punch | 252 SpA |
| 6 | Gengar | Modest | Psychic, Giga Drain, Thunderbolt | 252 SpA |

### Fisherman Barny (`TRAINER_FISHERMAN_BARNY`) - all level 45

| # | Pokemon | Nature | Moves | EVs |
|---|---------|--------|-------|-----|
| 1 | Gyarados | Adamant | Earthquake, Body Slam | 252 Atk, 252 Spe |
| 2 | Whiscash | Adamant | Earthquake, Body Slam | 252 HP, 252 Atk |
| 3 | Mantine | Quiet | Surf, Waterfall, Wing Attack | 252 HP, 252 Atk |
| 4 | Slowking | Modest | Psychic, Flamethrower, Surf, Ice Beam | 252 HP, 252 SpA |

### Sailor Phillip (`TRAINER_SAILOR_PHILLIP`) - all level 45

| # | Pokemon | Nature | Moves | EVs |
|---|---------|--------|-------|-----|
| 1 | Dewgong | Modest | Surf, Ice Beam | - |
| 2 | Walrein | Modest | Surf, Ice Beam | - |
| 3 | Absol | Adamant | Body Slam, Shadow Ball, Thunder Wave | - |
| 4 | Golem | Adamant | Earthquake, Rock Slide | - |

### Sailor Huey (`TRAINER_SAILOR_HUEY`) - all level 45

| # | Pokemon | Nature | Moves | EVs |
|---|---------|--------|-------|-----|
| 1 | Kingdra | Modest | Surf, Dragon Breath, Waterfall, Ice Beam | - |
| 2 | Sharpedo | Modest | Crunch, Waterfall | - |
| 3 | Alakazam | Modest | Fire Punch, Ice Punch, Thunder Punch, Psychic | 252 Spe |
| 4 | Hariyama | Adamant | Brick Break, Body Slam, Double-Edge, Rock Slide | 252 Atk |

### Sailor Dylan (`TRAINER_SAILOR_DYLAN`) - all level 45

| # | Pokemon | Nature | Moves | EVs |
|---|---------|--------|-------|-----|
| 1 | Poliwrath | Brave | Brick Break, Waterfall | 252 Atk, 252 SpA |
| 2 | Politoed | Modest | Surf, Waterfall, Ice Beam | - |
| 3 | Ursaring | Adamant | Double-Edge, Shadow Ball | - |
| 4 | Exploud | Modest | Thunderbolt, Flamethrower, Ice Beam | 252 SpA |

### Sailor Leonard (`TRAINER_SAILOR_LEONARD`) - all level 45

| # | Pokemon | Nature | Moves | EVs |
|---|---------|--------|-------|-----|
| 1 | Hariyama | - | Knock Off, Smelling Salt, Belly Drum, Endure | - |
| 2 | Donphan | - | Flail, Fury Attack, Rollout, Rapid Spin | - |
| 3 | Claydol | - | Ancient Power, Sandstorm, Hyper Beam, Cosmic Power | - |
| 4 | Alakazam | - | Fire Punch, Ice Punch, Thunder Punch, Psychic | - |

Hariyama, Donphan and Claydol use their level-45 level-up moves, written out because the party uses custom movesets.

### Sailor Duncan (`TRAINER_SAILOR_DUNCAN`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Glalie |
| 2 | Altaria |
| 3 | Scizor |
| 4 | Ludicolo |

### Lass Ann (`TRAINER_LASS_ANN`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Porygon2 |
| 2 | Shiftry |
| 3 | Vileplume |
| 4 | Bellossom |

### Youngster Tyler (`TRAINER_YOUNGSTER_TYLER`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Delibird |
| 2 | Cacturne |
| 3 | Ninetales |
| 4 | Wobbuffet |

### Gentleman Arthur (`TRAINER_GENTLEMAN_ARTHUR`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Huntail |
| 2 | Gorebyss |
| 3 | Ludicolo |
| 4 | Milotic |

### Gentleman Thomas (`TRAINER_GENTLEMAN_THOMAS`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Dusclops |
| 2 | Banette |
| 3 | Porygon2 |
| 4 | Xatu |

### Fisherman Dale (`TRAINER_FISHERMAN_DALE`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Alakazam |
| 2 | Scizor |
| 3 | Gyarados |
| 4 | Milotic |

### Gentleman Brooks (`TRAINER_GENTLEMAN_BROOKS`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Jolteon |
| 2 | Flareon |
| 3 | Espeon |
| 4 | Umbreon |

### Gentleman Lamar (`TRAINER_GENTLEMAN_LAMAR`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Nidoqueen |
| 2 | Nidoking |
| 3 | Walrein |
| 4 | Victreebel |

### Lass Dawn (`TRAINER_LASS_DAWN`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Flygon |
| 2 | Nidoking |
| 3 | Relicanth |
| 4 | Omastar |

### Sailor Edmond (`TRAINER_SAILOR_EDMOND`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Machamp |
| 2 | Ampharos |
| 3 | Steelix |
| 4 | Vaporeon |

### Sailor Trevor (`TRAINER_SAILOR_TREVOR`) - all level 45

| # | Pokemon |
|---|---------|
| 1 | Machamp |
| 2 | Walrein |
| 3 | Vaporeon |
| 4 | Omastar |

## Vermilion City Gym

All are double battles with IVs 255 (31 in every stat), custom natures and EVs.
Dwayne, Baily and Tucker are AI level 8 with no held items. Lt. Surge is AI level 9
and carries one Super Potion and one Full Heal. Abilities are the species' first
ability.

### Sailor Dwayne (`TRAINER_SAILOR_DWAYNE`) - all level 46

| # | Pokemon | Moves |
|---|---------|-------|
| 1 | Ludicolo | Surf, Giga Drain, Rain Dance, Hydro Pump |
| 2 | Magneton | Thunder, Thunderbolt, Tri Attack |
| 3 | Lanturn | Thunder, Hydro Pump, Thunderbolt, Confuse Ray |
| 4 | Sceptile | Leaf Blade, Thunder Punch, Dragon Claw |

### Engineer Baily (`TRAINER_ENGINEER_BAILY`) - all level 46

| # | Pokemon | Moves |
|---|---------|-------|
| 1 | Jolteon | Thunder, Thunderbolt, Thunder Wave |
| 2 | Vaporeon | Rain Dance, Ice Beam, Hydro Pump |
| 3 | Venusaur | Sludge Bomb, Double-Edge, Sleep Powder, Giga Drain |
| 4 | Ampharos | Thunderbolt, Fire Punch, Thunder, Thunder Wave |

### Gentleman Tucker (`TRAINER_GENTLEMAN_TUCKER`) - all level 47

| # | Pokemon | Moves |
|---|---------|-------|
| 1 | Arcanine | Extreme Speed, Flamethrower, Iron Tail, Crunch |
| 2 | Electabuzz | Ice Punch, Fire Punch, Thunderbolt, Thunder Wave |
| 3 | Lanturn | Thunderbolt, Hydro Pump, Thunder Wave |
| 4 | Meganium | Body Slam, Swords Dance, Earthquake, Double-Edge |

### Leader Lt. Surge (`TRAINER_LEADER_LT_SURGE`) - all level 49

The Carl Classic ADV OU team (by Carlo) with Zapdos in place of Cloyster. Hidden Power
types are set with the party's `hiddenPowerType` field.

| # | Pokemon | Item | Nature | EVs | Moves |
|---|---------|------|--------|-----|-------|
| 1 | Jolteon | Leftovers | Timid | 252 HP / 80 SpD / 176 Spe | Baton Pass, Substitute, Thunderbolt, Wish |
| 2 | Zapdos | Leftovers | Modest | 252 HP / 252 SpA | Extrasensory, Thunderbolt, Hidden Power (Grass), Thunder Wave |
| 3 | Gyarados | Leftovers | Adamant | 252 HP / 240 Atk / 16 Spe | Dragon Dance, Earthquake, Hidden Power (Flying), Taunt |
| 4 | Flygon | Choice Band | Adamant | 4 HP / 252 Atk / 252 Spe | Earthquake, Fire Blast, Hidden Power (Bug), Rock Slide |
| 5 | Metagross | Leftovers | Adamant | 252 HP / 252 Atk / 4 Spe | Earthquake, Meteor Mash, Rest, Sleep Talk |
| 6 | Snorlax | Leftovers | Careful | 160 HP / 116 Atk / 56 Def / 176 SpD | Counter, Return, Self-Destruct, Shadow Ball |

## Route 9

All nine are double battles at AI level 7, with 31 IVs, a set nature and 252 EVs in the stat
that nature boosts. Rematches (VS Seeker) use the same team. Moves are not from the design list.

| Trainer | Level | Team |
|---------|-------|------|
| Alicia (`TRAINER_PICNICKER_ALICIA`) | 48 | Victreebel (Lonely), Rapidash (Rash), Walrein (Modest), Nidoqueen (Adamant) |
| Jeremy (`TRAINER_HIKER_JEREMY`) | 48 | Ampharos, Vaporeon, Espeon (Modest), Flareon (Lonely) |
| Chris (`TRAINER_CAMPER_CHRIS`) | 49 | Umbreon (Lonely), Flygon (Lonely), Nidoking (Quiet), Omastar (Modest) |
| Brent (`TRAINER_BUG_CATCHER_BRENT`) | 49 | Kabutops (Adamant), Armaldo (Adamant), Cradily (Modest), Heracross (Adamant) |
| Drew (`TRAINER_CAMPER_DREW`) | 50 | Miltank, Snorlax, Aerodactyl (Adamant), Cloyster (Modest) |
| Conner (`TRAINER_BUG_CATCHER_CONNER`) | 50 | Pinsir, Scizor (Adamant), Houndoom, Kingdra (Modest) |
| Brice (`TRAINER_HIKER_BRICE`) | 51 | Rhydon (Adamant), Flygon (Lonely), Crobat, Aggron (Adamant) |
| Caitlin (`TRAINER_PICNICKER_CAITLIN`) | 51 | Tentacruel (Quiet), Starmie (Modest), Blaziken (Mild), Venusaur (Brave) |
| Alan (`TRAINER_HIKER_ALAN`) | 52 | Kingler (Brave), Wailord (Modest), Metagross (Lonely), Tauros (Adamant) |

## Rock Tunnel

Thirteen trainers (1F and B1F) are double battles at AI level 7, with 31 IVs (Hidden Power IVs where
a type is set), max happiness, and 252 EVs in the stat their nature boosts. All moves are set explicitly (not level-up defaults) and listed below; Hidden Power type in parentheses. Ariana and Oliver
are unchanged.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Ashton (`TRAINER_POKEMANIAC_ASHTON`) | 52 | Nidoking (Modest): Ice Beam / Flamethrower / Thunderbolt / Surf<br>Vaporeon (Modest): Ice Beam / Hydro Pump / Hidden Power (Fire)<br>Espeon (Modest): Psychic / Bite / Hidden Power (Fire)<br>Omastar (Modest): Hydro Pump / Ice Beam / Hidden Power (Electric) |
| Winston (`TRAINER_POKEMANIAC_WINSTON`) | 53 | Nidoqueen (Adamant): Earthquake / Protect / Rock Slide / Hidden Power (Bug)<br>Flygon (Jolly): Rock Slide / Hidden Power (Ground) / Double-Edge<br>Steelix (Adamant): Hidden Power (Steel) / Earthquake / Rock Slide / Return<br>Armaldo (Adamant): Hidden Power (Bug) / Rock Slide / Return |
| Martha (`TRAINER_PICNICKER_MARTHA`) | 53 | Scizor (Adamant): Metal Claw / Hidden Power (Steel) / Swords Dance / Return<br>Vaporeon (Modest): Rain Dance / Ice Beam / Hidden Power (Dark) / Hydro Pump<br>Lanturn (Modest): Rain Dance / Ice Beam / Thunder / Hydro Pump<br>Jolteon (Modest): Rain Dance / Thunder / Hidden Power (Water) / Bite |
| Steve (`TRAINER_POKEMANIAC_STEVE`) | 54 | Houndoom (Modest): Crunch / Flamethrower / Sunny Day / Solar Beam<br>Sceptile (Modest): Solar Beam / Leaf Blade / Thunder Punch / Dragon Claw<br>Charizard (Modest): Flamethrower / Blast Burn / Hidden Power (Grass) / Dragon Claw<br>Salamence (Adamant): Hidden Power (Flying) / Earthquake / Rock Slide |
| Allen (`TRAINER_HIKER_ALLEN`) | 54 | Aerodactyl (Timid): Earthquake / Rock Slide / Hidden Power (Flying) / Double-Edge<br>Crobat (Adamant): Shadow Ball / Sludge Bomb / Hidden Power (Flying)<br>Metagross (Adamant): Meteor Mash / Earthquake / Rock Slide / Hidden Power (Bug)<br>Blaziken (Lonely): Protect / Fire Blast / Sky Uppercut / Hidden Power (Rock) |
| Eric (`TRAINER_HIKER_ERIC`) | 55 | Machamp (Adamant, Leftovers): Cross Chop / Fire Punch / Ice Punch / Protect<br>Cradily (Modest, Leftovers): Giga Drain / Rock Slide / Sludge Bomb / Protect<br>Donphan (Adamant, Lum Berry): Rock Slide / Return / Iron Tail / Protect<br>Rhydon (Adamant, Salac Berry): Rock Slide / Return / Fire Blast / Protect |
| Lucas (`TRAINER_HIKER_LUCAS`) | 55 | Hariyama (Adamant, Lum Berry): Fake Out / Cross Chop / Rock Slide / Protect<br>Camerupt (Modest, Leftovers): Fire Blast / Rock Slide / Hidden Power (Grass) / Protect<br>Forretress (Adamant, Leftovers): Return / Spikes / Toxic / Protect<br>Kabutops (Jolly, Battle Armor, Salac Berry): Waterfall / Return / Aerial Ace / Protect |
| Lenny (`TRAINER_HIKER_LENNY`) | 55 | Aggron (Adamant): Earthquake / Rock Slide / Hidden Power (Steel) / Protect<br>Tyranitar (Adamant): Protect / Rock Slide / Earthquake / Hidden Power (Flying)<br>Heracross (Jolly): Protect / Megahorn / Brick Break / Hidden Power (Rock)<br>Swampert (Quiet): Hydro Pump / Ice Beam / Earthquake / Protect |
| Sofia (`TRAINER_PICNICKER_SOFIA`) | 55 | Snorlax (Adamant): Shadow Ball / Earthquake / Return / Protect<br>Slaking (Adamant): Earthquake / Shadow Ball / Return / Brick Break<br>Gengar (Timid): Thunderbolt / Psychic / Fire Punch / Ice Punch<br>Tauros (Jolly): Double-Edge / Return / Iron Tail / Earthquake |
| Dudley (`TRAINER_HIKER_DUDLEY`) | 56 | Tyranitar (Jolly): Dragon Dance / Rock Slide / Earthquake / Hidden Power (Bug)<br>Gyarados (Adamant): Earthquake / Hidden Power (Flying) / Thunder Wave / Return<br>Golem (Adamant): Earthquake / Rock Slide / Hidden Power (Ghost) / Explosion<br>Dusclops (Adamant): Shadow Ball / Return / Rock Slide |
| Cooper (`TRAINER_POKEMANIAC_COOPER`) | 56 | Wobbuffet (Bold): Counter / Mirror Coat / Destiny Bond / Safeguard<br>Typhlosion (Timid): Thunder Punch / Flamethrower / Hidden Power (Grass)<br>Sceptile (Timid): Thunder Punch / Leaf Blade / Dragon Claw / Crunch<br>Blastoise (Quiet): Ice Beam / Surf / Earthquake / Return |
| Leah (`TRAINER_PICNICKER_LEAH`) | 57 | Milotic (Modest): Surf / Hydro Pump / Ice Beam / Rain Dance<br>Scizor (Adamant): Hidden Power (Steel) / Silver Wind / Swords Dance / Agility<br>Jolteon (Modest): Thunder / Rain Dance / Thunderbolt / Hidden Power (Grass)<br>Dugtrio (Jolly): Hidden Power (Ground) / Rock Slide / Earthquake |
| Dana (`TRAINER_PICNICKER_DANA`) | 57 | Snorlax (Adamant): Shadow Ball / Double-Edge / Return / Hidden Power (Bug)<br>Alakazam (Modest): Psychic / Thunder Punch / Fire Punch / Ice Punch<br>Gengar (Modest): Psychic / Thunderbolt / Giga Drain / Ice Punch<br>Metagross (Adamant): Meteor Mash / Earthquake / Shadow Ball / Sludge Bomb |

## Route 8

Twelve trainers are double battles at AI level 7, with 31 IVs (Hidden Power IVs where a type is
set), max happiness, and purposeful EV spreads. Rematch entries (`_2`/`_3`) use the same teams.
All moves are set explicitly (not level-up defaults) and listed below; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Julia (`TRAINER_LASS_JULIA`) | 58 | Ninetales (Timid, Lum Berry): Sunny Day / Heat Wave / Will-O-Wisp / Protect<br>Bellossom (Modest, Leftovers): Solar Beam / Sleep Powder / Moonlight / Protect<br>Clefable (Modest, Leftovers): Follow Me / Thunderbolt / Ice Beam / Protect<br>Raichu (Timid, Salac Berry): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect |
| Rich (`TRAINER_GAMER_RICH`) | 58 | Arcanine (Naive, Lum Berry): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Porygon2 (Modest, Leftovers): Thunderbolt / Ice Beam / Recover / Protect<br>Electrode (Timid, Salac Berry): Thunderbolt / Hidden Power (Ice) / Explosion / Protect<br>Weezing (Modest, Leftovers): Sludge Bomb / Flamethrower / Will-O-Wisp / Protect |
| Glenn (`TRAINER_SUPER_NERD_GLENN`) | 59 | Claydol (Modest, Leftovers): Psychic / Ice Beam / Earthquake / Protect<br>Metagross (Adamant, Leftovers): Meteor Mash / Earthquake / Explosion / Protect<br>Muk (Adamant, Sticky Hold, Leftovers): Sludge Bomb / Brick Break / Shadow Punch / Protect<br>Alakazam (Timid, Lum Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect |
| Eli & Anne (`TRAINER_TWINS_ELI_ANNE`) | 59 | Espeon (Timid, Lum Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect<br>Umbreon (Careful, Leftovers): Moonlight / Toxic / Helping Hand / Protect<br>Jolteon (Timid, Salac Berry): Thunderbolt / Hidden Power (Ice) / Thunder Wave / Protect<br>Vaporeon (Modest, Leftovers): Surf / Ice Beam / Helping Hand / Protect |
| Stan (`TRAINER_GAMER_STAN`) | 60 | Lanturn (Modest, Leftovers): Surf / Thunderbolt / Ice Beam / Protect<br>Magneton (Modest, Lum Berry): Thunderbolt / Thunder Wave / Hidden Power (Fire) / Protect<br>Snorlax (Adamant, Leftovers): Return / Shadow Ball / Rock Slide / Protect<br>Skarmory (Impish, Sturdy, Leftovers): Drill Peck / Steel Wing / Toxic / Protect |
| Paige (`TRAINER_LASS_PAIGE`) | 60 | Kangaskhan (Jolly, Lum Berry): Fake Out / Return / Brick Break / Protect<br>Gardevoir (Modest, Leftovers): Psychic / Thunderbolt / Will-O-Wisp / Protect<br>Milotic (Modest, Leftovers): Surf / Ice Beam / Recover / Protect<br>Blissey (Bold, Leftovers): Seismic Toss / Softboiled / Thunder Wave / Protect |
| Leslie (`TRAINER_SUPER_NERD_LESLIE`) | 61 | Jynx (Timid, Lum Berry): Fake Out / Ice Beam / Psychic / Lovely Kiss<br>Electabuzz (Timid, Salac Berry): Follow Me / Thunderbolt / Hidden Power (Ice) / Protect<br>Starmie (Timid, Leftovers): Surf / Psychic / Thunderbolt / Ice Beam<br>Magmar (Timid, Charcoal): Flamethrower / Thunder Punch / Cross Chop / Protect |
| Andrea (`TRAINER_LASS_ANDREA`) | 61 | Persian (Jolly, Lum Berry): Fake Out / Return / Shadow Ball / Protect<br>Vileplume (Modest, Leftovers): Solar Beam / Sleep Powder / Sludge Bomb / Protect<br>Ampharos (Modest, Leftovers): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Azumarill (Adamant, Huge Power, Salac Berry): Return / Brick Break / Dig / Protect |
| Megan (`TRAINER_LASS_MEGAN`) | 62 | Ludicolo (Modest, Lum Berry): Fake Out / Rain Dance / Surf / Giga Drain<br>Kingdra (Modest, Mystic Water): Surf / Ice Beam / Hydro Pump / Protect<br>Altaria (Modest, Leftovers): Dragon Claw / Flamethrower / Hidden Power (Ice) / Protect<br>Granbull (Adamant, Leftovers): Return / Brick Break / Rock Slide / Protect |
| Aidan (`TRAINER_SUPER_NERD_AIDAN`) | 62 | Gengar (Timid, Salac Berry): Thunderbolt / Ice Punch / Hidden Power (Fighting) / Will-O-Wisp<br>Scizor (Adamant, Leftovers): Steel Wing / Return / Aerial Ace / Protect<br>Crobat (Jolly, Lum Berry): Sludge Bomb / Air Cutter / Shadow Ball / Protect<br>Dusclops (Impish, Leftovers): Shadow Ball / Will-O-Wisp / Pain Split / Protect |
| Ricardo (`TRAINER_BIKER_RICARDO`) | 63 | Houndoom (Timid, Flash Fire, Charcoal): Flamethrower / Crunch / Sunny Day / Protect<br>Mightyena (Jolly, Lum Berry): Return / Shadow Ball / Crunch / Protect<br>Typhlosion (Timid, Salac Berry): Fire Blast / Thunder Punch / Hidden Power (Water) / Protect<br>Tyranitar (Naive, Leftovers): Rock Slide / Crunch / Flamethrower / Protect |
| Jaren (`TRAINER_BIKER_JAREN`) | 63 | Salamence (Naive, Lum Berry): Dragon Claw / Earthquake / Rock Slide / Fire Blast<br>Flygon (Jolly, Leftovers): Earthquake / Rock Slide / Return / Protect<br>Gyarados (Adamant, Leftovers): Dragon Dance / Return / Earthquake / Surf<br>Charizard (Timid, Salac Berry): Heat Wave / Dragon Claw / Hidden Power (Grass) / Protect |

## Victory Road

All twelve trainers (Cooltrainers, Cool Couple, Pokemaniac, Black Belt, Jugglers, Tamer) are double battles at AI
level 7 with six level 95 Pokemon each, 31 IVs (Hidden Power IVs where a type is set), max happiness, and purposeful
EV spreads. Ray & Tyra share one team. All are rematchable with the VS Seeker (same team). All moves are set explicitly; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Naomi (`TRAINER_COOLTRAINER_NAOMI`) | 95 | Ninetales (Timid, Lum Berry): Sunny Day / Heat Wave / Will-O-Wisp / Protect<br>Arcanine (Naive, Lum Berry): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Vaporeon (Modest, Leftovers): Surf / Ice Beam / Helping Hand / Protect<br>Salamence (Naive, Leftovers): Dragon Claw / Earthquake / Rock Slide / Fire Blast<br>Skarmory (Impish, Leftovers): Drill Peck / Steel Wing / Toxic / Protect<br>Persian (Jolly, Salac Berry): Fake Out / Return / Shadow Ball / Protect |
| Rolando (`TRAINER_COOLTRAINER_ROLANDO`) | 95 | Metagross (Adamant, Leftovers): Meteor Mash / Earthquake / Explosion / Protect<br>Gengar (Timid, Salac Berry): Thunderbolt / Ice Punch / Hidden Power (Fighting) / Will-O-Wisp<br>Alakazam (Timid, Lum Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect<br>Gyarados (Adamant, Leftovers): Dragon Dance / Return / Earthquake / Surf<br>Porygon2 (Modest, Leftovers): Thunderbolt / Ice Beam / Recover / Protect<br>Blissey (Bold, Leftovers): Seismic Toss / Softboiled / Thunder Wave / Protect |
| George (`TRAINER_COOLTRAINER_GEORGE`) | 95 | Swampert (Adamant, Leftovers): Earthquake / Surf / Ice Beam / Protect<br>Aerodactyl (Jolly, Lum Berry): Rock Slide / Double Edge / Aerial Ace / Protect<br>Houndoom (Timid, Charcoal): Flamethrower / Crunch / Sunny Day / Protect<br>Heracross (Adamant, Leftovers): Megahorn / Brick Break / Rock Slide / Protect<br>Steelix (Impish, Leftovers): Earthquake / Rock Slide / Iron Tail / Protect<br>Dragonite (Adamant, Lum Berry): Dragon Claw / Earthquake / Fire Punch / Protect |
| Colby (`TRAINER_COOLTRAINER_COLBY`) | 95 | Flygon (Jolly, Leftovers): Earthquake / Rock Slide / Return / Protect<br>Crobat (Jolly, Lum Berry): Sludge Bomb / Air Cutter / Shadow Ball / Protect<br>Scizor (Adamant, Leftovers): Steel Wing / Return / Aerial Ace / Protect<br>Jolteon (Timid, Salac Berry): Thunderbolt / Hidden Power (Ice) / Thunder Wave / Protect<br>Milotic (Modest, Leftovers): Surf / Ice Beam / Recover / Protect<br>Forretress (Impish, Leftovers): Explosion / Spikes / Toxic / Protect |
| Caroline (`TRAINER_COOLTRAINER_CAROLINE`) | 95 | Ludicolo (Modest, Lum Berry): Fake Out / Rain Dance / Surf / Giga Drain<br>Raichu (Timid, Salac Berry): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Charizard (Timid, Salac Berry): Heat Wave / Dragon Claw / Hidden Power (Grass) / Protect<br>Venusaur (Modest, Leftovers): Solar Beam / Sleep Powder / Sludge Bomb / Protect<br>Clefable (Modest, Leftovers): Follow Me / Thunderbolt / Ice Beam / Protect<br>Aggron (Adamant, Leftovers): Rock Slide / Earthquake / Iron Tail / Protect |
| Alexa (`TRAINER_COOLTRAINER_ALEXA`) | 95 | Dewgong (Modest, Leftovers): Fake Out / Surf / Ice Beam / Protect<br>Blaziken (Naive, Lum Berry): Flamethrower / Brick Break / Aerial Ace / Protect<br>Ampharos (Modest, Leftovers): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Dusclops (Impish, Leftovers): Shadow Ball / Will-O-Wisp / Pain Split / Protect<br>Shiftry (Naive, Salac Berry): Fake Out / Giga Drain / Faint Attack / Protect<br>Cloyster (Modest, Leftovers): Surf / Ice Beam / Toxic / Protect |
| Ray & Tyra (`TRAINER_COOL_COUPLE_RAY_TYRA`) | 95 | Nidoqueen (Adamant, Leftovers): Helping Hand / Sludge Bomb / Superpower / Protect<br>Nidoking (Adamant, Lum Berry): Sludge Bomb / Megahorn / Rock Slide / Protect<br>Kangaskhan (Jolly, Lum Berry): Fake Out / Return / Brick Break / Protect<br>Miltank (Adamant, Leftovers): Return / Milk Drink / Helping Hand / Protect<br>Delcatty (Jolly, Salac Berry): Helping Hand / Return / Shadow Ball / Protect<br>Rhydon (Adamant, Leftovers): Rock Slide / Earthquake / Megahorn / Protect |
| Dawson (`TRAINER_POKEMANIAC_DAWSON`) | 95 | Lapras (Modest, Leftovers): Surf / Ice Beam / Thunderbolt / Protect<br>Kabutops (Adamant, Lum Berry): Rock Slide / Slash / Aerial Ace / Protect<br>Slowking (Calm, Leftovers): Psychic / Surf / Ice Beam / Protect<br>Omastar (Modest, Leftovers): Surf / Ice Beam / Rock Slide / Protect<br>Snorlax (Adamant, Leftovers): Return / Shadow Ball / Rock Slide / Protect<br>Tyranitar (Naive, Leftovers): Rock Slide / Crunch / Flamethrower / Protect |
| Daisuke (`TRAINER_BLACK_BELT_DAISUKE`) | 95 | Hitmontop (Adamant, Leftovers): Mach Punch / Brick Break / Rock Slide / Helping Hand<br>Hariyama (Adamant, Lum Berry): Fake Out / Brick Break / Rock Slide / Protect<br>Medicham (Jolly, Salac Berry): Hi Jump Kick / Ice Punch / Thunder Punch / Protect<br>Machamp (Adamant, Leftovers): Cross Chop / Rock Slide / Earthquake / Protect<br>Breloom (Adamant, Lum Berry): Spore / Focus Punch / Brick Break / Protect<br>Poliwrath (Adamant, Leftovers): Brick Break / Ice Punch / Earthquake / Protect |
| Nelson (`TRAINER_JUGGLER_NELSON`) | 95 | Mr. Mime (Calm, Leftovers): Follow Me / Psychic / Thunderbolt / Protect<br>Xatu (Timid, Lum Berry): Psychic / Aerial Ace / Hidden Power (Fire) / Protect<br>Electrode (Timid, Salac Berry): Thunderbolt / Hidden Power (Ice) / Explosion / Protect<br>Hypno (Modest, Leftovers): Psychic / Hypnosis / Thunder Wave / Protect<br>Slowbro (Calm, Leftovers): Surf / Psychic / Ice Beam / Protect<br>Claydol (Modest, Leftovers): Psychic / Ice Beam / Earthquake / Protect |
| Gregory (`TRAINER_JUGGLER_GREGORY`) | 95 | Sableye (Impish, Leftovers): Fake Out / Shadow Ball / Helping Hand / Protect<br>Exeggutor (Modest, Lum Berry): Sunny Day / Solar Beam / Psychic / Protect<br>Espeon (Timid, Lum Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect<br>Gardevoir (Modest, Leftovers): Psychic / Thunderbolt / Will-O-Wisp / Protect<br>Starmie (Timid, Leftovers): Surf / Psychic / Thunderbolt / Ice Beam<br>Banette (Adamant, Leftovers): Shadow Ball / Return / Will-O-Wisp / Protect |
| Vincent (`TRAINER_TAMER_VINCENT`) | 95 | Tauros (Jolly, Lum Berry): Return / Earthquake / Iron Tail / Protect<br>Altaria (Modest, Leftovers): Dragon Claw / Flamethrower / Hidden Power (Ice) / Protect<br>Granbull (Adamant, Leftovers): Return / Brick Break / Rock Slide / Protect<br>Ursaring (Adamant, Leftovers): Return / Brick Break / Rock Slide / Protect<br>Kingdra (Modest, Mystic Water): Surf / Ice Beam / Hydro Pump / Protect<br>Mightyena (Jolly, Lum Berry): Return / Shadow Ball / Crunch / Protect |

## Saffron City Dojo

The four black belts are double battles at AI level 8 (level 76); Master Koichi is AI level 9 (level 78) and
may use a semi-legendary (Raikou). 31 IVs (Hidden Power IVs where a type is set), max happiness, purposeful EV spreads.
All five are rematchable with the VS Seeker using the same team. All moves are set explicitly; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Hitoshi (`TRAINER_BLACK_BELT_HITOSHI`) | 76 | Medicham (Jolly, Lum Berry): Fake Out / Hi Jump Kick / Ice Punch / Protect<br>Poliwrath (Modest, Leftovers): Surf / Brick Break / Ice Beam / Protect<br>Blaziken (Naive, Charcoal): Flamethrower / Brick Break / Rock Slide / Protect<br>Hariyama (Adamant, Black Belt): Cross Chop / Rock Slide / Return / Protect |
| Hideki (`TRAINER_BLACK_BELT_HIDEKI`) | 76 | Breloom (Jolly, Leftovers): Spore / Brick Break / Return / Protect<br>Heracross (Adamant, Salac Berry): Megahorn / Brick Break / Rock Slide / Protect<br>Snorlax (Adamant, Leftovers): Return / Shadow Ball / Brick Break / Protect<br>Scizor (Adamant, Lum Berry): Steel Wing / Aerial Ace / Return / Protect |
| Aaron (`TRAINER_BLACK_BELT_AARON`) | 76 | Primeape (Jolly, Lum Berry): Cross Chop / Return / Rock Slide / Protect<br>Kangaskhan (Adamant, Leftovers): Fake Out / Return / Brick Break / Protect<br>Swampert (Modest, Leftovers): Muddy Water / Ice Beam / Rock Slide / Protect<br>Ursaring (Adamant, Black Belt): Return / Brick Break / Crunch / Protect |
| Mike (`TRAINER_BLACK_BELT_MIKE`) | 76 | Hitmontop (Adamant, Lum Berry): Helping Hand / Brick Break / Rock Slide / Protect<br>Gengar (Timid, Salac Berry): Shadow Ball / Thunderbolt / Ice Punch / Will-O-Wisp<br>Gyarados (Adamant, Leftovers): Dragon Dance / Return / Earthquake / Protect<br>Machamp (Adamant, Black Belt): Cross Chop / Rock Slide / Return / Protect |
| Master Koichi (`TRAINER_BLACK_BELT_KOICHI`) | 78 | Hitmontop (Adamant, Leftovers): Helping Hand / Brick Break / Return / Protect<br>Hitmonchan (Adamant, Salac Berry): Mach Punch / Ice Punch / Thunder Punch / Protect<br>Hitmonlee (Jolly, Lum Berry): Hi Jump Kick / Rock Slide / Brick Break / Protect<br>Raikou (Timid, Leftovers): Thunderbolt / Crunch / Hidden Power (Ice) / Protect |

## Saffron City Gym

All eight are double battles. The seven trainers other than Sabrina are AI level 7, level 80, with 4 Pokémon each.
Sabrina is AI level 10 (level 82), has 6 Pokémon and uses three legendaries (Jirachi, Celebi, Mew), with Mew as the ace in the last slot.
31 IVs (Hidden Power IVs where a type is set), max happiness, purposeful EV spreads. All moves are set explicitly; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Sabrina (`TRAINER_LEADER_SABRINA`) | 82 | Alakazam (Timid, Twisted Spoon): Psychic / Shadow Ball / Hidden Power (Fire) / Protect<br>Jirachi (Modest, Leftovers): Psychic / Thunderbolt / Helping Hand / Protect<br>Celebi (Modest, Sitrus Berry): Psychic / Giga Drain / Recover / Protect<br>Gengar (Timid, Salac Berry): Shadow Ball / Thunderbolt / Hypnosis / Protect<br>Espeon (Timid, Focus Band): Psychic / Shadow Ball / Calm Mind / Protect<br>Mew (Timid, Lum Berry): Psychic / Fire Blast / Ice Beam / Protect |
| Johan (`TRAINER_PSYCHIC_JOHAN`) | 80 | Mr. Mime (Calm, Leftovers): Fake Out / Follow Me / Psychic / Protect<br>Alakazam (Timid, Twisted Spoon): Psychic / Ice Punch / Fire Punch / Protect<br>Slowking (Modest, Own Tempo, Lum Berry): Surf / Psychic / Ice Beam / Protect<br>Exeggutor (Modest, Sitrus Berry): Psychic / Giga Drain / Sleep Powder / Protect |
| Tyron (`TRAINER_PSYCHIC_TYRON`) | 80 | Medicham (Jolly, Lum Berry): Fake Out / Brick Break / Rock Slide / Protect<br>Gardevoir (Timid, Leftovers): Psychic / Thunderbolt / Will-O-Wisp / Protect<br>Starmie (Timid, Natural Cure, Mystic Water): Surf / Thunderbolt / Ice Beam / Protect<br>Grumpig (Modest, Sitrus Berry): Psychic / Icy Wind / Calm Mind / Protect |
| Cameron (`TRAINER_PSYCHIC_CAMERON`) | 80 | Claydol (Adamant, Leftovers): Earthquake / Psychic / Rock Slide / Protect<br>Xatu (Timid, Lum Berry): Psychic / Drill Peck / Thunder Wave / Protect<br>Slowbro (Modest, Own Tempo, Sitrus Berry): Surf / Psychic / Ice Beam / Protect<br>Girafarig (Timid, Twisted Spoon): Psychic / Thunderbolt / Crunch / Protect |
| Preston (`TRAINER_PSYCHIC_PRESTON`) | 80 | Jynx (Timid, Never Melt Ice): Fake Out / Ice Beam / Psychic / Lovely Kiss<br>Hypno (Calm, Leftovers): Psychic / Thunder Wave / Reflect / Protect<br>Starmie (Timid, Natural Cure, Petaya Berry): Surf / Psychic / Thunderbolt / Protect<br>Metagross (Adamant, Choice Band): Meteor Mash / Earthquake / Rock Slide / Explosion |
| Amanda (`TRAINER_CHANNELER_AMANDA`) | 80 | Sableye (Adamant, Leftovers): Fake Out / Shadow Ball / Helping Hand / Recover<br>Gengar (Timid, Spell Tag): Thunderbolt / Ice Punch / Will-O-Wisp / Protect<br>Dusclops (Adamant, Sitrus Berry): Shadow Ball / Rock Slide / Will-O-Wisp / Protect<br>Misdreavus (Timid, Lum Berry): Psychic / Thunderbolt / Calm Mind / Protect |
| Stacy (`TRAINER_CHANNELER_STACY`) | 80 | Crobat (Jolly, Lum Berry): Sludge Bomb / Aerial Ace / Taunt / Protect<br>Banette (Adamant, Spell Tag): Shadow Ball / Helping Hand / Will-O-Wisp / Protect<br>Umbreon (Calm, Leftovers): Faint Attack / Helping Hand / Moonlight / Protect<br>Gengar (Timid, Salac Berry): Psychic / Thunderbolt / Giga Drain / Protect |
| Tasha (`TRAINER_CHANNELER_TASHA`) | 80 | Ninetales (Timid, Charcoal): Heat Wave / Will-O-Wisp / Hypnosis / Protect<br>Dusclops (Impish, Leftovers): Shadow Ball / Ice Beam / Pain Split / Protect<br>Shedinja (Adamant, Lum Berry): Shadow Ball / Silver Wind / Aerial Ace / Protect<br>Misdreavus (Timid, Sitrus Berry): Shadow Ball / Thunderbolt / Psychic / Protect |

## Celadon City Gym

The seven trainers other than Erika are double battles at AI level 7, all level 66, with 31 IVs (Hidden Power IVs where a type is
set), max happiness, and purposeful EV spreads. All moves are set explicitly and listed below; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Kay (`TRAINER_LASS_KAY`) | 66 | Delcatty (Jolly, Silk Scarf): Return / Thunderbolt / Shadow Ball / Protect<br>Meganium (Modest, Leftovers): Solar Beam / Earthquake / Leech Seed / Protect<br>Wigglytuff (Modest, Leftovers): Hyper Voice / Ice Beam / Fire Blast / Protect<br>Miltank (Adamant, Lum Berry): Helping Hand / Return / Earthquake / Milk Drink |
| Lisa (`TRAINER_LASS_LISA`) | 66 | Ninetales (Timid, Lum Berry): Sunny Day / Heat Wave / Will-O-Wisp / Protect<br>Exeggutor (Modest, Leftovers): Solar Beam / Psychic / Sleep Powder / Protect<br>Venusaur (Modest, Leftovers): Solar Beam / Sludge Bomb / Sleep Powder / Protect<br>Snorlax (Adamant, Thick Fat, Leftovers): Return / Earthquake / Shadow Ball / Protect |
| Tina (`TRAINER_PICNICKER_TINA`) | 66 | Breloom (Jolly, Lum Berry): Spore / Sky Uppercut / Brick Break / Protect<br>Heracross (Jolly, Guts, Salac Berry): Megahorn / Brick Break / Rock Slide / Protect<br>Pidgeot (Jolly, Sharp Beak): Aerial Ace / Return / Quick Attack / Protect<br>Swampert (Mild, Leftovers): Muddy Water / Earthquake / Ice Beam / Protect |
| Bridget (`TRAINER_BEAUTY_BRIDGET`) | 66 | Dewgong (Modest, Lum Berry): Fake Out / Icy Wind / Surf / Protect<br>Milotic (Modest, Leftovers): Surf / Ice Beam / Recover / Protect<br>Gardevoir (Timid, Leftovers): Psychic / Thunderbolt / Calm Mind / Protect<br>Altaria (Naive, Dragon Fang): Dragon Claw / Earthquake / Flamethrower / Protect |
| Tamia (`TRAINER_BEAUTY_TAMIA`) | 66 | Persian (Jolly, Lum Berry): Fake Out / Return / Shadow Ball / Protect<br>Bellossom (Modest, Leftovers): Solar Beam / Sleep Powder / Moonlight / Protect<br>Umbreon (Careful, Leftovers): Moonlight / Toxic / Helping Hand / Protect<br>Starmie (Timid, Natural Cure, Salac Berry): Surf / Psychic / Thunderbolt / Ice Beam |
| Lori (`TRAINER_BEAUTY_LORI`) | 66 | Ludicolo (Modest, Lum Berry): Fake Out / Rain Dance / Surf / Giga Drain<br>Kingdra (Modest, Mystic Water): Surf / Ice Beam / Hydro Pump / Protect<br>Blissey (Bold, Leftovers): Seismic Toss / Soft-Boiled / Thunder Wave / Protect<br>Espeon (Timid, Salac Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect |
| Mary (`TRAINER_COOLTRAINER_MARY`) | 66 | Tauros (Jolly, Leftovers): Return / Earthquake / Iron Tail / Protect<br>Gengar (Timid, Salac Berry): Thunderbolt / Ice Punch / Hidden Power (Fighting) / Will-O-Wisp<br>Metagross (Adamant, Leftovers): Meteor Mash / Earthquake / Explosion / Protect<br>Salamence (Naive, Lum Berry): Dragon Claw / Earthquake / Rock Slide / Fire Blast |

### Erika

Erika (`TRAINER_LEADER_ERIKA`) is a double battle at AI level 9 (her last slot, Celebi, is the ace), level 68, 6 Pokémon, 31 IVs, max happiness and purposeful EV spreads. Sun team; legendary species allowed for her.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Erika (`TRAINER_LEADER_ERIKA`) | 68 | Ninetales (Timid, Lum Berry): Sunny Day / Heat Wave / Will-O-Wisp / Protect<br>Exeggutor (Modest, Leftovers): Solar Beam / Psychic / Sleep Powder / Protect<br>Shiftry (Timid, Miracle Seed): Fake Out / Solar Beam / Extrasensory / Protect<br>Arcanine (Naive, Charcoal): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Venusaur (Modest, Leftovers): Solar Beam / Sludge Bomb / Sleep Powder / Protect<br>Celebi (Timid, Leftovers): Solar Beam / Psychic / Recover / Protect |

## Celadon City Game Corner

The Rocket Grunt guarding the Rocket Hideout poster is a double battle at AI level 7, with 31 IVs,
max happiness and purposeful EV spreads. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Grunt (`TRAINER_TEAM_ROCKET_GRUNT_7`) | 65 | Tyranitar (Adamant, Leftovers): Rock Slide / Earthquake / Crunch / Protect<br>Crobat (Jolly, Lum Berry): Sludge Bomb / Aerial Ace / Shadow Ball / Protect<br>Weezing (Impish, Leftovers): Sludge Bomb / Will-O-Wisp / Pain Split / Protect<br>Absol (Adamant, Scope Lens): Swords Dance / Return / Shadow Ball / Rock Slide |

## Route 13

The six trainers below are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Biker Jared (`TRAINER_BIKER_JARED`) | 75 | Crobat (Jolly, Lum Berry): Aerial Ace / Poison Fang / Confuse Ray / Protect<br>Weezing (Adamant, Leftovers): Sludge Bomb / Shadow Ball / Will-O-Wisp / Protect<br>Arcanine (Naive, Salac Berry): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Houndoom (Timid, Leftovers): Fire Blast / Crunch / Will-O-Wisp / Protect |
| Beauty Lola (`TRAINER_BEAUTY_LOLA`) | 75 | Milotic (Modest, Leftovers): Surf / Ice Beam / Recover / Protect<br>Gardevoir (Timid, Lum Berry): Psychic / Thunderbolt / Will-O-Wisp / Protect<br>Bellossom (Bold, Leftovers): Giga Drain / Sleep Powder / Sunny Day / Protect<br>Delcatty (Jolly, Silk Scarf): Helping Hand / Return / Thunder Wave / Protect |
| Beauty Sheila (`TRAINER_BEAUTY_SHEILA`) | 75 | Ninetales (Timid, Leftovers): Flamethrower / Heat Wave / Will-O-Wisp / Protect<br>Vileplume (Modest, Leftovers): Giga Drain / Sleep Powder / Sludge Bomb / Protect<br>Wigglytuff (Modest, Lum Berry): Hyper Voice / Shadow Ball / Ice Beam / Protect<br>Tropius (Bold, Sitrus Berry): Solar Beam / Aerial Ace / Leech Seed / Protect |
| Bird Keeper Perry (`TRAINER_BIRD_KEEPER_PERRY`) | 75 | Skarmory (Impish, Leftovers): Drill Peck / Toxic / Spikes / Protect<br>Pidgeot (Jolly, Lum Berry): Aerial Ace / Return / Quick Attack / Protect<br>Swellow (Jolly, Salac Berry): Aerial Ace / Return / Quick Attack / Protect<br>Salamence (Adamant, Leftovers): Dragon Claw / Fly / Earthquake / Protect |
| Bird Keeper Robert (`TRAINER_BIRD_KEEPER_ROBERT`) | 75 | Gyarados (Adamant, Lum Berry): Waterfall / Return / Earthquake / Protect<br>Aerodactyl (Jolly, Salac Berry): Rock Slide / Earthquake / Aerial Ace / Protect<br>Altaria (Adamant, Leftovers): Dragon Claw / Aerial Ace / Fire Blast / Protect<br>Dodrio (Jolly, Leftovers): Drill Peck / Return / Quick Attack / Protect |
| Picnicker Gwen (`TRAINER_PICNICKER_GWEN`) | 75 | Granbull (Adamant, Leftovers): Return / Earthquake / Rock Slide / Protect<br>Ampharos (Modest, Leftovers): Thunderbolt / Thunder Wave / Fire Punch / Protect<br>Venusaur (Modest, Leftovers): Giga Drain / Sleep Powder / Sludge Bomb / Protect<br>Miltank (Adamant, Leftovers): Helping Hand / Return / Body Slam / Protect |

## Route 14

The trainers below are double battles at AI level 7, with 31 IVs, max happiness and purposeful EV spreads. Levels rise by 1 every three trainers from north to south (75, 76, 77, 78; Kiri & Jan share one team and count as two trainers). Rematches use the same teams. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Bird Keeper Carter (`TRAINER_BIRD_KEEPER_CARTER`) | 75 | Charizard (Modest, Charcoal): Flamethrower / Aerial Ace / Dragon Claw / Protect<br>Xatu (Timid, Leftovers): Psychic / Aerial Ace / Confuse Ray / Protect<br>Fearow (Jolly, Sharp Beak): Drill Peck / Return / Quick Attack / Protect<br>Mantine (Bold, Leftovers): Surf / Ice Beam / Aerial Ace / Protect |
| Bird Keeper Mitch (`TRAINER_BIRD_KEEPER_MITCH`) | 75 | Dragonite (Adamant, Lum Berry): Dragon Claw / Aerial Ace / Rock Slide / Protect<br>Crobat (Jolly, Sharp Beak): Aerial Ace / Sludge Bomb / Confuse Ray / Protect<br>Pelipper (Modest, Mystic Water): Surf / Ice Beam / Toxic / Protect<br>Tropius (Bold, Leftovers): Giga Drain / Aerial Ace / Leech Seed / Protect |
| Bird Keeper Beck (`TRAINER_BIRD_KEEPER_BECK`) | 75 | Salamence (Adamant, Leftovers): Dragon Claw / Aerial Ace / Rock Slide / Protect<br>Noctowl (Calm, Leftovers): Psychic / Aerial Ace / Hypnosis / Protect<br>Pidgeot (Jolly, Salac Berry): Aerial Ace / Return / Quick Attack / Protect<br>Togetic (Bold, Leftovers): Aerial Ace / Shadow Ball / Thunder Wave / Protect |
| Bird Keeper Marlon (`TRAINER_BIRD_KEEPER_MARLON`) | 76 | Gyarados (Adamant, Lum Berry): Waterfall / Return / Rock Slide / Protect<br>Flygon (Adamant, Leftovers): Earthquake / Dragon Claw / Rock Slide / Protect<br>Scyther (Jolly, Silver Powder): Aerial Ace / Brick Break / Quick Attack / Protect<br>Ninjask (Jolly, Salac Berry): Aerial Ace / Return / Double Team / Protect |
| Biker Isaac (`TRAINER_BIKER_ISAAC`) | 76 | Arcanine (Naive, Lum Berry): Flamethrower / Extreme Speed / Crunch / Protect<br>Weezing (Modest, Leftovers): Sludge Bomb / Fire Blast / Shadow Ball / Protect<br>Tyranitar (Adamant, Leftovers): Rock Slide / Crunch / Thunder Wave / Protect<br>Mightyena (Jolly, Silk Scarf): Crunch / Return / Shadow Ball / Protect |
| Biker Malik (`TRAINER_BIKER_MALIK`) | 76 | Manectric (Timid, Salac Berry): Thunderbolt / Crunch / Thunder Wave / Protect<br>Houndoom (Timid, Flash Fire, Charcoal): Fire Blast / Crunch / Will O Wisp / Protect<br>Muk (Adamant, Sitrus Berry): Sludge Bomb / Brick Break / Fire Punch / Protect<br>Electrode (Timid, Leftovers): Thunderbolt / Thunder Wave / Light Screen / Protect |
| Bird Keeper Donald (`TRAINER_BIRD_KEEPER_DONALD`) | 77 | Dodrio (Jolly, Salac Berry): Drill Peck / Return / Rock Slide / Protect<br>Altaria (Adamant, Leftovers): Dragon Claw / Aerial Ace / Earthquake / Protect<br>Masquerain (Modest, Leftovers): Surf / Ice Beam / Aerial Ace / Protect<br>Swellow (Jolly, Sharp Beak): Aerial Ace / Return / Quick Attack / Protect |
| Biker Gerald (`TRAINER_BIKER_GERALD`) | 77 | Nidoking (Naive, Lum Berry): Sludge Bomb / Megahorn / Ice Beam / Thunderbolt<br>Nidoqueen (Adamant, Leftovers): Sludge Bomb / Rock Slide / Superpower / Protect<br>Magmar (Timid, Charcoal): Flamethrower / Thunder Punch / Cross Chop / Protect<br>Electabuzz (Timid, Magnet): Thunderbolt / Ice Punch / Cross Chop / Protect |
| Biker Lukas (`TRAINER_BIKER_LUKAS`) | 77 | Arbok (Adamant, Leftovers): Sludge Bomb / Rock Slide / Glare / Protect<br>Crobat (Jolly, Sharp Beak): Aerial Ace / Sludge Bomb / Confuse Ray / Protect<br>Sneasel (Jolly, Scope Lens): Fake Out / Return / Shadow Ball / Protect<br>Gengar (Timid, Salac Berry): Shadow Ball / Thunderbolt / Will O Wisp / Protect |
| Bird Keeper Benny (`TRAINER_BIRD_KEEPER_BENNY`) | 78 | Skarmory (Impish, Leftovers): Drill Peck / Steel Wing / Toxic / Protect<br>Aerodactyl (Jolly, Lum Berry): Rock Slide / Earthquake / Aerial Ace / Protect<br>Altaria (Adamant, Sitrus Berry): Dragon Claw / Earthquake / Aerial Ace / Protect<br>Pidgeot (Jolly, Sharp Beak): Aerial Ace / Return / Quick Attack / Protect |
| Twins Kiri & Jan (`TRAINER_TWINS_KIRI_JAN`) | 78 | Plusle (Timid, Salac Berry): Thunderbolt / Helping Hand / Encore / Protect<br>Minun (Timid, Leftovers): Thunderbolt / Helping Hand / Thunder Wave / Protect<br>Ninetales (Timid, Charcoal): Flamethrower / Will O Wisp / Confuse Ray / Protect<br>Delcatty (Jolly, Silk Scarf): Return / Shadow Ball / Double Edge / Protect |

## Route 15

The trainers below are double battles at AI level 7, with 31 IVs, max happiness and purposeful EV spreads. Levels rise by 1 every three trainers from east to west (78, 79, 80, 81; Ron & Mya share one team and count as two trainers). Rematches use the same teams. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Picnicker Yazmin (`TRAINER_PICNICKER_YAZMIN`) | 81 | Vileplume (Modest, Leftovers): Giga Drain / Sludge Bomb / Sleep Powder / Protect<br>Clefable (Calm, Leftovers): Helping Hand / Thunderbolt / Ice Beam / Protect<br>Snorlax (Adamant, Sitrus Berry): Return / Shadow Ball / Brick Break / Protect<br>Tangela (Bold, Leftovers): Giga Drain / Sleep Powder / Stun Spore / Protect |
| Picnicker Celia (`TRAINER_PICNICKER_CELIA`) | 81 | Raichu (Timid, Salac Berry): Thunderbolt / Surf / Thunder Wave / Protect<br>Kangaskhan (Adamant, Silk Scarf): Fake Out / Return / Brick Break / Protect<br>Ninetales (Timid, Charcoal): Flamethrower / Will O Wisp / Shadow Ball / Protect<br>Wigglytuff (Modest, Leftovers): Thunderbolt / Ice Beam / Helping Hand / Protect |
| Bird Keeper Edwin (`TRAINER_BIRD_KEEPER_EDWIN`) | 81 | Pidgeot (Jolly, Sharp Beak): Aerial Ace / Return / Quick Attack / Protect<br>Dodrio (Jolly, Salac Berry): Drill Peck / Return / Swords Dance / Protect<br>Skarmory (Impish, Leftovers): Drill Peck / Steel Wing / Toxic / Protect<br>Aerodactyl (Jolly, Lum Berry): Rock Slide / Earthquake / Aerial Ace / Protect |
| Bird Keeper Chester (`TRAINER_BIRD_KEEPER_CHESTER`) | 80 | Gyarados (Adamant, Lum Berry): Waterfall / Return / Earthquake / Protect<br>Crobat (Jolly, Scope Lens): Aerial Ace / Sludge Bomb / Confuse Ray / Protect<br>Swellow (Jolly, Salac Berry): Aerial Ace / Return / Quick Attack / Protect<br>Altaria (Adamant, Leftovers): Dragon Claw / Earthquake / Aerial Ace / Protect |
| Crush Kin Ron & Mya (`TRAINER_CRUSH_KIN_RON_MYA`) | 80 | Hitmontop (Adamant, Leftovers): Helping Hand / Mach Punch / Return / Protect<br>Hitmonchan (Adamant, Lum Berry): Mach Punch / Ice Punch / Thunder Punch / Protect<br>Hitmonlee (Jolly, Liechi Berry): Hi Jump Kick / Rock Slide / Return / Protect<br>Machamp (Adamant, Sitrus Berry): Cross Chop / Rock Slide / Fire Punch / Protect |
| Picnicker Kindra (`TRAINER_PICNICKER_KINDRA`) | 79 | Meganium (Bold, Leftovers): Giga Drain / Light Screen / Helping Hand / Protect<br>Bellossom (Modest, Sitrus Berry): Giga Drain / Sleep Powder / Moonlight / Protect<br>Exeggutor (Modest, Leftovers): Psychic / Giga Drain / Sleep Powder / Protect<br>Blissey (Bold, Leftovers): Seismic Toss / Helping Hand / Soft Boiled / Protect |
| Beauty Olivia (`TRAINER_BEAUTY_OLIVIA`) | 79 | Gardevoir (Timid, Leftovers): Psychic / Thunderbolt / Will O Wisp / Protect<br>Milotic (Bold, Leftovers): Surf / Ice Beam / Recover / Protect<br>Venusaur (Modest, Miracle Seed): Giga Drain / Sludge Bomb / Sleep Powder / Protect<br>Delcatty (Jolly, Silk Scarf): Fake Out / Return / Shadow Ball / Protect |
| Picnicker Becky (`TRAINER_PICNICKER_BECKY`) | 79 | Ampharos (Modest, Leftovers): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Persian (Jolly, Silk Scarf): Fake Out / Return / Shadow Ball / Protect<br>Lapras (Modest, Leftovers): Surf / Ice Beam / Thunderbolt / Protect<br>Slowbro (Bold, Sitrus Berry): Surf / Psychic / Thunder Wave / Protect |
| Beauty Grace (`TRAINER_BEAUTY_GRACE`) | 78 | Ludicolo (Modest, Leftovers): Surf / Giga Drain / Ice Beam / Protect<br>Jynx (Timid, Lum Berry): Ice Beam / Psychic / Lovely Kiss / Protect<br>Pidgeot (Timid, Sharp Beak): Aerial Ace / Return / Quick Attack / Protect<br>Wigglytuff (Modest, Leftovers): Return / Shadow Ball / Fire Blast / Protect |
| Biker Alex (`TRAINER_BIKER_ALEX`) | 78 | Weezing (Modest, Leftovers): Sludge Bomb / Thunderbolt / Will O Wisp / Protect<br>Muk (Adamant, Sitrus Berry): Sludge Bomb / Brick Break / Shadow Ball / Protect<br>Arcanine (Naive, Salac Berry): Flamethrower / Extreme Speed / Iron Tail / Protect<br>Tyranitar (Adamant, Leftovers): Rock Slide / Crunch / Fire Punch / Protect |
| Biker Ernest (`TRAINER_BIKER_ERNEST`) | 78 | Electabuzz (Timid, Magnet): Thunderbolt / Ice Punch / Cross Chop / Protect<br>Magmar (Timid, Charcoal): Flamethrower / Thunder Punch / Cross Chop / Protect<br>Houndoom (Timid, Salac Berry): Fire Blast / Crunch / Will O Wisp / Protect<br>Mightyena (Jolly, Leftovers): Crunch / Return / Iron Tail / Protect |

## Route 16

Bikers and Cue Balls are double battles at AI level 7, with 31 IVs, max happiness and purposeful EV spreads. Rematches (VS Seeker) use the same teams. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Biker Lao (`TRAINER_BIKER_LAO`) | 68 | Mightyena (Adamant, Leftovers): Return / Shadow Ball / Yawn / Protect<br>Electabuzz (Timid, Magnet): Thunderbolt / Ice Punch / Follow Me / Protect<br>Weezing (Adamant, Leftovers): Sludge Bomb / Shadow Ball / Will-O-Wisp / Protect<br>Houndoom (Timid, Flash Fire, Charcoal): Fire Blast / Crunch / Will-O-Wisp / Protect |
| Biker Hideo (`TRAINER_BIKER_HIDEO`) | 68 | Arcanine (Naive, Lum Berry): Flamethrower / Extreme Speed / Crunch / Protect<br>Muk (Adamant, Sticky Hold, Leftovers): Sludge Bomb / Brick Break / Shadow Punch / Protect<br>Crobat (Jolly, Sharp Beak): Aerial Ace / Sludge Bomb / Confuse Ray / Protect<br>Magmar (Modest, Charcoal): Flamethrower / Thunder Punch / Follow Me / Protect |
| Biker Ruben (`TRAINER_BIKER_RUBEN`) | 68 | Arbok (Adamant, Leftovers): Sludge Bomb / Rock Slide / Glare / Protect<br>Typhlosion (Modest, Leftovers): Flamethrower / Thunder Punch / Swift / Protect<br>Manectric (Timid, Salac Berry): Thunderbolt / Crunch / Thunder Wave / Protect<br>Sneasel (Jolly, Scope Lens): Fake Out / Return / Shadow Ball / Protect |
| Cue Ball Koji (`TRAINER_CUE_BALL_KOJI`) | 68 | Hariyama (Adamant, Leftovers): Fake Out / Cross Chop / Rock Slide / Protect<br>Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Fire Punch / Protect<br>Hitmontop (Adamant, Leftovers): Helping Hand / Mach Punch / Return / Protect<br>Poliwrath (Adamant, Leftovers): Brick Break / Waterfall / Hypnosis / Protect |
| Cue Ball Luke (`TRAINER_CUE_BALL_LUKE`) | 68 | Medicham (Jolly, Black Belt): Fake Out / Hi Jump Kick / Shadow Ball / Protect<br>Heracross (Adamant, Guts, Liechi Berry): Megahorn / Brick Break / Rock Slide / Protect<br>Primeape (Adamant, Leftovers): Cross Chop / Helping Hand / Return / Protect<br>Nidoking (Naive, Lum Berry): Sludge Bomb / Megahorn / Ice Beam / Thunderbolt |
| Cue Ball Camron (`TRAINER_CUE_BALL_CAMRON`) | 68 | Breloom (Adamant, Leftovers): Spore / Brick Break / Return / Protect<br>Blaziken (Naive, Salac Berry): Blaze Kick / Sky Uppercut / Rock Slide / Protect<br>Hitmonlee (Jolly, Scope Lens): Hi Jump Kick / Return / Rock Slide / Protect<br>Nidoqueen (Adamant, Leftovers): Helping Hand / Sludge Bomb / Rock Slide / Superpower |

Young Couple Lea & Jed is a double battle at AI level 7, with 31 IVs, max happiness and purposeful
EV spreads. Rematches (VS Seeker) use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Lea & Jed (`TRAINER_YOUNG_COUPLE_LEA_JED`) | 65 | Tauros (Jolly, Silk Scarf): Return / Earthquake / Iron Tail / Protect<br>Miltank (Impish, Leftovers): Body Slam / Helping Hand / Milk Drink / Protect<br>Nidoking (Naive, Lum Berry): Earthquake / Megahorn / Ice Beam / Thunderbolt<br>Nidoqueen (Adamant, Leftovers): Sludge Bomb / Rock Slide / Superpower / Protect |

## Route 17

The ten trainers below are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Levels rise by 1 every three trainers from north to south (69, 70, 71, 72). Rematches use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Cue Ball Isaiah (`TRAINER_CUE_BALL_ISAIAH`) | 69 | Machamp (Adamant, Leftovers): Cross Chop / Rock Slide / Earthquake / Protect<br>Hariyama (Adamant, Sitrus Berry): Fake Out / Cross Chop / Rock Slide / Protect<br>Heracross (Jolly, Salac Berry): Megahorn / Brick Break / Rock Slide / Protect<br>Poliwrath (Modest, Leftovers): Surf / Brick Break / Ice Beam / Protect |
| Biker Virgil (`TRAINER_BIKER_VIRGIL`) | 69 | Weezing (Modest, Leftovers): Sludge Bomb / Fire Blast / Will-O-Wisp / Protect<br>Electabuzz (Timid, Lum Berry): Thunderbolt / Ice Punch / Cross Chop / Protect<br>Magmar (Timid, Salac Berry): Flamethrower / Thunder Punch / Cross Chop / Protect<br>Mightyena (Jolly, Leftovers): Crunch / Return / Iron Tail / Protect |
| Cue Ball Raul (`TRAINER_CUE_BALL_RAUL`) | 69 | Primeape (Jolly, Salac Berry): Cross Chop / Return / Rock Slide / Protect<br>Blaziken (Naive, Lum Berry): Flamethrower / Brick Break / Rock Slide / Protect<br>Medicham (Jolly, Leftovers): Hi Jump Kick / Ice Punch / Rock Slide / Protect<br>Hitmonlee (Jolly, Sitrus Berry): Hi Jump Kick / Rock Slide / Earthquake / Protect |
| Biker Billy (`TRAINER_BIKER_BILLY`) | 70 | Muk (Adamant, Leftovers): Sludge Bomb / Brick Break / Fire Punch / Protect<br>Manectric (Timid, Lum Berry): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Houndoom (Timid, Salac Berry): Fire Blast / Crunch / Will-O-Wisp / Protect<br>Tyranitar (Adamant, Leftovers): Rock Slide / Crunch / Earthquake / Protect |
| Biker Nikolas (`TRAINER_BIKER_NIKOLAS`) | 70 | Electrode (Timid, Salac Berry): Thunderbolt / Explosion / Taunt / Protect<br>Ampharos (Modest, Leftovers): Thunderbolt / Thunder Wave / Fire Punch / Protect<br>Flygon (Jolly, Lum Berry): Earthquake / Dragon Claw / Rock Slide / Protect<br>Gengar (Timid, Sitrus Berry): Shadow Ball / Thunderbolt / Will-O-Wisp / Protect |
| Cue Ball Jamal (`TRAINER_CUE_BALL_JAMAL`) | 70 | Hitmonchan (Adamant, Lum Berry): Ice Punch / Thunder Punch / Fire Punch / Protect<br>Hitmontop (Adamant, Leftovers): Earthquake / Rock Slide / Helping Hand / Protect<br>Breloom (Adamant, Sitrus Berry): Spore / Brick Break / Bullet Seed / Protect<br>Nidoking (Timid, Leftovers): Earthquake / Sludge Bomb / Ice Beam / Protect |
| Cue Ball Zeek (`TRAINER_CUE_BALL_ZEEK`) | 71 | Machamp (Adamant, Leftovers): Cross Chop / Rock Slide / Earthquake / Protect<br>Nidoqueen (Modest, Sitrus Berry): Earthquake / Sludge Bomb / Ice Beam / Protect<br>Heracross (Jolly, Lum Berry): Megahorn / Brick Break / Earthquake / Protect<br>Hitmontop (Jolly, Salac Berry): Earthquake / Rock Slide / Helping Hand / Protect |
| Cue Ball Corey (`TRAINER_CUE_BALL_COREY`) | 71 | Primeape (Jolly, Lum Berry): Cross Chop / Return / Rock Slide / Protect<br>Tauros (Jolly, Salac Berry): Return / Earthquake / Iron Tail / Protect<br>Hariyama (Adamant, Leftovers): Fake Out / Cross Chop / Rock Slide / Protect<br>Rhydon (Adamant, Sitrus Berry): Earthquake / Rock Slide / Megahorn / Protect |
| Biker Jaxon (`TRAINER_BIKER_JAXON`) | 71 | Arbok (Jolly, Lum Berry): Sludge Bomb / Earthquake / Rock Slide / Protect<br>Swalot (Modest, Leftovers): Sludge Bomb / Ice Beam / Shadow Ball / Protect<br>Crobat (Jolly, Salac Berry): Aerial Ace / Poison Fang / Confuse Ray / Protect<br>Skarmory (Impish, Sitrus Berry): Drill Peck / Toxic / Spikes / Protect |
| Biker William (`TRAINER_BIKER_WILLIAM`) | 72 | Salamence (Naive, Leftovers): Dragon Claw / Fire Blast / Earthquake / Protect<br>Charizard (Timid, Lum Berry): Flamethrower / Aerial Ace / Rock Slide / Protect<br>Arcanine (Naive, Salac Berry): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Gyarados (Adamant, Sitrus Berry): Waterfall / Earthquake / Return / Protect |

## Route 18

The three trainers below are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Bird Keeper Wilton (`TRAINER_BIRD_KEEPER_WILTON`) | 72 | Fearow (Jolly, Salac Berry): Drill Peck / Return / Quick Attack / Protect<br>Xatu (Modest, Leftovers): Psychic / Aerial Ace / Toxic / Protect<br>Crobat (Jolly, Lum Berry): Aerial Ace / Poison Fang / Confuse Ray / Protect<br>Ampharos (Modest, Sitrus Berry): Thunderbolt / Thunder Wave / Fire Punch / Protect |
| Bird Keeper Ramiro (`TRAINER_BIRD_KEEPER_RAMIRO`) | 72 | Charizard (Timid, Lum Berry): Flamethrower / Aerial Ace / Rock Slide / Protect<br>Flygon (Jolly, Leftovers): Earthquake / Dragon Claw / Rock Slide / Protect<br>Togetic (Modest, Sitrus Berry): Thunder Wave / Aerial Ace / Fire Blast / Protect<br>Pelipper (Modest, Salac Berry): Surf / Ice Beam / Aerial Ace / Protect |
| Bird Keeper Jacob (`TRAINER_BIRD_KEEPER_JACOB`) | 72 | Murkrow (Jolly, Salac Berry): Drill Peck / Thief / Taunt / Protect<br>Scizor (Adamant, Leftovers): Silver Wind / Swords Dance / Aerial Ace / Protect<br>Dragonite (Adamant, Lum Berry): Dragon Claw / Aerial Ace / Earthquake / Protect<br>Gengar (Timid, Sitrus Berry): Shadow Ball / Thunderbolt / Will-O-Wisp / Protect |

## Route 19

All eleven trainers are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Swimmer♂ Richard (`TRAINER_SWIMMER_MALE_RICHARD`) | 84 | Ludicolo (Modest, Lum Berry): Rain Dance / Surf / Ice Beam / Fake Out<br>Kingdra (Modest, Leftovers): Surf / Ice Beam / Hidden Power (Electric) / Protect<br>Pelipper (Modest, Leftovers): Surf / Ice Beam / Toxic / Protect<br>Qwilfish (Adamant, Salac Berry): Sludge Bomb / Return / Toxic / Protect |
| Swimmer♂ Reece (`TRAINER_SWIMMER_MALE_REECE`) | 84 | Starmie (Timid, Leftovers): Surf / Ice Beam / Thunderbolt / Recover<br>Lapras (Modest, Sitrus Berry): Surf / Ice Beam / Thunderbolt / Protect<br>Vaporeon (Bold, Leftovers): Surf / Ice Beam / Helping Hand / Protect<br>Dragonite (Hasty, Lum Berry): Dragon Claw / Aerial Ace / Thunder Wave / Protect |
| Swimmer♂ Matthew (`TRAINER_SWIMMER_MALE_MATTHEW`) | 84 | Swampert (Modest, Leftovers): Surf / Ice Beam / Rock Slide / Protect<br>Milotic (Bold, Leftovers): Surf / Ice Beam / Recover / Protect<br>Dewgong (Modest, Sitrus Berry): Fake Out / Surf / Ice Beam / Protect<br>Slowking (Calm, Leftovers): Surf / Psychic / Thunder Wave / Protect |
| Swimmer♂ Douglas (`TRAINER_SWIMMER_MALE_DOUGLAS`) | 84 | Gyarados (Jolly, Lum Berry): Return / Thunder Wave / Dragon Dance / Protect<br>Walrein (Modest, Leftovers): Surf / Blizzard / Toxic / Protect<br>Sharpedo (Modest, Salac Berry): Surf / Crunch / Ice Beam / Protect<br>Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Return / Protect |
| Swimmer♂ David (`TRAINER_SWIMMER_MALE_DAVID`) | 84 | Lanturn (Modest, Leftovers): Surf / Thunderbolt / Thunder Wave / Protect<br>Golduck (Modest, Sitrus Berry): Surf / Ice Beam / Psychic / Protect<br>Blastoise (Modest, Lum Berry): Surf / Ice Beam / Toxic / Protect<br>Poliwrath (Adamant, Leftovers): Brick Break / Surf / Ice Punch / Protect |
| Swimmer♂ Tony (`TRAINER_SWIMMER_MALE_TONY`) | 84 | Whiscash (Modest, Leftovers): Surf / Earthquake / Ice Beam / Protect<br>Mantine (Modest, Lum Berry): Surf / Ice Beam / Toxic / Protect<br>Octillery (Modest, Sitrus Berry): Surf / Ice Beam / Flamethrower / Protect<br>Quagsire (Modest, Leftovers): Surf / Ice Beam / Toxic / Protect |
| Swimmer♂ Axle (`TRAINER_SWIMMER_MALE_AXLE`) | 84 | Kabutops (Adamant, Lum Berry): Rock Slide / Return / Swords Dance / Protect<br>Omastar (Modest, Leftovers): Surf / Ice Beam / Rock Slide / Protect<br>Relicanth (Adamant, Leftovers): Double Edge / Earthquake / Rock Slide / Protect<br>Aerodactyl (Jolly, Salac Berry): Rock Slide / Aerial Ace / Taunt / Protect |
| Swimmer♀ Anya (`TRAINER_SWIMMER_FEMALE_ANYA`) | 84 | Wailord (Modest, Sitrus Berry): Water Spout / Ice Beam / Rain Dance / Protect<br>Gorebyss (Modest, Lum Berry): Surf / Ice Beam / Psychic / Protect<br>Politoed (Modest, Leftovers): Surf / Ice Beam / Hypnosis / Protect<br>Slowbro (Bold, Leftovers): Surf / Psychic / Thunder Wave / Protect |
| Swimmer♀ Alice (`TRAINER_SWIMMER_FEMALE_ALICE`) | 84 | Feraligatr (Adamant, Lum Berry): Return / Rock Slide / Ice Punch / Protect<br>Kingler (Adamant, Leftovers): Return / Surf / Swords Dance / Protect<br>Ampharos (Modest, Sitrus Berry): Thunderbolt / Thunder Wave / Fire Punch / Protect<br>Jolteon (Timid, Leftovers): Thunderbolt / Hidden Power (Ice) / Thunder Wave / Protect |
| Swimmer♀ Connie (`TRAINER_SWIMMER_FEMALE_CONNIE`) | 84 | Crawdaunt (Naive, Lum Berry): Surf / Crunch / Return / Protect<br>Tentacruel (Timid, Leftovers): Surf / Sludge Bomb / Ice Beam / Protect<br>Cloyster (Modest, Salac Berry): Surf / Ice Beam / Toxic / Protect<br>Gengar (Timid, Sitrus Berry): Shadow Ball / Thunderbolt / Will-O-Wisp / Protect |
| Sis and Bro Lia & Luc (`TRAINER_SIS_AND_BRO_LIA_LUC`) | 84 | Seaking (Adamant, Lum Berry): Return / Megahorn / Surf / Protect<br>Azumarill (Adamant, Sitrus Berry): Return / Surf / Brick Break / Protect<br>Raichu (Timid, Light Ball): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Clefable (Calm, Leftovers): Follow Me / Thunderbolt / Ice Beam / Protect |

## Route 20

All ten trainers are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Swimmer♂ Barry (`TRAINER_SWIMMER_MALE_BARRY`) | 85 | Gyarados (Jolly, Lum Berry): Return / Thunder Wave / Dragon Dance / Protect<br>Starmie (Timid, Leftovers): Surf / Ice Beam / Thunderbolt / Recover<br>Blastoise (Modest, Sitrus Berry): Surf / Ice Beam / Toxic / Protect<br>Heracross (Adamant, Salac Berry): Megahorn / Brick Break / Return / Protect |
| Swimmer♂ Dean (`TRAINER_SWIMMER_MALE_DEAN`) | 85 | Ludicolo (Modest, Lum Berry): Fake Out / Surf / Ice Beam / Protect<br>Kingdra (Modest, Leftovers): Rain Dance / Surf / Ice Beam / Protect<br>Omastar (Modest, Leftovers): Surf / Ice Beam / Toxic / Protect<br>Qwilfish (Adamant, Salac Berry): Sludge Bomb / Return / Toxic / Protect |
| Swimmer♂ Darrin (`TRAINER_SWIMMER_MALE_DARRIN`) | 85 | Tentacruel (Timid, Leftovers): Surf / Sludge Bomb / Ice Beam / Protect<br>Milotic (Bold, Leftovers): Surf / Ice Beam / Recover / Protect<br>Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Return / Protect<br>Sharpedo (Modest, Salac Berry): Surf / Crunch / Ice Beam / Protect |
| Swimmer♀ Tiffany (`TRAINER_SWIMMER_FEMALE_TIFFANY`) | 85 | Vaporeon (Bold, Leftovers): Surf / Ice Beam / Helping Hand / Protect<br>Dewgong (Modest, Sitrus Berry): Fake Out / Surf / Ice Beam / Protect<br>Alakazam (Timid, Salac Berry): Psychic / Thunder Wave / Ice Punch / Protect<br>Lanturn (Modest, Leftovers): Surf / Thunderbolt / Thunder Wave / Protect |
| Swimmer♀ Nora (`TRAINER_SWIMMER_FEMALE_NORA`) | 85 | Wailord (Modest, Sitrus Berry): Water Spout / Ice Beam / Rain Dance / Protect<br>Gorebyss (Modest, Lum Berry): Surf / Ice Beam / Psychic / Protect<br>Politoed (Modest, Leftovers): Surf / Ice Beam / Hypnosis / Protect<br>Slowking (Calm, Leftovers): Surf / Psychic / Thunder Wave / Protect |
| Swimmer♀ Melissa (`TRAINER_SWIMMER_FEMALE_MELISSA`) | 85 | Feraligatr (Adamant, Lum Berry): Return / Rock Slide / Ice Punch / Protect<br>Crawdaunt (Naive, Leftovers): Surf / Crunch / Return / Protect<br>Ampharos (Modest, Sitrus Berry): Thunderbolt / Thunder Wave / Fire Punch / Protect<br>Mantine (Modest, Leftovers): Surf / Ice Beam / Toxic / Protect |
| Swimmer♀ Shirley (`TRAINER_SWIMMER_FEMALE_SHIRLEY`) | 85 | Lapras (Modest, Sitrus Berry): Surf / Ice Beam / Thunderbolt / Protect<br>Cloyster (Modest, Salac Berry): Surf / Ice Beam / Toxic / Protect<br>Whiscash (Modest, Leftovers): Surf / Ice Beam / Toxic / Protect<br>Raichu (Timid, Light Ball): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect |
| Bird Keeper Roger (`TRAINER_BIRD_KEEPER_ROGER`) | 85 | Pidgeot (Jolly, Lum Berry): Aerial Ace / Return / Quick Attack / Protect<br>Salamence (Hasty, Salac Berry): Dragon Claw / Aerial Ace / Earthquake / Protect<br>Skarmory (Impish, Leftovers): Drill Peck / Steel Wing / Toxic / Protect<br>Crobat (Jolly, Sitrus Berry): Aerial Ace / Sludge Bomb / Taunt / Protect |
| Picnicker Missy (`TRAINER_PICNICKER_MISSY`) | 85 | Ninetales (Timid, Leftovers): Flamethrower / Will-O-Wisp / Hidden Power (Grass) / Protect<br>Bellossom (Modest, Lum Berry): Sunny Day / Solar Beam / Sleep Powder / Protect<br>Snorlax (Adamant, Leftovers): Return / Brick Break / Shadow Ball / Protect<br>Delcatty (Jolly, Salac Berry): Return / Shadow Ball / Helping Hand / Protect |
| Picnicker Irene (`TRAINER_PICNICKER_IRENE`) | 85 | Gardevoir (Timid, Lum Berry): Psychic / Thunderbolt / Will-O-Wisp / Protect<br>Arcanine (Hasty, Leftovers): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Exeggutor (Modest, Sitrus Berry): Psychic / Giga Drain / Sleep Powder / Protect<br>Miltank (Adamant, Leftovers): Return / Milk Drink / Brick Break / Protect |

## Pokémon Tower

### Rival Terry (`TRAINER_RIVAL_POKEMON_TOWER_SQUIRTLE` / `_BULBASAUR` / `_CHARMANDER`) - all level 70

Double battle at AI level 9 (the last party slot, Dragonite, is the ace), 31 IVs, max friendship. All three starter variants share the same team; the battle is scripted with `trainerbattle_no_intro`, which follows the trainer flag.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Rival Terry | 70 | Alakazam (Timid, Lum Berry): Psychic / Shadow Ball / Hidden Power (Fighting) / Protect<br>Venusaur (Modest, Sitrus Berry): Giga Drain / Sludge Bomb / Sleep Powder / Protect<br>Charizard (Timid, Charcoal): Flamethrower / Hidden Power (Grass) / Dragon Claw / Protect<br>Blastoise (Modest, Leftovers): Hydro Pump / Ice Beam / Toxic / Protect<br>Snorlax (Adamant, Leftovers): Return / Brick Break / Yawn / Protect<br>Dragonite (Timid, Dragon Fang): Dragon Claw / Ice Beam / Flamethrower / Protect |

### Channelers and Rocket Grunts

Double battles at AI level 7, with 31 IVs (Hidden Power IVs where a type is set), max happiness and purposeful EV spreads. Listed floor by floor in the order the player walks into them, starting at level 69 and gaining one level every three trainers. All moves are set explicitly and listed below; Hidden Power type in parentheses.

| Trainer | Floor | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|-------|------|
| Patricia (`TRAINER_CHANNELER_PATRICIA`) | 3F | 69 | Mr. Mime (Modest, Leftovers): Fake Out / Follow Me / Psychic / Thunderbolt<br>Gengar (Timid, Magnet): Thunderbolt / Ice Punch / Hypnosis / Protect<br>Dusclops (Bold, Leftovers): Will-O-Wisp / Night Shade / Pain Split / Protect<br>Houndoom (Timid, Flash Fire, Charcoal): Flamethrower / Crunch / Taunt / Protect |
| Carly (`TRAINER_CHANNELER_CARLY`) | 3F | 69 | Sableye (Careful, Leftovers): Fake Out / Night Shade / Helping Hand / Recover<br>Alakazam (Timid, Inner Focus, Twisted Spoon): Psychic / Fire Punch / Ice Punch / Protect<br>Misdreavus (Modest, Leftovers): Calm Mind / Thunderbolt / Pain Split / Protect<br>Marowak (Adamant, Thick Club): Earthquake / Rock Slide / Double-Edge / Protect |
| Hope (`TRAINER_CHANNELER_HOPE`) | 3F | 69 | Jynx (Timid, Never-Melt Ice): Fake Out / Lovely Kiss / Ice Beam / Psychic<br>Banette (Adamant, Spell Tag): Shadow Ball / Return / Will-O-Wisp / Protect<br>Xatu (Timid, Early Bird, Leftovers): Psychic / Giga Drain / Confuse Ray / Protect<br>Absol (Jolly, Lum Berry): Swords Dance / Shadow Ball / Return / Protect |
| Laurel (`TRAINER_CHANNELER_LAUREL`) | 4F | 70 | Claydol (Adamant, Leftovers): Earthquake / Rock Slide / Explosion / Protect<br>Misdreavus (Timid, Leftovers): Thunderbolt / Thunder Wave / Pain Split / Protect<br>Slowbro (Modest, Own Tempo, Leftovers): Surf / Ice Beam / Yawn / Protect<br>Umbreon (Calm, Leftovers): Toxic / Helping Hand / Moonlight / Protect |
| Jody (`TRAINER_CHANNELER_JODY`) | 4F | 70 | Medicham (Jolly, Black Belt): Fake Out / Hi Jump Kick / Rock Slide / Shadow Ball<br>Shedinja (Adamant, Lum Berry): Shadow Ball / Silver Wind / Aerial Ace / Protect<br>Exeggutor (Modest, Leftovers): Psychic / Giga Drain / Sleep Powder / Protect<br>Mightyena (Adamant, Leftovers): Return / Shadow Ball / Yawn / Protect |
| Paula (`TRAINER_CHANNELER_PAULA`) | 4F | 70 | Gardevoir (Modest, Trace, Lum Berry): Psychic / Thunderbolt / Will-O-Wisp / Protect<br>Dusclops (Calm, Leftovers): Icy Wind / Night Shade / Pain Split / Protect<br>Starmie (Timid, Natural Cure, Leftovers): Surf / Thunderbolt / Ice Beam / Recover<br>Marowak (Adamant, Lightning Rod, Thick Club): Bonemerang / Rock Slide / Swords Dance / Protect |
| Ruth (`TRAINER_CHANNELER_RUTH`) | 5F | 71 | Sableye (Adamant, Leftovers): Fake Out / Shadow Ball / Helping Hand / Protect<br>Gengar (Timid, Lum Berry): Thunderbolt / Ice Punch / Giga Drain / Explosion<br>Slowking (Modest, Own Tempo, Leftovers): Surf / Psychic / Flamethrower / Protect<br>Umbreon (Careful, Leftovers): Helping Hand / Confuse Ray / Moonlight / Protect |
| Tammy (`TRAINER_CHANNELER_TAMMY`) | 5F | 71 | Shiftry (Naive, Early Bird, Lum Berry): Fake Out / Shadow Ball / Brick Break / Explosion<br>Espeon (Timid, Leftovers): Psychic / Hidden Power (Fire) / Calm Mind / Protect<br>Banette (Adamant, Leftovers): Shadow Ball / Return / Helping Hand / Destiny Bond<br>Misdreavus (Timid, Sitrus Berry): Thunderbolt / Psychic / Confuse Ray / Protect |
| Karina (`TRAINER_CHANNELER_KARINA`) | 5F | 71 | Marowak (Adamant, Lightning Rod, Thick Club): Earthquake / Rock Slide / Swords Dance / Protect<br>Crobat (Jolly, Sharp Beak): Sludge Bomb / Aerial Ace / Shadow Ball / Protect<br>Hypno (Modest, Leftovers): Hypnosis / Psychic / Ice Punch / Protect<br>Banette (Adamant, Lum Berry): Shadow Ball / Return / Thunder Wave / Protect |
| Janae (`TRAINER_CHANNELER_JANAE`) | 5F | 72 | Ninetales (Timid, Charcoal): Sunny Day / Heat Wave / Hypnosis / Protect<br>Exeggutor (Modest, Miracle Seed): Solar Beam / Psychic / Sleep Powder / Protect<br>Dusclops (Impish, Leftovers): Will-O-Wisp / Night Shade / Sunny Day / Protect<br>Houndoom (Modest, Flash Fire, Lum Berry): Flamethrower / Crunch / Solar Beam / Protect |
| Angelica (`TRAINER_CHANNELER_ANGELICA`) | 6F | 72 | Solrock (Adamant, Hard Stone): Rock Slide / Earthquake / Explosion / Protect<br>Lunatone (Modest, Leftovers): Psychic / Ice Beam / Hypnosis / Protect<br>Shedinja (Adamant, Lum Berry): Shadow Ball / Silver Wind / Toxic / Protect<br>Misdreavus (Timid, Leftovers): Thunderbolt / Psychic / Thunder Wave / Protect |
| Jennifer (`TRAINER_CHANNELER_JENNIFER`) | 6F | 72 | Gengar (Timid, Leftovers): Thunderbolt / Psychic / Will-O-Wisp / Protect<br>Metagross (Adamant, Metal Coat): Meteor Mash / Earthquake / Explosion / Protect<br>Jynx (Timid, Lum Berry): Ice Beam / Psychic / Lovely Kiss / Protect<br>Ninetales (Timid, Leftovers): Flamethrower / Will-O-Wisp / Confuse Ray / Protect |
| Emilia (`TRAINER_CHANNELER_EMILIA`) | 6F | 73 | Medicham (Jolly, Lum Berry): Fake Out / Hi Jump Kick / Shadow Ball / Detect<br>Alakazam (Timid, Inner Focus, Leftovers): Calm Mind / Psychic / Thunder Punch / Protect<br>Gengar (Timid, Salac Berry): Hypnosis / Thunderbolt / Ice Punch / Destiny Bond<br>Dusclops (Relaxed, Leftovers): Will-O-Wisp / Icy Wind / Night Shade / Pain Split |
| Grunt 1 (`TRAINER_TEAM_ROCKET_GRUNT_19`) | 7F | 73 | Tauros (Jolly, Choice Band): Return / Earthquake / Rock Tomb / Iron Tail<br>Crobat (Jolly, Lum Berry): Sludge Bomb / Aerial Ace / Taunt / Protect<br>Muk (Adamant, Sticky Hold, Leftovers): Sludge Bomb / Shadow Punch / Brick Break / Protect<br>Absol (Adamant, Scope Lens): Shadow Ball / Return / Rock Slide / Protect |
| Grunt 2 (`TRAINER_TEAM_ROCKET_GRUNT_20`) | 7F | 73 | Weezing (Impish, Leftovers): Sludge Bomb / Will-O-Wisp / Pain Split / Protect<br>Nidoqueen (Naughty, Leftovers): Earthquake / Sludge Bomb / Ice Beam / Protect<br>Ursaring (Adamant, Lum Berry): Return / Brick Break / Rock Slide / Protect<br>Seviper (Naughty, Poison Barb): Sludge Bomb / Earthquake / Crunch / Flamethrower |
| Grunt 3 (`TRAINER_TEAM_ROCKET_GRUNT_21`) | 7F | 74 | Granbull (Adamant, Leftovers): Return / Rock Slide / Thunder Wave / Protect<br>Houndoom (Timid, Flash Fire, Black Glasses): Flamethrower / Crunch / Will-O-Wisp / Protect<br>Zangoose (Jolly, Silk Scarf): Swords Dance / Return / Shadow Ball / Brick Break<br>Victreebel (Naughty, Leftovers): Sleep Powder / Sludge Bomb / Giga Drain / Protect |

## Route 21

All nine trainers are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Fisherman Ronald (`TRAINER_FISHERMAN_RONALD`) | 85 | Gyarados (Jolly, Lum Berry): Return / Thunder Wave / Dragon Dance / Protect<br>Whiscash (Modest, Leftovers): Surf / Earthquake / Ice Beam / Protect<br>Poliwrath (Adamant, Lum Berry): Brick Break / Surf / Ice Punch / Protect<br>Cloyster (Modest, Salac Berry): Surf / Ice Beam / Toxic / Protect |
| Fisherman Claude (`TRAINER_FISHERMAN_CLAUDE`) | 85 | Kingler (Adamant, Leftovers): Return / Surf / Swords Dance / Protect<br>Octillery (Modest, Sitrus Berry): Surf / Ice Beam / Flamethrower / Protect<br>Walrein (Modest, Leftovers): Surf / Blizzard / Toxic / Protect<br>Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Return / Protect |
| Fisherman Wade (`TRAINER_FISHERMAN_WADE`) | 85 | Swampert (Modest, Leftovers): Surf / Ice Beam / Rock Slide / Protect<br>Tentacruel (Timid, Leftovers): Surf / Sludge Bomb / Ice Beam / Protect<br>Vaporeon (Bold, Leftovers): Surf / Ice Beam / Helping Hand / Protect<br>Slowbro (Bold, Sitrus Berry): Surf / Psychic / Thunder Wave / Protect |
| Fisherman Nolan (`TRAINER_FISHERMAN_NOLAN`) | 85 | Seaking (Adamant, Lum Berry): Return / Megahorn / Surf / Protect<br>Politoed (Modest, Leftovers): Surf / Ice Beam / Hypnosis / Protect<br>Blastoise (Modest, Sitrus Berry): Surf / Ice Beam / Toxic / Protect<br>Sharpedo (Modest, Salac Berry): Surf / Crunch / Ice Beam / Protect |
| Swimmer♂ Spencer (`TRAINER_SWIMMER_MALE_SPENCER`) | 85 | Ludicolo (Modest, Lum Berry): Fake Out / Surf / Ice Beam / Protect<br>Kingdra (Modest, Leftovers): Rain Dance / Surf / Ice Beam / Protect<br>Omastar (Modest, Leftovers): Surf / Ice Beam / Toxic / Protect<br>Kabutops (Adamant, Salac Berry): Rock Slide / Return / Swords Dance / Protect |
| Swimmer♂ Jack (`TRAINER_SWIMMER_MALE_JACK`) | 85 | Starmie (Timid, Leftovers): Surf / Ice Beam / Thunderbolt / Recover<br>Lanturn (Modest, Leftovers): Surf / Thunderbolt / Thunder Wave / Protect<br>Gorebyss (Modest, Lum Berry): Surf / Ice Beam / Psychic / Protect<br>Jolteon (Timid, Sitrus Berry): Thunderbolt / Hidden Power (Ice) / Thunder Wave / Protect |
| Swimmer♂ Jerome (`TRAINER_SWIMMER_MALE_JEROME`) | 85 | Wailord (Modest, Sitrus Berry): Water Spout / Ice Beam / Rain Dance / Protect<br>Milotic (Bold, Leftovers): Surf / Ice Beam / Recover / Protect<br>Slowking (Calm, Leftovers): Surf / Psychic / Thunder Wave / Protect<br>Azumarill (Adamant, Sitrus Berry): Return / Surf / Brick Break / Protect |
| Swimmer♂ Roland (`TRAINER_SWIMMER_MALE_ROLAND`) | 85 | Feraligatr (Adamant, Lum Berry): Return / Rock Slide / Ice Punch / Protect<br>Crawdaunt (Naive, Leftovers): Surf / Crunch / Return / Protect<br>Relicanth (Adamant, Leftovers): Double Edge / Earthquake / Rock Slide / Protect<br>Aerodactyl (Jolly, Salac Berry): Rock Slide / Aerial Ace / Taunt / Protect |
| Sis and Bro Lil & Ian (`TRAINER_SIS_AND_BRO_LIL_IAN`) | 85 | Plusle (Timid, Salac Berry): Thunderbolt / Helping Hand / Encore / Protect<br>Minun (Timid, Leftovers): Thunderbolt / Helping Hand / Thunder Wave / Protect<br>Lapras (Modest, Sitrus Berry): Surf / Ice Beam / Thunderbolt / Protect<br>Mantine (Modest, Leftovers): Surf / Ice Beam / Toxic / Protect |

## Kindle Road

All twelve trainers are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Swimmer♀ Maria (`TRAINER_SWIMMER_FEMALE_MARIA`) | 87 | Milotic (Bold, Leftovers): Surf / Ice Beam / Recover / Protect<br>Gorebyss (Modest, Lum Berry): Surf / Ice Beam / Psychic / Protect<br>Politoed (Modest, Leftovers): Surf / Ice Beam / Hypnosis / Protect<br>Lanturn (Modest, Sitrus Berry): Surf / Thunderbolt / Thunder Wave / Protect |
| Swimmer♀ Abigail (`TRAINER_SWIMMER_FEMALE_ABIGAIL`) | 87 | Wailord (Modest, Sitrus Berry): Water Spout / Ice Beam / Rain Dance / Protect<br>Starmie (Timid, Leftovers): Surf / Ice Beam / Thunderbolt / Recover<br>Slowbro (Bold, Leftovers): Surf / Psychic / Thunder Wave / Protect<br>Ludicolo (Modest, Lum Berry): Fake Out / Surf / Ice Beam / Protect |
| Swimmer♂ Finn (`TRAINER_SWIMMER_MALE_FINN`) | 87 | Kingdra (Modest, Leftovers): Rain Dance / Surf / Ice Beam / Protect<br>Swampert (Modest, Leftovers): Surf / Ice Beam / Rock Slide / Protect<br>Tentacruel (Timid, Leftovers): Surf / Sludge Bomb / Ice Beam / Protect<br>Omastar (Modest, Sitrus Berry): Surf / Ice Beam / Toxic / Protect |
| Swimmer♂ Garrett (`TRAINER_SWIMMER_MALE_GARRETT`) | 87 | Gyarados (Jolly, Lum Berry): Return / Thunder Wave / Dragon Dance / Protect<br>Cloyster (Modest, Salac Berry): Surf / Ice Beam / Toxic / Protect<br>Lapras (Modest, Sitrus Berry): Surf / Ice Beam / Thunderbolt / Protect<br>Sharpedo (Modest, Leftovers): Surf / Crunch / Ice Beam / Protect |
| Fisherman Tommy (`TRAINER_FISHERMAN_TOMMY`) | 87 | Seaking (Adamant, Lum Berry): Return / Megahorn / Surf / Protect<br>Walrein (Modest, Leftovers): Surf / Blizzard / Toxic / Protect<br>Poliwrath (Adamant, Leftovers): Brick Break / Surf / Ice Punch / Protect<br>Kingler (Adamant, Salac Berry): Return / Surf / Swords Dance / Protect |
| Crush Girl Sharon (`TRAINER_CRUSH_GIRL_SHARON`) | 87 | Medicham (Jolly, Salac Berry): High Jump Kick / Brick Break / Thunder Punch / Protect<br>Blaziken (Hasty, Lum Berry): Flamethrower / Brick Break / Rock Slide / Protect<br>Heracross (Adamant, Leftovers): Megahorn / Brick Break / Return / Protect<br>Hariyama (Adamant, Sitrus Berry): Fake Out / Cross Chop / Rock Slide / Protect |
| Crush Girl Tanya (`TRAINER_CRUSH_GIRL_TANYA`) | 87 | Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Return / Protect<br>Primeape (Jolly, Salac Berry): Cross Chop / Return / Rock Slide / Protect<br>Hitmontop (Adamant, Leftovers): Brick Break / Return / Helping Hand / Protect<br>Breloom (Adamant, Sitrus Berry): Spore / Brick Break / Helping Hand / Protect |
| Black Belt Shea (`TRAINER_BLACK_BELT_SHEA`) | 87 | Poliwrath (Adamant, Lum Berry): Brick Break / Surf / Ice Punch / Protect<br>Hitmonlee (Jolly, Salac Berry): High Jump Kick / Rock Slide / Return / Protect<br>Hitmonchan (Adamant, Leftovers): Brick Break / Return / Rock Slide / Protect<br>Tyranitar (Hasty, Leftovers): Rock Slide / Crunch / Fire Blast / Protect |
| Black Belt Hugh (`TRAINER_BLACK_BELT_HUGH`) | 87 | Marowak (Adamant, Thick Club): Earthquake / Rock Slide / Brick Break / Protect<br>Skarmory (Impish, Leftovers): Drill Peck / Steel Wing / Toxic / Protect<br>Tauros (Jolly, Lum Berry): Return / Thunderbolt / Ice Beam / Protect<br>Steelix (Adamant, Leftovers): Iron Tail / Rock Slide / Toxic / Protect |
| Camper Bryce (`TRAINER_CAMPER_BRYCE`) | 87 | Arcanine (Hasty, Lum Berry): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Sceptile (Timid, Salac Berry): Giga Drain / Dragon Claw / Hidden Power (Ice) / Protect<br>Venusaur (Modest, Leftovers): Solar Beam / Sludge Bomb / Sleep Powder / Protect<br>Pinsir (Adamant, Sitrus Berry): Return / Rock Slide / Swords Dance / Protect |
| Picnicker Claire (`TRAINER_PICNICKER_CLAIRE`) | 87 | Clefable (Calm, Leftovers): Follow Me / Thunderbolt / Ice Beam / Protect<br>Raichu (Timid, Light Ball): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Bellossom (Modest, Lum Berry): Sunny Day / Solar Beam / Sleep Powder / Protect<br>Kangaskhan (Adamant, Silk Scarf): Fake Out / Return / Brick Break / Protect |
| Crush Kin Kia & Mik (`TRAINER_CRUSH_KIN_MIK_KIA`) | 87 | Ursaring (Adamant, Sitrus Berry): Return / Brick Break / Swords Dance / Protect<br>Snorlax (Adamant, Leftovers): Return / Brick Break / Shadow Ball / Protect<br>Kangaskhan (Adamant, Silk Scarf): Fake Out / Return / Brick Break / Protect<br>Dodrio (Jolly, Salac Berry): Drill Peck / Return / Quick Attack / Protect |

## Mt. Ember

All five trainers are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Team Rocket Grunt Grunt (`TRAINER_TEAM_ROCKET_GRUNT_43`) | 95 | Houndoom (Timid, Sitrus Berry): Flamethrower / Crunch / Will-O-Wisp / Protect<br>Crobat (Jolly, Salac Berry): Aerial Ace / Sludge Bomb / Taunt / Protect<br>Muk (Adamant, Lum Berry): Sludge Bomb / Brick Break / Return / Protect<br>Gengar (Timid, Leftovers): Shadow Ball / Thunderbolt / Will-O-Wisp / Protect |
| Team Rocket Grunt Grunt (`TRAINER_TEAM_ROCKET_GRUNT_44`) | 95 | Weezing (Bold, Leftovers): Sludge Bomb / Will-O-Wisp / Fire Blast / Protect<br>Arbok (Jolly, Salac Berry): Sludge Bomb / Earthquake / Glare / Protect<br>Mightyena (Jolly, Sitrus Berry): Return / Crunch / Taunt / Protect<br>Sableye (Calm, Leftovers): Fake Out / Shadow Ball / Toxic / Protect |
| Pkmn Ranger Logan (`TRAINER_PKMN_RANGER_LOGAN`) | 89 | Tauros (Jolly, Lum Berry): Return / Thunderbolt / Ice Beam / Protect<br>Sceptile (Timid, Salac Berry): Giga Drain / Dragon Claw / Hidden Power (Ice) / Protect<br>Swampert (Modest, Leftovers): Surf / Ice Beam / Rock Slide / Protect<br>Arcanine (Hasty, Sitrus Berry): Flamethrower / Extreme Speed / Helping Hand / Protect |
| Pkmn Ranger Beth (`TRAINER_PKMN_RANGER_BETH`) | 89 | Meganium (Bold, Leftovers): Giga Drain / Synthesis / Toxic / Protect<br>Typhlosion (Timid, Lum Berry): Flamethrower / Fire Blast / Thunder Punch / Protect<br>Feraligatr (Adamant, Salac Berry): Return / Rock Slide / Ice Punch / Protect<br>Venusaur (Modest, Sitrus Berry): Solar Beam / Sludge Bomb / Sleep Powder / Protect |
| Crush Girl Jocelyn (`TRAINER_CRUSH_GIRL_JOCELYN`) | 89 | Blaziken (Hasty, Lum Berry): Flamethrower / Brick Break / Rock Slide / Protect<br>Hariyama (Adamant, Sitrus Berry): Fake Out / Cross Chop / Rock Slide / Protect<br>Heracross (Adamant, Salac Berry): Megahorn / Brick Break / Return / Protect<br>Machamp (Adamant, Leftovers): Cross Chop / Rock Slide / Return / Protect |

## Icefall Cave

The Team Rocket Grunt is a six-Pokémon double battle at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Team Rocket Grunt Grunt (`TRAINER_TEAM_ROCKET_GRUNT_45`) | 95 | Persian (Jolly, Silk Scarf): Fake Out / Return / Aerial Ace / Protect<br>Nidoking (Modest, Sitrus Berry): Sludge Bomb / Ice Beam / Thunderbolt / Protect<br>Tyranitar (Adamant, Leftovers): Rock Slide / Crunch / Brick Break / Protect<br>Gyarados (Jolly, Lum Berry): Return / Earthquake / Thunder Wave / Protect<br>Electrode (Timid, Salac Berry): Thunderbolt / Explosion / Taunt / Protect<br>Arcanine (Adamant, Leftovers): Extreme Speed / Flamethrower / Crunch / Protect |

## Ruin Valley

Daryl and Hector are level 95 double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same teams. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Daryl (`TRAINER_HIKER_DARYL`) | 95 | Tyranitar (Adamant, Leftovers): Rock Slide / Crunch / Fire Punch / Protect<br>Machamp (Adamant, Leftovers): Cross Chop / Rock Slide / Ice Punch / Protect<br>Aggron (Adamant, Leftovers): Rock Slide / Iron Tail / Ice Punch / Protect<br>Golem (Adamant, Choice Band): Rock Slide / Earthquake / Explosion / Fire Punch |
| Hector (`TRAINER_POKEMANIAC_HECTOR`) | 95 | Kangaskhan (Adamant, Silk Scarf): Fake Out / Return / Earthquake / Protect<br>Aerodactyl (Jolly, Lum Berry): Rock Slide / Aerial Ace / Dragon Claw / Protect<br>Dragonite (Adamant, Leftovers): Dragon Claw / Earthquake / Ice Punch / Protect<br>Lapras (Modest, Leftovers): Surf / Ice Beam / Thunderbolt / Protect |

## Five Island

The Meadow, Memorial Pillar, Water Labyrinth and Resort Gorgeous trainers (the Rocket Warehouse and Lost Cave are not included) are all level 95 double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly and listed below.

### Meadow

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Team Rocket Grunt Grunt (Meadow) (`TRAINER_TEAM_ROCKET_GRUNT_49`) | 95 | Hitmontop (Adamant, Salac Berry): Return / Brick Break / Rock Slide / Protect<br>Nidoqueen (Modest, Sitrus Berry): Sludge Bomb / Ice Beam / Thunderbolt / Protect<br>Magneton (Timid, Magnet): Thunderbolt / Thunder Wave / Toxic / Protect<br>Porygon2 (Bold, Leftovers): Return / Thunderbolt / Ice Beam / Protect |
| Team Rocket Grunt Grunt (Meadow) (`TRAINER_TEAM_ROCKET_GRUNT_50`) | 95 | Kangaskhan (Adamant, Silk Scarf): Fake Out / Return / Brick Break / Protect<br>Weezing (Bold, Leftovers): Sludge Bomb / Explosion / Thunderbolt / Protect<br>Victreebel (Modest, Lum Berry): Sludge Bomb / Giga Drain / Sleep Powder / Protect<br>Snorlax (Adamant, Sitrus Berry): Return / Brick Break / Shadow Ball / Protect |
| Team Rocket Grunt Grunt (Meadow) (`TRAINER_TEAM_ROCKET_GRUNT_51`) | 95 | Vileplume (Modest, Lum Berry): Giga Drain / Sleep Powder / Sludge Bomb / Protect<br>Golem (Adamant, Leftovers): Rock Slide / Earthquake / Explosion / Protect<br>Tentacruel (Timid, Salac Berry): Surf / Sludge Bomb / Ice Beam / Protect<br>Alakazam (Timid, Sitrus Berry): Psychic / Thunder Wave / Shadow Ball / Protect |

### Memorial Pillar

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Bird Keeper Milo (`TRAINER_BIRD_KEEPER_MILO`) | 95 | Pidgeot (Jolly, Sharp Beak): Aerial Ace / Return / Quick Attack / Protect<br>Dodrio (Jolly, Salac Berry): Drill Peck / Return / Quick Attack / Protect<br>Skarmory (Impish, Leftovers): Drill Peck / Toxic / Steel Wing / Protect<br>Aerodactyl (Jolly, Lum Berry): Rock Slide / Aerial Ace / Earthquake / Protect |
| Bird Keeper Chaz (`TRAINER_BIRD_KEEPER_CHAZ`) | 95 | Fearow (Jolly, Sharp Beak): Drill Peck / Return / Quick Attack / Protect<br>Swellow (Jolly, Salac Berry): Aerial Ace / Return / Quick Attack / Protect<br>Altaria (Adamant, Leftovers): Dragon Claw / Aerial Ace / Earthquake / Protect<br>Salamence (Adamant, Lum Berry): Dragon Claw / Aerial Ace / Rock Slide / Protect |
| Bird Keeper Harold (`TRAINER_BIRD_KEEPER_HAROLD`) | 95 | Noctowl (Calm, Leftovers): Return / Shadow Ball / Hypnosis / Protect<br>Xatu (Timid, Sitrus Berry): Psychic / Aerial Ace / Thunder Wave / Protect<br>Flygon (Jolly, Lum Berry): Earthquake / Dragon Claw / Rock Slide / Protect<br>Gyarados (Jolly, Salac Berry): Return / Earthquake / Thunder Wave / Protect |

### Water Labyrinth

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Pkmn Breeder Alize (`TRAINER_PKMN_BREEDER_ALIZE`) | 95 | Raichu (Timid, Light Ball): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Clefable (Bold, Leftovers): Thunder Wave / Ice Beam / Psychic / Protect<br>Azumarill (Adamant, Sitrus Berry): Return / Surf / Ice Punch / Protect<br>Blissey (Bold, Lum Berry): Soft Boiled / Thunder Wave / Ice Beam / Protect |

### Resort Gorgeous

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Painter Daisy (`TRAINER_PAINTER_DAISY`) | 95 | Smeargle (Jolly, Salac Berry): Fake Out / Spore / Follow Me / Protect<br>Bellossom (Modest, Lum Berry): Giga Drain / Sleep Powder / Sunny Day / Protect<br>Gardevoir (Timid, Leftovers): Psychic / Thunderbolt / Will O Wisp / Protect<br>Wigglytuff (Modest, Sitrus Berry): Flamethrower / Ice Beam / Thunderbolt / Protect |
| Painter Celina (`TRAINER_PAINTER_CELINA`) | 95 | Smeargle (Jolly, Salac Berry): Follow Me / Spore / Helping Hand / Protect<br>Milotic (Bold, Leftovers): Surf / Ice Beam / Toxic / Protect<br>Ninetales (Timid, Lum Berry): Flamethrower / Will O Wisp / Toxic / Protect<br>Delcatty (Jolly, Sitrus Berry): Return / Thunder Wave / Ice Beam / Protect |
| Painter Rayna (`TRAINER_PAINTER_RAYNA`) | 95 | Smeargle (Jolly, Salac Berry): Fake Out / Spore / Helping Hand / Protect<br>Espeon (Timid, Leftovers): Psychic / Shadow Ball / Toxic / Protect<br>Meganium (Bold, Lum Berry): Giga Drain / Synthesis / Toxic / Protect<br>Snorlax (Adamant, Sitrus Berry): Return / Brick Break / Shadow Ball / Protect |
| Lady Jacki (`TRAINER_LADY_JACKI`) | 95 | Jumpluff (Timid, Salac Berry): Sleep Powder / Stun Spore / Giga Drain / Protect<br>Ninetales (Timid, Lum Berry): Flamethrower / Will O Wisp / Hidden Power (Grass) / Protect<br>Miltank (Adamant, Leftovers): Return / Brick Break / Heal Bell / Protect<br>Wigglytuff (Modest, Sitrus Berry): Flamethrower / Ice Beam / Thunderbolt / Protect |
| Lady Gillian (`TRAINER_LADY_GILLIAN`) | 95 | Ampharos (Modest, Sitrus Berry): Thunderbolt / Thunder Wave / Fire Punch / Protect<br>Delcatty (Jolly, Silk Scarf): Return / Thunder Wave / Shadow Ball / Protect<br>Milotic (Bold, Leftovers): Surf / Ice Beam / Toxic / Protect<br>Gardevoir (Timid, Lum Berry): Psychic / Thunderbolt / Will O Wisp / Protect |
| Youngster Destin (`TRAINER_YOUNGSTER_DESTIN`) | 95 | Raticate (Jolly, Silk Scarf): Return / Quick Attack / Shadow Ball / Protect<br>Pidgeot (Jolly, Sharp Beak): Aerial Ace / Return / Quick Attack / Protect<br>Raichu (Timid, Lum Berry): Thunderbolt / Thunder Wave / Hidden Power (Water) / Protect<br>Venusaur (Modest, Leftovers): Giga Drain / Sleep Powder / Sludge Bomb / Protect |
| Swimmer Toby (`TRAINER_SWIMMER_MALE_TOBY`) | 95 | Tentacruel (Timid, Salac Berry): Surf / Sludge Bomb / Ice Beam / Protect<br>Starmie (Timid, Mystic Water): Surf / Ice Beam / Thunderbolt / Protect<br>Sharpedo (Naughty, Sitrus Berry): Crunch / Surf / Ice Beam / Protect<br>Poliwrath (Adamant, Leftovers): Brick Break / Surf / Ice Punch / Protect |

## Six and Seven Island training trainers

These trainers are all double battles at AI level 3 with six copies of one species, each knowing only Hidden Power. IVs are random each battle (`.iv = TRAINER_IV_RANDOM`), so Hidden Power's type and power change every time; EVs are 0, natures come from the name hash, and no items are held. Every trainer can be rematched with the VS Seeker and uses the same team. Samir, Denise, Mymo and Nicole are Cooltrainers (their constants keep the old Swimmer names). Eve/Jon and Lex/Nya are separate trainers.

### Sevault Canyon Entrance

| Trainer | Level | Team |
|---------|-------|------|
| Juggler Mason (`TRAINER_JUGGLER_MASON`) | 100 | Ho-Oh ×6: Hidden Power (random) |
| Pkmn Ranger Nicolas (`TRAINER_PKMN_RANGER_NICOLAS`) | 100 | Ho-Oh ×6: Hidden Power (random) |
| Pkmn Ranger Madeline (`TRAINER_PKMN_RANGER_MADELINE`) | 100 | Ho-Oh ×6: Hidden Power (random) |
| Beauty Eve (`TRAINER_BEAUTY_EVE`) | 100 | Rayquaza ×6: Hidden Power (random) |
| Gentleman Jon (`TRAINER_GENTLEMAN_JON`) | 100 | Rayquaza ×6: Hidden Power (random) |
| Aroma Lady Miah (`TRAINER_AROMA_LADY_MIAH`) | 100 | Rayquaza ×6: Hidden Power (random) |

### Sevault Canyon

| Trainer | Level | Team |
|---------|-------|------|
| Tamer Evan (`TRAINER_TAMER_EVAN`) | 100 | Tyranitar ×6: Hidden Power (random) |
| Cooltrainer Lex (`TRAINER_COOLTRAINER_LEX`) | 100 | Tyranitar ×6: Hidden Power (random) |
| Cooltrainer Nya (`TRAINER_COOLTRAINER_NYA`) | 100 | Tyranitar ×6: Hidden Power (random) |
| Pkmn Ranger Jackson (`TRAINER_PKMN_RANGER_JACKSON`) | 100 | Gyarados ×6: Hidden Power (random) |
| Pkmn Ranger Katelyn (`TRAINER_PKMN_RANGER_KATELYN`) | 100 | Gyarados ×6: Hidden Power (random) |
| Crush Girl Cyndy (`TRAINER_CRUSH_GIRL_CYNDY`) | 100 | Gyarados ×6: Hidden Power (random) |
| Ruin Maniac Benjamin (`TRAINER_RUIN_MANIAC_BENJAMIN`) | 100 | Swampert ×6: Hidden Power (random) |
| Cooltrainer Michelle (`TRAINER_COOLTRAINER_MICHELLE`) | 100 | Swampert ×6: Hidden Power (random) |
| Cooltrainer Leroy (`TRAINER_COOLTRAINER_LEROY`) | 100 | Swampert ×6: Hidden Power (random) |
| Gentleman Clifford (`TRAINER_GENTLEMAN_CLIFFORD`) | 100 | Exeggutor ×6: Hidden Power (random) |
| Ruin Maniac Brandon (`TRAINER_RUIN_MANIAC_BRANDON`) | 100 | Exeggutor ×6: Hidden Power (random) |
| Painter Edna (`TRAINER_PAINTER_EDNA`) | 100 | Exeggutor ×6: Hidden Power (random) |

### Water Path

| Trainer | Level | Team |
|---------|-------|------|
| Twins Miu & Mia (`TRAINER_TWINS_MIU_MIA`) | 100 | Aggron ×6: Hidden Power (random) |
| Aroma Lady Rose (`TRAINER_AROMA_LADY_ROSE`) | 100 | Aggron ×6: Hidden Power (random) |
| Cooltrainer Samir (`TRAINER_SWIMMER_MALE_SAMIR`) | 100 | Aggron ×6: Hidden Power (random) |
| Juggler Edward (`TRAINER_JUGGLER_EDWARD`) | 100 | Rhydon ×6: Hidden Power (random) |
| Cooltrainer Denise (`TRAINER_SWIMMER_FEMALE_DENISE`) | 100 | Rhydon ×6: Hidden Power (random) |
| Hiker Earl (`TRAINER_HIKER_EARL`) | 100 | Rhydon ×6: Hidden Power (random) |

### Ruin Valley

| Trainer | Level | Team |
|---------|-------|------|
| Ruin Maniac Larry (`TRAINER_RUIN_MANIAC_LARRY`) | 100 | Heracross ×6: Hidden Power (random) |
| Ruin Maniac Stanly (`TRAINER_RUIN_MANIAC_STANLY`) | 100 | Heracross ×6: Hidden Power (random) |
| Ruin Maniac Foster (`TRAINER_RUIN_MANIAC_FOSTER`) | 100 | Heracross ×6: Hidden Power (random) |

### Outcast Island

| Trainer | Level | Team |
|---------|-------|------|
| Team Rocket Grunt (`TRAINER_TEAM_ROCKET_GRUNT_46`) | 100 | Scizor ×6: Hidden Power (random) |
| Fisherman Tylor (`TRAINER_FISHERMAN_TYLOR`) | 100 | Scizor ×6: Hidden Power (random) |
| Sis and Bro Ava & Geb (`TRAINER_SIS_AND_BRO_AVA_GEB`) | 100 | Scizor ×6: Hidden Power (random) |

### Green Path

| Trainer | Level | Team |
|---------|-------|------|
| Cooltrainer Mymo (`TRAINER_SWIMMER_MALE_MYMO`) | 100 | Mewtwo ×6: Hidden Power (random) |
| Cooltrainer Nicole (`TRAINER_SWIMMER_FEMALE_NICOLE`) | 100 | Mewtwo ×6: Hidden Power (random) |
| Psychic Jaclyn (`TRAINER_PSYCHIC_JACLYN`) | 100 | Mewtwo ×6: Hidden Power (random) |

### Pattern Bush

| Trainer | Level | Team |
|---------|-------|------|
| Bug Catcher Jonah (`TRAINER_BUG_CATCHER_JONAH`) | 100 | Blaziken ×6: Hidden Power (random) |
| Pkmn Breeder Allison (`TRAINER_PKMN_BREEDER_ALLISON`) | 100 | Blaziken ×6: Hidden Power (random) |
| Camper Riley (`TRAINER_CAMPER_RILEY`) | 100 | Blaziken ×6: Hidden Power (random) |
| Bug Catcher Vance (`TRAINER_BUG_CATCHER_VANCE`) | 100 | Blissey ×6: Hidden Power (random) |
| Ruin Maniac Layton (`TRAINER_RUIN_MANIAC_LAYTON`) | 100 | Blissey ×6: Hidden Power (random) |
| Picnicker Marcy (`TRAINER_PICNICKER_MARCY`) | 100 | Blissey ×6: Hidden Power (random) |
| Youngster Cordell (`TRAINER_YOUNGSTER_CORDELL`) | 85 | Blissey ×6: Hidden Power (random) |
| Lass Dalia (`TRAINER_LASS_DALIA`) | 85 | Blissey ×6: Hidden Power (random) |
| Bug Catcher Garret (`TRAINER_BUG_CATCHER_GARRET`) | 85 | Blissey ×6: Hidden Power (random) |
| Youngster Nash (`TRAINER_YOUNGSTER_NASH`) | 70 | Blissey ×6: Hidden Power (random) |
| Pkmn Breeder Bethany (`TRAINER_PKMN_BREEDER_BETHANY`) | 70 | Blissey ×6: Hidden Power (random) |
| Lass Joana (`TRAINER_LASS_JOANA`) | 70 | Blissey ×6: Hidden Power (random) |

## Lost Cave

All three trainers are level 98 double battles at AI level 10 (the last party slot is the ace), with six Pokémon each, 31 IVs, max happiness, and purposeful EV spreads. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Ruin Maniac Lawson (`TRAINER_RUIN_MANIAC_LAWSON`) | 98 | Flygon (Jolly, Lum Berry): Dragon Claw / Rock Slide / Fire Punch / Protect<br>Marowak (Adamant, Thick Club): Earthquake / Rock Slide / Brick Break / Protect<br>Steelix (Impish, Leftovers): Iron Tail / Earthquake / Rock Slide / Protect<br>Claydol (Modest, Sitrus Berry): Psychic / Earthquake / Ice Beam / Protect<br>Rhydon (Adamant, Salac Berry): Earthquake / Rock Slide / Megahorn / Protect<br>Tyranitar (Adamant, Leftovers): Rock Slide / Crunch / Earthquake / Protect |
| Psychic Laura (`TRAINER_PSYCHIC_LAURA`) | 98 | Xatu (Timid, Salac Berry): Psychic / Aerial Ace / Thunder Wave / Protect<br>Alakazam (Timid, Twisted Spoon): Psychic / Shadow Ball / Thunder Wave / Protect<br>Gardevoir (Timid, Lum Berry): Psychic / Thunderbolt / Will O Wisp / Protect<br>Espeon (Timid, Leftovers): Psychic / Shadow Ball / Toxic / Protect<br>Slowking (Bold, Sitrus Berry): Surf / Psychic / Ice Beam / Protect<br>Metagross (Adamant, Leftovers): Meteor Mash / Earthquake / Psychic / Protect |
| Lady Selphy (`TRAINER_LADY_SELPHY`) | 98 | Persian (Jolly, Silk Scarf): Fake Out / Return / Aerial Ace / Protect<br>Ninetales (Timid, Lum Berry): Flamethrower / Will O Wisp / Toxic / Protect<br>Delcatty (Jolly, Sitrus Berry): Return / Thunder Wave / Ice Beam / Protect<br>Wigglytuff (Modest, Leftovers): Flamethrower / Ice Beam / Thunderbolt / Protect<br>Blissey (Bold, Salac Berry): Soft Boiled / Thunder Wave / Ice Beam / Protect<br>Milotic (Bold, Leftovers): Surf / Ice Beam / Toxic / Protect |

## Rocket Warehouse

All six trainers are double battles with 31 IVs, max happiness, and purposeful EV spreads; the last party slot is the ace. The three Grunts are level 95 with four Pokémon at AI level 8, the two Admins level 100 with six at AI level 10, and Gideon level 98 with six at AI level 9. All moves are set explicitly and listed below.

| Trainer | Level | AI | Team (nature, item: moves) |
|---------|-------|----|------|
| Team Rocket Grunt Grunt (Grunt1) (`TRAINER_TEAM_ROCKET_GRUNT_42`) | 95 | 8 | Houndoom (Timid, Sitrus Berry): Flamethrower / Crunch / Will O Wisp / Protect<br>Crobat (Jolly, Salac Berry): Aerial Ace / Sludge Bomb / Taunt / Protect<br>Persian (Jolly, Silk Scarf): Fake Out / Return / Aerial Ace / Protect<br>Gengar (Timid, Leftovers): Shadow Ball / Thunderbolt / Will O Wisp / Protect |
| Team Rocket Grunt Grunt (Grunt2) (`TRAINER_TEAM_ROCKET_GRUNT_47`) | 95 | 8 | Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Return / Protect<br>Hariyama (Adamant, Sitrus Berry): Fake Out / Cross Chop / Rock Slide / Protect<br>Arbok (Jolly, Salac Berry): Sludge Bomb / Earthquake / Glare / Protect<br>Nidoking (Hasty, Leftovers): Sludge Bomb / Ice Beam / Thunderbolt / Protect |
| Team Rocket Grunt Grunt (Grunt3) (`TRAINER_TEAM_ROCKET_GRUNT_48`) | 95 | 8 | Hypno (Calm, Leftovers): Psychic / Shadow Ball / Hypnosis / Protect<br>Exeggutor (Modest, Sitrus Berry): Psychic / Giga Drain / Sleep Powder / Protect<br>Crobat (Jolly, Salac Berry): Aerial Ace / Sludge Bomb / Taunt / Protect<br>Alakazam (Timid, Twisted Spoon): Psychic / Shadow Ball / Thunder Wave / Protect |
| Team Rocket Admin 1 (`TRAINER_TEAM_ROCKET_ADMIN`) | 100 | 10 | Arbok (Jolly, Shed Skin, Salac Berry): Sludge Bomb / Earthquake / Glare / Protect<br>Vileplume (Modest, Lum Berry): Giga Drain / Sleep Powder / Sludge Bomb / Protect<br>Muk (Adamant, Sticky Hold, Sitrus Berry): Sludge Bomb / Brick Break / Return / Protect<br>Nidoqueen (Modest, Leftovers): Sludge Bomb / Ice Beam / Thunderbolt / Protect<br>Crobat (Jolly, Sharp Beak): Aerial Ace / Sludge Bomb / Taunt / Protect<br>Gengar (Timid, Leftovers): Shadow Ball / Thunderbolt / Will O Wisp / Protect |
| Team Rocket Admin 2 (`TRAINER_TEAM_ROCKET_ADMIN_2`) | 100 | 10 | Mightyena (Jolly, Sitrus Berry): Return / Crunch / Taunt / Protect<br>Weezing (Bold, Leftovers): Sludge Bomb / Will O Wisp / Fire Blast / Protect<br>Houndoom (Timid, Lum Berry): Flamethrower / Crunch / Sludge Bomb / Protect<br>Sableye (Calm, Leftovers): Fake Out / Shadow Ball / Toxic / Protect<br>Skarmory (Impish, Salac Berry): Drill Peck / Toxic / Steel Wing / Protect<br>Tyranitar (Adamant, Leftovers): Rock Slide / Crunch / Earthquake / Protect |
| Scientist Gideon (`TRAINER_SCIENTIST_GIDEON`) | 98 | 9 | Electrode (Timid, Salac Berry): Thunderbolt / Explosion / Taunt / Protect<br>Magneton (Timid, Magnet): Thunderbolt / Thunder Wave / Toxic / Protect<br>Forretress (Impish, Leftovers): Explosion / Earthquake / Rock Slide / Protect<br>Lanturn (Bold, Sitrus Berry): Surf / Thunderbolt / Ice Beam / Protect<br>Porygon2 (Bold, Lum Berry): Return / Thunderbolt / Ice Beam / Protect<br>Metagross (Adamant, Leftovers): Meteor Mash / Earthquake / Psychic / Protect |

## Three Island

All ten trainers (the Bikers and Paxton in town at level 88, the rest on Bond Bridge at level 89) are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. Rematches use the same team. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Biker Goon1 (`TRAINER_BIKER_GOON`) | 88 | Muk (Adamant, Lum Berry): Sludge Bomb / Brick Break / Return / Protect<br>Houndoom (Timid, Sitrus Berry): Flamethrower / Crunch / Will-O-Wisp / Protect<br>Electrode (Timid, Salac Berry): Thunderbolt / Thunder Wave / Taunt / Protect<br>Crobat (Jolly, Leftovers): Aerial Ace / Sludge Bomb / Taunt / Protect |
| Biker Goon2 (`TRAINER_BIKER_GOON_2`) | 88 | Weezing (Bold, Leftovers): Sludge Bomb / Will-O-Wisp / Fire Blast / Protect<br>Arbok (Jolly, Salac Berry): Sludge Bomb / Earthquake / Glare / Protect<br>Magmar (Modest, Leftovers): Follow Me / Flamethrower / Thunder Punch / Protect<br>Mightyena (Jolly, Sitrus Berry): Return / Crunch / Taunt / Protect |
| Biker Goon3 (`TRAINER_BIKER_GOON_3`) | 88 | Tyranitar (Hasty, Leftovers): Rock Slide / Crunch / Fire Blast / Protect<br>Gengar (Timid, Salac Berry): Shadow Ball / Thunderbolt / Will-O-Wisp / Protect<br>Electabuzz (Timid, Lum Berry): Follow Me / Thunderbolt / Ice Punch / Protect<br>Nidoking (Hasty, Sitrus Berry): Sludge Bomb / Ice Beam / Thunderbolt / Protect |
| Cue Ball Paxton (`TRAINER_CUE_BALL_PAXTON`) | 88 | Machamp (Adamant, Lum Berry): Cross Chop / Rock Slide / Return / Protect<br>Hariyama (Adamant, Sitrus Berry): Fake Out / Cross Chop / Rock Slide / Protect<br>Snorlax (Adamant, Leftovers): Return / Brick Break / Shadow Ball / Protect<br>Steelix (Adamant, Leftovers): Iron Tail / Rock Slide / Toxic / Protect |
| Aroma Lady Nikki (`TRAINER_AROMA_LADY_NIKKI`) | 89 | Bellossom (Modest, Lum Berry): Sunny Day / Solar Beam / Sleep Powder / Protect<br>Vileplume (Modest, Leftovers): Giga Drain / Sleep Powder / Sludge Bomb / Protect<br>Exeggutor (Modest, Sitrus Berry): Psychic / Giga Drain / Sleep Powder / Protect<br>Meganium (Bold, Leftovers): Giga Drain / Synthesis / Toxic / Protect |
| Aroma Lady Violet (`TRAINER_AROMA_LADY_VIOLET`) | 89 | Shiftry (Naive, Salac Berry): Fake Out / Solar Beam / Hidden Power (Fire) / Protect<br>Venusaur (Modest, Leftovers): Solar Beam / Sludge Bomb / Sleep Powder / Protect<br>Gardevoir (Timid, Lum Berry): Psychic / Thunderbolt / Will-O-Wisp / Protect<br>Sceptile (Timid, Sitrus Berry): Giga Drain / Dragon Claw / Hidden Power (Ice) / Protect |
| Tuber Amira (`TRAINER_TUBER_AMIRA`) | 89 | Lapras (Modest, Sitrus Berry): Surf / Ice Beam / Thunderbolt / Protect<br>Politoed (Modest, Leftovers): Surf / Ice Beam / Hypnosis / Protect<br>Azumarill (Adamant, Leftovers): Return / Surf / Brick Break / Protect<br>Kingdra (Modest, Lum Berry): Rain Dance / Surf / Ice Beam / Protect |
| Tuber Alexis (`TRAINER_TUBER_ALEXIS`) | 89 | Ludicolo (Modest, Lum Berry): Fake Out / Surf / Ice Beam / Protect<br>Slowbro (Bold, Leftovers): Surf / Psychic / Thunder Wave / Protect<br>Cloyster (Modest, Salac Berry): Surf / Ice Beam / Toxic / Protect<br>Mantine (Modest, Sitrus Berry): Surf / Ice Beam / Toxic / Protect |
| Swimmer♀ Tisha (`TRAINER_SWIMMER_FEMALE_TISHA`) | 89 | Wailord (Modest, Sitrus Berry): Water Spout / Ice Beam / Rain Dance / Protect<br>Gorebyss (Modest, Lum Berry): Surf / Ice Beam / Psychic / Protect<br>Swampert (Modest, Leftovers): Surf / Ice Beam / Rock Slide / Protect<br>Lanturn (Modest, Leftovers): Surf / Thunderbolt / Thunder Wave / Protect |
| Twins Joy & Meg (`TRAINER_TWINS_JOY_MEG`) | 89 | Espeon (Timid, Lum Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect<br>Umbreon (Calm, Leftovers): Toxic / Helping Hand / Moonlight / Protect<br>Jolteon (Timid, Sitrus Berry): Thunderbolt / Hidden Power (Ice) / Thunder Wave / Protect<br>Flareon (Hasty, Salac Berry): Flamethrower / Return / Helping Hand / Protect |

## Pokémon Mansion

All seven trainers are double battles at AI level 7, with 31 IVs, max happiness, and purposeful EV spreads. All moves are set explicitly and listed below.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Scientist Ted (`TRAINER_SCIENTIST_TED`) | 86 | Electrode (Timid, Salac Berry): Thunderbolt / Thunder Wave / Taunt / Protect<br>Metagross (Adamant, Leftovers): Meteor Mash / Rock Slide / Psychic / Protect<br>Porygon2 (Modest, Leftovers): Thunderbolt / Ice Beam / Recover / Protect<br>Weezing (Bold, Leftovers): Sludge Bomb / Will-O-Wisp / Fire Blast / Protect |
| Scientist Braydon (`TRAINER_SCIENTIST_BRAYDON`) | 86 | Alakazam (Timid, Salac Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect<br>Electabuzz (Timid, Lum Berry): Follow Me / Thunderbolt / Ice Punch / Protect<br>Muk (Adamant, Sitrus Berry): Sludge Bomb / Brick Break / Return / Protect<br>Steelix (Adamant, Leftovers): Iron Tail / Rock Slide / Toxic / Protect |
| Scientist Ivan (`TRAINER_SCIENTIST_IVAN`) | 86 | Ampharos (Modest, Sitrus Berry): Thunderbolt / Thunder Wave / Fire Punch / Protect<br>Forretress (Impish, Leftovers): Rock Slide / Toxic / Spikes / Protect<br>Gengar (Timid, Salac Berry): Shadow Ball / Thunderbolt / Will-O-Wisp / Protect<br>Nidoking (Hasty, Lum Berry): Sludge Bomb / Ice Beam / Thunderbolt / Protect |
| Burglar Arnie (`TRAINER_BURGLAR_ARNIE`) | 86 | Houndoom (Timid, Sitrus Berry): Flamethrower / Crunch / Will-O-Wisp / Protect<br>Arcanine (Hasty, Lum Berry): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Crobat (Jolly, Salac Berry): Aerial Ace / Sludge Bomb / Taunt / Protect<br>Magmar (Modest, Leftovers): Follow Me / Flamethrower / Thunder Punch / Protect |
| Burglar Simon (`TRAINER_BURGLAR_SIMON`) | 86 | Tyranitar (Hasty, Leftovers): Rock Slide / Crunch / Fire Blast / Protect<br>Sableye (Calm, Leftovers): Fake Out / Shadow Ball / Toxic / Protect<br>Mightyena (Jolly, Salac Berry): Return / Crunch / Taunt / Protect<br>Charizard (Timid, Lum Berry): Flamethrower / Aerial Ace / Rock Slide / Protect |
| Burglar Lewis (`TRAINER_BURGLAR_LEWIS`) | 86 | Ninetales (Timid, Leftovers): Heat Wave / Will-O-Wisp / Sunny Day / Protect<br>Blaziken (Hasty, Lum Berry): Flamethrower / Brick Break / Rock Slide / Protect<br>Flygon (Jolly, Sitrus Berry): Earthquake / Dragon Claw / Rock Slide / Protect<br>Skarmory (Impish, Leftovers): Drill Peck / Steel Wing / Toxic / Protect |
| Youngster Johnson (`TRAINER_YOUNGSTER_JOHNSON`) | 86 | Raichu (Timid, Light Ball): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Kangaskhan (Adamant, Silk Scarf): Fake Out / Return / Brick Break / Protect<br>Scizor (Adamant, Leftovers): Swords Dance / Silver Wind / Aerial Ace / Protect<br>Snorlax (Adamant, Leftovers): Return / Brick Break / Shadow Ball / Protect |

## Rocket Hideout

The Rocket Grunts are double battles at AI level 7, with 31 IVs, max happiness and purposeful EV spreads, listed in order of appearance (level +1 every three trainers). All moves are set explicitly and listed below. Giovanni is a double battle at AI level 10 using the MixMence Claydol TSS team.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Grunt 1 (`TRAINER_TEAM_ROCKET_GRUNT_9`) | 66 | Persian (Jolly, Silk Scarf): Fake Out / Return / Shadow Ball / Protect<br>Houndoom (Naive, Charcoal): Flamethrower / Crunch / Solar Beam / Protect<br>Arbok (Adamant, Leftovers): Sludge Bomb / Earthquake / Glare / Protect<br>Muk (Impish, Leftovers): Sludge Bomb / Brick Break / Explosion / Protect |
| Grunt 2 (`TRAINER_TEAM_ROCKET_GRUNT_8`) | 66 | Weezing (Impish, Leftovers): Sludge Bomb / Will-O-Wisp / Explosion / Protect<br>Mightyena (Adamant, Silk Scarf): Crunch / Return / Shadow Ball / Protect<br>Vileplume (Modest, Leftovers): Giga Drain / Sleep Powder / Hidden Power (Fire) / Protect<br>Tentacruel (Modest, Lum Berry): Surf / Ice Beam / Toxic / Protect |
| Grunt 3 (`TRAINER_TEAM_ROCKET_GRUNT_10`) | 66 | Gengar (Timid, Salac Berry): Shadow Ball / Thunderbolt / Hypnosis / Protect<br>Hypno (Bold, Leftovers): Psychic / Thunder Wave / Shadow Ball / Protect<br>Snorlax (Adamant, Leftovers): Body Slam / Earthquake / Shadow Ball / Protect<br>Machamp (Adamant, Scope Lens): Cross Chop / Rock Slide / Earthquake / Protect |
| Grunt 4 (`TRAINER_TEAM_ROCKET_GRUNT_12`) | 67 | Crobat (Jolly, Lum Berry): Sludge Bomb / Aerial Ace / Confuse Ray / Protect<br>Kangaskhan (Adamant, Silk Scarf): Fake Out / Return / Earthquake / Protect<br>Gyarados (Adamant, Leftovers): Waterfall / Earthquake / Dragon Dance / Protect<br>Dugtrio (Jolly, Leftovers): Earthquake / Rock Slide / Sludge Bomb / Protect |
| Grunt 5 (`TRAINER_TEAM_ROCKET_GRUNT_11`) | 67 | Electrode (Timid, Leftovers): Thunderbolt / Explosion / Taunt / Protect<br>Rhydon (Adamant, Leftovers): Earthquake / Rock Slide / Megahorn / Protect<br>Alakazam (Timid, Leftovers): Psychic / Shadow Ball / Thunder Wave / Protect<br>Porygon2 (Bold, Leftovers): Tri Attack / Ice Beam / Thunder Wave / Recover |
| Grunt 6 (`TRAINER_TEAM_ROCKET_GRUNT_13`) | 67 | Sableye (Bold, Leftovers): Confuse Ray / Shadow Ball / Recover / Protect<br>Cacturne (Adamant, Leftovers): Needle Arm / Faint Attack / Swords Dance / Protect<br>Aerodactyl (Jolly, Lum Berry): Rock Slide / Earthquake / Aerial Ace / Protect<br>Ampharos (Modest, Leftovers): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect |
| Grunt 7 (`TRAINER_TEAM_ROCKET_GRUNT_15`) | 68 | Salamence (Adamant, Lum Berry): Dragon Claw / Earthquake / Rock Slide / Protect<br>Blissey (Bold, Leftovers): Seismic Toss / Thunder Wave / Toxic / Soft-Boiled<br>Nidoking (Naive, Leftovers): Earthquake / Sludge Bomb / Ice Beam / Thunderbolt<br>Arcanine (Naive, Charcoal): Flamethrower / Extreme Speed / Crunch / Protect |
| Grunt 8 (`TRAINER_TEAM_ROCKET_GRUNT_14`) | 68 | Dragonite (Adamant, Leftovers): Dragon Claw / Earthquake / Fire Punch / Protect<br>Sharpedo (Adamant, Silk Scarf): Crunch / Waterfall / Earthquake / Protect<br>Skarmory (Impish, Leftovers): Steel Wing / Toxic / Spikes / Protect<br>Umbreon (Calm, Leftovers): Faint Attack / Toxic / Confuse Ray / Protect |
| Grunt 9 (`TRAINER_TEAM_ROCKET_GRUNT_16`) | 68 | Tyranitar (Adamant, Leftovers): Dragon Dance / Rock Slide / Crunch / Earthquake<br>Arcanine (Jolly, Lum Berry): Flamethrower / Extreme Speed / Crunch / Protect<br>Weezing (Impish, Leftovers): Sludge Bomb / Fire Blast / Will-O-Wisp / Protect<br>Slowking (Bold, Leftovers): Surf / Psychic / Thunder Wave / Protect |
| Grunt 10 (`TRAINER_TEAM_ROCKET_GRUNT_17`) | 69 | Metagross (Adamant, Leftovers): Meteor Mash / Earthquake / Rock Slide / Protect<br>Alakazam (Timid, Leftovers): Psychic / Shadow Ball / Fire Punch / Protect<br>Gengar (Timid, Leftovers): Shadow Ball / Thunderbolt / Hypnosis / Protect<br>Venusaur (Modest, Leftovers): Solar Beam / Sleep Powder / Sludge Bomb / Protect |
| Grunt 11 (`TRAINER_TEAM_ROCKET_GRUNT_18`) | 69 | Steelix (Adamant, Leftovers): Earthquake / Rock Slide / Explosion / Protect<br>Charizard (Timid, Charcoal): Flamethrower / Aerial Ace / Dragon Claw / Protect<br>Jolteon (Timid, Leftovers): Thunderbolt / Shadow Ball / Thunder Wave / Protect<br>Slowbro (Bold, Leftovers): Surf / Psychic / Thunder Wave / Protect |
| Giovanni (`TRAINER_BOSS_GIOVANNI`) | 71 | Tyranitar (Adamant, Leftovers): Dragon Dance / Rock Slide / Earthquake / Hidden Power (Bug)<br>Skarmory (Careful, Leftovers): Spikes / Roar / Protect / Drill Peck<br>Blissey (Modest, Leftovers): Thunderbolt / Calm Mind / Ice Beam / Soft-Boiled<br>Metagross (Adamant, Leftovers): Explosion / Protect / Meteor Mash / Earthquake<br>Salamence (Mild, Leftovers): Dragon Claw / Brick Break / Hidden Power (Grass) / Flamethrower<br>Claydol (Adamant, Leftovers): Earthquake / Psychic / Explosion / Rapid Spin |

## Silph Co.

### Rival Terry (`TRAINER_RIVAL_SILPH_SQUIRTLE` / `_BULBASAUR` / `_CHARMANDER`) - 7F, level 80

Double battle at AI level 9 (the last party slot, Aerodactyl, is the ace), 31 IVs (Hidden Power IVs where a type is set), max friendship. All three starter variants share `sParty_RivalSilph`; the battle is scripted with `trainerbattle_no_intro`. Smeargle's moves are Sketched (the trainer-teams checker reports them as illegal).

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Rival Terry | 80 | Smeargle (Timid, Salac Berry): Explosion / Spikes / Spore / Will-O-Wisp<br>Tyranitar (Adamant, Leftovers): Dragon Dance / Rock Slide / Earthquake / Double-Edge<br>Swampert (Timid, Salac Berry): Substitute / Endeavor / Hydro Pump / Roar<br>Metagross (Rash, Leftovers): Psychic / Hidden Power (Fire) / Meteor Mash / Explosion<br>Gengar (Timid, Leftovers): Fire Punch / Hidden Power (Grass) / Will-O-Wisp / Explosion<br>Aerodactyl (Jolly, Liechi Berry): Double-Edge / Earthquake / Substitute / Rock Slide |

### Rocket Grunts

Double battles with 31 IVs (Hidden Power IVs where a type is set), max happiness and purposeful EV spreads. The two grunts that cannot be avoided (Grunt 28 guards the only corridor to the Card Key on 5F; Grunt 41 stands between the 7F warp pad and Giovanni on 11F) are level 79 at AI level 8, with the ace in the last slot. The other grunts are AI level 7, listed floor by floor from 2F, starting at level 74 and gaining one level every three trainers. All moves are set explicitly; Hidden Power type in parentheses.

| Trainer | Floor | Level | AI | Team (nature, [non-default ability,] item: moves) |
|---------|-------|-------|----|------|
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_23` | 2F | 74 | 7 | Arbok (Adamant, Leftovers): Earthquake / Sludge Bomb / Glare / Protect<br>Weezing (Impish, Leftovers): Sludge Bomb / Will-O-Wisp / Pain Split / Protect<br>Houndoom (Timid, Flash Fire, Charcoal): Flamethrower / Crunch / Hidden Power (Grass) / Protect<br>Muk (Adamant, Sticky Hold, Leftovers): Sludge Bomb / Brick Break / Explosion / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_24` | 2F | 74 | 7 | Kangaskhan (Adamant, Silk Scarf): Fake Out / Return / Shadow Ball / Protect<br>Crobat (Jolly, Sharp Beak): Aerial Ace / Sludge Bomb / Confuse Ray / Protect<br>Ursaring (Adamant, Leftovers): Double-Edge / Earthquake / Brick Break / Protect<br>Porygon2 (Modest, Leftovers): Thunderbolt / Ice Beam / Recover / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_25` | 3F | 74 | 7 | Ninetales (Timid, Charcoal): Sunny Day / Heat Wave / Will-O-Wisp / Protect<br>Shiftry (Naive, Miracle Seed): Fake Out / Solar Beam / Hidden Power (Fire) / Explosion<br>Vileplume (Modest, Leftovers): Solar Beam / Sleep Powder / Hidden Power (Fire) / Protect<br>Magmar (Timid, Lum Berry): Follow Me / Fire Blast / Thunder Punch / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_26` | 4F | 75 | 7 | Tentacruel (Timid, Leftovers): Rain Dance / Surf / Ice Beam / Protect<br>Ludicolo (Modest, Lum Berry): Fake Out / Surf / Giga Drain / Ice Beam<br>Kingdra (Modest, Mystic Water): Surf / Hydro Pump / Ice Beam / Protect<br>Electrode (Timid, Static, Magnet): Thunder / Rain Dance / Explosion / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_27` | 4F | 75 | 7 | Hariyama (Adamant, Leftovers): Fake Out / Cross Chop / Rock Slide / Protect<br>Gengar (Timid, Leftovers): Thunderbolt / Ice Punch / Hypnosis / Protect<br>Golem (Adamant, Leftovers): Earthquake / Rock Slide / Explosion / Protect<br>Cacturne (Modest, Leftovers): Giga Drain / Faint Attack / Thunder Punch / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_29` | 5F | 75 | 7 | Electabuzz (Timid, Magnet): Follow Me / Thunderbolt / Ice Punch / Protect<br>Snorlax (Adamant, Thick Fat, Leftovers): Curse / Return / Shadow Ball / Protect<br>Nidoking (Naive, Lum Berry): Earthquake / Megahorn / Ice Beam / Flamethrower<br>Swalot (Adamant, Sticky Hold, Leftovers): Sludge Bomb / Yawn / Explosion / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_30` | 6F | 76 | 7 | Medicham (Jolly, Black Belt): Fake Out / Hi Jump Kick / Rock Slide / Protect<br>Dodrio (Jolly, Early Bird, Sharp Beak): Drill Peck / Double-Edge / Quick Attack / Protect<br>Rhydon (Adamant, Leftovers): Earthquake / Rock Slide / Megahorn / Protect<br>Sharpedo (Modest, Mystic Water): Surf / Crunch / Ice Beam / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_31` | 6F | 76 | 7 | Persian (Jolly, Silk Scarf): Fake Out / Return / Iron Tail / Protect<br>Absol (Adamant, Scope Lens): Swords Dance / Double-Edge / Shadow Ball / Protect<br>Lapras (Modest, Leftovers): Surf / Ice Beam / Thunderbolt / Protect<br>Magneton (Modest, Sturdy, Magnet): Thunderbolt / Hidden Power (Fire) / Thunder Wave / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_33` | 7F | 76 | 7 | Tauros (Jolly, Silk Scarf): Double-Edge / Earthquake / Iron Tail / Protect<br>Flygon (Jolly, Lum Berry): Earthquake / Rock Slide / Dragon Claw / Protect<br>Machamp (Adamant, Leftovers): Cross Chop / Rock Slide / Earthquake / Protect<br>Vaporeon (Bold, Leftovers): Surf / Ice Beam / Wish / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_35` | 7F | 77 | 7 | Breloom (Jolly, Lum Berry): Spore / Mach Punch / Sky Uppercut / Protect<br>Salamence (Naive, Leftovers): Dragon Claw / Flamethrower / Rock Slide / Protect<br>Gyarados (Adamant, Lum Berry): Dragon Dance / Double-Edge / Earthquake / Protect<br>Raichu (Timid, Magnet): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_34` | 7F | 77 | 7 | Sableye (Careful, Leftovers): Fake Out / Shadow Ball / Recover / Protect<br>Heracross (Jolly, Guts, Lum Berry): Megahorn / Brick Break / Rock Slide / Protect<br>Marowak (Adamant, Lightning Rod, Thick Club): Earthquake / Rock Slide / Double-Edge / Protect<br>Cloyster (Rash, Leftovers): Surf / Ice Beam / Explosion / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_32` | 8F | 77 | 7 | Mightyena (Adamant, Silk Scarf): Return / Shadow Ball / Yawn / Protect<br>Exeggutor (Modest, Leftovers): Psychic / Giga Drain / Sleep Powder / Protect<br>Slowbro (Bold, Own Tempo, Leftovers): Surf / Ice Beam / Thunder Wave / Protect<br>Seviper (Naughty, Poison Barb): Sludge Bomb / Earthquake / Crunch / Flamethrower |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_36` | 8F | 78 | 7 | Dragonite (Adamant, Lum Berry): Dragon Dance / Earthquake / Double-Edge / Protect<br>Claydol (Sassy, Leftovers): Earthquake / Psychic / Explosion / Protect<br>Houndoom (Modest, Flash Fire, Lum Berry): Flamethrower / Crunch / Will-O-Wisp / Protect<br>Scizor (Adamant, Leftovers): Swords Dance / Steel Wing / Silver Wind / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_37` | 9F | 78 | 7 | Metagross (Adamant, Leftovers): Meteor Mash / Earthquake / Explosion / Protect<br>Gengar (Timid, Lum Berry): Thunderbolt / Ice Punch / Will-O-Wisp / Protect<br>Lanturn (Modest, Leftovers): Surf / Thunderbolt / Ice Beam / Protect<br>Nidoqueen (Naughty, Leftovers): Earthquake / Sludge Bomb / Ice Beam / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_38` | 9F | 78 | 7 | Dugtrio (Jolly, Arena Trap, Soft Sand): Earthquake / Rock Slide / Aerial Ace / Protect<br>Fearow (Jolly, Sharp Beak): Drill Peck / Double-Edge / Quick Attack / Protect<br>Granbull (Adamant, Leftovers): Return / Earthquake / Thunder Wave / Protect<br>Victreebel (Naughty, Leftovers): Sludge Bomb / Giga Drain / Sleep Powder / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_39` | 10F | 79 | 7 | Steelix (Adamant, Leftovers): Earthquake / Rock Slide / Explosion / Protect<br>Weezing (Bold, Leftovers): Flamethrower / Thunderbolt / Will-O-Wisp / Protect<br>Blissey (Bold, Serene Grace, Leftovers): Seismic Toss / Thunder Wave / Ice Beam / Soft-Boiled<br>Milotic (Bold, Leftovers): Surf / Ice Beam / Recover / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_40` | 11F | 79 | 7 | Hitmontop (Adamant, Leftovers): Hi Jump Kick / Rock Slide / Helping Hand / Protect<br>Alakazam (Timid, Inner Focus, Twisted Spoon): Psychic / Fire Punch / Thunder Punch / Protect<br>Kingdra (Modest, Leftovers): Hydro Pump / Ice Beam / Icy Wind / Protect<br>Muk (Adamant, Sticky Hold, Leftovers): Sludge Bomb / Fire Punch / Curse / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_28` (mandatory) | 5F | 79 | 8 | Arcanine (Naive, Lum Berry): Flamethrower / Extreme Speed / Hidden Power (Grass) / Protect<br>Gengar (Timid, Leftovers): Thunderbolt / Ice Punch / Will-O-Wisp / Explosion<br>Crobat (Jolly, Lum Berry): Aerial Ace / Sludge Bomb / Taunt / Protect<br>Tyranitar (Adamant, Lum Berry): Dragon Dance / Rock Slide / Earthquake / Protect |
| Grunt `TRAINER_TEAM_ROCKET_GRUNT_41` (mandatory) | 11F | 79 | 8 | Kangaskhan (Jolly, Silk Scarf): Fake Out / Double-Edge / Shadow Ball / Protect<br>Houndoom (Timid, Flash Fire, Charcoal): Flamethrower / Crunch / Hidden Power (Grass) / Protect<br>Nidoking (Naive, Leftovers): Earthquake / Sludge Bomb / Ice Beam / Thunderbolt<br>Salamence (Naive, Lum Berry): Dragon Dance / Dragon Claw / Earthquake / Flamethrower |

### Giovanni (`TRAINER_BOSS_GIOVANNI_2`) - 11F, level 81

Double battle at AI level 10 (the last party slot, Starmie, is the ace), 31 IVs (Hidden Power IVs where a type is set). Scripted with `trainerbattle_no_intro`.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Giovanni | 81 | Skarmory (Careful, Leftovers): Spikes / Roar / Toxic / Protect<br>Jolteon (Timid, Leftovers): Thunderbolt / Thunder Wave / Hidden Power (Grass) / Baton Pass<br>Tyranitar (Adamant, Leftovers): Focus Punch / Earthquake / Hidden Power (Bug) / Rock Slide<br>Gengar (Hasty, Leftovers): Ice Punch / Fire Punch / Hidden Power (Grass) / Explosion<br>Metagross (Adamant, Choice Band): Meteor Mash / Earthquake / Rock Slide / Explosion<br>Starmie (Timid, Natural Cure, Leftovers): Hydro Pump / Thunderbolt / Ice Beam / Psychic |

## Cinnabar Island Gym

The seven gym trainers (Super Nerds and Burglars) are double battles at AI level 7 with level 88 teams of 4, 31 IVs and purposeful EV spreads. Blaine is a double battle at AI level 10 with 6 Pokémon at level 90, built around three legendaries (Moltres, Latias with Soul Dew, Entei), with Entei as the ace in the last slot.
31 IVs (Hidden Power IVs where a type is set), max happiness, purposeful EV spreads. All moves are set explicitly; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, item: moves) |
|---------|-------|------|
| Blaine (`TRAINER_LEADER_BLAINE`) | 90 | Arcanine (Naughty, Leftovers): Flamethrower / Extreme Speed / Crunch / Protect<br>Ninetales (Timid, Sitrus Berry): Heat Wave / Sunny Day / Will-O-Wisp / Protect<br>Houndoom (Timid, Flash Fire, Lum Berry): Flamethrower / Crunch / Shadow Ball / Protect<br>Moltres (Timid, Salac Berry): Heat Wave / Hidden Power (Grass) / Will-O-Wisp / Protect<br>Latias (Timid, Soul Dew): Psychic / Thunderbolt / Ice Beam / Protect<br>Entei (Naughty, Charcoal): Fire Blast / Return / Dig / Protect |
| Super Nerd Erik (`TRAINER_SUPER_NERD_ERIK`) | 88 | Magneton (Modest, Leftovers): Thunderbolt / Thunder Wave / Hidden Power (Ice) / Protect<br>Alakazam (Timid, Salac Berry): Psychic / Shadow Ball / Hidden Power (Fire) / Protect<br>Porygon2 (Modest, Leftovers): Thunderbolt / Ice Beam / Recover / Protect<br>Forretress (Impish, Leftovers): Rock Slide / Toxic / Spikes / Protect |
| Super Nerd Avery (`TRAINER_SUPER_NERD_AVERY`) | 88 | Electabuzz (Timid, Lum Berry): Follow Me / Thunderbolt / Ice Punch / Protect<br>Starmie (Timid, Leftovers): Surf / Ice Beam / Thunderbolt / Recover<br>Weezing (Bold, Leftovers): Sludge Bomb / Will-O-Wisp / Fire Blast / Protect<br>Metagross (Adamant, Sitrus Berry): Meteor Mash / Rock Slide / Psychic / Protect |
| Super Nerd Derek (`TRAINER_SUPER_NERD_DEREK`) | 88 | Ampharos (Modest, Sitrus Berry): Thunderbolt / Thunder Wave / Fire Punch / Protect<br>Hypno (Calm, Leftovers): Psychic / Thunder Wave / Shadow Ball / Protect<br>Muk (Adamant, Lum Berry): Sludge Bomb / Brick Break / Return / Protect<br>Claydol (Modest, Leftovers): Psychic / Ice Beam / Toxic / Protect |
| Super Nerd Zac (`TRAINER_SUPER_NERD_ZAC`) | 88 | Mr. Mime (Timid, Lum Berry): Fake Out / Psychic / Thunderbolt / Protect<br>Gengar (Timid, Salac Berry): Shadow Ball / Thunderbolt / Will-O-Wisp / Protect<br>Electrode (Timid, Sitrus Berry): Thunderbolt / Thunder Wave / Taunt / Protect<br>Nidoking (Hasty, Leftovers): Sludge Bomb / Ice Beam / Thunderbolt / Protect |
| Burglar Quinn (`TRAINER_BURGLAR_QUINN`) | 88 | Houndoom (Timid, Sitrus Berry): Flamethrower / Crunch / Will-O-Wisp / Protect<br>Crobat (Jolly, Salac Berry): Aerial Ace / Sludge Bomb / Taunt / Protect<br>Tyranitar (Hasty, Leftovers): Rock Slide / Crunch / Fire Blast / Protect<br>Magmar (Modest, Leftovers): Follow Me / Flamethrower / Thunder Punch / Protect |
| Burglar Ramon (`TRAINER_BURGLAR_RAMON`) | 88 | Mightyena (Jolly, Salac Berry): Return / Crunch / Taunt / Protect<br>Sableye (Calm, Leftovers): Fake Out / Shadow Ball / Toxic / Protect<br>Charizard (Timid, Lum Berry): Flamethrower / Aerial Ace / Rock Slide / Protect<br>Weezing (Bold, Leftovers): Sludge Bomb / Will-O-Wisp / Fire Blast / Protect |
| Burglar Dusty (`TRAINER_BURGLAR_DUSTY`) | 88 | Ninetales (Timid, Leftovers): Heat Wave / Will-O-Wisp / Sunny Day / Protect<br>Arcanine (Hasty, Lum Berry): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Flygon (Jolly, Sitrus Berry): Earthquake / Dragon Claw / Rock Slide / Protect<br>Skarmory (Impish, Leftovers): Drill Peck / Steel Wing / Toxic / Protect |

## Fuchsia City Gym

The six gym trainers are double battles at AI level 7, level 82, with 4 Pokémon each, 31 IVs, max happiness and purposeful EV spreads.
Rematches reuse the same team. All moves are set explicitly.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Phil (`TRAINER_TAMER_PHIL`) | 82 | Arbok (Adamant, Lum Berry): Sludge Bomb / Rock Slide / Glare / Protect<br>Salamence (Naive, Dragon Fang): Dragon Claw / Flamethrower / Rock Slide / Protect<br>Sandslash (Adamant, Soft Sand): Earthquake / Rock Slide / Swords Dance / Protect<br>Ursaring (Adamant, Silk Scarf): Return / Brick Break / Rock Slide / Protect |
| Edgar (`TRAINER_TAMER_EDGAR`) | 82 | Kangaskhan (Jolly, Silk Scarf): Fake Out / Return / Shadow Ball / Protect<br>Arcanine (Timid, Charcoal): Flamethrower / Extreme Speed / Helping Hand / Protect<br>Nidoking (Jolly, Lum Berry): Earthquake / Sludge Bomb / Megahorn / Protect<br>Flygon (Jolly, Leftovers): Earthquake / Rock Slide / Dragon Claw / Protect |
| Kirk (`TRAINER_JUGGLER_KIRK`) | 82 | Electrode (Timid, Lum Berry): Thunderbolt / Thunder Wave / Taunt / Protect<br>Hypno (Calm, Leftovers): Psychic / Hypnosis / Reflect / Protect<br>Weezing (Modest, Sitrus Berry): Sludge Bomb / Flamethrower / Will-O-Wisp / Protect<br>Alakazam (Timid, Twisted Spoon): Psychic / Ice Punch / Thunder Punch / Protect |
| Shawn (`TRAINER_JUGGLER_SHAWN`) | 82 | Xatu (Timid, Lum Berry): Psychic / Drill Peck / Thunder Wave / Protect<br>Muk (Adamant, Sticky Hold, Leftovers): Sludge Bomb / Brick Break / Shadow Punch / Protect<br>Chimecho (Calm, Sitrus Berry): Psychic / Icy Wind / Light Screen / Protect<br>Exeggutor (Modest, Petaya Berry): Psychic / Giga Drain / Sleep Powder / Protect |
| Kayden (`TRAINER_JUGGLER_KAYDEN`) | 82 | Lunatone (Modest, Twisted Spoon): Psychic / Ice Beam / Hypnosis / Protect<br>Solrock (Adamant, Hard Stone): Rock Slide / Earthquake / Explosion / Protect<br>Slowbro (Modest, Own Tempo, Leftovers): Surf / Psychic / Ice Beam / Protect<br>Hypno (Calm, Lum Berry): Psychic / Fire Punch / Thunder Punch / Protect |
| Nate (`TRAINER_JUGGLER_NATE`) | 82 | Mr. Mime (Calm, Leftovers): Fake Out / Follow Me / Psychic / Protect<br>Gengar (Timid, Spell Tag): Thunderbolt / Ice Punch / Will-O-Wisp / Protect<br>Claydol (Adamant, Soft Sand): Earthquake / Psychic / Rock Slide / Protect<br>Slowking (Modest, Own Tempo, Sitrus Berry): Surf / Psychic / Flamethrower / Protect |

### Koga (`TRAINER_LEADER_KOGA`) - level 84

Double battle at AI level 9 (the last party slot, Suicune, is the ace), 31 IVs. Team is built around Regirock and Suicune. Rematches reuse the same team.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Koga | 84 | Weezing (Adamant, Lum Berry): Sludge Bomb / Shadow Ball / Will-O-Wisp / Protect<br>Regirock (Adamant, Leftovers): Earthquake / Rock Slide / Brick Break / Protect<br>Crobat (Jolly, Sharp Beak): Sludge Bomb / Aerial Ace / Shadow Ball / Protect<br>Metagross (Adamant, Leftovers): Meteor Mash / Shadow Ball / Ice Punch / Protect<br>Gengar (Timid, Salac Berry): Thunderbolt / Psychic / Giga Drain / Protect<br>Suicune (Modest, Mystic Water): Surf / Ice Beam / Calm Mind / Protect |

## Pokémon League

The first Elite Four run (before the Rocket Warehouse; the post-warehouse rematch is in the next section). Every fight is a double battle at AI level 10 with 6 Pokémon, 31 IVs (Hidden Power IVs where a type is set), max happiness and purposeful EV spreads; the last party slot is the ace. Each team is built around the legendaries listed. All three Champion variants (`TRAINER_CHAMPION_FIRST_SQUIRTLE` / `_BULBASAUR` / `_CHARMANDER`) share one rain team (`sParty_ChampionFirst`). All moves are set explicitly; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Lorelei (`TRAINER_ELITE_FOUR_LORELEI`), Articuno + Suicune | 96 | Jynx (Timid, Never-Melt Ice): Fake Out / Lovely Kiss / Ice Beam / Psychic<br>Gyarados (Jolly, Lum Berry): Dragon Dance / Hidden Power (Flying) / Earthquake / Protect<br>Articuno (Modest, Leftovers): Blizzard / Hidden Power (Ground) / Reflect / Protect<br>Swampert (Brave, Leftovers): Earthquake / Rock Slide / Surf / Protect<br>Starmie (Timid, Natural Cure, Mystic Water): Hydro Pump / Thunderbolt / Psychic / Protect<br>Suicune (Modest, Leftovers): Calm Mind / Surf / Ice Beam / Protect |
| Bruno (`TRAINER_ELITE_FOUR_BRUNO`), Jirachi + Regirock + Regice | 97 | Hariyama (Adamant, Leftovers): Fake Out / Cross Chop / Rock Slide / Helping Hand<br>Aerodactyl (Jolly, Lum Berry): Rock Slide / Earthquake / Double-Edge / Protect<br>Regirock (Adamant, Leftovers): Rock Slide / Earthquake / Brick Break / Explosion<br>Heracross (Adamant, Guts, Choice Band): Megahorn / Brick Break / Rock Slide / Earthquake<br>Regice (Modest, Leftovers): Ice Beam / Thunderbolt / Thunder Wave / Protect<br>Jirachi (Timid, Leftovers): Calm Mind / Psychic / Thunderbolt / Ice Punch |
| Agatha (`TRAINER_ELITE_FOUR_AGATHA`), Zapdos + Raikou | 98 | Sableye (Careful, Mental Herb): Fake Out / Night Shade / Helping Hand / Taunt<br>Zapdos (Timid, Leftovers): Thunderbolt / Hidden Power (Ice) / Thunder Wave / Protect<br>Gengar (Timid, Lum Berry): Hypnosis / Ice Punch / Fire Punch / Psychic<br>Nidoking (Naive, Soft Sand): Earthquake / Sludge Bomb / Megahorn / Ice Beam<br>Dusclops (Bold, Leftovers): Will-O-Wisp / Night Shade / Pain Split / Protect<br>Raikou (Timid, Leftovers): Calm Mind / Thunderbolt / Hidden Power (Grass) / Protect |
| Lance (`TRAINER_ELITE_FOUR_LANCE`), Rayquaza + Deoxys | 99 | Salamence (Naive, Shell Bell): Rock Slide / Dragon Claw / Flamethrower / Protect<br>Deoxys (Hasty, White Herb): Psycho Boost / Ice Beam / Thunderbolt / Brick Break<br>Dragonite (Mild, Leftovers): Earthquake / Ice Beam / Thunderbolt / Fire Blast<br>Kingdra (Modest, Leftovers): Hydro Pump / Ice Beam / Dragon Breath / Protect<br>Skarmory (Impish, Sturdy, Leftovers): Drill Peck / Taunt / Toxic / Protect<br>Rayquaza (Adamant, Lum Berry): Dragon Dance / Hidden Power (Flying) / Earthquake / Extreme Speed |
| Champion Terry (`TRAINER_CHAMPION_FIRST_*`), rain: Kyogre + Raikou | 100 | Ludicolo (Modest, Lum Berry): Fake Out / Hydro Pump / Hidden Power (Grass) / Ice Beam<br>Kyogre (Modest, Leftovers): Water Spout / Thunder / Ice Beam / Protect<br>Kingdra (Modest, Mystic Water): Surf / Hydro Pump / Ice Beam / Protect<br>Metagross (Adamant, Choice Band): Meteor Mash / Earthquake / Rock Slide / Explosion<br>Snorlax (Adamant, Thick Fat, Leftovers): Curse / Return / Shadow Ball / Protect<br>Raikou (Timid, Magnet): Calm Mind / Thunder / Crunch / Protect |

## Pokémon League (after the Rocket Warehouse)

The rematch run (`TRAINER_ELITE_FOUR_*_2`, `TRAINER_CHAMPION_REMATCH_*`). Every fight is a double battle at AI level 10 with 6 level-100 Pokémon, 31 IVs (Hidden Power IVs where a type is set), max happiness and purposeful EV spreads; the last party slot is the ace. No limit on legendaries. Lorelei and Bruno keep their Ice and Fighting themes, with legendary help; Lance leads with a Sand Stream Tyranitar whose Earthquake is safe next to his Levitate and Flying dragons, and keeps Metagross for last; Agatha keeps Gengar and Crobat but fills the rest with Psychic-type legendaries; the Champion is two Gen 3 Ubers-style battles in a row, a rain team and then a sun team, with no chance to heal in between: after losing the first one he admits he is cheating, refuses to give up the title and starts the second. He has no bag items in either battle. The three starter variants share the rain team (`sParty_ChampionRematchRain`); the sun battle is one trainer for all of them (`TRAINER_CHAMPION_REMATCH_SUN`, `sParty_ChampionRematchSun`). All moves are set explicitly; Hidden Power type in parentheses.

| Trainer | Level | Team (nature, [non-default ability,] item: moves) |
|---------|-------|------|
| Lorelei (`TRAINER_ELITE_FOUR_LORELEI_2`) | 100 | Jynx (Timid, Lum Berry): Fake Out / Lovely Kiss / Ice Beam / Psychic<br>Suicune (Modest, Mystic Water): Calm Mind / Hydro Pump / Ice Beam / Protect<br>Cloyster (Rash, Never-Melt Ice): Surf / Ice Beam / Explosion / Protect<br>Lapras (Modest, Leftovers): Surf / Ice Beam / Thunderbolt / Protect<br>Regice (Modest, Leftovers): Ice Beam / Thunderbolt / Thunder Wave / Protect<br>Lugia (Naive, Leftovers): Aeroblast / Earthquake / Ice Beam / Recover |
| Bruno (`TRAINER_ELITE_FOUR_BRUNO_2`) | 100 | Hitmontop (Adamant, Leftovers): Brick Break / Rock Slide / Mach Punch / Helping Hand<br>Breloom (Adamant, Leftovers): Spore / Sky Uppercut / Mach Punch / Protect<br>Medicham (Adamant, Choice Band): Hi Jump Kick / Rock Slide / Shadow Ball / Brick Break<br>Machamp (Adamant, Black Belt): Cross Chop / Rock Slide / Earthquake / Protect<br>Ho-Oh (Rash, Leftovers): Sacred Fire / Thunderbolt / Shadow Ball / Recover<br>Groudon (Lonely, Lum Berry): Swords Dance / Earthquake / Rock Slide / Overheat |
| Agatha (`TRAINER_ELITE_FOUR_AGATHA_2`) | 100 | Latios (Timid, Soul Dew): Dragon Claw / Thunderbolt / Surf / Recover<br>Gengar (Timid, Salac Berry): Hypnosis / Thunderbolt / Ice Punch / Fire Punch<br>Mew (Jolly, Lum Berry): Swords Dance / Shadow Ball / Earthquake / Explosion<br>Crobat (Jolly, Choice Band): Sludge Bomb / Aerial Ace / Shadow Ball / Return<br>Mewtwo (Timid, Leftovers): Calm Mind / Ice Beam / Thunderbolt / Recover<br>Deoxys (Mild, White Herb): Psycho Boost / Shadow Ball / Ice Beam / Thunderbolt |
| Lance (`TRAINER_ELITE_FOUR_LANCE_2`), sand | 100 | Tyranitar (Jolly, Lum Berry): Dragon Dance / Rock Slide / Earthquake / Protect<br>Latios (Timid, Soul Dew): Dragon Claw / Psychic / Thunderbolt / Protect<br>Salamence (Adamant, Choice Band): Earthquake / Hidden Power (Flying) / Rock Slide / Brick Break<br>Dragonite (Adamant, Leftovers): Dragon Dance / Return / Earthquake / Brick Break<br>Latias (Modest, Soul Dew): Calm Mind / Dragon Claw / Ice Beam / Recover<br>Metagross (Adamant, Leftovers): Meteor Mash / Earthquake / Shadow Ball / Protect |
| Champion Terry, battle 1 (`TRAINER_CHAMPION_REMATCH_SQUIRTLE` / `_BULBASAUR` / `_CHARMANDER`), rain | 100 | Kyogre (Timid, Mystic Water): Water Spout / Surf / Thunder / Ice Beam<br>Latios (Timid, Soul Dew): Thunder / Dragon Claw / Psychic / Recover<br>Zapdos (Timid, Magnet): Thunder / Hidden Power (Ice) / Thunder Wave / Protect<br>Ludicolo (Modest, Lum Berry): Fake Out / Hydro Pump / Hidden Power (Grass) / Ice Beam<br>Metagross (Adamant, Choice Band): Meteor Mash / Earthquake / Rock Slide / Explosion<br>Kingdra (Modest, Leftovers): Hydro Pump / Surf / Ice Beam / Rain Dance |
| Champion Terry, battle 2 (`TRAINER_CHAMPION_REMATCH_SUN`), sun | 100 | Groudon (Adamant, Choice Band): Earthquake / Rock Slide / Hidden Power (Ghost) / Overheat<br>Moltres (Timid, Charcoal): Heat Wave / Fire Blast / Hidden Power (Grass) / Protect<br>Exeggutor (Modest, Lum Berry): Solar Beam / Psychic / Hidden Power (Fire) / Sleep Powder<br>Latias (Timid, Soul Dew): Solar Beam / Dragon Claw / Thunderbolt / Recover<br>Mewtwo (Timid, Leftovers): Psychic / Flamethrower / Solar Beam / Ice Beam<br>Ho-Oh (Modest, Leftovers): Calm Mind / Sacred Fire / Thunderbolt / Recover |
