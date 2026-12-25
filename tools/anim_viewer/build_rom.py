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

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
COPY = HERE / "build" / "source"
OUTPUT = HERE / "public" / "anim_viewer.gba"
MOVE_LIST = HERE / "public" / "moves.json"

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
    # No map is on screen, so the terrain can't be read from the player's tile.
    ("src/battle_main.c",
     "    gBattleTerrain = BattleSetup_GetTerrainId();\n\n    InitBattleBgsVideo();\n    LoadBattleTextboxAndBackground();\n    ResetSpriteData();\n    ResetTasks();\n    DrawBattleEntryBackground();\n    FreeAllSpritePalettes();\n    gReservedSpritePaletteCount = 4;\n    SetVBlankCallback(VBlankCB_Battle);\n    SetUpBattleVars();\n",
     "    gBattleTerrain = BATTLE_TERRAIN_GRASS;\n\n    InitBattleBgsVideo();\n    LoadBattleTextboxAndBackground();\n    ResetSpriteData();\n    ResetTasks();\n    DrawBattleEntryBackground();\n    FreeAllSpritePalettes();\n    gReservedSpritePaletteCount = 4;\n    SetVBlankCallback(VBlankCB_Battle);\n    SetUpBattleVars();\n"),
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

    battle_anim = COPY / "src/battle_anim.c"
    battle_anim.write_text(battle_anim.read_text() + "\n" + (HERE / "rom/anim_viewer.inc.c").read_text())

    subprocess.run(["make", f"-j{os.cpu_count()}"], cwd=COPY, check=True)
    OUTPUT.parent.mkdir(exist_ok=True)
    shutil.copyfile(COPY / "pokefirered.gba", OUTPUT)
    moves = list_moves()
    MOVE_LIST.write_text(json.dumps(moves))
    print(f"Viewer ROM: {OUTPUT} ({len(moves)} animations)")


if __name__ == "__main__":
    main()
