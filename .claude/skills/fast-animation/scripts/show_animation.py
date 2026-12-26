#!/usr/bin/env python3
"""Shows everything there is to know about an animation before making it faster.

    show_animation.py "fire punch" Lick         scripts, times and sounds of moves
    show_animation.py Status_Burn               any other label in data/battle_anim_scripts.s
    show_animation.py --effects "fire punch"    also the C code of every effect it uses
    show_animation.py --code AnimLick gWebThreadSpriteTemplate      only C code
    show_animation.py --longest 20              the longest ones, as they play at FAST
    show_animation.py --longest 20 balls        in one of the viewer's categories
    show_animation.py menus/bag-open "gym leader"      anything in tools/anim_viewer/scenes.py:
                                                its times and the functions that start it

Times come from tools/anim_viewer/timings.json, in frames (59.73 per second). Sound
lengths are read from sound/songs/midi/*.s, which exist once the game has been built.
"""
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[4]
VIEWER = REPO / "tools/anim_viewer"
SCRIPTS = REPO / "data/battle_anim_scripts.s"
FAST_SCRIPTS = REPO / "data/battle_anim_scripts_fast.inc"
LABEL = re.compile(r"^(\w+)::?")
FPS = 16777216 / 280896
# Shared helpers that would only make the output longer.
COMMON = {"DestroyAnimSprite", "DestroyAnimVisualTask", "DestroySprite", "AnimTranslateLinear",
          "AnimLoadCompressedBgGfx", "InitSpritePosToAnimAttacker", "InitSpritePosToAnimTarget", "SpriteCallbackDummy"}


def plain(name):
    """MOVE_FIRE_PUNCH, "Fire Punch" and fire-punch are the same."""
    return re.sub(r"[^a-z0-9]", "", re.sub(r"^move_", "", name.lower()))


def move_numbers():
    text = (REPO / "include/constants/moves.h").read_text()
    return {name: int(number) for name, number in re.findall(r"^#define MOVE_(\w+)\s+(\d+)", text, re.M)}


# --- Scripts -------------------------------------------------------------------------


def read_scripts():
    """Label -> (its lines, the label it falls into)."""
    scripts, comments = {}, {}
    for path in (SCRIPTS, FAST_SCRIPTS):
        label, notes = None, []
        for line in path.read_text().split("\n"):
            if found := LABEL.match(line):
                if label:
                    scripts[label] = (scripts[label][0], found.group(1))
                label = found.group(1)
                scripts[label] = ([], None)
                comments[label], notes = notes, []
            elif line.startswith("@"):
                notes.append(line)
            elif line.strip() and label:
                scripts[label][0].append(line.strip())
                notes = []
    return scripts, comments


def print_script(label, scripts, comments, seen):
    """The script and everything it calls or jumps to. Returns all lines printed."""
    queue, printed = [label], []
    while queue:
        label = queue.pop(0)
        if label in seen or label not in scripts:
            continue
        seen.add(label)
        lines, following = scripts[label]
        print("\n".join([*comments[label], f"{label}:", *(f"  {line}" for line in lines)]))
        printed += lines
        for line in lines:
            command, _, rest = line.partition(" ")
            if command in ("call", "goto", "choosetwoturnanim") or command.startswith("jump"):
                queue += [word for word in re.findall(r"\w+", rest) if word in scripts]
        if following and not (lines and re.match(r"(end|goto|return)\b", lines[-1])):
            print(f"  (goes on into {following})")
            queue.insert(0, following)
    return printed


# --- Times ---------------------------------------------------------------------------


def seconds(frames):
    return f"{frames} ({frames / FPS:.1f} s)"


def times():
    return json.loads((VIEWER / "timings.json").read_text())


def print_times(number):
    names = {(m["move"], m["turn"]): m["part"] for m in json.loads((VIEWER / "public/moves.json").read_text())} \
        if (VIEWER / "public/moves.json").exists() else {}
    for entry in times()["moves"]:
        if entry["move"] != number:
            continue
        part = names.get((number, entry["turn"]), "")
        print(f"part {entry['turn']}{f' ({part})' if part else ''}, visuals end / game moves on:")
        for slot in ("player", "playerFast", "opponent", "opponentFast"):
            if slot in entry:
                print(f"  {slot:13} {entry[slot]['visual']:4} / {seconds(entry[slot]['total'])}")


def print_longest(count, category):
    data, rows = times(), []
    for entry in data["moves"]:
        fast = "playerFast" in entry
        rows.append((entry["playerFast" if fast else "player"]["total"], "moves", entry["name"],
                     f"normal {entry['player']['total']}" if fast else "no fast version"))
    for entry in data.get("scenes", []):
        if "player" in entry:
            kind, _, name = entry["key"].partition("/")
            rows.append((entry["player"]["frames"], kind, name, ""))
    rows = sorted((row for row in rows if category in (None, row[1])), key=lambda row: -row[0])
    if not rows:
        sys.exit(f"No category called {category}. There are: moves, {', '.join(sorted({e['key'].split('/')[0] for e in data['scenes']}))}")
    for frames, kind, name, note in rows[:count]:
        print(f"{seconds(frames):>16}  {kind:13} {name}  {note}")


def find_scenes(name):
    path = VIEWER / "public/scenes.json"
    scenes = json.loads(path.read_text())["scenes"] if path.exists() else []
    exact = [scene for scene in scenes if scene["key"] == name]
    return exact or [scene for scene in scenes if plain(name) in plain(scene["key"])]


def print_scene(scene):
    """What isn't a move is started by functions of the viewer, which call the game's own."""
    print(f"===== {scene['key']}{' (has a fast version)' if scene.get('fast') else ''}{' (never ends by itself)' if scene['loop'] else ''}")
    for entry in times().get("scenes", []):
        if entry["key"] == scene["key"]:
            print("  ".join(f"{slot} {seconds(time['frames'])}" for slot, time in entry.items() if slot != "key"))
    sys.path.insert(0, str(VIEWER))
    from scenes import SCENES
    source = SCENES[scene["scene"] - 1]
    given = {key: value for key, value in source.items() if value not in (None, "", False, {}) and key not in ("category", "group", "name", "fast", "loop")}
    print("scenes.py: " + ", ".join(f"{key}={value!r}" for key, value in given.items()))
    code = (VIEWER / "rom/scenes.inc.c").read_text()
    for name in dict.fromkeys(source[key] for key in ("init", "ready", "begin", "prep_done", "done") if source[key]):
        if found := re.search(rf"^static \w+ {name}\(.*?^\}}", code, re.M | re.S):
            print(found.group(0))
    print()


# --- Sounds --------------------------------------------------------------------------


def sound_length(path):
    """Frames until the last note stops, and until the song ends."""
    text, base = path.read_text(), path.stem
    tempo = int(re.search(r"TEMPO , (\d+)", text).group(1))

    def run(part, tick, last):
        for line in part.split("\n"):
            wait, note, pattern = (re.search(p, line) for p in (r"\bW(\d\d)\b", r"\bN(\d\d)\b", r"\.word\s+(\S+)"))
            if note:
                last = max(last, tick + int(note.group(1)))
            if "EOT" in line:
                last = max(last, tick)
            if pattern and (body := re.search(rf"^{re.escape(pattern.group(1))}:\n(.*?)PEND", text, re.M | re.S)):
                tick, last = run(body.group(1), tick, last)
            if wait:
                tick += int(wait.group(1))
            if "FINE" in line:
                break
        return tick, last

    ends = [run(track, 0, 0) for track in re.findall(rf"^{base}_\d+:\n(.*?)(?=^{base}_\d+:|^\t*\.align|^{base}:)", text, re.M | re.S)]
    frames = 60 / (tempo * 24 / 60)
    return round(max(last for _, last in ends) * frames), round(max(tick for tick, _ in ends) * frames)


def print_sounds(lines):
    table = dict(re.findall(r"^\tsong (\w+), (\d)", (REPO / "sound/song_table.inc").read_text(), re.M))
    for name in sorted(set(re.findall(r"\bSE_\w+", " ".join(lines)))):
        path = REPO / f"sound/songs/midi/{name.lower()}.s"
        if not path.exists():
            print(f"{name}: not built yet, or not a midi")
            continue
        audible, total = sound_length(path)
        shorter = " (there is a _FAST copy)" if f"{name.lower()}_fast" in table else ""
        print(f"{name}: last note ends at {audible}, song at {total}, player {table.get(name.lower(), '?')}{shorter}")


# --- C code --------------------------------------------------------------------------


class Code:
    def __init__(self):
        self.files = {path: path.read_text() for path in sorted((REPO / "src").glob("battle_anim*.c"))}
        self.seen = set(COMMON)

    def show(self, name, inside=None):
        """A function, table or sprite template, and then the ones it leads to."""
        if name in self.seen:
            return
        for path, text in self.files.items():
            if inside and path != inside:
                continue
            found = re.search(rf"^(?!extern)[\w ][^\n;=]*\b{name}\b(?:\([^;{{]*\)|[^\n;=(]*=)\s*\{{.*?^\}};?", text, re.M | re.S)
            if found:
                break
        else:
            return
        self.seen.add(name)
        code = found.group(0)
        print(f"--- {path.name}:{text[:found.start()].count(chr(10)) + 1}\n{re.sub(chr(10) + r'[ ]*(?=' + chr(10) + ')', '', code)}")
        local = [word for word in dict.fromkeys(re.findall(r"\b\w+\b", code)) if word != name
                 and re.match(r"(s[A-Z]\w*(Anim|Cmds|Table|Coords|Speeds|Affine)\w*|g\w*Anims?\w*|Anim\w+|Create\w+|\w+_Step\w*|\w+Callback\w*)$", word)]
        for word in local:
            if "Dummy" not in word and not word.startswith("gBattleAnim"):
                self.show(word, path)
        for word in re.findall(r"(?:callback|func) = (\w+)", code) + re.findall(r"StoreSpriteCallbackInData6\(\w+, (\w+)\)", code):
            self.show(word)


def main():
    arguments = sys.argv[1:]
    if not arguments:
        sys.exit(__doc__)
    if arguments[0] == "--longest":
        return print_longest(int(arguments[1]), arguments[2] if len(arguments) > 2 else None)
    code = Code()
    if arguments[0] == "--code":
        for name in arguments[1:]:
            if name not in code.seen:
                before = len(code.seen)
                code.show(name)
                if len(code.seen) == before:
                    print(f"?? {name}: not found in src/battle_anim*.c")
        return
    effects = "--effects" in arguments
    scripts, comments = read_scripts()
    moves = move_numbers()
    by_name = {plain(name): name for name in moves}
    labels = {plain(label): label for label in scripts}
    for argument in arguments:
        if argument == "--effects":
            continue
        move = by_name.get(plain(argument))
        label = f"Move_{move}" if move else labels.get(plain(argument))
        if not label and (scenes := find_scenes(argument)):
            for scene in scenes[:12]:
                print_scene(scene)
            if len(scenes) > 12:
                print(f"…and {len(scenes) - 12} more: {', '.join(scene['key'] for scene in scenes[12:])}")
            continue
        if not label:
            near = [m for m in [*moves, *(l for l in labels.values() if not l.startswith('Move_'))] if plain(argument) in plain(m)][:12]
            print(f"?? {argument}: no such move or script." + (f" Close: {', '.join(near)}" if near else ""))
            continue
        print(f"===== {argument}")
        if move:
            print_times(moves[move])
        seen = set()
        lines = print_script(label, scripts, comments, seen)
        fast = f"{label}_Fast"
        if fast in scripts:
            print("\n--- Fast version")
            lines += print_script(fast, scripts, comments, seen)
        elif move:
            print("\n(no fast version)")
        print("\n--- Sounds, in frames")
        print_sounds(lines)
        if effects:
            print("\n--- Effects")
            for line in lines:
                if used := re.match(r"(?:createsprite|createvisualtask|createsoundtask) (\w+)", line):
                    code.show(used.group(1))


if __name__ == "__main__":
    main()
