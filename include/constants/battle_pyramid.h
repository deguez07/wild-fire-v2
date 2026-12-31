#ifndef GUARD_CONSTANTS_BATTLE_PYRAMID_H
#define GUARD_CONSTANTS_BATTLE_PYRAMID_H

// A challenge is seven floors and the top. Every round of seven floors has its own wild Pokémon
// and items, until they start again
#define NUM_PYRAMID_ROUNDS  20
#define ITEMS_PER_ROUND     10
#define WILD_MONS_PER_ROUND 8

// One bit each in pyramidTrainerFlags
#define MAX_PYRAMID_TRAINERS 8

// How far the player can see, in pixels
#define PYRAMID_LIGHT_START 32
#define PYRAMID_LIGHT_MAX   120

#endif // GUARD_CONSTANTS_BATTLE_PYRAMID_H
