#!/usr/bin/env python3
"""Makes the two backgrounds of the intro of battles with a partner.

Emerald splits the screen in two halves that slide in on their own: the one of
the opponents and the one of the player and the partner. Its tilemaps use the
tiles of Emerald's arena, so these are the same idea made from FireRed's arena
(graphics/battle_terrain/building/terrain.bin). See BattleIntroSlidePartner.

Run from the root of the project.
"""
import struct

WIDTH, SCREEN_ROWS = 64, 32
SOURCE = 'graphics/battle_terrain/building/terrain.bin'
OUT = 'graphics/battle_frontier/multi_battle_intro_bg_%s.bin'
PLAIN_COLUMN = 31       # a column without any ground
OPPONENT_ROWS = 10      # the top half of the screen
PLAYER_ROWS = (10, 14)  # the player's ground, right above the text box
PLAYER_DOWN = 6         # it begins that many rows lower and goes up with the text box


def main():
    data = open(SOURCE, 'rb').read()
    source = struct.unpack('<%dH' % (len(data) // 2), data)
    row = lambda y: list(source[y * 32:y * 32 + 32])
    plain = lambda y: [source[y * 32 + PLAIN_COLUMN]] * 32

    opponent = [[0] * WIDTH for _ in range(SCREEN_ROWS)]
    for y in range(OPPONENT_ROWS):
        opponent[y] = row(y) + plain(y)

    player = [[0] * WIDTH for _ in range(SCREEN_ROWS)]
    for y in range(PLAYER_ROWS[1] + PLAYER_DOWN):
        player[y] = plain(PLAYER_ROWS[0]) * 2
    for y in range(*PLAYER_ROWS):
        player[y + PLAYER_DOWN] = row(y) + plain(PLAYER_ROWS[0])

    for name, tilemap in (('opponent', opponent), ('player', player)):
        out = [tilemap[y][x + side] for side in (0, 32) for y in range(SCREEN_ROWS) for x in range(32)]
        open(OUT % name, 'wb').write(struct.pack('<%dH' % len(out), *out))


if __name__ == '__main__':
    main()
