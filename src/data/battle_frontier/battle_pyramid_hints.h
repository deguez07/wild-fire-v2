// What a Trainer says of the floor after losing. Everyone talks about the same things, but not in
// the same way
struct PyramidHintTexts
{
    const u8 *exit[4]; // By HINT_DIRECTION_*
    const u8 *itemsLeft[9];
    const u8 *trainersLeft[MAX_PYRAMID_TRAINERS];
};

#define DECLARE_HINT_TEXTS(n) \
    extern const u8 BattlePyramid_Text_ExitHintUp##n[]; \
    extern const u8 BattlePyramid_Text_ExitHintLeft##n[]; \
    extern const u8 BattlePyramid_Text_ExitHintRight##n[]; \
    extern const u8 BattlePyramid_Text_ExitHintDown##n[]; \
    extern const u8 BattlePyramid_Text_ZeroItemsRemaining##n[]; \
    extern const u8 BattlePyramid_Text_OneItemRemaining##n[]; \
    extern const u8 BattlePyramid_Text_TwoItemsRemaining##n[]; \
    extern const u8 BattlePyramid_Text_ThreeItemsRemaining##n[]; \
    extern const u8 BattlePyramid_Text_FourItemsRemaining##n[]; \
    extern const u8 BattlePyramid_Text_FiveItemsRemaining##n[]; \
    extern const u8 BattlePyramid_Text_SixItemsRemaining##n[]; \
    extern const u8 BattlePyramid_Text_SevenItemsRemaining##n[]; \
    extern const u8 BattlePyramid_Text_EightItemsRemaining##n[]; \
    extern const u8 BattlePyramid_Text_ZeroTrainersRemaining##n[]; \
    extern const u8 BattlePyramid_Text_OneTrainersRemaining##n[]; \
    extern const u8 BattlePyramid_Text_TwoTrainersRemaining##n[]; \
    extern const u8 BattlePyramid_Text_ThreeTrainersRemaining##n[]; \
    extern const u8 BattlePyramid_Text_FourTrainersRemaining##n[]; \
    extern const u8 BattlePyramid_Text_FiveTrainersRemaining##n[]; \
    extern const u8 BattlePyramid_Text_SixTrainersRemaining##n[]; \
    extern const u8 BattlePyramid_Text_SevenTrainersRemaining##n[];

DECLARE_HINT_TEXTS(1)
DECLARE_HINT_TEXTS(2)
DECLARE_HINT_TEXTS(3)
DECLARE_HINT_TEXTS(4)
DECLARE_HINT_TEXTS(5)
DECLARE_HINT_TEXTS(6)

#define HINT_TEXTS(n) \
    { \
        .exit = { \
            BattlePyramid_Text_ExitHintUp##n, \
            BattlePyramid_Text_ExitHintLeft##n, \
            BattlePyramid_Text_ExitHintRight##n, \
            BattlePyramid_Text_ExitHintDown##n, \
        }, \
        .itemsLeft = { \
            BattlePyramid_Text_ZeroItemsRemaining##n, \
            BattlePyramid_Text_OneItemRemaining##n, \
            BattlePyramid_Text_TwoItemsRemaining##n, \
            BattlePyramid_Text_ThreeItemsRemaining##n, \
            BattlePyramid_Text_FourItemsRemaining##n, \
            BattlePyramid_Text_FiveItemsRemaining##n, \
            BattlePyramid_Text_SixItemsRemaining##n, \
            BattlePyramid_Text_SevenItemsRemaining##n, \
            BattlePyramid_Text_EightItemsRemaining##n, \
        }, \
        .trainersLeft = { \
            BattlePyramid_Text_ZeroTrainersRemaining##n, \
            BattlePyramid_Text_OneTrainersRemaining##n, \
            BattlePyramid_Text_TwoTrainersRemaining##n, \
            BattlePyramid_Text_ThreeTrainersRemaining##n, \
            BattlePyramid_Text_FourTrainersRemaining##n, \
            BattlePyramid_Text_FiveTrainersRemaining##n, \
            BattlePyramid_Text_SixTrainersRemaining##n, \
            BattlePyramid_Text_SevenTrainersRemaining##n, \
        }, \
    }

static const struct PyramidHintTexts sHintTexts[] =
{
    HINT_TEXTS(1),
    HINT_TEXTS(2),
    HINT_TEXTS(3),
    HINT_TEXTS(4),
    HINT_TEXTS(5),
    HINT_TEXTS(6),
};

// Boys, girls, men, women, old men and old women. The first one if a class isn't here
static const u8 sHintTextsByClass[][2] =
{
    {FACILITY_CLASS_RS_AROMA_LADY, 3},
    {FACILITY_CLASS_RS_RUIN_MANIAC, 4},
    {FACILITY_CLASS_RS_TUBER_F, 1},
    {FACILITY_CLASS_RS_TUBER_M, 0},
    {FACILITY_CLASS_RS_COOLTRAINER_M, 2},
    {FACILITY_CLASS_RS_COOLTRAINER_F, 3},
    {FACILITY_CLASS_HEX_MANIAC, 3},
    {FACILITY_CLASS_RS_LADY, 3},
    {FACILITY_CLASS_RS_BEAUTY, 3},
    {FACILITY_CLASS_RICH_BOY, 2},
    {FACILITY_CLASS_RS_POKEMANIAC, 2},
    {FACILITY_CLASS_RS_SWIMMER_M, 2},
    {FACILITY_CLASS_RS_BLACK_BELT, 4},
    {FACILITY_CLASS_GUITARIST, 2},
    {FACILITY_CLASS_KINDLER, 2},
    {FACILITY_CLASS_RS_CAMPER, 0},
    {FACILITY_CLASS_BUG_MANIAC, 2},
    {FACILITY_CLASS_RS_PSYCHIC_M, 2},
    {FACILITY_CLASS_RS_PSYCHIC_F, 3},
    {FACILITY_CLASS_RS_GENTLEMAN, 4},
    {FACILITY_CLASS_SCHOOL_KID_M, 0},
    {FACILITY_CLASS_SCHOOL_KID_F, 1},
    {FACILITY_CLASS_POKEFAN_M, 4},
    {FACILITY_CLASS_POKEFAN_F, 5},
    {FACILITY_CLASS_EXPERT_M, 4},
    {FACILITY_CLASS_EXPERT_F, 5},
    {FACILITY_CLASS_RS_YOUNGSTER, 0},
    {FACILITY_CLASS_RS_FISHERMAN, 4},
    {FACILITY_CLASS_CYCLING_TRIATHLETE_M, 2},
    {FACILITY_CLASS_RUNNING_TRIATHLETE_M, 2},
    {FACILITY_CLASS_SWIMMING_TRIATHLETE_M, 2},
    {FACILITY_CLASS_RUNNING_TRIATHLETE_F, 3},
    {FACILITY_CLASS_CYCLING_TRIATHLETE_F, 3},
    {FACILITY_CLASS_SWIMMING_TRIATHLETE_F, 3},
    {FACILITY_CLASS_DRAGON_TAMER, 2},
    {FACILITY_CLASS_RS_BIRD_KEEPER, 2},
    {FACILITY_CLASS_NINJA_BOY, 0},
    {FACILITY_CLASS_BATTLE_GIRL, 3},
    {FACILITY_CLASS_PARASOL_LADY, 3},
    {FACILITY_CLASS_RS_SWIMMER_F, 3},
    {FACILITY_CLASS_RS_PICNICKER, 1},
    {FACILITY_CLASS_RS_SAILOR, 2},
    {FACILITY_CLASS_COLLECTOR, 2},
    {FACILITY_CLASS_RS_PKMN_BREEDER_M, 2},
    {FACILITY_CLASS_RS_PKMN_BREEDER_F, 3},
    {FACILITY_CLASS_RS_PKMN_RANGER_M, 2},
    {FACILITY_CLASS_RS_PKMN_RANGER_F, 3},
    {FACILITY_CLASS_RS_LASS, 3},
    {FACILITY_CLASS_RS_BUG_CATCHER, 0},
    {FACILITY_CLASS_RS_HIKER, 4},
};
