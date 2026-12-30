// A battle that plays itself, with both sides using the moves being tested.
// battle_test.py appends this file to battle_anim.c in a COPY of the source, so that
// it can see that file's static variables. The real game never contains it.
//
// It reuses the places build_rom.py of the animation viewer hooks into: the functions
// called AnimViewer_* and CB2_AnimViewerBoot take the place of the viewer's own.
// The results are "BT ..." lines in mGBA's debug log.

#include "battle_main.h"
#include "battle_setup.h"
#include "data.h"
#include "load_save.h"
#include "main.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon.h"
#include "save.h"
#include "sound.h"
#include "string_util.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/opponents.h"
#include "constants/species.h"

// Double battles need a trainer with at least three Pokémon.
#define TEST_TRAINER TRAINER_CUE_BALL_PAXTON
#define TEST_LEVEL 50
#define TEST_MAX_HP 999
#define GAVE_UP_TICKS 1500 // out of the battle for this long means it's over
#define HUNG_FRAMES 1200 // no animation is nearly this long
#define AFTERMATH_TICKS 900 // how long to go on after a move that ends the battle

// Written into each ROM by battle_test.py, so that one build serves all battles.
struct BattleTestSetup
{
    u8 magic[4];
    u8 fast;
    u8 isDouble;
    u8 endsBattle;  // the first move ends the battle, so everyone uses it on the same turn
    u8 foeIsFaster; // only for endsBattle; otherwise they take turns
    u16 moves[MAX_MON_MOVES];
};

const struct BattleTestSetup gBattleTestSetup = {{'B', 'T', 'S', 'T'}, 9, 9, 9, 9, {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF}};
#define SETUP ((const volatile struct BattleTestSetup *)&gBattleTestSetup)

EWRAM_DATA static bool8 sTestRunning = FALSE;
EWRAM_DATA static bool8 sTestInMenu = FALSE;
EWRAM_DATA static u16 sTestTurn = 0;
EWRAM_DATA static u16 sTestTicks = 0;
EWRAM_DATA static u16 sTestTicksAway = 0;
EWRAM_DATA static u16 sTestTicksLeft = 0;
EWRAM_DATA static u16 sTestMoves[MAX_BATTLERS_COUNT] = {0}; // what each one uses this turn
EWRAM_DATA static u32 sTestStartFrame = 0; // of the animation that is running, or 0

static void Test_Log(const char *tag, const u32 *values, s32 count)
{
    char *dst = (char *)0x4FFF600;
    s32 i, shift;

    *(vu16 *)0x4FFF780 = 0xC0DE;
    *dst++ = 'B';
    *dst++ = 'T';
    *dst++ = ' ';
    while (*tag != 0)
        *dst++ = *tag++;
    for (i = 0; i < count; i++)
    {
        *dst++ = ' ';
        for (shift = 28; shift >= 0; shift -= 4)
        {
            u32 digit = (values[i] >> shift) & 0xF;
            *dst++ = digit < 10 ? '0' + digit : 'A' + digit - 10;
        }
    }
    *dst = 0;
    *(vu16 *)0x4FFF700 = 2 | 0x100;
}

static void Test_CreateMon(struct Pokemon *mon, u16 species, u32 personality)
{
    s32 i;
    u16 move;
    u8 pp = 30;

    CreateMon(mon, species, TEST_LEVEL, 0, TRUE, personality, OT_ID_PLAYER_ID, 0);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        move = SETUP->moves[i];
        SetMonData(mon, MON_DATA_MOVE1 + i, &move);
        SetMonData(mon, MON_DATA_PP1 + i, &pp);
    }
}

// Runs in place of the copyright screen.
void CB2_AnimViewerBoot(void)
{
    static const u8 sPlayerName[] = _("RED");

    SetSaveBlocksPointers();
    ResetMenuAndMonGlobals();
    Save_ResetSaveCounters();
    Sav2_ClearSetDefault();
    StringCopy(gSaveBlock2Ptr->playerName, sPlayerName);
    StringCopy(gSaveBlock1Ptr->rivalName, sPlayerName);
    NewGameInitData();
    gSaveBlock2Ptr->optionsTextSpeed = SETUP->fast ? OPTIONS_TEXT_SPEED_FAST : OPTIONS_TEXT_SPEED_MID;
    gSaveBlock2Ptr->optionsBattleSceneOff = FALSE;
    gSaveBlock2Ptr->optionsAutosaveOff = TRUE;

    // Male and female, for Attract.
    Test_CreateMon(&gPlayerParty[0], SPECIES_CHARIZARD, 0xFF);
    Test_CreateMon(&gEnemyParty[0], SPECIES_BLASTOISE, 0);
    if (SETUP->isDouble)
    {
        Test_CreateMon(&gPlayerParty[1], SPECIES_BLASTOISE, 0xFF);
        Test_CreateMon(&gPlayerParty[2], SPECIES_VENUSAUR, 0xFF); // for Roar and Baton Pass
    }
    CalculatePlayerPartyCount();

    gBattleTypeFlags = SETUP->isDouble ? (BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE) : 0;
    gTrainerBattleOpponent_A = SETUP->isDouble ? TEST_TRAINER : 0;
    sTestRunning = TRUE;
    PlayBattleBGM();
    SetMainCallback2(CB2_InitBattle);
}

static bool8 Test_FoesUse(u8 battler, u16 move)
{
    s32 i;

    for (i = 0; i < gBattlersCount; i++)
        if (((i ^ battler) & 1) && sTestMoves[i] == move)
            return TRUE;
    return FALSE;
}

static bool8 Test_IsUsed(u16 move)
{
    return Test_FoesUse(0, move) || Test_FoesUse(1, move);
}

// Gives a battler what its move, or the one aimed at it, needs in order to work.
// Everything earlier moves left behind is cleared, so that any order of moves works.
static void Test_PrepareBattler(u8 battler, u8 slot)
{
    static const u8 sFriendship[] = {0, 70, 150, 255};
    bool8 isFoe = battler & 1;
    struct BattlePokemon *mon = &gBattleMons[battler];
    struct DisableStruct *disable = &gDisableStructs[battler];
    struct Pokemon *partyMon = isFoe ? &gEnemyParty[gBattlerPartyIndexes[battler]] : &gPlayerParty[gBattlerPartyIndexes[battler]];
    u16 move = sTestMoves[battler];
    s32 i;

    mon->maxHP = TEST_MAX_HP; // nobody faints
    mon->hp = move == MOVE_ENDEAVOR ? 520 : 600; // hurt, so that healing works
    for (i = 0; i < NUM_BATTLE_STATS; i++)
        mon->statStages[i] = DEFAULT_STAT_STAGE;
    mon->statStages[STAT_SPDEF]++; // for Psych Up
    mon->type1 = mon->type2 = (move == MOVE_CURSE && (sTestTurn & 4)) ? TYPE_GHOST : TYPE_WATER;
    mon->ability = isFoe ? ABILITY_TORRENT : ABILITY_BLAZE; // different ones, for Skill Swap
    mon->friendship = sFriendship[(sTestTurn >> 2) & 3]; // Return and Frustration
    if (SETUP->endsBattle)
        mon->speed = isFoe == SETUP->foeIsFaster ? 200 : 100;
    else
        mon->speed = ((sTestTurn >> 2) ^ isFoe) & 1 ? 200 : 100;

    mon->status1 = 0;
    if (move == MOVE_SNORE || move == MOVE_SLEEP_TALK || Test_FoesUse(battler, MOVE_DREAM_EATER) || Test_FoesUse(battler, MOVE_NIGHTMARE))
        mon->status1 = STATUS1_SLEEP_TURN(3);
    else if (Test_FoesUse(battler, MOVE_SMELLING_SALT))
        mon->status1 = STATUS1_PARALYSIS;
    else if (move == MOVE_REFRESH)
        mon->status1 = STATUS1_POISON;
    mon->status2 &= STATUS2_MULTIPLETURNS | STATUS2_LOCK_CONFUSE; // the second turn of Solar Beam, Thrash...
    gStatuses3[battler] = STATUS3_ALWAYS_HITS_TURN(2) | (gStatuses3[battler] & STATUS3_SEMI_INVULNERABLE);
    disable->battlerWithSureHit = battler ^ 1;

    mon->item = ITEM_NONE;
    if ((move == MOVE_TRICK && !isFoe) || Test_FoesUse(battler, MOVE_THIEF) || Test_FoesUse(battler, MOVE_COVET))
        mon->item = ITEM_POTION; // does nothing when held
    gBattleStruct->usedHeldItems[battler] = ITEM_ORAN_BERRY; // Recycle

    disable->encoreTimer = 0;
    disable->encoredMove = MOVE_NONE;
    disable->disableTimer = 0;
    disable->disabledMove = MOVE_NONE;
    disable->tauntTimer = 0;
    disable->protectUses = 0;
    disable->rechargeTimer = 0;
    disable->isFirstTurn = 2; // Fake Out
    disable->stockpileCounter = move == MOVE_STOCKPILE ? sTestTurn % 3 : 1 + sTestTurn % 3; // Spit Up, Swallow
    gWishFutureKnock.futureSightCounter[battler] = 0;
    gWishFutureKnock.wishCounter[battler] = 0;
    gLastMoves[battler] = Test_IsUsed(MOVE_MIMIC) ? MOVE_HARDEN : SETUP->moves[(slot + 1) & 3]; // Disable, Encore, Spite
    gLastPrintedMoves[battler] = MOVE_HARDEN; // Sketch
    gLastLandedMoves[battler] = MOVE_TACKLE; // Conversion 2
    gLastHitByType[battler] = TYPE_NORMAL;

    // The wall for Brick Break to shatter, every other time.
    gSideStatuses[battler & 1] = 0;
    gSideTimers[battler & 1].spikesAmount = 0;
    if (Test_FoesUse(battler, MOVE_BRICK_BREAK) && (sTestTurn & 4))
    {
        gSideStatuses[battler & 1] = SIDE_STATUS_REFLECT;
        gSideTimers[battler & 1].reflectTimer = 5;
    }

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        mon->moves[i] = SETUP->moves[i];
        // The foe can only pick the one that has any left. The player's cursor is moved instead.
        mon->pp[i] = (!isFoe || i == slot) ? 30 : 0;
    }
    SetMonData(partyMon, MON_DATA_MAX_HP, &mon->maxHP);
    SetMonData(partyMon, MON_DATA_HP, &mon->hp);
    SetMonData(partyMon, MON_DATA_STATUS, &mon->status1);
}

static void Test_StartTurn(void)
{
    static const u16 sWeather[] = {0, B_WEATHER_SUN_TEMPORARY, B_WEATHER_RAIN_TEMPORARY, B_WEATHER_SANDSTORM_TEMPORARY, B_WEATHER_HAIL_TEMPORARY};
    u8 slots[MAX_BATTLERS_COUNT];
    u32 v[7];
    s32 i;

    for (i = 0; i < gBattlersCount; i++)
    {
        struct Sprite *sprite = &gSprites[gBattlerSpriteIds[i]];

        // Where everyone stands. It has to be the same before every turn, unless they're underground or up in the air.
        v[0] = sTestTurn;
        v[1] = i;
        v[2] = gBattlerPartyIndexes[i] << 16 | gBattleMons[i].species;
        v[3] = (u16)sprite->x << 16 | (u16)sprite->y;
        v[4] = (u16)sprite->x2 << 16 | (u16)sprite->y2;
        v[5] = (gStatuses3[i] & STATUS3_SEMI_INVULNERABLE) ? 0xFF : sprite->invisible;
        v[6] = (u16)gBattle_BG3_X << 16 | (u16)gBattle_BG3_Y;
        Test_Log("STAND", v, 7);
        slots[i] = (sTestTurn + 1 + (SETUP->endsBattle ? 0 : (i >> 1) + (i & 1))) & 3;
        sTestMoves[i] = SETUP->moves[slots[i]];
    }
    gBattleWeather = Test_IsUsed(MOVE_WEATHER_BALL) ? sWeather[(sTestTurn >> 1) % 5] : 0;
    gWishFutureKnock.weatherDuration = 4;
    for (i = 0; i < gBattlersCount; i++)
        Test_PrepareBattler(i, slots[i]);
    sTestTurn++;
}

// Called once per main loop iteration, right after the buttons are read.
void AnimViewer_Tick(void)
{
    u32 v[1];
    s32 i;

    if (!sTestRunning)
        return;
    sTestTicks++;
    gMain.newKeys = 0;
    gMain.newKeysRaw = 0;
    gMain.newAndRepeatedKeys = 0;
    gMain.heldKeys = 0;
    gMain.heldKeysRaw = 0;

    v[0] = sTestTurn;
    if (sTestStartFrame != 0 && gMain.vblankCounter2 - sTestStartFrame > HUNG_FRAMES)
    {
        sTestStartFrame = 0;
        Test_Log("HUNG", v, 1);
    }
    if (sTestTicksLeft != 0 && --sTestTicksLeft == 0)
        Test_Log("OVER", v, 1);
    if (gMain.callback2 != BattleMainCB2)
    {
        if (++sTestTicksAway == GAVE_UP_TICKS)
            Test_Log("OVER", v, 1);
        // Finds its way through the party menu, where the next Pokémon is picked.
        if (sTestTicks % 8 == 0)
        {
            static const u8 sKeys[] = {DPAD_DOWN, A_BUTTON, A_BUTTON, DPAD_DOWN, DPAD_DOWN, A_BUTTON, A_BUTTON, B_BUTTON, B_BUTTON};
            gMain.newKeys = gMain.newAndRepeatedKeys = sKeys[(sTestTicks / 8) % ARRAY_COUNT(sKeys)];
        }
        return;
    }
    sTestTicksAway = 0;

    for (i = 0; i < gBattlersCount; i++)
    {
        // Survives any hit. The damage is for Counter and Mirror Coat, and none lets Focus Punch work.
        gProtectStructs[i].endured = TRUE;
        gProtectStructs[i].physicalDmg = sTestMoves[i] == MOVE_COUNTER ? 30 : 0;
        gProtectStructs[i].physicalBattlerId = i ^ 1;
        gProtectStructs[i].specialDmg = sTestMoves[i] == MOVE_MIRROR_COAT ? 30 : 0;
        gProtectStructs[i].specialBattlerId = i ^ 1;
        gTakenDmg[i] = 30; // Bide
        gTakenDmgByBattler[i] = i ^ 1;
        gActionSelectionCursor[i] = 0;
        gMoveSelectionCursor[i] = (sTestTurn + (SETUP->endsBattle ? 0 : i >> 1)) & 3;
        if (gBattleMons[i].hp != 0 && gBattleMons[i].hp < 200) // or recoil and weather would get them
            gBattleMons[i].hp = 600;
    }
    if (sTestTicks % 8 == 0)
        gMain.newKeys = A_BUTTON;
    // Messages stay up for a moment only, to get through the battle sooner.
    if (gPauseCounterBattle > 8)
        gPauseCounterBattle = 0x7000;

    // BG0_Y is 160 only while the FIGHT/BAG/POKEMON/RUN menu is up.
    if (gBattle_BG0_Y == 160 && !sTestInMenu)
    {
        sTestInMenu = TRUE;
        Test_StartTurn();
    }
    else if (gBattle_BG0_Y == 0)
    {
        sTestInMenu = FALSE;
    }
}

static u32 Test_CountSprites(void)
{
    u32 i, count = 0;

    for (i = 0; i < MAX_SPRITES; i++)
        count += gSprites[i].inUse;
    return count;
}

// From LaunchBattleAnimation. Only moves are of interest.
static void AnimViewer_OnLaunch(void)
{
    u32 v[5];

    if (sAnimMoveIndex == 0)
        return;
    sTestStartFrame = gMain.vblankCounter2;
    v[0] = sIsFastAnim;
    v[1] = sAnimMoveIndex;
    v[2] = gBattleAnimAttacker;
    v[3] = Test_CountSprites();
    v[4] = GetTaskCount();
    Test_Log("START", v, 5);
}

static void AnimViewer_OnEndCommand(void)
{
}

// From Cmd_end, where the battle moves on.
static void AnimViewer_OnFinished(void)
{
    u32 v[4];

    if (sAnimMoveIndex == 0)
        return;
    v[0] = sAnimMoveIndex;
    v[1] = gMain.vblankCounter2 - sTestStartFrame;
    v[2] = Test_CountSprites();
    v[3] = GetTaskCount();
    sTestStartFrame = 0;
    Test_Log("END", v, 4);
    if (SETUP->endsBattle && sAnimMoveIndex == SETUP->moves[0])
        sTestTicksLeft = AFTERMATH_TICKS;
}
