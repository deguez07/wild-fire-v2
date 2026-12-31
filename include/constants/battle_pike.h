#ifndef GUARD_CONSTANTS_BATTLE_PIKE_H
#define GUARD_CONSTANTS_BATTLE_PIKE_H

// A challenge. The rooms with three doors and the ones behind them take turns, so the player
// goes through a door seven times
#define NUM_PIKE_ROOMS 14

// What's behind a door
#define PIKE_ROOM_SINGLE_BATTLE  0
#define PIKE_ROOM_HEAL_FULL      1
#define PIKE_ROOM_NPC            2
#define PIKE_ROOM_STATUS         3
#define PIKE_ROOM_HEAL_PART      4
#define PIKE_ROOM_WILD_MONS      5
#define PIKE_ROOM_HARD_BATTLE    6
#define PIKE_ROOM_DOUBLE_BATTLE  7
#define NUM_PIKE_ROOM_TYPES      8 // The ones that are chosen at random
#define PIKE_ROOM_BRAIN          8

#define PIKE_DOOR_LEFT    0
#define PIKE_DOOR_CENTER  1
#define PIKE_DOOR_RIGHT   2

// What the hint giver says of one of the doors. Each one is for two of the rooms
#define PIKE_HINT_NOSTALGIA  0
#define PIKE_HINT_WHISPERING 1
#define PIKE_HINT_POKEMON    2
#define PIKE_HINT_PEOPLE     3
#define PIKE_HINT_BRAIN      4
#define PIKE_HINT_NONE       5

// PIKE_ROOM_STATUS
#define PIKE_STATUSMON_KIRLIA   0
#define PIKE_STATUSMON_DUSCLOPS 1

#define PIKE_STATUS_FREEZE      0
#define PIKE_STATUS_BURN        1
#define PIKE_STATUS_TOXIC       2
#define PIKE_STATUS_PARALYSIS   3
#define PIKE_STATUS_SLEEP       4

#endif // GUARD_CONSTANTS_BATTLE_PIKE_H
