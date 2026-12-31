#!/usr/bin/env python3
"""Converts Emerald map tilesets and layouts to the FireRed format.

Usage: convert_tilesets.py <path to pokeemerald>   (run from the repo root)

Emerald splits its 1024 tiles, 1024 metatiles and 13 palettes between the
primary and secondary tileset as 512/512/6, FireRed as 640/640/7. Each pair is
joined and cut again at FireRed's limits, so every tile, metatile and palette
keeps its number: the maps, door animations, tile animations and metatile
labels all work with the numbers they have in Emerald.

Metatile attributes are rewritten too: behaviors are matched by name, and the
terrain and encounter type FireRed stores next to them are filled in.
"""
import json
import os
import re
import shutil
import struct
import sys

from PIL import Image

EM_SPLIT, FR_SPLIT, TOTAL = 512, 640, 1024
EM_PRIMARY_DIRS = {"gTileset_General": "general", "gTileset_Building": "building"}

# Emerald (primary, secondary) -> new FireRed names (primary, secondary) as
# (directory, symbol, animation callback)
TILESETS = [
    ("gTileset_General", "gTileset_BattleFrontierOutsideWest", "battle_frontier_outside_west",
     ("battle_frontier_outside_west", "FrontierOutsideWestPrimary", "InitTilesetAnim_HoennGeneral"),
     ("battle_frontier_outside_west", "BattleFrontierOutsideWest", "InitTilesetAnim_BattleFrontierOutsideWest")),
    ("gTileset_General", "gTileset_BattleFrontierOutsideEast", "battle_frontier_outside_east",
     ("battle_frontier_outside_east", "FrontierOutsideEastPrimary", "InitTilesetAnim_HoennGeneral"),
     ("battle_frontier_outside_east", "BattleFrontierOutsideEast", "InitTilesetAnim_BattleFrontierOutsideEast")),
    ("gTileset_Building", "gTileset_BattleFrontier", "battle_frontier",
     ("battle_frontier", "FrontierBuildingPrimary", "NULL"),
     ("battle_frontier", "BattleFrontier", "NULL")),
    ("gTileset_General", "gTileset_BattleFrontier", "battle_frontier",
     ("battle_frontier_lounge", "FrontierLoungePrimary", "NULL"),
     ("battle_frontier_lounge", "FrontierLounge", "NULL")),
    ("gTileset_General", "gTileset_Cave", "cave",
     ("artisan_cave", "ArtisanCavePrimary", "NULL"),
     ("artisan_cave", "ArtisanCave", "NULL")),
    ("gTileset_Building", "gTileset_BattleFactory", "battle_factory",
     ("battle_factory", "BattleFactoryPrimary", "NULL"),
     ("battle_factory", "BattleFactory", "NULL")),
    ("gTileset_Building", "gTileset_BattleArena", "battle_arena",
     ("battle_arena", "BattleArenaPrimary", "NULL"),
     ("battle_arena", "BattleArena", "NULL")),
    ("gTileset_Building", "gTileset_BattlePalace", "battle_palace",
     ("battle_palace_lobby", "BattlePalaceLobbyPrimary", "NULL"),
     ("battle_palace_lobby", "BattlePalaceLobby", "NULL")),
    ("gTileset_General", "gTileset_BattlePalace", "battle_palace",
     ("battle_palace", "BattlePalacePrimary", "InitTilesetAnim_HoennGeneral"),
     ("battle_palace", "BattlePalace", "NULL")),
    ("gTileset_Building", "gTileset_BattleDome", "battle_dome",
     ("battle_dome", "BattleDomePrimary", "NULL"),
     ("battle_dome", "BattleDome", "InitTilesetAnim_BattleDome")),
    ("gTileset_Building", "gTileset_BattlePike", "battle_pike",
     ("battle_pike", "BattlePikePrimary", "NULL"),
     ("battle_pike", "BattlePike", "NULL")),
    ("gTileset_Building", "gTileset_BattlePyramid", "battle_pyramid",
     ("battle_pyramid", "BattlePyramidPrimary", "NULL"),
     ("battle_pyramid", "BattlePyramid", "InitTilesetAnim_BattlePyramid")),
    ("gTileset_Building", "gTileset_BattleFrontierRankingHall", "battle_frontier_ranking_hall",
     ("battle_frontier_ranking_hall", "FrontierRankingHallPrimary", "NULL"),
     ("battle_frontier_ranking_hall", "FrontierRankingHall", "NULL")),
]

# Emerald layout -> tileset pair is found through its own tilesets.
LAYOUTS = [
    "LAYOUT_BATTLE_FRONTIER_OUTSIDE_WEST",
    "LAYOUT_BATTLE_FRONTIER_OUTSIDE_EAST",
    "LAYOUT_BATTLE_FRONTIER_RECEPTION_GATE",
    "LAYOUT_BATTLE_FRONTIER_SCOTTS_HOUSE",
    "LAYOUT_BATTLE_FRONTIER_LOUNGE1",
    "LAYOUT_BATTLE_FRONTIER_LOUNGE2",
    "LAYOUT_BATTLE_FRONTIER_EXCHANGE_SERVICE_CORNER",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_TOWER_LOBBY",
    "LAYOUT_BATTLE_ELEVATOR",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_TOWER_CORRIDOR",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_TOWER_BATTLE_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_TOWER_MULTI_PARTNER_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_TOWER_MULTI_CORRIDOR",
    "LAYOUT_ARTISAN_CAVE_1F",
    "LAYOUT_ARTISAN_CAVE_B1F",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_FACTORY_LOBBY",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_FACTORY_PRE_BATTLE_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_FACTORY_BATTLE_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_ARENA_CORRIDOR",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_ARENA_BATTLE_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PALACE_CORRIDOR",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PALACE_BATTLE_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_DOME_LOBBY",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_DOME_CORRIDOR",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_DOME_PRE_BATTLE_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_DOME_BATTLE_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_LOBBY",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_CORRIDOR",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_THREE_PATH_ROOM",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_NORMAL",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_FINAL",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_LOBBY",
    # src/battle_pyramid.c needs the squares in order
    *(f"LAYOUT_BATTLE_PYRAMID_SQUARE{i:02}" for i in range(1, 17)),
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR",
    "LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_TOP",
    "LAYOUT_BATTLE_FRONTIER_RANKING_HALL",
]

BEHAVIOR_MAP = {
    "MB_ANIMATED_DOOR": "MB_WARP_DOOR",
    "MB_NON_ANIMATED_DOOR": "MB_CAVE_DOOR",
    "MB_JUMP_SOUTHEAST": "MB_NORMAL",
    "MB_SECRET_BASE_WALL": "MB_NORMAL",
}
LAND_ENCOUNTERS = {"MB_CAVE", "MB_TALL_GRASS", "MB_LONG_GRASS", "MB_DEEP_SAND", "MB_INDOOR_ENCOUNTER"}
WATERS = {"MB_OCEAN_WATER", "MB_POND_WATER", "MB_DEEP_WATER", "MB_INTERIOR_DEEP_WATER"}


def parse_behaviors(path):
    text = open(path).read()
    out = {n: int(v, 0) for n, v in re.findall(r"#define\s+(MB_\w+)\s+(0x\w+|\d+)", text)}
    if not out:
        value = 0
        for name, explicit in re.findall(r"^\s+(MB_\w+)(?:\s*=\s*(\w+))?,?", text, re.M):
            value = int(explicit, 0) if explicit else value
            out[name] = value
            value += 1
    return out


def read_tiles(path):
    im = Image.open(path)
    assert im.mode == "P" and max(im.tobytes()) < 16, path
    w, h = im.size
    return [im.crop((c * 8, r * 8, c * 8 + 8, r * 8 + 8)).tobytes() for r in range(h // 8) for c in range(w // 8)], im.getpalette()[:48]


def write_tiles(path, tiles, palette):
    rows = (len(tiles) + 15) // 16
    im = Image.new("P", (128, rows * 8))
    im.putpalette(palette)
    for i, tile in enumerate(tiles):
        im.paste(Image.frombytes("P", (8, 8), tile), ((i % 16) * 8, (i // 16) * 8))
    im.save(path, bits=4)


def pad(items, count, filler):
    return list(items) + [filler] * (count - len(items))


def main(em):
    em_behaviors = {v: k for k, v in parse_behaviors(f"{em}/include/constants/metatile_behaviors.h").items()}
    fr_behaviors = parse_behaviors("include/constants/metatile_behaviors.h")
    unknown = set()

    def convert_attribute(value):
        name = em_behaviors.get(value & 0xFF, "MB_NORMAL")
        target = BEHAVIOR_MAP.get(name, name)
        if target not in fr_behaviors:
            unknown.add(name)
            target = "MB_NORMAL"
        attr = fr_behaviors[target] | (((value >> 12) & 0xF) << 29)
        if name in LAND_ENCOUNTERS:
            attr |= 1 << 24
        if "GRASS" in name:
            attr |= 1 << 9
        elif name in WATERS:
            attr |= (2 << 9) | (2 << 24)
        elif name == "MB_WATERFALL":
            attr |= 3 << 9
        return attr

    pair_symbols = {}
    for em_primary, em_secondary, sec_dir, new_primary, new_secondary in TILESETS:
        dirs = [f"{em}/data/tilesets/primary/{EM_PRIMARY_DIRS[em_primary]}", f"{em}/data/tilesets/secondary/{sec_dir}"]
        tiles, metatiles, attributes = [], [], []
        for d in dirs:
            t, palette = read_tiles(f"{d}/tiles.png")
            tiles += pad(t, EM_SPLIT, bytes(64))
            m = open(f"{d}/metatiles.bin", "rb").read()
            metatiles += pad([m[i:i + 16] for i in range(0, len(m), 16)], EM_SPLIT, bytes(16))
            a = open(f"{d}/metatile_attributes.bin", "rb").read()
            attributes += pad([convert_attribute(v) for (v,) in struct.iter_unpack("<H", a)], EM_SPLIT, 0)

        for kind, (name, _, _), lo, hi in (("primary", new_primary, 0, FR_SPLIT), ("secondary", new_secondary, FR_SPLIT, TOTAL)):
            out = f"data/tilesets/{kind}/{name}"
            os.makedirs(f"{out}/palettes", exist_ok=True)
            write_tiles(f"{out}/tiles.png", tiles[lo:hi], palette)
            open(f"{out}/metatiles.bin", "wb").write(b"".join(metatiles[lo:hi]))
            open(f"{out}/metatile_attributes.bin", "wb").write(struct.pack(f"<{hi - lo}I", *attributes[lo:hi]))
            for i in range(16):
                source = dirs[0] if i < 6 else dirs[1]
                shutil.copy(f"{source}/palettes/{i:02}.pal", f"{out}/palettes/{i:02}.pal")
        pair_symbols[(em_primary, em_secondary)] = (new_primary[1], new_secondary[1])

    for anim_from, anim_to in (
        ("primary/general/anim", "primary/battle_frontier_outside_west/anim"),
        ("secondary/battle_frontier_outside_west/anim", "secondary/battle_frontier_outside_west/anim"),
        ("secondary/battle_frontier_outside_east/anim", "secondary/battle_frontier_outside_east/anim"),
        ("secondary/battle_pyramid/anim", "secondary/battle_pyramid/anim"),
    ):
        shutil.copytree(f"{em}/data/tilesets/{anim_from}", f"data/tilesets/{anim_to}", dirs_exist_ok=True)

    write_headers()
    write_layouts(em, pair_symbols)
    if unknown:
        print("behaviors replaced with MB_NORMAL:", ", ".join(sorted(unknown)))


def append_once(path, marker, text):
    content = open(path).read()
    if marker not in content:
        open(path, "w").write(content.rstrip("\n") + "\n\n" + text)


def write_headers():
    for _, _, _, primary, secondary in TILESETS:
        for kind, (directory, symbol, callback) in (("primary", primary), ("secondary", secondary)):
            base = f"data/tilesets/{kind}/{directory}"
            palettes = "".join(f'\tINCBIN_U16("{base}/palettes/{i:02}.gbapal"),\n' for i in range(16))
            append_once("src/data/tilesets/graphics.h", f"gTilesetTiles_{symbol}[]",
                        f'const u32 gTilesetTiles_{symbol}[] = INCBIN_U32("{base}/tiles.4bpp.lz");\n\n'
                        f"const u16 gTilesetPalettes_{symbol}[][16] =\n{{\n{palettes}}};\n")
            append_once("src/data/tilesets/metatiles.h", f"gMetatiles_{symbol}[]",
                        f'const u16 gMetatiles_{symbol}[] = INCBIN_U16("{base}/metatiles.bin");\n'
                        f'const u32 gMetatileAttributes_{symbol}[] = INCBIN_U32("{base}/metatile_attributes.bin");\n')
            append_once("src/data/tilesets/headers.h", f"gTileset_{symbol} =",
                        f"const struct Tileset gTileset_{symbol} =\n{{\n"
                        f"    .isCompressed = TRUE,\n    .isSecondary = {'FALSE' if kind == 'primary' else 'TRUE'},\n"
                        f"    .tiles = gTilesetTiles_{symbol},\n    .palettes = gTilesetPalettes_{symbol},\n"
                        f"    .metatiles = gMetatiles_{symbol},\n    .metatileAttributes = gMetatileAttributes_{symbol},\n"
                        f"    .callback = {callback},\n}};\n")


def write_layouts(em, pair_symbols):
    em_layouts = {l["id"]: l for l in json.load(open(f"{em}/data/layouts/layouts.json"))["layouts"] if l}
    path = "data/layouts/layouts.json"
    data = json.load(open(path))
    existing = {l.get("id") for l in data["layouts"]}
    for layout_id in LAYOUTS:
        source = em_layouts[layout_id]
        for key in ("border_filepath", "blockdata_filepath"):
            os.makedirs(os.path.dirname(source[key]), exist_ok=True)
            shutil.copy(f"{em}/{source[key]}", source[key])
        if layout_id in existing:
            continue
        primary, secondary = pair_symbols[(source["primary_tileset"], source["secondary_tileset"])]
        data["layouts"].append({
            "id": layout_id, "name": source["name"], "width": source["width"], "height": source["height"],
            "border_width": 2, "border_height": 2,
            "primary_tileset": f"gTileset_{primary}", "secondary_tileset": f"gTileset_{secondary}",
            "border_filepath": source["border_filepath"], "blockdata_filepath": source["blockdata_filepath"],
        })
    open(path, "w").write(json.dumps(data, indent=2, ensure_ascii=False) + "\n")


if __name__ == "__main__":
    main(sys.argv[1])
