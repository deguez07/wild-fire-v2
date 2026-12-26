#!/usr/bin/env python3
"""Lists the scripts of data/battle_anim_scripts_fast.inc in src/data/battle_anim_fast.h,
which is what makes the game use them. Run it after adding or removing one. Changing one
that's already listed doesn't need it.

A fast script is called like the original plus _Fast: Move_LICK_Fast, Status_Burn_Fast,
General_StatsChange_Fast, Special_LevelUp_Fast. Moves have had their table from the start.
The first time one of the others is made, src/battle_anim.c also has to learn to look in
its table: see reference/other-animations.md.
"""
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[4]
HEADER = REPO / "src/data/battle_anim_fast.h"
# Prefix -> (original table, fast table)
TABLES = {
    "Move": ("gBattleAnims_Moves", "sBattleAnims_MovesFast"),
    "Status": ("gBattleAnims_StatusConditions", "sBattleAnims_StatusFast"),
    "General": ("gBattleAnims_General", "sBattleAnims_GeneralFast"),
    "Special": ("gBattleAnims_Special", "sBattleAnims_SpecialFast"),
}


def places(table):
    """Label -> the constant of its place in the original table, in order."""
    script = (REPO / "data/battle_anim_scripts.s").read_text()
    lines = re.search(rf"^{table}::\n((?:\s+\.4byte .*\n)+)", script, re.M).group(1)
    return dict(re.findall(r"\.4byte (\w+)[ \t]*@ (\w+)", lines)), len(lines.splitlines())


def moves():
    text = (REPO / "include/constants/moves.h").read_text()
    return {f"Move_{name}": f"MOVE_{name}" for name, _ in
            sorted(re.findall(r"^#define MOVE_(\w+)\s+(\d+)", text, re.M), key=lambda move: int(move[1]))}


def main():
    found = re.findall(r"^(\w+)_Fast::", (REPO / "data/battle_anim_scripts_fast.inc").read_text(), re.M)
    if twice := {label for label in found if found.count(label) > 1}:
        sys.exit(f"Written twice: {', '.join(twice)}")
    text = HEADER.read_text()
    known = set(re.findall(r"= (\w+)_Fast,", text))
    out = [text[:text.index("extern const u8")]]
    counts = []
    for prefix, (original, table) in TABLES.items():
        labels = [label for label in found if label.startswith(prefix + "_")]
        if not labels and prefix != "Move":
            continue
        constants, size = (moves(), "MOVES_COUNT") if prefix == "Move" else places(original)
        if unknown := set(labels) - set(constants):
            sys.exit(f"No original called {', '.join(sorted(unknown))}")
        labels = [label for label in constants if label in labels]
        width = max(len(constants[label]) for label in labels) + 2
        out.append("".join(f"extern const u8 {label}_Fast[];\n" for label in labels)
                   + f"\nstatic const u8 *const {table}[{size}] =\n{{\n"
                   + "".join(f"    {f'[{constants[label]}]':<{width}} = {label}_Fast,\n" for label in labels) + "};\n")
        counts.append(f"{len(labels)} {prefix}")
        if table not in (REPO / "src/battle_anim.c").read_text():
            print(f"src/battle_anim.c doesn't use {table} yet: see reference/other-animations.md")
    new = out[0] + "\n".join(out[1:])
    if new != text:
        HEADER.write_text(new)
    now = set(found)
    print(f"{', '.join(counts)}. Added: {', '.join(sorted(now - known)) or 'none'}. Removed: {', '.join(sorted(known - now)) or 'none'}.")


if __name__ == "__main__":
    main()
