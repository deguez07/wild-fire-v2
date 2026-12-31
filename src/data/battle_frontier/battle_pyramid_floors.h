static const struct PyramidFloorTemplate sFloorTemplates[] =
{
    [0] =
    {
        .numItems = 7,
        .numTrainers = 3,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 128,
        .squares = {0, 0, 1, 1, 2, 2, 3, 3},
    },
    [1] =
    {
        .numItems = 6,
        .numTrainers = 3,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 128,
        .squares = {1, 1, 2, 2, 3, 3, 4, 4},
    },
    [2] =
    {
        .numItems = 5,
        .numTrainers = 3,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 120,
        .squares = {2, 2, 3, 3, 4, 4, 5, 5},
    },
    [3] =
    {
        .numItems = 4,
        .numTrainers = 4,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 120,
        .squares = {3, 3, 4, 4, 5, 5, 6, 6},
    },
    [4] =
    {
        .numItems = 4,
        .numTrainers = 4,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_AT_ENTRANCE,
        .runMultiplier = 112,
        .squares = {4, 4, 5, 5, 6, 6, 7, 7},
    },
    [5] =
    {
        .numItems = 3,
        .numTrainers = 5,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_AT_EXIT,
        .runMultiplier = 112,
        .squares = {5, 6, 7, 8, 9, 10, 11, 12},
    },
    [6] =
    {
        .numItems = 3,
        .numTrainers = 5,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 104,
        .squares = {6, 7, 8, 9, 10, 11, 12, 13},
    },
    [7] =
    {
        .numItems = 2,
        .numTrainers = 4,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_AT_ENTRANCE,
        .runMultiplier = 104,
        .squares = {7, 8, 9, 10, 11, 12, 13, 14},
    },
    [8] =
    {
        .numItems = 4,
        .numTrainers = 5,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_AT_EXIT,
        .runMultiplier = 96,
        .squares = {8, 9, 10, 11, 12, 13, 14, 15},
    },
    [9] =
    {
        .numItems = 3,
        .numTrainers = 6,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_NEAR_EXIT,
        .runMultiplier = 96,
        .squares = {8, 9, 10, 11, 12, 13, 14, 15},
    },
    [10] =
    {
        .numItems = 2,
        .numTrainers = 3,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 88,
        .squares = {12, 13, 14, 12, 13, 14, 12, 13},
    },
    [11] =
    {
        .numItems = 4,
        .numTrainers = 5,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 88,
        .squares = {11, 11, 11, 11, 11, 11, 11, 11},
    },
    [12] =
    {
        .numItems = 3,
        .numTrainers = 7,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 80,
        .squares = {12, 12, 12, 12, 12, 12, 12, 12},
    },
    [13] =
    {
        .numItems = 2,
        .numTrainers = 4,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 80,
        .squares = {13, 13, 13, 13, 13, 13, 13, 13},
    },
    [14] =
    {
        .numItems = 3,
        .numTrainers = 6,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 80,
        .squares = {14, 14, 14, 14, 14, 14, 14, 14},
    },
    [15] =
    {
        .numItems = 3,
        .numTrainers = 8,
        .itemPositions = POSITIONS_ANYWHERE,
        .trainerPositions = POSITIONS_ANYWHERE,
        .runMultiplier = 80,
        .squares = {15, 15, 15, 15, 15, 15, 15, 15},
    },
};

// For each floor: chances out of 100, added up, and the template
static const u8 sFloorTemplateChances[FRONTIER_STAGES_PER_CHALLENGE][5][2] =
{
    {{40, 0}, {70, 1}, {90, 2}, {100, 3}},
    {{35, 1}, {55, 2}, {75, 3}, {90, 4}, {100, 10}},
    {{35, 2}, {55, 3}, {75, 4}, {90, 5}, {100, 11}},
    {{35, 3}, {55, 4}, {75, 5}, {90, 6}, {100, 12}},
    {{35, 4}, {55, 5}, {75, 6}, {90, 7}, {100, 13}},
    {{35, 5}, {55, 6}, {75, 7}, {90, 8}, {100, 14}},
    {{35, 6}, {55, 7}, {75, 8}, {90, 9}, {100, 15}},
};

// The same for the items lying around, as an index of the round's items
static const u8 sItemChances[FRONTIER_STAGES_PER_CHALLENGE][9][2] =
{
    {{31, 0}, {46, 1}, {61, 2}, {71, 3}, {81, 4}, {91, 5}, {94, 6}, {97, 7}, {100, 8}},
    {{15, 0}, {46, 1}, {61, 2}, {71, 3}, {81, 4}, {91, 5}, {94, 6}, {97, 8}, {100, 9}},
    {{15, 0}, {30, 1}, {61, 2}, {71, 3}, {81, 4}, {91, 5}, {94, 6}, {97, 7}, {100, 8}},
    {{28, 0}, {43, 1}, {58, 2}, {68, 3}, {78, 4}, {88, 5}, {92, 7}, {96, 8}, {100, 9}},
    {{15, 0}, {43, 1}, {58, 2}, {68, 3}, {78, 4}, {88, 5}, {92, 6}, {96, 7}, {100, 9}},
    {{15, 0}, {30, 1}, {58, 2}, {68, 3}, {78, 4}, {88, 5}, {92, 6}, {96, 7}, {100, 8}},
    {{28, 0}, {43, 1}, {58, 2}, {68, 3}, {78, 4}, {88, 5}, {92, 6}, {96, 8}, {100, 9}},
};

// The ones that the Pokémon with PICKUP find come from here too
static const u16 sItems[NUM_PYRAMID_ROUNDS][ITEMS_PER_ROUND] =
{
    {ITEM_HYPER_POTION, ITEM_FLUFFY_TAIL, ITEM_CHERI_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_BRIGHT_POWDER, ITEM_SHELL_BELL, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_DIRE_HIT, ITEM_PECHA_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_LEFTOVERS, ITEM_CHOICE_BAND, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_X_ATTACK, ITEM_RAWST_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_SCOPE_LENS, ITEM_FOCUS_BAND, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_X_DEFEND, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_QUICK_CLAW, ITEM_KINGS_ROCK, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_X_SPEED, ITEM_CHESTO_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_BRIGHT_POWDER, ITEM_SHELL_BELL, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_X_ACCURACY, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_LEFTOVERS, ITEM_CHOICE_BAND, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_X_SPECIAL, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_SCOPE_LENS, ITEM_FOCUS_BAND, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_GUARD_SPEC, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_QUICK_CLAW, ITEM_KINGS_ROCK, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_FLUFFY_TAIL, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_BRIGHT_POWDER, ITEM_SHELL_BELL, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_DIRE_HIT, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_LEFTOVERS, ITEM_CHOICE_BAND, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_X_ATTACK, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_SCOPE_LENS, ITEM_FOCUS_BAND, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_X_DEFEND, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_QUICK_CLAW, ITEM_KINGS_ROCK, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_X_SPEED, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_BRIGHT_POWDER, ITEM_SHELL_BELL, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_X_ACCURACY, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_LEFTOVERS, ITEM_CHOICE_BAND, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_X_SPECIAL, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_SCOPE_LENS, ITEM_FOCUS_BAND, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_GUARD_SPEC, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_QUICK_CLAW, ITEM_KINGS_ROCK, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_FLUFFY_TAIL, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_BRIGHT_POWDER, ITEM_SHELL_BELL, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_DIRE_HIT, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_LEFTOVERS, ITEM_CHOICE_BAND, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
    {ITEM_HYPER_POTION, ITEM_X_ATTACK, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LUM_BERRY, ITEM_REVIVE, ITEM_SCOPE_LENS, ITEM_FOCUS_BAND, ITEM_MAX_REVIVE, ITEM_SACRED_ASH},
    {ITEM_HYPER_POTION, ITEM_X_DEFEND, ITEM_LUM_BERRY, ITEM_ETHER, ITEM_LEPPA_BERRY, ITEM_REVIVE, ITEM_QUICK_CLAW, ITEM_KINGS_ROCK, ITEM_FULL_RESTORE, ITEM_MAX_ELIXIR},
};
