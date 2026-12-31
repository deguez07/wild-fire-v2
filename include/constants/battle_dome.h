#ifndef GUARD_CONSTANTS_BATTLE_DOME_H
#define GUARD_CONSTANTS_BATTLE_DOME_H

#define DOME_ROUND1        0
#define DOME_ROUND2        1
#define DOME_SEMIFINAL     2
#define DOME_FINAL         3
#define DOME_ROUNDS_COUNT  4

#define DOME_TRAINERS_COUNT 16
#define DOME_MATCHES_COUNT  (DOME_TRAINERS_COUNT - 1)

// Each trainer enters three Pokémon, and chooses two of them for each battle
#define DOME_BATTLE_PARTY_SIZE 2

// How the player's match ended, for dome_resolveround
#define DOME_PLAYER_WON     0
#define DOME_PLAYER_LOST    1
#define DOME_PLAYER_RETIRED 2

// What the announcer knows about the player, from dome_getreputation
#define DOME_REPUTATION_NEW             0
#define DOME_REPUTATION_NEVER_WON       1
#define DOME_REPUTATION_FORMER_CHAMPION 2
#define DOME_REPUTATION_CHAMPION        3

#endif // GUARD_CONSTANTS_BATTLE_DOME_H
