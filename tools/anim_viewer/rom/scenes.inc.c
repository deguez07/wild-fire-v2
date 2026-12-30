// Everything the viewer plays besides moves. build_rom.py appends this to
// battle_anim.c after anim_viewer.inc.c, with the scene table it makes from
// scenes.py. It only starts what the game already has: it calls the game's own
// functions, or presses the buttons a player would.

#include "autosave.h"
#include "field_message_box.h"
#include "field_specials.h"
#include "battle_scripts.h"
#include "battle_controllers.h"
#include "battle_interface.h"
#include "pokedex.h"
#include "pokemon_icon.h"
#include "script_menu.h"
#include "coins.h"
#include "credits.h"
#include "diploma.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "evolution_scene.h"
#include "field_control_avatar.h"
#include "field_effect.h"
#include "field_fadetransition.h"
#include "field_player_avatar.h"
#include "field_weather.h"
#include "fieldmap.h"
#include "fldeff.h"
#include "hall_of_fame.h"
#include "help_system.h"
#include "item.h"
#include "map_name_popup.h"
#include "menu.h"
#include "money.h"
#include "naming_screen.h"
#include "new_menu_helpers.h"
#include "party_menu.h"
#include "pokeball.h"
#include "pokemon_special_anim.h"
#include "pokemon_special_anim_internal.h"
#include "safari_zone.h"
#include "script.h"
#include "pokemon_storage_system.h"
#include "pokemon_storage_system_internal.h"
#include "slot_machine.h"
#include "title_screen.h"
#include "trade_scene.h"
#include "battle_transition.h"
#include "constants/abilities.h"
#include "constants/event_objects.h"
#include "constants/field_effects.h"
#include "constants/seagallop.h"
#include "constants/pokemon.h"
#include "constants/flags.h"
#include "constants/heal_locations.h"
#include "constants/items.h"
#include "constants/maps.h"
#include "constants/opponents.h"
#include "constants/battle_string_ids.h"
#include "constants/event_object_movement.h"
#include "constants/vars.h"
#include "constants/weather.h"

// build_rom.py takes "static" off these in the copy.
extern void CB2_Overworld(void);
extern void CB2_TitleScreenRun(void);
extern void DoTrainerBattle(void);
extern void CB2_EndWildBattle(void);
extern void CB2_InitCopyrightScreenAfterBootup(void);
extern void StartMarowakBattle(void);
extern void StartLegendaryBattle(void);
extern void StartWildBattle(void);
extern void EggHatch(void);
extern void CreateEgg(struct Pokemon *mon, u16 species, bool8 setHotSpringsLocation);
extern void ShowDiploma(void);
extern void AnimateElevator(void);
extern const u8 Route25_SeaCottage_EventScript_RunCellSeparator[];
extern void ShakeScreen(void);
extern void RunTurnActionsFunctions(void);
extern void CB2_InitMainMenu(void);
extern void SetWarpsToRollCredits(void);
extern bool32 IsMapNamePopupTaskActive(void);
extern u16 gSpecialVar_ItemId;
extern const u8 SSAnne_Exterior_ExitSSAnne[];
extern void DoSeagallopFerryScene(void);
extern const struct SpriteTemplate *const gFieldEffectObjectTemplatePointers[];

enum { STAGE_FIELD, STAGE_BATTLE, STAGE_BLANK };

struct ViewerScene
{
    u8 stage;
    s8 mapGroup;
    s8 mapNum;
    s8 x;
    s8 y;
    u8 face;
    u8 quiet;
    u8 loop;
    u8 scrolls; // its background always moves, so that doesn't count
    u16 playerSpecies;
    u16 foeSpecies;
    u32 battleType;
    s32 arg;
    void (*init)(s32 arg);
    void (*ready)(s32 arg);
    const u16 *prep;
    bool8 (*prepDone)(void);
    void (*begin)(s32 arg);
    const u16 *keys;
    bool8 (*done)(void);
};

// Button scripts, made by build_rom.py.
#define KEYS_PRESS(mask) (mask)
#define KEYS_HOLD  0x1000 // | mask, then the number of frames
#define KEYS_WAIT  0x2000 // then the number of frames
#define KEYS_STILL 0x3000
#define KEYS_MASH  0x4000 // | mask
#define KEYS_USED  0x5000 // until a button no longer skips an item's animation
#define KEYS_END   0xFFFF
#define KEYS_MASK  0x03FF

#define STILL_FRAMES 12
#define STILL_LIMIT  240 // some screens never are, such as the Teachy TV's
#define MASH_EVERY   10

enum
{
    RUN_NONE,
    RUN_LOADING,   // waiting for the map or battle
    RUN_READYING,  // a "ready" function's animation is playing
    RUN_PREPARING, // pressing the preparation's buttons
    RUN_WAITING,   // prepared, waiting for the go
    RUN_PLAYING,
};

EWRAM_DATA static u8 sRunState = RUN_NONE;
EWRAM_DATA static const struct ViewerScene *sScene = NULL;
EWRAM_DATA static const u16 *sKeys = NULL;
EWRAM_DATA static u16 sKeyTimer = 0;
EWRAM_DATA static u16 sStillFrames = 0;
EWRAM_DATA static u16 sWaited = 0;
EWRAM_DATA static bool8 sWasFading = FALSE;
EWRAM_DATA static bool8 sFadedIn = FALSE; // a screen other than the map has faded in
EWRAM_DATA static u32 sLastChange = 0; // frame
EWRAM_DATA static u32 sSignature = 0;
EWRAM_DATA static bool8 sLeftField = FALSE;
EWRAM_DATA static u8 sElevatorTasks = 0;
EWRAM_DATA static u8 sSide = 0; // which side of the battle to show
EWRAM_DATA u8 gViewerTerrain = 0xFF;
EWRAM_DATA u32 gViewerDrawCount = 0; // text, windows and tilemaps sent to the screen

static struct ObjectEvent *Viewer_Player(void)
{
    return &gObjectEvents[gPlayerAvatar.objectEventId];
}

// --- When something is over ---------------------------------------------------------

static bool8 Done_Commands(void)
{
    return gBattleControllerExecFlags == 0;
}

static bool8 Done_Special(void)
{
    return !gBattleSpritesDataPtr->healthBoxesData[sSide].specialAnimActive;
}

static bool8 Done_BattleMenu(void)
{
    return gMain.callback2 == BattleMainCB2 && gBattle_BG0_Y == 160;
}

static bool8 Done_OnField(void)
{
    return gMain.callback2 == CB2_Overworld && !gPaletteFade.active;
}

static bool8 Done_FieldFree(void)
{
    return Done_OnField() && !ArePlayerFieldControlsLocked() && gPlayerAvatar.tileTransitionState != T_TILE_TRANSITION;
}

static bool8 Done_LeftField(void)
{
    return gMain.callback2 != CB2_Overworld;
}

static bool8 Done_FadedIn(void)
{
    return sFadedIn;
}

static bool8 Done_RoundTrip(void)
{
    return sLeftField && Done_OnField();
}

static bool8 Done_Warped(void)
{
    return sLeftField && Done_FieldFree();
}

static bool8 Done_Message(void)
{
    return !IsFieldMessageBoxHidden();
}

static bool8 Done_Effect(void)
{
    return !FieldEffectActiveListContains(sScene->arg);
}

static bool8 Done_Poison(void)
{
    return !FldEffPoison_IsActive();
}

static bool8 Done_Transition(void)
{
    return IsBattleTransitionDone();
}

static bool8 Done_Title(void)
{
    return gMain.callback2 == CB2_TitleScreenRun && !gPaletteFade.active;
}

static bool8 Done_Elevator(void)
{
    // The sound that plays as it arrives.
    return !IsSEPlaying() && GetTaskCount() <= sElevatorTasks;
}

static bool8 Done_Autosave(void)
{
    return GetSpriteTileStartByTag(0x5AF1) == 0xFFFF; // TAG_AUTOSAVE_INDICATOR
}

static bool8 Done_PickedUp(void)
{
    return IsMonBeingMoved() && gStorage->cursorSprite->y2 == 0;
}

static bool8 Done_MapName(void)
{
    return !IsMapNamePopupTaskActive();
}

static bool8 Done_Waiting(void)
{
    // A question is on screen: Yes/No opens a second window.
    return sStillFrames > 20;
}

// --- Preparing the save -------------------------------------------------------------

static void Viewer_SetUpSave(void)
{
    static const u16 sParty[][2] =
    {
        {SPECIES_CHARIZARD, 50}, {SPECIES_PIDGEOT, 50}, {SPECIES_RAICHU, 50},
        {SPECIES_LAPRAS, 50}, {SPECIES_SNORLAX, 50}, {SPECIES_GENGAR, 50},
    };
    static const u16 sItems[] =
    {
        ITEM_POTION, ITEM_RARE_CANDY, ITEM_ESCAPE_ROPE, ITEM_POKE_BALL, ITEM_MASTER_BALL, ITEM_BICYCLE,
        ITEM_TOWN_MAP, ITEM_TM_CASE, ITEM_BERRY_POUCH, ITEM_TM01, ITEM_ORAN_BERRY, ITEM_FAME_CHECKER,
        ITEM_TEACHY_TV, ITEM_FLASHLIGHT, ITEM_CHAINSAW, ITEM_FLIGHT_PASS, ITEM_EXOSKELETON, ITEM_KYOGRE_BOAT,
        ITEM_IRON_GLOVES, ITEM_AQUA_ASCENDER, ITEM_OLD_ROD, ITEM_ITEMFINDER, ITEM_VS_SEEKER, ITEM_SILPH_SCOPE,
        ITEM_COIN_CASE,
    };
    u16 move = MOVE_SLASH;
    u8 pp = 20;
    u32 i;

    ZeroPlayerPartyMons();
    for (i = 0; i < PARTY_SIZE; i++)
    {
        CreateMon(&gPlayerParty[i], sParty[i][0], sParty[i][1], 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
        // The scenes that fight pick the first move.
        SetMonData(&gPlayerParty[i], MON_DATA_MOVE1, &move);
        SetMonData(&gPlayerParty[i], MON_DATA_PP1, &pp);
    }
    CalculatePlayerPartyCount();
    for (i = 0; i < NELEMS(sItems); i++)
        AddBagItem(sItems[i], 5);
    for (i = 0; i < NUM_BADGES; i++)
        FlagSet(FLAG_BADGE01_GET + i);
    for (i = FLAG_WORLD_MAP_PALLET_TOWN; i < FLAG_WORLD_MAP_VIRIDIAN_FOREST; i++)
        FlagSet(i);
    VarSet(VAR_MAP_SCENE_FOUR_ISLAND, 1); // or the rival walks in
    FlagSet(FLAG_SYS_POKEDEX_GET);
    FlagSet(FLAG_SYS_POKEMON_GET);
    FlagSet(FLAG_SYS_B_DASH);
    FlagSet(FLAG_SYS_SEVII_MAP_123);
    FlagSet(FLAG_SYS_SEVII_MAP_4567);
    for (i = 1; i <= 60; i++)
    {
        GetSetPokedexFlag(i, FLAG_SET_SEEN);
        if (i != 16) // Pidgey, for the scene that catches a new one
            GetSetPokedexFlag(i, FLAG_SET_CAUGHT);
    }
    for (i = 0; i < 8; i++)
        gPokemonStoragePtr->boxes[0][i * 3] = gPlayerParty[i % PARTY_SIZE].box;
    SetLastHealLocationWarp(HEAL_LOCATION_VIRIDIAN_CITY);
    HelpSystem_Enable();
}

static void I_Item(s32 item)
{
    gSaveBlock1Ptr->registeredItem = item;
    // So that a scene starting by the bike or a bag item never finds it missing.
    if (!CheckBagHasItem(item, 1))
        AddBagItem(item, 1);
}

static void I_NoWild(s32 arg)
{
    VarSet(VAR_REPEL_STEP_COUNT, 250);
    gSaveBlock1Ptr->location.warpId = -1;
}

static void I_VisitedCaves(s32 arg)
{
    u32 i;

    for (i = FLAG_WORLD_MAP_VIRIDIAN_FOREST; i <= FLAG_WORLD_MAP_BIRTH_ISLAND_EXTERIOR; i++)
        FlagSet(i);
}

static void I_League(s32 arg)
{
    u32 i;

    // The rooms' own scripts would walk the player in and start the battle.
    VarSet(VAR_MAP_SCENE_POKEMON_LEAGUE, 100);
    FlagSet(FLAG_DEFEATED_LORELEI);
    FlagSet(FLAG_DEFEATED_BRUNO);
    FlagSet(FLAG_DEFEATED_AGATHA);
    FlagSet(FLAG_DEFEATED_LANCE);
    for (i = TRAINER_CHAMPION_FIRST_SQUIRTLE; i <= TRAINER_CHAMPION_FIRST_CHARMANDER; i++)
        FlagSet(TRAINER_FLAGS_START + i);
}

static void I_TrainersBeaten(s32 arg)
{
    u32 i;

    for (i = TRAINER_FLAGS_START; i <= TRAINER_FLAGS_END; i++)
        FlagSet(i);
}

static void I_Safari(s32 arg)
{
    EnterSafariMode();
}

static void I_NoScope(s32 arg)
{
    RemoveBagItem(ITEM_SILPH_SCOPE, 99);
}

static void I_MasterBall(s32 arg)
{
    RemoveBagItem(ITEM_POKE_BALL, 5); // so that it's the first ball in the bag
}

static void Viewer_SetExpBeforeLevel(u16 species, u8 level)
{
    u32 exp;

    CreateMon(&gPlayerParty[0], species, level - 1, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
    exp = gExperienceTables[gSpeciesInfo[species].growthRate][level] - 1;
    SetMonData(&gPlayerParty[0], MON_DATA_EXP, &exp);
    CalculateMonStats(&gPlayerParty[0]);
}

static void Viewer_StrongMon(u16 species, u8 level)
{
    u16 stat = 900;
    u16 move = MOVE_SLASH;
    u8 pp = 20;

    Viewer_SetExpBeforeLevel(species, level);
    SetMonData(&gPlayerParty[0], MON_DATA_ATK, &stat);
    SetMonData(&gPlayerParty[0], MON_DATA_SPEED, &stat);
    SetMonData(&gPlayerParty[0], MON_DATA_MOVE1, &move);
    SetMonData(&gPlayerParty[0], MON_DATA_PP1, &pp);
}

static void I_AlmostLevel(s32 arg)
{
    Viewer_StrongMon(SPECIES_SNORLAX, 45);
}

static void I_AboutToEvolve(s32 arg)
{
    Viewer_StrongMon(SPECIES_CHARMELEON, 36);
}

static void I_LastBreath(s32 arg)
{
    u16 hp = 1;
    u32 i;

    for (i = 1; i < PARTY_SIZE; i++)
        ZeroMonData(&gPlayerParty[i]);
    SetMonData(&gPlayerParty[0], MON_DATA_HP, &hp);
    CalculatePlayerPartyCount();
}

static void I_Mart(s32 arg)
{
    SetMoney(&gSaveBlock1Ptr->money, 50000);
    VarSet(VAR_MAP_SCENE_VIRIDIAN_CITY_MART, 2); // Oak's parcel is delivered
}

static void I_Coins(s32 arg)
{
    SetCoins(500);
}

static void I_VsSeeker(s32 item)
{
    I_Item(item);
    gSaveBlock1Ptr->trainerRematchStepCounter = 100;
}

// --- Battle animations, on a battle at rest -----------------------------------------

// The same way a battle script does it.
static void Viewer_Command(void)
{
    MarkBattlerForControllerExec(gActiveBattler);
}

static void Viewer_SetSide(u8 side)
{
    gActiveBattler = side;
    gBattlerAttacker = side;
    gBattlerTarget = side ^ 1;
    gEffectBattler = side ^ 1;
}

static void B_Status1(s32 status)
{
    Viewer_SetSide(sSide);
    BtlController_EmitStatusAnimation(BUFFER_A, FALSE, status);
    Viewer_Command();
}

static void B_Status2(s32 status)
{
    Viewer_SetSide(sSide);
    BtlController_EmitStatusAnimation(BUFFER_A, TRUE, status);
    Viewer_Command();
}

static void B_General(s32 arg) // animation | argument << 8
{
    Viewer_SetSide(sSide);
    BtlController_EmitBattleAnimation(BUFFER_A, arg & 0xFF, arg >> 8);
    Viewer_Command();
}

static void B_GeneralFoe(s32 arg)
{
    sSide = 1;
    B_General(arg);
}

static void B_Snatch(s32 arg)
{
    // As snatchsetbattlers does it: the one who snatches is the target.
    Viewer_SetSide(sSide);
    gBattlerTarget = sSide;
    BtlController_EmitBattleAnimation(BUFFER_A, B_ANIM_SNATCH_MOVE, 0);
    Viewer_Command();
}

static void B_LeechSeed(s32 arg)
{
    // The seeded Pokémon plays it, and the argument says who drains whom.
    B_General(B_ANIM_LEECH_SEED_DRAIN | ((sSide | ((sSide ^ 1) << 8)) << 8));
}

static void B_SafariReaction(s32 message)
{
    gBattleCommunication[MULTISTRING_CHOOSER] = message;
    B_GeneralFoe(B_ANIM_SAFARI_REACTION);
}

static void B_Special(s32 id)
{
    Viewer_SetSide(sSide);
    InitAndLaunchSpecialAnimation(sSide, sSide, sSide, id);
}

static void B_LevelUp(s32 arg)
{
    sSide = 0;
    B_Special(B_ANIM_LVL_UP);
}

static void B_Hit(s32 arg)
{
    Viewer_SetSide(sSide);
    BtlController_EmitHitAnimation(BUFFER_A);
    Viewer_Command();
}

static struct Pokemon *Viewer_Mon(void)
{
    return sSide == 0 ? &gPlayerParty[gBattlerPartyIndexes[0]] : &gEnemyParty[gBattlerPartyIndexes[1]];
}

static void B_HpDrain(s32 arg)
{
    Viewer_SetSide(sSide);
    BtlController_EmitHealthBarUpdate(BUFFER_A, GetMonData(Viewer_Mon(), MON_DATA_MAX_HP) * 3 / 4);
    Viewer_Command();
}

static void B_HpHealSetup(s32 arg)
{
    u16 hp = GetMonData(Viewer_Mon(), MON_DATA_MAX_HP) / 4;

    SetMonData(Viewer_Mon(), MON_DATA_HP, &hp);
    UpdateHealthboxAttribute(gHealthboxSpriteIds[sSide], Viewer_Mon(), HEALTHBOX_ALL);
}

static void B_HpHeal(s32 arg)
{
    Viewer_SetSide(sSide);
    BtlController_EmitHealthBarUpdate(BUFFER_A, -(GetMonData(Viewer_Mon(), MON_DATA_MAX_HP) / 2));
    Viewer_Command();
}

static void B_Exp(s32 arg)
{
    u16 species = GetMonData(&gPlayerParty[0], MON_DATA_SPECIES);
    const u32 *table = gExperienceTables[gSpeciesInfo[species].growthRate];

    sSide = 0;
    Viewer_SetSide(0);
    BtlController_EmitExpUpdate(BUFFER_A, 0, (table[VIEWER_LEVEL + 1] - table[VIEWER_LEVEL]) * 3 / 4);
    Viewer_Command();
}

static void B_SubstituteBehindSetup(s32 arg)
{
    gBattleSpritesDataPtr->battlerData[sSide].behindSubstitute = 1;
}

static void B_SubstituteSetup(s32 arg)
{
    B_SubstituteBehindSetup(0);
    B_Special(B_ANIM_MON_TO_SUBSTITUTE);
}

static void B_BallThrow(s32 arg) // item | outcome << 16
{
    sSide = 0;
    Viewer_SetSide(0);
    gLastUsedItem = arg & 0xFFFF;
    BtlController_EmitBallThrowAnim(BUFFER_A, arg >> 16);
    Viewer_Command();
}

static void B_Withdraw(s32 arg)
{
    Viewer_SetSide(sSide);
    BtlController_EmitReturnMonToBall(BUFFER_A, FALSE);
    Viewer_Command();
}

static void B_SendOutSetup(s32 arg) // ball | shiny << 16
{
    u16 ball = arg;

    if (arg >> 16)
    {
        u16 species = GetMonData(Viewer_Mon(), MON_DATA_SPECIES);
        u32 otId = GetMonData(Viewer_Mon(), MON_DATA_OT_ID);

        CreateMon(Viewer_Mon(), species, VIEWER_LEVEL, 0, TRUE, (otId >> 16) ^ (otId & 0xFFFF), OT_ID_PRESET, otId);
    }
    SetMonData(Viewer_Mon(), MON_DATA_POKEBALL, &ball);
    B_Withdraw(0);
}

static void B_SendOut(s32 arg)
{
    Viewer_SetSide(sSide);
    if (sSide == 1)
        BattleLoadOpponentMonSpriteGfx(Viewer_Mon(), 1);
    BtlController_EmitSwitchInAnim(BUFFER_A, gBattlerPartyIndexes[sSide], FALSE);
    Viewer_Command();
}

static void B_Faint(s32 arg)
{
    Viewer_SetSide(sSide);
    BtlController_EmitFaintAnimation(BUFFER_A);
    Viewer_Command();
}

// --- In a running battle -------------------------------------------------------------

static void B_LastFoe(s32 arg)
{
    u16 hp = 0, one = 1;
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++)
        SetMonData(&gEnemyParty[i], MON_DATA_HP, i < 2 ? &one : &hp);
    for (i = 1; i < gBattlersCount; i += 2)
        gBattleMons[i].hp = 1;
    if (gBattlersCount == 2)
        SetMonData(&gEnemyParty[1], MON_DATA_HP, &hp);
}

// Takes the turn over from the menu the player is choosing in.
static void Viewer_LeaveBattleMenu(void)
{
    gActiveBattler = 0;
    SetControllerToPlayer();
    gBattleControllerExecFlags = 0;
    gBattle_BG0_Y = 0;
}

static void B_FoeFlees(s32 arg)
{
    Viewer_LeaveBattleMenu();
    gBattleOutcome = B_OUTCOME_MON_FLED;
    gBattleMainFunc = RunTurnActionsFunctions;
    gCurrentTurnActionNumber = gBattlersCount;
}

// --- From the map ----------------------------------------------------------------------

static void Viewer_LockField(void)
{
    LockPlayerFieldControls();
    FreezeObjectEvents();
}

static void F_Transition(s32 id)
{
    Viewer_LockField();
    PlayMapChosenOrBattleBGM(0);
    BattleTransition_StartOnField(id);
}

static void F_WildBattle(s32 arg) // species | level << 16
{
    ZeroEnemyPartyMons();
    CreateMon(&gEnemyParty[0], arg & 0xFFFF, arg >> 16, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
    StartWildBattle();
}

static void F_LegendaryBattle(s32 species)
{
    ZeroEnemyPartyMons();
    CreateMon(&gEnemyParty[0], species, 70, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
    StartLegendaryBattle();
}

static void F_MarowakBattle(s32 arg)
{
    StartMarowakBattle();
}

static void F_TrainerBattle(s32 trainer)
{
    Viewer_LockField();
    gTrainerBattleOpponent_A = trainer;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    if (gTrainers[trainer].doubleBattle)
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
    // Without a script waiting for the result, the map comes back as after a wild battle.
    gMain.savedCallback = CB2_EndWildBattle;
    DoTrainerBattle();
}

static void F_Emote(s32 effect)
{
    LockPlayerFieldControls();
    ObjectEventGetLocalIdAndMap(Viewer_Player(), &gFieldEffectArguments[0], &gFieldEffectArguments[1], &gFieldEffectArguments[2]);
    FieldEffectStart(effect);
}

static void Viewer_EffectArguments(void)
{
    gFieldEffectArguments[0] = Viewer_Player()->currentCoords.x;
    gFieldEffectArguments[1] = Viewer_Player()->currentCoords.y;
    gFieldEffectArguments[2] = Viewer_Player()->previousElevation;
    gFieldEffectArguments[3] = 2;
    gFieldEffectArguments[4] = LOCALID_PLAYER << 8 | gSaveBlock1Ptr->location.mapNum;
    gFieldEffectArguments[5] = gSaveBlock1Ptr->location.mapGroup;
    gFieldEffectArguments[6] = (u8)gSaveBlock1Ptr->location.mapNum << 8 | (u8)gSaveBlock1Ptr->location.mapGroup;
    gFieldEffectArguments[7] = 0;
}

static void F_FieldEffectHere(s32 effect)
{
    Viewer_EffectArguments();
    FieldEffectStart(effect);
}

static void F_FieldEffect(s32 effect)
{
    LockPlayerFieldControls();
    FieldEffectStart(effect);
}

static void F_FieldMove(s32 effect)
{
    LockPlayerFieldControls();
    gFieldEffectArguments[0] = effect == FLDEFF_FIELD_MOVE_SHOW_MON_INIT ? 1 : 0; // party slot
    if (effect == FLDEFF_USE_TELEPORT)
        SetWarpDestinationToLastHealLocation();
    if (effect == FLDEFF_USE_DIG)
        SetWarpDestinationToEscapeWarp();
    FieldEffectStart(effect);
}

static void F_SetEscape(s32 arg)
{
    SetEscapeWarp(MAP_GROUP(MAP_ROUTE4), MAP_NUM(MAP_ROUTE4), -1, 19, 6);
}

static void F_EscapeRope(s32 arg)
{
    Overworld_ResetStateAfterDigEscRope();
    SetWarpDestinationToEscapeWarp();
    StartEscapeRopeFieldEffect();
}

static void F_WhiteOut(s32 arg)
{
    Viewer_LockField();
    SetMainCallback2(CB2_WhiteOut);
}

static void F_Ferry(s32 arg)
{
    gSpecialVar_0x8004 = SEAGALLOP_VERMILION_CITY;
    gSpecialVar_0x8006 = SEAGALLOP_ONE_ISLAND;
    LockPlayerFieldControls();
    DoSeagallopFerryScene();
}

static void F_Elevator(s32 arg)
{
    sElevatorTasks = GetTaskCount();
    gSpecialVar_0x8005 = 1;
    gSpecialVar_0x8006 = 6;
    LockPlayerFieldControls();
    AnimateElevator();
}

static void F_MapName(s32 arg)
{
    ShowMapNamePopup(FALSE);
}

static void F_EnterPlace(s32 arg) // group | map << 8 | x << 16 | y << 24
{
    LockPlayerFieldControls();
    SetWarpDestination(arg & 0xFF, (arg >> 8) & 0xFF, -1, (arg >> 16) & 0xFF, (arg >> 24) & 0xFF);
    DoWarp();
}

static void F_Message(s32 arg)
{
    static const u8 sText[] = _("This is how a message box opens,\nand how its text appears.");

    LockPlayerFieldControls();
    ShowFieldMessage(sText);
}

static void F_YesNo(s32 arg)
{
    LockPlayerFieldControls();
    DisplayYesNoMenuDefaultYes();
}

static void F_Autosave(s32 arg)
{
    gSaveBlock2Ptr->optionsAutosaveOff = FALSE;
    Autosave_Request();
}

static void F_Poison(s32 arg)
{
    LockPlayerFieldControls();
    FldEffPoison_Start();
}

static void F_StrengthOn(s32 arg)
{
    FlagSet(FLAG_SYS_USE_STRENGTH);
}

static void F_Teleporter(s32 arg)
{
    ScriptContext_SetupScript(Route25_SeaCottage_EventScript_RunCellSeparator);
}

static void F_Quake(s32 arg)
{
    // As in the Tanoby Key chamber.
    LockPlayerFieldControls();
    gSpecialVar_0x8004 = 3;
    gSpecialVar_0x8005 = 0;
    gSpecialVar_0x8006 = 12;
    gSpecialVar_0x8007 = 3;
    ShakeScreen();
}

static void Viewer_DeoxysArguments(void)
{
    LockPlayerFieldControls();
    gFieldEffectArguments[0] = 1;
    gFieldEffectArguments[1] = gSaveBlock1Ptr->location.mapNum;
    gFieldEffectArguments[2] = gSaveBlock1Ptr->location.mapGroup;
}

static void F_DeoxysMove(s32 arg)
{
    Viewer_DeoxysArguments();
    gFieldEffectArguments[3] = 11;
    gFieldEffectArguments[4] = 14;
    gFieldEffectArguments[5] = 5;
    FieldEffectStart(FLDEFF_MOVE_DEOXYS_ROCK);
}

static void F_DeoxysBreak(s32 arg)
{
    Viewer_DeoxysArguments();
    FieldEffectStart(FLDEFF_DESTROY_DEOXYS_ROCK);
}

static void F_Weather(s32 weather)
{
    SetNextWeather(weather);
}

static void F_SSAnne(s32 arg)
{
    ScriptContext_SetupScript(SSAnne_Exterior_ExitSSAnne);
}

// --- Whole screens -------------------------------------------------------------------

static void Viewer_LeaveField(MainCallback callback)
{
    Viewer_LockField();
    if (gMain.callback2 == CB2_Overworld)
        CleanupOverworldWindowsAndTilemaps();
    SetMainCallback2(callback);
}

static void N_BattleIntro(s32 terrain)
{
    gViewerTerrain = terrain;
    ZeroEnemyPartyMons();
    CreateMon(&gEnemyParty[0], VIEWER_OPPONENT_SPECIES, VIEWER_LEVEL, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gBattleTypeFlags = 0;
    PlayBattleBGM();
    SetMainCallback2(CB2_InitBattle);
}

static void N_Intro(s32 arg)
{
    SetMainCallback2(CB2_InitCopyrightScreenAfterBootup);
}

static void N_Title(s32 arg)
{
    SetMainCallback2(CB2_InitTitleScreen);
}

static void N_OakSpeech(s32 arg)
{
    SetMainCallback2(CB2_InitMainMenu); // without a saved game, it goes straight on
}

static void N_Evolution(s32 species)
{
    Viewer_LockField();
    CreateMon(&gPlayerParty[0], species, 36, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
    gCB2_AfterEvolution = CB2_ReturnToField;
    BeginEvolutionScene(&gPlayerParty[0], GetEvolutionTargetSpecies(&gPlayerParty[0], EVO_MODE_NORMAL, 0), TRUE, 0);
}

static void N_EggHatch(s32 arg)
{
    CreateEgg(&gPlayerParty[0], SPECIES_TOGEPI, FALSE);
    gSpecialVar_0x8004 = 0;
    EggHatch();
}

static void N_Trade(s32 arg)
{
    gSpecialVar_0x8004 = 0; // which trade
    gSpecialVar_0x8005 = 1; // which party slot
    CreateInGameTradePokemon();
    DoInGameTradeScene();
}

static void N_UseItem(s32 item)
{
    Viewer_LeaveField(CB2_ReturnToField);
    gSpecialVar_ItemId = item;
    StartUseItemAnim_Normal(0, item, CB2_ReturnToField);
}

static void N_TMOverMove(s32 item)
{
    Viewer_LeaveField(CB2_ReturnToField);
    gSpecialVar_ItemId = item;
    StartUseItemAnim_ForgetMoveAndLearnTMorHM(0, item, MOVE_SCRATCH, CB2_ReturnToField);
}

static void N_HallOfFame(s32 arg)
{
    SetMainCallback2(CB2_DoHallOfFameScreen);
}

static void N_Credits(s32 arg)
{
    SetWarpsToRollCredits();
}

static void N_Slots(s32 arg)
{
    PlaySlotMachine(0, CB2_ReturnToField);
}

static void N_Naming(s32 arg)
{
    Viewer_LockField();
    CleanupOverworldWindowsAndTilemaps();
    DoNamingScreen(NAMING_SCREEN_NICKNAME, gStringVar2, SPECIES_CHARIZARD, 0, 0, CB2_ReturnToField);
}

static void N_Diploma(s32 arg)
{
    ShowDiploma();
}

// --- Running a scene -----------------------------------------------------------------

#include "scenes_table.inc.c"

// What the player and the effects on the map are doing. The other people don't count:
// some of them walk around all the time.
static u32 Viewer_FieldSprites(void)
{
    u32 hash = 0;
    u32 i, j;

    for (i = 0; i < MAX_SPRITES; i++)
    {
        struct Sprite *sprite = &gSprites[i];

        if (!sprite->inUse || sprite->invisible)
            continue;
        for (j = 0; j < OBJECT_EVENTS_COUNT; j++)
        {
            if (gObjectEvents[j].active && !gObjectEvents[j].isPlayer && gObjectEvents[j].spriteId == i)
                break;
        }
        if (j == OBJECT_EVENTS_COUNT)
            hash = hash * 33 + ((sprite->x + sprite->x2) << 16) + ((sprite->y + sprite->y2) << 8) + sprite->oam.tileNum + sprite->animCmdIndex;
    }
    return hash;
}

static u32 Viewer_Signature(void)
{
    static const u8 sRegisters[] =
    {
        REG_OFFSET_DISPCNT, REG_OFFSET_BG0CNT, REG_OFFSET_BG1CNT, REG_OFFSET_BG2CNT, REG_OFFSET_BG3CNT,
        REG_OFFSET_BG0HOFS, REG_OFFSET_BG0VOFS, REG_OFFSET_BG1HOFS, REG_OFFSET_BG1VOFS,
        REG_OFFSET_BG2HOFS, REG_OFFSET_BG2VOFS, REG_OFFSET_BG3HOFS, REG_OFFSET_BG3VOFS,
        REG_OFFSET_WIN0H, REG_OFFSET_WIN0V, REG_OFFSET_WIN1H, REG_OFFSET_WIN1V, REG_OFFSET_WININ, REG_OFFSET_WINOUT,
        REG_OFFSET_BLDCNT, REG_OFFSET_BLDALPHA, REG_OFFSET_BLDY,
    };
    u32 hash = (u32)gMain.callback2;
    u32 i;

    for (i = 0; i < NELEMS(sRegisters); i++)
    {
        if (!(sScene->scrolls && sRegisters[i] >= REG_OFFSET_BG0HOFS && sRegisters[i] <= REG_OFFSET_BG3VOFS))
            hash = hash * 33 + GetGpuReg(sRegisters[i]);
    }
    hash = hash * 33 + gViewerDrawCount;
    hash = hash * 33 + GetTaskCount();
    hash = hash * 33 + Viewer_CountSprites();
    if (sScene->stage == STAGE_FIELD && gMain.callback2 == CB2_Overworld)
        hash = hash * 33 + Viewer_FieldSprites();
    hash = hash * 33 + gPlayerAvatar.tileTransitionState;
    hash = hash * 33 + ArePlayerFieldControlsLocked();
    return hash;
}

static void Viewer_WatchScreen(void)
{
    u32 signature = Viewer_Signature();
    bool8 busy = gPaletteFade.active || IsDma3ManagerBusyWithBgCopy() || signature != sSignature;
    u32 i;

    for (i = 0; i < 4 && !busy; i++)
        busy = IsTextPrinterActive(i);
    if (gMain.callback2 == CB2_Overworld && !IsWeatherNotFadingIn())
        busy = TRUE;
    sSignature = signature;
    if (gMain.callback2 != CB2_Overworld)
    {
        sLeftField = TRUE;
        if (sWasFading && !gPaletteFade.active)
            sFadedIn = TRUE;
    }
    sWasFading = gMain.callback2 != CB2_Overworld && gPaletteFade.active;
    if (busy)
    {
        sStillFrames = 0;
        sLastChange = gMain.vblankCounter2;
    }
    else if (sStillFrames < 0xFFFF)
    {
        sStillFrames++;
    }
}

static void Viewer_StartKeys(const u16 *keys)
{
    sKeys = keys;
    sKeyTimer = 0;
    sStillFrames = 0;
}

static void Viewer_Press(u16 mask)
{
    gMain.newKeys = gMain.newKeysRaw = gMain.newAndRepeatedKeys = mask;
    gMain.heldKeys = gMain.heldKeysRaw = mask;
}

// Presses this frame's buttons. TRUE once the script is over; mashing never is.
static bool8 Viewer_RunKeys(void)
{
    u16 mask = *sKeys & KEYS_MASK;

    if (*sKeys == KEYS_END)
        return TRUE;

    switch (*sKeys & 0xF000)
    {
    case KEYS_PRESS(0):
        // Two frames, so that the same button counts as new when pressed again.
        if (sKeyTimer++ == 0)
        {
            Viewer_Press(mask);
        }
        else
        {
            sKeyTimer = 0;
            sKeys++;
        }
        break;
    case KEYS_HOLD:
        if (sKeyTimer == 0)
            Viewer_Press(mask);
        gMain.heldKeys = gMain.heldKeysRaw = mask;
        if (++sKeyTimer >= sKeys[1])
        {
            sKeyTimer = 0;
            sKeys += 2;
        }
        break;
    case KEYS_WAIT:
        if (++sKeyTimer >= sKeys[1])
        {
            sKeyTimer = 0;
            sKeys += 2;
        }
        break;
    case KEYS_STILL:
        if (sKeyTimer == 0)
            sStillFrames = 0;
        if (sStillFrames >= STILL_FRAMES || ++sKeyTimer > STILL_LIMIT)
        {
            sKeyTimer = 0;
            sKeys++;
        }
        break;
    case KEYS_USED:
        if (++sKeyTimer > 10 && GetPSAStruct()->cancelDisabled)
        {
            sKeyTimer = 0;
            sKeys++;
        }
        break;
    case KEYS_MASH:
        if (++sKeyTimer >= MASH_EVERY)
        {
            sKeyTimer = 0;
            Viewer_Press(mask);
        }
        break;
    }
    return *sKeys == KEYS_END;
}

static bool8 Viewer_IsMashing(void)
{
    return *sKeys != KEYS_END && (*sKeys & 0xF000) == KEYS_MASH;
}

static void Viewer_SendReady(void)
{
    u32 values[3];

    gAnimViewerRequest.magic = VIEWER_MAGIC;
    gAnimViewerRequest.id = 0;
    values[0] = (u32)&gAnimViewerRequest;
    values[1] = gAnimViewerRequest.scene;
    values[2] = gAnimViewerRequest.attacker;
    Viewer_Log("READY", values, 3);
}

// Loads the stage of a scene. The request's id is only used when playing.
static void Viewer_LoadScene(u16 number)
{
    sScene = &sViewerScenes[number];
    sSide = gAnimViewerRequest.attacker & 1;
    sLeftField = FALSE;
    gViewerTerrain = 0xFF;
    gSaveBlock2Ptr->optionsTextSpeed = OPTIONS_TEXT_SPEED_FAST;
    if (sScene->stage != STAGE_BATTLE)
        Viewer_SetUpSave();
    if (sScene->init != NULL)
        sScene->init(sScene->arg);

    switch (sScene->stage)
    {
    case STAGE_BATTLE:
        gViewerTerrain = BATTLE_TERRAIN_GRASS;
        if (sScene->playerSpecies != 0)
            CreateMon(&gPlayerParty[0], sScene->playerSpecies, VIEWER_LEVEL, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
        if (sScene->foeSpecies != 0)
            CreateMon(&gEnemyParty[0], sScene->foeSpecies, VIEWER_LEVEL, 0, FALSE, 0, OT_ID_PLAYER_ID, 0);
        gNumSafariBalls = 30;
        Viewer_StartBattle(sScene->battleType);
        break;
    case STAGE_FIELD:
        SetWarpDestination(sScene->mapGroup, sScene->mapNum, -1, sScene->x, sScene->y);
        WarpIntoMap();
        gFieldCallback = NULL;
        gFieldCallback2 = NULL;
        SetMainCallback2(CB2_LoadMap);
        break;
    }
    sWaited = 0;
    sRunState = RUN_LOADING;
    Viewer_StartKeys(sNoKeys);
}

static bool8 Viewer_StageIsReady(void)
{
    switch (sScene->stage)
    {
    case STAGE_BATTLE:
        return sViewerState == VIEWER_IDLE;
    case STAGE_FIELD:
        // The name of the place has to be gone as well.
        if (!Done_FieldFree() || IsMapNamePopupTaskActive())
            return FALSE;
        // It never gets still in places like shallow water.
        return sStillFrames >= 20 || ++sWaited >= STILL_LIMIT;
    default:
        return TRUE;
    }
}

static void Viewer_StartScene(void)
{
    u32 values[4];

    sSide = gAnimViewerRequest.attacker & 1;
    sRunState = RUN_PLAYING;
    sLeftField = FALSE;
    sFadedIn = FALSE;
    gSaveBlock2Ptr->optionsTextSpeed = (gAnimViewerRequest.flags & VIEWER_FLAG_FAST) ? OPTIONS_TEXT_SPEED_FAST : OPTIONS_TEXT_SPEED_MID;
    // At the end of a battle animation, the game turns the music up again. It doesn't have to
    // fade out here, so it's stopped, as for the moves. See AnimViewer_TickScene.
    if (sScene->stage == STAGE_BATTLE && (gAnimViewerRequest.flags & VIEWER_FLAG_NO_MUSIC))
        m4aMPlayStop(&gMPlayInfo_BGM);
    sViewerStartFrame = gMain.vblankCounter2;
    sLastChange = sViewerStartFrame;
    values[0] = gAnimViewerRequest.id;
    values[1] = gAnimViewerRequest.scene;
    values[2] = Viewer_CountSprites();
    values[3] = GetTaskCount();
    Viewer_Log("START", values, 4);
    sViewerTracing = (gAnimViewerRequest.flags & VIEWER_FLAG_TRACE) != 0;
    Viewer_StartKeys(sScene->keys);
    if (sScene->begin != NULL)
        sScene->begin(sScene->arg);
}

static void Viewer_FinishScene(void)
{
    u32 values[6];
    u32 end = sScene->quiet > 1 ? sLastChange : gMain.vblankCounter2;

    values[0] = gAnimViewerRequest.id;
    values[1] = gAnimViewerRequest.scene;
    values[2] = values[3] = end - sViewerStartFrame;
    values[4] = Viewer_CountSprites();
    values[5] = GetTaskCount();
    Viewer_Log("END", values, 6);
    sRunState = RUN_NONE;
    if (!sScene->loop)
        sViewerTracing = FALSE;
}

static void AnimViewer_TickScene(void)
{
    // Stopping it instead would freeze map changes, which wait for the music to fade out.
    if (sScene != NULL && (gAnimViewerRequest.flags & VIEWER_FLAG_NO_MUSIC))
        m4aMPlayVolumeControl(&gMPlayInfo_BGM, TRACKS_ALL, 0);
    if (sRunState == RUN_NONE)
        return;
    if (sRunState != RUN_LOADING || sScene->stage != STAGE_BATTLE)
        Viewer_WatchScreen();

    switch (sRunState)
    {
    case RUN_LOADING:
        if (sScene->init == I_League)
            VarSet(VAR_TEMP_1, 1); // cleared as the room loads; keeps its story scene from starting
        if (!Viewer_StageIsReady())
            break;
        if (sScene->stage == STAGE_FIELD)
        {
            struct ObjectEvent *player = Viewer_Player();

            // Normally set by the first step. Without it, the player can't use what's in front.
            player->currentElevation = MapGridGetElevationAt(player->currentCoords.x, player->currentCoords.y);
            player->previousElevation = player->currentElevation;
            ObjectEventTurn(player, sScene->face);
        }
        if (sScene->ready != NULL)
            sScene->ready(sScene->arg);
        Viewer_StartKeys(sScene->prep);
        sWaited = 0;
        sRunState = RUN_READYING;
        break;
    case RUN_READYING:
        if (sScene->stage == STAGE_BATTLE && !(Done_Commands() && Done_Special()))
            break;
        sRunState = RUN_PREPARING;
        break;
    case RUN_PREPARING:
        // Mashing has to stop in time, or it goes on into the menu it was waiting for.
        if (Viewer_IsMashing() && sScene->prepDone())
            sKeys = sNoKeys;
        if (!Viewer_RunKeys())
            break;
        if (sScene->prepDone != NULL && !sScene->prepDone())
            break;
        // Also lets the last sound finish.
        if ((sStillFrames < STILL_FRAMES || IsSEPlaying() || !IsCryFinished()) && ++sWaited < STILL_LIMIT)
            break;
        Viewer_StartKeys(sNoKeys);
        sRunState = RUN_WAITING;
        Viewer_SendReady();
        break;
    case RUN_WAITING:
        if (gAnimViewerRequest.id != 0)
            Viewer_StartScene();
        break;
    case RUN_PLAYING:
        if (sScene->loop)
        {
            Viewer_RunKeys();
            if (gMain.vblankCounter2 - sViewerStartFrame == 1)
            {
                // Tells the page it's running, and keeps going.
                Viewer_FinishScene();
                sRunState = RUN_PLAYING;
            }
            break;
        }
        // Mashing stops once it's done, so the buttons don't reach what comes next.
        if (Viewer_IsMashing() && sScene->done != NULL && sScene->done())
        {
            if (sStillFrames >= sScene->quiet)
                Viewer_FinishScene();
            break;
        }
        if (!Viewer_RunKeys() && !Viewer_IsMashing())
            break;
        if (Viewer_IsMashing() || (sScene->done != NULL && !sScene->done()))
            break;
        if (sStillFrames >= sScene->quiet)
            Viewer_FinishScene();
        break;
    }
}
