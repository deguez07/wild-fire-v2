#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_pike.h"
#include "battle_tower.h"
#include "easy_chat.h"
#include "event_data.h"
#include "field_camera.h"
#include "fieldmap.h"
#include "frontier_util.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon.h"
#include "random.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "task.h"
#include "constants/abilities.h"
#include "constants/battle_pike.h"
#include "constants/easy_chat.h"
#include "constants/event_objects.h"
#include "constants/layouts.h"
#include "constants/maps.h"
#include "constants/metatile_labels.h"
#include "constants/moves.h"

// The Battle Pike's rooms: which one is behind each door, the hint about one of them, and what
// happens to the player's Pokémon there. They aren't healed between rooms, and what they use of
// their held items is gone until the challenge ends.
// Scripts use it through the pike_* macros in asm/macros/battle_frontier.inc.

struct PikeNpc
{
    u8 graphicsId;
    u8 speeches[3];
};

struct PikeStatus
{
    u8 status1;
    u8 chance; // Out of 100
};

struct PikeWildMon
{
    u16 species;
    u16 moves[MAX_MON_MOVES];
};

#define tState     data[0]
#define tFlashes   data[1]
#define tFade      data[2]

static EWRAM_DATA u8 sRoomType = 0;
static EWRAM_DATA u8 sNpcId = 0;
static EWRAM_DATA u8 sStatusId = 0;
static EWRAM_DATA u8 sStatusMon = 0;

#include "data/battle_frontier/battle_pike_npcs.h"

static const u8 sRoomHints[] =
{
    [PIKE_ROOM_SINGLE_BATTLE] = PIKE_HINT_PEOPLE,
    [PIKE_ROOM_HEAL_FULL]     = PIKE_HINT_PEOPLE,
    [PIKE_ROOM_NPC]           = PIKE_HINT_WHISPERING,
    [PIKE_ROOM_STATUS]        = PIKE_HINT_NOSTALGIA,
    [PIKE_ROOM_HEAL_PART]     = PIKE_HINT_NOSTALGIA,
    [PIKE_ROOM_WILD_MONS]     = PIKE_HINT_POKEMON,
    [PIKE_ROOM_HARD_BATTLE]   = PIKE_HINT_POKEMON,
    [PIKE_ROOM_DOUBLE_BATTLE] = PIKE_HINT_WHISPERING,
    [PIKE_ROOM_BRAIN]         = PIKE_HINT_BRAIN,
};

// Every door leads to the Pike Queen. How many Pokémon are healed before battling her is the luck
static const u8 sHealsBeforePikeQueen[][3] =
{
    {2, 1, 0},
    {2, 0, 1},
    {1, 2, 0},
    {1, 0, 2},
    {0, 2, 1},
    {0, 1, 2},
};

static const struct PikeStatus sStatuses[] =
{
    [PIKE_STATUS_FREEZE]    = {STATUS1_FREEZE, 25},
    [PIKE_STATUS_BURN]      = {STATUS1_BURN, 10},
    [PIKE_STATUS_TOXIC]     = {STATUS1_TOXIC_POISON, 35},
    [PIKE_STATUS_PARALYSIS] = {STATUS1_PARALYSIS, 20},
    [PIKE_STATUS_SLEEP]     = {STATUS1_SLEEP, 10},
};

static const struct PikeWildMon sWildMons[] =
{
    {SPECIES_SEVIPER, {MOVE_TOXIC, MOVE_GLARE, MOVE_POISON_FANG, MOVE_SLUDGE_BOMB}},
    {SPECIES_MILOTIC, {MOVE_TOXIC, MOVE_HYPNOSIS, MOVE_BODY_SLAM, MOVE_ICE_BEAM}},
};

// The most common one. Another one after every 20 challenges in a row
static const struct PikeWildMon sStreakWildMons[] =
{
    {SPECIES_DUSCLOPS, {MOVE_WILL_O_WISP, MOVE_MEAN_LOOK, MOVE_TOXIC, MOVE_ICE_BEAM}},
    {SPECIES_ELECTRODE, {MOVE_EXPLOSION, MOVE_SELF_DESTRUCT, MOVE_THUNDER, MOVE_TOXIC}},
    {SPECIES_BRELOOM, {MOVE_SPORE, MOVE_STUN_SPORE, MOVE_POISON_POWDER, MOVE_HIDDEN_POWER}},
    {SPECIES_WOBBUFFET, {MOVE_COUNTER, MOVE_MIRROR_COAT, MOVE_SAFEGUARD, MOVE_ENCORE}},
};

static u8 GetRoomNum(void)
{
    return gSaveBlock2Ptr->frontier.curChallengeBattleNum;
}

// In the rooms where the player walks around, from the first choice of a door to the last room
bool8 InBattlePike(void)
{
    return gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_THREE_PATH_ROOM
        || gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_NORMAL
        || gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS;
}

bool8 InPikeWildMonRoom(void)
{
    return gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS;
}

void IsInBattlePike(void)
{
    gSpecialVar_Result = InBattlePike();
}

static bool8 IsMonAlive(struct Pokemon *mon)
{
    return GetMonData(mon, MON_DATA_HP, NULL) != 0;
}

// Without a status condition
static bool8 IsMonHealthy(struct Pokemon *mon)
{
    return IsMonAlive(mon) && GetAilmentFromStatus(GetMonData(mon, MON_DATA_STATUS, NULL)) == AILMENT_NONE;
}

static bool8 CanMonBeHealed(struct Pokemon *mon)
{
    s32 i;
    u8 ppBonuses = GetMonData(mon, MON_DATA_PP_BONUSES, NULL);

    if (GetMonData(mon, MON_DATA_HP, NULL) < GetMonData(mon, MON_DATA_MAX_HP, NULL) || !IsMonHealthy(mon))
        return TRUE;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (GetMonData(mon, MON_DATA_PP1 + i, NULL) < CalculatePPWithBonus(GetMonData(mon, MON_DATA_MOVE1 + i, NULL), ppBonuses, i))
            return TRUE;
    }
    return FALSE;
}

static u8 CountMons(bool8 (*condition)(struct Pokemon *mon))
{
    s32 i;
    u8 count = 0;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        count += condition(&gPlayerParty[i]);
    return count;
}

static void ShufflePartySlots(u8 *slots)
{
    s32 i;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        slots[i] = i;
    for (i = FRONTIER_PARTY_SIZE - 1; i > 0; i--)
    {
        u8 temp;
        u8 j = Random() % (i + 1);

        SWAP(slots[i], slots[j], temp);
    }
}

// Which ones is a matter of luck, but only among those that need it
static void HealPikeMons(u8 count)
{
    s32 i;
    u8 slots[FRONTIER_PARTY_SIZE];

    ShufflePartySlots(slots);
    for (i = 0; i < FRONTIER_PARTY_SIZE && count != 0; i++)
    {
        if (CanMonBeHealed(&gPlayerParty[slots[i]]))
        {
            HealPokemon(&gPlayerParty[slots[i]]);
            count--;
        }
    }
}

void HealOneOrTwoPikeMons(void)
{
    u8 needed = CountMons(CanMonBeHealed);

    gSpecialVar_Result = Random() % 2 + 1;
    if (gSpecialVar_Result > needed && needed != 0)
        gSpecialVar_Result = needed;
    HealPikeMons(gSpecialVar_Result);
}

// Expects the door in gSpecialVar_0x8007
void HealBeforePikeQueen(void)
{
    gSpecialVar_Result = sHealsBeforePikeQueen[gSaveBlock2Ptr->frontier.pikeHintedDoor][gSpecialVar_0x8007];
    HealPikeMons(gSpecialVar_Result);
}

static bool8 CanMonGetStatus(struct Pokemon *mon, u8 statusId)
{
    u16 species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    u8 type1 = gSpeciesInfo[species].types[0];
    u8 type2 = gSpeciesInfo[species].types[1];
    u8 ability = GetMonAbility(mon);

    switch (statusId)
    {
    case PIKE_STATUS_FREEZE:
        return type1 != TYPE_ICE && type2 != TYPE_ICE && ability != ABILITY_MAGMA_ARMOR;
    case PIKE_STATUS_BURN:
        return type1 != TYPE_FIRE && type2 != TYPE_FIRE && ability != ABILITY_WATER_VEIL;
    case PIKE_STATUS_TOXIC:
        return type1 != TYPE_POISON && type2 != TYPE_POISON && type1 != TYPE_STEEL && type2 != TYPE_STEEL && ability != ABILITY_IMMUNITY;
    case PIKE_STATUS_PARALYSIS: // From Thunder Wave
        return type1 != TYPE_GROUND && type2 != TYPE_GROUND && type1 != TYPE_ELECTRIC && type2 != TYPE_ELECTRIC && ability != ABILITY_LIMBER;
    default:
        return ability != ABILITY_INSOMNIA && ability != ABILITY_VITAL_SPIRIT;
    }
}

static u8 GetRandomStatus(void)
{
    u8 statusId = 0;
    u8 random = Random() % 100;

    while (random >= sStatuses[statusId].chance)
    {
        random -= sStatuses[statusId].chance;
        statusId++;
    }
    return statusId;
}

// To more Pokémon the further the challenge is. There's always one that isn't immune, because
// no Pokémon is immune to all five
static void InflictPikeStatus(void)
{
    s32 i;
    u8 slots[FRONTIER_PARTY_SIZE];
    struct Pokemon *targets[FRONTIER_PARTY_SIZE];
    u8 numTargets = 0;
    u8 maxTargets = GetRoomNum() <= 4 ? 1 : GetRoomNum() <= 9 ? 2 : 3;

    ShufflePartySlots(slots);
    for (i = 0; i < FRONTIER_PARTY_SIZE && numTargets < maxTargets; i++)
    {
        if (IsMonHealthy(&gPlayerParty[slots[i]]))
            targets[numTargets++] = &gPlayerParty[slots[i]];
    }
    if (numTargets == 0)
        return;

    do
    {
        sStatusId = GetRandomStatus();
        for (i = 0; i < numTargets; i++)
        {
            if (CanMonGetStatus(targets[i], sStatusId))
                break;
        }
    } while (i == numTargets);

    for (i = 0; i < numTargets; i++)
    {
        u32 status = sStatuses[sStatusId].status1;

        if (CanMonGetStatus(targets[i], sStatusId))
            SetMonData(targets[i], MON_DATA_STATUS, &status);
    }

    if (sStatusId == PIKE_STATUS_FREEZE || (sStatusId == PIKE_STATUS_BURN && Random() % 2 == 0))
        sStatusMon = PIKE_STATUSMON_DUSCLOPS;
    else
        sStatusMon = PIKE_STATUSMON_KIRLIA;
}

void GetPikeStatus(void)
{
    gSpecialVar_Result = sStatusId;
}

void GetPikeStatusMon(void)
{
    gSpecialVar_Result = sStatusMon;
}

// Not one that would have no effect, nor one of those that the given hint is for
static u8 GetRandomRoomType(u8 excludedHint)
{
    s32 i;
    u8 types[NUM_PIKE_ROOM_TYPES];
    u8 count = 0;

    for (i = 0; i < NUM_PIKE_ROOM_TYPES; i++)
    {
        if (sRoomHints[i] == excludedHint)
            continue;
        if (i == PIKE_ROOM_DOUBLE_BATTLE && CountMons(IsMonAlive) < 2)
            continue;
        if (i == PIKE_ROOM_STATUS && CountMons(IsMonHealthy) == 0)
            continue;
        if ((i == PIKE_ROOM_HEAL_FULL || i == PIKE_ROOM_HEAL_PART) && gSaveBlock2Ptr->frontier.pikeNoHealingRooms)
            continue;
        types[count++] = i;
    }
    return types[Random() % count];
}

// Decides what's behind one of the doors before the player chooses. Returns TRUE if it's the Pike
// Queen, who is behind all of them
void SetPikeHint(void)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    gSpecialVar_Result = GetFrontierBrainStatusAfterWins(1) != FRONTIER_BRAIN_NOT_READY;
    if (gSpecialVar_Result)
    {
        frontier->pikeHintedRoomType = PIKE_ROOM_BRAIN;
        frontier->pikeHintedDoor = Random() % ARRAY_COUNT(sHealsBeforePikeQueen);
    }
    else
    {
        frontier->pikeHintedRoomType = GetRandomRoomType(PIKE_HINT_NONE);
        frontier->pikeHintedDoor = Random() % 3;
    }
}

void GetPikeHint(void)
{
    gSpecialVar_Result = sRoomHints[gSaveBlock2Ptr->frontier.pikeHintedRoomType];
}

void GetPikeHintedDoor(void)
{
    gSpecialVar_Result = gSaveBlock2Ptr->frontier.pikeHintedDoor;
}

// Expects the door in gSpecialVar_0x8007
void EnterPikeRoom(void)
{
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    if (frontier->pikeHintedRoomType == PIKE_ROOM_BRAIN || gSpecialVar_0x8007 == frontier->pikeHintedDoor)
        sRoomType = frontier->pikeHintedRoomType;
    else
        sRoomType = GetRandomRoomType(sRoomHints[frontier->pikeHintedRoomType]);

    if (sRoomType == PIKE_ROOM_STATUS)
        InflictPikeStatus();
    gSpecialVar_Result = sRoomType;
}

void GetPikeRoomType(void)
{
    gSpecialVar_Result = sRoomType;
}

// The next room can only be for healing if it's of use
void LeavePikeRoom(void)
{
    gSaveBlock2Ptr->frontier.pikeNoHealingRooms = CountMons(CanMonBeHealed) == 0;
}

// Makes OBJ_EVENT_GFX_VAR_0 and 1 the sprites of who is in the room
void SetPikeRoomObjects(void)
{
    u8 gfx0 = OBJ_EVENT_GFX_TEALA;
    u8 gfx1 = OBJ_EVENT_GFX_TEALA;

    switch (sRoomType)
    {
    case PIKE_ROOM_NPC:
        sNpcId = Random() % ARRAY_COUNT(sPikeNpcs);
        gfx0 = sPikeNpcs[sNpcId].graphicsId;
        break;
    case PIKE_ROOM_STATUS:
        gfx0 = OBJ_EVENT_GFX_GENTLEMAN;
        gfx1 = sStatusMon == PIKE_STATUSMON_DUSCLOPS ? OBJ_EVENT_GFX_DUSCLOPS : OBJ_EVENT_GFX_KIRLIA;
        break;
    case PIKE_ROOM_HEAL_PART:
        gfx0 = OBJ_EVENT_GFX_GENTLEMAN;
        break;
    }
    VarSet(VAR_OBJ_GFX_ID_0, gfx0);
    VarSet(VAR_OBJ_GFX_ID_1, gfx1);

    // These change the variables again
    if (sRoomType == PIKE_ROOM_BRAIN)
        SetFrontierBrainObject();
    else if (sRoomType == PIKE_ROOM_SINGLE_BATTLE || sRoomType == PIKE_ROOM_HARD_BATTLE || sRoomType == PIKE_ROOM_DOUBLE_BATTLE)
        SetNextPikeOpponents(sRoomType);
}

void BufferPikeNpcSpeech(void)
{
    u8 stage = GetRoomNum() <= 4 ? 0 : GetRoomNum() <= 10 ? 1 : 2;

    FrontierSpeechToString(sPikeNpcSpeeches[sPikeNpcs[sNpcId].speeches[stage]]);
}

// With the whole party, before saving
void StartPikeChallenge(void)
{
    s32 i;
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    frontier->curChallengeBattleNum = 1;
    frontier->pikeNoHealingRooms = TRUE;
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        frontier->pikeHeldItems[i] = GetMonData(&gPlayerParty[frontier->selectedPartyMons[i] - 1], MON_DATA_HELD_ITEM, NULL);
    gBattleOutcome = 0;
}

// After the challenge, in the whole party
void RestorePikeHeldItems(void)
{
    s32 i;
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        SetMonData(&gPlayerParty[frontier->selectedPartyMons[i] - 1], MON_DATA_HELD_ITEM, &frontier->pikeHeldItems[i]);
}

// Level 100, like everyone else in the Battle Frontier. The leading Pokémon's Keen Eye or
// Intimidate scares half of them away. Returns FALSE if it does.
bool8 TryGeneratePikeWildMon(bool8 checkAbility)
{
    s32 i;
    const struct PikeWildMon *wildMon;
    u8 random = Random() % 100;
    u8 ability = GetMonAbility(&gPlayerParty[0]);

    if (checkAbility && (ability == ABILITY_KEEN_EYE || ability == ABILITY_INTIMIDATE) && Random() % 2 == 0)
        return FALSE;

    if (random < 26)
        wildMon = &sWildMons[0];
    else if (random < 52)
        wildMon = &sWildMons[1];
    else
        wildMon = &sStreakWildMons[min((GetFrontierWinStreak() - 1) / (20 * NUM_PIKE_ROOMS), ARRAY_COUNT(sStreakWildMons) - 1)];

    ZeroEnemyPartyMons();
    CreateMonWithNature(&gEnemyParty[0], wildMon->species, FRONTIER_LEVEL, USE_RANDOM_IVS, Random() % NUM_NATURES);
    for (i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(&gEnemyParty[0], wildMon->moves[i], i);
    return TRUE;
}

// Three times to gray and back, when the Pokémon in the room attacks. Continues the script
static void Task_FlashPikeScreen(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (tState == 0)
    {
        tFade += 2;
        if (tFade == 16)
            tState = 1;
    }
    else
    {
        tFade -= 2;
        if (tFade == 0)
        {
            tState = 0;
            tFlashes++;
        }
    }
    BlendPalettes(PALETTES_ALL, tFade, RGB(11, 11, 11));
    if (tFlashes == 3)
    {
        ScriptContext_Enable();
        DestroyTask(taskId);
    }
}

void FlashPikeScreen(void)
{
    CreateTask(Task_FlashPikeScreen, 2);
}

#undef tState
#undef tFlashes
#undef tFade

#define CURTAIN_WIDTH  3
#define CURTAIN_HEIGHT 4
#define CURTAIN_FRAMES 3
#define METATILES_PER_ROW 8 // In the tileset, where the frames are one under the other
#define tFrame data[0]
#define tTimer data[1]

// The one that falls behind the player at the way out of a room, who is hidden in it
static void Task_CloseBattlePikeCurtain(u8 taskId)
{
    s32 x, y;
    s16 *data = gTasks[taskId].data;

    if (++tTimer < 4)
        return;

    tTimer = 0;
    for (y = 0; y < CURTAIN_HEIGHT; y++)
    {
        for (x = 0; x < CURTAIN_WIDTH; x++)
        {
            MapGridSetMetatileIdAt(gSaveBlock1Ptr->pos.x + x + MAP_OFFSET - 1,
                                   gSaveBlock1Ptr->pos.y + y + MAP_OFFSET - 3,
                                   METATILE_BattlePike_CurtainFrames_Start + x + (y + tFrame * CURTAIN_HEIGHT) * METATILES_PER_ROW);
        }
    }
    DrawWholeMapView();
    if (++tFrame == CURTAIN_FRAMES)
    {
        DestroyTask(taskId);
        ScriptContext_Enable();
    }
}

void CloseBattlePikeCurtain(void)
{
    CreateTask(Task_CloseBattlePikeCurtain, 8);
}
