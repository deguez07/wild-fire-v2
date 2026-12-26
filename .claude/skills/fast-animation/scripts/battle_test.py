#!/usr/bin/env python3
"""Plays real battles in which both sides use the given moves, at normal and FAST speed.

    battle_test.py "Fire Punch" Lick Roar
    battle_test.py --all --part 1/4           a quarter of all moves with a fast version (about a minute)
    battle_test.py --log Lick                 also keep the logs, and say where

It checks what the viewer can't: that FAST uses the fast version and normal speed doesn't,
that no animation hangs the battle, that everyone stands where they stood, and that no
more sprites or tasks are left than after the normal version. Each move is used by both
sides, in single and double battles, several times.

The battles run in a copy of the source, in tools/anim_viewer/build/battle_test, so only
run one of these at a time. The
emulator without a window comes from pokeemerald-expansion; set MGBA_ROM_TEST if it moves.
"""
import collections
import os
import pty
import re
import select
import signal
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
VIEWER = REPO / "tools/anim_viewer"
WORK = VIEWER / "build/battle_test"
COPY = WORK / "source"
RUNNER = Path(os.environ.get("MGBA_ROM_TEST", "~/Prototypes/C/pokefirered-expansion/tools/mgba/mgba-rom-test-mac")).expanduser()
MAGIC = b"BTST\x09\x09\x09\x09" + b"\xff" * 8
TURNS = 8      # every move comes up twice per side, once when it goes first and once second
TIME_LIMIT = 60  # seconds per battle

# The battle is over once one of these works: at once in a single battle, or because the user faints.
ENDS_BATTLE = {"EXPLOSION", "SELF_DESTRUCT", "MEMENTO", "ROAR", "WHIRLWIND", "TELEPORT"}
NO_OWN_ANIMATION = {"NATURE_POWER", "MIRROR_MOVE"}
FILLER = "HARDEN"
# Always fails for foes, so only the player can use it.
PLAYER_ONLY = {"TRICK"}
# Its doll stands somewhere else, so it battles alone and positions aren't compared.
MOVES_THE_USER = "SUBSTITUTE"
# Leaves a task that keeps the music low until the Pokémon's cry ends.
PLAYS_ON = {"HOWL", "HYPER_VOICE"}


def plain(name):
    return re.sub(r"[^a-z0-9]", "", re.sub(r"^move_", "", name.lower()))


def build():
    sys.path.insert(0, str(VIEWER))
    from build_rom import PATCHES  # the places the viewer hooks into

    COPY.mkdir(parents=True, exist_ok=True)
    if not (COPY / "build").exists() and (REPO / "build").exists():
        # Start from the game's own compiled files. Only what is patched below gets compiled again.
        subprocess.run(["cp", "-Rc", REPO / "build", COPY / "build"], check=True)
    excludes = ["/.git", "/.claude", "/build", "/build-expansion", "/rom-tests", "/documentation", "/tools/anim_viewer",
                "/*.gba", "/*.elf", "/*.map", "/*.sym", "/*.sav"]
    subprocess.run(["rsync", "-a", "--delete", *(f"--exclude={e}" for e in excludes), f"{REPO}/", f"{COPY}/"], check=True)
    for name, old, new in PATCHES:
        if name in ("src/main.c", "src/battle_anim.c"):
            path = COPY / name
            text = path.read_text()
            if text.count(old) != 1:
                sys.exit(f"{name}: the game changed, so update PATCHES in tools/anim_viewer/build_rom.py. Expected once:\n{old}")
            path.write_text(text.replace(old, new))
    path = COPY / "src/battle_anim.c"
    path.write_text(path.read_text() + "\n" + (HERE / "battle_test.inc.c").read_text())
    result = subprocess.run(["make", f"-j{os.cpu_count()}"], cwd=COPY, capture_output=True, text=True)
    if result.returncode:
        sys.exit(f"The build failed:\n{(result.stdout + result.stderr)[-3000:]}")
    rom = (COPY / "pokefirered.gba").read_bytes()
    if rom.count(MAGIC) != 1:
        sys.exit("The place for the battle's setup wasn't found in the ROM.")
    return rom


def plan(moves):
    """(name, moves, setup bytes) for every battle."""
    enders = [move for move in moves if move in ENDS_BATTLE]
    others = [move for move in moves if move not in ENDS_BATTLE | {MOVES_THE_USER}]
    groups = [others[at:at + 4] for at in range(0, len(others), 4)] + [[move] for move in moves if move == MOVES_THE_USER]
    battles = []
    for group in groups:
        group = group * 2 if len(group) == 2 else group + [FILLER] * (4 - len(group))
        for fast in (0, 1):
            for double in (0, 1):
                battles.append((f"{group[0].lower()}-{'fast' if fast else 'normal'}-{'double' if double else 'single'}", group, (fast, double, 0, 0)))
    for move in enders:
        for fast in (0, 1):
            for double in (0, 1):
                for foe_first in (0, 1):
                    battles.append((f"{move.lower()}-{'fast' if fast else 'normal'}-{'double' if double else 'single'}-{'foe' if foe_first else 'player'}",
                                    [move, FILLER, FILLER, FILLER], (fast, double, 1, foe_first)))
    return battles


def run(name, rom):
    """Plays one battle and returns its log. The emulator never ends by itself."""
    path = WORK / f"{name}.gba"
    path.write_bytes(rom)
    process, terminal = pty.fork()
    if process == 0:
        os.execv(RUNNER, [str(RUNNER), "-l", "7", str(path)])
    output, limit = b"", time.time() + TIME_LIMIT
    try:
        while time.time() < limit:
            if select.select([terminal], [], [], 0.2)[0]:
                try:
                    output += os.read(terminal, 65536)
                except OSError:
                    break
            if b"BT OVER" in output or b"BT HUNG" in output or b"BT STAND %08X" % TURNS in output:
                break
    finally:
        os.kill(process, signal.SIGKILL)
        os.waitpid(process, 0)
        os.close(terminal)
        path.unlink()
    log = output.decode(errors="replace")
    (WORK / f"{name}.log").write_text(log)
    return log


def spread(frames):
    if not frames:
        return "-"
    return str(min(frames)) if len(frames) == 1 else f"{min(frames)}-{max(frames)}"


class Results:
    def __init__(self, names, have_fast):
        self.names, self.have_fast = names, have_fast
        self.frames = collections.defaultdict(set)  # (move, double, used the fast version) -> frames
        self.users = collections.defaultdict(set)   # (move, used the fast version) -> sides
        self.left = collections.defaultdict(set)    # (move, used the fast version) -> (sprites, tasks) left over
        self.moved = collections.defaultdict(dict)  # (moves in the battle, double) -> fast -> what moved
        self.hung = set()
        self.problems = []

    def read(self, battle, log):
        name, group, (fast, double, ends, _) = battle
        current, stands, turn, played = None, {}, 0, []
        moved = self.moved[tuple(group), double].setdefault(fast, {})
        for tag, rest in re.findall(r"BT (\w+)((?: [0-9A-F]{8})+)", log):
            values = [int(value, 16) for value in rest.split()]
            if tag == "START" and len(values) == 5:
                current = values
                played.append(self.names[values[1]])
            elif tag == "END" and len(values) == 4 and current:
                move = self.names[current[1]]
                self.frames[move, double, current[0]].add(values[1])
                self.users[move, current[0]].add(current[2] & 1)
                self.left[move, current[0]].add((values[2] - current[3], values[3] - current[4]))
                if current[0] != (fast and move in self.have_fast):
                    self.problems.append(f"{name}: {move} played its {'fast' if current[0] else 'normal'} version")
                current = None
            elif tag == "STAND" and len(values) == 7:
                if values[0] != turn:
                    turn, before, played = values[0], played, []
                who, where = tuple(values[1:3]), values[3:]
                # After a move that ends the battle, others come in.
                if not ends and MOVES_THE_USER not in group and where[2] != 0xFF and stands.setdefault(who, where) != where:
                    side = "foe" if who[0] & 1 else "player"
                    change = f"{[f'{v:X}' for v in stands[who]]} -> {[f'{v:X}' for v in where]}"
                    moved.setdefault((side, change), f"{name}: the {side}'s Pokémon isn't where it was, after {', '.join(before)}. "
                                                     f"Position, shift, hidden, background: {change}")
        # The recording can also stop in the middle of an animation, some time after the battle ended.
        if current and not ("BT OVER" in log and "BT HUNG" not in log):
            self.hung.add(self.names[current[1]])
            self.problems.append(f"{name}: hangs in {self.names[current[1]]}, used by the {'foe' if current[2] & 1 else 'player'}")
        elif not ends and (turn < TURNS or "BT OVER" in log):
            self.problems.append(f"{name}: only got through {turn} turns")

    def one_sided(self, moves):
        """Those whose fast version wasn't used by both sides."""
        return [move for move in moves if move in self.have_fast and len(self.users[move, 1]) < 2 and move not in ENDS_BATTLE | PLAYER_ONLY | self.hung]


def main():
    arguments = sys.argv[1:]
    part, parts = 1, 1
    if "--part" in arguments:
        at = arguments.index("--part")
        part, parts = map(int, arguments[at + 1].split("/"))
        del arguments[at:at + 2]
    arguments = [a for a in arguments if not a.startswith("--")]
    numbers = {name: int(number) for name, number in
               re.findall(r"^#define MOVE_(\w+)\s+(\d+)", (REPO / "include/constants/moves.h").read_text(), re.M)}
    have_fast = set(re.findall(r"= Move_(\w+)_Fast,", (REPO / "src/data/battle_anim_fast.h").read_text()))
    if "--all" in sys.argv:
        moves = sorted(have_fast, key=numbers.get)[part - 1::parts]
    else:
        by_name = {plain(name): name for name in numbers}
        if unknown := [a for a in arguments if plain(a) not in by_name]:
            sys.exit(f"No such move: {', '.join(unknown)}")
        moves = list(dict.fromkeys(by_name[plain(a)] for a in arguments))
    for move in [move for move in moves if move in NO_OWN_ANIMATION]:
        print(f"{move}: never plays its own animation, so there is nothing to test.")
        moves.remove(move)
    if not moves:
        sys.exit(__doc__)
    if not RUNNER.exists():
        sys.exit(f"The emulator isn't at {RUNNER}. Set MGBA_ROM_TEST to mgba-rom-test-mac.")

    rom = build()
    at = rom.index(MAGIC)
    results = Results({number: name for name, number in numbers.items()}, have_fast)
    for old in WORK.glob("*.log"):
        old.unlink()

    def play(battle):
        name, group, setup = battle
        data = b"BTST" + bytes(setup) + b"".join(numbers[move].to_bytes(2, "little") for move in group)
        return run(name, rom[:at] + data + rom[at + len(data):])

    def play_all(battles):
        print(f"{len(battles)} battles…", flush=True)
        with ThreadPoolExecutor(max(2, (os.cpu_count() or 4) - 4)) as pool:
            for battle, log in zip(battles, pool.map(play, battles)):
                results.read(battle, log)

    play_all(plan(moves))
    # The other moves of the same battle can get in the way, by taking two turns or putting the target to sleep.
    if alone := [move for move in results.one_sided(moves) if len(moves) > 1]:
        play_all([battle for move in alone for battle in plan([move])])

    print(f"\n{'':16} {'single battle':19} double battle\n{'':16} {'normal':>8}  {'fast':8} {'normal':>8}  fast")
    problems = results.problems
    for move in moves:
        cells = [spread(results.frames[move, double, fast]) for double in (0, 1) for fast in (0, 1)]
        print(f"{move:16} {cells[0]:>8}  {cells[1]:8} {cells[2]:>8}  {cells[3]}")
        if move not in have_fast:
            print(f"{'':16} has no fast version")
            continue
        sides = results.users[move, 1]
        if move in results.hung:
            continue
        if not sides:
            problems.append(f"{move}: its fast version never came up. It may need a setup in battle_test.inc.c")
        elif len(sides) == 1 and move not in PLAYER_ONLY:
            problems.append(f"{move}: only the {'foe' if 1 in sides else 'player'} used the fast version")
        # Fewer than before is fine: a Pokémon that was just sent out had its cry to finish.
        extra = {left for left in results.left[move, 1] - results.left[move, 0] if max(left) > 0}
        if extra and move not in PLAYS_ON:
            problems.append(f"{move}: the fast version left (sprites, tasks) {sorted(extra)}, the normal one {sorted(results.left[move, 0])}")
    same = 0
    for moved in results.moved.values():
        for key, problem in moved.get(1, {}).items():
            if key in moved.get(0, {}):
                same += 1  # Snatch and Substitute, for instance: the original does it too
            else:
                problems.append(problem)
    print("\nNo problems" if not problems else "\n" + "\n".join(dict.fromkeys(problems)))
    if same:
        print(f"({same} times a Pokémon ended up in another place, just as at normal speed)")
    if "--log" in sys.argv:
        print(f"Logs: {WORK}")
    else:
        for log in WORK.glob("*.log"):
            log.unlink()


if __name__ == "__main__":
    main()
