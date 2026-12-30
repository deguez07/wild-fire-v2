#!/usr/bin/env python3
"""Compares the viewer's times with an earlier copy of timings.json.

    compare_times.py before.json "Fire Punch" status/main-conditions-burn

Name the animations that were worked on: a move, or the key of anything else. They are
listed with their old and new times. Everything else should have kept its time: what
differs by more than 1 frame is listed too, because then a change reached an animation
through code they share. Either that wasn't meant, or it has a fast version now as well.
"""
import json
import re
import sys
from pathlib import Path

VIEWER = Path(__file__).resolve().parents[4] / "tools/anim_viewer"
TIMINGS = VIEWER / "timings.json"
SLOTS = ("player", "playerFast", "opponent", "opponentFast")
# Its time varies with the save.
IGNORED = {"menus/autosave-autosave-indicator"}


def plain(name):
    return re.sub(r"[^a-z0-9/]", "", re.sub(r"^move_", "", name.lower()))


def read(path):
    """Name -> slot -> (frames, build)"""
    data, out = json.loads(Path(path).read_text()), {}
    for entry in data["moves"] + data.get("scenes", []):
        name = entry.get("key") or entry["name"]
        out[name] = {slot: (entry[slot].get("total", entry[slot].get("frames")), entry[slot]["rom"]) for slot in SLOTS if slot in entry}
    return out


def have_fast():
    """The names of everything with a fast version, as listed by "npm run rom"."""
    moves = {(m["move"], m["turn"]) for m in json.loads((VIEWER / "public/moves.json").read_text()) if m["fast"]}
    scenes = {s["key"] for s in json.loads((VIEWER / "public/scenes.json").read_text())["scenes"] if s.get("fast")}
    return scenes | {m["name"] for m in json.loads(TIMINGS.read_text())["moves"] if (m["move"], m["turn"]) in moves}


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    before, after = read(sys.argv[1]), read(TIMINGS)
    wanted = {plain(name) for name in sys.argv[2:]}
    names = {name: plain(name.partition(" · ")[0]) for name in after}  # "Fly · Unleash"
    if unknown := wanted - set(names.values()):
        print(f"No such animation: {', '.join(sorted(unknown))}\n")

    builds = {}
    for name, slots in after.items():
        for _, build in slots.values():
            builds.setdefault(build, set()).add(name)
    newest = max(builds, key=lambda build: len(builds[build]))
    if len(builds) > 1:
        old = sorted(set().union(*(builds[build] for build in builds if build != newest)))
        print(f"{len(old)} still have a time from an older build, so time them again: {', '.join(old[:8])}{'…' if len(old) > 8 else ''}\n")

    rows, others, untimed, fast = [], [], [], have_fast()
    for name, slots in after.items():
        if names[name] in wanted:
            rows.append((name, slots, before.get(name, {})))
        elif name not in IGNORED:
            for slot, (frames, _) in slots.items():
                old = before.get(name, {}).get(slot)
                if old and abs(old[0] - frames) > 1:
                    others.append(f"{name}, {slot}: {old[0]} -> {frames}")
    # At FAST: before is the old fast version, or the normal one if there was none. What isn't
    # a move has text in its times, which GAME SPEED changes too, so only FAST is compared.
    totals = [0, 0, 0]
    if rows:
        print(f"{'':38} normal  fast before  fast now   saved")
    for name, slots, old in rows:
        for side in ("player", "opponent"):
            if side not in slots:
                continue
            is_move = "/" not in name
            normal = slots[side][0] if is_move else None
            if name in fast and f"{side}Fast" not in slots:
                untimed.append(f"{name}, {side}")
                continue
            now = slots.get(f"{side}Fast", slots[side])[0]
            was = old.get(f"{side}Fast", old.get(side, (None,)))[0]
            start = normal or was
            saved = f"{100 - 100 * now / start:.0f}%" if start else ""
            print(f"{name + ', ' + side:38} {normal or '-':>6}  {was or '-':>11}  {now:>8}  {saved:>6}")
            if side == "player" and start:
                totals = [totals[0] + start, totals[1] + now, totals[2] + 1]
    if untimed:
        print(f"Not timed at FAST yet: {', '.join(untimed)}")
    if totals[2] > 1:
        print(f"Together, player's side: {totals[0]} -> {totals[1]} frames, {100 - 100 * totals[1] / totals[0]:.0f}% less")
    print(f"\nEverything else: {'times unchanged' if not others else f'{len(others)} times changed'}")
    print("\n".join(others[:40]))


if __name__ == "__main__":
    main()
