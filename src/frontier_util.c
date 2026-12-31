#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_dome.h"
#include "battle_factory.h"
#include "battle_frontier.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "battle_tower.h"
#include "data.h"
#include "dynamic_placeholder_text_util.h"
#include "event_data.h"
#include "event_scripts.h"
#include "frontier_util.h"
#include "load_save.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "quest_log.h"
#include "random.h"
#include "ranking_hall.h"
#include "save.h"
#include "script_pokemon_util.h"
#include "strings.h"
#include "constants/battle_pike.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/maps.h"
#include "constants/moves.h"
#include "constants/trainers.h"

// The rules, records and rewards that the Battle Frontier's facilities share.
// Scripts use them through the frontier_* macros in asm/macros/battle_frontier.inc.

STATIC_ASSERT(sizeof(struct BattleFrontier) == 0x7E8, BattleFrontierSizeChanged);

struct FrontierBrain
{
    u8 name[PLAYER_NAME_LENGTH + 1];
    u8 trainerClass;
    u8 trainerPic;
    u8 objEventGfx;
    // Win streaks for the battle with the Silver Symbol and the Gold Symbol, how
    // often they come back after that, and 1 if they count the battle itself
    u8 streaks[4];
    const u8 *wonTexts[2]; // By symbol, when the Brain wins
    const u8 *lostTexts[2];
};

#define FRONTIER_BRAIN_OTID 61226

static void GetChallengeStatus(void);
static void GetFrontierData(void);
static void SetFrontierData(void);
static void SetSelectedPartyOrder(void);
static void FrontierSoftReset(void);
static void StartFrontierChallenge(void);
static void SaveFrontierChallenge(void);
static void ShowFrontierResultsWindow(void);
static void Script_GetFrontierBrainStatus(void);
static void IsOpponentFrontierBrain(void);
static void GiveBattlePoints(void);
static void GetFacilitySymbolCount(void);
static void GiveFacilitySymbol(void);
static void BufferCaughtBannedSpecies(void);
static void CheckPartyIneligibility(void);
static void SetFrontierBattleWon(void);
static void RestoreHeldItems(void);
static void ResetSketchedMoves(void);
static void GetOpponentIntroSpeech(void);
static void BufferOpponentName(void);
static void GiveFrontierRibbons(void);
static void SetFrontierSaveSpot(void);
static void SetPartnerObject(void);
static void SetPlayerObject(void);
static void ResetWinStreak(void);

static EWRAM_DATA u8 sResultsWindowId = 0;

#include "data/battle_frontier/battle_point_awards.h"
#include "data/battle_frontier/frontier_brain_mons.h"

const u16 gFrontierBannedSpecies[] =
{
    SPECIES_MEW,
    SPECIES_MEWTWO,
    SPECIES_HO_OH,
    SPECIES_LUGIA,
    SPECIES_CELEBI,
    SPECIES_KYOGRE,
    SPECIES_GROUDON,
    SPECIES_RAYQUAZA,
    SPECIES_JIRACHI,
    SPECIES_DEOXYS,
    0xFFFF
};

static const struct FrontierBrain sFrontierBrains[NUM_FRONTIER_FACILITIES] =
{
    [FRONTIER_FACILITY_TOWER] =
    {
        .name = _("ANABEL"),
        .trainerClass = TRAINER_CLASS_SALON_MAIDEN,
        .trainerPic = TRAINER_PIC_SALON_MAIDEN_ANABEL,
        .objEventGfx = OBJ_EVENT_GFX_ANABEL,
        .streaks = {35, 70, 35, 1},
        .wonTexts = {BattleFrontier_Text_AnabelWonSilver, BattleFrontier_Text_AnabelWonGold},
        .lostTexts = {BattleFrontier_Text_AnabelDefeatSilver, BattleFrontier_Text_AnabelDefeatGold},
    },
    [FRONTIER_FACILITY_DOME] =
    {
        .name = _("TUCKER"),
        .trainerClass = TRAINER_CLASS_DOME_ACE,
        .trainerPic = TRAINER_PIC_DOME_ACE_TUCKER,
        .objEventGfx = OBJ_EVENT_GFX_TUCKER,
        .streaks = {4, 9, 5, 0},
        .wonTexts = {BattleFrontier_Text_TuckerWonSilver, BattleFrontier_Text_TuckerWonGold},
        .lostTexts = {BattleFrontier_Text_TuckerDefeatSilver, BattleFrontier_Text_TuckerDefeatGold},
    },
    [FRONTIER_FACILITY_PALACE] =
    {
        .name = _("SPENSER"),
        .trainerClass = TRAINER_CLASS_PALACE_MAVEN,
        .trainerPic = TRAINER_PIC_PALACE_MAVEN_SPENSER,
        .objEventGfx = OBJ_EVENT_GFX_SPENSER,
        .streaks = {21, 42, 21, 1},
        .wonTexts = {BattleFrontier_Text_SpenserWonSilver, BattleFrontier_Text_SpenserWonGold},
        .lostTexts = {BattleFrontier_Text_SpenserDefeatSilver, BattleFrontier_Text_SpenserDefeatGold},
    },
    [FRONTIER_FACILITY_ARENA] =
    {
        .name = _("GRETA"),
        .trainerClass = TRAINER_CLASS_ARENA_TYCOON,
        .trainerPic = TRAINER_PIC_ARENA_TYCOON_GRETA,
        .objEventGfx = OBJ_EVENT_GFX_GRETA,
        .streaks = {28, 56, 28, 1},
        .wonTexts = {BattleFrontier_Text_GretaWonSilver, BattleFrontier_Text_GretaWonGold},
        .lostTexts = {BattleFrontier_Text_GretaDefeatSilver, BattleFrontier_Text_GretaDefeatGold},
    },
    [FRONTIER_FACILITY_FACTORY] =
    {
        .name = _("NOLAND"),
        .trainerClass = TRAINER_CLASS_FACTORY_HEAD,
        .trainerPic = TRAINER_PIC_FACTORY_HEAD_NOLAND,
        .objEventGfx = OBJ_EVENT_GFX_NOLAND,
        .streaks = {21, 42, 21, 1},
        .wonTexts = {BattleFrontier_Text_NolandWonSilver, BattleFrontier_Text_NolandWonGold},
        .lostTexts = {BattleFrontier_Text_NolandDefeatSilver, BattleFrontier_Text_NolandDefeatGold},
    },
    [FRONTIER_FACILITY_PIKE] =
    {
        .name = _("LUCY"),
        .trainerClass = TRAINER_CLASS_PIKE_QUEEN,
        .trainerPic = TRAINER_PIC_PIKE_QUEEN_LUCY,
        .objEventGfx = OBJ_EVENT_GFX_LUCY,
        .streaks = {28, 140, 56, 1},
        .wonTexts = {BattleFrontier_Text_LucyWonSilver, BattleFrontier_Text_LucyWonGold},
        .lostTexts = {BattleFrontier_Text_LucyDefeatSilver, BattleFrontier_Text_LucyDefeatGold},
    },
    [FRONTIER_FACILITY_PYRAMID] =
    {
        .name = _("BRANDON"),
        .trainerClass = TRAINER_CLASS_PYRAMID_KING,
        .trainerPic = TRAINER_PIC_PYRAMID_KING_BRANDON,
        .objEventGfx = OBJ_EVENT_GFX_BRANDON,
        .streaks = {21, 70, 35, 0},
        .wonTexts = {BattleFrontier_Text_BrandonWonSilver, BattleFrontier_Text_BrandonWonGold},
        .lostTexts = {BattleFrontier_Text_BrandonDefeatSilver, BattleFrontier_Text_BrandonDefeatGold},
    },
};

// How much the win streak grows in a full challenge
static const u8 sStreakPerChallenge[NUM_FRONTIER_FACILITIES] =
{
    [FRONTIER_FACILITY_TOWER]   = FRONTIER_STAGES_PER_CHALLENGE,
    [FRONTIER_FACILITY_DOME]    = 1,
    [FRONTIER_FACILITY_PALACE]  = FRONTIER_STAGES_PER_CHALLENGE,
    [FRONTIER_FACILITY_ARENA]   = FRONTIER_STAGES_PER_CHALLENGE,
    [FRONTIER_FACILITY_FACTORY] = FRONTIER_STAGES_PER_CHALLENGE,
    [FRONTIER_FACILITY_PIKE]    = NUM_PIKE_ROOMS,
    [FRONTIER_FACILITY_PYRAMID] = FRONTIER_STAGES_PER_CHALLENGE,
};

static void (*const sFrontierUtilFuncs[])(void) =
{
    [FRONTIER_UTIL_FUNC_GET_STATUS]         = GetChallengeStatus,
    [FRONTIER_UTIL_FUNC_GET_DATA]           = GetFrontierData,
    [FRONTIER_UTIL_FUNC_SET_DATA]           = SetFrontierData,
    [FRONTIER_UTIL_FUNC_SET_PARTY_ORDER]    = SetSelectedPartyOrder,
    [FRONTIER_UTIL_FUNC_SOFT_RESET]         = FrontierSoftReset,
    [FRONTIER_UTIL_FUNC_START_CHALLENGE]    = StartFrontierChallenge,
    [FRONTIER_UTIL_FUNC_SAVE]               = SaveFrontierChallenge,
    [FRONTIER_UTIL_FUNC_RESULTS_WINDOW]     = ShowFrontierResultsWindow,
    [FRONTIER_UTIL_FUNC_GET_BRAIN_STATUS]   = Script_GetFrontierBrainStatus,
    [FRONTIER_UTIL_FUNC_IS_BRAIN]           = IsOpponentFrontierBrain,
    [FRONTIER_UTIL_FUNC_GIVE_BATTLE_POINTS] = GiveBattlePoints,
    [FRONTIER_UTIL_FUNC_GET_SYMBOLS]        = GetFacilitySymbolCount,
    [FRONTIER_UTIL_FUNC_GIVE_SYMBOL]        = GiveFacilitySymbol,
    [FRONTIER_UTIL_FUNC_CHECK_INELIGIBLE]   = CheckPartyIneligibility,
    [FRONTIER_UTIL_FUNC_BATTLE_WON]         = SetFrontierBattleWon,
    [FRONTIER_UTIL_FUNC_RESTORE_HELD_ITEMS] = RestoreHeldItems,
    [FRONTIER_UTIL_FUNC_RESET_SKETCH_MOVES] = ResetSketchedMoves,
    [FRONTIER_UTIL_FUNC_SET_BRAIN_OBJECT]   = SetFrontierBrainObject,
    [FRONTIER_UTIL_FUNC_SET_OPPONENT]       = SetNextFrontierOpponent,
    [FRONTIER_UTIL_FUNC_OPPONENT_INTRO]     = GetOpponentIntroSpeech,
    [FRONTIER_UTIL_FUNC_GIVE_RIBBONS]       = GiveFrontierRibbons,
    [FRONTIER_UTIL_FUNC_BUFFER_BANNED]      = BufferCaughtBannedSpecies,
    [FRONTIER_UTIL_FUNC_LOAD_PARTNERS]      = LoadTowerPartnerCandidates,
    [FRONTIER_UTIL_FUNC_PARTNER_MSG]        = ShowTowerPartnerMessage,
    [FRONTIER_UTIL_FUNC_SET_PARTNER_OBJECT] = SetPartnerObject,
    [FRONTIER_UTIL_FUNC_SET_PLAYER_OBJECT]  = SetPlayerObject,
    [FRONTIER_UTIL_FUNC_GENERATE_RENTALS]   = GenerateFactoryRentals,
    [FRONTIER_UTIL_FUNC_RENT_MONS]          = RentFactoryMons,
    [FRONTIER_UTIL_FUNC_SWAP_MONS]          = SwapFactoryMons,
    [FRONTIER_UTIL_FUNC_PREPARE_SWAP]       = PrepareFactorySwap,
    [FRONTIER_UTIL_FUNC_RESUME_FACTORY]     = ResumeFactoryChallenge,
    [FRONTIER_UTIL_FUNC_TYPE_HINT]          = BufferFactoryTypeHint,
    [FRONTIER_UTIL_FUNC_STYLE_HINT]         = BufferFactoryStyleHint,
    [FRONTIER_UTIL_FUNC_OPPONENT_NAME]      = BufferOpponentName,
    [FRONTIER_UTIL_FUNC_INIT_DOME_RESULTS]  = InitDomeResults,
    [FRONTIER_UTIL_FUNC_INIT_DOME]          = InitDomeTournament,
    [FRONTIER_UTIL_FUNC_RESOLVE_DOME]       = ResolveDomeRound,
    [FRONTIER_UTIL_FUNC_DISQUALIFY_DOME]    = DisqualifyFromDomeTournament,
    [FRONTIER_UTIL_FUNC_SELECT_DOME_MONS]   = SaveDomeSelectedMons,
    [FRONTIER_UTIL_FUNC_DOME_REPUTATION]    = GetDomeReputation,
    [FRONTIER_UTIL_FUNC_DOME_SEEDS]         = IsDomePlayerSeededHigher,
    [FRONTIER_UTIL_FUNC_DOME_ROUND_NAME]    = BufferDomeRoundName,
    [FRONTIER_UTIL_FUNC_DOME_CHAMPION_NAME] = BufferDomeChampionName,
    [FRONTIER_UTIL_FUNC_DOME_OPPONENT_INFO] = ShowDomeOpponentInfo,
    [FRONTIER_UTIL_FUNC_DOME_TREE]          = ShowDomeTournamentTree,
    [FRONTIER_UTIL_FUNC_DOME_PREVIOUS_TREE] = ShowDomePreviousTree,
    [FRONTIER_UTIL_FUNC_DOME_ROUND_RESULTS] = ShowDomeRoundResults,
    [FRONTIER_UTIL_FUNC_PIKE_START]         = StartPikeChallenge,
    [FRONTIER_UTIL_FUNC_PIKE_SET_HINT]      = SetPikeHint,
    [FRONTIER_UTIL_FUNC_PIKE_GET_HINT]      = GetPikeHint,
    [FRONTIER_UTIL_FUNC_PIKE_HINTED_DOOR]   = GetPikeHintedDoor,
    [FRONTIER_UTIL_FUNC_PIKE_ENTER_ROOM]    = EnterPikeRoom,
    [FRONTIER_UTIL_FUNC_PIKE_ROOM_TYPE]     = GetPikeRoomType,
    [FRONTIER_UTIL_FUNC_PIKE_SET_OBJECTS]   = SetPikeRoomObjects,
    [FRONTIER_UTIL_FUNC_PIKE_LEAVE_ROOM]    = LeavePikeRoom,
    [FRONTIER_UTIL_FUNC_PIKE_STATUS]        = GetPikeStatus,
    [FRONTIER_UTIL_FUNC_PIKE_STATUS_MON]    = GetPikeStatusMon,
    [FRONTIER_UTIL_FUNC_PIKE_FLASH]         = FlashPikeScreen,
    [FRONTIER_UTIL_FUNC_PIKE_HEAL]          = HealOneOrTwoPikeMons,
    [FRONTIER_UTIL_FUNC_PIKE_QUEEN_HEAL]    = HealBeforePikeQueen,
    [FRONTIER_UTIL_FUNC_PIKE_NPC_SPEECH]    = BufferPikeNpcSpeech,
    [FRONTIER_UTIL_FUNC_PIKE_RESTORE_ITEMS] = RestorePikeHeldItems,
    [FRONTIER_UTIL_FUNC_SAVE_SPOT]          = SetFrontierSaveSpot,
    [FRONTIER_UTIL_FUNC_PIKE_IS_INSIDE]     = IsInBattlePike,
    [FRONTIER_UTIL_FUNC_PYRAMID_START]      = StartPyramidChallenge,
    [FRONTIER_UTIL_FUNC_PYRAMID_FLOOR]      = StartPyramidFloor,
    [FRONTIER_UTIL_FUNC_PYRAMID_GET_ITEM]   = GetPyramidItem,
    [FRONTIER_UTIL_FUNC_PYRAMID_REMOVE_ITEM] = RemovePyramidItem,
    [FRONTIER_UTIL_FUNC_PYRAMID_OPPONENT]   = SetPyramidOpponent,
    [FRONTIER_UTIL_FUNC_PYRAMID_BATTLED]    = SetPyramidTrainerBattled,
    [FRONTIER_UTIL_FUNC_PYRAMID_HINT]       = BufferPyramidHint,
    [FRONTIER_UTIL_FUNC_PYRAMID_LIGHT]      = GrowPyramidLight,
    [FRONTIER_UTIL_FUNC_PYRAMID_IS_INSIDE]  = IsInBattlePyramid,
    [FRONTIER_UTIL_FUNC_PYRAMID_ROUND]      = GetPyramidRound,
    [FRONTIER_UTIL_FUNC_BATTLE_BAG_EXCHANGE] = ExchangeBattleBag,
    [FRONTIER_UTIL_FUNC_BATTLE_BAG_STORE]   = StoreHeldItemsInBattleBag,
    [FRONTIER_UTIL_FUNC_BATTLE_BAG_OPEN]    = OpenBattleBag,
    [FRONTIER_UTIL_FUNC_PYRAMID_HAS_ITEMS]  = DoPyramidMonsHaveHeldItems,
    [FRONTIER_UTIL_FUNC_PYRAMID_CLEAR_ITEMS] = ClearPyramidHeldItems,
};

const u8 *const gFrontierFacilityNames[NUM_FRONTIER_FACILITIES] =
{
    [FRONTIER_FACILITY_TOWER]   = gText_BattleTower2,
    [FRONTIER_FACILITY_DOME]    = gText_BattleDome,
    [FRONTIER_FACILITY_PALACE]  = gText_BattlePalace,
    [FRONTIER_FACILITY_ARENA]   = gText_BattleArena,
    [FRONTIER_FACILITY_FACTORY] = gText_BattleFactory,
    [FRONTIER_FACILITY_PIKE]    = gText_BattlePike,
    [FRONTIER_FACILITY_PYRAMID] = gText_BattlePyramid,
};

// NULL for the battle modes that a facility doesn't have
const u8 *const gFrontierEventNames[NUM_FRONTIER_FACILITIES][FRONTIER_MODE_COUNT] =
{
    [FRONTIER_FACILITY_TOWER]   = {gText_SingleBattleRooms, gText_DoubleBattleRooms, gText_MultiBattleRooms},
    [FRONTIER_FACILITY_DOME]    = {gText_SingleBattleTourney, gText_DoubleBattleTourney},
    [FRONTIER_FACILITY_PALACE]  = {gText_SingleBattleHalls, gText_DoubleBattleHalls},
    [FRONTIER_FACILITY_ARENA]   = {gText_SetKOTourney},
    [FRONTIER_FACILITY_FACTORY] = {gText_BattleSwapSingleTourney, gText_BattleSwapDoubleTourney},
    [FRONTIER_FACILITY_PIKE]    = {gText_BattleChoice},
    [FRONTIER_FACILITY_PYRAMID] = {gText_BattleQuest},
};

static const u8 *const sResultsTitles[NUM_FRONTIER_FACILITIES][FRONTIER_MODE_COUNT] =
{
    [FRONTIER_FACILITY_TOWER] =
    {
        [FRONTIER_MODE_SINGLES] = gText_SingleBattleRoomResults,
        [FRONTIER_MODE_DOUBLES] = gText_DoubleBattleRoomResults,
        [FRONTIER_MODE_MULTIS]  = gText_MultiBattleRoomResults,
    },
    [FRONTIER_FACILITY_DOME] =
    {
        [FRONTIER_MODE_SINGLES] = gText_SingleBattleTourneyResults,
        [FRONTIER_MODE_DOUBLES] = gText_DoubleBattleTourneyResults,
    },
    [FRONTIER_FACILITY_PALACE] =
    {
        [FRONTIER_MODE_SINGLES] = gText_SingleBattleHallResults,
        [FRONTIER_MODE_DOUBLES] = gText_DoubleBattleHallResults,
    },
    [FRONTIER_FACILITY_ARENA] =
    {
        [FRONTIER_MODE_SINGLES] = gText_SetKOTourneyResults,
    },
    [FRONTIER_FACILITY_FACTORY] =
    {
        [FRONTIER_MODE_SINGLES] = gText_BattleSwapSingleResults,
        [FRONTIER_MODE_DOUBLES] = gText_BattleSwapDoubleResults,
    },
    [FRONTIER_FACILITY_PIKE] =
    {
        [FRONTIER_MODE_SINGLES] = gText_BattleChoiceResults,
    },
    [FRONTIER_FACILITY_PYRAMID] =
    {
        [FRONTIER_MODE_SINGLES] = gText_BattleQuestResults,
    },
};

static const struct WindowTemplate sResultsWindowTemplate =
{
    .bg = 0,
    .tilemapLeft = 2,
    .tilemapTop = 5,
    .width = 26,
    .height = 7,
    .paletteNum = 15,
    .baseBlock = 1
};

void CallFrontierUtilFunc(void)
{
    sFrontierUtilFuncs[gSpecialVar_0x8004]();
}

// From when the player is shown in until the result is recorded
bool8 IsFrontierChallengeInProgress(void)
{
    return gSaveBlock2Ptr->frontier.challengeStatus != FRONTIER_STATUS_NONE;
}

static u8 GetFacility(void)
{
    u16 facility = VarGet(VAR_FRONTIER_FACILITY);

    return facility < NUM_FRONTIER_FACILITIES ? facility : FRONTIER_FACILITY_TOWER;
}

static u8 GetBattleMode(void)
{
    u16 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);

    return battleMode < FRONTIER_MODE_COUNT ? battleMode : FRONTIER_MODE_SINGLES;
}

u8 GetFrontierPartySize(void)
{
    if (IsTowerMultiBattle())
        return FRONTIER_MULTI_PARTY_SIZE;
    if (GetFacility() == FRONTIER_FACILITY_TOWER && GetBattleMode() == FRONTIER_MODE_DOUBLES)
        return FRONTIER_DOUBLES_PARTY_SIZE;
    return FRONTIER_PARTY_SIZE;
}

// The player has a partner and there are two opponents
bool8 IsTowerMultiBattle(void)
{
    return GetFacility() == FRONTIER_FACILITY_TOWER && GetBattleMode() == FRONTIER_MODE_MULTIS;
}

u16 GetFrontierWinStreak(void)
{
    return gSaveBlock2Ptr->frontier.winStreaks[GetFacility()][GetBattleMode()];
}

bool8 IsFrontierWinStreakActive(u8 facility, u8 battleMode)
{
    return (gSaveBlock2Ptr->frontier.winStreakActiveFlags[facility] >> battleMode) & 1;
}

// Challenges completed in the current streak
u16 GetFrontierChallengeNum(void)
{
    return GetFrontierWinStreak() / sStreakPerChallenge[GetFacility()];
}

// 0 is none, 1 the Silver Symbol and 2 both
u8 GetFrontierFacilitySymbolCount(u8 facility)
{
    return FlagGet(FLAG_SYS_TOWER_SILVER + facility * 2) + FlagGet(FLAG_SYS_TOWER_GOLD + facility * 2);
}

static void GetChallengeStatus(void)
{
    if (gSaveBlock2Ptr->frontier.challengeStatus == FRONTIER_STATUS_NONE)
        VarSet(VAR_TEMP_CHALLENGE_STATUS, FRONTIER_STATUS_HANDLED);
    else
        VarSet(VAR_TEMP_CHALLENGE_STATUS, gSaveBlock2Ptr->frontier.challengeStatus);
}

// The Brain's introduction is only told once per symbol
static u16 GetBattledBrainFlag(void)
{
    u8 facility = GetFacility();

    return 1 << (facility * 2 + (GetFrontierFacilitySymbolCount(facility) != 0));
}

static void GetFrontierData(void)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    switch (gSpecialVar_0x8005)
    {
    case FRONTIER_DATA_CHALLENGE_STATUS:
        gSpecialVar_Result = frontier->challengeStatus;
        break;
    case FRONTIER_DATA_BATTLE_NUM:
        gSpecialVar_Result = frontier->curChallengeBattleNum;
        break;
    case FRONTIER_DATA_PAUSED:
        gSpecialVar_Result = frontier->challengePaused;
        break;
    case FRONTIER_DATA_BATTLE_OUTCOME:
        gSpecialVar_Result = gBattleOutcome;
        gBattleOutcome = 0;
        break;
    case FRONTIER_DATA_HEARD_BRAIN_SPEECH:
        gSpecialVar_Result = (frontier->battledBrainFlags & GetBattledBrainFlag()) != 0;
        break;
    case FRONTIER_DATA_WIN_STREAK:
        gSpecialVar_Result = GetFrontierWinStreak();
        break;
    case FRONTIER_DATA_WIN_STREAK_ACTIVE:
        gSpecialVar_Result = IsFrontierWinStreakActive(GetFacility(), GetBattleMode());
        break;
    case FRONTIER_DATA_HAS_PARTNER:
        gSpecialVar_Result = HasTowerPartner();
        break;
    case FRONTIER_DATA_DOME_RESULTS_MODE:
        gSpecialVar_Result = frontier->domeBattleMode - 1;
        break;
    }
}

static void SetFrontierData(void)
{
    s32 i;
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    switch (gSpecialVar_0x8005)
    {
    case FRONTIER_DATA_CHALLENGE_STATUS:
        frontier->challengeStatus = gSpecialVar_0x8006;
        break;
    case FRONTIER_DATA_BATTLE_NUM:
        frontier->curChallengeBattleNum = gSpecialVar_0x8006;
        break;
    case FRONTIER_DATA_PAUSED:
        frontier->challengePaused = gSpecialVar_0x8006;
        break;
    case FRONTIER_DATA_SELECTED_MON_ORDER:
        for (i = 0; i < MAX_FRONTIER_PARTY_SIZE; i++)
            frontier->selectedPartyMons[i] = gSelectedOrderFromParty[i];
        break;
    case FRONTIER_DATA_HEARD_BRAIN_SPEECH:
        frontier->battledBrainFlags |= GetBattledBrainFlag();
        break;
    case FRONTIER_DATA_WIN_STREAK: // Only to 0, after turning the game off in the middle of a challenge
        ResetWinStreak();
        UpdateFrontierNews(GetFacility(), GetBattleMode(), FALSE);
        break;
    case FRONTIER_DATA_WIN_STREAK_ACTIVE:
        if (gSpecialVar_0x8006)
            frontier->winStreakActiveFlags[GetFacility()] |= 1 << GetBattleMode();
        else
            frontier->winStreakActiveFlags[GetFacility()] &= ~(1 << GetBattleMode());
        break;
    }
}

// Leaves only the Pokémon entered in the party. The whole one stays in the save data
static void SetSelectedPartyOrder(void)
{
    s32 i;

    for (i = 0; i < MAX_FRONTIER_PARTY_SIZE; i++)
        gSelectedOrderFromParty[i] = gSaveBlock2Ptr->frontier.selectedPartyMons[i];
    ReducePlayerPartyToSelectedMons(GetFrontierPartySize());
    for (i = 0; i < DOME_BATTLE_PARTY_SIZE; i++)
        gSaveBlock2Ptr->frontier.domeSelectedMons[i] = 0;
}

static void FrontierSoftReset(void)
{
    DoSoftReset();
}

// The Ranking Hall remembers the streak that ended
static void ResetWinStreak(void)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u16 *winStreak = &frontier->winStreaks[GetFacility()][GetBattleMode()];

    AddStreakToRanking(frontier->pastWinStreaks[GetFacility()][GetBattleMode()], *winStreak);
    *winStreak = 0;
    if (GetFacility() == FRONTIER_FACILITY_FACTORY)
        ResetFactoryRentsCount();
}

static void StartFrontierChallenge(void)
{
    s32 i;
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    frontier->challengeStatus = FRONTIER_STATUS_SAVING;
    frontier->challengePaused = FALSE;
    frontier->curChallengeBattleNum = 0;
    for (i = 0; i < ARRAY_COUNT(frontier->trainerIds); i++)
        frontier->trainerIds[i] = 0xFFFF;
    if (!IsFrontierWinStreakActive(GetFacility(), GetBattleMode()))
        ResetWinStreak();
    frontier->winStreakActiveFlags[GetFacility()] |= 1 << GetBattleMode();

    // Where saves made inside the facility continue
    SetDynamicWarp(0, gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum, WARP_ID_NONE);
    gTrainerBattleOpponent_A = 0;
}

// Where the player can walk around, they rest in the middle of the challenge, but go back to the
// lobby after turning the game off without resting. Expects a FRONTIER_SAVE_SPOT_* in gSpecialVar_0x8005
static void SetFrontierSaveSpot(void)
{
    if (gSpecialVar_0x8005 == FRONTIER_SAVE_SPOT_HERE)
        SetDynamicWarp(0, gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum, WARP_ID_NONE);
    else if (GetFacility() == FRONTIER_FACILITY_PIKE)
        SetDynamicWarpWithCoords(0, MAP_GROUP(MAP_BATTLE_FRONTIER_BATTLE_PIKE_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PIKE_LOBBY), WARP_ID_NONE, 5, 6);
    else
        SetDynamicWarpWithCoords(0, MAP_GROUP(MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_LOBBY), WARP_ID_NONE, 7, 13);
    gBattleOutcome = 0;
}

// Saves with the player at the spot in the lobby where the challenge started,
// and with their whole party. Expects a FRONTIER_STATUS_* in gSpecialVar_0x8005.
static void SaveFrontierChallenge(void)
{
    s32 i;
    u8 partyCount = gPlayerPartyCount;
    struct Pokemon *party = AllocZeroed(sizeof(gPlayerParty));

    if (gSpecialVar_0x8005 == FRONTIER_STATUS_NONE)
        UpdateFrontierNews(GetFacility(), GetBattleMode(), gSaveBlock2Ptr->frontier.challengeStatus == FRONTIER_STATUS_WON);
    gSaveBlock2Ptr->frontier.challengeStatus = gSpecialVar_0x8005;
    gSaveBlock2Ptr->frontier.challengePaused = (gSpecialVar_0x8005 == FRONTIER_STATUS_PAUSED);
    VarSet(VAR_TEMP_CHALLENGE_STATUS, 0);

    for (i = 0; i < PARTY_SIZE; i++)
        party[i] = gPlayerParty[i];

    LoadPlayerParty();
    SetContinueGameWarpStatusToDynamicWarp();
    SaveQuestLogData();
    TrySavingData(SAVE_NORMAL);
    ClearContinueGameWarpStatus2();

    gPlayerPartyCount = partyCount;
    for (i = 0; i < PARTY_SIZE; i++)
        gPlayerParty[i] = party[i];
    Free(party);
}

static void PrintResult(const u8 *label, const u8 *text, u16 number, u8 y)
{
    AddTextPrinterParameterized(sResultsWindowId, FONT_NORMAL, label, 24, y, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, number, STR_CONV_MODE_RIGHT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, text);
    AddTextPrinterParameterized(sResultsWindowId, FONT_NORMAL, gStringVar4, 96, y, TEXT_SKIP_DRAW, NULL);
}

// Expects the facility in gSpecialVar_0x8005 and the battle mode in gSpecialVar_0x8006
static void ShowFrontierResultsWindow(void)
{
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u8 facility = gSpecialVar_0x8005;
    u8 battleMode = gSpecialVar_0x8006;
    u8 y = 22;
    const u8 *title = sResultsTitles[facility][battleMode];
    const u8 *streakText = facility == FRONTIER_FACILITY_PIKE ? gText_FrontierRoomsCleared
                         : facility == FRONTIER_FACILITY_PYRAMID ? gText_FrontierFloorsCleared : gText_FrontierWinStreak;
    struct WindowTemplate windowTemplate = sResultsWindowTemplate;

    if (facility == FRONTIER_FACILITY_FACTORY || facility == FRONTIER_FACILITY_DOME || facility == FRONTIER_FACILITY_PIKE)
        windowTemplate.height += 2;
    sResultsWindowId = AddWindow(&windowTemplate);
    DrawStdWindowFrame(sResultsWindowId, FALSE);
    FillWindowPixelBuffer(sResultsWindowId, PIXEL_FILL(1));
    AddTextPrinterParameterized(sResultsWindowId, FONT_NORMAL, title,
                                (sResultsWindowTemplate.width * 8 - GetStringWidth(FONT_NORMAL, title, -1)) / 2,
                                2, TEXT_SKIP_DRAW, NULL);
    if (IsFrontierWinStreakActive(facility, battleMode))
        PrintResult(gText_FrontierCurrent, streakText, frontier->winStreaks[facility][battleMode], y);
    else
        PrintResult(gText_FrontierPrevious, streakText, frontier->winStreaks[facility][battleMode], y);
    if (facility == FRONTIER_FACILITY_FACTORY)
    {
        y += 16;
        PrintResult(gString_Dummy, gText_FrontierRentals, frontier->factoryRentsCount[battleMode], y);
    }
    y += 16;
    PrintResult(gText_FrontierRecord, streakText, frontier->recordWinStreaks[facility][battleMode], y);
    if (facility == FRONTIER_FACILITY_DOME)
        PrintResult(gText_FrontierTotal, gText_FrontierChampionships, frontier->domeChampionships[battleMode], y + 16);
    else if (facility == FRONTIER_FACILITY_PIKE)
        PrintResult(gText_FrontierTotal, gText_FrontierTimesCleared, frontier->pikeTimesCleared, y + 16);
    PutWindowTilemap(sResultsWindowId);
    CopyWindowToVram(sResultsWindowId, COPYWIN_FULL);
}

void CloseFrontierResultsWindow(void)
{
    ClearStdWindowAndFrame(sResultsWindowId, TRUE);
    RemoveWindow(sResultsWindowId);
}

u8 GetFrontierBrainStatus(void)
{
    return GetFrontierBrainStatusAfterWins(0);
}

u8 GetFrontierBrainStatusAfterWins(u8 wins)
{
    u8 facility = GetFacility();
    const u8 *streaks = sFrontierBrains[facility].streaks;
    s32 winStreak = GetFrontierWinStreak() + wins + streaks[3];
    u8 symbolCount = GetFrontierFacilitySymbolCount(facility);

    if (GetBattleMode() != FRONTIER_MODE_SINGLES)
        return FRONTIER_BRAIN_NOT_READY;

    if (symbolCount < 2)
    {
        if (winStreak == streaks[symbolCount])
            return FRONTIER_BRAIN_SILVER + symbolCount;
    }
    else if (winStreak == streaks[0])
    {
        return FRONTIER_BRAIN_STREAK;
    }
    else if (winStreak >= streaks[1] && (winStreak - streaks[1]) % streaks[2] == 0)
    {
        return FRONTIER_BRAIN_STREAK_LONG;
    }
    return FRONTIER_BRAIN_NOT_READY;
}

static void Script_GetFrontierBrainStatus(void)
{
    gSpecialVar_Result = GetFrontierBrainStatus();
}

// 0 if the Brain is using the Silver Symbol's team, 1 for the Gold Symbol's
u8 GetFrontierBrainSymbol(void)
{
    switch (GetFrontierBrainStatus())
    {
    case FRONTIER_BRAIN_GOLD:
    case FRONTIER_BRAIN_STREAK_LONG:
        return 1;
    default:
        return 0;
    }
}

// Rises with each challenge completed in a row. The Brains are above everyone else.
u8 GetFrontierAiLevel(void)
{
    u16 challengeNum;

    if (gTrainerBattleOpponent_A == TRAINER_FRONTIER_BRAIN)
        return 9 + GetFrontierBrainSymbol();

    challengeNum = GetFrontierChallengeNum();
    return challengeNum < 4 ? 4 + challengeNum : 8;
}

static void IsOpponentFrontierBrain(void)
{
    gSpecialVar_Result = (gTrainerBattleOpponent_A == TRAINER_FRONTIER_BRAIN);
}

// Buffers the amount to gStringVar1
static void GiveBattlePoints(void)
{
    s32 challengeNum = GetFrontierChallengeNum();
    s32 points;

    if (challengeNum != 0)
        challengeNum--;
    if (challengeNum >= ARRAY_COUNT(sBattlePointAwards))
        challengeNum = ARRAY_COUNT(sBattlePointAwards) - 1;

    points = sBattlePointAwards[challengeNum][GetFacility()][GetBattleMode()];
    if (gTrainerBattleOpponent_A == TRAINER_FRONTIER_BRAIN)
        points += 10;
    ConvertIntToDecimalStringN(gStringVar1, points, STR_CONV_MODE_LEFT_ALIGN, 2);
    gSpecialVar_0x8004 = points;
    GiveFrontierBattlePoints();
}

// Both expect the amount in gSpecialVar_0x8004
void GiveFrontierBattlePoints(void)
{
    s32 points = gSaveBlock2Ptr->frontier.battlePoints + gSpecialVar_0x8004;

    gSaveBlock2Ptr->frontier.battlePoints = min(points, MAX_BATTLE_FRONTIER_POINTS);
}

void TakeFrontierBattlePoints(void)
{
    s32 points = gSaveBlock2Ptr->frontier.battlePoints - gSpecialVar_0x8004;

    gSaveBlock2Ptr->frontier.battlePoints = max(points, 0);
}

u16 GetFrontierBattlePoints(void)
{
    return gSaveBlock2Ptr->frontier.battlePoints;
}

static void GetFacilitySymbolCount(void)
{
    gSpecialVar_Result = GetFrontierFacilitySymbolCount(GetFacility());
}

static void GiveFacilitySymbol(void)
{
    u8 facility = GetFacility();

    if (GetFrontierFacilitySymbolCount(facility) == 0)
        FlagSet(FLAG_SYS_TOWER_SILVER + facility * 2);
    else
        FlagSet(FLAG_SYS_TOWER_GOLD + facility * 2);
}

static bool8 IsFrontierBannedSpecies(u16 species)
{
    s32 i;

    for (i = 0; gFrontierBannedSpecies[i] != 0xFFFF; i++)
    {
        if (gFrontierBannedSpecies[i] == species)
            return TRUE;
    }
    return FALSE;
}

// The most Pokémon that can enter together, starting to pick them from firstSlot
static u8 CountEligibleMons(u8 firstSlot)
{
    s32 i, j;
    u8 count = 0;
    u16 speciesArray[PARTY_SIZE];
    u16 itemArray[PARTY_SIZE];

    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[(firstSlot + i) % PARTY_SIZE];
        u16 species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG, NULL);
        u16 heldItem = GetMonData(mon, MON_DATA_HELD_ITEM, NULL);

        if (species == SPECIES_NONE || species == SPECIES_EGG || IsFrontierBannedSpecies(species))
            continue;
        if (heldItem != ITEM_NONE && GetFacility() == FRONTIER_FACILITY_PYRAMID)
            continue;
        for (j = 0; j < count; j++)
        {
            if (speciesArray[j] == species || (heldItem != ITEM_NONE && itemArray[j] == heldItem))
                break;
        }
        if (j != count)
            continue;
        speciesArray[count] = species;
        itemArray[count] = heldItem;
        count++;
    }
    return count;
}

// Lists in gStringVar1 the banned Pokémon that the player has caught, to go
// between "EGGS" and "ineligible"
// The list can be too long for gStringVar1, so this buffers the whole message to gStringVar4
static void BufferCaughtBannedSpecies(void)
{
    s32 i;
    u8 total = 0;
    u8 count = 0;

    for (i = 0; gFrontierBannedSpecies[i] != 0xFFFF; i++)
    {
        if (GetSetPokedexFlag(SpeciesToNationalPokedexNum(gFrontierBannedSpecies[i]), FLAG_GET_CAUGHT))
            total++;
    }

    StringCopy(gStringVar4, gText_FrontierBanEggs);
    for (i = 0; gFrontierBannedSpecies[i] != 0xFFFF; i++)
    {
        if (!GetSetPokedexFlag(SpeciesToNationalPokedexNum(gFrontierBannedSpecies[i]), FLAG_GET_CAUGHT))
            continue;
        count++;
        StringAppend(gStringVar4, count == total ? gText_FrontierBanAnd : gText_FrontierBanComma);
        if (count == 2)
            StringAppend(gStringVar4, gText_FrontierBanNewLine);
        else if (count % 2 == 0)
            StringAppend(gStringVar4, gText_FrontierBanScroll);
        StringAppend(gStringVar4, gSpeciesNames[gFrontierBannedSpecies[i]]);
    }

    if (total == 1)
        StringAppend(gStringVar4, gText_FrontierBanNewLine);
    else if (total & 1)
        StringAppend(gStringVar4, gText_FrontierBanScroll);
    else
        StringAppend(gStringVar4, gText_FrontierBanSpace);
    StringAppend(gStringVar4, gText_FrontierBanAre);
    StringAppend(gStringVar4, gText_FrontierBanEnd);
}

// Whether the player's party can't fill a team
static void CheckPartyIneligibility(void)
{
    s32 i;

    gSpecialVar_Result = FALSE;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (CountEligibleMons(i) >= GetFrontierPartySize())
            return;
    }
    gSpecialVar_Result = TRUE;
}

// Returns how many battles were won in this challenge
static void SetFrontierBattleWon(void)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u16 *winStreak = &frontier->winStreaks[GetFacility()][GetBattleMode()];
    u16 *record = &frontier->recordWinStreaks[GetFacility()][GetBattleMode()];
    // The Battle Dome counts tournaments, and the Battle Pike rooms
    bool8 countsForStreak = GetFacility() != FRONTIER_FACILITY_DOME || frontier->curChallengeBattleNum == DOME_FINAL;

    if (countsForStreak && *winStreak < MAX_STREAK)
        (*winStreak)++;
    if (countsForStreak && GetFacility() == FRONTIER_FACILITY_DOME && frontier->domeChampionships[GetBattleMode()] < MAX_STREAK)
        frontier->domeChampionships[GetBattleMode()]++;
    if (*record < *winStreak)
        *record = *winStreak;
    if (GetFacility() == FRONTIER_FACILITY_PIKE && frontier->curChallengeBattleNum == NUM_PIKE_ROOMS && frontier->pikeTimesCleared < MAX_STREAK)
        frontier->pikeTimesCleared++;
    frontier->curChallengeBattleNum++;
    gSpecialVar_Result = frontier->curChallengeBattleNum;
}

// Where a Pokémon that's in the party for the battle is in the player's whole party, from 1.
// 0 if there's none
static u8 GetWholePartySlot(u8 battleSlot)
{
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    if (GetFacility() == FRONTIER_FACILITY_DOME && frontier->domeSelectedMons[0] != 0)
    {
        if (battleSlot >= DOME_BATTLE_PARTY_SIZE)
            return 0;
        battleSlot = frontier->domeSelectedMons[battleSlot] - 1;
    }
    return frontier->selectedPartyMons[battleSlot];
}

// The save data still has the items from before the battle
static void RestoreHeldItems(void)
{
    s32 i;

    for (i = 0; i < MAX_FRONTIER_PARTY_SIZE; i++)
    {
        u8 slot = GetWholePartySlot(i);

        if (slot != 0)
        {
            u16 item = GetMonData(&gSaveBlock1Ptr->playerParty[slot - 1], MON_DATA_HELD_ITEM, NULL);
            SetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM, &item);
        }
    }
}

// When the player changes their order during a challenge
void SwapSelectedPartyMons(u8 battleSlot1, u8 battleSlot2)
{
    u16 *partyMons = gSaveBlock2Ptr->frontier.selectedPartyMons;
    u16 temp = partyMons[battleSlot1];

    partyMons[battleSlot1] = partyMons[battleSlot2];
    partyMons[battleSlot2] = temp;
}

// Also copies the team back to the whole party in the save data
static void ResetSketchedMoves(void)
{
    s32 i, j, k;

    for (i = 0; i < MAX_FRONTIER_PARTY_SIZE; i++)
    {
        struct Pokemon *savedMon;
        u8 slot = GetWholePartySlot(i);

        if (slot == 0)
            continue;
        savedMon = &gSaveBlock1Ptr->playerParty[slot - 1];
        for (j = 0; j < MAX_MON_MOVES; j++)
        {
            for (k = 0; k < MAX_MON_MOVES; k++)
            {
                if (GetMonData(savedMon, MON_DATA_MOVE1 + k, NULL) == GetMonData(&gPlayerParty[i], MON_DATA_MOVE1 + j, NULL))
                    break;
            }
            if (k == MAX_MON_MOVES)
                SetMonMoveSlot(&gPlayerParty[i], MOVE_SKETCH, j);
        }
        *savedMon = gPlayerParty[i];
    }
}

// For their texts in the field and in the battle. The opponents are added by
// the scripts, so there's no selected object to get it from.
static void SetOpponentTextColor(u8 opponent)
{
    gSpecialVar_TextColor = GetColorFromTextColorTable(VarGet(VAR_OBJ_GFX_ID_0 + opponent));
}

void SetFrontierBrainObject(void)
{
    gTrainerBattleOpponent_A = TRAINER_FRONTIER_BRAIN;
    VarSet(VAR_OBJ_GFX_ID_0, sFrontierBrains[GetFacility()].objEventGfx);
    SetOpponentTextColor(0);
}

// Expects which of the opponents of a Multi Battle in gSpecialVar_0x8005
static void GetOpponentIntroSpeech(void)
{
    SetOpponentTextColor(gSpecialVar_0x8005);
    CopyFrontierTrainerText(FRONTIER_BEFORE_TEXT, gSpecialVar_0x8005 == 0 ? gTrainerBattleOpponent_A : gTrainerBattleOpponent_B);
}

static void BufferOpponentName(void)
{
    GetFrontierTrainerName(gStringVar1, gTrainerBattleOpponent_A);
}

// Rooms where the camera stays still have a copy of the player, who is hidden
static void SetPlayerObject(void)
{
    VarSet(VAR_OBJ_GFX_ID_F, gSaveBlock2Ptr->playerGender == MALE ? OBJ_EVENT_GFX_RED_NORMAL : OBJ_EVENT_GFX_GREEN_NORMAL);
}

static void SetPartnerObject(void)
{
    VarSet(VAR_OBJ_GFX_ID_E, GetTowerPartnerGfx());
    SetPlayerObject();
}

// For 56 or more wins in a row. Changes the whole party in the save data.
static void GiveFrontierRibbons(void)
{
    s32 i;
    u8 hasRibbon = TRUE;

    gSpecialVar_Result = FALSE;
    if (GetFrontierWinStreak() < 56)
        return;

    for (i = 0; i < GetFrontierPartySize(); i++)
    {
        struct Pokemon *mon = &gSaveBlock1Ptr->playerParty[gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1];

        if (!GetMonData(mon, MON_DATA_VICTORY_RIBBON, NULL))
        {
            SetMonData(mon, MON_DATA_VICTORY_RIBBON, &hasRibbon);
            gSpecialVar_Result = TRUE;
        }
    }
    if (gSpecialVar_Result)
        IncrementGameStat(GAME_STAT_RECEIVED_RIBBONS);
}

const struct FrontierBrainMon *GetFrontierBrainMon(u8 facility, u8 symbol, u8 monId)
{
    return &sFrontierBrainsMons[facility][symbol][monId];
}

void CreateFrontierBrainPokemon(void)
{
    s32 i, j;
    const struct FrontierBrainMon *brainMons = sFrontierBrainsMons[GetFacility()][GetFrontierBrainSymbol()];

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gEnemyParty[i];
        const struct FrontierBrainMon *brainMon = &brainMons[i];
        u8 friendship = MAX_FRIENDSHIP;
        u32 personality;

        do
        {
            personality = Random32();
        } while (GET_SHINY_VALUE(FRONTIER_BRAIN_OTID, personality) < SHINY_ODDS
              || GetNatureFromPersonality(personality) != brainMon->nature);

        CreateMon(mon, brainMon->species, FRONTIER_LEVEL, brainMon->fixedIV, TRUE, personality, OT_ID_PRESET, FRONTIER_BRAIN_OTID);
        SetMonData(mon, MON_DATA_HELD_ITEM, &brainMon->heldItem);
        for (j = 0; j < NUM_STATS; j++)
            SetMonData(mon, MON_DATA_HP_EV + j, &brainMon->evs[j]);
        for (j = 0; j < MAX_MON_MOVES; j++)
        {
            SetMonMoveSlot(mon, brainMon->moves[j], j);
            if (brainMon->moves[j] == MOVE_FRUSTRATION)
                friendship = 0;
        }
        SetMonData(mon, MON_DATA_FRIENDSHIP, &friendship);
        CalculateMonStats(mon);
    }
}

u8 GetFrontierBrainTrainerPicIndex(void)
{
    return sFrontierBrains[GetFacility()].trainerPic;
}

u8 GetFrontierBrainTrainerClass(void)
{
    return sFrontierBrains[GetFacility()].trainerClass;
}

const u8 *GetFrontierBrainName(void)
{
    return sFrontierBrains[GetFacility()].name;
}

const u8 *GetFrontierBrainText(bool8 playerWon)
{
    const struct FrontierBrain *brain = &sFrontierBrains[GetFacility()];

    return playerWon ? brain->lostTexts[GetFrontierBrainSymbol()] : brain->wonTexts[GetFrontierBrainSymbol()];
}
