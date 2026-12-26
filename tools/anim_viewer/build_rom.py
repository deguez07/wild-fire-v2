#!/usr/bin/env python3
"""Builds the viewer ROM from a patched copy of the game source.

The copy lives in tools/anim_viewer/build/source. The real source tree is only
read, never written. Run it again after changing the game to refresh the viewer.
"""
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

from scenes import CATEGORIES, SCENES

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
COPY = HERE / "build" / "source"
OUTPUT = HERE / "public" / "anim_viewer.gba"
MOVE_LIST = HERE / "public" / "moves.json"
SCENE_LIST = HERE / "public" / "scenes.json"

# (file, text that must appear exactly once, replacement)
PATCHES = [
    ("src/main.c",
     "    SetMainCallback2(CB2_InitCopyrightScreenAfterBootup);\n",
     "    SetMainCallback2(CB2_AnimViewerBoot);\n"),
    ("src/main.c",
     "extern u32 intr_main[];\n",
     "extern u32 intr_main[];\nextern void CB2_AnimViewerBoot(void);\nextern void AnimViewer_Tick(void);\n"),
    ("src/main.c",
     "    for (;;)\n    {\n        ReadKeys();\n",
     "    for (;;)\n    {\n        ReadKeys();\n        AnimViewer_Tick();\n"),
    # Counts what is drawn, to tell when a screen has stopped changing.
    ("src/dma3_manager.c",
     "s16 RequestDma3Copy(const void *src, void *dest, u16 size, u8 mode)\n{\n    int cursor;\n    int var = 0;\n",
     "extern u32 gViewerDrawCount;\n\ns16 RequestDma3Copy(const void *src, void *dest, u16 size, u8 mode)\n{\n    int cursor;\n    int var = 0;\n\n    gViewerDrawCount++;\n"),
    ("src/dma3_manager.c",
     "s16 RequestDma3Fill(s32 value, void *dest, u16 size, u8 mode)\n{\n    int cursor;\n    int var = 0;\n",
     "s16 RequestDma3Fill(s32 value, void *dest, u16 size, u8 mode)\n{\n    int cursor;\n    int var = 0;\n\n    gViewerDrawCount++;\n"),
    # In a battle that didn't start from a map, the terrain can't be read from the player's tile.
    ("src/battle_main.c",
     '#include "constants/songs.h"\n',
     '#include "constants/songs.h"\n\nextern u8 gViewerTerrain;\n'),
    ("src/battle_main.c",
     "    gBattleTerrain = BattleSetup_GetTerrainId();\n\n    InitBattleBgsVideo();\n    LoadBattleTextboxAndBackground();\n    ResetSpriteData();\n    ResetTasks();\n    DrawBattleEntryBackground();\n    FreeAllSpritePalettes();\n    gReservedSpritePaletteCount = 4;\n    SetVBlankCallback(VBlankCB_Battle);\n    SetUpBattleVars();\n",
     "    gBattleTerrain = gViewerTerrain != 0xFF ? gViewerTerrain : BattleSetup_GetTerrainId();\n\n    InitBattleBgsVideo();\n    LoadBattleTextboxAndBackground();\n    ResetSpriteData();\n    ResetTasks();\n    DrawBattleEntryBackground();\n    FreeAllSpritePalettes();\n    gReservedSpritePaletteCount = 4;\n    SetVBlankCallback(VBlankCB_Battle);\n    SetUpBattleVars();\n"),
    ("src/battle_anim.c",
     '#include "data/battle_anim.h"\n',
     '#include "data/battle_anim.h"\n\nstatic void AnimViewer_OnLaunch(void);\nstatic void AnimViewer_OnEndCommand(void);\nstatic void AnimViewer_OnFinished(void);\n'),
    ("src/battle_anim.c",
     "    gAnimScriptCallback = RunAnimScriptCommand;\n\n    for (i = 0; i < ANIM_SPRITE_INDEX_COUNT; i++)\n",
     "    gAnimScriptCallback = RunAnimScriptCommand;\n    AnimViewer_OnLaunch();\n\n    for (i = 0; i < ANIM_SPRITE_INDEX_COUNT; i++)\n"),
    ("src/battle_anim.c",
     "    // Keep waiting as long as there are animations to be done.\n",
     "    AnimViewer_OnEndCommand();\n\n    // Keep waiting as long as there are animations to be done.\n"),
    ("src/battle_anim.c",
     "        gAnimScriptActive = FALSE;\n    }\n}\n\nstatic void Cmd_playse(void)\n",
     "        gAnimScriptActive = FALSE;\n        AnimViewer_OnFinished();\n    }\n}\n\nstatic void Cmd_playse(void)\n"),
    # Half the casts get no bite, and the fishing scene would wait forever for its battle.
    ("src/field_player_avatar.c",
     "    if (!DoesCurrentMapHaveFishingMons() || Random() & 1)\n",
     "    if (!DoesCurrentMapHaveFishingMons() || Random() & 0)\n"),
]

# Functions the scenes call that are private to their file: (file, name)
EXPOSED = [
    ("src/overworld.c", "CB2_Overworld"),
    ("src/title_screen.c", "CB2_TitleScreenRun"),
    ("src/battle_main.c", "RunTurnActionsFunctions"),
    ("src/battle_setup.c", "DoTrainerBattle"),
    ("src/hall_of_fame.c", "SetWarpsToRollCredits"),
    ("src/battle_setup.c", "CB2_EndWildBattle"),
]


def words(name):
    """SetUpAgain -> Set Up Again"""
    return re.sub(r"(?<=[a-z0-9])(?=[A-Z])", " ", name)


def list_moves():
    """Every move, with one entry per animation the game picks by turn or hit."""
    numbers = dict(re.findall(r"^#define (MOVE_\w+)\s+(\d+)$", (REPO / "include/constants/moves.h").read_text(), re.M))
    names = dict(re.findall(r'\[(MOVE_\w+)\]\s*=\s*_\("([^"]*)"\)', (REPO / "src/data/text/move_names.h").read_text()))
    script = (REPO / "data/battle_anim_scripts.s").read_text()
    table = re.search(r"^gBattleAnims_Moves::\n((?:\s+\.4byte .*\n)+)", script, re.M).group(1)
    labels = re.findall(r"\.4byte (\w+)", table)

    fast = set(re.findall(r"\[(MOVE_\w+)\]\s*=\s*Move_\w+_Fast\b", (REPO / "src/data/battle_anim_fast.h").read_text()))

    entries = []
    for constant, name in names.items():
        number = int(numbers[constant])
        if number == 0:
            continue
        # Up to the next label.
        body = re.search(rf"^{labels[number]}:+.*\n((?:[ \t].*\n|\n)*)", script, re.M).group(1)
        both = re.search(r"choosetwoturnanim (\w+), (\w+)", body)
        by_turn = re.findall(r"jumpifmoveturn (\d+), (\w+)", body)
        if both:
            turns = {0: both.group(1), 1: both.group(2)}
        elif by_turn:
            turns = {int(turn): label for turn, label in by_turn}
            # Falling through is the remaining hit (Triple Kick) or level (Spit Up).
            turns[max(turns) + 1 if 0 in turns else min(turns) - 1] = "Normal"
        else:
            turns = {0: ""}
        prefix = constant.removeprefix("MOVE_").title().replace("_", "")
        for turn, label in sorted(turns.items()):
            entries.append({"move": number, "turn": turn, "name": name.title(),
                            "part": words(label.removeprefix(prefix)), "fast": constant in fast})

    missing = set(range(1, len(labels) - 1)) - {entry["move"] for entry in entries}
    if missing:
        sys.exit(f"These moves have an animation but no name was found: {sorted(missing)}")
    return sorted(entries, key=lambda entry: (entry["move"], entry["turn"]))


KEYS = {"A": 1, "B": 2, "SELECT": 4, "START": 8, "RIGHT": 16, "LEFT": 32, "UP": 64, "DOWN": 128, "R": 256, "L": 512}


def button_script(text):
    """The words of scenes.py's buttons -> the numbers of rom/scenes.inc.c"""
    out = []
    for word in text.split():
        name, _, value = word.partition(":")
        if name == "still":
            out.append("KEYS_STILL")
        elif name == "used":
            out.append("KEYS_USED")
        elif name == "wait":
            out += ["KEYS_WAIT", value]
        elif name == "mash":
            out.append(f"KEYS_MASH | {KEYS[value]}")
        elif name == "hold":
            key, frames = value.split(":")
            out += [f"KEYS_HOLD | {KEYS[key]}", frames]
        else:
            key, _, times = name.partition("*")
            out += [f"KEYS_PRESS({KEYS[key]})"] * int(times or 1)
    return ", ".join(out + ["KEYS_END"])


def load_maps():
    maps = {}
    for path in (REPO / "data/maps").glob("*/map.json"):
        data = json.loads(path.read_text())
        maps[data["id"].removeprefix("MAP_")] = data
    return maps


def make_scenes():
    """The C table for the ROM, and the list for the page."""
    maps = load_maps()
    lines = ["// Made by build_rom.py from scenes.py.", "static const u16 sNoKeys[] = {KEYS_END};"]
    rows = []
    listed = []
    ids = set()
    for number, scene in enumerate(SCENES, 1):
        where = f"{scene['category']}: {scene['group']} / {scene['name']}"
        if scene["map"] not in maps:
            sys.exit(f"scenes.py, {where}: there is no map {scene['map']}.")
        arg = scene["arg"]
        if isinstance(arg, tuple):  # a place to enter
            _, place, at = arg
            if place not in maps:
                sys.exit(f"scenes.py, {where}: there is no map {place}.")
            if at is None:
                # The first way in from another place.
                warps = maps[place]["warp_events"]
                section = maps[place]["region_map_section"]
                outside = [w for w in warps if maps.get(w["dest_map"].removeprefix("MAP_"), {}).get("region_map_section") != section]
                at = ((outside or warps)[0]["x"], (outside or warps)[0]["y"])
            arg = f"MAP_GROUP(MAP_{place}) | (MAP_NUM(MAP_{place}) << 8) | ({at[0]} << 16) | ({at[1]} << 24)"
        for part in ("prep", "keys"):
            if scene[part]:
                lines.append(f"static const u16 sKeys_{number}_{part}[] = {{{button_script(scene[part])}}};")
        keys = {part: f"sKeys_{number}_{part}" if scene[part] else "sNoKeys" for part in ("prep", "keys")}
        extra = scene["battle"]
        fields = [f"STAGE_{scene['stage'].upper()}", f"MAP_GROUP(MAP_{scene['map']})", f"MAP_NUM(MAP_{scene['map']})",
                  *map(str, scene["at"]), {"DOWN": "DIR_SOUTH", "UP": "DIR_NORTH", "LEFT": "DIR_WEST", "RIGHT": "DIR_EAST"}[scene["face"]],
                  str(scene["quiet"]), str(int(scene["loop"])), str(int(scene["scrolls"])), extra.get("player", "0"), extra.get("foe", "0"), extra.get("type", "0"),
                  str(arg), scene["init"] or "NULL", scene["ready"] or "NULL", keys["prep"], scene["prep_done"] or "NULL",
                  scene["begin"] or "NULL", keys["keys"], scene["done"] or "NULL"]
        rows.append(f"    [{number}] = {{{', '.join(fields)}}},")

        slug = "-".join(re.findall(r"[a-z0-9]+", f"{scene['group']} {scene['name']}".lower().replace("é", "e")))
        key = f"{scene['category']}/{slug}"
        if key in ids:
            sys.exit(f"scenes.py: two scenes are called {where}.")
        ids.add(key)
        listed.append({"key": key, "scene": number, **{k: scene[k] for k in ("category", "group", "name", "loop", "sides", "tag", "note", "fast")}})
    table = "\n".join([*lines, "static const struct ViewerScene sViewerScenes[] =", "{", *rows, "};", ""])
    categories = [{"id": i, "name": name, "about": about, "until": until} for i, name, about, until in CATEGORIES]
    return table, {"categories": categories, "scenes": listed}


def main():
    COPY.mkdir(parents=True, exist_ok=True)
    # Excluded paths also survive --delete, which keeps the copy's own object
    # files, so later builds only recompile what changed.
    excludes = ["/.git", "/build", "/build-expansion", "/rom-tests", "/documentation",
                "/tools/anim_viewer", "/*.gba", "/*.elf", "/*.map", "/*.sym", "/*.sav"]
    subprocess.run(["rsync", "-a", "--delete", *(f"--exclude={e}" for e in excludes),
                    f"{REPO}/", f"{COPY}/"], check=True)

    for name, old, new in PATCHES:
        path = COPY / name
        text = path.read_text()
        if text.count(old) != 1:
            sys.exit(f"{name}: expected this text exactly once, found {text.count(old)}.\n"
                     f"The game source changed; update PATCHES in build_rom.py.\n\n{old}")
        path.write_text(text.replace(old, new))

    for name, function in EXPOSED:
        path = COPY / name
        text, count = re.subn(rf"^static (?=\w+ {function}\()", "", path.read_text(), flags=re.M)
        if count == 0:
            sys.exit(f"{name}: found no static function {function}. Update EXPOSED in build_rom.py.")
        path.write_text(text)

    table, page_scenes = make_scenes()
    (COPY / "src/scenes_table.inc.c").write_text(table)
    battle_anim = COPY / "src/battle_anim.c"
    battle_anim.write_text("\n".join([battle_anim.read_text(), (HERE / "rom/anim_viewer.inc.c").read_text(),
                                     (HERE / "rom/scenes.inc.c").read_text()]))

    subprocess.run(["make", f"-j{os.cpu_count()}"], cwd=COPY, check=True)
    OUTPUT.parent.mkdir(exist_ok=True)
    shutil.copyfile(COPY / "pokefirered.gba", OUTPUT)
    moves = list_moves()
    MOVE_LIST.write_text(json.dumps(moves))
    SCENE_LIST.write_text(json.dumps(page_scenes))
    print(f"Viewer ROM: {OUTPUT} ({len(moves)} moves, {len(page_scenes['scenes'])} other animations)")


if __name__ == "__main__":
    main()
