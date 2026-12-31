#include "global.h"
#include "gflib.h"
#include "battle_dome.h"
#include "battle_tower.h"
#include "data.h"
#include "decompress.h"
#include "help_system.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "scanline_effect.h"
#include "strings.h"
#include "task.h"
#include "trainer_pokemon_sprites.h"
#include "constants/moves.h"
#include "constants/songs.h"
#include "constants/trainers.h"

// The Battle Dome's tournament tree and info cards.
//
// The tree has a ball for each trainer and match. Choosing one opens its card, from which more
// cards can be seen: those of the matches a trainer has been in, or of the trainers in a match.
// Before a battle, the card of the player's opponent is also shown on its own.

#include "data/battle_frontier/dome_battle_styles.h"
#include "data/battle_frontier/dome_card_texts.h"

#define GFXTAG_BUTTONS 100

// In both screens
#define PALNUM_TEXT 15

// OBJ palettes, from the buttons' one. The trainers' are after the ones for the Pokémon icons
#define PALNUM_BALL         0
#define PALNUM_CLOSE_BUTTON 1
#define PALNUM_ARROW        2
#define PALNUM_LOSER        3
#define BUTTON_PALS_COUNT   4
#define PALNUM_TRAINERS     12

#define SIDE_LEFT  0
#define SIDE_RIGHT 1

#define NAMES_PER_SIDE   (DOME_TRAINERS_COUNT / 2)
#define NAME_HEIGHT      16
#define NAME_RIGHT_LIMIT 61 // For the names on the left
#define NAME_LEFT_LIMIT  3  // For the ones on the right

// The cursor is on a trainer (by position in the tree), on a match, or on the close button
#define CURSOR_MATCHES DOME_TRAINERS_COUNT
#define CURSOR_CLOSE   (CURSOR_MATCHES + DOME_MATCHES_COUNT)
#define BUTTONS_COUNT  (CURSOR_CLOSE + 1)

enum {
    SCREEN_TREE,
    SCREEN_PREVIOUS_TREE,
    SCREEN_ROUND_RESULTS, // The tree, without a cursor
    SCREEN_OPPONENT, // Only the card of the player's next opponent
};

enum {
    TREEWIN_NAMES_LEFT,
    TREEWIN_NAMES_RIGHT,
    TREEWIN_TITLE,
};

enum {
    CARDWIN_TRAINER_NAME,
    CARDWIN_MON_1,
    CARDWIN_MON_2,
    CARDWIN_MON_3,
    CARDWIN_DESCRIPTION,
    CARDWIN_MATCH_NAME,
    CARDWIN_LEFT_NAME,
    CARDWIN_RIGHT_NAME,
    CARDWIN_RESULT,
    CARDWINS_COUNT
};

// While one card slides out and another one slides in, each uses one of the slots
#define CARD_SLOTS_COUNT 2

// A trainer's card has one trainer and three Pokémon. A match's has twice as many
#define CARD_TRAINERS_COUNT 2
#define CARD_ICONS_COUNT    (CARD_TRAINERS_COUNT * FRONTIER_PARTY_SIZE)

enum {
    ARROW_UP,
    ARROW_DOWN,
    ARROW_LEFT,
    ARROW_RIGHT,
    ARROWS_COUNT
};

#define CARD_DISTANCE_X (DISPLAY_WIDTH + 16)
#define CARD_DISTANCE_Y DISPLAY_HEIGHT

struct Card
{
    bool8 isMatch;
    u8 id; // The match, or the trainer's seed
};

struct CardSlot
{
    s16 x;
    s16 y;
    u8 picSpriteIds[CARD_TRAINERS_COUNT];
    u8 iconSpriteIds[CARD_ICONS_COUNT];
};

struct DomeScreen
{
    u8 type;
    u8 cursor;
    u8 buttonSpriteIds[BUTTONS_COUNT];
    u16 *treeTilemap;

    // Cards
    bool8 openedMatch; // Or else a trainer
    u8 page; // Trainer: 0 is their card, and then come their matches. Match: 1, between its trainers
    u8 slot; // The one with the card that's shown
    u8 slideFrames;
    s16 slideX;
    s16 slideY;
    s16 cardBgX;
    s16 cardBgY;
    struct CardSlot slots[CARD_SLOTS_COUNT];
    u8 arrowSpriteIds[ARROWS_COUNT];
};

static void CB2_InitTree(void);
static void CB2_InitCard(void);
static void Task_Tree(u8 taskId);
static void Task_RoundResults(u8 taskId);
static void Task_Card(u8 taskId);

static EWRAM_DATA struct DomeScreen *sScreen = NULL;

static const u32 sTree_Gfx[]          = INCBIN_U32("graphics/battle_frontier/dome/tree.4bpp.lz");
static const u16 sTree_Pal[]          = INCBIN_U16("graphics/battle_frontier/dome/tree.gbapal");
static const u32 sTree_Tilemap[]      = INCBIN_U32("graphics/battle_frontier/dome/tree.bin.lz");
static const u32 sLine_Gfx[]          = INCBIN_U32("graphics/battle_frontier/dome/line.4bpp.lz");
static const u32 sLineDown_Tilemap[]  = INCBIN_U32("graphics/battle_frontier/dome/line_down.bin.lz");
static const u32 sLineUp_Tilemap[]    = INCBIN_U32("graphics/battle_frontier/dome/line_up.bin.lz");
static const u32 sCard_Gfx[]          = INCBIN_U32("graphics/battle_frontier/dome/info_card.4bpp.lz");
static const u32 sCard_Tilemap[]      = INCBIN_U32("graphics/battle_frontier/dome/info_card.bin.lz");
static const u32 sCardBg_Tilemap[]    = INCBIN_U32("graphics/battle_frontier/dome/info_card_bg.bin.lz");
static const u16 sMatchCardBg_Pal[]   = INCBIN_U16("graphics/battle_frontier/dome/match_card_bg.gbapal");
static const u16 sText_Pal[]          = INCBIN_U16("graphics/battle_frontier/dome/text.gbapal");
static const u32 sButtons_Gfx[]       = INCBIN_U32("graphics/battle_frontier/dome/buttons.4bpp.lz");
static const u16 sButtons_Pal[]       = INCBIN_U16("graphics/battle_frontier/dome/buttons.gbapal");

// The palette of the background behind the cards, which is orange if a match was chosen
#define PALNUM_CARD_BG 5

static const struct BgTemplate sTreeBgTemplates[] =
{
    { // Names
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 28,
        .priority = 0
    },
    { // Tree
        .bg = 1,
        .charBaseIndex = 1,
        .mapBaseIndex = 29,
        .priority = 1
    },
    { // The glow in the winners' lines, going down
        .bg = 2,
        .charBaseIndex = 2,
        .mapBaseIndex = 30,
        .priority = 2
    },
    { // The same, going up
        .bg = 3,
        .charBaseIndex = 2,
        .mapBaseIndex = 31,
        .priority = 2
    },
};

static const struct BgTemplate sCardBgTemplates[] =
{
    { // Text of the first slot
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 20,
        .screenSize = 3,
        .priority = 0
    },
    { // Text of the second slot
        .bg = 1,
        .charBaseIndex = 1,
        .mapBaseIndex = 24,
        .screenSize = 3,
        .priority = 0
    },
    { // Cards, several of each kind
        .bg = 2,
        .charBaseIndex = 2,
        .mapBaseIndex = 28,
        .screenSize = 3,
        .priority = 1
    },
    { // Behind them
        .bg = 3,
        .charBaseIndex = 2,
        .mapBaseIndex = 7,
        .priority = 1
    },
};

static const struct WindowTemplate sTreeWindowTemplates[] =
{
    [TREEWIN_NAMES_LEFT] =
    {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 3,
        .width = 8,
        .height = 16,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 16
    },
    [TREEWIN_NAMES_RIGHT] =
    {
        .bg = 0,
        .tilemapLeft = 22,
        .tilemapTop = 3,
        .width = 8,
        .height = 16,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 144
    },
    [TREEWIN_TITLE] =
    {
        .bg = 0,
        .tilemapLeft = 8,
        .tilemapTop = 1,
        .width = 14,
        .height = 2,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 272
    },
    DUMMY_WIN_TEMPLATE
};

#define CARD_WINDOW(bg_, left, top, width_, height_, tile) \
    {                                                      \
        .bg = bg_,                                         \
        .tilemapLeft = left,                               \
        .tilemapTop = top,                                 \
        .width = width_,                                   \
        .height = height_,                                 \
        .paletteNum = PALNUM_TEXT,                         \
        .baseBlock = tile                                  \
    }

#define CARD_SLOT_WINDOWS(slot)                                                                       \
    [(slot) * CARDWINS_COUNT + CARDWIN_TRAINER_NAME] = CARD_WINDOW(slot,  2,  2, 26, 2, 1),           \
    [(slot) * CARDWINS_COUNT + CARDWIN_MON_1]        = CARD_WINDOW(slot, 16,  5,  8, 2, 53),          \
    [(slot) * CARDWINS_COUNT + CARDWIN_MON_2]        = CARD_WINDOW(slot, 19,  7,  9, 3, 69),          \
    [(slot) * CARDWINS_COUNT + CARDWIN_MON_3]        = CARD_WINDOW(slot, 16, 10,  8, 2, 96),          \
    [(slot) * CARDWINS_COUNT + CARDWIN_DESCRIPTION]  = CARD_WINDOW(slot,  2, 12, 26, 7, 112),         \
    [(slot) * CARDWINS_COUNT + CARDWIN_MATCH_NAME]   = CARD_WINDOW(slot,  5,  2, 23, 2, 294),         \
    [(slot) * CARDWINS_COUNT + CARDWIN_LEFT_NAME]    = CARD_WINDOW(slot,  2,  5,  8, 2, 340),         \
    [(slot) * CARDWINS_COUNT + CARDWIN_RIGHT_NAME]   = CARD_WINDOW(slot, 20,  5,  8, 2, 356),         \
    [(slot) * CARDWINS_COUNT + CARDWIN_RESULT]       = CARD_WINDOW(slot,  2, 16, 26, 2, 372)

// Each slot's are in the BG with its number
static const struct WindowTemplate sCardWindowTemplates[] =
{
    CARD_SLOT_WINDOWS(0),
    CARD_SLOT_WINDOWS(1),
    DUMMY_WIN_TEMPLATE
};

static const u8 sTextColor_Normal[]     = {TEXT_COLOR_TRANSPARENT, TEXT_DYNAMIC_COLOR_5, TEXT_DYNAMIC_COLOR_4};
static const u8 sTextColor_Eliminated[] = {TEXT_COLOR_TRANSPARENT, TEXT_DYNAMIC_COLOR_2, TEXT_DYNAMIC_COLOR_4};
static const u8 sTextColor_Player[]     = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_LIGHT_GRAY, TEXT_COLOR_RED};

static const struct CompressedSpriteSheet sButtonsSpriteSheet = {sButtons_Gfx, 0x600, GFXTAG_BUTTONS};

static const struct OamData sOam_Ball =
{
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .paletteNum = PALNUM_BALL
};

static const struct OamData sOam_CloseButton =
{
    .shape = SPRITE_SHAPE(32x16),
    .size = SPRITE_SIZE(32x16),
    .paletteNum = PALNUM_CLOSE_BUTTON
};

static const struct OamData sOam_VerticalArrow =
{
    .shape = SPRITE_SHAPE(16x8),
    .size = SPRITE_SIZE(16x8),
    .paletteNum = PALNUM_ARROW
};

static const struct OamData sOam_HorizontalArrow =
{
    .shape = SPRITE_SHAPE(8x16),
    .size = SPRITE_SIZE(8x16),
    .paletteNum = PALNUM_ARROW
};

// The buttons' second animation is for when the cursor is on them
static const union AnimCmd sAnim_Ball[]           = {ANIMCMD_FRAME(20, 1), ANIMCMD_END};
static const union AnimCmd sAnim_BallSelected[]   = {ANIMCMD_FRAME(24, 1), ANIMCMD_END};
static const union AnimCmd sAnim_Cancel[]         = {ANIMCMD_FRAME(8, 1), ANIMCMD_END};
static const union AnimCmd sAnim_CancelSelected[] = {ANIMCMD_FRAME(0, 1), ANIMCMD_END};
static const union AnimCmd sAnim_Exit[]           = {ANIMCMD_FRAME(40, 1), ANIMCMD_END};
static const union AnimCmd sAnim_ExitSelected[]   = {ANIMCMD_FRAME(32, 1), ANIMCMD_END};
static const union AnimCmd sAnim_ArrowUp[]        = {ANIMCMD_FRAME(18, 1), ANIMCMD_END};
static const union AnimCmd sAnim_ArrowDown[]      = {ANIMCMD_FRAME(18, 1, .vFlip = TRUE), ANIMCMD_END};
static const union AnimCmd sAnim_ArrowLeft[]      = {ANIMCMD_FRAME(16, 1, .hFlip = TRUE), ANIMCMD_END};
static const union AnimCmd sAnim_ArrowRight[]     = {ANIMCMD_FRAME(16, 1), ANIMCMD_END};

static const union AnimCmd *const sAnims_Ball[]            = {sAnim_Ball, sAnim_BallSelected};
static const union AnimCmd *const sAnims_Cancel[]          = {sAnim_Cancel, sAnim_CancelSelected};
static const union AnimCmd *const sAnims_Exit[]            = {sAnim_Exit, sAnim_ExitSelected};
static const union AnimCmd *const sAnims_VerticalArrow[]   = {sAnim_ArrowUp, sAnim_ArrowDown};
static const union AnimCmd *const sAnims_HorizontalArrow[] = {sAnim_ArrowLeft, sAnim_ArrowRight};

#define BUTTON_TEMPLATE(oam_, anims_)               \
    {                                               \
        .tileTag = GFXTAG_BUTTONS,                  \
        .paletteTag = TAG_NONE,                     \
        .oam = oam_,                                \
        .anims = anims_,                            \
        .images = NULL,                             \
        .affineAnims = gDummySpriteAffineAnimTable, \
        .callback = SpriteCallbackDummy             \
    }

static const struct SpriteTemplate sSpriteTemplate_Ball            = BUTTON_TEMPLATE(&sOam_Ball, sAnims_Ball);
static const struct SpriteTemplate sSpriteTemplate_Cancel          = BUTTON_TEMPLATE(&sOam_CloseButton, sAnims_Cancel);
static const struct SpriteTemplate sSpriteTemplate_Exit            = BUTTON_TEMPLATE(&sOam_CloseButton, sAnims_Exit);
static const struct SpriteTemplate sSpriteTemplate_VerticalArrow   = BUTTON_TEMPLATE(&sOam_VerticalArrow, sAnims_VerticalArrow);
static const struct SpriteTemplate sSpriteTemplate_HorizontalArrow = BUTTON_TEMPLATE(&sOam_HorizontalArrow, sAnims_HorizontalArrow);

static const struct Coords16 sMatchBallCoords[DOME_MATCHES_COUNT] =
{
    { 87,  41}, // Round 1
    { 87,  73},
    { 87, 105},
    { 87, 137},
    {153,  41},
    {153,  73},
    {153, 105},
    {153, 137},
    { 95,  57}, // Round 2
    { 95, 121},
    {145,  57},
    {145, 121},
    {103,  89}, // Semifinals
    {137,  89},
    {120,  89}, // Final
};

static const struct Coords16 sArrowCoords[ARROWS_COUNT] =
{
    [ARROW_UP]    = {120,   4},
    [ARROW_DOWN]  = {120, 156},
    [ARROW_LEFT]  = {  6,  80},
    [ARROW_RIGHT] = {234,  80},
};

static const struct Coords16 sTrainerCardPicCoords = {48, 64};
static const struct Coords16 sTrainerCardIconCoords[FRONTIER_PARTY_SIZE] = {{104, 38}, {136, 62}, {104, 78}};
static const u8 sTrainerCardSpeciesX[FRONTIER_PARTY_SIZE] = {0, 7, 0};
static const u8 sTrainerCardSpeciesY[FRONTIER_PARTY_SIZE] = {0, 4, 0};

static const u8 sMatchCardPicX[CARD_TRAINERS_COUNT] = {48, 192};
static const u8 sMatchCardIconX[CARD_TRAINERS_COUNT] = {96, 144};
#define MATCH_CARD_PIC_Y     88
#define MATCH_CARD_ICON_Y(i) (56 + 24 * (i))

// Tiles of the lines in the tree that the winners' go through, on each side
#define LINE_TILE(tile) ((6 << 12) | (tile))

static const u16 sLine_Horizontal[]       = {LINE_TILE(0x21), LINE_TILE(0x21)};
static const u16 sLine_Corner[]           = {LINE_TILE(0x23), LINE_TILE(0x25)};
static const u16 sLine_Vertical[]         = {LINE_TILE(0x27), LINE_TILE(0x29)};
static const u16 sLine_HorizontalBottom[] = {LINE_TILE(0x2B), LINE_TILE(0x2B)};
static const u16 sLine_CornerHalf[]       = {LINE_TILE(0x43), LINE_TILE(0x45)}; // The vertical part isn't lit
static const u16 sLine_VerticalHalf[]     = {LINE_TILE(0x47), LINE_TILE(0x49)}; // Only lit in the upper part

// The ones over the logo in the middle, from the top or from the outside
static const u16 sLine_LogoVertical[][2]   = {{LINE_TILE(0x30), LINE_TILE(0x35)}, {LINE_TILE(0x31), LINE_TILE(0x36)},
                                              {LINE_TILE(0x32), LINE_TILE(0x37)}, {LINE_TILE(0x33), LINE_TILE(0x38)}};
static const u16 sLine_LogoVerticalHalf[]  = {LINE_TILE(0x3B), LINE_TILE(0x3C)};
static const u16 sLine_LogoHorizontal[][2] = {{LINE_TILE(0x2C), LINE_TILE(0x2F)}, {LINE_TILE(0x2D), LINE_TILE(0x2E)}};

// BG3 covers the tree from the middle of the screen
#define TREE_BG3_FRONT_LINE 91
#define TREE_BG3CNT(priority) (BGCNT_PRIORITY(priority) | BGCNT_SCREENBASE(31) | BGCNT_16COLOR | BGCNT_CHARBASE(2) | BGCNT_TXT256x256)

static const struct ScanlineEffectParams sTreeScanlineEffectParams =
{
    .dmaDest = &REG_BG3CNT,
    .dmaControl = SCANLINE_EFFECT_DMACNT_16BIT,
    .initState = 1,
};

static void OpenDomeScreen(u8 type, void (*initCallback)(void))
{
    CleanupOverworldWindowsAndTilemaps();
    HelpSystem_Disable();
    sScreen = AllocZeroed(sizeof(*sScreen));
    sScreen->type = type;
    SetMainCallback2(initCallback);
}

void ShowDomeOpponentInfo(void)
{
    OpenDomeScreen(SCREEN_OPPONENT, CB2_InitCard);
}

void ShowDomeTournamentTree(void)
{
    OpenDomeScreen(SCREEN_TREE, CB2_InitTree);
}

void ShowDomePreviousTree(void)
{
    OpenDomeScreen(SCREEN_PREVIOUS_TREE, CB2_InitTree);
}

// Of the round that has just ended
void ShowDomeRoundResults(void)
{
    OpenDomeScreen(SCREEN_ROUND_RESULTS, CB2_InitTree);
}

static void CB2_DomeScreen(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

// Of either the tree or the card that's on screen, to show the other one or to leave
static void CloseDomeScreen(void)
{
    SetVBlankCallback(NULL);
    SetHBlankCallback(NULL);
    DisableInterrupts(INTR_FLAG_HBLANK);
    ScanlineEffect_Stop();
    FreeAllWindowBuffers();
    TRY_FREE_AND_SET_NULL(sScreen->treeTilemap);
    gMain.state = 0;
}

static void ExitDomeScreen(void)
{
    CloseDomeScreen();
    FREE_AND_SET_NULL(sScreen);
    HelpSystem_Enable();
    SetMainCallback2(CB2_ReturnToFieldContinueScript);
}

// What both screens have in common
static void InitGraphics(const struct BgTemplate *bgTemplates, const struct WindowTemplate *windowTemplates)
{
    s32 i;

    SetVBlankCallback(NULL);
    SetHBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    CpuFill32(0, (void *)VRAM, VRAM_SIZE);
    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, bgTemplates, 4);
    InitWindows(windowTemplates);
    for (i = 0; windowTemplates[i].bg != 0xFF; i++)
        FillWindowPixelBuffer(i, PIXEL_FILL(0));
    DeactivateAllTextPrinters();

    for (i = 0; i < 4; i++)
    {
        ChangeBgX(i, 0, BG_COORD_SET);
        ChangeBgY(i, 0, BG_COORD_SET);
    }
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WIN01_CLR);

    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = BUTTON_PALS_COUNT;
    ResetAllPicSprites();
    LoadCompressedSpriteSheet(&sButtonsSpriteSheet);
}

static void LoadPalettes(void)
{
    LoadPalette(sTree_Pal, BG_PLTT_ID(0), sizeof(sTree_Pal));
    LoadPalette(sText_Pal, BG_PLTT_ID(PALNUM_TEXT), sizeof(sText_Pal));
    LoadPalette(sButtons_Pal, OBJ_PLTT_ID(0), BUTTON_PALS_COUNT * PLTT_SIZE_4BPP);
}

static void ShowDomeScreen(u32 dispCnt, void (*vblankCallback)(void))
{
    s32 i;

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | dispCnt);
    for (i = 0; i < 4; i++)
        ShowBg(i);
    CpuFill32(0, gPlttBufferFaded, PLTT_SIZE);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(vblankCallback);
    SetMainCallback2(CB2_DomeScreen);
}

static void PrintText(u8 windowId, u8 x, u8 y, u8 letterSpacing, const u8 *color, const u8 *str)
{
    AddTextPrinterParameterized4(windowId, FONT_NORMAL, x, y, letterSpacing, 0, color, TEXT_SKIP_DRAW, str);
}

static void PrintCenteredText(u8 windowId, u8 y, u8 letterSpacing, const u8 *str)
{
    s32 windowWidth = GetWindowAttribute(windowId, WINDOW_WIDTH) * 8;

    PrintText(windowId, (windowWidth - GetStringWidth(FONT_NORMAL, str, letterSpacing)) / 2, y, letterSpacing, sTextColor_Normal, str);
}

// The tree

static bool8 IsTournamentInProgress(void)
{
    return sScreen->type != SCREEN_PREVIOUS_TREE;
}

// How many rounds' matches are known. The next round's are too, if there is one
static u8 GetKnownRounds(void)
{
    if (!IsTournamentInProgress())
        return DOME_ROUNDS_COUNT;
    return min(gSaveBlock2Ptr->frontier.curChallengeBattleNum + 1, DOME_ROUNDS_COUNT);
}

static void SetTreeTile(const u16 *tiles, u8 side, u8 x, u8 y)
{
    if (side == SIDE_RIGHT)
        x = 29 - x;
    sScreen->treeTilemap[y * 32 + x] = tiles[side];
}

// Lights up the way of a trainer through the tree. The coordinates are the ones for the left
// side, and the right one mirrors it
static void DrawWinnerLine(u8 seed, u8 roundsWon)
{
    u8 position = GetDomePosition(seed);
    u8 side = position / NAMES_PER_SIDE;
    u8 row = position % NAMES_PER_SIDE;
    u8 match = row / 2;    // Of the side in round 1
    u8 matchHalf = row / 4; // The same in round 2
    u8 y, i;

    if (roundsWon == 0)
        return;

    y = 5 + match * 4;
    if (row % 2 == 0)
    {
        SetTreeTile(sLine_Horizontal, side, 9, y - 1);
        SetTreeTile(sLine_Corner, side, 10, y - 1);
        SetTreeTile(sLine_VerticalHalf, side, 10, y);
    }
    else
    {
        const u16 *horizontal = (row == NAMES_PER_SIDE - 1) ? sLine_HorizontalBottom : sLine_Horizontal;

        SetTreeTile(horizontal, side, 9, y + 1);
        SetTreeTile(horizontal, side, 10, y + 1);
        SetTreeTile(sLine_Vertical, side, 10, y);
    }
    if (match % 2 == 1)
        SetTreeTile(sLine_Horizontal, side, 11, y);
    else
        SetTreeTile(roundsWon > 1 ? sLine_Corner : sLine_CornerHalf, side, 11, y);

    if (roundsWon == 1)
        return;

    y = 7 + matchHalf * 8;
    if (match % 2 == 0)
    {
        SetTreeTile(sLine_Vertical, side, 11, y - 1);
        SetTreeTile(sLine_VerticalHalf, side, 11, y);
    }
    else
    {
        SetTreeTile(sLine_Vertical, side, 11, y + 1);
        SetTreeTile(sLine_Vertical, side, 11, y);
    }
    if (matchHalf == 1)
        SetTreeTile(sLine_Horizontal, side, 12, y);
    else
        SetTreeTile(roundsWon > 2 ? sLine_Corner : sLine_CornerHalf, side, 12, y);

    if (roundsWon == 2)
        return;

    if (matchHalf == 0)
    {
        for (i = 0; i < 3; i++)
            SetTreeTile(sLine_Vertical, side, 12, 8 + i);
        SetTreeTile(sLine_LogoVerticalHalf, side, 12, 11);
    }
    else
    {
        for (i = 0; i < ARRAY_COUNT(sLine_LogoVertical); i++)
            SetTreeTile(sLine_LogoVertical[i], side, 12, 11 + i);
    }

    if (roundsWon == 3)
        return;

    for (i = 0; i < ARRAY_COUNT(sLine_LogoHorizontal); i++)
        SetTreeTile(sLine_LogoHorizontal[i], side, 13 + i, 11);
}

// As it was after some of the rounds
static void DrawTrainersInTree(u8 rounds)
{
    u8 seed;

    for (seed = 0; seed < DOME_TRAINERS_COUNT; seed++)
    {
        u8 position = GetDomePosition(seed);
        u8 windowId = TREEWIN_NAMES_LEFT + position / NAMES_PER_SIDE;
        u8 roundsWon = GetDomeRoundsWon(seed);
        const u8 *color = sTextColor_Normal;
        u8 x = NAME_LEFT_LIMIT;

        if (GetDomeTrainerId(seed) == TRAINER_PLAYER)
            color = sTextColor_Player;
        else if (roundsWon < rounds)
            color = sTextColor_Eliminated;

        CopyDomeTrainerName(gStringVar1, seed);
        if (windowId == TREEWIN_NAMES_LEFT)
            x = NAME_RIGHT_LIMIT - GetStringWidth(FONT_NORMAL, gStringVar1, 1);
        PrintText(windowId, x, (position % NAMES_PER_SIDE) * NAME_HEIGHT, 1, color, gStringVar1);
        DrawWinnerLine(seed, min(roundsWon, rounds));
    }
    CopyWindowToVram(TREEWIN_NAMES_LEFT, COPYWIN_GFX);
    CopyWindowToVram(TREEWIN_NAMES_RIGHT, COPYWIN_GFX);
    CopyBgTilemapBufferToVram(1);
}

static void HighlightButton(bool8 highlight)
{
    StartSpriteAnim(&gSprites[sScreen->buttonSpriteIds[sScreen->cursor]], highlight);
}

static void CreateTreeButtons(void)
{
    u8 i;

    for (i = 0; i < DOME_TRAINERS_COUNT; i++)
        sScreen->buttonSpriteIds[i] = CreateSprite(&sSpriteTemplate_Ball,
                                                   i < NAMES_PER_SIDE ? 68 : 172,
                                                   33 + (i % NAMES_PER_SIDE) * NAME_HEIGHT, 0);
    for (i = 0; i < DOME_MATCHES_COUNT; i++)
        sScreen->buttonSpriteIds[CURSOR_MATCHES + i] = CreateSprite(&sSpriteTemplate_Ball,
                                                                    sMatchBallCoords[i].x, sMatchBallCoords[i].y, 0);
    sScreen->buttonSpriteIds[CURSOR_CLOSE] = CreateSprite(IsTournamentInProgress() ? &sSpriteTemplate_Cancel : &sSpriteTemplate_Exit,
                                                          218, 12, 0);
    HighlightButton(TRUE);
}

static void VBlankCB_Tree(void)
{
    ChangeBgY(2, 0x80, BG_COORD_SUB);
    ChangeBgY(3, 0x80, BG_COORD_ADD);
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
    ScanlineEffect_InitHBlankDmaTransfer();
}

#define TREE_WIN_ALL    (WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN0_CLR | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ | WININ_WIN1_CLR)
#define TREE_WIN_NO_BG2 (TREE_WIN_ALL & ~(WININ_WIN0_BG2 | WININ_WIN1_BG2))
#define TREE_WIN_NO_BG3 (TREE_WIN_ALL & ~(WININ_WIN0_BG3 | WININ_WIN1_BG3))
#define TREE_WIN_NONE   0
#define TREE_WIN_ROUND1 ((WIN_RANGE(152, 155) << 16) | WIN_RANGE(85, 88))
#define TREE_WIN_ROUND2 ((WIN_RANGE(144, 152) << 16) | WIN_RANGE(88, 96))

// Where the vertical lines go up, the glow that goes down is hidden, and the other way around
static void HBlankCB_Tree(void)
{
    u16 line = REG_VCOUNT;
    u32 visible = TREE_WIN_NO_BG2;
    u32 windows = TREE_WIN_NONE;

    if (line >= 42 && line < 50)
        windows = TREE_WIN_ROUND1;
    else if (line >= 58 && line < 75)
        windows = TREE_WIN_ROUND2;
    else if (line >= 75 && line < 82)
        windows = TREE_WIN_ROUND1;
    else if (line >= 95)
    {
        visible = TREE_WIN_NO_BG3;
        if (line < 103)
            windows = TREE_WIN_ROUND1;
        else if (line < 119)
            windows = TREE_WIN_ROUND2;
        else if (line >= 127 && line < 135)
            windows = TREE_WIN_ROUND1;
    }
    REG_WININ = visible;
    *(vu32 *)REG_ADDR_WIN0H = windows;
}

static void CB2_InitTree(void)
{
    s32 i;

    switch (gMain.state)
    {
    case 0:
        InitGraphics(sTreeBgTemplates, sTreeWindowTemplates);
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(0, DISPLAY_HEIGHT - 1));
        SetGpuReg(REG_OFFSET_WIN1V, WIN_RANGE(0, DISPLAY_HEIGHT - 1));
        ChangeBgY(3, 11 << 8, BG_COORD_SET);
        break;
    case 1:
        LZ77UnCompVram(sTree_Gfx, BG_CHAR_ADDR(1));
        LZ77UnCompVram(sLine_Gfx, BG_CHAR_ADDR(2));
        LZ77UnCompVram(sLineDown_Tilemap, BG_SCREEN_ADDR(30));
        LZ77UnCompVram(sLineUp_Tilemap, BG_SCREEN_ADDR(31));
        LoadPalettes();
        break;
    case 2:
        sScreen->treeTilemap = Alloc(BG_SCREEN_SIZE);
        LZ77UnCompWram(sTree_Tilemap, sScreen->treeTilemap);
        SetBgTilemapBuffer(1, sScreen->treeTilemap);
        PrintCenteredText(TREEWIN_TITLE, 1, 1, sText_BattleTourney);
        for (i = 0; i <= TREEWIN_TITLE; i++)
        {
            PutWindowTilemap(i);
            CopyWindowToVram(i, COPYWIN_FULL);
        }
        // The round's results are added after the fade
        DrawTrainersInTree(GetKnownRounds() - (IsTournamentInProgress() ? 1 : 0) - (sScreen->type == SCREEN_ROUND_RESULTS));
        break;
    case 3:
        ScanlineEffect_Clear();
        for (i = 0; i < DISPLAY_HEIGHT; i++)
            gScanlineEffectRegBuffers[0][i] = gScanlineEffectRegBuffers[1][i] = TREE_BG3CNT(i < TREE_BG3_FRONT_LINE ? 2 : 1);
        ScanlineEffect_SetParams(sTreeScanlineEffectParams);
        if (sScreen->type != SCREEN_ROUND_RESULTS)
        {
            CreateTreeButtons();
            CreateTask(Task_Tree, 0);
        }
        else
        {
            CreateTask(Task_RoundResults, 0);
        }
        SetHBlankCallback(HBlankCB_Tree);
        EnableInterrupts(INTR_FLAG_HBLANK);
        ShowDomeScreen(DISPCNT_WIN0_ON | DISPCNT_WIN1_ON, VBlankCB_Tree);
        return;
    }
    gMain.state++;
}

// Where the cursor goes from a match when moving away from the side of the tree
static u8 GetNextMatchToTheMiddle(u8 match, u8 round, u8 side)
{
    u8 inSide = match - GetFirstDomeMatchOfRound(round) - side * (4 >> round);

    if (round + 1 < GetKnownRounds())
    {
        if (round + 1 == DOME_FINAL)
            return GetFirstDomeMatchOfRound(DOME_FINAL);
        return GetFirstDomeMatchOfRound(round + 1) + side * (2 >> round) + inSide / 2;
    }
    // The last known round, so to the other side
    return GetFirstDomeMatchOfRound(round) + (side ^ 1) * (4 >> round) + inSide;
}

static u8 GetNextCursor(u8 cursor, u16 key)
{
    bool8 toTheRight = (key == DPAD_RIGHT);
    u8 match, round, side, first, count;

    if (cursor == CURSOR_CLOSE)
    {
        if (key == DPAD_RIGHT)
            return 0;
        return key == DPAD_UP ? DOME_TRAINERS_COUNT - 1 : NAMES_PER_SIDE;
    }

    if (cursor < CURSOR_MATCHES)
    {
        side = cursor / NAMES_PER_SIDE;
        switch (key)
        {
        case DPAD_UP:
            if (cursor == NAMES_PER_SIDE)
                return CURSOR_CLOSE;
            return cursor == 0 ? NAMES_PER_SIDE - 1 : cursor - 1;
        case DPAD_DOWN:
            if (cursor == DOME_TRAINERS_COUNT - 1)
                return CURSOR_CLOSE;
            return cursor == NAMES_PER_SIDE - 1 ? 0 : cursor + 1;
        }
        // To the middle
        if (toTheRight == (side == SIDE_LEFT))
            return CURSOR_MATCHES + cursor / 2;
        if (cursor == NAMES_PER_SIDE)
            return CURSOR_CLOSE;
        return side == SIDE_LEFT ? cursor + NAMES_PER_SIDE : cursor - NAMES_PER_SIDE;
    }

    match = cursor - CURSOR_MATCHES;
    round = GetDomeMatchRound(match);
    first = GetFirstDomeMatchOfRound(round);
    if (round == DOME_FINAL)
    {
        if (key == DPAD_UP || key == DPAD_DOWN)
            return cursor;
        return CURSOR_MATCHES + GetFirstDomeMatchOfRound(DOME_SEMIFINAL) + (toTheRight ? SIDE_RIGHT : SIDE_LEFT);
    }

    count = 4 >> round; // In each side
    side = (match - first) / count;
    first += side * count;
    if (key == DPAD_UP)
        return CURSOR_MATCHES + (match == first ? first + count - 1 : match - 1);
    if (key == DPAD_DOWN)
        return CURSOR_MATCHES + (match == first + count - 1 ? first : match + 1);

    if (toTheRight == (side == SIDE_LEFT))
        return CURSOR_MATCHES + GetNextMatchToTheMiddle(match, round, side);

    // To the side, which has twice as many
    if (round == DOME_ROUND1)
        return side * NAMES_PER_SIDE + (match - first) * 2;
    return CURSOR_MATCHES + GetFirstDomeMatchOfRound(round - 1) + side * (count * 2) + (match - first) * 2;
}

// Every task here uses data[0] as its state
#define tState data[0]
#define tDelay data[1]

enum {
    STATE_FADE_IN,
    STATE_INPUT,
    STATE_SLIDE, // Only cards
    STATE_OPEN_CARD,
    STATE_EXIT,
};

static void FadeOutTo(u8 taskId, u8 state)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].tState = state;
}

static void Task_Tree(u8 taskId)
{
    u16 key;

    switch (gTasks[taskId].tState)
    {
    case STATE_FADE_IN:
        if (!gPaletteFade.active)
            gTasks[taskId].tState = STATE_INPUT;
        break;
    case STATE_INPUT:
        if (JOY_NEW(B_BUTTON) || (JOY_NEW(A_BUTTON) && sScreen->cursor == CURSOR_CLOSE))
        {
            PlaySE(SE_SELECT);
            FadeOutTo(taskId, STATE_EXIT);
            break;
        }
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            FadeOutTo(taskId, STATE_OPEN_CARD);
            break;
        }
        key = gMain.newAndRepeatedKeys & DPAD_ANY;
        if (key == DPAD_UP || key == DPAD_DOWN || key == DPAD_LEFT || key == DPAD_RIGHT)
        {
            u8 cursor = GetNextCursor(sScreen->cursor, key);

            if (cursor != sScreen->cursor)
            {
                PlaySE(SE_SELECT);
                HighlightButton(FALSE);
                sScreen->cursor = cursor;
                HighlightButton(TRUE);
            }
        }
        break;
    case STATE_OPEN_CARD:
        if (!gPaletteFade.active)
        {
            sScreen->openedMatch = (sScreen->cursor >= CURSOR_MATCHES);
            sScreen->page = sScreen->openedMatch;
            CloseDomeScreen();
            SetMainCallback2(CB2_InitCard);
        }
        break;
    case STATE_EXIT:
        if (!gPaletteFade.active)
            ExitDomeScreen();
        break;
    }
}

static void Task_RoundResults(u8 taskId)
{
    switch (gTasks[taskId].tState)
    {
    case STATE_FADE_IN:
        if (!gPaletteFade.active)
        {
            DrawTrainersInTree(gSaveBlock2Ptr->frontier.curChallengeBattleNum);
            gTasks[taskId].tDelay = 32;
            gTasks[taskId].tState = STATE_INPUT;
        }
        break;
    case STATE_INPUT:
        if (gTasks[taskId].tDelay != 0)
            gTasks[taskId].tDelay--;
        else if (JOY_NEW(A_BUTTON | B_BUTTON))
            FadeOutTo(taskId, STATE_EXIT);
        break;
    case STATE_EXIT:
        if (!gPaletteFade.active)
            ExitDomeScreen();
        break;
    }
}

// The cards

static u8 GetPagesCount(u8 seed)
{
    // The matches they won, and the one they lost or have next
    return 1 + min(GetDomeRoundsWon(seed) + 1, DOME_ROUNDS_COUNT);
}

static struct Card GetShownCard(void)
{
    struct Card card;
    u8 seeds[2];

    if (sScreen->type == SCREEN_OPPONENT)
    {
        GetDomeMatchSeeds(GetDomeMatchOfTrainer(GetDomePlayerSeed(), gSaveBlock2Ptr->frontier.curChallengeBattleNum), seeds);
        card.isMatch = FALSE;
        card.id = (seeds[0] == GetDomePlayerSeed()) ? seeds[1] : seeds[0];
    }
    else if (!sScreen->openedMatch)
    {
        u8 seed = GetDomeSeedAtPosition(sScreen->cursor);

        card.isMatch = (sScreen->page != 0);
        card.id = card.isMatch ? GetDomeMatchOfTrainer(seed, sScreen->page - 1) : seed;
    }
    else
    {
        card.isMatch = (sScreen->page == 1);
        card.id = sScreen->cursor - CURSOR_MATCHES;
        if (!card.isMatch)
        {
            GetDomeMatchSeeds(card.id, seeds);
            card.id = seeds[sScreen->page / 2];
        }
    }
    return card;
}

static u8 GetSlotWindowId(u8 cardWindow)
{
    return sScreen->slot * CARDWINS_COUNT + cardWindow;
}

static void ShowCardWindow(u8 cardWindow)
{
    PutWindowTilemap(GetSlotWindowId(cardWindow));
    CopyWindowToVram(GetSlotWindowId(cardWindow), COPYWIN_FULL);
}

static void SpriteCB_CardMonIcon(struct Sprite *sprite)
{
    UpdateMonIconFrame(sprite);
}

static void AddTrainerToCard(u8 seed, u8 index, s16 picX, s16 picY, bool8 lost)
{
    struct CardSlot *slot = &sScreen->slots[sScreen->slot];
    u16 trainerId = GetDomeTrainerId(seed);
    u16 picId;

    if (trainerId == TRAINER_PLAYER)
        picId = PlayerGenderToFrontTrainerPicId(gSaveBlock2Ptr->playerGender, TRUE);
    else
        picId = GetFrontierTrainerFrontSpriteId(trainerId);
    slot->picSpriteIds[index] = CreateTrainerPicSprite(picId, TRUE, picX, picY,
                                                       PALNUM_TRAINERS + sScreen->slot * CARD_TRAINERS_COUNT + index, TAG_NONE);
    if (lost)
        gSprites[slot->picSpriteIds[index]].oam.paletteNum = PALNUM_LOSER;
}

static void AddMonToCard(u8 seed, u8 monId, u8 index, s16 x, s16 y, bool8 lost)
{
    struct CardSlot *slot = &sScreen->slots[sScreen->slot];
    struct Sprite *sprite;

    slot->iconSpriteIds[index] = CreateMonIcon(GetDomeTrainerSpecies(seed, monId), lost ? SpriteCallbackDummy : SpriteCB_CardMonIcon,
                                               x, y, 0, 0, TRUE);
    sprite = &gSprites[slot->iconSpriteIds[index]];
    sprite->oam.priority = 0;
    if (lost)
        sprite->oam.paletteNum = PALNUM_LOSER;
}

static const u8 *GetBattleStyleText(u8 seed)
{
    u8 traits[TRAITS_COUNT] = {0};
    u8 i, j, trait;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        for (j = 0; j < MAX_MON_MOVES; j++)
        {
            u16 moveTraits = sMoveTraits[GetDomeTrainerMove(seed, i, j)];

            for (trait = 0; trait < TRAITS_COUNT; trait++)
                traits[trait] += (moveTraits >> trait) & 1;
        }
    }

    for (i = 0; i < ARRAY_COUNT(sBattleStyles) - 1; i++)
    {
        for (trait = 0; trait < TRAITS_COUNT; trait++)
        {
            if (traits[trait] < sBattleStyles[i].traits[trait])
                break;
        }
        if (trait == TRAITS_COUNT)
            break;
    }
    return sBattleStyles[i].text;
}

// Adds a stat to the one or two that will be told, which are the ones with the highest values
static void AddToldStat(u8 stat, const u16 *values, u8 *told, u8 *count)
{
    u8 lowest;

    if (*count < 2)
    {
        told[(*count)++] = stat;
        return;
    }
    lowest = (values[told[0]] < values[told[1]]) ? 0 : 1;
    if (values[stat] > values[told[lowest]])
    {
        // The stats are told in order
        if (lowest == 0)
            told[0] = told[1];
        told[1] = stat;
    }
}

// By the EVs and natures of the team
static const u8 *GetStatsText(u8 seed)
{
    u16 points[NUM_STATS] = {0};
    u16 badNatures[NUM_STATS] = {0};
    u8 good[2], bad[2];
    u8 goodCount = 0, badCount = 0;
    u8 evs[NUM_STATS];
    u32 total = 0;
    u8 i, stat;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        const s8 *natureStats = gNatureStatTable[GetDomeTrainerNature(seed, i)];

        GetDomeTrainerEvs(seed, i, evs);
        for (stat = 0; stat < NUM_STATS; stat++)
        {
            u16 percent = 100;

            if (stat != STAT_HP && natureStats[stat - 1] > 0)
                percent = 110;
            else if (stat != STAT_HP && natureStats[stat - 1] < 0)
            {
                percent = 90;
                badNatures[stat]++;
            }
            points[stat] += evs[stat] * percent / 100;
        }
    }
    for (stat = 0; stat < NUM_STATS; stat++)
        total += points[stat];
    if (total == 0)
        return sText_RaisesMonsWellBalanced;

    for (stat = 0; stat < NUM_STATS; stat++)
    {
        u16 percent = points[stat] * 100 / total;

        if (percent >= 30)
            AddToldStat(stat, points, good, &goodCount);
        else if (percent == 0)
            AddToldStat(stat, badNatures, bad, &badCount);
    }
    if (goodCount != 0)
        return sEmphasizesTexts[good[0]][good[goodCount - 1]];
    if (badCount != 0)
        return sNeglectsTexts[bad[0]][bad[badCount - 1]];
    return sText_RaisesMonsWellBalanced;
}

static void DrawTrainerCard(u8 seed)
{
    u16 trainerId = GetDomeTrainerId(seed);
    u8 windowId, i;

    AddTrainerToCard(seed, 0, sTrainerCardPicCoords.x, sTrainerCardPicCoords.y, FALSE);
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        AddMonToCard(seed, i, i, sTrainerCardIconCoords[i].x, sTrainerCardIconCoords[i].y, FALSE);
        PrintText(GetSlotWindowId(CARDWIN_MON_1 + i), sTrainerCardSpeciesX[i], sTrainerCardSpeciesY[i], 0, sTextColor_Normal,
                  gSpeciesNames[GetDomeTrainerSpecies(seed, i)]);
        ShowCardWindow(CARDWIN_MON_1 + i);
    }

    if (trainerId == TRAINER_PLAYER)
        StringCopy(gStringVar4, gTrainerClassNames[TRAINER_CLASS_PKMN_TRAINER]);
    else
        StringCopy(gStringVar4, gTrainerClassNames[GetFrontierOpponentClass(trainerId)]);
    CopyDomeTrainerName(gStringVar1, seed);
    StringAppend(gStringVar4, gText_RegionMap_Space);
    StringAppend(gStringVar4, gStringVar1);
    PrintCenteredText(GetSlotWindowId(CARDWIN_TRAINER_NAME), 1, 1, gStringVar4);
    ShowCardWindow(CARDWIN_TRAINER_NAME);

    windowId = GetSlotWindowId(CARDWIN_DESCRIPTION);
    PrintText(windowId, 0, 4, 0, sTextColor_Normal, trainerId == TRAINER_FRONTIER_BRAIN ? sText_PotentialDomeAceTucker : sPotentialTexts[seed]);
    PrintText(windowId, 0, 20, 0, sTextColor_Normal, GetBattleStyleText(seed));
    PrintText(windowId, 0, 36, 0, sTextColor_Normal, GetStatsText(seed));
    ShowCardWindow(CARDWIN_DESCRIPTION);
}

static const u8 *GetMatchResultText(u8 winner, u8 loser, bool8 isFinal)
{
    CopyDomeTrainerName(gStringVar1, winner);
    if (HasForfeitedDomeMatch(loser))
        return isFinal ? sText_TrainerWonOutrightByDefault : sText_TrainerWonByDefault;
    if (GetDomeMoveThatEliminated(loser) == MOVE_NONE)
        return isFinal ? sText_TrainerWonOutrightNoMoves : sText_TrainerWonNoMoves;
    StringCopy(gStringVar2, gMoveNames[GetDomeMoveThatEliminated(loser)]);
    return isFinal ? sText_TrainerBecameChamp : sText_TrainerWonUsingMove;
}

static void DrawMatchCard(u8 match)
{
    u8 round = GetDomeMatchRound(match);
    const u8 *resultText = sText_LetTheBattleBegin;
    u8 seeds[CARD_TRAINERS_COUNT];
    u8 i, j;

    GetDomeMatchSeeds(match, seeds);
    for (i = 0; i < CARD_TRAINERS_COUNT; i++)
    {
        bool8 lost = IsEliminatedInDomeRound(seeds[i], round);

        AddTrainerToCard(seeds[i], i, sMatchCardPicX[i], MATCH_CARD_PIC_Y, lost);
        for (j = 0; j < FRONTIER_PARTY_SIZE; j++)
            AddMonToCard(seeds[i], j, i * FRONTIER_PARTY_SIZE + j, sMatchCardIconX[i], MATCH_CARD_ICON_Y(j), lost);
        CopyDomeTrainerName(gStringVar1, seeds[i]);
        PrintCenteredText(GetSlotWindowId(CARDWIN_LEFT_NAME + i), 1, 1, gStringVar1);
        ShowCardWindow(CARDWIN_LEFT_NAME + i);
        if (lost)
            resultText = GetMatchResultText(seeds[i ^ 1], seeds[i], round == DOME_FINAL);
    }

    // The winner's name was buffered before the second trainer's
    if (resultText != sText_LetTheBattleBegin)
        CopyDomeTrainerName(gStringVar1, seeds[IsEliminatedInDomeRound(seeds[0], round) ? 1 : 0]);
    StringExpandPlaceholders(gStringVar4, resultText);
    PrintText(GetSlotWindowId(CARDWIN_RESULT), 0, 0, 0, sTextColor_Normal, gStringVar4);
    ShowCardWindow(CARDWIN_RESULT);

    PrintCenteredText(GetSlotWindowId(CARDWIN_MATCH_NAME), 1, 0, sMatchNames[match]);
    ShowCardWindow(CARDWIN_MATCH_NAME);
}

static void ClearCardSlot(u8 slotId)
{
    struct CardSlot *slot = &sScreen->slots[slotId];
    u8 i;

    for (i = 0; i < CARD_TRAINERS_COUNT; i++)
    {
        if (slot->picSpriteIds[i] != SPRITE_NONE)
            FreeAndDestroyTrainerPicSprite(slot->picSpriteIds[i]);
        slot->picSpriteIds[i] = SPRITE_NONE;
    }
    for (i = 0; i < CARD_ICONS_COUNT; i++)
    {
        if (slot->iconSpriteIds[i] != SPRITE_NONE)
            DestroyMonIcon(&gSprites[slot->iconSpriteIds[i]]);
        slot->iconSpriteIds[i] = SPRITE_NONE;
    }
    for (i = 0; i < CARDWINS_COUNT; i++)
    {
        FillWindowPixelBuffer(slotId * CARDWINS_COUNT + i, PIXEL_FILL(0));
        ClearWindowTilemap(slotId * CARDWINS_COUNT + i);
    }
}

static void SetCardSpritePosition(u8 spriteId, const struct CardSlot *slot, s16 halfSize)
{
    struct Sprite *sprite;
    s16 x, y;

    if (spriteId == SPRITE_NONE)
        return;

    sprite = &gSprites[spriteId];
    sprite->x2 = slot->x;
    sprite->y2 = slot->y;
    x = sprite->x + slot->x;
    y = sprite->y + slot->y;
    sprite->invisible = (x <= -halfSize || x >= DISPLAY_WIDTH + halfSize || y <= -halfSize || y >= DISPLAY_HEIGHT + halfSize);
}

static void MoveCardSlots(s16 x, s16 y)
{
    u8 i, j;

    for (i = 0; i < CARD_SLOTS_COUNT; i++)
    {
        struct CardSlot *slot = &sScreen->slots[i];

        slot->x += x;
        slot->y += y;
        for (j = 0; j < CARD_TRAINERS_COUNT; j++)
            SetCardSpritePosition(slot->picSpriteIds[j], slot, 32);
        for (j = 0; j < CARD_ICONS_COUNT; j++)
            SetCardSpritePosition(slot->iconSpriteIds[j], slot, 16);
    }
    sScreen->cardBgX -= x;
    sScreen->cardBgY -= y;
}

static void DrawCard(struct Card card)
{
    if (card.isMatch)
        DrawMatchCard(card.id);
    else
        DrawTrainerCard(card.id);
}

// What the cards in the background are like, by columns and rows:
//   match    match
//   trainer  match
//   trainer
static void SetCardBgPosition(struct Card from, struct Card to, u8 direction)
{
    if (direction == ARROW_UP || direction == ARROW_DOWN)
    {
        sScreen->cardBgX = from.isMatch ? CARD_DISTANCE_X : 0;
        sScreen->cardBgY = (direction == ARROW_UP) ? CARD_DISTANCE_Y : 0;
        if (!from.isMatch)
            sScreen->cardBgY += CARD_DISTANCE_Y;
    }
    else if (from.isMatch && to.isMatch)
    {
        sScreen->cardBgX = (direction == ARROW_LEFT) ? CARD_DISTANCE_X : 0;
        sScreen->cardBgY = 0;
    }
    else
    {
        // The BG is as wide as two cards, so it's the same to either side
        sScreen->cardBgX = from.isMatch ? CARD_DISTANCE_X : 0;
        sScreen->cardBgY = CARD_DISTANCE_Y;
    }
}

static void StartSlidingToCard(struct Card from, u8 direction)
{
    static const s8 sDirections[ARROWS_COUNT][2] =
    {
        [ARROW_UP]    = { 0, -1},
        [ARROW_DOWN]  = { 0,  1},
        [ARROW_LEFT]  = {-1,  0},
        [ARROW_RIGHT] = { 1,  0},
    };
    struct Card to = GetShownCard();
    s16 speed = IsGameSpeedFast() ? 8 : 4;

    sScreen->slot ^= 1;
    sScreen->slots[sScreen->slot].x = sDirections[direction][0] * CARD_DISTANCE_X;
    sScreen->slots[sScreen->slot].y = sDirections[direction][1] * CARD_DISTANCE_Y;
    DrawCard(to);
    SetCardBgPosition(from, to, direction);
    sScreen->slideX = -sDirections[direction][0] * speed;
    sScreen->slideY = -sDirections[direction][1] * speed;
    sScreen->slideFrames = (sDirections[direction][0] != 0 ? CARD_DISTANCE_X : CARD_DISTANCE_Y) / speed;
    MoveCardSlots(0, 0);
}

// Changes to the next card in some direction, if there is one
static bool8 TryChangeCard(u8 direction)
{
    u8 first = sScreen->openedMatch ? CURSOR_MATCHES : 0;
    u8 count = DOME_TRAINERS_COUNT;
    u8 pages;

    if (sScreen->type == SCREEN_OPPONENT)
        return FALSE;

    switch (direction)
    {
    case ARROW_UP:
    case ARROW_DOWN:
        // Only from the first card
        if (sScreen->page != sScreen->openedMatch)
            return FALSE;
        if (sScreen->openedMatch)
            count = GetFirstDomeMatchOfRound(GetKnownRounds());
        if (direction == ARROW_UP)
            sScreen->cursor = first + (sScreen->cursor - first + count - 1) % count;
        else
            sScreen->cursor = first + (sScreen->cursor - first + 1) % count;
        return TRUE;
    case ARROW_LEFT:
        if (sScreen->page == 0)
            return FALSE;
        sScreen->page--;
        return TRUE;
    case ARROW_RIGHT:
        pages = sScreen->openedMatch ? 3 : GetPagesCount(GetDomeSeedAtPosition(sScreen->cursor));
        if (sScreen->page + 1 == pages)
            return FALSE;
        sScreen->page++;
        return TRUE;
    }
    return FALSE;
}

static void ShowArrows(bool8 show)
{
    u8 savedCursor = sScreen->cursor;
    u8 savedPage = sScreen->page;
    u8 i;

    if (sScreen->type == SCREEN_OPPONENT)
        return;

    for (i = 0; i < ARROWS_COUNT; i++)
    {
        gSprites[sScreen->arrowSpriteIds[i]].invisible = !show || !TryChangeCard(i);
        sScreen->cursor = savedCursor;
        sScreen->page = savedPage;
    }
}

static void CreateArrows(void)
{
    u8 i;

    for (i = 0; i < ARROWS_COUNT; i++)
    {
        const struct SpriteTemplate *template = (i < ARROW_LEFT) ? &sSpriteTemplate_VerticalArrow : &sSpriteTemplate_HorizontalArrow;

        sScreen->arrowSpriteIds[i] = CreateSprite(template, sArrowCoords[i].x, sArrowCoords[i].y, 0);
        StartSpriteAnim(&gSprites[sScreen->arrowSpriteIds[i]], i % 2);
    }
    ShowArrows(TRUE);
}

static void VBlankCB_Card(void)
{
    ChangeBgX(3, 0x80, BG_COORD_ADD);
    ChangeBgY(3, 0x80, BG_COORD_SUB);
    SetGpuReg(REG_OFFSET_BG0HOFS, -sScreen->slots[0].x);
    SetGpuReg(REG_OFFSET_BG0VOFS, -sScreen->slots[0].y);
    SetGpuReg(REG_OFFSET_BG1HOFS, -sScreen->slots[1].x);
    SetGpuReg(REG_OFFSET_BG1VOFS, -sScreen->slots[1].y);
    SetGpuReg(REG_OFFSET_BG2HOFS, sScreen->cardBgX);
    SetGpuReg(REG_OFFSET_BG2VOFS, sScreen->cardBgY);
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_InitCard(void)
{
    struct Card card;
    u8 i;

    switch (gMain.state)
    {
    case 0:
        InitGraphics(sCardBgTemplates, sCardWindowTemplates);
        break;
    case 1:
        LZ77UnCompVram(sCard_Gfx, BG_CHAR_ADDR(2));
        LZ77UnCompVram(sCard_Tilemap, BG_SCREEN_ADDR(28));
        LZ77UnCompVram(sCardBg_Tilemap, BG_SCREEN_ADDR(7));
        LoadPalettes();
        LoadMonIconPalettes();
        if (sScreen->openedMatch)
            LoadPalette(sMatchCardBg_Pal, BG_PLTT_ID(PALNUM_CARD_BG), sizeof(sMatchCardBg_Pal));
        break;
    case 2:
        memset(sScreen->slots, 0, sizeof(sScreen->slots));
        for (i = 0; i < CARD_SLOTS_COUNT; i++)
        {
            memset(sScreen->slots[i].picSpriteIds, SPRITE_NONE, CARD_TRAINERS_COUNT);
            memset(sScreen->slots[i].iconSpriteIds, SPRITE_NONE, CARD_ICONS_COUNT);
        }
        sScreen->slot = 0;
        card = GetShownCard();
        sScreen->cardBgX = 0;
        sScreen->cardBgY = card.isMatch ? 0 : CARD_DISTANCE_Y;
        DrawCard(card);
        if (sScreen->type != SCREEN_OPPONENT)
            CreateArrows();
        CreateTask(Task_Card, 0);
        ShowDomeScreen(0, VBlankCB_Card);
        return;
    }
    gMain.state++;
}

static u8 GetPressedDirection(void)
{
    if (JOY_REPT(DPAD_UP))
        return ARROW_UP;
    if (JOY_REPT(DPAD_DOWN))
        return ARROW_DOWN;
    if (JOY_REPT(DPAD_LEFT))
        return ARROW_LEFT;
    if (JOY_REPT(DPAD_RIGHT))
        return ARROW_RIGHT;
    return ARROWS_COUNT;
}

static void Task_Card(u8 taskId)
{
    struct Card card;
    u8 direction;

    switch (gTasks[taskId].tState)
    {
    case STATE_FADE_IN:
        if (!gPaletteFade.active)
            gTasks[taskId].tState = STATE_INPUT;
        break;
    case STATE_INPUT:
        if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            PlaySE(SE_SELECT);
            FadeOutTo(taskId, STATE_EXIT);
            break;
        }
        direction = GetPressedDirection();
        if (direction == ARROWS_COUNT)
            break;
        card = GetShownCard();
        if (TryChangeCard(direction))
        {
            PlaySE(SE_SELECT);
            ShowArrows(FALSE);
            StartSlidingToCard(card, direction);
            gTasks[taskId].tState = STATE_SLIDE;
        }
        break;
    case STATE_SLIDE:
        MoveCardSlots(sScreen->slideX, sScreen->slideY);
        if (--sScreen->slideFrames == 0)
        {
            ClearCardSlot(sScreen->slot ^ 1);
            ShowArrows(TRUE);
            gTasks[taskId].tState = STATE_INPUT;
        }
        break;
    case STATE_EXIT:
        if (gPaletteFade.active)
            break;
        if (sScreen->type == SCREEN_OPPONENT)
        {
            ExitDomeScreen();
            break;
        }
        // The cursor goes to what was on the card
        card = GetShownCard();
        sScreen->cursor = card.isMatch ? CURSOR_MATCHES + card.id : GetDomePosition(card.id);
        ClearCardSlot(sScreen->slot);
        CloseDomeScreen();
        SetMainCallback2(CB2_InitTree);
        break;
    }
}
