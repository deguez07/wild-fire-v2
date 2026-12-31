#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_dome.h"
#include "battle_factory.h"
#include "battle_main.h"
#include "battle_setup.h"
#include "battle_tower.h"
#include "battle_transition.h"
#include "data.h"
#include "easy_chat.h"
#include "event_data.h"
#include "field_message_box.h"
#include "frontier_util.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "pokemon.h"
#include "random.h"
#include "task.h"
#include "constants/battle_frontier_mons.h"
#include "constants/battle_frontier_trainers.h"
#include "constants/battle_pike.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/trainers.h"

// In a Multi Battle challenge, gSaveBlock2Ptr->frontier.trainerIds has the opponents of each battle,
// two by two, and then the partner. Before that, it has who is in the Battle Salon and the Pokémon
// they'd bring.
#define CANDIDATE_ID(i)       (gSaveBlock2Ptr->frontier.trainerIds[i])
#define CANDIDATE_MON(i, mon) (gSaveBlock2Ptr->frontier.trainerIds[TOWER_PARTNER_CANDIDATES + (i) * FRONTIER_MULTI_PARTY_SIZE + (mon)])
#define PARTNER_MON(mon)      (gSaveBlock2Ptr->frontier.trainerIds[17 + (mon)])
#define PARTNER_ID            (gSaveBlock2Ptr->frontier.trainerIds[19])

static void PrintEReaderTrainerFarewellMessage(void);

static EWRAM_DATA u8 sSpecialBattleType = 0;

static const u16 sBattleFrontierHeldItems[] =
{
    [BATTLE_FRONTIER_ITEM_NONE]           = ITEM_NONE,
    [BATTLE_FRONTIER_ITEM_KINGS_ROCK]     = ITEM_KINGS_ROCK,
    [BATTLE_FRONTIER_ITEM_SITRUS_BERRY]   = ITEM_SITRUS_BERRY,
    [BATTLE_FRONTIER_ITEM_ORAN_BERRY]     = ITEM_ORAN_BERRY,
    [BATTLE_FRONTIER_ITEM_CHESTO_BERRY]   = ITEM_CHESTO_BERRY,
    [BATTLE_FRONTIER_ITEM_HARD_STONE]     = ITEM_HARD_STONE,
    [BATTLE_FRONTIER_ITEM_FOCUS_BAND]     = ITEM_FOCUS_BAND,
    [BATTLE_FRONTIER_ITEM_PERSIM_BERRY]   = ITEM_PERSIM_BERRY,
    [BATTLE_FRONTIER_ITEM_MIRACLE_SEED]   = ITEM_MIRACLE_SEED,
    [BATTLE_FRONTIER_ITEM_BERRY_JUICE]    = ITEM_BERRY_JUICE,
    [BATTLE_FRONTIER_ITEM_MACHO_BRACE]    = ITEM_MACHO_BRACE,
    [BATTLE_FRONTIER_ITEM_SILVER_POWDER]  = ITEM_SILVER_POWDER,
    [BATTLE_FRONTIER_ITEM_CHERI_BERRY]    = ITEM_CHERI_BERRY,
    [BATTLE_FRONTIER_ITEM_BLACK_GLASSES]  = ITEM_BLACK_GLASSES,
    [BATTLE_FRONTIER_ITEM_BLACK_BELT]     = ITEM_BLACK_BELT,
    [BATTLE_FRONTIER_ITEM_SOUL_DEW]       = ITEM_SOUL_DEW,
    [BATTLE_FRONTIER_ITEM_CHOICE_BAND]    = ITEM_CHOICE_BAND,
    [BATTLE_FRONTIER_ITEM_MAGNET]         = ITEM_MAGNET,
    [BATTLE_FRONTIER_ITEM_SILK_SCARF]     = ITEM_SILK_SCARF,
    [BATTLE_FRONTIER_ITEM_WHITE_HERB]     = ITEM_WHITE_HERB,
    [BATTLE_FRONTIER_ITEM_DEEP_SEA_SCALE] = ITEM_DEEP_SEA_SCALE,
    [BATTLE_FRONTIER_ITEM_DEEP_SEA_TOOTH] = ITEM_DEEP_SEA_TOOTH,
    [BATTLE_FRONTIER_ITEM_MYSTIC_WATER]   = ITEM_MYSTIC_WATER,
    [BATTLE_FRONTIER_ITEM_SHARP_BEAK]     = ITEM_SHARP_BEAK,
    [BATTLE_FRONTIER_ITEM_QUICK_CLAW]     = ITEM_QUICK_CLAW,
    [BATTLE_FRONTIER_ITEM_LEFTOVERS]      = ITEM_LEFTOVERS,
    [BATTLE_FRONTIER_ITEM_RAWST_BERRY]    = ITEM_RAWST_BERRY,
    [BATTLE_FRONTIER_ITEM_LIGHT_BALL]     = ITEM_LIGHT_BALL,
    [BATTLE_FRONTIER_ITEM_POISON_BARB]    = ITEM_POISON_BARB,
    [BATTLE_FRONTIER_ITEM_NEVER_MELT_ICE] = ITEM_NEVER_MELT_ICE,
    [BATTLE_FRONTIER_ITEM_ASPEAR_BERRY]   = ITEM_ASPEAR_BERRY,
    [BATTLE_FRONTIER_ITEM_SPELL_TAG]      = ITEM_SPELL_TAG,
    [BATTLE_FRONTIER_ITEM_BRIGHT_POWDER]  = ITEM_BRIGHT_POWDER,
    [BATTLE_FRONTIER_ITEM_LEPPA_BERRY]    = ITEM_LEPPA_BERRY,
    [BATTLE_FRONTIER_ITEM_SCOPE_LENS]     = ITEM_SCOPE_LENS,
    [BATTLE_FRONTIER_ITEM_TWISTED_SPOON]  = ITEM_TWISTED_SPOON,
    [BATTLE_FRONTIER_ITEM_METAL_COAT]     = ITEM_METAL_COAT,
    [BATTLE_FRONTIER_ITEM_MENTAL_HERB]    = ITEM_MENTAL_HERB,
    [BATTLE_FRONTIER_ITEM_CHARCOAL]       = ITEM_CHARCOAL,
    [BATTLE_FRONTIER_ITEM_PECHA_BERRY]    = ITEM_PECHA_BERRY,
    [BATTLE_FRONTIER_ITEM_SOFT_SAND]      = ITEM_SOFT_SAND,
    [BATTLE_FRONTIER_ITEM_LUM_BERRY]      = ITEM_LUM_BERRY,
    [BATTLE_FRONTIER_ITEM_DRAGON_SCALE]   = ITEM_DRAGON_SCALE,
    [BATTLE_FRONTIER_ITEM_DRAGON_FANG]    = ITEM_DRAGON_FANG,
    [BATTLE_FRONTIER_ITEM_IAPAPA_BERRY]   = ITEM_IAPAPA_BERRY,
    [BATTLE_FRONTIER_ITEM_WIKI_BERRY]     = ITEM_WIKI_BERRY,
    [BATTLE_FRONTIER_ITEM_SEA_INCENSE]    = ITEM_SEA_INCENSE,
    [BATTLE_FRONTIER_ITEM_SHELL_BELL]     = ITEM_SHELL_BELL,
    [BATTLE_FRONTIER_ITEM_SALAC_BERRY]    = ITEM_SALAC_BERRY,
    [BATTLE_FRONTIER_ITEM_LANSAT_BERRY]   = ITEM_LANSAT_BERRY,
    [BATTLE_FRONTIER_ITEM_APICOT_BERRY]   = ITEM_APICOT_BERRY,
    [BATTLE_FRONTIER_ITEM_STARF_BERRY]    = ITEM_STARF_BERRY,
    [BATTLE_FRONTIER_ITEM_LIECHI_BERRY]   = ITEM_LIECHI_BERRY,
    [BATTLE_FRONTIER_ITEM_STICK]          = ITEM_STICK,
    [BATTLE_FRONTIER_ITEM_LAX_INCENSE]    = ITEM_LAX_INCENSE,
    [BATTLE_FRONTIER_ITEM_AGUAV_BERRY]    = ITEM_AGUAV_BERRY,
    [BATTLE_FRONTIER_ITEM_FIGY_BERRY]     = ITEM_FIGY_BERRY,
    [BATTLE_FRONTIER_ITEM_THICK_CLUB]     = ITEM_THICK_CLUB,
    [BATTLE_FRONTIER_ITEM_MAGO_BERRY]     = ITEM_MAGO_BERRY,
    [BATTLE_FRONTIER_ITEM_METAL_POWDER]   = ITEM_METAL_POWDER,
    [BATTLE_FRONTIER_ITEM_PETAYA_BERRY]   = ITEM_PETAYA_BERRY,
    [BATTLE_FRONTIER_ITEM_LUCKY_PUNCH]    = ITEM_LUCKY_PUNCH,
    [BATTLE_FRONTIER_ITEM_GANLON_BERRY]   = ITEM_GANLON_BERRY,
};

#include "data/battle_frontier/battle_frontier_trainer_mons.h"
#include "data/battle_frontier/battle_frontier_trainers.h"
#include "data/battle_frontier/battle_frontier_mons.h"
#include "data/battle_frontier/tower_partner_texts.h"

// By challenge number of the streak. The ranges overlap, and the last battle
// of each challenge uses the harder ones.
static const u16 sFrontierTrainerIdRanges[][2] =
{
    {FRONTIER_TRAINER_BRADY,   FRONTIER_TRAINER_JILL},   //   0 -  99
    {FRONTIER_TRAINER_TREVIN,  FRONTIER_TRAINER_CHLOE},  //  80 - 119
    {FRONTIER_TRAINER_ERIK,    FRONTIER_TRAINER_SOFIA},  // 100 - 139
    {FRONTIER_TRAINER_NORTON,  FRONTIER_TRAINER_JAZLYN}, // 120 - 159
    {FRONTIER_TRAINER_BRADEN,  FRONTIER_TRAINER_ALISON}, // 140 - 179
    {FRONTIER_TRAINER_ZACHERY, FRONTIER_TRAINER_LAMAR},  // 160 - 199
    {FRONTIER_TRAINER_HANK,    FRONTIER_TRAINER_TESS},   // 180 - 219
    {FRONTIER_TRAINER_JAXON,   FRONTIER_TRAINER_GRETEL}, // 200 - 299
};

static const u16 sFrontierTrainerIdRangesHard[][2] =
{
    {FRONTIER_TRAINER_ERIK,    FRONTIER_TRAINER_CHLOE},  // 100 - 119
    {FRONTIER_TRAINER_NORTON,  FRONTIER_TRAINER_SOFIA},  // 120 - 139
    {FRONTIER_TRAINER_BRADEN,  FRONTIER_TRAINER_JAZLYN}, // 140 - 159
    {FRONTIER_TRAINER_ZACHERY, FRONTIER_TRAINER_ALISON}, // 160 - 179
    {FRONTIER_TRAINER_HANK,    FRONTIER_TRAINER_LAMAR},  // 180 - 199
    {FRONTIER_TRAINER_JAXON,   FRONTIER_TRAINER_TESS},   // 200 - 219
    {FRONTIER_TRAINER_LEON,    FRONTIER_TRAINER_RAUL},   // 220 - 239
    {FRONTIER_TRAINER_JAXON,   FRONTIER_TRAINER_GRETEL}, // 200 - 299
};

// What each trainer looks like in the overworld. All the men come before the women.
static const u8 sFacilityClassToGfx[][2] =
{
    {FACILITY_CLASS_RS_RUIN_MANIAC,             OBJ_EVENT_GFX_HIKER},
    {FACILITY_CLASS_RS_TUBER_M,                 OBJ_EVENT_GFX_TUBER_M_LAND},
    {FACILITY_CLASS_RS_COOLTRAINER_M,           OBJ_EVENT_GFX_MAN_3},
    {FACILITY_CLASS_RICH_BOY,                   OBJ_EVENT_GFX_RICH_BOY},
    {FACILITY_CLASS_RS_POKEMANIAC,              OBJ_EVENT_GFX_MANIAC},
    {FACILITY_CLASS_RS_SWIMMER_M,               OBJ_EVENT_GFX_RUNNING_TRIATHLETE_M},
    {FACILITY_CLASS_RS_BLACK_BELT,              OBJ_EVENT_GFX_BLACK_BELT},
    {FACILITY_CLASS_GUITARIST,                  OBJ_EVENT_GFX_MAN_5},
    {FACILITY_CLASS_KINDLER,                    OBJ_EVENT_GFX_MAN_5},
    {FACILITY_CLASS_RS_CAMPER,                  OBJ_EVENT_GFX_CAMPER},
    {FACILITY_CLASS_BUG_MANIAC,                 OBJ_EVENT_GFX_MANIAC},
    {FACILITY_CLASS_RS_PSYCHIC_M,               OBJ_EVENT_GFX_PSYCHIC_M},
    {FACILITY_CLASS_RS_GENTLEMAN,               OBJ_EVENT_GFX_GENTLEMAN},
    {FACILITY_CLASS_SCHOOL_KID_M,               OBJ_EVENT_GFX_SCHOOL_KID_M},
    {FACILITY_CLASS_POKEFAN_M,                  OBJ_EVENT_GFX_POKEFAN_M},
    {FACILITY_CLASS_EXPERT_M,                   OBJ_EVENT_GFX_EXPERT_M},
    {FACILITY_CLASS_RS_YOUNGSTER,               OBJ_EVENT_GFX_YOUNGSTER},
    {FACILITY_CLASS_RS_FISHERMAN,               OBJ_EVENT_GFX_FISHERMAN},
    {FACILITY_CLASS_CYCLING_TRIATHLETE_M,       OBJ_EVENT_GFX_CYCLING_TRIATHLETE_M},
    {FACILITY_CLASS_RUNNING_TRIATHLETE_M,       OBJ_EVENT_GFX_RUNNING_TRIATHLETE_M},
    {FACILITY_CLASS_SWIMMING_TRIATHLETE_M,      OBJ_EVENT_GFX_RUNNING_TRIATHLETE_M},
    {FACILITY_CLASS_DRAGON_TAMER,               OBJ_EVENT_GFX_MAN_3},
    {FACILITY_CLASS_RS_BIRD_KEEPER,             OBJ_EVENT_GFX_MAN_5},
    {FACILITY_CLASS_NINJA_BOY,                  OBJ_EVENT_GFX_NINJA_BOY},
    {FACILITY_CLASS_RS_SAILOR,                  OBJ_EVENT_GFX_SAILOR},
    {FACILITY_CLASS_COLLECTOR,                  OBJ_EVENT_GFX_MANIAC},
    {FACILITY_CLASS_RS_PKMN_BREEDER_M,          OBJ_EVENT_GFX_MAN_4},
    {FACILITY_CLASS_RS_PKMN_RANGER_M,           OBJ_EVENT_GFX_CAMPER},
    {FACILITY_CLASS_RS_BUG_CATCHER,             OBJ_EVENT_GFX_BUG_CATCHER},
    {FACILITY_CLASS_RS_HIKER,                   OBJ_EVENT_GFX_HIKER},
    {FACILITY_CLASS_RS_AROMA_LADY,              OBJ_EVENT_GFX_WOMAN_2},
    {FACILITY_CLASS_RS_TUBER_F,                 OBJ_EVENT_GFX_TUBER_F},
    {FACILITY_CLASS_RS_COOLTRAINER_F,           OBJ_EVENT_GFX_WOMAN_5},
    {FACILITY_CLASS_HEX_MANIAC,                 OBJ_EVENT_GFX_HEX_MANIAC},
    {FACILITY_CLASS_RS_LADY,                    OBJ_EVENT_GFX_WOMAN_2},
    {FACILITY_CLASS_RS_BEAUTY,                  OBJ_EVENT_GFX_BEAUTY},
    {FACILITY_CLASS_RS_PSYCHIC_F,               OBJ_EVENT_GFX_LASS},
    {FACILITY_CLASS_SCHOOL_KID_F,               OBJ_EVENT_GFX_GIRL_3},
    {FACILITY_CLASS_POKEFAN_F,                  OBJ_EVENT_GFX_POKEFAN_F},
    {FACILITY_CLASS_EXPERT_F,                   OBJ_EVENT_GFX_EXPERT_F},
    {FACILITY_CLASS_CYCLING_TRIATHLETE_F,       OBJ_EVENT_GFX_CYCLING_TRIATHLETE_F},
    {FACILITY_CLASS_RUNNING_TRIATHLETE_F,       OBJ_EVENT_GFX_RUNNING_TRIATHLETE_F},
    {FACILITY_CLASS_SWIMMING_TRIATHLETE_F,      OBJ_EVENT_GFX_RUNNING_TRIATHLETE_F},
    {FACILITY_CLASS_BATTLE_GIRL,                OBJ_EVENT_GFX_GIRL_3},
    {FACILITY_CLASS_PARASOL_LADY,               OBJ_EVENT_GFX_WOMAN_5},
    {FACILITY_CLASS_RS_SWIMMER_F,               OBJ_EVENT_GFX_RUNNING_TRIATHLETE_F},
    {FACILITY_CLASS_RS_PICNICKER,               OBJ_EVENT_GFX_PICNICKER},
    {FACILITY_CLASS_RS_PKMN_BREEDER_F,          OBJ_EVENT_GFX_WOMAN_2},
    {FACILITY_CLASS_RS_PKMN_RANGER_F,           OBJ_EVENT_GFX_PICNICKER},
    {FACILITY_CLASS_RS_LASS,                    OBJ_EVENT_GFX_LASS},
};

u16 GetRandomScaledFrontierTrainerId(u16 challengeNum, u8 battleNum)
{
    const u16 *range;

    if (challengeNum >= ARRAY_COUNT(sFrontierTrainerIdRanges))
        challengeNum = ARRAY_COUNT(sFrontierTrainerIdRanges) - 1;

    if (battleNum == FRONTIER_STAGES_PER_CHALLENGE - 1)
        range = sFrontierTrainerIdRangesHard[challengeNum];
    else
        range = sFrontierTrainerIdRanges[challengeNum];

    return range[0] + Random() % (range[1] - range[0] + 1);
}

static u8 GetFacilityClassGfx(u8 facilityClass)
{
    s32 i;

    for (i = 0; i < ARRAY_COUNT(sFacilityClassToGfx); i++)
    {
        if (sFacilityClassToGfx[i][0] == facilityClass)
            return sFacilityClassToGfx[i][1];
    }
    return OBJ_EVENT_GFX_YOUNGSTER;
}

static u8 GetFrontierTrainerGfx(u16 trainerId)
{
    return GetFacilityClassGfx(gBattleFrontierTrainers[trainerId].facilityClass);
}

u8 GetFrontierTrainerGender(u16 trainerId)
{
    s32 i;

    for (i = 0; sFacilityClassToGfx[i][0] != FACILITY_CLASS_RS_AROMA_LADY; i++)
    {
        if (sFacilityClassToGfx[i][0] == gBattleFrontierTrainers[trainerId].facilityClass)
            return MALE;
    }
    return FEMALE;
}

// Chooses a trainer that wasn't battled yet in this challenge and isn't the partner
static u16 ChooseFrontierOpponent(u8 battleNum, u8 trainersBefore)
{
    s32 i;
    u16 trainerId;
    u16 challengeNum = GetFrontierChallengeNum();

    while (TRUE)
    {
        trainerId = GetRandomScaledFrontierTrainerId(challengeNum, battleNum);
        if (IsTowerMultiBattle() && trainerId == PARTNER_ID)
            continue;
        for (i = 0; i < trainersBefore; i++)
        {
            if (gSaveBlock2Ptr->frontier.trainerIds[i] == trainerId)
                break;
        }
        if (i == trainersBefore)
            break;
    }

    gSaveBlock2Ptr->frontier.trainerIds[trainersBefore] = trainerId;
    return trainerId;
}

void SetNextFrontierOpponent(void)
{
    u8 battleNum = gSaveBlock2Ptr->frontier.curChallengeBattleNum;

    if (IsTowerMultiBattle())
    {
        gTrainerBattleOpponent_A = ChooseFrontierOpponent(battleNum, battleNum * 2);
        gTrainerBattleOpponent_B = ChooseFrontierOpponent(battleNum, battleNum * 2 + 1);
        VarSet(VAR_OBJ_GFX_ID_1, GetFrontierTrainerGfx(gTrainerBattleOpponent_B));
    }
    else if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_DOME)
    {
        gTrainerBattleOpponent_A = GetDomePlayerOpponentId();
        if (gTrainerBattleOpponent_A == TRAINER_FRONTIER_BRAIN)
        {
            SetFrontierBrainObject();
            return;
        }
    }
    else
    {
        gTrainerBattleOpponent_A = ChooseFrontierOpponent(battleNum, battleNum);
        if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_FACTORY)
            ChooseFactoryOpponentMons();
    }
    VarSet(VAR_OBJ_GFX_ID_0, GetFrontierTrainerGfx(gTrainerBattleOpponent_A));
}

// In the Battle Pike, not every room has an opponent and one of them has two
static u16 ChoosePikeOpponent(bool8 isStrong)
{
    s32 i, numTrainers;
    u16 trainerId;
    u16 *trainerIds = gSaveBlock2Ptr->frontier.trainerIds;

    for (numTrainers = 0; trainerIds[numTrainers] != TRAINER_ID_NONE; numTrainers++)
        ;
    do
    {
        trainerId = GetRandomScaledFrontierTrainerId(GetFrontierChallengeNum(), isStrong ? FRONTIER_STAGES_PER_CHALLENGE - 1 : 0);
        for (i = 0; i < numTrainers; i++)
        {
            if (trainerIds[i] == trainerId)
                break;
        }
    } while (i != numTrainers);

    trainerIds[numTrainers] = trainerId;
    return trainerId;
}

void SetNextPikeOpponents(u8 roomType)
{
    gTrainerBattleOpponent_A = ChoosePikeOpponent(roomType == PIKE_ROOM_HARD_BATTLE);
    VarSet(VAR_OBJ_GFX_ID_0, GetFrontierTrainerGfx(gTrainerBattleOpponent_A));
    if (roomType == PIKE_ROOM_DOUBLE_BATTLE)
    {
        gTrainerBattleOpponent_B = ChoosePikeOpponent(FALSE);
        VarSet(VAR_OBJ_GFX_ID_1, GetFrontierTrainerGfx(gTrainerBattleOpponent_B));
    }
}

// On a floor of the Battle Pyramid. Returns their sprite
u8 ChoosePyramidTrainer(u8 floor, u8 trainersBefore)
{
    return GetFrontierTrainerGfx(ChooseFrontierOpponent(floor, trainersBefore));
}

u8 GetFrontierTrainerFrontSpriteId(u16 trainerId)
{
    if (trainerId == TRAINER_FRONTIER_BRAIN)
        return GetFrontierBrainTrainerPicIndex();
    return gFacilityClassToPicIndex[gBattleFrontierTrainers[trainerId].facilityClass];
}

u8 GetFrontierOpponentClass(u16 trainerId)
{
    if (trainerId == TRAINER_FRONTIER_BRAIN)
        return GetFrontierBrainTrainerClass();
    return gFacilityClassToTrainerClass[gBattleFrontierTrainers[trainerId].facilityClass];
}

void GetFrontierTrainerName(u8 *dst, u16 trainerId)
{
    if (trainerId == TRAINER_FRONTIER_BRAIN)
        StringCopy(dst, GetFrontierBrainName());
    else
        StringCopy(dst, gBattleFrontierTrainers[trainerId].trainerName);
}

// To gStringVar4: two lines of three words, or three lines of two if they're too long
void FrontierSpeechToString(const u16 *words)
{
    ConvertEasyChatWordsToString(gStringVar4, words, 3, 2);
    if (GetStringWidth(FONT_NORMAL, gStringVar4, -1) > 204)
    {
        s32 i = 0;

        ConvertEasyChatWordsToString(gStringVar4, words, 2, 3);
        while (gStringVar4[i++] != CHAR_NEWLINE)
            ;
        while (gStringVar4[i] != CHAR_NEWLINE)
            i++;
        gStringVar4[i] = CHAR_PROMPT_SCROLL;
    }
}

// To gStringVar4
void CopyFrontierTrainerText(u8 whichText, u16 trainerId)
{
    if (trainerId == TRAINER_FRONTIER_BRAIN)
    {
        StringCopy(gStringVar4, GetFrontierBrainText(whichText == FRONTIER_PLAYER_WON_TEXT));
        return;
    }

    switch (whichText)
    {
    case FRONTIER_BEFORE_TEXT:
        FrontierSpeechToString(gBattleFrontierTrainers[trainerId].speechBefore);
        break;
    case FRONTIER_PLAYER_LOST_TEXT:
        FrontierSpeechToString(gBattleFrontierTrainers[trainerId].speechWin);
        break;
    case FRONTIER_PLAYER_WON_TEXT:
        FrontierSpeechToString(gBattleFrontierTrainers[trainerId].speechLose);
        break;
    }
}

u8 GetFrontierTrainerFixedIvs(u16 trainerId)
{
    u8 fixedIv;

    if (trainerId <= FRONTIER_TRAINER_JILL)         // 0 - 99
        fixedIv = 3;
    else if (trainerId <= FRONTIER_TRAINER_CHLOE)   // 100 - 119
        fixedIv = 6;
    else if (trainerId <= FRONTIER_TRAINER_SOFIA)   // 120 - 139
        fixedIv = 9;
    else if (trainerId <= FRONTIER_TRAINER_JAZLYN)  // 140 - 159
        fixedIv = 12;
    else if (trainerId <= FRONTIER_TRAINER_ALISON)  // 160 - 179
        fixedIv = 15;
    else if (trainerId <= FRONTIER_TRAINER_LAMAR)   // 180 - 199
        fixedIv = 18;
    else if (trainerId <= FRONTIER_TRAINER_TESS)    // 200 - 219
        fixedIv = 21;
    else                                            // 220+ (- 299)
        fixedIv = MAX_PER_STAT_IVS;

    return fixedIv;
}

u16 GetFacilityMonHeldItem(const struct FacilityMon *facilityMon)
{
    return sBattleFrontierHeldItems[facilityMon->itemTableId];
}

void CreateFacilityMonWithPersonality(struct Pokemon *mon, const struct FacilityMon *facilityMon, u8 fixedIV, u32 personality, u32 otId)
{
    s32 i;
    u8 friendship = MAX_FRIENDSHIP;

    CreateMonWithEVSpread(mon, facilityMon->species, FRONTIER_LEVEL, fixedIV, facilityMon->evSpread, personality, otId);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        SetMonMoveSlot(mon, facilityMon->moves[i], i);
        if (facilityMon->moves[i] == MOVE_FRUSTRATION)
            friendship = 0; // Frustration is stronger the lower the friendship
    }
    SetMonData(mon, MON_DATA_FRIENDSHIP, &friendship);
    SetMonData(mon, MON_DATA_HELD_ITEM, &sBattleFrontierHeldItems[facilityMon->itemTableId]);
}

void CreateFacilityMon(struct Pokemon *mon, const struct FacilityMon *facilityMon, u8 fixedIV, u32 otId)
{
    u32 personality;

    do
    {
        personality = Random32();
    } while (GetNatureFromPersonality(personality) != facilityMon->nature);
    CreateFacilityMonWithPersonality(mon, facilityMon, fixedIV, personality, otId);
}

// From the Pokémon that the trainer can have
u16 GetRandomFrontierMon(u16 trainerId)
{
    const u16 *monSet = gBattleFrontierTrainers[trainerId].monSet;
    u8 setSize;

    for (setSize = 0; monSet[setSize] != 0xFFFF; setSize++)
        ;
    return monSet[Random() % setSize];
}

// Random Pokémon of the trainer's set, with no species or held item twice, not even between the
// two opponents of a Multi Battle
static void FillFrontierTrainerParty(u16 trainerId, u8 firstMonId, u8 monCount)
{
    s32 i, j;
    u8 fixedIV;
    u32 otId;

    if (trainerId == TRAINER_FRONTIER_BRAIN)
    {
        CreateFrontierBrainPokemon();
        return;
    }

    fixedIV = GetFrontierTrainerFixedIvs(trainerId);
    otId = Random32();

    i = firstMonId;
    while (i != firstMonId + monCount)
    {
        const struct FacilityMon *facilityMon = &gBattleFrontierMons[GetRandomFrontierMon(trainerId)];
        u16 heldItem = sBattleFrontierHeldItems[facilityMon->itemTableId];

        for (j = 0; j < i; j++)
        {
            if (GetMonData(&gEnemyParty[j], MON_DATA_SPECIES, NULL) == facilityMon->species)
                break;
            if (heldItem != ITEM_NONE && GetMonData(&gEnemyParty[j], MON_DATA_HELD_ITEM, NULL) == heldItem)
                break;
        }
        if (j != i)
            continue;

        CreateFacilityMon(&gEnemyParty[i], facilityMon, fixedIV, otId);
        i++;
    }
}

bool8 HasTowerPartner(void)
{
    return PARTNER_ID != TRAINER_ID_NONE;
}

u8 GetTowerPartnerGfx(void)
{
    return GetFrontierTrainerGfx(PARTNER_ID);
}

// Two Pokémon that differ from each other, from the player's and, if the trainer has enough of
// them, from everyone else's
static void ChoosePartnerCandidateMons(u8 candidate)
{
    s32 i, j;
    u16 monId, tries = 0;
    const struct FacilityMon *facilityMon;

    i = 0;
    while (i != FRONTIER_MULTI_PARTY_SIZE)
    {
        monId = GetRandomFrontierMon(CANDIDATE_ID(candidate));
        facilityMon = &gBattleFrontierMons[monId];
        if (facilityMon->species == GetMonData(&gPlayerParty[0], MON_DATA_SPECIES, NULL)
         || facilityMon->species == GetMonData(&gPlayerParty[1], MON_DATA_SPECIES, NULL))
            continue;
        if (i == 1
         && (facilityMon->species == gBattleFrontierMons[CANDIDATE_MON(candidate, 0)].species
          || facilityMon->itemTableId == gBattleFrontierMons[CANDIDATE_MON(candidate, 0)].itemTableId))
            continue;
        if (++tries < 100)
        {
            for (j = 0; j < candidate * FRONTIER_MULTI_PARTY_SIZE; j++)
            {
                if (facilityMon->species == gBattleFrontierMons[CANDIDATE_MON(0, j)].species)
                    break;
            }
            if (j != candidate * FRONTIER_MULTI_PARTY_SIZE)
                continue;
        }
        CANDIDATE_MON(candidate, i) = monId;
        i++;
    }
}

// The room is left and entered again when a partner is chosen, with the same people
void LoadTowerPartnerCandidates(void)
{
    s32 i, j;

    if (!HasTowerPartner())
    {
        i = 0;
        while (i != TOWER_PARTNER_CANDIDATES)
        {
            CANDIDATE_ID(i) = GetRandomScaledFrontierTrainerId(GetFrontierChallengeNum(), 0);
            for (j = 0; j < i; j++)
            {
                if (gBattleFrontierTrainers[CANDIDATE_ID(j)].facilityClass == gBattleFrontierTrainers[CANDIDATE_ID(i)].facilityClass)
                    break;
            }
            if (j == i)
                i++;
        }
        for (i = 0; i < TOWER_PARTNER_CANDIDATES; i++)
            ChoosePartnerCandidateMons(i);
    }

    for (i = 0; i < TOWER_PARTNER_CANDIDATES; i++)
    {
        VarSet(VAR_OBJ_GFX_ID_0 + i, GetFrontierTrainerGfx(CANDIDATE_ID(i)));
        if (CANDIDATE_ID(i) == PARTNER_ID)
            FlagSet(FLAG_TEMP_12 + i);
    }
}

static void BufferPartnerCandidateMon(u16 monId)
{
    StringCopy(gStringVar1, gMoveNames[gBattleFrontierMons[monId].moves[0]]);
    StringCopy(gStringVar2, gSpeciesNames[gBattleFrontierMons[monId].species]);
}

// Expects a PARTNER_MSG_* in gSpecialVar_0x8005
void ShowTowerPartnerMessage(void)
{
    s32 i;
    u16 monIds[FRONTIER_MULTI_PARTY_SIZE];
    u8 candidate = gSpecialVar_LastTalked - LOCALID_TOWER_PARTNER_ROOM_CANDIDATE_1;
    u16 trainerId = CANDIDATE_ID(candidate);

    // The partner's place in trainerIds is also the last candidate's
    for (i = 0; i < FRONTIER_MULTI_PARTY_SIZE; i++)
        monIds[i] = CANDIDATE_MON(candidate, i);

    switch (gSpecialVar_0x8005)
    {
    case PARTNER_MSG_INTRO:
        GetFrontierTrainerName(gStringVar1, trainerId);
        break;
    case PARTNER_MSG_MON1:
        BufferPartnerCandidateMon(monIds[0]);
        break;
    case PARTNER_MSG_MON2_ASK:
        BufferPartnerCandidateMon(monIds[1]);
        break;
    case PARTNER_MSG_ACCEPT:
        for (i = 0; i < FRONTIER_MULTI_PARTY_SIZE; i++)
            PARTNER_MON(i) = monIds[i];
        PARTNER_ID = trainerId;
        break;
    }

    for (i = 0; i < ARRAY_COUNT(sTowerPartnerTexts) - 1; i++)
    {
        if (sTowerPartnerTexts[i].facilityClass == gBattleFrontierTrainers[trainerId].facilityClass)
            break;
    }
    ShowFieldMessage(sTowerPartnerTexts[i].texts[gSpecialVar_0x8005]);
}

// The partner's Pokémon take the second half of the player's party until the battle is over
static void FillPartnerParty(void)
{
    s32 i;
    u8 trainerName[PLAYER_NAME_LENGTH + 1];
    u8 gender = GetFrontierTrainerGender(gPartnerTrainerId);
    u32 otId = Random32();

    GetFrontierTrainerName(trainerName, gPartnerTrainerId);
    for (i = 0; i < FRONTIER_MULTI_PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[MULTI_PARTY_SIZE + i];

        CreateFacilityMon(mon, &gBattleFrontierMons[PARTNER_MON(i)], GetFrontierTrainerFixedIvs(gPartnerTrainerId), otId);
        SetMonData(mon, MON_DATA_OT_NAME, trainerName);
        SetMonData(mon, MON_DATA_OT_GENDER, &gender);
    }
}

static void RemovePartnerParty(void)
{
    s32 i;

    for (i = MULTI_PARTY_SIZE; i < PARTY_SIZE; i++)
        ZeroMonData(&gPlayerParty[i]);
}

static void CB2_EndSpecialBattle(void)
{
    if (sSpecialBattleType == SPECIAL_BATTLE_EREADER)
        PrintEReaderTrainerFarewellMessage();
    else
        gSaveBlock2Ptr->frontier.battlesCount++;
    if (gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER)
        RemovePartnerParty();

    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

static void Task_StartBattleAfterTransition(u8 taskId)
{
    if (IsBattleTransitionDone() == TRUE)
    {
        gMain.savedCallback = CB2_EndSpecialBattle;
        CleanupOverworldWindowsAndTilemaps();
        SetMainCallback2(CB2_InitBattle);
        DestroyTask(taskId);
    }
}

void StartSpecialBattle(void)
{
    s32 i;

    sSpecialBattleType = gSpecialVar_0x8004;
    switch (sSpecialBattleType)
    {
    case SPECIAL_BATTLE_TOWER:
        gBattleTypeFlags = BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_TRAINER;
        ZeroEnemyPartyMons();
        if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_FACTORY)
            FillFactoryOpponentParty();
        else if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_DOME)
            FillDomeOpponentParty();
        else
            FillFrontierTrainerParty(gTrainerBattleOpponent_A, 0, GetFrontierPartySize());
        if (IsTowerMultiBattle())
        {
            gBattleTypeFlags |= BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_TWO_OPPONENTS;
            FillFrontierTrainerParty(gTrainerBattleOpponent_B, MULTI_PARTY_SIZE, GetFrontierPartySize());
            gPartnerTrainerId = PARTNER_ID;
            FillPartnerParty();
        }
        else if (VarGet(VAR_FRONTIER_BATTLE_MODE) == FRONTIER_MODE_DOUBLES)
        {
            gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
        }
        if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_PALACE)
            gBattleTypeFlags |= BATTLE_TYPE_PALACE;
        else if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_ARENA)
            gBattleTypeFlags |= BATTLE_TYPE_ARENA;
        else if (VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_DOME)
            gBattleTypeFlags |= BATTLE_TYPE_DOME;
        break;
    case SPECIAL_BATTLE_TWO_TRAINERS:
        gBattleTypeFlags = BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TWO_OPPONENTS;
        ZeroEnemyPartyMons();
        FillFrontierTrainerParty(gTrainerBattleOpponent_A, 0, 1);
        FillFrontierTrainerParty(gTrainerBattleOpponent_B, MULTI_PARTY_SIZE, 1);
        break;
    case SPECIAL_BATTLE_EREADER:
        ZeroEnemyPartyMons();
        for (i = 0; i < ARRAY_COUNT(gSaveBlock2Ptr->frontier.ereaderTrainer.party); i++)
            CreateBattleTowerMon(&gEnemyParty[i], &gSaveBlock2Ptr->frontier.ereaderTrainer.party[i]);
        gBattleTypeFlags = BATTLE_TYPE_EREADER_TRAINER | BATTLE_TYPE_TRAINER;
        gTrainerBattleOpponent_A = 0;
        break;
    }

    CreateTask(Task_StartBattleAfterTransition, 1);
    PlayMapChosenOrBattleBGM(0);
    BattleTransition_StartOnField(BattleSetup_GetBattleTowerBattleTransition());
}

void SetEReaderTrainerGfxId(void)
{
    VarSet(VAR_OBJ_GFX_ID_0, OBJ_EVENT_GFX_YOUNGSTER);
}

static void BufferEReaderTrainerMessage(const u16 *words)
{
    s32 i;

    if (EC_DoesEasyChatStringFitOnLine(words, 3, 2, 18))
    {
        ConvertEasyChatWordsToString(gStringVar4, words, 2, 3);
        i = 0;
        while (gStringVar4[i++] != CHAR_NEWLINE)
            ;
        while (gStringVar4[i] != CHAR_NEWLINE)
            i++;
        gStringVar4[i] = CHAR_PROMPT_SCROLL;
    }
    else
    {
        ConvertEasyChatWordsToString(gStringVar4, words, 3, 2);
    }
}

u8 GetEreaderTrainerFrontSpriteId(void)
{
    return gFacilityClassToPicIndex[gSaveBlock2Ptr->frontier.ereaderTrainer.trainerClass];
}

u8 GetEreaderTrainerClassId(void)
{
    return gFacilityClassToTrainerClass[gSaveBlock2Ptr->frontier.ereaderTrainer.trainerClass];
}

void CopyEReaderTrainerName5(u8 *trainerName)
{
    s32 i;

    for (i = 0; i < 5; i++)
        trainerName[i] = gSaveBlock2Ptr->frontier.ereaderTrainer.name[i];

    trainerName[i] = EOS;
}

void ValidateEReaderTrainer(void)
{
    u32 i;
    u32 checksum;
    struct BattleTowerEReaderTrainer *ereaderTrainer;

    gSpecialVar_Result = 0;
    ereaderTrainer = &gSaveBlock2Ptr->frontier.ereaderTrainer;

    checksum = 0;
    for (i = 0; i < sizeof(struct BattleTowerEReaderTrainer) / sizeof(u32) - 1; i++)
        checksum |= ((u32 *)ereaderTrainer)[i];

    if (checksum == 0)
    {
        gSpecialVar_Result = 1;
        return;
    }

    checksum = 0;
    for (i = 0; i < sizeof(struct BattleTowerEReaderTrainer) / sizeof(u32) - 1; i++)
        checksum += ((u32 *)ereaderTrainer)[i];

    if (gSaveBlock2Ptr->frontier.ereaderTrainer.checksum != checksum)
    {
        ClearEReaderTrainer(&gSaveBlock2Ptr->frontier.ereaderTrainer);
        gSpecialVar_Result = 1;
    }
}

void ClearEReaderTrainer(struct BattleTowerEReaderTrainer *ereaderTrainer)
{
    u32 i;

    for (i = 0; i < sizeof(struct BattleTowerEReaderTrainer) / sizeof(u32); i++)
        ((u32 *)ereaderTrainer)[i] = 0;
}

void BufferEReaderTrainerGreeting(void)
{
    BufferEReaderTrainerMessage(gSaveBlock2Ptr->frontier.ereaderTrainer.greeting);
}

static void PrintEReaderTrainerFarewellMessage(void)
{
    if (gBattleOutcome == B_OUTCOME_DREW)
        gStringVar4[0] = EOS;
    else if (gBattleOutcome == B_OUTCOME_WON)
        BufferEReaderTrainerMessage(gSaveBlock2Ptr->frontier.ereaderTrainer.farewellPlayerWon);
    else
        BufferEReaderTrainerMessage(gSaveBlock2Ptr->frontier.ereaderTrainer.farewellPlayerLost);
}
