#!/usr/bin/env python3
"""Regenerate documentation/item-locations.md from the game's source files.

Scans item balls, hidden items, gift scripts, Poké Mart lists, the special
shops, and the C prize tables, then writes one table per item category.
The categories and item names come from serebii_items.json, a snapshot of
https://www.serebii.net/fireredleafgreen/items.shtml.

usage (from anywhere):
    python3 tools/item_locations/generate_item_locations.py          # rewrite the doc
    python3 tools/item_locations/generate_item_locations.py --check  # exit 1 if the doc is stale
"""
import collections
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..'))
SEREBII = os.path.join(HERE, 'serebii_items.json')
OUT = os.path.join(ROOT, 'documentation', 'item-locations.md')
CHECK = '--check' in sys.argv[1:]
os.chdir(ROOT)

HEADER = """\
# Item Locations

Where every item can be obtained in Wild Fire. The item list and categories follow [Serebii's FireRed/LeafGreen item page](https://www.serebii.net/fireredleafgreen/items.shtml). The locations come from this repository, not from Serebii, so they reflect the hack's changes.

> **Keep in sync:** this document must track every item source in the game. It is generated, so don't edit it by hand. Whenever you modify any of the following, regenerate it in the same change:
>
> ```bash
> python3 tools/item_locations/generate_item_locations.py
> ```
>
> - a Poké Mart's stock (`pokemart` lists in `data/maps/*/scripts.inc`), including the Celadon Dept. Store, Two Island, Indigo Plateau, and Trainer Tower shops
> - an item ball (`data/scripts/item_ball_scripts.inc`, or an `OBJ_EVENT_GFX_ITEM_BALL` object in `data/maps/*/map.json`)
> - a hidden item (`hidden_item` bg events in `data/maps/*/map.json`) or the respawning list in `src/renewable_hidden_items.c`
> - an item gift or drop script (`giveitem`, `giveitem_msg`, `additem`, or `msgreceiveditem` in `data/maps/*/scripts.inc`)
> - the Celadon Game Corner prizes, the Celadon Dept. Store Roof vending machines and drink trades, or the Cerulean City Berry Powder exchange
> - the prize tables in `src/trainer_tower.c`, `src/field_specials.c` (Resort Gorgeous), `src/pokemon_jump.c`, or `src/dodrio_berry_picking.c`
>
> Run it with `--check` to confirm the document is current. If you add a new kind of item source (a new shop type, a gift that sets the item through a variable, or a C-side reward table), teach the generator about it too. If a TM changes in the Viridian City, Pewter City, Cerulean City, or Vermilion City mart, also update [`available-tms.md`](available-tms.md) and [`missing-tms.md`](missing-tms.md).

## How to read the tables

- **Overworld locations**: every source except shops. A plain map name is an item ball. Tags in parentheses give other sources:
  - `(hidden)`: hidden item, picked up by pressing A on its spot.
  - `(hidden, respawns)`: hidden item that can come back (see `src/renewable_hidden_items.c`).
  - `(gift)`: given by an NPC or a script event.
  - `(prize)`, `(reward)`: random prize from Trainer Tower or Resort Gorgeous.
  - `(link minigame)`: prize from a wireless minigame. These need at least two players.
  - `Mystery Gift event`: only available through a distribution event.
- **Buying locations**: Poké Marts, plus the Celadon City Game Corner (coins), the Celadon City Dept. Store Roof vending machines, the Cerulean City Berry Powder exchange, and the Battle Frontier's Exchange Service Corner (Battle Points).
- `×N` means the item appears N times on that map.
- `—` means no source in the game. Some items on the Serebii page, such as Shoal Salt or the Shards, cannot be obtained in FireRed/LeafGreen at all.
- Not tracked: items held by wild Pokémon and items found by the Pickup ability.

"""


# ---------------------------------------------------------------- item names
items_json = json.load(open('src/data/items.json'))['items']
GAME_NAME = {i['itemId']: i['english'] for i in items_json}
CONSTS = [i['itemId'] for i in items_json if i['itemId'] != 'ITEM_NONE']


def norm(s):
    return re.sub(r'[^a-z0-9]', '', s.lower().replace('é', 'e'))


def pretty_item(const):
    """Readable name for items not on the Serebii page."""
    n = GAME_NAME.get(const, const)
    words = []
    for w in n.split(' '):
        if re.fullmatch(r'(TM|HM)\d+', w) or w in ('PP', 'HP', 'X', 'S.S.'):
            words.append(w)
        else:
            words.append(w.capitalize().replace('Poké', 'Poké'))
    return ' '.join(words).replace('Pokéblock', 'PokéBlock')


# ---------------------------------------------------------------- map names
SPECIAL = [
    ('MrPsychicsHouse', "Mr. Psychic's House"), ('WardensHouse', "Warden's House"),
    ('CaptainsOffice', "Captain's Office"), ('CopycatsHouse', "Copycat's House"),
    ('SSAnne', 'S.S. Anne'), ('MtMoon', 'Mt. Moon'), ('MtEmber', 'Mt. Ember'),
    ('DiglettsCave', "Diglett's Cave"), ('SilphCo', 'Silph Co.'),
    ('ProfessorOaksLab', "Professor Oak's Lab"), ('PlayersHouse', "Player's House"),
    ('RivalsHouse', "Rival's House"), ('ScottsHouse', "Scott's House"), ('Pokemon', 'Pokémon'), ('DepartmentStore', 'Dept. Store'),
    ('GameCorner', 'Game Corner'), ('PokemonCenter', 'Pokémon Center'),
]


# These two houses were swapped, so their folders are named after the wrong town
SWAPPED_MAPS = {
    'VermilionCity_House1': 'Two Island House',
    'TwoIsland_House': 'Vermilion City House 1',
}


def pretty_map(folder):
    if folder in SWAPPED_MAPS:
        return SWAPPED_MAPS[folder]
    parts = []
    for p in folder.split('_'):
        if re.fullmatch(r'B?\d+F', p):
            parts.append(p)
            continue
        for a, b in SPECIAL:
            p = p.replace(a, '\0' + b.replace(' ', '\1') + '\0')
        p = re.sub(r'(?<=[a-z])(?=[A-Z0-9])|(?<=[0-9])(?=[A-Z][a-z])', ' ', p)
        p = p.replace('\0', ' ').replace('\1', ' ')
        parts.append(' '.join(p.split()))
    return ' '.join(parts)


# ---------------------------------------------------------------- collection
overworld = collections.defaultdict(collections.Counter)  # const -> Counter(label)
buying = collections.defaultdict(collections.Counter)


def add(table, const, label):
    if const and const != 'ITEM_NONE':
        table[const][label] += 1


# Item balls: object events whose script runs `finditem`
ball_script = {}
cur = None
for line in open('data/scripts/item_ball_scripts.inc'):
    m = re.match(r'^(\w+)::', line)
    if m:
        cur = m.group(1)
    m = re.match(r'\s*finditem\s+(ITEM_\w+)', line)
    if m and cur:
        ball_script[cur] = m.group(1)

# Respawning hidden items
renew_flags = set(re.findall(r'HIDDEN_ID\((FLAG_\w+)\)', open('src/renewable_hidden_items.c').read()))

used_ball_scripts = set()
for mj in sorted(glob.glob('data/maps/*/map.json')):
    folder = mj.split('/')[2]
    d = json.load(open(mj))
    loc = pretty_map(folder)
    for o in d.get('object_events') or []:
        s = o.get('script', '')
        if s in ball_script:
            used_ball_scripts.add(s)
            add(overworld, ball_script[s], loc)
    for b in d.get('bg_events') or []:
        if b['type'] == 'hidden_item':
            tag = 'hidden, respawns' if b.get('flag') in renew_flags else 'hidden'
            add(overworld, b['item'], f'{loc} ({tag})')

unused = set(ball_script) - used_ball_scripts
if unused:
    print('WARNING: item ball scripts not placed on any map:', sorted(unused), file=sys.stderr)

# Map scripts: gifts and marts
MART_ITEM_NOTES = {  # (folder, item) -> unlock condition shown after the shop name
    ('CeladonCity_DepartmentStore_2F', 'ITEM_MASTER_BALL'): ' (after showing Prof. Oak all 386 Pokémon)',
}
SHOP_NAMES = {  # folder -> (shop label, var holding the sold item)
    'CeladonCity_GameCorner_PrizeRoom': ('Celadon City Game Corner Prize Room (coins)', 'VAR_TEMP_1'),
    'CeladonCity_DepartmentStore_Roof': ('Celadon City Dept. Store Roof (vending machine)', 'VAR_TEMP_0'),
    'CeruleanCity_House5': ('Cerulean City House 5 (Berry Powder exchange)', 'VAR_0x8008'),
    'BattleFrontier_ExchangeServiceCorner': ('Battle Frontier Exchange Service Corner (Battle Points)', 'VAR_0x8009'),
}
# setvar-driven gifts that GIFT_RE cannot see: folder -> (var, label)
VAR_GIFTS = {
    'CeladonCity_DepartmentStore_Roof': ('VAR_0x8009', 'Celadon City Dept. Store Roof (gift for a drink)'),
}
GIFT_RE = re.compile(r'^\s*(?:giveitem|giveitem_msg\s+\w+,|additem|msgreceiveditem\s+\w+,)\s*(ITEM_\w+)')
for sf in sorted(glob.glob('data/maps/*/scripts.inc')):
    folder = sf.split('/')[2]
    loc = pretty_map(folder)
    text = open(sf).read()
    # labelled .2byte lists
    labels = {}
    cur = None
    for line in text.splitlines():
        m = re.match(r'^(\w+)::', line)
        if m:
            cur = m.group(1)
            labels[cur] = []
            continue
        m = re.match(r'\s*\.2byte\s+(ITEM_\w+)', line)
        if m and cur:
            labels[cur].append(m.group(1))
    marts = re.findall(r'^\s*pokemart\s+(\w+)', text, re.M)
    for lab in marts:
        shop = loc if folder.endswith(('Mart', 'DepartmentStore_2F', 'DepartmentStore_4F', 'DepartmentStore_5F')) else f'{loc} (mart)'
        for it in labels.get(lab, []):
            if it != 'ITEM_NONE':
                buying[it][shop + MART_ITEM_NOTES.get((folder, it), '')] = 1
        if lab not in labels:
            print('WARNING: mart list not found', folder, lab, file=sys.stderr)
    # Special shops with setvar-driven stock
    if folder in SHOP_NAMES:
        label, var = SHOP_NAMES[folder]
        for it in set(re.findall(r'setvar\s+' + var + r',\s*(ITEM_\w+)', text)):
            buying[it][label] = 1
    if folder in VAR_GIFTS:
        var, label = VAR_GIFTS[folder]
        for it in set(re.findall(r'setvar\s+' + var + r',\s*(ITEM_\w+)', text)):
            add(overworld, it, label)
    gifts = set()
    for line in text.splitlines():
        m = GIFT_RE.match(line)
        if m:
            gifts.add(m.group(1))
    for it in gifts:
        add(overworld, it, f'{loc} (gift)')

# ---------------------------------------------------------------- C-side sources
def c_array(path, name):
    src = open(path).read()
    m = re.search(name + r'\[\]\s*=\s*\{(.*?)\};', src, re.S)
    return re.findall(r'ITEM_\w+', m.group(1)) if m else []


for it in set(c_array('src/trainer_tower.c', 'sPrizeList')):
    add(overworld, it, 'Trainer Tower (prize)')
add(overworld, 'ITEM_LUXURY_BALL', 'Five Island Resort Gorgeous (reward)')
for it in set(c_array('src/field_specials.c', 'sResortGorgeousDeluxeRewards')):
    add(overworld, it, 'Five Island Resort Gorgeous (reward)')
for it in set(c_array('src/pokemon_jump.c', 'sPrizeItems')):
    add(overworld, it, 'Pokémon Jump (link minigame)')
dodrio = open('src/dodrio_berry_picking.c').read()
m = re.search(r'sPrizeBerryIds\[\]\[10\]\s*=\s*\{(.*?)\};', dodrio, re.S)
for it in set(re.findall(r'ITEM_TO_BERRY\((ITEM_\w+)\)', m.group(1))):
    add(overworld, it, 'Dodrio Berry Picking (link minigame)')
for it in re.findall(r'\{\s*(ITEM_\w+),\s*\d+\s*\}', open('src/player_pc.c').read()):
    add(overworld, it, "Player's PC (new game)")
for it in set(re.findall(r'giveitem\s+(ITEM_\w+)', open('data/mystery_event_msg.s').read())):
    if it != 'ITEM_POTION':
        add(overworld, it, 'Mystery Gift event')

# Granted by engine code rather than a script
add(overworld, 'ITEM_TM_CASE', 'Automatic with the first TM obtained')
add(overworld, 'ITEM_BERRY_POUCH', 'Automatic with the first Berry obtained')
add(overworld, 'ITEM_TOOL_CASE', 'Automatic with the first field tool obtained (Flashlight, Chainsaw, Flight Pass...)')
add(overworld, 'ITEM_SAFARI_BALL', 'Safari Zone (handed out each visit, Safari Zone only)')

# ---------------------------------------------------------------- output
serebii = json.load(open(SEREBII))
by_norm = collections.defaultdict(list)
for c in CONSTS:
    by_norm[norm(GAME_NAME[c])].append(c)
    by_norm[norm(c[5:])].append(c)
# On Serebii's page, but removed from this hack
REMOVED = {'Fame Checker', 'Itemfinder', 'Teachy TV'}

OVERRIDES = {
    'Parlyze Heal': 'ITEM_PARALYZE_HEAL', 'Pokéflute': 'ITEM_POKE_FLUTE',
    'Never-Melt Ice': 'ITEM_NEVER_MELT_ICE', 'Squirtbottle': None,
    'X Defense': 'ITEM_X_DEFEND',
}


def to_const(name):
    if name in OVERRIDES:
        return OVERRIDES[name]
    cands = by_norm.get(norm(name), [])
    return cands[0] if cands else None


def fmt(counter):
    if not counter:
        return '—'
    out = []
    for label in sorted(counter, key=lambda s: s.lower()):
        n = counter[label]
        out.append(label if n == 1 else f'{label} ×{n}')
    return '<br>'.join(out)


lines = []
covered = set()
missing_consts = []
for cat in serebii:
    title = cat['category']
    lines.append(f'## {title}\n')
    lines.append('| Item | Overworld locations | Buying locations |')
    lines.append('|------|---------------------|------------------|')
    for name in cat['items']:
        if name in REMOVED:
            continue
        const = to_const(name)
        if name not in OVERRIDES and const is None:
            missing_consts.append(name)
        if const:
            covered.add(const)
        disp = 'Poké Flute' if name == 'Pokéflute' else name
        lines.append(f'| {disp} | {fmt(overworld.get(const))} | {fmt(buying.get(const))} |')
    lines.append('')

if missing_consts:
    print('WARNING: no constant for', missing_consts, file=sys.stderr)

# Items obtainable in this hack but not on the Serebii page
extra = sorted((set(overworld) | set(buying)) - covered,
               key=lambda c: CONSTS.index(c) if c in CONSTS else 9999)
tms = [c for c in extra if re.match(r'ITEM_(TM|HM)\d+', c)]
other = [c for c in extra if c not in tms]

lines.append('## Other Items (not on the Serebii page)\n')
lines.append('Items obtainable in Wild Fire that the Serebii list does not cover (vitamins, extra Poké Balls, and custom key items, for example).\n')
lines.append('| Item | Overworld locations | Buying locations |')
lines.append('|------|---------------------|------------------|')
for c in other:
    lines.append(f'| {pretty_item(c)} | {fmt(overworld.get(c))} | {fmt(buying.get(c))} |')
lines.append('')

lines.append('## TMs\n')
lines.append('Mart stock in Viridian, Pewter, Cerulean, and Vermilion is also tracked in [`available-tms.md`](available-tms.md) and [`missing-tms.md`](missing-tms.md).\n')
lines.append('| Item | Overworld locations | Buying locations |')
lines.append('|------|---------------------|------------------|')
for c in sorted(tms):
    lines.append(f'| {pretty_item(c)} | {fmt(overworld.get(c))} | {fmt(buying.get(c))} |')
lines.append('')

doc = HEADER + '\n'.join(lines).rstrip('\n') + '\n'
if CHECK:
    current = open(OUT).read() if os.path.exists(OUT) else ''
    if current != doc:
        print('documentation/item-locations.md is out of date; run without --check to regenerate it.', file=sys.stderr)
        sys.exit(1)
    print('documentation/item-locations.md is up to date.')
else:
    with open(OUT, 'w') as f:
        f.write(doc)
    print(f'Wrote {os.path.relpath(OUT)}: {len(covered)} Serebii items, {len(other)} other items, {len(tms)} TMs.')
