#include "global.h"
#include "gflib.h"
#include "event_data.h"
#include "frontier_util.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "ranking_hall.h"
#include "strings.h"
#include "constants/battle_frontier.h"

// The boards of the Ranking Hall, with the player's best win streaks in each event. In Emerald they
// also had those of the Trainers met through record mixing.

#define BOARD_WIDTH (26 * 8)

static EWRAM_DATA u8 sBoardWindowId = 0;

static const struct WindowTemplate sBoardWindowTemplate =
{
    .bg = 0,
    .tilemapLeft = 2,
    .tilemapTop = 3,
    .width = BOARD_WIDTH / 8,
    .height = 13,
    .paletteNum = 15,
    .baseBlock = 1
};

static const struct WindowTemplate sOverviewWindowTemplate =
{
    .bg = 0,
    .tilemapLeft = 2,
    .tilemapTop = 2,
    .width = BOARD_WIDTH / 8,
    .height = 15,
    .paletteNum = 15,
    .baseBlock = 1
};

static const u8 sTextColorDark[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
static const u8 sTextColorRed[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_RED, TEXT_COLOR_LIGHT_RED};
static const u8 sTextColorBlue[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_BLUE, TEXT_COLOR_LIGHT_BLUE};

static const u8 *const sUnits[NUM_FRONTIER_FACILITIES] =
{
    [FRONTIER_FACILITY_TOWER]   = gText_RankingBattlesInARow,
    [FRONTIER_FACILITY_DOME]    = gText_RankingTourneysInARow,
    [FRONTIER_FACILITY_PALACE]  = gText_RankingBattlesInARow,
    [FRONTIER_FACILITY_ARENA]   = gText_RankingBattlesInARow,
    [FRONTIER_FACILITY_FACTORY] = gText_RankingBattlesInARow,
    [FRONTIER_FACILITY_PIKE]    = gText_RankingRoomsInARow,
    [FRONTIER_FACILITY_PYRAMID] = gText_RankingFloorsInARow,
};

static void PrintText(u8 font, u8 x, u8 y, const u8 *color, const u8 *text)
{
    AddTextPrinterParameterized3(sBoardWindowId, font, x, y, color, TEXT_SKIP_DRAW, text);
}

// Around the given center
static void PrintTextCentered(u8 font, u8 center, u8 y, const u8 *color, const u8 *text)
{
    PrintText(font, center - GetStringWidth(font, text, 0) / 2, y, color, text);
}

static void PrintNumber(u8 right, u8 y, const u8 *color, u16 number)
{
    ConvertIntToDecimalStringN(gStringVar1, number, STR_CONV_MODE_LEFT_ALIGN, 4);
    PrintText(FONT_NORMAL, right - GetStringWidth(FONT_NORMAL, gStringVar1, 0), y, color, gStringVar1);
}

static void OpenBoard(const struct WindowTemplate *template)
{
    sBoardWindowId = AddWindow(template);
    DrawStdWindowFrame(sBoardWindowId, FALSE);
    FillWindowPixelBuffer(sBoardWindowId, PIXEL_FILL(1));
}

static void ShowBoard(void)
{
    PutWindowTilemap(sBoardWindowId);
    CopyWindowToVram(sBoardWindowId, COPYWIN_FULL);
}

void CloseRankingHallBoard(void)
{
    ClearStdWindowAndFrame(sBoardWindowId, TRUE);
    RemoveWindow(sBoardWindowId);
}

// The ranking goes from the best to the worst. Returns the streak's place, or
// RANKING_HALL_PLACES if it doesn't get any
u8 AddStreakToRanking(u16 *ranking, u16 streak)
{
    u8 place, i;

    for (place = 0; place < RANKING_HALL_PLACES; place++)
    {
        if (streak > ranking[place])
        {
            for (i = RANKING_HALL_PLACES - 1; i > place; i--)
                ranking[i] = ranking[i - 1];
            ranking[place] = streak;
            break;
        }
    }
    return place;
}

// Returns the place of the streak that's still going on, or RANKING_HALL_PLACES
static u8 GetRanking(u16 *ranking, u8 facility, u8 battleMode)
{
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u16 record = frontier->recordWinStreaks[facility][battleMode];
    u8 place, i;

    for (i = 0; i < RANKING_HALL_PLACES; i++)
        ranking[i] = frontier->pastWinStreaks[facility][battleMode][i];

    place = AddStreakToRanking(ranking, frontier->winStreaks[facility][battleMode]);
    if (!IsFrontierWinStreakActive(facility, battleMode))
        place = RANKING_HALL_PLACES;

    // Set before the game kept more than the record
    if (record > ranking[0])
    {
        AddStreakToRanking(ranking, record);
        if (place < RANKING_HALL_PLACES)
            place++;
    }
    return place;
}

// Returns whether one of the streaks is still going on
static bool8 PrintRanking(u8 facility, u8 battleMode, u8 center)
{
    u16 ranking[RANKING_HALL_PLACES];
    u8 activePlace = GetRanking(ranking, facility, battleMode);
    u8 i;

    for (i = 0; i < RANKING_HALL_PLACES; i++)
    {
        const u8 *color = i == activePlace ? sTextColorRed : sTextColorDark;
        u8 y = 47 + i * 14;

        ConvertIntToDecimalStringN(gStringVar1, i + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
        PrintText(FONT_NORMAL, center - 44, y, color, gStringVar1);
        if (ranking[i] != 0)
        {
            PrintText(FONT_NORMAL, center - 32, y, color, gSaveBlock2Ptr->playerName);
            PrintNumber(center + 44, y, color, ranking[i]);
        }
        else
        {
            PrintText(FONT_NORMAL, center - 32, y, color, gText_RankingNobody);
        }
    }
    return activePlace < RANKING_HALL_PLACES;
}

// Expects the facility in gSpecialVar_0x8005. For the Battle Tower, also the battle mode in
// gSpecialVar_0x8006. The other facilities have all of theirs in the same board.
void ShowRankingHallBoard(void)
{
    u8 facility = gSpecialVar_0x8005;
    bool8 anyActive;

    OpenBoard(&sBoardWindowTemplate);
    PrintTextCentered(FONT_NORMAL, BOARD_WIDTH / 2, 1, sTextColorDark, gFrontierFacilityNames[facility]);
    PrintTextCentered(FONT_SMALL, BOARD_WIDTH / 2, 16, sTextColorDark, sUnits[facility]);

    if (facility == FRONTIER_FACILITY_TOWER || gFrontierEventNames[facility][FRONTIER_MODE_DOUBLES] == NULL)
    {
        u8 battleMode = facility == FRONTIER_FACILITY_TOWER ? gSpecialVar_0x8006 : FRONTIER_MODE_SINGLES;

        PrintTextCentered(FONT_SMALL, BOARD_WIDTH / 2, 32, sTextColorBlue, gFrontierEventNames[facility][battleMode]);
        anyActive = PrintRanking(facility, battleMode, BOARD_WIDTH / 2);
    }
    else
    {
        PrintTextCentered(FONT_SMALL, BOARD_WIDTH / 4, 32, sTextColorBlue, gText_RecordsSingle);
        PrintTextCentered(FONT_SMALL, BOARD_WIDTH * 3 / 4, 32, sTextColorBlue, gText_RecordsDouble);
        anyActive = PrintRanking(facility, FRONTIER_MODE_SINGLES, BOARD_WIDTH / 4);
        anyActive |= PrintRanking(facility, FRONTIER_MODE_DOUBLES, BOARD_WIDTH * 3 / 4);
    }

    if (anyActive)
        PrintTextCentered(FONT_SMALL, BOARD_WIDTH / 2, 90, sTextColorRed, gText_RecordsStreakGoesOn);
    ShowBoard();
}

// The best streak of every event
void ShowRankingHallOverview(void)
{
    static const u8 *const sColumns[] = {gText_RecordsSingle, gText_RecordsDouble, gText_RecordsMulti};
    u8 facility, battleMode;

    OpenBoard(&sOverviewWindowTemplate);
    PrintText(FONT_NORMAL, 4, 1, sTextColorDark, gText_RankingBestStreaks);
    for (battleMode = 0; battleMode < ARRAY_COUNT(sColumns); battleMode++)
        PrintText(FONT_SMALL, 130 + battleMode * 37 - GetStringWidth(FONT_SMALL, sColumns[battleMode], 0), 2, sTextColorBlue, sColumns[battleMode]);

    for (facility = 0; facility < NUM_FRONTIER_FACILITIES; facility++)
    {
        u8 y = 17 + facility * 14;

        PrintText(FONT_NORMAL, 4, y, sTextColorDark, gFrontierFacilityNames[facility]);
        for (battleMode = 0; battleMode < ARRAY_COUNT(sColumns); battleMode++)
        {
            if (gFrontierEventNames[facility][battleMode] != NULL)
                PrintNumber(130 + battleMode * 37, y, sTextColorDark, gSaveBlock2Ptr->frontier.recordWinStreaks[facility][battleMode]);
        }
    }
    ShowBoard();
}
