"""Bring maps over from an Emerald decomp: map.json, scripts.inc and text.inc.

    python3 tools/emerald_import/import_maps.py <pokeemerald> [MapName ...]

Map folders that already exist are left alone, because the imported scripts are
edited by hand afterwards. The script turns what has a direct FireRed
counterpart; it prints everything else that needs a manual look.
"""
import json
import os
import re
import sys

import textwidth

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
EM = sys.argv[1]
MAPS = sys.argv[2:] or [
    'BattleFrontier_OutsideWest', 'BattleFrontier_OutsideEast', 'BattleFrontier_ReceptionGate',
    'BattleFrontier_PokemonCenter_1F', 'BattleFrontier_PokemonCenter_2F', 'BattleFrontier_Mart',
    'BattleFrontier_ScottsHouse', 'BattleFrontier_Lounge1', 'BattleFrontier_Lounge4',
    'BattleFrontier_Lounge5', 'BattleFrontier_Lounge6', 'BattleFrontier_Lounge8',
    'ArtisanCave_1F', 'ArtisanCave_B1F',
]
MAPSECS = {'MAPSEC_BATTLE_FRONTIER': 'MAPSEC_KANTO_BATTLE_FRONTIER',
           'MAPSEC_ARTISAN_CAVE': 'MAPSEC_KANTO_ARTISAN_CAVE'}
MUSIC = {'MUS_POKE_MART': 'MUS_POKE_CENTER'}
RENAMES = [
    ('ScriptGetPartyMonSpecies', 'GetPartyMonSpecies'),
    ('MULTI_B_PRESSED', 'SCR_MENU_CANCEL'),
    ('Common_EventScript_PkmnCenterNurse', 'EventScript_PkmnCenterNurse'),
]


def read(path):
    return open(os.path.join(ROOT, path), encoding='utf-8').read()


def names(path, pattern):
    return set(re.findall(pattern, read(path)))


GFX = names('include/constants/event_objects.h', r'#define (OBJ_EVENT_GFX_\w+)')
MOVES = names('include/constants/event_object_movement.h', r'#define (MOVEMENT_TYPE_\w+)')
SONGS = names('include/constants/songs.h', r'#define (MUS_\w+|SE_\w+)')
MACROS = set()
for f in os.listdir(os.path.join(ROOT, 'asm/macros')):
    MACROS |= names('asm/macros/' + f, r'\.macro (\w+)') | names('asm/macros/' + f, r'create_movement_action (\w+)')


def convert_json(d):
    out = {}
    for key, value in d.items():
        if key == 'battle_scene':
            out['floor_number'] = 0
            value = 'MAP_BATTLE_SCENE_NORMAL'
        out[key] = value
    out['region_map_section'] = MAPSECS.get(d['region_map_section'], d['region_map_section'])
    out['music'] = MUSIC.get(d['music'], d['music'])
    if out['music'] not in SONGS:
        print('  !', d['name'], 'music', out['music'])
    objects = []
    for o in d['object_events']:
        new = {}
        if 'local_id' in o:
            new['local_id'] = o['local_id']
        new['type'] = 'object'
        new.update({k: v for k, v in o.items() if k != 'local_id'})
        if o['graphics_id'] not in GFX:
            print('  !', d['name'], o['graphics_id'])
        if o['movement_type'] not in MOVES:
            print('  !', d['name'], o['movement_type'])
        objects.append(new)
    out['object_events'] = objects
    for b in d['bg_events']:
        if b['type'] == 'hidden_item':
            b['quantity'] = 1
            b['underfoot'] = False
    return out


def convert_scripts(name, src):
    for old, new in RENAMES:
        src = re.sub(r'\b%s\b' % old, new, src)
    src = re.sub(r'goto_if_eq VAR_0x8004, PARTY_NOTHING_CHOSEN', 'goto_if_ge VAR_0x8004, PARTY_SIZE', src)
    src = re.sub(r'goto_if_ne VAR_0x8004, PARTY_NOTHING_CHOSEN', 'goto_if_lt VAR_0x8004, PARTY_SIZE', src)
    src = re.sub(r'^\tapplywaitmovement (.*)$', r'\tapplymovement \1\n\twaitmovement 0', src, flags=re.M)
    texts = []

    def take(m):
        label, body = m.group(1), m.group(2)
        text = ''.join(re.findall(r'\.string "(.*?)"\n', body + '\n'))
        assert text.endswith('$'), label
        texts.append('%s::\n%s\n' % (label, textwidth.to_strings(textwidth.rewrap(text[:-1]), '    ')))
        return ''

    src = re.sub(r'^(\w+)::?\n((?:\t\.string ".*"\n?)+)\n*', take, src, flags=re.M)
    for cmd in sorted(set(re.findall(r'^\t([a-z]\w*)', src, re.M)) - MACROS):
        print('  !', name, 'command', cmd)
    return src.rstrip('\n') + '\n', '\n'.join(texts)


for name in MAPS:
    folder = os.path.join(ROOT, 'data/maps', name)
    if os.path.exists(folder):
        print(name, 'exists, skipped')
        continue
    os.makedirs(folder)
    print(name)
    d = json.load(open(os.path.join(EM, 'data/maps', name, 'map.json')))
    with open(os.path.join(folder, 'map.json'), 'w') as f:
        f.write(json.dumps(convert_json(d), indent=2) + '\n')
    if 'shared_scripts_map' in d:
        continue
    scripts, text = convert_scripts(name, open(os.path.join(EM, 'data/maps', name, 'scripts.inc'), encoding='utf-8').read())
    open(os.path.join(folder, 'scripts.inc'), 'w', encoding='utf-8').write(scripts)
    if text:
        open(os.path.join(folder, 'text.inc'), 'w', encoding='utf-8').write(text)
