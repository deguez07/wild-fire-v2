#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_factory.h"
#include "battle_tower.h"
#include "event_data.h"
#include "frontier_util.h"
#include "pokemon.h"
#include "random.h"
#include "constants/battle_frontier_mons.h"
#include "constants/items.h"
#include "constants/moves.h"

// The Battle Factory lends the player three Pokémon out of six. After each win, one of them can be
// swapped for one of the opponent's. gSaveBlock2Ptr->frontier.rentalMons has the player's first and
// the last opponent's after them, or the six to choose from before that.

enum {
    FACTORY_STYLE_NONE,
    FACTORY_STYLE_PREPARATION,
    FACTORY_STYLE_SLOW_STEADY,
    FACTORY_STYLE_ENDURANCE,
    FACTORY_STYLE_HIGH_RISK,
    FACTORY_STYLE_WEAKENING,
    FACTORY_STYLE_UNPREDICTABLE,
    FACTORY_STYLE_WEATHER,
    FACTORY_NUM_STYLES,
};

static EWRAM_DATA u16 sOpponentMonIds[FRONTIER_PARTY_SIZE] = {0};

// By challenge number of the streak
static const u16 sMonRanges[][2] =
{
    {FRONTIER_MON_DUGTRIO_1, FRONTIER_MON_SLAKING_1}, // 372 - 467
    {FRONTIER_MON_DUGTRIO_2, FRONTIER_MON_SLAKING_2}, // 468 - 563
    {FRONTIER_MON_DUGTRIO_3, FRONTIER_MON_SLAKING_3}, // 564 - 659
    {FRONTIER_MON_DUGTRIO_4, FRONTIER_MON_SLAKING_4}, // 660 - 755
    {FRONTIER_MON_DUGTRIO_1, NUM_FRONTIER_MONS - 1},  // 372 - 881
};

// The second ones are for the last opponent of the challenge
static const u8 sFixedIVs[][2] =
{
    {3, 6},
    {6, 9},
    {9, 12},
    {12, 15},
    {15, 18},
    {21, 31},
    {31, 31},
};

static const u16 sMoves_TotalPreparation[] =
{
    MOVE_SWORDS_DANCE, MOVE_GROWTH, MOVE_MEDITATE, MOVE_AGILITY, MOVE_DOUBLE_TEAM, MOVE_HARDEN,
    MOVE_MINIMIZE, MOVE_WITHDRAW, MOVE_DEFENSE_CURL, MOVE_BARRIER, MOVE_FOCUS_ENERGY, MOVE_AMNESIA,
    MOVE_ACID_ARMOR, MOVE_SHARPEN, MOVE_CONVERSION, MOVE_CONVERSION_2, MOVE_BELLY_DRUM, MOVE_PSYCH_UP,
    MOVE_CHARGE, MOVE_SNATCH, MOVE_TAIL_GLOW, MOVE_COSMIC_POWER, MOVE_IRON_DEFENSE, MOVE_HOWL, MOVE_BULK_UP, MOVE_CALM_MIND, MOVE_DRAGON_DANCE,
    MOVE_NONE
};

static const u16 sMoves_ImpossibleToPredict[] =
{
    MOVE_MIMIC, MOVE_METRONOME, MOVE_MIRROR_MOVE, MOVE_TRANSFORM, MOVE_SUBSTITUTE, MOVE_SKETCH, MOVE_CURSE,
    MOVE_PRESENT, MOVE_FOLLOW_ME, MOVE_TRICK, MOVE_ROLE_PLAY, MOVE_ASSIST, MOVE_SKILL_SWAP, MOVE_CAMOUFLAGE,
    MOVE_NONE
};

static const u16 sMoves_WeakeningTheFoe[] =
{
    MOVE_SAND_ATTACK, MOVE_TAIL_WHIP, MOVE_LEER, MOVE_GROWL, MOVE_STRING_SHOT, MOVE_SCREECH, MOVE_SMOKESCREEN, MOVE_KINESIS,
    MOVE_FLASH, MOVE_COTTON_SPORE, MOVE_SPITE, MOVE_SCARY_FACE, MOVE_CHARM, MOVE_KNOCK_OFF, MOVE_SWEET_SCENT, MOVE_FEATHER_DANCE,
    MOVE_FAKE_TEARS, MOVE_METAL_SOUND, MOVE_TICKLE,
    MOVE_NONE
};

static const u16 sMoves_HighRiskHighReturn[] =
{
    MOVE_GUILLOTINE, MOVE_HORN_DRILL, MOVE_DOUBLE_EDGE, MOVE_HYPER_BEAM, MOVE_COUNTER, MOVE_FISSURE,
    MOVE_BIDE, MOVE_SELF_DESTRUCT, MOVE_SKY_ATTACK, MOVE_EXPLOSION, MOVE_FLAIL, MOVE_REVERSAL, MOVE_DESTINY_BOND,
    MOVE_PERISH_SONG, MOVE_PAIN_SPLIT, MOVE_MIRROR_COAT, MOVE_MEMENTO, MOVE_GRUDGE, MOVE_FACADE, MOVE_FOCUS_PUNCH,
    MOVE_BLAST_BURN, MOVE_HYDRO_CANNON, MOVE_OVERHEAT, MOVE_FRENZY_PLANT, MOVE_PSYCHO_BOOST, MOVE_VOLT_TACKLE,
    MOVE_NONE
};

static const u16 sMoves_Endurance[] =
{
    MOVE_MIST, MOVE_RECOVER, MOVE_LIGHT_SCREEN, MOVE_HAZE, MOVE_REFLECT, MOVE_SOFT_BOILED, MOVE_REST, MOVE_PROTECT,
    MOVE_DETECT, MOVE_ENDURE, MOVE_MILK_DRINK, MOVE_HEAL_BELL, MOVE_SAFEGUARD, MOVE_BATON_PASS, MOVE_MORNING_SUN,
    MOVE_SYNTHESIS, MOVE_MOONLIGHT, MOVE_SWALLOW, MOVE_WISH, MOVE_INGRAIN, MOVE_MAGIC_COAT, MOVE_RECYCLE, MOVE_REFRESH,
    MOVE_MUD_SPORT, MOVE_SLACK_OFF, MOVE_AROMATHERAPY, MOVE_WATER_SPORT,
    MOVE_NONE
};

static const u16 sMoves_SlowAndSteady[] =
{
    MOVE_SING, MOVE_SUPERSONIC, MOVE_DISABLE, MOVE_LEECH_SEED, MOVE_POISON_POWDER, MOVE_STUN_SPORE, MOVE_SLEEP_POWDER,
    MOVE_THUNDER_WAVE, MOVE_TOXIC, MOVE_HYPNOSIS, MOVE_CONFUSE_RAY, MOVE_GLARE, MOVE_POISON_GAS, MOVE_LOVELY_KISS, MOVE_SPORE,
    MOVE_SPIDER_WEB, MOVE_SWEET_KISS, MOVE_SPIKES, MOVE_SWAGGER, MOVE_MEAN_LOOK, MOVE_ATTRACT, MOVE_ENCORE, MOVE_TORMENT,
    MOVE_FLATTER, MOVE_WILL_O_WISP, MOVE_TAUNT, MOVE_YAWN, MOVE_IMPRISON, MOVE_SNATCH, MOVE_TEETER_DANCE, MOVE_GRASS_WHISTLE, MOVE_BLOCK,
    MOVE_NONE
};

static const u16 sMoves_DependsOnTheBattlesFlow[] =
{
    MOVE_SANDSTORM, MOVE_RAIN_DANCE, MOVE_SUNNY_DAY, MOVE_HAIL, MOVE_WEATHER_BALL,
    MOVE_NONE
};

static const u16 *const sMoveStyles[FACTORY_NUM_STYLES] =
{
    [FACTORY_STYLE_PREPARATION]   = sMoves_TotalPreparation,
    [FACTORY_STYLE_SLOW_STEADY]   = sMoves_SlowAndSteady,
    [FACTORY_STYLE_ENDURANCE]     = sMoves_Endurance,
    [FACTORY_STYLE_HIGH_RISK]     = sMoves_HighRiskHighReturn,
    [FACTORY_STYLE_WEAKENING]     = sMoves_WeakeningTheFoe,
    [FACTORY_STYLE_UNPREDICTABLE] = sMoves_ImpossibleToPredict,
    [FACTORY_STYLE_WEATHER]       = sMoves_DependsOnTheBattlesFlow,
};

// Moves that the team needs for its style to be this one
static const u8 sRequiredMoveCounts[FACTORY_NUM_STYLES] =
{
    [FACTORY_STYLE_PREPARATION]   = 3,
    [FACTORY_STYLE_SLOW_STEADY]   = 3,
    [FACTORY_STYLE_ENDURANCE]     = 3,
    [FACTORY_STYLE_HIGH_RISK]     = 2,
    [FACTORY_STYLE_WEAKENING]     = 2,
    [FACTORY_STYLE_UNPREDICTABLE] = 2,
    [FACTORY_STYLE_WEATHER]       = 2,
};

static const u8 sText_StyleUnrestrained[] = _("The favorite battle style appears\nto be free-spirited and\lunrestrained.");
static const u8 sText_StyleTotalPreparation[] = _("The favorite battle style appears\nto be one based on total\lpreparation.");
static const u8 sText_StyleSlowAndSteady[] = _("The favorite battle style appears\nto be slow and steady.");
static const u8 sText_StyleEndurance[] = _("The favorite battle style appears\nto be one of endurance.");
static const u8 sText_StyleHighRisk[] = _("The favorite battle style appears\nto be high risk, high return.");
static const u8 sText_StyleWeakenFoe[] = _("The favorite battle style appears\nto be weakening the foe to start.");
static const u8 sText_StyleImpossibleToPredict[] = _("The favorite battle style appears\nto be impossible to predict.");
static const u8 sText_StyleDependsOnFlow[] = _("The favorite battle style appears\nto depend on the battle's flow.");
static const u8 sText_StyleFlexible[] = _("The favorite battle style appears\nto be flexibly adaptable to the\lsituation.");
static const u8 sText_SkilledInType[] = _("The TRAINER is apparently skilled in\nthe handling of the {STR_VAR_1} type.");
static const u8 sText_NoFavoriteType[] = _("The TRAINER appears to have no\nclear favorites when it comes to\ltype.");

static const u8 *const sStyleTexts[FACTORY_NUM_STYLES] =
{
    [FACTORY_STYLE_NONE] = sText_StyleUnrestrained,
    [FACTORY_STYLE_PREPARATION] = sText_StyleTotalPreparation,
    [FACTORY_STYLE_SLOW_STEADY] = sText_StyleSlowAndSteady,
    [FACTORY_STYLE_ENDURANCE] = sText_StyleEndurance,
    [FACTORY_STYLE_HIGH_RISK] = sText_StyleHighRisk,
    [FACTORY_STYLE_WEAKENING] = sText_StyleWeakenFoe,
    [FACTORY_STYLE_UNPREDICTABLE] = sText_StyleImpossibleToPredict,
    [FACTORY_STYLE_WEATHER] = sText_StyleDependsOnFlow,
};

// gTypeNames has some abbreviated
static const u8 sTypeNames[NUMBER_OF_MON_TYPES][9] =
{
    [TYPE_NORMAL] = _("NORMAL"),
    [TYPE_FIGHTING] = _("FIGHTING"),
    [TYPE_FLYING] = _("FLYING"),
    [TYPE_POISON] = _("POISON"),
    [TYPE_GROUND] = _("GROUND"),
    [TYPE_ROCK] = _("ROCK"),
    [TYPE_BUG] = _("BUG"),
    [TYPE_GHOST] = _("GHOST"),
    [TYPE_STEEL] = _("STEEL"),
    [TYPE_FIRE] = _("FIRE"),
    [TYPE_WATER] = _("WATER"),
    [TYPE_GRASS] = _("GRASS"),
    [TYPE_ELECTRIC] = _("ELECTRIC"),
    [TYPE_PSYCHIC] = _("PSYCHIC"),
    [TYPE_ICE] = _("ICE"),
    [TYPE_DRAGON] = _("DRAGON"),
    [TYPE_DARK] = _("DARK"),
};

bool8 IsFactoryChallengeInProgress(void)
{
    return IsFrontierChallengeInProgress() && VarGet(VAR_FRONTIER_FACILITY) == FRONTIER_FACILITY_FACTORY;
}

static u16 *GetRentsCount(void)
{
    return &gSaveBlock2Ptr->frontier.factoryRentsCount[VarGet(VAR_FRONTIER_BATTLE_MODE) == FRONTIER_MODE_DOUBLES];
}

void ResetFactoryRentsCount(void)
{
    *GetRentsCount() = 0;
}

static void AddRent(void)
{
    u16 *count = GetRentsCount();

    if (*count < MAX_STREAK)
        (*count)++;
}

// How many of the Pokémon to choose from are as good as the ones of the next challenge
static u8 GetBetterRentalsCount(void)
{
    u16 rents = *GetRentsCount();

    if (rents < 15)
        return 0;
    else if (rents < 22)
        return 1;
    else if (rents < 29)
        return 2;
    else if (rents < 36)
        return 3;
    else if (rents < 43)
        return 4;
    else
        return 5;
}

static u8 GetFixedIV(u16 challengeNum, bool8 isLastBattle)
{
    if (challengeNum >= ARRAY_COUNT(sFixedIVs))
        challengeNum = ARRAY_COUNT(sFixedIVs) - 1;
    return sFixedIVs[challengeNum][isLastBattle];
}

static u16 GetRandomMonId(u16 challengeNum)
{
    const u16 *range;

    if (challengeNum >= ARRAY_COUNT(sMonRanges))
        challengeNum = ARRAY_COUNT(sMonRanges) - 1;
    range = sMonRanges[challengeNum];
    return range[0] + Random() % (range[1] - range[0] + 1);
}

// No team has two of the same species, nor two with the same held item
static bool8 CanJoinTeam(u16 monId, const u16 *team, u8 count)
{
    s32 i;
    const struct FacilityMon *mon = &gBattleFrontierMons[monId];

    if (mon->species == SPECIES_UNOWN)
        return FALSE;
    for (i = 0; i < count; i++)
    {
        const struct FacilityMon *other = &gBattleFrontierMons[team[i]];

        if (other->species == mon->species)
            return FALSE;
        if (other->itemTableId == mon->itemTableId && mon->itemTableId != BATTLE_FRONTIER_ITEM_NONE)
            return FALSE;
    }
    return TRUE;
}

static bool8 IsSpeciesInRentals(u16 species)
{
    s32 i;

    for (i = 0; i < FACTORY_RENTAL_CHOICES; i++)
    {
        if (gBattleFrontierMons[gSaveBlock2Ptr->frontier.rentalMons[i].monId].species == species)
            return TRUE;
    }
    return FALSE;
}

void GenerateFactoryRentals(void)
{
    s32 i;
    u16 monIds[FACTORY_RENTAL_CHOICES];
    u8 betterCount = GetBetterRentalsCount();

    for (i = 0; i < FACTORY_RENTAL_CHOICES; i++)
    {
        u16 challengeNum = GetFrontierChallengeNum() + (i < betterCount);

        do
        {
            monIds[i] = GetRandomMonId(challengeNum);
        } while (!CanJoinTeam(monIds[i], monIds, i));
        gSaveBlock2Ptr->frontier.rentalMons[i].monId = monIds[i];
        gSaveBlock2Ptr->frontier.rentalMons[i].fixedIV = GetFixedIV(challengeNum, FALSE);
    }
}

// Of other species than the player's and the last opponent's, so that a swap never leaves the
// player with two of the same
void ChooseFactoryOpponentMons(void)
{
    s32 i;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        do
        {
            sOpponentMonIds[i] = GetRandomMonId(GetFrontierChallengeNum());
        } while (!CanJoinTeam(sOpponentMonIds[i], sOpponentMonIds, i)
              || IsSpeciesInRentals(gBattleFrontierMons[sOpponentMonIds[i]].species));
    }
}

void FillFactoryOpponentParty(void)
{
    s32 i;
    u8 fixedIV;

    if (gTrainerBattleOpponent_A == TRAINER_FRONTIER_BRAIN)
    {
        // Noland uses rental Pokémon too
        ChooseFactoryOpponentMons();
        fixedIV = GetFixedIV(GetFrontierChallengeNum() + 2, FALSE);
    }
    else
    {
        fixedIV = GetFixedIV(GetFrontierChallengeNum(), gSaveBlock2Ptr->frontier.curChallengeBattleNum == FRONTIER_STAGES_PER_CHALLENGE - 1);
    }

    // They can become the player's
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        CreateFacilityMon(&gEnemyParty[i], &gBattleFrontierMons[sOpponentMonIds[i]], fixedIV, T1_READ_32(gSaveBlock2Ptr->playerTrainerId));
}

// The player's party stays in the save data
void RentFactoryMons(void)
{
    ZeroPlayerPartyMons();
    DoBattleFactorySelectScreen();
}

void SwapFactoryMons(void)
{
    DoBattleFactorySwapScreen();
}

u16 CreateFactoryRentalChoice(u8 choice, struct Pokemon *mon)
{
    const struct RentalMon *rental = &gSaveBlock2Ptr->frontier.rentalMons[choice];

    CreateFacilityMon(mon, &gBattleFrontierMons[rental->monId], rental->fixedIV, T1_READ_32(gSaveBlock2Ptr->playerTrainerId));
    return rental->monId;
}

static void SaveRentalMon(u8 slot, u16 monId, struct Pokemon *mon)
{
    struct RentalMon *rental = &gSaveBlock2Ptr->frontier.rentalMons[slot];

    rental->monId = monId;
    rental->fixedIV = GetMonData(mon, MON_DATA_ATK_IV, NULL);
    rental->personality = GetMonData(mon, MON_DATA_PERSONALITY, NULL);
}

void SetFactoryRental(u8 slot, u16 monId, struct Pokemon *mon)
{
    gPlayerParty[slot] = *mon;
    SaveRentalMon(slot, monId, mon);
    if (slot == FRONTIER_PARTY_SIZE - 1)
        AddRent();
    CalculatePlayerPartyCount();
}

void SwapFactoryRental(u8 slot, u8 opponentSlot)
{
    struct RentalMon *rentals = gSaveBlock2Ptr->frontier.rentalMons;

    gPlayerParty[slot] = gEnemyParty[opponentSlot];
    rentals[slot] = rentals[FRONTIER_PARTY_SIZE + opponentSlot];
    AddRent();
}

static void CreateRentalMon(struct Pokemon *mon, const struct RentalMon *rental)
{
    CreateFacilityMonWithPersonality(mon, &gBattleFrontierMons[rental->monId], rental->fixedIV, rental->personality, T1_READ_32(gSaveBlock2Ptr->playerTrainerId));
}

// After a win. Also gives the player's Pokémon the held items that they used or lost back.
void PrepareFactorySwap(void)
{
    s32 i;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        struct RentalMon *rentals = gSaveBlock2Ptr->frontier.rentalMons;
        u16 heldItem = GetFacilityMonHeldItem(&gBattleFrontierMons[rentals[i].monId]);

        SetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, &heldItem);
        SaveRentalMon(FRONTIER_PARTY_SIZE + i, sOpponentMonIds[i], &gEnemyParty[i]);
        CreateRentalMon(&gEnemyParty[i], &rentals[FRONTIER_PARTY_SIZE + i]);
    }
}

void ResumeFactoryChallenge(void)
{
    s32 i;

    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        CreateRentalMon(&gPlayerParty[i], &gSaveBlock2Ptr->frontier.rentalMons[i]);
        CreateRentalMon(&gEnemyParty[i], &gSaveBlock2Ptr->frontier.rentalMons[FRONTIER_PARTY_SIZE + i]);
    }
    CalculatePlayerPartyCount();
}

// The type that more Pokémon of the next opponent have than any other one
void BufferFactoryTypeHint(void)
{
    s32 i;
    u8 counts[NUMBER_OF_MON_TYPES];
    u8 favorite = 0;
    bool8 isTied = FALSE;

    for (i = 0; i < NUMBER_OF_MON_TYPES; i++)
        counts[i] = 0;
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        const u8 *types = gSpeciesInfo[gBattleFrontierMons[sOpponentMonIds[i]].species].types;

        counts[types[0]]++;
        if (types[1] != types[0])
            counts[types[1]]++;
    }
    for (i = 1; i < NUMBER_OF_MON_TYPES; i++)
    {
        if (counts[i] > counts[favorite])
        {
            favorite = i;
            isTied = FALSE;
        }
        else if (counts[i] == counts[favorite])
        {
            isTied = TRUE;
        }
    }

    StringCopy(gStringVar1, sTypeNames[favorite]);
    StringExpandPlaceholders(gStringVar4, isTied ? sText_NoFavoriteType : sText_SkilledInType);
}

static u8 GetMoveStyle(u16 move)
{
    s32 i, j;

    for (i = FACTORY_STYLE_NONE + 1; i < FACTORY_NUM_STYLES; i++)
    {
        for (j = 0; sMoveStyles[i][j] != MOVE_NONE; j++)
        {
            if (sMoveStyles[i][j] == move)
                return i;
        }
    }
    return FACTORY_STYLE_NONE;
}

void BufferFactoryStyleHint(void)
{
    s32 i, j;
    u8 counts[FACTORY_NUM_STYLES];
    u8 style = FACTORY_STYLE_NONE;
    u8 stylesCount = 0;

    for (i = 0; i < FACTORY_NUM_STYLES; i++)
        counts[i] = 0;
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        for (j = 0; j < MAX_MON_MOVES; j++)
            counts[GetMoveStyle(gBattleFrontierMons[sOpponentMonIds[i]].moves[j])]++;
    }
    for (i = FACTORY_STYLE_NONE + 1; i < FACTORY_NUM_STYLES; i++)
    {
        if (counts[i] >= sRequiredMoveCounts[i])
        {
            style = i;
            stylesCount++;
        }
    }
    StringCopy(gStringVar4, stylesCount > 2 ? sText_StyleFlexible : sStyleTexts[style]);
}
