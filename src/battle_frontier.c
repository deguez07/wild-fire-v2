#include "global.h"
#include "gflib.h"
#include "battle_frontier.h"
#include "event_data.h"
#include "event_scripts.h"
#include "data.h"
#include "field_message_box.h"
#include "frontier_util.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "strings.h"
#include "text_window.h"
#include "pokemon.h"
#include "random.h"
#include "constants/battle_frontier.h"
#include "constants/menu.h"
#include "constants/moves.h"
#include "constants/party_menu.h"
#include "constants/region_map_sections.h"

static EWRAM_DATA u8 sBattlePointsWindowId = 0;

bool8 IsInBattleFrontierArea(void)
{
    return gMapHeader.regionMapSectionId == MAPSEC_KANTO_BATTLE_FRONTIER
        || gMapHeader.regionMapSectionId == MAPSEC_KANTO_ARTISAN_CAVE;
}

// For the breeder in Lounge 1. Expects a party slot in gSpecialVar_0x8004.
// Sets gSpecialVar_0x8005 to the sum of the Pokémon's IVs, gSpecialVar_0x8006
// to the stat with the best one and gSpecialVar_0x8007 to that IV.
void BufferVarsForIVRater(void)
{
    static const u8 sIVs[NUM_STATS] = {
        [STAT_HP] = MON_DATA_HP_IV,
        [STAT_ATK] = MON_DATA_ATK_IV,
        [STAT_DEF] = MON_DATA_DEF_IV,
        [STAT_SPEED] = MON_DATA_SPEED_IV,
        [STAT_SPATK] = MON_DATA_SPATK_IV,
        [STAT_SPDEF] = MON_DATA_SPDEF_IV,
    };
    u8 i;

    gSpecialVar_0x8005 = 0;
    for (i = 0; i < NUM_STATS; i++)
    {
        u32 iv = GetMonData(&gPlayerParty[gSpecialVar_0x8004], sIVs[i]);

        gSpecialVar_0x8005 += iv;
        // Ties are settled at random
        if (i == 0 || iv > gSpecialVar_0x8007 || (iv == gSpecialVar_0x8007 && (Random() & 1)))
        {
            gSpecialVar_0x8006 = i;
            gSpecialVar_0x8007 = iv;
        }
    }
}

// For the girl in Lounge 5
void ShowNatureGirlMessage(void)
{
    static const u8 *const sNatureGirlMessages[NUM_NATURES] = {
        [NATURE_HARDY]   = BattleFrontier_Lounge5_Text_NatureGirlHardy,
        [NATURE_LONELY]  = BattleFrontier_Lounge5_Text_NatureGirlLonely,
        [NATURE_BRAVE]   = BattleFrontier_Lounge5_Text_NatureGirlBrave,
        [NATURE_ADAMANT] = BattleFrontier_Lounge5_Text_NatureGirlAdamant,
        [NATURE_NAUGHTY] = BattleFrontier_Lounge5_Text_NatureGirlNaughty,
        [NATURE_BOLD]    = BattleFrontier_Lounge5_Text_NatureGirlBold,
        [NATURE_DOCILE]  = BattleFrontier_Lounge5_Text_NatureGirlDocileNaiveQuietQuirky,
        [NATURE_RELAXED] = BattleFrontier_Lounge5_Text_NatureGirlRelaxed,
        [NATURE_IMPISH]  = BattleFrontier_Lounge5_Text_NatureGirlImpish,
        [NATURE_LAX]     = BattleFrontier_Lounge5_Text_NatureGirlLax,
        [NATURE_TIMID]   = BattleFrontier_Lounge5_Text_NatureGirlTimid,
        [NATURE_HASTY]   = BattleFrontier_Lounge5_Text_NatureGirlHasty,
        [NATURE_SERIOUS] = BattleFrontier_Lounge5_Text_NatureGirlSerious,
        [NATURE_JOLLY]   = BattleFrontier_Lounge5_Text_NatureGirlJolly,
        [NATURE_NAIVE]   = BattleFrontier_Lounge5_Text_NatureGirlDocileNaiveQuietQuirky,
        [NATURE_MODEST]  = BattleFrontier_Lounge5_Text_NatureGirlModest,
        [NATURE_MILD]    = BattleFrontier_Lounge5_Text_NatureGirlMild,
        [NATURE_QUIET]   = BattleFrontier_Lounge5_Text_NatureGirlDocileNaiveQuietQuirky,
        [NATURE_BASHFUL] = BattleFrontier_Lounge5_Text_NatureGirlBashful,
        [NATURE_RASH]    = BattleFrontier_Lounge5_Text_NatureGirlRash,
        [NATURE_CALM]    = BattleFrontier_Lounge5_Text_NatureGirlCalm,
        [NATURE_GENTLE]  = BattleFrontier_Lounge5_Text_NatureGirlGentle,
        [NATURE_SASSY]   = BattleFrontier_Lounge5_Text_NatureGirlSassy,
        [NATURE_CAREFUL] = BattleFrontier_Lounge5_Text_NatureGirlCareful,
        [NATURE_QUIRKY]  = BattleFrontier_Lounge5_Text_NatureGirlDocileNaiveQuietQuirky,
    };

    if (gSpecialVar_0x8004 >= PARTY_SIZE)
        gSpecialVar_0x8004 = 0;
    ShowFieldMessage(sNatureGirlMessages[GetNature(&gPlayerParty[gSpecialVar_0x8004])]);
}

struct FrontierEvent
{
    u8 facility;
    u8 battleMode;
};

static const struct FrontierEvent sFrontierEvents[] =
{
    {FRONTIER_FACILITY_TOWER,   FRONTIER_MODE_SINGLES},
    {FRONTIER_FACILITY_TOWER,   FRONTIER_MODE_DOUBLES},
    {FRONTIER_FACILITY_TOWER,   FRONTIER_MODE_MULTIS},
    {FRONTIER_FACILITY_DOME,    FRONTIER_MODE_SINGLES},
    {FRONTIER_FACILITY_DOME,    FRONTIER_MODE_DOUBLES},
    {FRONTIER_FACILITY_FACTORY, FRONTIER_MODE_SINGLES},
    {FRONTIER_FACILITY_FACTORY, FRONTIER_MODE_DOUBLES},
    {FRONTIER_FACILITY_PALACE,  FRONTIER_MODE_SINGLES},
    {FRONTIER_FACILITY_PALACE,  FRONTIER_MODE_DOUBLES},
    {FRONTIER_FACILITY_ARENA,   FRONTIER_MODE_SINGLES},
    {FRONTIER_FACILITY_PIKE,    FRONTIER_MODE_SINGLES},
    {FRONTIER_FACILITY_PYRAMID, FRONTIER_MODE_SINGLES},
};

static const struct FrontierEvent *GetFrontierEvent(u8 event)
{
    return &sFrontierEvents[event % ARRAY_COUNT(sFrontierEvents)];
}

// The event in gStringVar1 and its facility in gStringVar2, which is shorter
static void BufferFrontierEvent(u8 eventId)
{
    const struct FrontierEvent *event = GetFrontierEvent(eventId);

    StringCopy(gStringVar1, gFrontierEventNames[event->facility][event->battleMode]);
    StringCopy(gStringVar2, gFrontierFacilityNames[event->facility]);
}

static u8 GetOtherFrontierEvent(u8 eventId)
{
    return (eventId + 1 + Random() % (ARRAY_COUNT(sFrontierEvents) - 1)) % ARRAY_COUNT(sFrontierEvents);
}

// After each challenge, there's something new to talk about in the lounges and the bet gets settled.
// In Emerald, the news changed every day.
void UpdateFrontierNews(u8 facility, u8 battleMode, bool8 won)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    const struct FrontierEvent *event = GetFrontierEvent(frontier->betEvent);

    if (frontier->betStatus == FRONTIER_BET_PLACED && event->facility == facility && event->battleMode == battleMode)
        frontier->betStatus = won ? FRONTIER_BET_WON : FRONTIER_BET_LOST;
    frontier->maniacEvent = GetOtherFrontierEvent(frontier->maniacEvent);
    frontier->gamblerEvent = GetOtherFrontierEvent(frontier->gamblerEvent);
}

// For the FRONTIER MANIAC in Lounge 2. Returns whether the news is about the Battle Tower
bool8 BufferFrontierManiacNews(void)
{
    u8 eventId = gSaveBlock2Ptr->frontier.maniacEvent;

    BufferFrontierEvent(eventId);
    return GetFrontierEvent(eventId)->facility == FRONTIER_FACILITY_TOWER;
}

// Who the Frontier Brain is, and then which Pokémon they have when they give the Silver and the Gold Symbol
void ShowFrontierManiacMessage(void)
{
    static const u8 *const sBrainMessages[NUM_FRONTIER_FACILITIES][3] =
    {
        [FRONTIER_FACILITY_TOWER] =
        {
            BattleFrontier_Lounge2_Text_SalonMaidenIsThere,
            BattleFrontier_Lounge2_Text_SalonMaidenSilverMons,
            BattleFrontier_Lounge2_Text_SalonMaidenGoldMons
        },
        [FRONTIER_FACILITY_DOME] =
        {
            BattleFrontier_Lounge2_Text_DomeAceIsThere,
            BattleFrontier_Lounge2_Text_DomeAceSilverMons,
            BattleFrontier_Lounge2_Text_DomeAceGoldMons
        },
        [FRONTIER_FACILITY_PALACE] =
        {
            BattleFrontier_Lounge2_Text_PalaceMavenIsThere,
            BattleFrontier_Lounge2_Text_PalaceMavenSilverMons,
            BattleFrontier_Lounge2_Text_PalaceMavenGoldMons
        },
        [FRONTIER_FACILITY_ARENA] =
        {
            BattleFrontier_Lounge2_Text_ArenaTycoonIsThere,
            BattleFrontier_Lounge2_Text_ArenaTycoonSilverMons,
            BattleFrontier_Lounge2_Text_ArenaTycoonGoldMons
        },
        [FRONTIER_FACILITY_FACTORY] =
        {
            BattleFrontier_Lounge2_Text_FactoryHeadIsThere,
            BattleFrontier_Lounge2_Text_FactoryHeadSilverMons,
            BattleFrontier_Lounge2_Text_FactoryHeadGoldMons
        },
        [FRONTIER_FACILITY_PIKE] =
        {
            BattleFrontier_Lounge2_Text_PikeQueenIsThere,
            BattleFrontier_Lounge2_Text_PikeQueenSilverMons,
            BattleFrontier_Lounge2_Text_PikeQueenGoldMons
        },
        [FRONTIER_FACILITY_PYRAMID] =
        {
            BattleFrontier_Lounge2_Text_PyramidKingIsThere,
            BattleFrontier_Lounge2_Text_PyramidKingSilverMons,
            BattleFrontier_Lounge2_Text_PyramidKingGoldMons
        },
    };
    static const u8 *const sDoublesMessages[] =
    {
        BattleFrontier_Lounge2_Text_DoubleBattleAdvice1,
        BattleFrontier_Lounge2_Text_DoubleBattleAdvice2,
        BattleFrontier_Lounge2_Text_DoubleBattleAdvice3,
    };
    // Better streaks than this one, the Brain is close
    static const u8 sSilverStreaks[NUM_FRONTIER_FACILITIES] =
    {
        [FRONTIER_FACILITY_TOWER]   = 21,
        [FRONTIER_FACILITY_DOME]    = 2,
        [FRONTIER_FACILITY_PALACE]  = 7,
        [FRONTIER_FACILITY_ARENA]   = 14,
        [FRONTIER_FACILITY_FACTORY] = 7,
        [FRONTIER_FACILITY_PIKE]    = 13,
        [FRONTIER_FACILITY_PYRAMID] = 7,
    };
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    const struct FrontierEvent *event = GetFrontierEvent(frontier->maniacEvent);
    const u8 *text;

    if (event->facility == FRONTIER_FACILITY_TOWER && event->battleMode == FRONTIER_MODE_MULTIS)
    {
        text = BattleFrontier_Lounge2_Text_MultiBattleAdvice;
    }
    else if (event->facility == FRONTIER_FACILITY_TOWER && event->battleMode == FRONTIER_MODE_DOUBLES)
    {
        u16 streak = frontier->recordWinStreaks[FRONTIER_FACILITY_TOWER][FRONTIER_MODE_DOUBLES];

        text = sDoublesMessages[(streak > 21) + (streak > 35)];
    }
    else if (GetFrontierFacilitySymbolCount(event->facility) != 0)
    {
        text = sBrainMessages[event->facility][2];
    }
    else
    {
        u16 streak = frontier->recordWinStreaks[event->facility][FRONTIER_MODE_SINGLES];

        text = sBrainMessages[event->facility][streak > sSilverStreaks[event->facility]];
    }
    ShowFieldMessage(text);
}

// For the gambler in Lounge 3. What he wants the player to do
void BufferFrontierGamblerEvent(void)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    BufferFrontierEvent(frontier->betStatus == FRONTIER_BET_NONE ? frontier->gamblerEvent : frontier->betEvent);
}

u8 GetFrontierBetStatus(void)
{
    return gSaveBlock2Ptr->frontier.betStatus;
}

// Expects the Battle Points in gSpecialVar_0x8004
void PlaceFrontierBet(void)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    TakeFrontierBattlePoints();
    frontier->betAmount = gSpecialVar_0x8004;
    frontier->betEvent = frontier->gamblerEvent;
    frontier->betStatus = FRONTIER_BET_PLACED;
}

// Leaves the prize in gSpecialVar_0x8004 and gStringVar1
void SettleFrontierBet(void)
{
    struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    gSpecialVar_0x8004 = frontier->betStatus == FRONTIER_BET_WON ? frontier->betAmount * 2 : 0;
    ConvertIntToDecimalStringN(gStringVar1, gSpecialVar_0x8004, STR_CONV_MODE_LEFT_ALIGN, 3);
    frontier->betStatus = FRONTIER_BET_NONE;
}

struct FrontierTutorMove
{
    u16 move;
    u8 tutorMove;
    u8 price;
    const u8 *description;
};

// For the two old women in Lounge 7. In the order of their lists in src/field_specials.c, which show the prices too
static const struct FrontierTutorMove sFrontierTutorMoves[][FRONTIER_TUTOR_MOVES_COUNT] =
{
    [FRONTIER_TUTOR_LEFT] =
    {
        {MOVE_SOFT_BOILED,   TUTOR_MOVE_SOFT_BOILED,   16, BattleFrontier_Lounge7_Text_SoftboiledDesc},
        {MOVE_SEISMIC_TOSS,  TUTOR_MOVE_SEISMIC_TOSS,  24, BattleFrontier_Lounge7_Text_SeismicTossDesc},
        {MOVE_DREAM_EATER,   TUTOR_MOVE_DREAM_EATER,   24, BattleFrontier_Lounge7_Text_DreamEaterDesc},
        {MOVE_MEGA_PUNCH,    TUTOR_MOVE_MEGA_PUNCH,    24, BattleFrontier_Lounge7_Text_MegaPunchDesc},
        {MOVE_MEGA_KICK,     TUTOR_MOVE_MEGA_KICK,     48, BattleFrontier_Lounge7_Text_MegaKickDesc},
        {MOVE_BODY_SLAM,     TUTOR_MOVE_BODY_SLAM,     48, BattleFrontier_Lounge7_Text_BodySlamDesc},
        {MOVE_ROCK_SLIDE,    TUTOR_MOVE_ROCK_SLIDE,    48, BattleFrontier_Lounge7_Text_RockSlideDesc},
        {MOVE_COUNTER,       TUTOR_MOVE_COUNTER,       48, BattleFrontier_Lounge7_Text_CounterDesc},
        {MOVE_THUNDER_WAVE,  TUTOR_MOVE_THUNDER_WAVE,  48, BattleFrontier_Lounge7_Text_ThunderWaveDesc},
        {MOVE_SWORDS_DANCE,  TUTOR_MOVE_SWORDS_DANCE,  48, BattleFrontier_Lounge7_Text_SwordsDanceDesc},
    },
    [FRONTIER_TUTOR_RIGHT] =
    {
        {MOVE_DEFENSE_CURL,  TUTOR_MOVE_DEFENSE_CURL,  16, BattleFrontier_Lounge7_Text_DefenseCurlDesc},
        {MOVE_SNORE,         TUTOR_MOVE_SNORE,         24, BattleFrontier_Lounge7_Text_SnoreDesc},
        {MOVE_MUD_SLAP,      TUTOR_MOVE_MUD_SLAP,      24, BattleFrontier_Lounge7_Text_MudSlapDesc},
        {MOVE_SWIFT,         TUTOR_MOVE_SWIFT,         24, BattleFrontier_Lounge7_Text_SwiftDesc},
        {MOVE_ICY_WIND,      TUTOR_MOVE_ICY_WIND,      24, BattleFrontier_Lounge7_Text_IcyWindDesc},
        {MOVE_ENDURE,        TUTOR_MOVE_ENDURE,        48, BattleFrontier_Lounge7_Text_EndureDesc},
        {MOVE_PSYCH_UP,      TUTOR_MOVE_PSYCH_UP,      48, BattleFrontier_Lounge7_Text_PsychUpDesc},
        {MOVE_ICE_PUNCH,     TUTOR_MOVE_ICE_PUNCH,     48, BattleFrontier_Lounge7_Text_IcePunchDesc},
        {MOVE_THUNDER_PUNCH, TUTOR_MOVE_THUNDER_PUNCH, 48, BattleFrontier_Lounge7_Text_ThunderPunchDesc},
        {MOVE_FIRE_PUNCH,    TUTOR_MOVE_FIRE_PUNCH,    48, BattleFrontier_Lounge7_Text_FirePunchDesc},
    },
};

// In the message box, while the player looks at the list
void ShowFrontierTutorMoveDescription(u8 tutor, u8 index)
{
    const u8 *text = BattleFrontier_Lounge7_Text_TeachWhichMove;

    if (index < FRONTIER_TUTOR_MOVES_COUNT)
        text = sFrontierTutorMoves[tutor][index].description;
    FillWindowPixelBuffer(0, PIXEL_FILL(1));
    AddTextPrinterParameterized2(0, FONT_NORMAL, text, TEXT_SKIP_DRAW, NULL, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_WHITE, TEXT_COLOR_LIGHT_GRAY);
    CopyWindowToVram(0, COPYWIN_GFX);
}

// Expects the tutor's list (LISTMENU_FRONTIER_*_TUTOR) in gSpecialVar_0x8004 and the chosen move in gSpecialVar_0x8006.
// Leaves the move for ChooseMonForMoveTutor in gSpecialVar_0x8005 and the price in gSpecialVar_0x8008
void BufferFrontierTutorMove(void)
{
    const struct FrontierTutorMove *tutorMove = &sFrontierTutorMoves[gSpecialVar_0x8004 - LISTMENU_FRONTIER_LEFT_TUTOR][gSpecialVar_0x8006];

    gSpecialVar_0x8005 = tutorMove->tutorMove;
    gSpecialVar_0x8008 = tutorMove->price;
    StringCopy(gStringVar1, gMoveNames[tutorMove->move]);
    ConvertIntToDecimalStringN(gStringVar2, tutorMove->price, STR_CONV_MODE_LEFT_ALIGN, 2);
}

void UpdateBattlePointsWindow(void)
{
    ConvertIntToDecimalStringN(gStringVar1, gSaveBlock2Ptr->frontier.battlePoints, STR_CONV_MODE_RIGHT_ALIGN, 4);
    StringExpandPlaceholders(gStringVar4, gText_FrontierPoints);
    AddTextPrinterParameterized(sBattlePointsWindowId, FONT_NORMAL, gStringVar4, 48 - GetStringWidth(FONT_NORMAL, gStringVar4, 0), 1, 0, NULL);
}

void ShowBattlePointsWindow(void)
{
    struct WindowTemplate template = SetWindowTemplateFields(0, 1, 1, 6, 2, 15, 0x20);

    sBattlePointsWindowId = AddWindow(&template);
    FillWindowPixelBuffer(sBattlePointsWindowId, PIXEL_FILL(1));
    PutWindowTilemap(sBattlePointsWindowId);
    LoadStdWindowGfx(sBattlePointsWindowId, 0x21D, BG_PLTT_ID(13));
    DrawStdFrameWithCustomTileAndPalette(sBattlePointsWindowId, FALSE, 0x21D, 13);
    UpdateBattlePointsWindow();
}

void CloseBattlePointsWindow(void)
{
    ClearWindowTilemap(sBattlePointsWindowId);
    ClearStdWindowAndFrameToTransparent(sBattlePointsWindowId, TRUE);
    RemoveWindow(sBattlePointsWindowId);
}
