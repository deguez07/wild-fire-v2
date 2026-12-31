#include "global.h"
#include "gflib.h"
#include "battle_anim.h"
#include "decompress.h"
#include "event_data.h"
#include "frontier_pass.h"
#include "frontier_util.h"
#include "help_system.h"
#include "math_util.h"
#include "menu.h"
#include "menu_helpers.h"
#include "new_menu_helpers.h"
#include "scanline_effect.h"
#include "strings.h"
#include "task.h"
#include "text_window.h"
#include "trainer_card.h"
#include "constants/battle_frontier.h"
#include "constants/maps.h"
#include "constants/songs.h"

// The FRONTIER PASS shows the player's symbols and Battle Points, and opens a map of the
// BATTLE FRONTIER, the TRAINER CARD and the records of all facilities. In Emerald, the last
// one was a recorded battle. The map and the records are the same list of facilities, with
// different contents on its left.

#define NUM_BG_PALS 8

enum
{
    WINDOW_SYMBOLS,
    WINDOW_RECORDS,
    WINDOW_BATTLE_POINTS,
    WINDOW_DESCRIPTION,
};

enum
{
    LIST_WINDOW_NAMES,
    LIST_WINDOW_DESCRIPTION,
    LIST_WINDOW_RECORDS,
};

enum
{
    AREA_NONE,
    AREA_MAP,
    AREA_CARD,
    AREA_RECORDS,
    AREA_CANCEL,
    AREA_BATTLE_POINTS,
    AREA_SYMBOLS,
    AREA_FACILITY_SYMBOL, // One for each facility from here on
    AREA_COUNT = AREA_FACILITY_SYMBOL + NUM_FRONTIER_FACILITIES
};

enum
{
    MAP_INDICATOR_RECTANGLE,
    MAP_INDICATOR_SQUARE,
};

enum
{
    TAG_CURSOR,
    TAG_MAP_INDICATOR,
    TAG_MEDAL_SILVER,
    TAG_MEDAL_GOLD,
    TAG_HEAD,
};

#define CURSOR_MIN_X   5
#define CURSOR_MAX_X 232
#define CURSOR_MIN_Y   2
#define CURSOR_MAX_Y 136

// The map and the card grow until they're almost twice as big
#define ZOOM_START Q_8_8(1)
#define ZOOM_END   Q_8_8(1.984375)
#define ZOOM_SPEED 21

#define MAP_X      16
#define MAP_Y      32
#define EAST_MAP_X 55 // Where the east side of the island starts, in metatiles. Each one is a pixel in the map

#define TILE_LIST_BLANK 0x3A
#define COLUMN_STREAK_RIGHT  74
#define COLUMN_RECORD_RIGHT 108
#define COLUMN_EXTRA_RIGHT  142

struct FrontierPass
{
    MainCallback callback;
    u8 state;
    u8 area; // AREA_*, where the cursor is
    u8 openedArea; // The map, the card or the records
    bool8 zooming;
    s16 cursorX;
    s16 cursorY;
    s16 scale;
    struct Sprite *cursorSprite;
    // Each has the normal and the highlighted version
    u8 *mapAndCardTilemap;
    u8 *recordsTilemap;
    u8 *zoomTilemap;
    u8 bg1Tilemap[BG_SCREEN_SIZE];
    u8 bg2Tilemap[BG_SCREEN_SIZE / 2];
};

struct FacilityList
{
    struct Sprite *cursorSprite;
    struct Sprite *mapIndicatorSprite;
    u8 cursorPos;
    u8 moveSteps;
    u8 bg1Tilemap[BG_SCREEN_SIZE];
};

struct PassArea
{
    u8 top;
    u8 bottom;
    u8 left;
    u8 right;
};

struct MapLandmark
{
    const u8 *name;
    const u8 *description;
    u8 x;
    u8 y;
    u8 indicator;
    u8 firstMap;
    u8 lastMap;
};

struct RecordsText
{
    const u8 *modes[FRONTIER_MODE_COUNT];
    const u8 *extraColumn;
    const u8 *description;
};

static EWRAM_DATA struct FrontierPass *sPass = NULL;
static EWRAM_DATA struct FacilityList *sList = NULL;

static void CB2_InitFrontierPass(void);
static void CB2_InitFacilityList(void);
static void Task_PassInput(u8 taskId);
static void Task_PassZoom(u8 taskId);
static void Task_FacilityListInput(u8 taskId);

static const u16 sBg_Pal[] = INCBIN_U16("graphics/frontier_pass/bg.gbapal");
static const u32 sBg_Gfx[] = INCBIN_U32("graphics/frontier_pass/bg.4bpp.lz");
static const u32 sBg_Tilemap[] = INCBIN_U32("graphics/frontier_pass/bg.bin.lz");
static const u32 sMapAndCard_Gfx[] = INCBIN_U32("graphics/frontier_pass/map_and_card.8bpp.lz");
static const u32 sMapAndCard_Tilemap[] = INCBIN_U32("graphics/frontier_pass/small_map_and_card.bin.lz");
static const u32 sMapAndCardZoom_Tilemap[] = INCBIN_U32("graphics/frontier_pass/small_map_and_card_affine.bin.lz");
static const u32 sRecords_Tilemap[] = INCBIN_U32("graphics/frontier_pass/record_frame.bin.lz");
static const u16 sCancel_Tilemap[] = INCBIN_U16("graphics/frontier_pass/cancel.bin");
static const u16 sCancelHighlighted_Tilemap[] = INCBIN_U16("graphics/frontier_pass/cancel_highlighted.bin");
static const u32 sFacilityList_Gfx[] = INCBIN_U32("graphics/frontier_pass/map_screen.4bpp.lz");
static const u32 sFacilityList_Tilemap[] = INCBIN_U32("graphics/frontier_pass/map_screen.bin.lz");
static const u32 sCursor_Gfx[] = INCBIN_U32("graphics/frontier_pass/cursor.4bpp.lz");
static const u16 sCursor_Pal[] = INCBIN_U16("graphics/frontier_pass/cursor.gbapal");
static const u32 sMapCursor_Gfx[] = INCBIN_U32("graphics/frontier_pass/map_cursor.4bpp.lz");
static const u16 sMapCursor_Pal[] = INCBIN_U16("graphics/frontier_pass/map_cursor.gbapal");
static const u32 sMedals_Gfx[] = INCBIN_U32("graphics/frontier_pass/medals.4bpp.lz");
static const u16 sMedalsSilver_Pal[] = INCBIN_U16("graphics/frontier_pass/silver.gbapal");
static const u16 sMedalsGold_Pal[] = INCBIN_U16("graphics/frontier_pass/gold.gbapal");
static const u32 sHeadRed_Gfx[] = INCBIN_U32("graphics/region_map/player_icon_red.4bpp.lz");
static const u16 sHeadRed_Pal[] = INCBIN_U16("graphics/region_map/player_icon_red.gbapal");
static const u32 sHeadLeaf_Gfx[] = INCBIN_U32("graphics/region_map/player_icon_leaf.4bpp.lz");
static const u16 sHeadLeaf_Pal[] = INCBIN_U16("graphics/region_map/player_icon_leaf.gbapal");

static const struct BgTemplate sPassBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 2,
        .mapBaseIndex = 31,
        .priority = 1,
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .priority = 2,
    },
    { // What zooms in and out. It's only shown meanwhile
        .bg = 2,
        .charBaseIndex = 1,
        .mapBaseIndex = 29,
        .screenSize = 1,
        .paletteMode = 1,
        .priority = 0,
    },
};

static const struct BgTemplate sListBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 2,
        .mapBaseIndex = 31,
        .priority = 0,
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 30,
        .priority = 1,
    },
};

static const struct WindowTemplate sPassWindowTemplates[] =
{
    [WINDOW_SYMBOLS] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 3,
        .width = 12,
        .height = 3,
        .paletteNum = 15,
        .baseBlock = 0x1,
    },
    [WINDOW_RECORDS] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 10,
        .width = 12,
        .height = 3,
        .paletteNum = 15,
        .baseBlock = 0x25,
    },
    [WINDOW_BATTLE_POINTS] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 13,
        .width = 12,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x49,
    },
    [WINDOW_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 18,
        .width = 30,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x79,
    },
    DUMMY_WIN_TEMPLATE
};

static const struct WindowTemplate sListWindowTemplates[] =
{
    [LIST_WINDOW_NAMES] = {
        .bg = 0,
        .tilemapLeft = 20,
        .tilemapTop = 1,
        .width = 10,
        .height = 14,
        .paletteNum = 15,
        .baseBlock = 0x1,
    },
    [LIST_WINDOW_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 2,
        .tilemapTop = 16,
        .width = 26,
        .height = 4,
        .paletteNum = 15,
        .baseBlock = 0x8D,
    },
    [LIST_WINDOW_RECORDS] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 4,
        .width = 18,
        .height = 9,
        .paletteNum = 15,
        .baseBlock = 0xF5,
    },
    DUMMY_WIN_TEMPLATE
};

static const u8 sTextColorDark[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
static const u8 sTextColorWhite[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY};
static const u8 sTextColorRed[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_RED, TEXT_COLOR_LIGHT_RED};
static const u8 sTextColorBlue[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_BLUE, TEXT_COLOR_LIGHT_BLUE};

static const struct PassArea sPassAreas[AREA_COUNT] =
{
    [AREA_MAP]            = { 28,  76, 132, 220},
    [AREA_CARD]           = { 84, 132, 132, 220},
    [AREA_RECORDS]        = { 80, 102,  20, 108},
    [AREA_CANCEL]         = {  0,  16, 152, 240},
    [AREA_BATTLE_POINTS]  = {108, 134,  20, 108},
    [AREA_SYMBOLS]        = { 24,  48,  20, 108},
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_TOWER]   = { 50,  66,  20,  36},
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_DOME]    = { 66,  82,  32,  48},
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_PALACE]  = { 50,  66,  44,  60},
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_ARENA]   = { 66,  82,  56,  72},
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_FACTORY] = { 50,  66,  68,  84},
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_PIKE]    = { 66,  82,  80,  96},
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_PYRAMID] = { 50,  66,  92, 108},
};

static const u8 *const sPassAreaDescriptions[AREA_COUNT] =
{
    [AREA_NONE]           = gString_Dummy,
    [AREA_MAP]            = gText_CheckFrontierMap,
    [AREA_CARD]           = gText_CheckTrainerCard,
    [AREA_RECORDS]        = gText_CheckFrontierRecords,
    [AREA_CANCEL]         = gText_PutAwayFrontierPass,
    [AREA_BATTLE_POINTS]  = gText_CurrentBattlePoints,
    [AREA_SYMBOLS]        = gText_CollectedSymbols,
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_TOWER]   = gText_BattleTowerAbilitySymbol,
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_DOME]    = gText_BattleDomeTacticsSymbol,
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_PALACE]  = gText_BattlePalaceSpiritsSymbol,
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_ARENA]   = gText_BattleArenaGutsSymbol,
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_FACTORY] = gText_BattleFactoryKnowledgeSymbol,
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_PIKE]    = gText_BattlePikeLuckSymbol,
    [AREA_FACILITY_SYMBOL + FRONTIER_FACILITY_PYRAMID] = gText_BattlePyramidBraveSymbol,
};

static const struct MapLandmark sMapLandmarks[NUM_FRONTIER_FACILITIES] =
{
    [FRONTIER_FACILITY_TOWER] =
    {
        gText_BattleTower2, gText_BattleTowerDesc, 89, 40, MAP_INDICATOR_SQUARE,
        MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_TOWER_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_TOWER_MULTI_BATTLE_ROOM)
    },
    [FRONTIER_FACILITY_DOME] =
    {
        gText_BattleDome, gText_BattleDomeDesc, 33, 42, MAP_INDICATOR_SQUARE,
        MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_DOME_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_DOME_BATTLE_ROOM)
    },
    [FRONTIER_FACILITY_PALACE] =
    {
        gText_BattlePalace, gText_BattlePalaceDesc, 120, 86, MAP_INDICATOR_RECTANGLE,
        MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PALACE_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PALACE_BATTLE_ROOM)
    },
    [FRONTIER_FACILITY_ARENA] =
    {
        gText_BattleArena, gText_BattleArenaDesc, 114, 59, MAP_INDICATOR_RECTANGLE,
        MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_ARENA_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_ARENA_BATTLE_ROOM)
    },
    [FRONTIER_FACILITY_FACTORY] =
    {
        gText_BattleFactory, gText_BattleFactoryDesc, 25, 67, MAP_INDICATOR_RECTANGLE,
        MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_FACTORY_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_FACTORY_BATTLE_ROOM)
    },
    [FRONTIER_FACILITY_PIKE] =
    {
        gText_BattlePike, gText_BattlePikeDesc, 57, 57, MAP_INDICATOR_SQUARE,
        MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PIKE_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS)
    },
    [FRONTIER_FACILITY_PYRAMID] =
    {
        gText_BattlePyramid, gText_BattlePyramidDesc, 134, 41, MAP_INDICATOR_SQUARE,
        MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_LOBBY), MAP_NUM(MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_TOP)
    },
};

static const struct RecordsText sRecordsTexts[NUM_FRONTIER_FACILITIES] =
{
    [FRONTIER_FACILITY_TOWER]   = {{gText_RecordsSingle, gText_RecordsDouble, gText_RecordsMulti}, NULL, gText_RecordsBattlesDesc},
    [FRONTIER_FACILITY_DOME]    = {{gText_RecordsSingle, gText_RecordsDouble}, gText_FrontierTotal, gText_RecordsDomeDesc},
    [FRONTIER_FACILITY_PALACE]  = {{gText_RecordsSingle, gText_RecordsDouble}, NULL, gText_RecordsBattlesDesc},
    [FRONTIER_FACILITY_ARENA]   = {{gText_RecordsSingle}, NULL, gText_RecordsBattlesDesc},
    [FRONTIER_FACILITY_FACTORY] = {{gText_RecordsSingle, gText_RecordsDouble}, gText_RecordsSwaps, gText_RecordsFactoryDesc},
    [FRONTIER_FACILITY_PIKE]    = {{gText_RecordsRooms}, gText_FrontierTotal, gText_RecordsPikeDesc},
    [FRONTIER_FACILITY_PYRAMID] = {{gText_RecordsFloors}, NULL, gText_RecordsPyramidDesc},
};

static const struct CompressedSpriteSheet sCursorSpriteSheet = {sCursor_Gfx, 0x100, TAG_CURSOR};
static const struct CompressedSpriteSheet sMedalsSpriteSheet = {sMedals_Gfx, 0x380, TAG_MEDAL_SILVER};
static const struct CompressedSpriteSheet sMapIndicatorSpriteSheet = {sMapCursor_Gfx, 0x400, TAG_MAP_INDICATOR};
static const struct CompressedSpriteSheet sHeadSpriteSheets[] =
{
    [MALE]   = {sHeadRed_Gfx, 0x80, TAG_HEAD},
    [FEMALE] = {sHeadLeaf_Gfx, 0x80, TAG_HEAD},
};
static const struct SpritePalette sHeadSpritePalettes[] =
{
    [MALE]   = {sHeadRed_Pal, TAG_HEAD},
    [FEMALE] = {sHeadLeaf_Pal, TAG_HEAD},
};

static const struct SpritePalette sSpritePalettes[] =
{
    {sCursor_Pal, TAG_CURSOR},
    {sMapCursor_Pal, TAG_MAP_INDICATOR},
    {sMedalsSilver_Pal, TAG_MEDAL_SILVER},
    {sMedalsGold_Pal, TAG_MEDAL_GOLD},
    {}
};

#define ANIM_16X16(num) static const union AnimCmd sAnim_Frame##num[] = {ANIMCMD_FRAME(num * 4, 0), ANIMCMD_END}
ANIM_16X16(0);
ANIM_16X16(1);
ANIM_16X16(2);
ANIM_16X16(3);
ANIM_16X16(4);
ANIM_16X16(5);
ANIM_16X16(6);

// The cursor of the pass is the first frame, the one of the list is the second. The medals are in the order of the facilities
static const union AnimCmd *const sAnims_16x16[] =
{
    sAnim_Frame0,
    sAnim_Frame1,
    sAnim_Frame2,
    sAnim_Frame3,
    sAnim_Frame4,
    sAnim_Frame5,
    sAnim_Frame6,
};

static const union AnimCmd sAnim_MapIndicatorRectangle[] =
{
    ANIMCMD_FRAME(0, 45),
    ANIMCMD_FRAME(8, 45),
    ANIMCMD_JUMP(0)
};

static const union AnimCmd sAnim_MapIndicatorSquare[] =
{
    ANIMCMD_FRAME(16, 45),
    ANIMCMD_FRAME(24, 45),
    ANIMCMD_JUMP(0)
};

static const union AnimCmd *const sAnims_MapIndicator[] =
{
    [MAP_INDICATOR_RECTANGLE] = sAnim_MapIndicatorRectangle,
    [MAP_INDICATOR_SQUARE]    = sAnim_MapIndicatorSquare,
};

static const struct SpriteTemplate sSpriteTemplate_Cursor =
{
    .tileTag = TAG_CURSOR,
    .paletteTag = TAG_CURSOR,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = sAnims_16x16,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sSpriteTemplate_Medal =
{
    .tileTag = TAG_MEDAL_SILVER,
    .paletteTag = TAG_MEDAL_SILVER,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = sAnims_16x16,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sSpriteTemplate_MapIndicator =
{
    .tileTag = TAG_MAP_INDICATOR,
    .paletteTag = TAG_MAP_INDICATOR,
    .oam = &gOamData_AffineOff_ObjNormal_32x16,
    .anims = sAnims_MapIndicator,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sSpriteTemplate_PlayerHead =
{
    .tileTag = TAG_HEAD,
    .paletteTag = TAG_HEAD,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static bool8 IsPlayerInFrontier(void)
{
    return gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_BATTLE_FRONTIER_OUTSIDE_WEST);
}

void ShowFrontierPass(MainCallback callback)
{
    sPass = AllocZeroed(sizeof(*sPass));
    sPass->callback = callback;
    // The cursor starts on the card, or on the map if it's useful
    sPass->cursorX = 176;
    sPass->cursorY = IsPlayerInFrontier() ? 48 : 104;
    HelpSystem_Disable();
    SetMainCallback2(CB2_InitFrontierPass);
}

static void CB2_FrontierPass(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCB_FrontierPass(void)
{
    if (sPass->zooming)
    {
        const struct PassArea *area = &sPassAreas[sPass->openedArea];
        s16 y = area->bottom - 4;

        if (sPass->openedArea == AREA_MAP)
            y = area->top + 4;
        // They grow from the edge of the screen that's next to them
        SetBgAffine(2, (area->right - 4) << 8, y << 8, area->right - 4, y, sPass->scale, sPass->scale, 0);
    }
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

// The map and the card are opened by zooming in, until everything is white
static u16 GetOpenedAreaFadeColor(void)
{
    return sPass->openedArea == AREA_MAP || sPass->openedArea == AREA_CARD ? RGB_WHITE : RGB_BLACK;
}

// The colors stay as they were, or the screen would be black while it goes from white to white
static void ResetScreen(void)
{
    SetVBlankCallback(NULL);
    SetVBlankHBlankCallbacksToNull();
    ScanlineEffect_Stop();
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    ResetAllBgsCoordinatesAndBgCntRegs();
    CpuFill16(0, (void *)VRAM, VRAM_SIZE);
    CpuFill32(0, (void *)OAM, OAM_SIZE);
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    ResetPaletteFade();
    ResetTempTileDataBuffers();
}

static void ShowScreen(void)
{
    u16 color = GetOpenedAreaFadeColor();

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    ShowBg(1);
    BlendPalettes(PALETTES_ALL, 16, color);
    BeginNormalPaletteFade(PALETTES_ALL, GetMenuFadeDelay(), 16, 0, color);
    SetVBlankCallback(VBlankCB_FrontierPass);
}

static void LoadPalettes(void)
{
    LoadPalette(sBg_Pal, BG_PLTT_ID(0), NUM_BG_PALS * PLTT_SIZE_4BPP);
    // The card's color depends on its stars, like the real one's
    LoadPalette(&sBg_Pal[BG_PLTT_ID(1 + CountPlayerTrainerCardStars())], BG_PLTT_ID(1), PLTT_SIZE_4BPP);
    LoadPalette(GetTextWindowPalette(0), BG_PLTT_ID(15), PLTT_SIZE_4BPP);
    LoadSpritePalettes(sSpritePalettes);
}

static void PrintText(u8 windowId, u8 font, u8 x, u8 y, const u8 *color, const u8 *text)
{
    AddTextPrinterParameterized3(windowId, font, x, y, color, TEXT_SKIP_DRAW, text);
}

static void PrintTextRightAligned(u8 windowId, u8 font, u8 right, u8 y, const u8 *color, const u8 *text)
{
    PrintText(windowId, font, right - GetStringWidth(font, text, 0), y, color, text);
}

static void PrintPassTitle(u8 windowId, const u8 *text)
{
    u8 width = sPassWindowTemplates[windowId].width * 8;

    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    PrintText(windowId, FONT_NORMAL, (width - GetStringWidth(FONT_NORMAL, text, 0)) / 2, 5, sTextColorDark, text);
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void PrintBattlePoints(void)
{
    FillWindowPixelBuffer(WINDOW_BATTLE_POINTS, PIXEL_FILL(0));
    PrintText(WINDOW_BATTLE_POINTS, FONT_NORMAL, 5, 2, sTextColorDark, gText_CurrentBattlePointsTitle);
    ConvertIntToDecimalStringN(gStringVar1, GetFrontierBattlePoints(), STR_CONV_MODE_LEFT_ALIGN, 4);
    PrintTextRightAligned(WINDOW_BATTLE_POINTS, FONT_NORMAL, 91, 15, sTextColorDark, gStringVar1);
    PutWindowTilemap(WINDOW_BATTLE_POINTS);
    CopyWindowToVram(WINDOW_BATTLE_POINTS, COPYWIN_FULL);
}

static void PrintAreaDescription(void)
{
    FillWindowPixelBuffer(WINDOW_DESCRIPTION, PIXEL_FILL(0));
    PrintText(WINDOW_DESCRIPTION, FONT_NORMAL, 4, 1, sTextColorWhite, sPassAreaDescriptions[sPass->area]);
    PutWindowTilemap(WINDOW_DESCRIPTION);
    CopyWindowToVram(WINDOW_DESCRIPTION, COPYWIN_FULL);
}

static u8 GetAreaUnderCursor(void)
{
    s16 x = sPass->cursorX - 5;
    s16 y = sPass->cursorY + 5;
    u8 i;

    for (i = AREA_NONE + 1; i < AREA_COUNT; i++)
    {
        if (x >= sPassAreas[i].left && x <= sPassAreas[i].right && y >= sPassAreas[i].top && y <= sPassAreas[i].bottom)
        {
            if (i >= AREA_FACILITY_SYMBOL && GetFrontierFacilitySymbolCount(i - AREA_FACILITY_SYMBOL) == 0)
                return AREA_NONE;
            return i;
        }
    }
    return AREA_NONE;
}

static void DrawArea(u8 area, bool8 highlighted)
{
    switch (area)
    {
    case AREA_MAP:
        CopyToBgTilemapBufferRect_ChangePalette(1, sPass->mapAndCardTilemap + highlighted * 168, 16, 3, 12, 7, 17);
        break;
    case AREA_CARD:
        CopyToBgTilemapBufferRect_ChangePalette(1, sPass->mapAndCardTilemap + 336 + highlighted * 168, 16, 10, 12, 7, 17);
        break;
    case AREA_RECORDS:
        CopyToBgTilemapBufferRect_ChangePalette(1, sPass->recordsTilemap + highlighted * 72, 2, 10, 12, 3, 17);
        break;
    case AREA_CANCEL:
        CopyToBgTilemapBufferRect_ChangePalette(1, highlighted ? sCancelHighlighted_Tilemap : sCancel_Tilemap, 21, 0, 9, 2, 17);
        break;
    default:
        return;
    }
    CopyBgTilemapBufferToVram(1);
}

static void UpdateArea(void)
{
    u8 area = GetAreaUnderCursor();

    if (area != sPass->area)
    {
        DrawArea(sPass->area, FALSE);
        DrawArea(area, TRUE);
        sPass->area = area;
        PrintAreaDescription();
    }
}

#define tScale data[0]
#define tSpeed data[1]

static void StartZoom(u8 taskId, s16 scale, s16 speed)
{
    if (IsGameSpeedFast())
        speed *= 2;
    gTasks[taskId].tScale = scale;
    gTasks[taskId].tSpeed = speed;
    gTasks[taskId].func = Task_PassZoom;
    sPass->scale = Q_8_8_inv(scale);
    if (sPass->openedArea == AREA_MAP)
        CopyToBgTilemapBufferRect_ChangePalette(2, sPass->zoomTilemap, 16, 3, 12, 7, 16);
    else
        CopyToBgTilemapBufferRect_ChangePalette(2, sPass->zoomTilemap + 84, 16, 10, 12, 7, 16);
    CopyBgTilemapBufferToVram(2);
    ShowBg(2);
    sPass->zooming = TRUE;
}

static void HideZoomingArea(void)
{
    HideBg(2);
    FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 32, 32);
    CopyBgTilemapBufferToVram(2);
    sPass->zooming = FALSE;
}

static void CreatePassSprites(void)
{
    u8 i, symbols, spriteId;

    LoadCompressedSpriteSheet(&sCursorSpriteSheet);
    LoadCompressedSpriteSheet(&sMedalsSpriteSheet);
    spriteId = CreateSprite(&sSpriteTemplate_Cursor, sPass->cursorX, sPass->cursorY, 0);
    sPass->cursorSprite = &gSprites[spriteId];
    sPass->cursorSprite->oam.priority = 0;

    for (i = 0; i < NUM_FRONTIER_FACILITIES; i++)
    {
        symbols = GetFrontierFacilitySymbolCount(i);
        if (symbols != 0)
        {
            struct SpriteTemplate template = sSpriteTemplate_Medal;
            const struct PassArea *area = &sPassAreas[AREA_FACILITY_SYMBOL + i];

            if (symbols > 1)
                template.paletteTag = TAG_MEDAL_GOLD;
            spriteId = CreateSprite(&template, area->left + 8, area->top + 6, 1);
            gSprites[spriteId].oam.priority = 2;
            StartSpriteAnim(&gSprites[spriteId], i);
        }
    }
}

// One step at a time, until it returns TRUE
static bool8 InitPassStep(void)
{
    u32 size;

    switch (sPass->state)
    {
    case 0:
        ResetScreen();
        break;
    case 1:
        ResetBgsAndClearDma3BusyFlags(FALSE);
        InitBgsFromTemplates(1, sPassBgTemplates, ARRAY_COUNT(sPassBgTemplates));
        SetBgTilemapBuffer(1, sPass->bg1Tilemap);
        SetBgTilemapBuffer(2, sPass->bg2Tilemap);
        InitWindows(sPassWindowTemplates);
        DeactivateAllTextPrinters();
        break;
    case 2:
        sPass->mapAndCardTilemap = MallocAndDecompress(sMapAndCard_Tilemap, &size);
        sPass->recordsTilemap = MallocAndDecompress(sRecords_Tilemap, &size);
        sPass->zoomTilemap = MallocAndDecompress(sMapAndCardZoom_Tilemap, &size);
        DecompressAndCopyTileDataToVram(1, sBg_Gfx, 0, 0, 0);
        DecompressAndCopyTileDataToVram(2, sMapAndCard_Gfx, 0, 0, 0);
        break;
    case 3:
        if (FreeTempTileDataBuffersIfPossible())
            return FALSE;
        LoadPalettes();
        CopyToBgTilemapBuffer(1, sBg_Tilemap, 0, 0);
        FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 32, 32);
        CopyBgTilemapBufferToVram(2);
        sPass->area = GetAreaUnderCursor();
        DrawArea(sPass->area, TRUE);
        CopyBgTilemapBufferToVram(1);
        break;
    case 4:
        PrintPassTitle(WINDOW_SYMBOLS, gText_SymbolsEarned);
        PrintPassTitle(WINDOW_RECORDS, gText_FrontierRecords);
        PrintBattlePoints();
        PrintAreaDescription();
        CreatePassSprites();
        break;
    case 5:
        if (IsDma3ManagerBusyWithBgCopy())
            return FALSE;
        sPass->state = 0;
        return TRUE;
    }
    sPass->state++;
    return FALSE;
}

static bool8 InitPass(void)
{
    u8 steps = GetMenuLoadSteps();

    while (steps-- != 0)
    {
        if (InitPassStep())
            return TRUE;
    }
    return FALSE;
}

static void CB2_InitFrontierPass(void)
{
    if (InitPass())
    {
        ShowScreen();
        CreateTask(Task_PassInput, 0);
        SetMainCallback2(CB2_FrontierPass);
    }
}

// Coming back from the map, the card or the records
void CB2_ReshowFrontierPass(void)
{
    if (InitPass())
    {
        HelpSystem_Disable(); // The card has its own help
        ShowScreen();
        if (sPass->openedArea == AREA_RECORDS)
        {
            sPass->openedArea = AREA_NONE;
            CreateTask(Task_PassInput, 0);
        }
        else
        {
            StartZoom(CreateTask(Task_PassZoom, 0), ZOOM_END, -ZOOM_SPEED);
        }
        SetMainCallback2(CB2_FrontierPass);
    }
}

static void ClosePass(void)
{
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    FreeAllWindowBuffers();
    UnsetBgTilemapBuffer(1);
    UnsetBgTilemapBuffer(2);
    FREE_AND_SET_NULL(sPass->mapAndCardTilemap);
    FREE_AND_SET_NULL(sPass->recordsTilemap);
    FREE_AND_SET_NULL(sPass->zoomTilemap);
}

static void OpenSelectedArea(void)
{
    ClosePass();
    if (sPass->openedArea == AREA_CARD)
    {
        HelpSystem_Enable();
        ShowPlayerTrainerCard(CB2_ReshowFrontierPass);
    }
    else
    {
        SetMainCallback2(CB2_InitFacilityList);
    }
}

static void Task_PassFadeOut(u8 taskId)
{
    MainCallback callback;

    if (gPaletteFade.active)
        return;

    if (sPass->openedArea != AREA_NONE)
    {
        OpenSelectedArea();
        return;
    }
    callback = sPass->callback;
    ClosePass();
    FREE_AND_SET_NULL(sPass);
    HelpSystem_Enable();
    SetMainCallback2(callback);
}

static void MovePassCursor(void)
{
    s16 speed = IsGameSpeedFast() ? 4 : 2;

    if (JOY_HELD(DPAD_UP))
        sPass->cursorY = max(sPass->cursorY - speed, CURSOR_MIN_Y);
    if (JOY_HELD(DPAD_DOWN))
        sPass->cursorY = min(sPass->cursorY + speed, CURSOR_MAX_Y);
    if (JOY_HELD(DPAD_LEFT))
        sPass->cursorX = max(sPass->cursorX - speed, CURSOR_MIN_X);
    if (JOY_HELD(DPAD_RIGHT))
        sPass->cursorX = min(sPass->cursorX + speed, CURSOR_MAX_X);
    sPass->cursorSprite->x = sPass->cursorX;
    sPass->cursorSprite->y = sPass->cursorY;
}

static void Task_PassInput(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    if (JOY_NEW(B_BUTTON) || (JOY_NEW(A_BUTTON) && sPass->area == AREA_CANCEL))
    {
        PlaySE(SE_PC_OFF);
        BeginNormalPaletteFade(PALETTES_ALL, GetMenuFadeDelay(), 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_PassFadeOut;
    }
    else if (JOY_NEW(A_BUTTON) && sPass->area == AREA_RECORDS)
    {
        PlaySE(SE_SELECT);
        sPass->openedArea = AREA_RECORDS;
        BeginNormalPaletteFade(PALETTES_ALL, GetMenuFadeDelay(), 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_PassFadeOut;
    }
    else if (JOY_NEW(A_BUTTON) && (sPass->area == AREA_MAP || sPass->area == AREA_CARD))
    {
        PlaySE(SE_SELECT);
        sPass->openedArea = sPass->area;
        StartZoom(taskId, ZOOM_START, ZOOM_SPEED);
        BeginNormalPaletteFade(PALETTES_ALL, GetMenuFadeDelay(), 0, 16, RGB_WHITE);
    }
    else if (JOY_HELD(DPAD_ANY))
    {
        MovePassCursor();
        UpdateArea();
    }
}

// Zooms in before opening the map or the card, and out after closing it
static void Task_PassZoom(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (tScale != (tSpeed > 0 ? ZOOM_END : ZOOM_START))
    {
        tScale += tSpeed;
        sPass->scale = Q_8_8_inv(tScale);
    }
    else if (!gPaletteFade.active)
    {
        if (tSpeed > 0)
        {
            OpenSelectedArea();
        }
        else
        {
            HideZoomingArea();
            sPass->openedArea = AREA_NONE;
            gTasks[taskId].func = Task_PassInput;
        }
    }
}

#undef tScale
#undef tSpeed

// The list of facilities, with either the map or the records

static u16 GetExtraRecord(u8 facility, u8 mode)
{
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;

    switch (facility)
    {
    case FRONTIER_FACILITY_DOME:
        return frontier->domeChampionships[mode];
    case FRONTIER_FACILITY_FACTORY:
        return frontier->factoryRentsCount[mode];
    default:
        return frontier->pikeTimesCleared;
    }
}

static void PrintRecord(u8 right, u8 y, const u8 *color, u16 number)
{
    ConvertIntToDecimalStringN(gStringVar1, number, STR_CONV_MODE_LEFT_ALIGN, 4);
    PrintTextRightAligned(LIST_WINDOW_RECORDS, FONT_NORMAL, right, y, color, gStringVar1);
}

static void PrintRecords(void)
{
    const struct BattleFrontier *frontier = &gSaveBlock2Ptr->frontier;
    u8 facility = sList->cursorPos;
    const struct RecordsText *texts = &sRecordsTexts[facility];
    bool8 anyActive = FALSE;
    u8 mode;

    FillWindowPixelBuffer(LIST_WINDOW_RECORDS, PIXEL_FILL(0));
    PrintTextRightAligned(LIST_WINDOW_RECORDS, FONT_SMALL, COLUMN_STREAK_RIGHT, 0, sTextColorBlue, gText_RecordsLatest);
    PrintTextRightAligned(LIST_WINDOW_RECORDS, FONT_SMALL, COLUMN_RECORD_RIGHT, 0, sTextColorBlue, gText_FrontierRecord);
    if (texts->extraColumn != NULL)
        PrintTextRightAligned(LIST_WINDOW_RECORDS, FONT_SMALL, COLUMN_EXTRA_RIGHT, 0, sTextColorBlue, texts->extraColumn);

    for (mode = 0; mode < FRONTIER_MODE_COUNT && texts->modes[mode] != NULL; mode++)
    {
        u8 y = 14 + mode * 14;
        const u8 *streakColor = sTextColorDark;

        if (IsFrontierWinStreakActive(facility, mode))
        {
            streakColor = sTextColorRed;
            anyActive = TRUE;
        }
        PrintText(LIST_WINDOW_RECORDS, FONT_NORMAL, 4, y, sTextColorDark, texts->modes[mode]);
        PrintRecord(COLUMN_STREAK_RIGHT, y, streakColor, frontier->winStreaks[facility][mode]);
        PrintRecord(COLUMN_RECORD_RIGHT, y, sTextColorDark, frontier->recordWinStreaks[facility][mode]);
        if (texts->extraColumn != NULL)
            PrintRecord(COLUMN_EXTRA_RIGHT, y, sTextColorDark, GetExtraRecord(facility, mode));
    }
    if (anyActive)
        PrintText(LIST_WINDOW_RECORDS, FONT_SMALL, 4, 58, sTextColorRed, gText_RecordsStreakGoesOn);
    CopyWindowToVram(LIST_WINDOW_RECORDS, COPYWIN_GFX);
}

static void PrintFacilityName(u8 facility)
{
    PrintText(LIST_WINDOW_NAMES, FONT_SMALL, 6, facility * 16 + 1,
              facility == sList->cursorPos ? sTextColorRed : sTextColorDark, sMapLandmarks[facility].name);
}

static void PrintSelectedFacility(void)
{
    const u8 *description = sMapLandmarks[sList->cursorPos].description;

    if (sPass->openedArea == AREA_RECORDS)
    {
        description = sRecordsTexts[sList->cursorPos].description;
        PrintRecords();
    }
    FillWindowPixelBuffer(LIST_WINDOW_DESCRIPTION, PIXEL_FILL(0));
    PrintText(LIST_WINDOW_DESCRIPTION, FONT_NORMAL, 4, 1, sTextColorDark, description);
    CopyWindowToVram(LIST_WINDOW_DESCRIPTION, COPYWIN_GFX);
}

static void PrintFacilityList(void)
{
    u8 i;

    FillWindowPixelBuffer(LIST_WINDOW_NAMES, PIXEL_FILL(0));
    for (i = 0; i < NUM_FRONTIER_FACILITIES; i++)
        PrintFacilityName(i);
    PutWindowTilemap(LIST_WINDOW_NAMES);
    PutWindowTilemap(LIST_WINDOW_DESCRIPTION);
    if (sPass->openedArea == AREA_RECORDS)
        PutWindowTilemap(LIST_WINDOW_RECORDS);
    CopyWindowToVram(LIST_WINDOW_NAMES, COPYWIN_GFX);
    PrintSelectedFacility();
    CopyBgTilemapBufferToVram(0);
}

static void CreateMapIndicator(void)
{
    u8 spriteId;

    LoadCompressedSpriteSheet(&sMapIndicatorSpriteSheet);
    spriteId = CreateSprite(&sSpriteTemplate_MapIndicator, 0, 0, 1);
    sList->mapIndicatorSprite = &gSprites[spriteId];
    sList->mapIndicatorSprite->oam.priority = 0;
}

static void UpdateMapIndicator(void)
{
    const struct MapLandmark *landmark = &sMapLandmarks[sList->cursorPos];

    sList->mapIndicatorSprite->x = landmark->x;
    sList->mapIndicatorSprite->y = landmark->y;
    StartSpriteAnim(sList->mapIndicatorSprite, landmark->indicator);
}

// Inside of a facility, the player is in its place on the map. Anywhere else, where they are or
// where they came in from outside
static bool8 GetPlayerHeadCoords(s16 *x, s16 *y)
{
    u8 mapNum = gSaveBlock1Ptr->location.mapNum;
    u8 i;

    if (mapNum != MAP_NUM(MAP_BATTLE_FRONTIER_OUTSIDE_WEST) && mapNum != MAP_NUM(MAP_BATTLE_FRONTIER_OUTSIDE_EAST))
    {
        for (i = 0; i < NUM_FRONTIER_FACILITIES; i++)
        {
            if (mapNum >= sMapLandmarks[i].firstMap && mapNum <= sMapLandmarks[i].lastMap
             && mapNum != MAP_NUM(MAP_BATTLE_FRONTIER_EXCHANGE_SERVICE_CORNER))
            {
                *x = sMapLandmarks[i].x;
                *y = sMapLandmarks[i].y;
                return TRUE;
            }
        }

        if (gSaveBlock1Ptr->escapeWarp.mapGroup != MAP_GROUP(MAP_BATTLE_FRONTIER_OUTSIDE_WEST))
            return FALSE;
        mapNum = gSaveBlock1Ptr->escapeWarp.mapNum;
        *x = gSaveBlock1Ptr->escapeWarp.x;
        *y = gSaveBlock1Ptr->escapeWarp.y;
    }
    else
    {
        *x = gSaveBlock1Ptr->pos.x;
        *y = gSaveBlock1Ptr->pos.y;
    }

    if (mapNum == MAP_NUM(MAP_BATTLE_FRONTIER_OUTSIDE_EAST))
        *x += EAST_MAP_X;
    *x += MAP_X;
    *y += MAP_Y;
    return TRUE;
}

static void CreatePlayerHead(void)
{
    u8 gender = gSaveBlock2Ptr->playerGender;
    u8 spriteId;
    s16 x, y;

    if (IsPlayerInFrontier() && GetPlayerHeadCoords(&x, &y))
    {
        LoadCompressedSpriteSheet(&sHeadSpriteSheets[gender]);
        LoadSpritePalette(&sHeadSpritePalettes[gender]);
        spriteId = CreateSprite(&sSpriteTemplate_PlayerHead, x, y, 0);
        gSprites[spriteId].oam.priority = 0;
    }
}

static void CreateListSprites(void)
{
    u8 spriteId;

    LoadCompressedSpriteSheet(&sCursorSpriteSheet);
    spriteId = CreateSprite(&sSpriteTemplate_Cursor, 155, 16, 2);
    sList->cursorSprite = &gSprites[spriteId];
    sList->cursorSprite->oam.priority = 0;
    sList->cursorSprite->hFlip = TRUE;
    StartSpriteAnim(sList->cursorSprite, 1);
    if (sPass->openedArea == AREA_MAP)
    {
        CreateMapIndicator();
        UpdateMapIndicator();
        CreatePlayerHead();
    }
}

static void CB2_InitFacilityList(void)
{
    switch (sPass->state)
    {
    case 0:
        sList = AllocZeroed(sizeof(*sList));
        ResetScreen();
        ResetBgsAndClearDma3BusyFlags(FALSE);
        InitBgsFromTemplates(0, sListBgTemplates, ARRAY_COUNT(sListBgTemplates));
        SetBgTilemapBuffer(1, sList->bg1Tilemap);
        InitWindows(sListWindowTemplates);
        DeactivateAllTextPrinters();
        DecompressAndCopyTileDataToVram(1, sFacilityList_Gfx, 0, 0, 0);
        break;
    case 1:
        if (FreeTempTileDataBuffersIfPossible())
            return;
        LoadPalettes();
        CopyToBgTilemapBuffer(1, sFacilityList_Tilemap, 0, 0);
        if (sPass->openedArea == AREA_RECORDS) // Without the map
            FillBgTilemapBufferRect_Palette0(1, TILE_LIST_BLANK, 1, 4, 18, 9);
        CopyBgTilemapBufferToVram(1);
        PrintFacilityList();
        CreateListSprites();
        break;
    case 2:
        if (IsDma3ManagerBusyWithBgCopy())
            return;
        sPass->state = 0;
        ShowScreen();
        CreateTask(Task_FacilityListInput, 0);
        SetMainCallback2(CB2_FrontierPass);
        return;
    }
    sPass->state++;
}

static void Task_FacilityListFadeOut(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    ResetTasks();
    ResetSpriteData();
    FreeAllSpritePalettes();
    FreeAllWindowBuffers();
    UnsetBgTilemapBuffer(1);
    FREE_AND_SET_NULL(sList);
    SetMainCallback2(CB2_ReshowFrontierPass);
}

static void Task_FacilityListMoveCursor(u8 taskId)
{
    s16 targetY = sList->cursorPos * 16 + 16;
    s16 speed = IsGameSpeedFast() ? 8 : 4;

    if (sList->cursorSprite->y < targetY)
        sList->cursorSprite->y += speed;
    else
        sList->cursorSprite->y -= speed;
    if (sList->cursorSprite->y == targetY)
        gTasks[taskId].func = Task_FacilityListInput;
}

static void SelectFacility(u8 taskId, s8 delta)
{
    u8 previousPos = sList->cursorPos;

    sList->cursorPos = (previousPos + NUM_FRONTIER_FACILITIES + delta) % NUM_FRONTIER_FACILITIES;
    PlaySE(SE_DEX_SCROLL);
    PrintFacilityName(previousPos);
    PrintFacilityName(sList->cursorPos);
    CopyWindowToVram(LIST_WINDOW_NAMES, COPYWIN_GFX);
    PrintSelectedFacility();
    if (sPass->openedArea == AREA_MAP)
        UpdateMapIndicator();
    // From one end to the other, the cursor jumps
    if (sList->cursorPos == previousPos + delta)
        gTasks[taskId].func = Task_FacilityListMoveCursor;
    else
        sList->cursorSprite->y = sList->cursorPos * 16 + 16;
}

static void Task_FacilityListInput(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_PC_OFF);
        BeginNormalPaletteFade(PALETTES_ALL, GetMenuFadeDelay(), 0, 16, GetOpenedAreaFadeColor());
        gTasks[taskId].func = Task_FacilityListFadeOut;
    }
    else if (JOY_REPT(DPAD_UP))
    {
        SelectFacility(taskId, -1);
    }
    else if (JOY_REPT(DPAD_DOWN))
    {
        SelectFacility(taskId, 1);
    }
}
