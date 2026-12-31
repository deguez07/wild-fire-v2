#!/usr/bin/env python3
"""Imports the Battle Frontier's overworld sprites from Emerald.

Usage: import_sprites.py <path to pokeemerald>   (run from the repo root)

Emerald's NPCs use four palettes of their own (Hoenn NPC 1-4). Frontier maps
load those instead of FireRed's four, so sprites that exist in both games are
swapped for Emerald's there too (sFrontierGraphicsInfoOverrides). Everything
generated goes to src/data/object_events/frontier_object_events.h.
"""
import os
import re
import shutil
import sys

# New graphics ids, in id order. Append only: the ids are used by map data.
NEW = """TEALA SCOTT SS_TIDAL SUDOWOODO ANABEL TUCKER SPENSER GRETA NOLAND LUCY BRANDON
BOY_1 BOY_2 BOY_3 GIRL_1 GIRL_2 GIRL_3 MAN_1 MAN_2 MAN_3 MAN_4 MAN_5 WOMAN_4 WOMAN_5
TWIN NINJA_BOY RICH_BOY OLD_MAN EXPERT_M EXPERT_F POKEFAN_M POKEFAN_F MANIAC HEX_MANIAC
PSYCHIC_M SCHOOL_KID_M SCIENTIST_1 COOK FISHERMAN RUNNING_TRIATHLETE_M RUNNING_TRIATHLETE_F
CYCLING_TRIATHLETE_M CYCLING_TRIATHLETE_F SKITTY ZIGZAGOON_2 AZURILL AZUMARILL KIRLIA
DUSCLOPS WINGULL REPORTER_M""".split()
FEMALE = {"TEALA", "ANABEL", "GRETA", "LUCY", "GIRL_1", "GIRL_2", "GIRL_3", "WOMAN_4", "WOMAN_5", "TWIN",
          "EXPERT_F", "POKEFAN_F", "HEX_MANIAC", "RUNNING_TRIATHLETE_F", "CYCLING_TRIATHLETE_F"}
MONS = {"SUDOWOODO", "SKITTY", "ZIGZAGOON_2", "AZURILL", "AZUMARILL", "KIRLIA", "DUSCLOPS", "WINGULL"}
NEUTRAL = {"SS_TIDAL"}

# FireRed id -> Emerald id drawn in its place on Frontier maps.
OVERRIDES = {n: n for n in """BEAUTY BLACK_BELT BUG_CATCHER CAMPER FAT_MAN GENTLEMAN HIKER ITEM_BALL LASS
LITTLE_BOY LITTLE_GIRL NURSE OLD_WOMAN PICNICKER PIKACHU SAILOR TUBER_F WOMAN_1 WOMAN_2 WOMAN_3 YOUNGSTER""".split()}
OVERRIDES.update({"TUBER_M_LAND": "TUBER_M", "CLERK": "MART_EMPLOYEE", "CABLE_CLUB_RECEPTIONIST": "TEALA",
                  "UNION_ROOM_RECEPTIONIST": "TEALA", "MG_DELIVERYMAN": "MYSTERY_GIFT_MAN"})

SRC = "src/data/object_events"
OUT = f"{SRC}/frontier_object_events.h"
GFX_OUT = "graphics/object_events/pics/frontier"


def main(em):
    read = lambda p: open(f"{em}/{SRC}/{p}").read()
    pointers = dict(re.findall(r"\[OBJ_EVENT_GFX_(\w+)\]\s*=\s*&(\w+)", read("object_event_graphics_info_pointers.h")))
    infos = dict(re.findall(r"const struct ObjectEventGraphicsInfo (\w+) = \{(.*?)\n\};", read("object_event_graphics_info.h"), re.S))
    tables = dict(re.findall(r"static const struct SpriteFrameImage (\w+)\[\] = \{(.*?)\n\};", read("object_event_pic_tables.h"), re.S))
    pics = {n: (p, a or "") for n, p, a in re.findall(
        r'const u32 (gObjectEventPic_\w+)\[\] = INCGFX_U32\("([^"]+)", "\.4bpp"(?:, "([^"]*)")?\);', read("object_event_graphics.h"))}

    pic_lines, table_text, info_text, rules, done_pics, done_tables, info_names = [], [], [], [], set(), set(), {}
    os.makedirs(GFX_OUT, exist_ok=True)
    for name in NEW + sorted(set(OVERRIDES.values()) - set(NEW)):
        source = pointers[name]
        info = infos[source]
        new_info = source.replace("gObjectEventGraphicsInfo_", "gObjectEventGraphicsInfo_Hoenn")
        table = re.search(r"\.images = (\w+)", info).group(1)
        new_table = table.replace("sPicTable_", "sPicTable_Hoenn")
        if table not in done_tables:
            done_tables.add(table)
            body = tables[table]
            for pic in sorted(set(re.findall(r"gObjectEventPic_\w+", body))):
                if pic in done_pics:
                    continue
                done_pics.add(pic)
                path, args = pics[pic]
                base = os.path.basename(path)[:-4]
                shutil.copy(f"{em}/{path}", f"{GFX_OUT}/{base}.png")
                pic_lines.append(f'static const u32 {pic.replace("gObjectEventPic_", "sHoennObjectEventPic_")}[] = '
                                 f'INCBIN_U32("{GFX_OUT}/{base}.4bpp");\n')
                if args:
                    rules.append(f"$(OBJEVENTGFXDIR)/frontier/{base}.4bpp: %.4bpp: %.png\n\t$(GFX) $< $@ {args}\n")
            body = body.replace("gObjectEventPic_", "sHoennObjectEventPic_")
            table_text.append(f"static const struct SpriteFrameImage {new_table}[] = {{{body}\n}};\n")
        if new_info not in info_names.values():
            info = re.sub(r"OBJ_EVENT_PAL_TAG_NPC_(\d)", r"OBJ_EVENT_PAL_TAG_HOENN_NPC_\1", info)
            info = re.sub(r"\bsOamTables_", "gObjectEventSpriteOamTables_", info)
            info = info.replace("OBJ_EVENT_PAL_TAG_SSTIDAL", "OBJ_EVENT_PAL_TAG_SS_TIDAL").replace(table, new_table)
            info_text.append(f"const struct ObjectEventGraphicsInfo {new_info} = {{{info}\n}};\n")
        info_names[name] = new_info

    for i in range(1, 5):
        for suffix in ("", "_reflection"):
            shutil.copy(f"{em}/graphics/object_events/palettes/npc_{i}{suffix}.pal", f"graphics/object_events/palettes/hoenn_npc_{i}{suffix}.pal")
    shutil.copy(f"{em}/graphics/object_events/palettes/ss_tidal.pal", "graphics/object_events/palettes/ss_tidal.pal")
    pals = "".join(f'static const u16 sObjectEventPal_HoennNpc{i}{s}[] = INCBIN_U16("graphics/object_events/palettes/hoenn_npc_{i}{f}.gbapal");\n'
                   for i in range(1, 5) for s, f in (("", ""), ("Reflection", "_reflection")))
    pals += 'static const u16 sObjectEventPal_SSTidal[] = INCBIN_U16("graphics/object_events/palettes/ss_tidal.gbapal");\n'

    overrides = "".join(f"    {{OBJ_EVENT_GFX_{fr}, &{info_names[e]}}},\n" for fr, e in sorted(OVERRIDES.items()))
    open(OUT, "w").write(
        "// Generated by tools/emerald_import/import_sprites.py\n\n" + pals + "\n" + "".join(pic_lines) + "\n"
        + "\n".join(table_text) + "\n" + "\n".join(info_text)
        + "\n// Sprites drawn with Emerald's art on Battle Frontier maps, which load the Hoenn NPC palettes.\n"
        + "static const struct\n{\n    u8 graphicsId;\n    const struct ObjectEventGraphicsInfo *info;\n} sFrontierGraphicsInfoOverrides[] = {\n"
        + overrides + "};\n")

    register(info_names)
    add_rules(rules)


def replace_block(path, start, end, body, before):
    """Replaces the text between two marker comments, or inserts it before a line."""
    text = open(path).read()
    block = f"{start}\n{body}{end}\n"
    if start in text:
        text = text[:text.index(start)] + block + text[text.index(end) + len(end) + 1:]
    else:
        i = text.index(before)
        text = text[:i] + block + text[i:]
    open(path, "w").write(text)


def register(info_names):
    path = "include/constants/event_objects.h"
    text = open(path).read()
    last = max(int(v) for n, v in re.findall(r"#define OBJ_EVENT_GFX_(\w+) +(\d+)\n", text) if n not in NEW and n != "VARS")
    ids = {n: last + 1 + i for i, n in enumerate(NEW)}
    replace_block(path, "// Battle Frontier sprites from Emerald", "// End of Battle Frontier sprites",
                  "".join(f"#define OBJ_EVENT_GFX_{n} {ids[n]}\n" for n in NEW), "\n#define NUM_OBJ_EVENT_GFX")
    text = open(path).read()
    total = last + 1 + len(NEW)
    assert total < 240, "too many graphics ids"
    open(path, "w").write(re.sub(r"(#define NUM_OBJ_EVENT_GFX\s+)\d+", rf"\g<1>{total}", text))

    path = f"{SRC}/object_event_graphics_info_pointers.h"
    text = open(path).read()
    if "HoennTeala" not in text:
        declare = "".join(f"const struct ObjectEventGraphicsInfo {i};\n" for i in dict.fromkeys(info_names.values()))
        array = text.index("const struct ObjectEventGraphicsInfo *const gObjectEventGraphicsInfoPointers")
        text = text[:array] + "// Battle Frontier\n" + declare + "\n" + text[array:]
        end = text.rindex("};")
        text = text[:end] + "".join(f"    [OBJ_EVENT_GFX_{n}] = &{info_names[n]},\n" for n in NEW) + text[end:]
        open(path, "w").write(text)

    color = lambda n: "NEUTRAL" if n in NEUTRAL else "MON" if n in MONS else "FEMALE" if n in FEMALE else "MALE"
    by_id = {v: n for n, v in ids.items()}
    rows = ""
    if last % 2 == 0:  # the first new id shares a byte with the last old one
        rows += f"    [{last} / 2] = COLORS(NPC_TEXT_COLOR_MON, NPC_TEXT_COLOR_{color(by_id[last + 1])}), // {by_id[last + 1]}\n"
    for i in range(last + 1 + (last % 2 == 0), total, 2):
        second = color(by_id[i + 1]) if i + 1 in by_id else "NEUTRAL"
        rows += f"    [OBJ_EVENT_GFX_{by_id[i]} / 2] = COLORS(NPC_TEXT_COLOR_{color(by_id[i])}, NPC_TEXT_COLOR_{second}), // {by_id.get(i + 1, '-')}\n"
    path = "src/dynamic_placeholder_text_util.c"
    text = open(path).read()
    if "OBJ_EVENT_GFX_SCOTT" not in text and "// SCOTT" not in text:
        end = text.index("};\n\nvoid DynamicPlaceholderTextUtil_Reset")
        open(path, "w").write(text[:end] + "    // Battle Frontier\n" + rows + text[end:])


def add_rules(rules):
    path = "spritesheet_rules.mk"
    text = open(path).read()
    if "/frontier/" not in text:
        open(path, "w").write(text.rstrip("\n") + "\n\n# Battle Frontier sprites\n\n" + "\n".join(rules))


if __name__ == "__main__":
    main(sys.argv[1])
