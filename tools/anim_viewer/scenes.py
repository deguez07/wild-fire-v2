"""Every animation the viewer shows besides the moves, one line each.

build_rom.py turns this list into a C table for the viewer ROM and into
public/scenes.json for the page. To add an animation, add a line here; the C
functions it names are in rom/scenes.inc.c.

A scene is prepared at high speed with the picture hidden, then plays from there:

  stage     field   loads `map` with the player at `at`, looking `face`
            battle  a battle at rest, where single battle animations can run
            blank   nothing on screen, for scenes that set up everything themselves
  init      runs before the map or battle loads (flags, party, items)
  ready     runs once the stage has loaded
  prep      buttons pressed before the scene, such as opening the menu it closes
  prep_done when the preparation is over (default: when the buttons are)

  begin     starts the animation
  keys      buttons pressed during the animation, as a player would
  done      when it's over. It also has to have been still for `quiet` frames,
            which aren't counted.

Buttons: "A", "START", "DOWN*3" (three presses), "hold:UP:32" (32 frames),
"wait:10", "still" (until nothing changes), "used" (until an item's animation can no
longer be skipped), "mash:A" (until done).

  scrolls   its background always moves, so that doesn't count as movement
  loop      it never ends by itself, so it has no duration
  sides     can be shown for either side of the battle
  tag       "Unused": in the game's code, but nothing in the game starts it
            "Instant": drawn in one go, so there is nothing to shorten
  fast      it has a shorter version for GAME SPEED: FAST. The page then plays and
            times both. Without it, a scene always plays at FAST, for its text.
"""

CATEGORIES = [
    # id, name, what the page says about it, what the duration means
    ("status", "Status conditions", "Shown each turn, or when a Pokémon tries to act.", "Battle moves on"),
    ("effects", "Battle effects", "Everything in battle that isn't a move: stat changes, weather, items, HP and EXP bars.", "Battle moves on"),
    ("balls", "Poké Balls and switching", "Throwing, catching, sending out, withdrawing and fainting.", "Battle moves on"),
    ("battle-start", "Battle start", "From the map to the first menu.", "You can act"),
    ("battle-end", "Battle end", "From the last action back to the map.", "You can act"),
    ("menus", "Menus", "Opening, closing and moving around every menu.", "You can act"),
    ("maps", "Map changes", "Doors, stairs, caves, warps, Fly and the screens that introduce a place.", "You can act"),
    ("field", "Field effects", "What happens around the player on the map.", "It's over"),
    ("weather", "Weather and scenery", "These repeat for as long as you stay on the map.", "It's over"),
    ("scenes", "Full-screen scenes", "Intro, evolution, trades and other cutscenes.", "It's over"),
]

SCENES = []


def scene(category, group, name, stage="field", map="PALLET_TOWN", at=(9, 10), face="DOWN", init=None, ready=None,
          prep="", prep_done=None, begin=None, arg=0, keys="", done=None, quiet=None, loop=False, scrolls=False, sides=False,
          tag="", note="", fast=False, **battle):
    if quiet is None:
        quiet = 0 if stage == "battle" else 16
    SCENES.append(dict(category=category, group=group, name=name, stage=stage, map=map, at=at, face=face, init=init,
                       ready=ready, prep=prep, prep_done=prep_done, begin=begin, arg=arg, keys=keys, done=done,
                       quiet=quiet, loop=loop, scrolls=scrolls, sides=sides, tag=tag, note=note, fast=fast, battle=battle))


def battle(category, group, name, begin, arg=0, sides=True, done="Done_Commands", **more):
    scene(category, group, name, stage="battle", begin=begin, arg=arg, sides=sides, done=done, **more)


# --- Status conditions ---------------------------------------------------------------

for name, status in [("Poison", "STATUS1_POISON"), ("Burn", "STATUS1_BURN"), ("Paralysis", "STATUS1_PARALYSIS"),
                     ("Sleep", "STATUS1_SLEEP_TURN(2)"), ("Freeze", "STATUS1_FREEZE")]:
    battle("status", "Main conditions", name, "B_Status1", status, fast=name not in ("Burn", "Paralysis"))
for name, status in [("Confusion", "STATUS2_CONFUSION_TURN(2)"), ("Attraction", "1 << 16"),
                     ("Curse", "STATUS2_CURSED"), ("Nightmare", "STATUS2_NIGHTMARE")]:
    battle("status", "Temporary conditions", name, "B_Status2", status, fast=True)
for name, move in [("Bind and Wrap", "MOVE_WRAP"), ("Fire Spin", "MOVE_FIRE_SPIN"), ("Whirlpool", "MOVE_WHIRLPOOL"),
                   ("Clamp", "MOVE_CLAMP"), ("Sand Tomb", "MOVE_SAND_TOMB")]:
    battle("status", "Trapped, each turn", name, "B_General", f"B_ANIM_TURN_TRAP | ({move} << 8)", fast=name != "Clamp")
battle("status", "Draining, each turn", "Leech Seed", "B_LeechSeed", fast=True)

# --- Battle effects ------------------------------------------------------------------

STATS = ["Attack", "Defense", "Speed", "Sp. Atk", "Sp. Def", "accuracy", "evasiveness"]
for word, one in [("rises", "PLUS"), ("falls", "MINUS")]:
    group = "Stats rise" if one == "PLUS" else "Stats fall"
    for number, stat in enumerate(STATS):
        battle("effects", group, f"{stat[0].upper() + stat[1:]} {word}", "B_General",
               f"B_ANIM_STATS_CHANGE | ((STAT_ANIM_{one}1 + {number}) << 8)", fast=True)
    battle("effects", group, f"Attack sharply {word}", "B_General", f"B_ANIM_STATS_CHANGE | (STAT_ANIM_{one}2 << 8)", fast=True)
    battle("effects", group, f"Several stats {word[:-1]}", "B_General", f"B_ANIM_STATS_CHANGE | (STAT_ANIM_MULTIPLE_{one}1 << 8)", fast=True)

for name, anim in [("Rain continues", "RAIN"), ("Sunlight continues", "SUN"), ("Sandstorm continues", "SANDSTORM"),
                   ("Hail continues", "HAIL")]:
    battle("effects", "Weather, each turn", name, "B_General", f"B_ANIM_{anim}_CONTINUES", sides=False, fast=True)

battle("effects", "HP, EXP and hits", "Hit flash", "B_Hit", fast=True)
battle("effects", "HP, EXP and hits", "HP bar drains", "B_HpDrain", fast=True)
battle("effects", "HP, EXP and hits", "HP bar refills", "B_HpHeal", ready="B_HpHealSetup", fast=True)
battle("effects", "HP, EXP and hits", "EXP bar fills", "B_Exp", sides=False, fast=True)
battle("effects", "HP, EXP and hits", "Level-up flash", "B_LevelUp", sides=False, done="Done_Special")
battle("effects", "HP, EXP and hits", "Small hit", "B_General", "B_ANIM_MON_HIT", tag="Unused")

battle("effects", "Substitute", "Substitute appears", "B_General", "B_ANIM_SUBSTITUTE_APPEAR", tag="Unused")
battle("effects", "Substitute", "Substitute fades", "B_General", "B_ANIM_SUBSTITUTE_FADE", ready="B_SubstituteSetup", fast=True)
battle("effects", "Substitute", "Swap to the Pokémon", "B_Special", "B_ANIM_SUBSTITUTE_TO_MON", ready="B_SubstituteSetup", done="Done_Special", fast=True)
battle("effects", "Substitute", "Swap to the substitute", "B_Special", "B_ANIM_MON_TO_SUBSTITUTE", ready="B_SubstituteBehindSetup", done="Done_Special", fast=True)

for name, anim in [("Held item restores HP", "HELD_ITEM_EFFECT"), ("Focus Band holds on", "FOCUS_BAND"),
                   ("Smoke Ball escape", "SMOKEBALL_ESCAPE"), ("Item knocked off", "ITEM_KNOCKOFF"),
                   ("Item stolen", "ITEM_STEAL")]:
    battle("effects", "Items", name, "B_General", f"B_ANIM_{anim}", fast=True)

for name, anim in [("Future Sight hits", "FUTURE_SIGHT_HIT"), ("Doom Desire hits", "DOOM_DESIRE_HIT"),
                   ("Focus Punch gets ready", "FOCUS_PUNCH_SETUP"), ("Ingrain heals", "INGRAIN_HEAL"),
                   ("Wish comes true", "WISH_HEAL")]:
    battle("effects", "Delayed and follow-up", name, "B_General", f"B_ANIM_{anim}", fast=True)
battle("effects", "Delayed and follow-up", "Snatch takes a move", "B_Snatch", fast=True)

for name, form in [("Sunny form", 1), ("Rainy form", 2), ("Snowy form", 3)]:
    battle("effects", "Castform", name, "B_General", f"B_ANIM_CASTFORM_CHANGE | ({form} << 8)",
           player="SPECIES_CASTFORM", foe="SPECIES_CASTFORM", fast=True)

for name, anim in [("Throw bait", "BAIT_THROW"), ("Throw a rock", "ROCK_THROW")]:
    battle("effects", "Safari Zone", name, "B_General", f"B_ANIM_{anim}", sides=False, type="BATTLE_TYPE_SAFARI", foe="SPECIES_CHANSEY", fast=anim != "ROCK_THROW")
for name, message in [("Pokémon watches carefully", "WATCHING"), ("Pokémon gets angry", "ANGRY"), ("Pokémon eats", "EATING")]:
    battle("effects", "Safari Zone", name, "B_SafariReaction", f"B_MSG_MON_{message}", sides=False, type="BATTLE_TYPE_SAFARI", foe="SPECIES_CHANSEY", fast=True)

battle("effects", "Ghosts of Pokémon Tower", "Pokémon is too scared to move", "B_General", "B_ANIM_MON_SCARED", sides=False, type="BATTLE_TYPE_GHOST", foe="SPECIES_MAROWAK", fast=True)
battle("effects", "Ghosts of Pokémon Tower", "\"Get out… Get out…\"", "B_GeneralFoe", "B_ANIM_GHOST_GET_OUT", sides=False, type="BATTLE_TYPE_GHOST", foe="SPECIES_MAROWAK", fast=True)
battle("effects", "Ghosts of Pokémon Tower", "Silph Scope unveils the ghost", "B_GeneralFoe", "B_ANIM_SILPH_SCOPED", sides=False, type="BATTLE_TYPE_GHOST", foe="SPECIES_MAROWAK", fast=True)

# --- Poké Balls and switching --------------------------------------------------------

BALLS = ["POKE", "GREAT", "ULTRA", "MASTER", "SAFARI", "NET", "DIVE", "NEST", "REPEAT", "TIMER", "LUXURY", "PREMIER"]
ball_name = lambda ball: "Poké Ball" if ball == "POKE" else f"{ball.title()} Ball"
for name, case in [("Breaks free at once", "BALL_NO_SHAKES"), ("Breaks free after 1 shake", "BALL_1_SHAKE"),
                   ("Breaks free after 2 shakes", "BALL_2_SHAKES"), ("Breaks free after 3 shakes", "BALL_3_SHAKES_FAIL"),
                   ("Trainer blocks the ball", "BALL_TRAINER_BLOCK")]:
    battle("balls", "Failed catch", name, "B_BallThrow", f"ITEM_POKE_BALL | ({case} << 16)", sides=False, fast=case != "BALL_TRAINER_BLOCK")
battle("balls", "Failed catch", "Ghost dodges the ball", "B_BallThrow", "ITEM_POKE_BALL | (BALL_GHOST_DODGE << 16)", sides=False, type="BATTLE_TYPE_GHOST", foe="SPECIES_MAROWAK")
for ball in BALLS:
    if ball != "SAFARI":
        battle("balls", "Catch", ball_name(ball), "B_BallThrow", f"ITEM_{ball}_BALL | (BALL_3_SHAKES_SUCCESS << 16)", sides=False, fast=True)
battle("balls", "Catch", "Safari Ball", "B_BallThrow", "ITEM_SAFARI_BALL | (BALL_3_SHAKES_SUCCESS << 16)", sides=False, type="BATTLE_TYPE_SAFARI", foe="SPECIES_CHANSEY", fast=True)
for ball in BALLS:
    battle("balls", "Send out", ball_name(ball), "B_SendOut", f"ITEM_{ball}_BALL", ready="B_SendOutSetup", fast=True)
battle("balls", "Send out", "Shiny Pokémon", "B_SendOut", "ITEM_POKE_BALL | (1 << 16)", ready="B_SendOutSetup", fast=True)
battle("balls", "Leave the battle", "Withdraw", "B_Withdraw")
battle("balls", "Leave the battle", "Faint", "B_Faint")

# --- Battle start --------------------------------------------------------------------

TRANSITIONS = [
    ("Slice", "SLICE", "Wild Pokémon, lower level than yours"),
    ("White bars", "WHITE_BARS_FADE", "Wild Pokémon, same level or higher"),
    ("Clockwise wipe", "CLOCKWISE_WIPE", "Wild Pokémon in a cave, lower level"),
    ("Grid squares", "GRID_SQUARES", "Wild Pokémon in a cave, same level or higher"),
    ("Blur", "BLUR", "Dark caves and legendary Pokémon"),
    ("Wave", "WAVE", "Wild Pokémon on water, lower level"),
    ("Ripple", "RIPPLE", "On water, same level or higher"),
    ("Poké Ball trail", "POKEBALLS_TRAIL", "Trainer, lower level than you"),
    ("Angled wipes", "ANGLED_WIPES", "Trainer, same level or higher"),
    ("Shuffle", "SHUFFLE", "Trainer in a cave, lower level"),
    ("Big Poké Ball", "BIG_POKEBALL", "Trainer in a cave, same level or higher"),
    ("Swirl", "SWIRL", "Trainer on water, lower level"),
    ("Spiral", "SPIRAL", ""),
]
for name, transition, note in TRANSITIONS:
    scene("battle-start", "Transitions", name, map="ROUTE1", at=(12, 12), begin="F_Transition", arg=f"B_TRANSITION_{transition}",
          done="Done_Transition", quiet=0, note=note, tag="" if note else "Unused", fast=True)
for name, room in [("Lorelei", "LORELEIS_ROOM"), ("Bruno", "BRUNOS_ROOM"), ("Agatha", "AGATHAS_ROOM"),
                   ("Lance", "LANCES_ROOM"), ("Blue", "CHAMPIONS_ROOM")]:
    scene("battle-start", "Elite Four transitions", name, map=f"POKEMON_LEAGUE_{room}", at=(6, 7), face="UP", init="I_League",
          begin="F_Transition", arg=f"B_TRANSITION_{name.upper()}", done="Done_Transition", quiet=0)

for name, terrain in [("Grass", "GRASS"), ("Long grass", "LONG_GRASS"), ("Sand", "SAND"), ("Underwater", "UNDERWATER"),
                      ("Sea", "WATER"), ("Pond", "POND"), ("Mountain", "MOUNTAIN"), ("Cave", "CAVE"),
                      ("Building", "BUILDING"), ("Plain", "PLAIN")]:
    unused = name in ("Long grass", "Underwater", "Mountain")
    scene("battle-start", "Intro by terrain", name, stage="blank", begin="N_BattleIntro", arg=f"BATTLE_TERRAIN_{terrain}",
          keys="mash:A", done="Done_BattleMenu", tag="Unused" if unused else "", fast=True)

FULL = "Whole start, from the map"
grass = dict(map="ROUTE1", at=(12, 12), keys="mash:A", done="Done_BattleMenu", fast=True)
scene("battle-start", FULL, "Wild Pokémon", begin="F_WildBattle", arg="SPECIES_RATTATA | (5 << 16)", **grass)
scene("battle-start", FULL, "Trainer", begin="F_TrainerBattle", arg="TRAINER_YOUNGSTER_BEN", **grass)
scene("battle-start", FULL, "Double battle", begin="F_TrainerBattle", arg="TRAINER_TWINS_ELI_ANNE", **grass)
scene("battle-start", FULL, "Gym Leader", map="PEWTER_CITY_GYM", at=(6, 6), face="UP", begin="F_TrainerBattle",
      arg="TRAINER_LEADER_BROCK", keys="mash:A", done="Done_BattleMenu", fast=True)
scene("battle-start", FULL, "Elite Four", map="POKEMON_LEAGUE_LORELEIS_ROOM", at=(6, 7), face="UP", init="I_League",
      begin="F_TrainerBattle", arg="TRAINER_ELITE_FOUR_LORELEI", keys="mash:A", done="Done_BattleMenu", fast=True)
scene("battle-start", FULL, "Champion", map="POKEMON_LEAGUE_CHAMPIONS_ROOM", at=(6, 9), face="UP", init="I_League",
      begin="F_TrainerBattle", arg="TRAINER_CHAMPION_FIRST_SQUIRTLE", keys="mash:A", done="Done_BattleMenu", fast=True)
scene("battle-start", FULL, "Legendary Pokémon", map="CERULEAN_CAVE_B1F", at=(7, 13), face="UP", begin="F_LegendaryBattle",
      arg="SPECIES_MEWTWO", keys="mash:A", done="Done_BattleMenu", fast=True)
scene("battle-start", FULL, "Safari Zone", map="SAFARI_ZONE_CENTER", at=(26, 28), face="UP", init="I_Safari", begin="F_WildBattle",
      arg="SPECIES_CHANSEY | (23 << 16)", keys="mash:A", done="Done_BattleMenu", fast=True)
scene("battle-start", FULL, "Unidentified ghost", map="POKEMON_TOWER_3F", at=(10, 10), init="I_NoScope", begin="F_WildBattle",
      arg="SPECIES_GASTLY | (15 << 16)", keys="mash:A", done="Done_BattleMenu", fast=True)
scene("battle-start", FULL, "Ghost unveiled by the Silph Scope", map="POKEMON_TOWER_6F", at=(11, 15), begin="F_MarowakBattle",
      keys="mash:A", done="Done_BattleMenu", fast=True)

# --- Battle end ----------------------------------------------------------------------

live = dict(map="ROUTE1", at=(12, 12), prep="mash:A", prep_done="Done_BattleMenu", done="Done_FieldFree")
scene("battle-end", "Wild battle", "Run away", ready="F_WildBattle", arg="SPECIES_RATTATA | (5 << 16)", keys="RIGHT wait:4 DOWN wait:4 mash:A", fast=True, **live)
scene("battle-end", "Wild battle", "Win", ready="F_WildBattle", arg="SPECIES_RATTATA | (5 << 16)", keys="mash:A", fast=True, **live)
scene("battle-end", "Wild battle", "Win and level up", init="I_AlmostLevel", ready="F_WildBattle", arg="SPECIES_CHANSEY | (40 << 16)",
      keys="mash:A", fast=True, **live)
scene("battle-end", "Wild battle", "Catch a new Pokémon", ready="F_WildBattle", arg="SPECIES_PIDGEY | (5 << 16)", init="I_MasterBall",
      keys="RIGHT wait:4 A wait:60 still RIGHT still RIGHT still A still A mash:B", note="With the Pokédex entry and the nickname question", fast=True, **live)
scene("battle-end", "Wild battle", "Pokémon flees", begin="B_FoeFlees", ready="F_WildBattle", arg="SPECIES_ABRA | (5 << 16)", keys="mash:A", fast=True, **live)
scene("battle-end", "Trainer battle", "Win", ready="F_TrainerBattle", arg="TRAINER_YOUNGSTER_BEN", begin="B_LastFoe", keys="mash:A", fast=True, **live)
scene("battle-end", "Trainer battle", "Beat a Gym Leader", map="PEWTER_CITY_GYM", at=(6, 6), face="UP", ready="F_TrainerBattle",
      arg="TRAINER_LEADER_BROCK", begin="B_LastFoe", keys="mash:A", prep="mash:A", prep_done="Done_BattleMenu", done="Done_FieldFree", fast=True)
scene("battle-end", "Defeat", "Lose and white out", init="I_LastBreath", ready="F_WildBattle", arg="SPECIES_ELECTRODE | (100 << 16)",
      keys="mash:A", fast=True, **live)
scene("battle-end", "Evolution", "Win and evolve", init="I_AboutToEvolve", ready="F_WildBattle", arg="SPECIES_CHANSEY | (40 << 16)",
      keys="mash:A", fast=True, **live)

# --- Menus ---------------------------------------------------------------------------

# Drawn in one go when the button is pressed, so there is no animation to shorten.
INSTANT = {
    "Start menu": ["Close", "Move the cursor"], "Save": ["Close"], "Pokédex": ["Entry to area map"], "Pokémon": ["Pick a Pokémon"],
    "Bag": ["Pick an item"], "PC": ["Turn off"], "Messages": ["Yes/No box"], "Naming screen": ["Type a letter"], "Help": ["Open", "Close"],
}


def menu(group, name, prep, keys, **more):
    instant = name in INSTANT.get(group, [])
    # The autosave note stays for as long as the save is being written.
    scene("menus", group, name, prep=prep, keys=keys, fast=not instant and group != "Autosave", tag="Instant" if instant else "", **more)


START = "START still"
menu("Start menu", "Open", "", "START")
menu("Start menu", "Close", START, "B")
menu("Start menu", "Move the cursor", START, "DOWN")
for number, (name, what) in enumerate([("Pokédex", "Pokédex"), ("Pokémon", "party"), ("Bag", "bag"), ("Trainer card", "card"),
                                       ("Save", "save screen"), ("Options", "options")]):
    down = f"DOWN*{number} wait:4 " if number else ""
    inside = f"{START} {down}A still"
    if name != "Save":
        menu(name, "Open", f"{START} {down}", "A", done="Done_LeftField")
        menu(name, "Close", inside, "B" if name != "Trainer card" else "B still B", done="Done_OnField")
    else:
        menu(name, "Open", f"{START} {down}", "A")
        menu(name, "Close", f"{START} {down}A still mash:A", "B", prep_done="Done_Waiting")
    if name == "Pokédex":
        menu(name, "Open a list", inside, "DOWN*2 wait:4 A")
        menu(name, "Open an entry", f"{inside} DOWN*2 wait:4 A still", "A")
        menu(name, "Entry to area map", f"{inside} DOWN*2 wait:4 A still A still", "A")
        menu(name, "Close an entry", f"{inside} DOWN*2 wait:4 A still A still", "B")
    if name == "Pokémon":
        menu(name, "Pick a Pokémon", inside, "A")
        menu(name, "Switch two Pokémon", f"{inside} A still DOWN wait:4 A still RIGHT still", "A")
        menu(name, "Open the summary", f"{inside} A still", "A")
        menu(name, "Summary: next page", f"{inside} A still A still", "RIGHT")
        menu(name, "Summary: previous page", f"{inside} A still A still RIGHT still", "LEFT")
        menu(name, "Summary: next Pokémon", f"{inside} A still A still", "DOWN")
        menu(name, "Close the summary", f"{inside} A still A still", "B")
    if name == "Bag":
        menu(name, "Next pocket", inside, "RIGHT")
        menu(name, "Previous pocket", f"{inside} RIGHT still", "LEFT")
        menu(name, "Pick an item", inside, "A")
    if name == "Trainer card":
        menu(name, "Flip the card", inside, "A")

for name, item in [("TM Case", "TM_CASE"), ("Berry Pouch", "BERRY_POUCH"), ("Town Map", "TOWN_MAP"), ("Fame Checker", "FAME_CHECKER"),
                   ("Teachy TV", "TEACHY_TV"), ("Fly map", "FLIGHT_PASS")]:
    # The Teachy TV's picture is never still.
    opened = dict(done="Done_FadedIn", quiet=0) if item == "TEACHY_TV" else dict(done="Done_LeftField")
    menu("Key items", f"Open the {name}", "", "SELECT", init="I_Item", arg=f"ITEM_{item}", **opened)
    menu("Key items", f"Close the {name}", "SELECT still", "B", init="I_Item", arg=f"ITEM_{item}", done="Done_OnField")
menu("Key items", "Town Map: pick a region", "SELECT still START still", "A", init="I_Item", arg="ITEM_TOWN_MAP")

center = dict(map="VIRIDIAN_CITY_POKEMON_CENTER_1F", at=(11, 2), face="UP")
pc = "A still A still"
menu("PC", "Turn on", "", "A", **center)
menu("PC", "Turn off", pc, "B", done="Done_FieldFree", **center)
storage_menu = f"{pc} A still A still A still DOWN*2 wait:4"
menu("PC", "Open Pokémon storage", storage_menu, "A", done="Done_LeftField", scrolls=True, **center)
storage = f"{storage_menu} A still"
menu("PC", "Next box", f"{storage} UP still", "RIGHT", scrolls=True, **center)
menu("PC", "Pick up a Pokémon", f"{storage} A still", "A", done="Done_PickedUp", quiet=0, **center)
menu("PC", "Close Pokémon storage", storage, "B still A", done="Done_OnField", scrolls=True, **center)

mart = dict(map="VIRIDIAN_CITY_MART", at=(4, 3), face="LEFT", init="I_Mart")
menu("Shop", "Open the buy menu", "A still", "A", done="Done_LeftField", **mart)
menu("Shop", "Pick an item", "A still A still", "A", **mart)
menu("Shop", "Close the buy menu", "A still A still", "B", done="Done_OnField", **mart)

menu("Messages", "Message box", "", "", begin="F_Message", quiet=30)
menu("Messages", "Yes/No box", "", "", begin="F_YesNo", quiet=30)
menu("Naming screen", "Open", "", "", begin="N_Naming", done="Done_LeftField")
menu("Naming screen", "Switch to lowercase", "wait:20 still", "SELECT", ready="N_Naming")
menu("Naming screen", "Type a letter", "wait:20 still", "A", ready="N_Naming")
menu("Naming screen", "Close", "wait:20 still A still START still", "A", ready="N_Naming", done="Done_OnField")
menu("Help", "Open", "", "L", quiet=20)
menu("Help", "Close", "L wait:60 A wait:60", "L", quiet=20)
menu("Autosave", "Autosave indicator", "", "", begin="F_Autosave", done="Done_Autosave", quiet=40)

# --- Map changes ---------------------------------------------------------------------

def warp(group, name, map, at, face, keys="", **more):
    scene("maps", group, name, map=map, at=at, face=face, keys=keys, done=more.pop("done", "Done_Warped"), fast=True, **more)


warp("Doors and stairs", "Enter a house", "PALLET_TOWN", (6, 8), "UP", "hold:UP:24")
warp("Doors and stairs", "Leave a house", "PALLET_TOWN_PLAYERS_HOUSE_1F", (4, 8), "DOWN", "hold:DOWN:24")
warp("Doors and stairs", "Enter an automatic door", "VIRIDIAN_CITY", (26, 27), "UP", "hold:UP:24")
warp("Doors and stairs", "Stairs up", "PALLET_TOWN_PLAYERS_HOUSE_1F", (9, 2), "RIGHT", "hold:RIGHT:40")
warp("Doors and stairs", "Stairs down", "PALLET_TOWN_PLAYERS_HOUSE_2F", (11, 2), "LEFT", "hold:LEFT:40")
warp("Doors and stairs", "Escalator up", "VIRIDIAN_CITY_POKEMON_CENTER_1F", (2, 6), "LEFT", "hold:LEFT:24")
warp("Doors and stairs", "Escalator down", "VIRIDIAN_CITY_POKEMON_CENTER_2F", (2, 6), "LEFT", "hold:LEFT:24")
scene("maps", "Doors and stairs", "Elevator ride", map="SILPH_CO_ELEVATOR", at=(2, 3), begin="F_Elevator", done="Done_Elevator", quiet=1, fast=True)

warp("Caves", "Enter a cave, first visit", "ROUTE4", (19, 6), "UP", "hold:UP:24")
warp("Caves", "Enter a cave, later visits", "ROUTE4", (19, 6), "UP", "hold:UP:24", init="I_VisitedCaves")
warp("Caves", "Leave a cave", "MT_MOON_1F", (18, 36), "DOWN", "hold:DOWN:32")
warp("Caves", "Ladder", "MT_MOON_1F", (6, 6), "LEFT", "hold:LEFT:24")
warp("Caves", "Fall through a hole", "SEAFOAM_ISLANDS_1F", (21, 9), "UP", "hold:UP:24")
warp("Caves", "Light up a dark cave", "ROCK_TUNNEL_1F", (17, 4), "DOWN", "SELECT wait:8 mash:A", init="I_Item", arg="ITEM_FLASHLIGHT", done="Done_FieldFree")

warp("Warps", "Warp tile", "SAFFRON_CITY_GYM", (18, 21), "UP", "hold:UP:24")
warp("Warps", "Fly", "VIRIDIAN_CITY", (26, 29), "DOWN", "A", prep="SELECT still", init="I_Item", arg="ITEM_FLIGHT_PASS")
warp("Warps", "Teleport", "ROUTE1", (12, 12), "DOWN", begin="F_FieldMove", arg="FLDEFF_USE_TELEPORT")
warp("Warps", "Dig", "MT_MOON_1F", (18, 34), "DOWN", begin="F_FieldMove", arg="FLDEFF_USE_DIG", ready="F_SetEscape")
warp("Warps", "Escape Rope", "MT_MOON_1F", (18, 34), "DOWN", begin="F_EscapeRope", ready="F_SetEscape")
warp("Warps", "White out", "ROUTE1", (12, 12), "DOWN", "mash:A", begin="F_WhiteOut")
warp("Warps", "Seagallop ferry", "VERMILION_CITY", (23, 32), "DOWN", begin="F_Ferry")

scene("maps", "Place names", "Name of the place", map="PALLET_TOWN", begin="F_MapName", quiet=8, done="Done_MapName", fast=True)
scene("maps", "Place names", "Walk into a route", map="PALLET_TOWN", at=(12, 1), face="UP", keys="hold:UP:48", done="Done_MapName", quiet=8, fast=True)

PREVIEWS = [
    ("Viridian Forest", "VIRIDIAN_FOREST", (29, 60)), ("Mt. Moon", "MT_MOON_1F", (18, 36)),
    ("Diglett's Cave", "DIGLETTS_CAVE_NORTH_ENTRANCE", None), ("Rock Tunnel", "ROCK_TUNNEL_1F", None),
    ("Pokémon Tower", "POKEMON_TOWER_1F", (11, 17)), ("Safari Zone", "SAFARI_ZONE_CENTER", (26, 28)),
    ("Seafoam Islands", "SEAFOAM_ISLANDS_1F", None), ("Pokémon Mansion", "POKEMON_MANSION_1F", None),
    ("Rocket Hideout", "ROCKET_HIDEOUT_B1F", None), ("Silph Co.", "SILPH_CO_1F", (8, 19)),
    ("Victory Road", "VICTORY_ROAD_1F", None), ("Cerulean Cave", "CERULEAN_CAVE_1F", None),
    ("Power Plant", "POWER_PLANT", None), ("Mt. Ember", "MT_EMBER_SUMMIT_PATH_1F", None),
    ("Rocket Warehouse", "FIVE_ISLAND_ROCKET_WAREHOUSE", None), ("Dotted Hole", "SIX_ISLAND_DOTTED_HOLE_1F", None),
    ("Berry Forest", "THREE_ISLAND_BERRY_FOREST", None), ("Icefall Cave", "FOUR_ISLAND_ICEFALL_CAVE_ENTRANCE", None),
    ("Lost Cave", "FIVE_ISLAND_LOST_CAVE_ENTRANCE", None), ("Altering Cave", "SIX_ISLAND_ALTERING_CAVE", None),
    ("Pattern Bush", "SIX_ISLAND_PATTERN_BUSH", None),
] + [(f"{chamber.title()} Chamber", f"SEVEN_ISLAND_TANOBY_RUINS_{chamber}_CHAMBER", None)
     for chamber in ["MONEAN", "LIPTOO", "WEEPTH", "DILFORD", "SCUFIB", "RIXY", "VIAPOIS"]]
for name, place, at in PREVIEWS:
    # Without a position, build_rom.py uses the map's own way in.
    scene("maps", "First look at a place", name, map="PALLET_TOWN", begin="F_EnterPlace",
          arg=("place", place, at), done="Done_Warped", fast=True)

# --- Field effects -------------------------------------------------------------------

def field(group, name, map="ROUTE1", at=(12, 12), **more):
    scene("field", group, name, map=map, at=at, **more)


for name, emote in [("Exclamation mark", "EXCLAMATION_MARK"), ("Double exclamation mark", "DOUBLE_EXCL_MARK"),
                    ("Question mark", "QUESTION_MARK"), ("X", "X"), ("Smile", "SMILEY_FACE")]:
    field("Emotes", name, map="PALLET_TOWN", at=(9, 10), begin="F_Emote", arg=f"FLDEFF_{emote}_ICON", done="Done_Effect")
field("Emotes", "Trainer spots you", map="ROUTE3", at=(35, 8), face="UP", keys="hold:UP:40", done="Done_Message", quiet=0)

field("Walking", "Tall grass", at=(16, 6), face="RIGHT", keys="hold:RIGHT:60", init="I_NoWild")
field("Walking", "Jump down a ledge", at=(5, 4), keys="hold:DOWN:24")
field("Walking", "Jump into tall grass", at=(12, 12), begin="F_FieldEffectHere", arg="FLDEFF_JUMP_TALL_GRASS")
field("Walking", "Footprints in sand", map="ROUTE19", at=(10, 2), face="RIGHT", keys="hold:RIGHT:60")
field("Walking", "Splashes in shallow water", map="FIVE_ISLAND_MEMORIAL_PILLAR", at=(7, 9), face="UP", keys="hold:UP:40 wait:16", quiet=0)
field("Walking", "Puddle ripples", map="FOUR_ISLAND", at=(11, 6), face="RIGHT", keys="hold:RIGHT:50", init="I_NoWild")
field("Walking", "Reflection in water", map="VIRIDIAN_CITY", at=(13, 25), face="DOWN", keys="hold:LEFT:30")
field("Walking", "Hot spring", map="ONE_ISLAND_KINDLE_ROAD_EMBER_SPA", at=(5, 6), face="RIGHT", keys="hold:RIGHT:40")
field("Walking", "Spin tiles", map="ROCKET_HIDEOUT_B2F", at=(4, 4), face="LEFT", keys="hold:LEFT:20", done="Done_FieldFree", quiet=24)
field("Walking", "Cracking ice", map="FOUR_ISLAND_ICEFALL_CAVE_1F", at=(8, 10), face="UP", keys="hold:UP:40")
field("Walking", "Poison hurts on the map", begin="F_Poison", done="Done_Poison", quiet=0)

field("Bike and water", "Get on the bike", keys="SELECT", init="I_Item", arg="ITEM_BICYCLE")
field("Bike and water", "Bike tracks in sand", map="ROUTE19", at=(8, 2), face="RIGHT", init="I_Item", arg="ITEM_BICYCLE", prep="SELECT still", keys="hold:RIGHT:40")
field("Bike and water", "Start surfing", map="PALLET_TOWN", at=(8, 16), face="DOWN", keys="A wait:20 mash:A", done="Done_FieldFree", quiet=0)
field("Bike and water", "Stop surfing", map="PALLET_TOWN", at=(8, 17), face="UP", keys="hold:UP:24", done="Done_FieldFree")
field("Bike and water", "Climb a waterfall", map="FOUR_ISLAND_ICEFALL_CAVE_ENTRANCE", at=(17, 21), face="UP", keys="A wait:20 mash:A", done="Done_FieldFree", quiet=0)
field("Bike and water", "Fish", map="PALLET_TOWN", at=(8, 16), face="DOWN", keys="SELECT wait:20 mash:A", init="I_Item", arg="ITEM_OLD_ROD", done="Done_LeftField", quiet=0, note="With a bite, until the battle starts")

field("Field moves", "Cut a tree", map="VIRIDIAN_CITY", at=(11, 23), face="DOWN", keys="A wait:20 mash:A", done="Done_FieldFree")
field("Field moves", "Cut grass", at=(18, 7), keys="SELECT", init="I_Item", arg="ITEM_CHAINSAW", done="Done_FieldFree")
field("Field moves", "Smash a rock", map="CERULEAN_CAVE_1F", at=(7, 20), face="DOWN", keys="A wait:20 mash:A", done="Done_FieldFree", init="I_NoWild")
field("Field moves", "Get ready to push boulders", map="FUCHSIA_CITY_WARDENS_HOUSE", at=(10, 6), face="RIGHT", keys="A wait:20 mash:A", done="Done_FieldFree")
field("Field moves", "Push a boulder", map="FUCHSIA_CITY_WARDENS_HOUSE", at=(10, 6), face="RIGHT", ready="F_StrengthOn", keys="hold:RIGHT:40")
field("Field moves", "Pokémon shown outdoors", begin="F_FieldMove", arg="FLDEFF_FIELD_MOVE_SHOW_MON_INIT", fast=True)
field("Field moves", "Pokémon shown indoors", map="MT_MOON_1F", at=(18, 34), begin="F_FieldMove", arg="FLDEFF_FIELD_MOVE_SHOW_MON_INIT", fast=True)
field("Field moves", "Sweet Scent", begin="F_FieldMove", arg="FLDEFF_SWEET_SCENT", init="I_NoWild", keys="wait:180 mash:A", done="Done_FieldFree", fast=True)

field("Items and machines", "Heal at the Pokémon Center", map="VIRIDIAN_CITY_POKEMON_CENTER_1F", at=(7, 4), face="UP", begin="F_FieldEffect", arg="FLDEFF_POKECENTER_HEAL", done="Done_Effect", fast=True)
field("Items and machines", "Hall of Fame machine", map="POKEMON_LEAGUE_HALL_OF_FAME", at=(5, 4), face="UP", init="I_League", begin="F_FieldEffect", arg="FLDEFF_HALL_OF_FAME_RECORD", done="Done_Effect")
field("Items and machines", "Itemfinder", map="ROUTE4", at=(7, 5), keys="SELECT still mash:A", init="I_Item", arg="ITEM_ITEMFINDER", done="Done_FieldFree")
field("Items and machines", "Vs. Seeker", map="ROUTE3", at=(38, 11), keys="SELECT still mash:A", init="I_VsSeeker", arg="ITEM_VS_SEEKER", done="Done_FieldFree")
field("Items and machines", "Camera flash", begin="F_FieldEffect", arg="FLDEFF_PHOTO_FLASH")
field("Items and machines", "Bill's teleporter", map="ROUTE25_SEA_COTTAGE", at=(4, 6), face="UP", begin="F_Teleporter", keys="wait:20 mash:A", done="Done_FieldFree")

field("Ground and rocks", "Earthquake", map="MT_MOON_1F", at=(18, 34), begin="F_Quake")
field("Ground and rocks", "Birth Island rock moves", map="BIRTH_ISLAND_EXTERIOR", at=(15, 14), face="UP", begin="F_DeoxysMove")
field("Ground and rocks", "Birth Island rock shatters", map="BIRTH_ISLAND_EXTERIOR", at=(15, 14), face="UP", begin="F_DeoxysBreak")
field("Ground and rocks", "Elite Four room lights", map="POKEMON_LEAGUE_LORELEIS_ROOM", at=(6, 7), face="UP", init="I_League", loop=True)
field("Ground and rocks", "Champion's room lights", map="POKEMON_LEAGUE_CHAMPIONS_ROOM", at=(6, 10), face="UP", init="I_League", loop=True)

for name, effect in [("Jump into long grass", "JUMP_LONG_GRASS"), ("Small splash", "JUMP_SMALL_SPLASH"),
                     ("Big splash", "JUMP_BIG_SPLASH"),
                     ("Bubbles", "BUBBLES"), ("Sparkle", "SPARKLE"), ("Ash puff", "POP_OUT_OF_ASH")]:
    field("Left over in the code", name, map="PALLET_TOWN", at=(9, 10), begin="F_FieldEffectHere", arg=f"FLDEFF_{effect}", tag="Unused")

# --- Weather and scenery -------------------------------------------------------------

for name, kind, used in [("Fog", "FOG_HORIZONTAL", 1), ("Shade", "SHADE", 1), ("Clouds", "SUNNY_CLOUDS", 0), ("Rain", "RAIN", 0),
                         ("Thunderstorm", "RAIN_THUNDERSTORM", 0), ("Downpour", "DOWNPOUR", 0), ("Snow", "SNOW", 0),
                         ("Sandstorm", "SANDSTORM", 0), ("Volcanic ash", "VOLCANIC_ASH", 0), ("Diagonal fog", "FOG_DIAGONAL", 0),
                         ("Bubbles", "UNDERWATER_BUBBLES", 0)]:
    scene("weather", "Weather", name, map="ROUTE1", at=(12, 12), begin="F_Weather", arg=f"WEATHER_{kind}", loop=True, tag="" if used else "Unused")

for name, map, at in [("Flowers", "PALLET_TOWN", (9, 12)), ("Sea and shore", "ROUTE21_NORTH", (16, 24)), ("Pond", "VIRIDIAN_CITY", (13, 24)),
                      ("Celadon City fountain", "CELADON_CITY", (29, 19)), ("Silph Co. fountain", "SILPH_CO_1F", (15, 14)),
                      ("Mt. Ember steam", "MT_EMBER_EXTERIOR", (22, 38)), ("Vermilion Gym door", "VERMILION_CITY_GYM", (5, 9)),
                      ("Celadon Gym flowers", "CELADON_CITY_GYM", (6, 7))]:
    scene("weather", "Moving scenery", name, map=map, at=at, init="I_TrainersBeaten", loop=True)

# --- Full-screen scenes --------------------------------------------------------------

scene("scenes", "Starting the game", "Copyright, Game Freak and intro", stage="blank", begin="N_Intro", done="Done_Title")
scene("scenes", "Starting the game", "Title screen", stage="blank", begin="N_Title", loop=True)
scene("scenes", "Starting the game", "New game and Oak's speech", stage="blank", begin="N_OakSpeech", keys="mash:A", loop=True)
scene("scenes", "Pokémon", "Evolution", begin="N_Evolution", arg="SPECIES_CHARMELEON", keys="mash:A", done="Done_RoundTrip", fast=True)
scene("scenes", "Pokémon", "Evolution stopped with B", begin="N_Evolution", arg="SPECIES_CHARMELEON", keys="wait:300 mash:B", done="Done_RoundTrip", fast=True)
scene("scenes", "Pokémon", "Egg hatches", begin="N_EggHatch", keys="mash:B", done="Done_RoundTrip", fast=True)
scene("scenes", "Pokémon", "In-game trade", begin="N_Trade", keys="mash:A", done="Done_RoundTrip", fast=True)
scene("scenes", "Pokémon", "Rare Candy", begin="N_UseItem", arg="ITEM_RARE_CANDY", keys="used mash:A", done="Done_RoundTrip", fast=True)
scene("scenes", "Pokémon", "Evolution stone", begin="N_UseItem", arg="ITEM_FIRE_STONE", keys="used mash:A", done="Done_RoundTrip", fast=True)
scene("scenes", "Pokémon", "Learn a TM", begin="N_UseItem", arg="ITEM_TM01", keys="mash:A", done="Done_RoundTrip", fast=True)
scene("scenes", "Pokémon", "Learn a TM over another move", begin="N_TMOverMove", arg="ITEM_TM01", keys="mash:A", done="Done_RoundTrip", fast=True)
scene("scenes", "Pokémon League", "Hall of Fame", stage="blank", begin="N_HallOfFame", quiet=120, fast=True)
scene("scenes", "Pokémon League", "Last scene and credits", map="POKEMON_LEAGUE_HALL_OF_FAME", at=(5, 6), init="I_League", begin="N_Credits", loop=True)
scene("scenes", "Travel", "S.S. Anne leaves", map="SSANNE_EXTERIOR", at=(32, 14), begin="F_SSAnne", done="Done_Warped", fast=True)
scene("scenes", "Game Corner", "Slot machine opens", map="CELADON_CITY_GAME_CORNER", at=(9, 11), init="I_Coins", begin="N_Slots", done="Done_LeftField", fast=True)
scene("scenes", "Game Corner", "Slot machine spin", map="CELADON_CITY_GAME_CORNER", at=(9, 11), init="I_Coins", ready="N_Slots", prep="wait:20 still",
      keys="DOWN wait:15 DOWN wait:15 DOWN wait:90 A wait:50 A wait:50 A", quiet=30)
scene("scenes", "Other", "Diploma", begin="N_Diploma", done="Done_LeftField", fast=True)
