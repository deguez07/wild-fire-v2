#!/usr/bin/env python3
"""Makes a shorter copy of a battle sound for the GAME SPEED: FAST animations.

    shorten_sound.py se_m_surf                 list what happens at every tick
    shorten_sound.py se_m_surf 40 64           drop ticks 40 to 64
    shorten_sound.py se_m_surf 0.8             play it in 80% of the time
    shorten_sound.py se_m_surf 40 64 0.8       both, dropping first

All but the first write se_m_surf_fast.mid and register it as SE_M_SURF_FAST.
Drop ticks when the sound repeats or holds steady. Squeeze it when it sweeps up or
down, because a cut would make the pitch jump. When dropping, notes that sound across the cut get shorter. Notes that start inside it are gone,
and volume, pitch and panning jump to their values at the end of the cut.
"""
import re
import struct
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
MIDI = REPO / "sound/songs/midi"
BAR_MARK = 127  # controller the original files use to mark bars
NAMES = {7: "volume", 10: "pan", 20: "bend range"}


def variable_length(n):
    out = [n & 127]
    while n := n >> 7:
        out.insert(0, n & 127 | 128)
    return bytes(out)


def read(path):
    data = path.read_bytes()
    tracks, at = [], 14
    while at < len(data):
        size = struct.unpack(">I", data[at + 4:at + 8])[0]
        track, at = data[at + 8:at + 8 + size], at + 8 + size
        events, i, tick, status = [], 0, 0, None
        while i < len(track):
            wait = 0
            while True:
                byte, i = track[i], i + 1
                wait = wait << 7 | byte & 127
                if byte < 128:
                    break
            tick += wait
            if track[i] == 0xFF:
                end = i + 3 + track[i + 2]
                events.append((tick, track[i:end]))
            else:
                if track[i] & 0x80:
                    status, i = track[i], i + 1
                end = i + (1 if status >> 4 in (0xC, 0xD) else 2)
                events.append((tick, bytes([status]) + track[i:end]))
            i = end
        tracks.append(events)
    return data[:14], tracks


def describe(raw):
    kind = raw[0] >> 4
    if raw[0] == 0xFF:
        return "end" if raw[1] == 0x2F else None
    if kind == 0x9 and raw[2]:
        return f"note {raw[1]} on ({raw[2]})"
    if kind in (0x8, 0x9):
        return f"note {raw[1]} off"
    if kind == 0xB:
        return None if raw[1] == BAR_MARK else f"{NAMES.get(raw[1], raw[1])} {raw[2]}"
    if kind == 0xE:
        return f"bend {raw[2] - 64:+}"
    return f"instrument {raw[1]}"


def cut(events, start, end):
    """Everything outside [start, end), moved together."""
    out, state, sounding = [], {}, {}
    for tick, raw in events:
        kind = raw[0] >> 4
        if kind == 0xB and raw[1] == BAR_MARK:
            continue
        if start <= tick < end:
            if kind == 0x9 and raw[2]:
                sounding[raw[1]] = False  # started inside, so its end must go too
            elif kind in (0x8, 0x9):
                if sounding.pop(raw[1], True):
                    out.append((start, raw))
            elif raw[0] != 0xFF:
                state[raw[0], raw[1] if kind == 0xB else None] = raw
            continue
        if tick >= end:
            out += [(start, held) for held in state.values()]
            state = {}
            if kind == 0x8 and sounding.pop(raw[1], True) is False:
                continue
            tick -= end - start
        out.append((tick, raw))
    return out


def once(path, old, new):
    text = path.read_text()
    if text.count(old) != 1:
        sys.exit(f"{path}: expected this exactly once: {old!r}")
    path.write_text(text.replace(old, new))


def register(name):
    fast = f"{name}_fast"
    if f"{fast}.mid:" in (MIDI / "midi.cfg").read_text():
        return
    options = re.search(rf"^{name}\.mid:\s+(.*)\n", (MIDI / "midi.cfg").read_text(), re.M)
    once(MIDI / "midi.cfg", options.group(0), options.group(0) + f"{fast}.mid:".ljust(31) + options.group(1) + "\n")
    table = REPO / "sound/song_table.inc"
    songs = re.findall(r"^\tsong (\w+), (\d), \d\n", table.read_text(), re.M)
    last, player = songs[-1], dict(songs)[name]
    once(table, f"\tsong {last[0]}, {last[1]}, {last[1]}\n",
         f"\tsong {last[0]}, {last[1]}, {last[1]}\n\tsong {fast}, {player}, {player}\n")
    for script in ("ld_script.ld", "ld_script_rev10.ld"):
        line = f"        sound/songs/midi/{last[0]}.o(.rodata);\n"
        once(REPO / script, line, line + f"        sound/songs/midi/{fast}.o(.rodata);\n")
    constants = REPO / "include/constants/songs.h"
    line = re.search(rf"^#define {last[0].upper()}\s+\d+.*\n", constants.read_text(), re.M).group(0)
    once(constants, line, line + f"#define {fast.upper()}".ljust(34) + f"{len(songs)}\n")


def main():
    name = sys.argv[1]
    header, tracks = read(MIDI / f"{name}.mid")
    if len(sys.argv) == 2:
        for number, events in enumerate(tracks[1:], 1):
            print(f"track {number}")
            ticks = {}
            for tick, raw in events:
                if text := describe(raw):
                    ticks.setdefault(tick, []).append(text)
            print("\n".join(f"  {tick:4} {', '.join(texts)}" for tick, texts in ticks.items()))
        return
    numbers = sys.argv[2:]
    if len(numbers) >= 2:
        start, end = int(numbers[0]), int(numbers[1])
        tracks = [cut(events, start, end) for events in tracks]
    if len(numbers) != 2:
        factor = float(numbers[-1])
        tracks = [[(round(tick * factor), raw) for tick, raw in events
                   if not (raw[0] >> 4 == 0xB and raw[1] == BAR_MARK)] for events in tracks]
    out = header
    for events in tracks:
        body, last = b"", 0
        for tick, raw in events:
            body += variable_length(tick - last) + raw
            last = tick
        out += b"MTrk" + struct.pack(">I", len(body)) + body
    (MIDI / f"{name}_fast.mid").write_bytes(out)
    register(name)
    print(f"{name}_fast: {max(events[-1][0] for events in tracks)} ticks")


if __name__ == "__main__":
    main()
