#!/usr/bin/env python3
"""Check trainer teams against the rules of the trainer-teams skill.

Usage (from the repo root):
    python3 .claude/skills/trainer-teams/scripts/check_trainer_teams.py TRAINER_HIKER_LENNY TRAINER_PICNICKER_SOFIA ...
    python3 .claude/skills/trainer-teams/scripts/check_trainer_teams.py --learnset SPECIES_METAGROSS

ERROR lines break a rule and must be fixed (or the user explicitly overrode it).
WARN lines are worth a look but can be intentional.
Exit status is 1 when any ERROR was printed.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
POKEMON = ROOT / "src/data/pokemon"

LEGENDARIES = {
    "ARTICUNO", "ZAPDOS", "MOLTRES", "MEWTWO", "MEW",
    "RAIKOU", "ENTEI", "SUICUNE", "LUGIA", "HO_OH", "CELEBI",
    "REGIROCK", "REGICE", "REGISTEEL", "LATIAS", "LATIOS",
    "KYOGRE", "GROUDON", "RAYQUAZA", "JIRACHI", "DEOXYS",
}

STAT_NAMES = ["HP", "Atk", "Def", "Spe", "SpA", "SpD"]


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


# ---------------------------------------------------------------- learnsets

def load_level_up():
    pointers = dict(re.findall(r"\[SPECIES_(\w+)\]\s*=\s*(s\w+LevelUpLearnset)",
                               read("src/data/pokemon/level_up_learnset_pointers.h")))
    text = read("src/data/pokemon/level_up_learnsets.h")
    tables = {}
    for name, body in re.findall(r"(s\w+LevelUpLearnset)\[\]\s*=\s*\{(.*?)\};", text, re.S):
        tables[name] = [(int(lvl), "MOVE_" + mv)
                        for lvl, mv in re.findall(r"LEVEL_UP_MOVE\(\s*(\d+)\s*,\s*MOVE_(\w+)\s*\)", body)]
    return {sp: tables.get(tbl, []) for sp, tbl in pointers.items()}


def load_tmhm():
    text = read("src/data/pokemon/tmhm_learnsets.h")
    out = {}
    for sp, body in re.findall(r"\[SPECIES_(\w+)\]\s*=\s*TMHM_LEARNSET\((.*?)\)\s*,\s*\n", text, re.S):
        out[sp] = {"MOVE_" + m for m in re.findall(r"TMHM\((?:TM|HM)\d+_(\w+)\)", body)}
    return out


def load_tutor():
    text = read("src/data/pokemon/tutor_learnsets.h")
    out = {}
    for sp, body in re.findall(r"\[SPECIES_(\w+)\]\s*=\s*(TUTOR\(.*?)(?:,\s*\n|\n\s*\[)", text, re.S):
        out[sp] = {"MOVE_" + m for m in re.findall(r"TUTOR\(MOVE_(\w+)\)", body)}
    return out


def load_egg():
    text = strip_comments(read("src/data/pokemon/egg_moves.h"))
    out = {}
    for sp, body in re.findall(r"egg_moves\(\s*(\w+)\s*,(.*?)\)", text, re.S):
        out[sp] = {"MOVE_" + m for m in re.findall(r"MOVE_(\w+)", body)}
    return out


def load_evolutions():
    """prevo[species] = (pre-evolution, method, param)"""
    text = read("src/data/pokemon/evolution.h")
    prevo = {}
    src = None
    token = re.compile(r"\[SPECIES_(\w+)\]\s*=|\{\s*(EVO_\w+)\s*,\s*(\w+)\s*,\s*SPECIES_(\w+)\s*\}")
    for m in token.finditer(text):
        if m.group(1):
            src = m.group(1)
        elif src:
            prevo.setdefault(m.group(4), (src, m.group(2), m.group(3)))
    return prevo


def load_species_info():
    text = read("src/data/pokemon/species_info.h")
    info = {}
    for sp, body in re.findall(r"\[SPECIES_(\w+)\]\s*=\s*\{(.*?)\n    \},", text, re.S):
        ab = re.search(r"\.abilities\s*=\s*\{\s*(\w+)\s*,\s*(\w+)\s*\}", body)
        ty = re.search(r"\.types\s*=\s*\{\s*(\w+)\s*,\s*(\w+)\s*\}", body)
        info[sp] = {
            "abilities": [ab.group(1), ab.group(2)] if ab else [],
            "types": sorted({ty.group(1), ty.group(2)}) if ty else [],
        }
    return info


class Learnsets:
    def __init__(self):
        self.level_up = load_level_up()
        self.tmhm = load_tmhm()
        self.tutor = load_tutor()
        self.egg = load_egg()
        self.prevo = load_evolutions()

    def chain(self, species):
        """species followed by its pre-evolutions."""
        out = [species]
        while out[-1] in self.prevo and len(out) < 5:
            out.append(self.prevo[out[-1]][0])
        return out

    def sources(self, species, move, level):
        """Every way `species` at `level` can know `move`, as text."""
        found = []
        for sp in self.chain(species):
            tag = "" if sp == species else f" (as {sp})"
            for lvl, mv in self.level_up.get(sp, []):
                if mv == move:
                    found.append(f"level {lvl}{tag}" + (" [above team level]" if lvl > level else ""))
            if move in self.tmhm.get(sp, set()):
                found.append("TM/HM" + tag)
            if move in self.tutor.get(sp, set()):
                found.append("tutor" + tag)
            if move in self.egg.get(sp, set()):
                found.append("egg" + tag)
        return found

    def all_moves(self, species):
        moves = {}
        for sp in self.chain(species):
            tag = "" if sp == species else f" ({sp})"
            for lvl, mv in self.level_up.get(sp, []):
                moves.setdefault(mv, []).append(f"L{lvl}{tag}")
            for src, table in (("TM", self.tmhm), ("tutor", self.tutor), ("egg", self.egg)):
                for mv in table.get(sp, set()):
                    moves.setdefault(mv, []).append(src + tag)
        return moves

    def min_level(self, species):
        """Lowest level the species can plausibly be met at, from level evolutions."""
        lvl = 1
        for sp in self.chain(species)[:-1]:
            _, method, param = self.prevo[sp]
            if method == "EVO_LEVEL" or method.startswith("EVO_LEVEL_"):
                lvl = max(lvl, int(param))
        return lvl


# ---------------------------------------------------------------- trainers

def find_block(text, start):
    """Return the text between the brace at/after `start` and its match."""
    i = text.index("{", start)
    depth = 0
    for j in range(i, len(text)):
        if text[j] == "{":
            depth += 1
        elif text[j] == "}":
            depth -= 1
            if depth == 0:
                return text[i + 1:j]
    raise ValueError("unbalanced braces")


def split_entries(block):
    entries, depth, cur = [], 0, None
    for ch in block:
        if ch == "{":
            depth += 1
            if depth == 1:
                cur = []
                continue
        elif ch == "}":
            depth -= 1
            if depth == 0:
                entries.append("".join(cur))
                cur = None
                continue
        if cur is not None:
            cur.append(ch)
    return entries


def field(entry, name):
    m = re.search(r"\." + name + r"\s*=\s*(\{[^}]*\}|[^,\n]+)", entry)
    return m.group(1).strip() if m else None


def load_trainer(trainers_text, const):
    m = re.search(r"\[" + re.escape(const) + r"\]\s*=", trainers_text)
    if not m:
        return None
    body = find_block(trainers_text, m.end())
    get = lambda n: (re.search(r"\." + n + r"\s*=\s*([^\n]+?),?\s*\n", body) or [None, None])[1]
    party = re.search(r"\.party\s*=\s*(\w+)\((\w+)\)", body)
    return {
        "double": get("doubleBattle"),
        "ai": get("aiFlags"),
        "macro": party.group(1) if party else None,
        "party": party.group(2) if party else None,
    }


def load_party(parties_text, name):
    m = re.search(r"static const struct (\w+) " + re.escape(name) + r"\[\]\s*=", parties_text)
    if not m:
        return None, []
    return m.group(1), split_entries(find_block(parties_text, m.end()))


def battle_scripts(const):
    hits = []
    for path in list((ROOT / "data/maps").glob("*/scripts.inc")) + list((ROOT / "data/scripts").glob("*.inc")):
        for line in path.read_text(encoding="utf-8").splitlines():
            if re.search(r"\b" + re.escape(const) + r"\b", line) and "trainerbattle" in line:
                hits.append((path.relative_to(ROOT), line.strip().split()[0]))
    return hits


MACRO_FOR_STRUCT = {
    "TrainerMonNoItemDefaultMoves": "NO_ITEM_DEFAULT_MOVES",
    "TrainerMonNoItemCustomMoves": "NO_ITEM_CUSTOM_MOVES",
    "TrainerMonItemDefaultMoves": "ITEM_DEFAULT_MOVES",
    "TrainerMonItemCustomMoves": "ITEM_CUSTOM_MOVES",
}


def check_trainer(const, ls, info, trainers_text, parties_text):
    errors, warns = [], []
    print(f"\n== {const}")
    tr = load_trainer(trainers_text, const)
    if not tr:
        print("  ERROR: not found in src/data/trainers.h")
        return 1
    struct, entries = load_party(parties_text, tr["party"])
    print(f"  doubleBattle={tr['double']}  aiFlags={tr['ai']}  party={tr['macro']}({tr['party']})  struct={struct}")

    if struct and MACRO_FOR_STRUCT.get(struct) != tr["macro"]:
        errors.append(f"party struct {struct} needs .party = {MACRO_FOR_STRUCT.get(struct)}(...), not {tr['macro']}")
    if tr["double"] == "TRUE" and len(entries) < 2:
        errors.append("double battle with fewer than 2 Pokémon")

    scripts = battle_scripts(const)
    for path, macro in scripts:
        if macro == "trainerbattle_no_intro":
            continue  # scripted fight: single/double comes from the trainer's doubleBattle flag (battle_main.c)
        is_double = "double" in macro
        if (tr["double"] == "TRUE") != is_double:
            errors.append(f"{path} uses {macro} but doubleBattle = {tr['double']}")
    if not scripts:
        warns.append("no trainerbattle script found (check data/maps and data/scripts by hand)")

    # Rematch entries (TRAINER_X_2, _3, ...) must share the base trainer's team and battle setup.
    for n in range(2, 10):
        rc = f"{const}_{n}"
        if rc not in read("src/vs_seeker.c"):
            continue  # a distinct trainer that merely has a _N name (e.g. ROCKET_ADMIN_2), not a rematch
        rt = load_trainer(trainers_text, rc)
        if not rt:
            continue
        for key in ("party", "macro", "double", "ai"):
            if rt[key] != tr[key]:
                errors.append(f"rematch {rc} has {key}={rt[key]} but {const} has {tr[key]}")

    seen = set()
    for idx, e in enumerate(entries, 1):
        sp = (field(e, "species") or "?").replace("SPECIES_", "")
        lvl = int(field(e, "lvl") or 0)
        tag = f"#{idx} {sp} L{lvl}"
        if sp in seen:
            warns.append(f"{tag}: duplicate species in the team")
        seen.add(sp)
        if sp in LEGENDARIES:
            errors.append(f"{tag}: legendary/semi-legendary species")

        # EVs
        evs_raw = field(e, "evs")
        evs = [int(x) for x in re.findall(r"\d+", evs_raw)] if evs_raw else []
        evs += [0] * (6 - len(evs))
        if sum(evs) > 510:
            errors.append(f"{tag}: EV total {sum(evs)} > 510")
        if any(v > 255 for v in evs):
            errors.append(f"{tag}: an EV value is above 255")
        if sum(evs) == 0:
            warns.append(f"{tag}: no EVs set")
        elif sum(evs) < 500:
            warns.append(f"{tag}: only {sum(evs)}/510 EVs used")

        # IVs / Hidden Power
        iv = field(e, "iv")
        hp_type = field(e, "hiddenPowerType")
        moves = re.findall(r"MOVE_\w+", field(e, "moves") or "")
        if "MOVE_HIDDEN_POWER" in moves and not hp_type and iv != "TRAINER_IV_RANDOM":
            errors.append(f"{tag}: knows Hidden Power but has no .hiddenPowerType (or .iv = TRAINER_IV_RANDOM)")
        if hp_type and "MOVE_HIDDEN_POWER" not in moves:
            warns.append(f"{tag}: .hiddenPowerType set without Hidden Power")
        if not hp_type and iv not in ("255", "TRAINER_IV_RANDOM"):
            warns.append(f"{tag}: .iv = {iv} (255 = 31 in every stat)")

        # nature / ability / item
        if not field(e, "nature"):
            warns.append(f"{tag}: no .nature (it will be derived from the name hash)")
        ab_num = int(field(e, "abilityNum") or 0)
        abilities = info.get(sp, {}).get("abilities", [])
        if ab_num == 1 and (len(abilities) < 2 or abilities[1] == "ABILITY_NONE"):
            errors.append(f"{tag}: abilityNum = 1 but the species has one ability")
        ability = abilities[ab_num] if len(abilities) > ab_num else "?"
        item = field(e, "heldItem")
        if "Item" in (struct or "") and (not item or item == "ITEM_NONE"):
            warns.append(f"{tag}: no held item")

        # level vs evolution
        need = ls.min_level(sp)
        if lvl < need:
            warns.append(f"{tag}: below its evolution level ({need})")

        # moves
        if "CustomMoves" in (struct or ""):
            if len([m for m in moves if m != "MOVE_NONE"]) < 4:
                warns.append(f"{tag}: fewer than 4 moves")
            for mv in moves:
                if mv == "MOVE_NONE":
                    continue
                src = ls.sources(sp, mv, lvl)
                if not src and sp.endswith("SMEARGLE") and mv not in ("MOVE_SKETCH", "MOVE_STRUGGLE"):
                    src = ["Sketch"]  # Smeargle can Sketch any move
                if not src:
                    errors.append(f"{tag}: cannot learn {mv}")
                elif all("[above team level]" in s for s in src):
                    warns.append(f"{tag}: {mv} only by level-up above L{lvl} ({', '.join(src)})")
        print(f"  {tag:<24} {ability:<20} {item or '-':<22} EVs {'/'.join(map(str, evs))} ({sum(evs)})  {', '.join(moves)}"
              + (f"  HP={hp_type}" if hp_type else ""))

    for w in warns:
        print(f"  WARN: {w}")
    for err in errors:
        print(f"  ERROR: {err}")
    return 1 if errors else 0


def main(argv):
    if not argv:
        print(__doc__)
        return 2
    ls = Learnsets()
    if argv[0] == "--learnset":
        for sp in argv[1:]:
            sp = sp.replace("SPECIES_", "")
            print(f"== {sp} (chain: {' <- '.join(ls.chain(sp))})")
            for mv, srcs in sorted(ls.all_moves(sp).items()):
                print(f"  {mv:<24} {', '.join(sorted(set(srcs)))}")
        return 0
    info = load_species_info()
    trainers_text = strip_comments(read("src/data/trainers.h"))
    parties_text = strip_comments(read("src/data/trainer_parties.h"))
    status = 0
    for const in argv:
        status |= check_trainer(const, ls, info, trainers_text, parties_text)
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
