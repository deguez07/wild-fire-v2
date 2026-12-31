#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_pyramid.h"
#include "battle_tower.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "field_screen_effect.h"
#include "fieldmap.h"
#include "frontier_util.h"
#include "item.h"
#include "item_menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "random.h"
#include "scanline_effect.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "sound.h"
#include "task.h"
#include "wild_encounter.h"
#include "constants/abilities.h"
#include "constants/battle_frontier.h"
#include "constants/battle_pyramid.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/item_menu.h"
#include "constants/items.h"
#include "constants/layouts.h"
#include "constants/maps.h"
#include "constants/metatile_labels.h"
#include "constants/moves.h"
#include "constants/songs.h"

// The Battle Pyramid's floors. Each one is made up of 16 squares, which are maps of their own with
// their Trainers and items, and all that's random in it comes from four numbers in the save data. So
// it can be built again after a battle or a rest, except for what happened there to its objects.
// Scripts use this through the pyramid_* and battlebag_* macros in asm/macros/battle_frontier.inc.

#define SQUARES_PER_ROW 4
#define NUM_SQUARES     (SQUARES_PER_ROW * SQUARES_PER_ROW)
#define SQUARE_SIZE     8 // Metatiles
#define NO_SQUARE       0xFF
#define OUT_OF_THE_MAP  0x7FFF // For the coordinates of objects that are not there

#define ABILITY_NUM_RANDOM 2

enum {
    POSITIONS_ANYWHERE,
    POSITIONS_AT_ENTRANCE, // And around it, if there's no room left
    POSITIONS_AT_EXIT,
    POSITIONS_NEAR_ENTRANCE, // Only around it
    POSITIONS_NEAR_EXIT,
};

enum {
    HINT_DIRECTION_UP,
    HINT_DIRECTION_LEFT,
    HINT_DIRECTION_RIGHT,
    HINT_DIRECTION_DOWN,
};

struct PyramidFloorTemplate
{
    u8 numItems;
    u8 numTrainers;
    u8 itemPositions;
    u8 trainerPositions;
    u8 runMultiplier; // 128 is as easy as anywhere else
    u8 squares[8];
};

struct PyramidWildMon
{
    u16 species;
    u8 abilityNum;
    u16 moves[MAX_MON_MOVES];
};

#define tState  data[0]
#define tFrames data[1]
#define tLeft   data[2]

extern const struct MapLayout *const gMapLayouts[];

#include "data/battle_frontier/battle_pyramid_floors.h"
#include "data/battle_frontier/battle_pyramid_wild_mons.h"
#include "data/battle_frontier/battle_pyramid_hints.h"

static const u16 sFloorPalettes[FRONTIER_STAGES_PER_CHALLENGE][16] = INCBIN_U16("graphics/battle_frontier/pyramid_floor.gbapal");

// Which of the round's Pokémon is in each of the usual 12 slots
static const u8 sWildMonSlots[FRONTIER_STAGES_PER_CHALLENGE][LAND_WILD_COUNT] =
{
    {0, 0, 0, 0, 1, 1, 2, 2, 2, 3, 2, 3},
    {1, 1, 1, 1, 2, 2, 3, 3, 3, 4, 4, 3},
    {2, 2, 2, 2, 3, 3, 4, 4, 4, 5, 4, 5},
    {3, 3, 3, 3, 4, 4, 5, 5, 5, 6, 5, 6},
    {4, 4, 4, 4, 5, 5, 6, 6, 6, 7, 6, 7},
    {5, 5, 5, 4, 6, 6, 7, 7, 7, 7, 7, 7},
    {7, 7, 6, 6, 6, 5, 5, 5, 4, 4, 4, 4},
};

static const u8 sWildEncounterRates[FRONTIER_STAGES_PER_CHALLENGE] = {4, 4, 4, 4, 4, 4, 8};

// Out of 100, added up
static const u8 sPickupChances[ITEMS_PER_ROUND] = {30, 40, 50, 60, 70, 80, 85, 90, 95, 100};

static u8 GetFloor(void)
{
    return min(gSaveBlock2Ptr->frontier.curChallengeBattleNum, FRONTIER_STAGES_PER_CHALLENGE - 1);
}

static u8 GetRound(void)
{
    return GetFrontierChallengeNum() % NUM_PYRAMID_ROUNDS;
}

// The floors have no other light than the player's, and the top is where the Pyramid King waits
bool8 InBattlePyramidFloor(void)
{
    return gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR;
}

bool8 InBattlePyramid(void)
{
    return InBattlePyramidFloor() || gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_TOP;
}

void IsInBattlePyramid(void)
{
    gSpecialVar_Result = InBattlePyramid();
}

void GetPyramidRound(void)
{
    gSpecialVar_Result = GetRound();
}

static const struct PyramidFloorTemplate *GetFloorTemplate(void)
{
    s32 i;
    const u8 (*chances)[2] = sFloorTemplateChances[GetFloor()];
    u8 random = gSaveBlock2Ptr->frontier.pyramidRandoms[3] % 100;

    for (i = 0; random >= chances[i][0]; i++)
        ;
    return &sFloorTemplates[chances[i][1]];
}

static void GetFloorSquares(u8 *squares)
{
    s32 i;
    const u16 *randoms = gSaveBlock2Ptr->frontier.pyramidRandoms;
    const struct PyramidFloorTemplate *template = GetFloorTemplate();
    u32 random = randoms[0] | (randoms[1] << 16);

    for (i = 0; i < NUM_SQUARES; i++)
    {
        if (i == NUM_SQUARES / 2)
            random = (randoms[2] | (randoms[3] << 16)) >> 8;
        squares[i] = template->squares[random % ARRAY_COUNT(template->squares)];
        random >>= 3;
    }
}

static u8 GetExitSquare(void)
{
    const u16 *randoms = gSaveBlock2Ptr->frontier.pyramidRandoms;

    if (randoms[0] % NUM_SQUARES == randoms[3] % NUM_SQUARES)
        return (randoms[0] + NUM_SQUARES - 1) % NUM_SQUARES;
    return randoms[0] % NUM_SQUARES;
}

static u8 GetEntranceSquare(void)
{
    const u16 *randoms = gSaveBlock2Ptr->frontier.pyramidRandoms;

    if (randoms[0] % NUM_SQUARES == randoms[3] % NUM_SQUARES)
        return (randoms[3] + 1) % NUM_SQUARES;
    return randoms[3] % NUM_SQUARES;
}

// Every square has a place for the exit. Only one becomes it, and the player comes in through
// another one, unless they return from a rest
void GeneratePyramidFloor(void)
{
    s32 i, x, y;
    u8 squares[NUM_SQUARES];
    u8 entrance = GetEntranceSquare();
    u8 exit = GetExitSquare();

    GetFloorSquares(squares);
    VMap.Xsize = SQUARES_PER_ROW * SQUARE_SIZE + MAP_OFFSET_W;
    VMap.Ysize = SQUARES_PER_ROW * SQUARE_SIZE + MAP_OFFSET_H;
    for (i = 0; i < NUM_SQUARES; i++)
    {
        const u16 *src = gMapLayouts[LAYOUT_BATTLE_PYRAMID_SQUARE01 - 1 + squares[i]]->map;
        s32 left = i % SQUARES_PER_ROW * SQUARE_SIZE;
        s32 top = i / SQUARES_PER_ROW * SQUARE_SIZE;

        for (y = top; y < top + SQUARE_SIZE; y++)
        {
            for (x = left; x < left + SQUARE_SIZE; x++)
            {
                u16 block = *src++;

                if ((block & MAPGRID_METATILE_ID_MASK) == METATILE_BattlePyramid_Exit && i != exit)
                {
                    block = (block & ~MAPGRID_METATILE_ID_MASK) | METATILE_BattlePyramid_Floor;
                    if (i == entrance && gSaveBlock2Ptr->frontier.challengeStatus != FRONTIER_STATUS_PAUSED)
                    {
                        gSaveBlock1Ptr->pos.x = x;
                        gSaveBlock1Ptr->pos.y = y;
                    }
                }
                VMap.map[(y + MAP_OFFSET) * VMap.Xsize + x + MAP_OFFSET] = block;
            }
        }
    }
}

// The coordinates include MAP_OFFSET
bool8 IsPyramidExitAt(s16 x, s16 y)
{
    return InBattlePyramidFloor() && MapGridGetMetatileIdAt(x, y) == METATILE_BattlePyramid_Exit;
}

// Everyone's floor looks different
void LoadPyramidFloorPalette(void)
{
    LoadPalette(sFloorPalettes[GetFloor()], BG_PLTT_ID(6), PLTT_SIZE_4BPP);
}

static bool8 IsItemTemplate(const struct ObjectEventTemplate *template)
{
    return template->graphicsId == OBJ_EVENT_GFX_ITEM_BALL;
}

static bool8 IsTemplateAt(s16 x, s16 y, u8 numObjects)
{
    s32 i;

    for (i = 0; i < numObjects; i++)
    {
        if (gSaveBlock1Ptr->objectEventTemplates[i].x == x && gSaveBlock1Ptr->objectEventTemplates[i].y == y)
            return TRUE;
    }
    return FALSE;
}

// Adds a Trainer or an item where the square has one. Returns FALSE if they are all taken
static bool8 TryAddObjectInSquare(const u8 *squares, u8 square, u8 id, bool8 isItem)
{
    s32 i;
    struct ObjectEventTemplate *template = &gSaveBlock1Ptr->objectEventTemplates[id];
    const struct MapEvents *events = Overworld_GetMapHeaderByGroupAndId(MAP_GROUP(MAP_BATTLE_PYRAMID_SQUARE01),
                                                                      MAP_NUM(MAP_BATTLE_PYRAMID_SQUARE01) + squares[square])->events;
    s16 left = square % SQUARES_PER_ROW * SQUARE_SIZE;
    s16 top = square / SQUARES_PER_ROW * SQUARE_SIZE;

    for (i = 0; i < events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *object = &events->objectEvents[i];

        if (gSaveBlock2Ptr->frontier.pyramidRandoms[0] & 1)
            object = &events->objectEvents[events->objectEventCount - 1 - i];
        if (IsItemTemplate(object) != isItem || IsTemplateAt(left + object->x, top + object->y, id))
            continue;

        *template = *object;
        template->x += left;
        template->y += top;
        template->localId = id + 1;
        if (!isItem)
            template->graphicsId = ChoosePyramidTrainer(GetFloor(), id);
        return TRUE;
    }
    return FALSE;
}

static u8 GetSquareAround(u8 square, u8 direction)
{
    switch (direction)
    {
    case 0:
        return square >= SQUARES_PER_ROW ? square - SQUARES_PER_ROW : NO_SQUARE;
    case 1:
        return square % SQUARES_PER_ROW != 0 ? square - 1 : NO_SQUARE;
    case 2:
        return square % SQUARES_PER_ROW != SQUARES_PER_ROW - 1 ? square + 1 : NO_SQUARE;
    default:
        return square < NUM_SQUARES - SQUARES_PER_ROW ? square + SQUARES_PER_ROW : NO_SQUARE;
    }
}

// Returns the id for the next object
static u8 AddObjectsAround(const u8 *squares, u8 center, u8 id, u8 lastId, bool8 isItem)
{
    u8 direction = 0;
    u8 fullSquares = 0;

    while (id < lastId && fullSquares < 4)
    {
        u8 square = GetSquareAround(center, direction);

        if (square != NO_SQUARE && TryAddObjectInSquare(squares, square, id, isItem))
        {
            id++;
            fullSquares = 0;
        }
        else
        {
            fullSquares++;
        }
        direction = (direction + 1) % 4;
    }
    return id;
}

// No more than one per square. They all have places for both Trainers and items, and there are more
// squares than objects
static void AddObjectsAnywhere(const u8 *squares, u8 id, u8 lastId, bool8 isItem)
{
    s32 i, pass;
    const u16 *randoms = gSaveBlock2Ptr->frontier.pyramidRandoms;

    for (pass = 1; pass >= 0; pass--)
    {
        for (i = 1; i <= NUM_SQUARES && id < lastId; i++)
        {
            u8 square = (randoms[2] + i) % NUM_SQUARES;

            if (((randoms[3] >> square) & 1) == pass && TryAddObjectInSquare(squares, square, id, isItem))
                id++;
        }
    }
}

static void AddObjects(const u8 *squares, u8 positions, u8 id, u8 count, bool8 isItem)
{
    u8 lastId = id + count;
    u8 square = (positions == POSITIONS_AT_ENTRANCE || positions == POSITIONS_NEAR_ENTRANCE) ? GetEntranceSquare() : GetExitSquare();

    if (positions == POSITIONS_AT_ENTRANCE || positions == POSITIONS_AT_EXIT)
    {
        while (id < lastId && TryAddObjectInSquare(squares, square, id, isItem))
            id++;
    }
    if (positions != POSITIONS_ANYWHERE)
        id = AddObjectsAround(squares, square, id, lastId, isItem);
    AddObjectsAnywhere(squares, id, lastId, isItem);
}

// The Trainers come first. After a rest everything is still where it was saved
void LoadPyramidFloorObjects(void)
{
    s32 i;
    u8 squares[NUM_SQUARES];
    const struct PyramidFloorTemplate *template = GetFloorTemplate();
    struct ObjectEventTemplate *objects = gSaveBlock1Ptr->objectEventTemplates;

    if (gSaveBlock2Ptr->frontier.challengeStatus != FRONTIER_STATUS_PAUSED)
    {
        CpuFill32(0, objects, sizeof(gSaveBlock1Ptr->objectEventTemplates));
        for (i = 0; i < OBJECT_EVENT_TEMPLATES_COUNT; i++)
            objects[i].x = objects[i].y = OUT_OF_THE_MAP;
        GetFloorSquares(squares);
        AddObjects(squares, template->trainerPositions, 0, template->numTrainers, FALSE);
        AddObjects(squares, template->itemPositions, template->numTrainers, template->numItems, TRUE);
    }
    LoadPyramidFloorObjectScripts();
}

void LoadPyramidFloorObjectScripts(void)
{
    s32 i;
    struct ObjectEventTemplate *objects = gSaveBlock1Ptr->objectEventTemplates;

    for (i = 0; i < OBJECT_EVENT_TEMPLATES_COUNT; i++)
        objects[i].script = IsItemTemplate(&objects[i]) ? BattlePyramid_EventScript_Item : BattlePyramid_EventScript_Trainer;
}

// With the whole party, before saving. A new streak starts with a new bag
void StartPyramidChallenge(void)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    if (frontier->winStreaks[FRONTIER_FACILITY_PYRAMID][FRONTIER_MODE_SINGLES] == 0)
    {
        s32 i;

        for (i = 0; i < BATTLE_BAG_ITEMS_COUNT; i++)
        {
            frontier->battleBag[i].itemId = ITEM_NONE;
            SetBagItemQuantity(&frontier->battleBag[i].quantity, 0);
        }
        frontier->battleBag[0].itemId = ITEM_HYPER_POTION;
        SetBagItemQuantity(&frontier->battleBag[0].quantity, 1);
        frontier->battleBag[1].itemId = ITEM_ETHER;
        SetBagItemQuantity(&frontier->battleBag[1].quantity, 1);
    }
    StartPyramidFloor();
    gBattleOutcome = 0;
}

// Before going there
void StartPyramidFloor(void)
{
    s32 i;
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    for (i = 0; i < ARRAY_COUNT(frontier->pyramidRandoms); i++)
        frontier->pyramidRandoms[i] = Random();
    for (i = 0; i < ARRAY_COUNT(frontier->trainerIds); i++)
        frontier->trainerIds[i] = TRAINER_ID_NONE;
    frontier->pyramidTrainerFlags = 0;
    frontier->pyramidLightRadius = PYRAMID_LIGHT_START;
}

// Returns the item of gSpecialVar_LastTalked in gSpecialVar_0x8000
void GetPyramidItem(void)
{
    s32 i;
    u32 seed;
    u8 random;
    u8 itemNum = gSpecialVar_LastTalked - 1 - GetFloorTemplate()->numTrainers;
    const u8 (*chances)[2] = sItemChances[GetFloor()];

    seed = gSaveBlock2Ptr->frontier.pyramidRandoms[itemNum / 2];
    for (i = 0; i <= itemNum; i++)
        seed = ISO_RANDOMIZE1(seed);
    random = (seed >> 16) % 100;
    for (i = 0; random >= chances[i][0]; i++)
        ;
    gSpecialVar_0x8000 = sItems[GetRound()][chances[i][1]];
}

void RemovePyramidItem(void)
{
    struct ObjectEventTemplate *template = &gSaveBlock1Ptr->objectEventTemplates[gSpecialVar_LastTalked - 1];

    template->x = template->y = OUT_OF_THE_MAP;
}

u16 GetPyramidPickupItem(void)
{
    s32 i;
    u8 random = Random() % 100;

    for (i = 0; random >= sPickupChances[i]; i++)
        ;
    return sItems[GetRound()][i];
}

bool8 WasPyramidTrainerBattled(u8 objectEventId)
{
    return (gSaveBlock2Ptr->frontier.pyramidTrainerFlags >> (gObjectEvents[objectEventId].localId - 1)) & 1;
}

// The Trainer in gSpecialVar_LastTalked. Returns TRUE if they were already battled, and otherwise
// also plays their music
void SetPyramidOpponent(void)
{
    gTrainerBattleOpponent_A = gSaveBlock2Ptr->frontier.trainerIds[gSpecialVar_LastTalked - 1];
    VarSet(VAR_OBJ_GFX_ID_0, gObjectEvents[gSelectedObjectEvent].graphicsId);
    gSpecialVar_Result = WasPyramidTrainerBattled(gSelectedObjectEvent);
    if (!gSpecialVar_Result)
        PlayNewMapMusic(GetFrontierTrainerGender(gTrainerBattleOpponent_A) == FEMALE ? MUS_ENCOUNTER_GIRL : MUS_ENCOUNTER_BOY);
}

// They walk around from then on, without a limit. Otherwise they could block the way out of a dead end forever
void SetPyramidTrainerBattled(void)
{
    struct ObjectEvent *trainer = &gObjectEvents[gSelectedObjectEvent];

    gSaveBlock2Ptr->frontier.pyramidTrainerFlags |= 1 << (gSpecialVar_LastTalked - 1);
    gSaveBlock1Ptr->objectEventTemplates[gSpecialVar_LastTalked - 1].objUnion.normal.movementType = MOVEMENT_TYPE_WANDER_AROUND;
    SetTrainerMovementType(trainer, MOVEMENT_TYPE_WANDER_AROUND);
    trainer->rangeX = 0;
    trainer->rangeY = 0;
}

static const u8 *GetExitHint(const struct PyramidHintTexts *texts, u8 minDistance)
{
    s32 x, y;
    const struct ObjectEvent *trainer = &gObjectEvents[gSelectedObjectEvent];

    for (y = MAP_OFFSET; y < MAP_OFFSET + SQUARES_PER_ROW * SQUARE_SIZE; y++)
    {
        for (x = MAP_OFFSET; x < MAP_OFFSET + SQUARES_PER_ROW * SQUARE_SIZE; x++)
        {
            if (IsPyramidExitAt(x, y))
            {
                x -= trainer->currentCoords.x;
                y -= trainer->currentCoords.y;
                if (abs(x) < minDistance && abs(y) < minDistance)
                    return NULL;
                if (abs(x) >= abs(y))
                    return texts->exit[x > 0 ? HINT_DIRECTION_RIGHT : HINT_DIRECTION_LEFT];
                return texts->exit[y > 0 ? HINT_DIRECTION_DOWN : HINT_DIRECTION_UP];
            }
        }
    }
    return NULL;
}

static u8 CountItemsLeft(void)
{
    s32 i;
    u8 count = 0;

    for (i = 0; i < OBJECT_EVENT_TEMPLATES_COUNT; i++)
    {
        if (IsItemTemplate(&gSaveBlock1Ptr->objectEventTemplates[i]) && gSaveBlock1Ptr->objectEventTemplates[i].x != OUT_OF_THE_MAP)
            count++;
    }
    return count;
}

static u8 CountTrainersLeft(void)
{
    s32 i;
    u8 count = 0;

    for (i = 0; i < GetFloorTemplate()->numTrainers; i++)
    {
        if (!((gSaveBlock2Ptr->frontier.pyramidTrainerFlags >> i) & 1))
            count++;
    }
    return count;
}

// To gStringVar4, what the Trainer that was just battled knows. That's where the exit is, if it's far
// enough from them
void BufferPyramidHint(void)
{
    static const u8 sMinExitDistances[MAX_PYRAMID_TRAINERS / 2] = {8, 16, 24, 8};
    s32 i;
    u8 trainerNum = gSpecialVar_LastTalked - 1;
    const struct PyramidHintTexts *texts = &sHintTexts[0];
    const u8 *hint;

    for (i = 0; i < ARRAY_COUNT(sHintTextsByClass); i++)
    {
        if (sHintTextsByClass[i][0] == gBattleFrontierTrainers[gTrainerBattleOpponent_A].facilityClass)
            texts = &sHintTexts[sHintTextsByClass[i][1]];
    }

    hint = GetExitHint(texts, sMinExitDistances[trainerNum / 2]);
    if (hint == NULL && trainerNum % 2 == 0)
        hint = texts->trainersLeft[CountTrainersLeft()];
    else if (hint == NULL)
        hint = texts->itemsLeft[CountItemsLeft()];
    StringExpandPlaceholders(gStringVar4, hint);
}

void WritePyramidLightScanlineEffectBuffer(void)
{
    SetFlashScanlineEffectWindowBoundaries(&gScanlineEffectRegBuffers[0][0], DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2, gSaveBlock2Ptr->frontier.pyramidLightRadius);
    CpuFastCopy(&gScanlineEffectRegBuffers[0], &gScanlineEffectRegBuffers[1], sizeof(gScanlineEffectRegBuffers[0]));
}

static void Task_GrowPyramidLight(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 *radius = &gSaveBlock2Ptr->frontier.pyramidLightRadius;

    if (gPaletteFade.active)
        return;

    if (tLeft == 0 || *radius >= PYRAMID_LIGHT_MAX)
    {
        ScriptContext_Enable();
        DestroyTask(taskId);
        return;
    }
    if (tState == 0)
    {
        PlaySE(SE_SAVE);
        tState = 1;
    }
    if (++tFrames == 3)
    {
        tFrames = 0;
        tLeft--;
        (*radius)++;
        WritePyramidLightScanlineEffectBuffer();
    }
}

// After winning a battle. Continues the script when it's done
void GrowPyramidLight(void)
{
    gTasks[CreateTask(Task_GrowPyramidLight, 2)].tLeft = 4;
}

u8 GetPyramidWildEncounterRate(void)
{
    return sWildEncounterRates[GetFloor()];
}

// The leading Pokémon's Keen Eye or Intimidate scares half of them away. Returns FALSE if it does.
bool8 TryGeneratePyramidWildMon(bool8 checkAbility)
{
    s32 i;
    const struct PyramidWildMon *wildMon = &sWildMons[GetRound()][sWildMonSlots[GetFloor()][ChooseWildMonIndex_Land()]];
    u8 ability = GetMonAbility(&gPlayerParty[0]);
    u8 fixedIv = USE_RANDOM_IVS;

    if (checkAbility && (ability == ABILITY_KEEN_EYE || ability == ABILITY_INTIMIDATE) && Random() % 2 == 0)
        return FALSE;

    // In the second time through the rounds
    if (GetFrontierWinStreak() >= NUM_PYRAMID_ROUNDS * FRONTIER_STAGES_PER_CHALLENGE)
        fixedIv = 15 + Random() % (MAX_PER_STAT_IVS - 15 + 1);

    ZeroEnemyPartyMons();
    CreateMonWithNature(&gEnemyParty[0], wildMon->species, FRONTIER_LEVEL, fixedIv, Random() % NUM_NATURES);
    if (wildMon->abilityNum != ABILITY_NUM_RANDOM)
        SetMonData(&gEnemyParty[0], MON_DATA_ABILITY_NUM, &wildMon->abilityNum);
    for (i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(&gEnemyParty[0], wildMon->moves[i], i);
    return TRUE;
}

u8 GetPyramidRunMultiplier(void)
{
    return GetFloorTemplate()->runMultiplier;
}

bool8 IsUsingBattleBag(void)
{
    return gSaveBlock2Ptr->frontier.usingBattleBag;
}

// Expects in gSpecialVar_0x8005 whether the player gets the BATTLE BAG or their own one. The one
// they don't have is kept as it is
void ExchangeBattleBag(void)
{
    gSaveBlock2Ptr->frontier.usingBattleBag = gSpecialVar_0x8005;
    SetBagPocketsPointers();
    ResetBagCursorPositions();
}

void DoPyramidMonsHaveHeldItems(void)
{
    s32 i;

    gSpecialVar_Result = FALSE;
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, NULL) != ITEM_NONE)
            gSpecialVar_Result = TRUE;
    }
}

// They came in without any, and nothing may leave the Pyramid. Expects the whole party
void ClearPyramidHeldItems(void)
{
    s32 i;
    u16 noItem = ITEM_NONE;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        SetMonData(&gPlayerParty[gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1], MON_DATA_HELD_ITEM, &noItem);
}

// The held items of the Pokémon entered. Returns FALSE if one of them still has an item because
// there's no room
void StoreHeldItemsInBattleBag(void)
{
    s32 i;
    u16 noItem = ITEM_NONE;

    gSpecialVar_Result = TRUE;
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        u16 item = GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, NULL);

        if (item == ITEM_NONE)
            continue;
        if (AddBagItem(item, 1))
            SetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, &noItem);
        else
            gSpecialVar_Result = FALSE;
    }
}

// Needs a waitstate
void OpenBattleBag(void)
{
    GoToBagMenu(ITEMMENULOCATION_FIELD, OPEN_BAG_LAST, CB2_ReturnToFieldContinueScriptPlayMapMusic);
}
