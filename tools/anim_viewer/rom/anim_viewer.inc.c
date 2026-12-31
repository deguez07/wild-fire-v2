// Animation viewer hook. build_rom.py appends this file to battle_anim.c in a
// COPY of the source, so it can see that file's static variables. The real
// game never contains it.
//
// The web page talks to it through gAnimViewerRequest: it patches the struct
// inside an emulator save state and loads that state. The ROM answers by
// writing "AV ..." lines to mGBA's debug log.

#include "battle_main.h"
#include "battle_message.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "bg.h"
#include "data.h"
#include "load_save.h"
#include "main.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon.h"
#include "save.h"
#include "sound.h"
#include "strings.h"
#include "string_util.h"
#include "text.h"
#include "constants/battle.h"
#include "constants/moves.h"
#include "constants/species.h"

#define REG_MGBA_ENABLE (*(vu16 *)0x4FFF780)
#define REG_MGBA_FLAGS  (*(vu16 *)0x4FFF700)
#define REG_MGBA_STRING ((char *)0x4FFF600)
#define VIEWER_LOG_LEVEL   (2 | 0x100)

#define VIEWER_MAGIC 0x57564E41 // "ANVW"
#define VIEWER_PLAYER_SPECIES   SPECIES_CHARIZARD
#define VIEWER_OPPONENT_SPECIES SPECIES_BLASTOISE
#define VIEWER_LEVEL 50
#define SETTLE_FRAMES 30

enum
{
    VIEWER_OFF,
    VIEWER_BLANK,    // nothing loaded yet, waiting to be told what to load
    VIEWER_BOOTING,  // waiting for the battle to reach the action menu
    VIEWER_SETTLING, // menu closed, waiting for the screen and sound to go quiet
    VIEWER_IDLE,     // ready for a request
    VIEWER_MESSAGE,  // printing the move's name, as in a real turn
    VIEWER_PLAYING,
    VIEWER_SCENE,    // not in the resting battle: scenes.inc.c is in charge
};

// Layout is shared with src/viewer.ts.
struct AnimViewerRequest
{
    /*0x0*/ u32 magic;
    /*0x4*/ u16 id;       // 0 = no request
    /*0x6*/ u16 move;
    /*0x8*/ u8 attacker;  // 0 = player, 1 = opponent
    /*0x9*/ u8 turn;      // which part of the move, e.g. 1 = Solar Beam firing
    /*0xA*/ u16 flags;    // VIEWER_FLAG_*
    /*0xC*/ u16 scene;    // 0 = a move, otherwise its number in public/scenes.json
};

#define VIEWER_FLAG_FAST     (1 << 0) // GAME SPEED: FAST
#define VIEWER_FLAG_NO_MUSIC (1 << 1)
#define VIEWER_FLAG_TRACE    (1 << 2) // log every frame, for working on animations
#define VIEWER_FLAG_LOAD     (1 << 3) // load the battle or the scene's stage, and report when it's ready

static void AnimViewer_TickScene(void);
static void Viewer_LoadScene(u16 number);
static void Viewer_SendReady(void);

EWRAM_DATA struct AnimViewerRequest gAnimViewerRequest = {0};
EWRAM_DATA static u8 sViewerState = VIEWER_OFF;
EWRAM_DATA static u8 sViewerTimer = 0;
EWRAM_DATA static bool8 sViewerVisualsDone = FALSE;
EWRAM_DATA static bool8 sViewerTracing = FALSE;
EWRAM_DATA static u32 sViewerTicks = 0;      // main loop iterations
EWRAM_DATA static u32 sViewerStartFrame = 0; // vblanks, i.e. real frames
EWRAM_DATA static u32 sViewerVisualFrames = 0;

static char *Viewer_PutString(char *dst, const char *src)
{
    while (*src != 0)
        *dst++ = *src++;
    return dst;
}

static char *Viewer_PutHex(char *dst, u32 value)
{
    s32 shift;

    for (shift = 28; shift >= 0; shift -= 4)
    {
        u32 digit = (value >> shift) & 0xF;
        *dst++ = digit < 10 ? '0' + digit : 'A' + digit - 10;
    }
    return dst;
}

// Logs "AV <tag> <hex> <hex> ...".
static void Viewer_Log(const char *tag, const u32 *values, s32 count)
{
    char buffer[96];
    char *dst = buffer;
    s32 i;

    dst = Viewer_PutString(dst, "AV ");
    dst = Viewer_PutString(dst, tag);
    for (i = 0; i < count; i++)
    {
        *dst++ = ' ';
        dst = Viewer_PutHex(dst, values[i]);
    }
    *dst = 0;

    REG_MGBA_ENABLE = 0xC0DE;
    for (i = 0; buffer[i] != 0; i++)
        REG_MGBA_STRING[i] = buffer[i];
    REG_MGBA_STRING[i] = 0;
    REG_MGBA_FLAGS = VIEWER_LOG_LEVEL;
}

static void CB2_AnimViewerBlank(void)
{
}

// An ordinary wild battle, unless a scene needs another type.
static void Viewer_StartBattle(u32 battleType)
{
    gBattleTypeFlags = battleType;
    gTrainerBattleOpponent_A = 0;
    sViewerState = VIEWER_BOOTING;
    PlayBattleBGM();
    SetMainCallback2(CB2_InitBattle);
}

// Runs in place of the copyright screen: sets up a blank save and one Pokémon
// per side, then waits to be told what to load.
void CB2_AnimViewerBoot(void)
{
    static const u8 sPlayerName[] = _("RED");

    SetSaveBlocksPointers();
    ResetMenuAndMonGlobals();
    Save_ResetSaveCounters();
    Sav2_ClearSetDefault();
    // Oak's speech normally sets both names. NewGameInitData copies the rival's,
    // so it has to be terminated by then.
    StringCopy(gSaveBlock2Ptr->playerName, sPlayerName);
    StringCopy(gSaveBlock1Ptr->rivalName, sPlayerName);
    NewGameInitData();
    gSaveBlock2Ptr->optionsTextSpeed = OPTIONS_TEXT_SPEED_FAST;
    gSaveBlock2Ptr->optionsBattleSceneOff = FALSE;
    gSaveBlock2Ptr->optionsAutosaveOff = TRUE;

    CreateMon(&gPlayerParty[0], VIEWER_PLAYER_SPECIES, VIEWER_LEVEL, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CreateMon(&gEnemyParty[0], VIEWER_OPPONENT_SPECIES, VIEWER_LEVEL, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
    CalculatePlayerPartyCount();

    sViewerState = VIEWER_BLANK;
    SetMainCallback2(CB2_AnimViewerBlank);
}

// Who the move is aimed at in a single battle. GetMoveTarget isn't used because
// it can redirect Electric moves and advances the random numbers.
static u8 Viewer_GetTarget(u16 move, u8 attacker, u8 turn)
{
    if (move == MOVE_CURSE) // turn 0 is the Ghost version, turn 1 the stat version
        return turn == 0 ? attacker ^ 1 : attacker;
    if (gBattleMoves[move].target & (MOVE_TARGET_USER | MOVE_TARGET_USER_OR_SELECTED))
        return attacker;
    return attacker ^ 1;
}

// Recreates what earlier steps of a real turn would have left behind.
static void Viewer_PrepareMove(u16 move, u8 attacker, u8 turn)
{
    // First hit of Rollout, Ice Ball and Fury Cutter. Nothing else reads these.
    gDisableStructs[attacker].rolloutTimerStartValue = 5;
    gDisableStructs[attacker].rolloutTimer = 4;
    gDisableStructs[attacker].furyCutterCounter = 1;

    switch (move)
    {
    case MOVE_FLY:
    case MOVE_DIG:
    case MOVE_DIVE:
    case MOVE_BOUNCE:
        // The first turn leaves the attacker off screen.
        if (turn & 1)
        {
            gSprites[gBattlerSpriteIds[attacker]].invisible = TRUE;
            CopyBattleSpriteInvisibility(attacker);
        }
        break;
    }
}

// Replaces gBattleMainFunc once the viewer has taken over the battle.
static void Viewer_BattleMain(void)
{
    u8 attacker = gAnimViewerRequest.attacker & 1;
    u8 turn = gAnimViewerRequest.turn;
    u16 move = gAnimViewerRequest.move;
    u16 power;

    switch (sViewerState)
    {
    case VIEWER_SETTLING:
        if (IsDma3ManagerBusyWithBgCopy() || IsSEPlaying() || IsCryPlaying())
            sViewerTimer = 0;
        else if (++sViewerTimer >= SETTLE_FRAMES)
        {
            sViewerState = VIEWER_IDLE;
            if (gAnimViewerRequest.scene == 0) // otherwise the scene has more to prepare
                Viewer_SendReady();
        }
        break;
    case VIEWER_IDLE:
        if (gAnimViewerRequest.id != 0 && gAnimViewerRequest.scene == 0 && move < MOVES_COUNT)
        {
            gBattlerAttacker = attacker;
            gBattlerTarget = Viewer_GetTarget(move, attacker, turn);
            Viewer_PrepareMove(move, attacker, turn);
            gSaveBlock2Ptr->optionsTextSpeed = (gAnimViewerRequest.flags & VIEWER_FLAG_FAST) ? OPTIONS_TEXT_SPEED_FAST : OPTIONS_TEXT_SPEED_MID;
            if (gAnimViewerRequest.flags & VIEWER_FLAG_NO_MUSIC)
                m4aMPlayStop(&gMPlayInfo_BGM);
            BattlePutTextOnWindow(gMoveNames[move], B_WIN_MSG);
            sViewerState = VIEWER_MESSAGE;
        }
        break;
    case VIEWER_MESSAGE:
        if (IsTextPrinterActive(B_WIN_MSG) || IsDma3ManagerBusyWithBgCopy())
            break;
        // The same calls Cmd_attackanimation makes during a turn.
        gActiveBattler = gBattlerAttacker;
        power = move == MOVE_MAGNITUDE ? 70 : gBattleMoves[move].power; // Magnitude 7
        BtlController_EmitMoveAnimation(BUFFER_A, move, turn, power,
                                        50, gBattleMons[gBattlerAttacker].friendship, &gDisableStructs[gBattlerAttacker]);
        MarkBattlerForControllerExec(gBattlerAttacker);
        sViewerVisualsDone = FALSE;
        sViewerState = VIEWER_PLAYING;
        break;
    case VIEWER_PLAYING:
        if (gBattleControllerExecFlags == 0)
        {
            gAnimViewerRequest.id = 0;
            sViewerState = VIEWER_IDLE;
        }
        break;
    }
}

// Called once per main loop iteration, right after the buttons are read.
void AnimViewer_Tick(void)
{
    s32 i;

    if (sViewerState == VIEWER_OFF)
        return;

    sViewerTicks++;

    if (sViewerTracing)
    {
        u32 values[6];

        values[0] = gMain.vblankCounter2 - sViewerStartFrame;
        values[1] = gAnimVisualTaskCount;
        values[2] = gAnimSoundTaskCount;
        values[3] = IsSEPlaying();
        values[4] = (u32)sBattleAnimScriptPtr;
        values[5] = sAnimBackgroundFadeState;
        Viewer_Log("FRAME", values, 6);
    }

    // The battle must not react to the keyboard.
    gMain.newKeys = 0;
    gMain.newKeysRaw = 0;
    gMain.newAndRepeatedKeys = 0;
    gMain.heldKeys = 0;
    gMain.heldKeysRaw = 0;

    if (sViewerState == VIEWER_BLANK)
    {
        if (sViewerTicks == 4)
        {
            Viewer_SendReady();
        }
        else if (gAnimViewerRequest.flags & VIEWER_FLAG_LOAD)
        {
            gAnimViewerRequest.flags = 0;
            if (gAnimViewerRequest.scene != 0)
            {
                sViewerState = VIEWER_SCENE;
                Viewer_LoadScene(gAnimViewerRequest.scene);
            }
            else
            {
                Viewer_StartBattle(0);
            }
        }
        return;
    }
    AnimViewer_TickScene();

    // BG0_Y is 160 only while the FIGHT/BAG/POKEMON/RUN menu is up.
    if (sViewerState == VIEWER_BOOTING && gMain.callback2 == BattleMainCB2 && gBattle_BG0_Y == 160)
    {
        for (i = 0; i < 2; i++)
        {
            EndBounceEffect(i, BOUNCE_MON);
            EndBounceEffect(i, BOUNCE_HEALTHBOX);
        }
        gActiveBattler = 0;
        if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
            SetControllerToSafari();
        else
            SetControllerToPlayer();
        gActiveBattler = 1;
        SetControllerToOpponent();
        gBattleControllerExecFlags = 0;
        gBattle_BG0_Y = 0;
        BattlePutTextOnWindow(gText_EmptyString3, B_WIN_MSG);
        gBattleMainFunc = Viewer_BattleMain;
        sViewerTimer = 0;
        sViewerState = VIEWER_SETTLING;
    }
    else if (sViewerState == VIEWER_BOOTING && sViewerTicks % 16 == 0)
    {
        gMain.newKeys = A_BUTTON; // "Wild BLASTOISE appeared!" waits for A
    }
}

// An animation should end with as many sprites and tasks as it started with.
static u32 Viewer_CountSprites(void)
{
    u32 i, count = 0;

    for (i = 0; i < MAX_SPRITES; i++)
        count += gSprites[i].inUse;
    return count;
}

// From LaunchBattleAnimation.
static void AnimViewer_OnLaunch(void)
{
    u32 values[6];

    if (sViewerState != VIEWER_PLAYING)
        return;

    sViewerStartFrame = gMain.vblankCounter2;
    sViewerVisualsDone = FALSE;
    values[0] = gAnimViewerRequest.id;
    values[1] = gAnimViewerRequest.move;
    values[2] = gBattleAnimAttacker;
    values[3] = gAnimMoveTurn;
    values[4] = Viewer_CountSprites();
    values[5] = GetTaskCount();
    Viewer_Log("START", values, 6);
    sViewerTracing = (gAnimViewerRequest.flags & VIEWER_FLAG_TRACE) != 0;
}

// From the top of Cmd_end, which repeats every frame until everything is over.
// The first time no visual task is left, only sound is holding the game up.
static void AnimViewer_OnEndCommand(void)
{
    if (sViewerState != VIEWER_PLAYING || sViewerVisualsDone)
        return;

    if (gAnimVisualTaskCount == 0 && sMonAnimTaskIdArray[0] == TASK_NONE && sMonAnimTaskIdArray[1] == TASK_NONE)
    {
        sViewerVisualsDone = TRUE;
        sViewerVisualFrames = gMain.vblankCounter2 - sViewerStartFrame;
    }
}

// From Cmd_end, where gAnimScriptActive is cleared and the battle moves on.
static void AnimViewer_OnFinished(void)
{
    u32 values[6];

    if (sViewerState != VIEWER_PLAYING)
        return;

    sViewerTracing = FALSE;
    values[0] = gAnimViewerRequest.id;
    values[1] = gAnimViewerRequest.move;
    values[2] = sViewerVisualFrames;
    values[3] = gMain.vblankCounter2 - sViewerStartFrame;
    values[4] = Viewer_CountSprites();
    values[5] = GetTaskCount();
    Viewer_Log("END", values, 6);
}
