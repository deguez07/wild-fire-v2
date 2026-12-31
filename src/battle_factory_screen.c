#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_factory.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "help_system.h"
#include "menu.h"
#include "overworld.h"
#include "pokedex.h"
#include "pokedex_screen.h"
#include "pokemon_summary_screen.h"
#include "random.h"
#include "strings.h"
#include "task.h"
#include "trainer_pokemon_sprites.h"
#include "constants/songs.h"

// Select_ is the first screen, where the player rents three Pokémon.
// Swap_   is the one where one of them can be swapped for one of the beaten trainer's.
//
// The "actions" are what the cursor can be on: a Pokémon or a button.
// The "options" are in the menu that opens on a Pokémon.

#define SELECTABLE_MONS_COUNT FACTORY_RENTAL_CHOICES

#define PALNUM_FADE_TEXT 14
#define PALNUM_TEXT      15

enum {
    PALTAG_BALL_GRAY = 100,
    PALTAG_BALL_SELECTED,
    PALTAG_INTERFACE,
    PALTAG_MON_PIC_BG,
};

enum {
    GFXTAG_BALL = 100,
    GFXTAG_ARROW,
    GFXTAG_MENU_HIGHLIGHT_LEFT,
    GFXTAG_MENU_HIGHLIGHT_RIGHT,
    GFXTAG_ACTION_BOX_LEFT,
    GFXTAG_ACTION_BOX_RIGHT,
    GFXTAG_ACTION_HIGHLIGHT_LEFT,
    GFXTAG_ACTION_HIGHLIGHT_MIDDLE,
    GFXTAG_ACTION_HIGHLIGHT_RIGHT,
    GFXTAG_MON_PIC_BG_ANIM,
};

// Every task here uses data[0] as its state
#define tState data[0]

// States of the main task of both screens, which changes its function as it goes on
enum {
    STATE_CHOOSE_MONS_INIT,
    STATE_CHOOSE_MONS_HANDLE_INPUT,
    STATE_MENU_INIT,
    STATE_MENU_SHOW_OPTIONS,
    STATE_MENU_RESHOW, // Back from the summary screen
    STATE_MENU_REINIT,
    STATE_MENU_HANDLE_INPUT,
    STATE_YESNO_SHOW_MONS,
    STATE_YESNO_SHOW_OPTIONS,
    STATE_YESNO_HANDLE_INPUT,
    STATE_SUMMARY_FADE,
    STATE_SUMMARY_CLEAN,
    STATE_SUMMARY_SHOW,
};

enum {
    FADESTATE_INIT,
    FADESTATE_RUN,
    FADESTATE_DELAY
};

enum {
    MENU_WIN_TITLE,
    MENU_WIN_SPECIES,
    MENU_WIN_INFO,
    MENU_WIN_OPTIONS,
    MENU_WIN_YES_NO,
    MENU_WIN_MON_CATEGORY,
    SWAP_WIN_ACTION_FADE, // The buttons' texts while they fade
    SWAP_WIN_SPECIES_AT_FADE, // The species name, as faded as it was when it was chosen
};

struct FactorySelectableMon
{
    u16 monId;
    u8 ballSpriteId;
    u8 selectedId; // 0 - not selected, 1 - first Pokémon, 2 - second Pokémon, 3 - third Pokémon
};

struct FactoryMonPic
{
    u8 monSpriteId;
    u8 bgSpriteId;
};

struct SpeciesNameFade
{
    u8 taskId;
    bool8 active;
    bool8 fadeOut;
    u8 coeffDelay;
    u8 coeff;
    u8 delay;
};

struct FactorySelectScreen
{
    u8 menuCursorPos;
    u8 menuCursor1SpriteId;
    u8 menuCursor2SpriteId;
    u8 cursorPos;
    u8 cursorSpriteId;
    u8 nextSelectedId; // From 1. FRONTIER_PARTY_SIZE + 1 once all are selected
    bool8 fromSummaryScreen;
    u8 yesNoCursorPos;
    struct FactorySelectableMon mons[SELECTABLE_MONS_COUNT];
    struct Pokemon party[SELECTABLE_MONS_COUNT];
    struct FactoryMonPic monPics[FRONTIER_PARTY_SIZE]; // The one of the Pokémon in the menu is the second
};

struct SwapScreenAction
{
    u8 id;
    TaskFunc func;
};

struct FactorySwapScreen
{
    u8 menuCursorPos;
    u8 menuCursor1SpriteId;
    u8 menuCursor2SpriteId;
    u8 cursorPos;
    u8 cursorSpriteId;
    u8 ballSpriteIds[FRONTIER_PARTY_SIZE];
    u8 pkmnForSwapButtonSpriteIds[2][3]; // Of both buttons, [0] is the background and [1] the highlight
    u8 cancelButtonSpriteIds[2][2];
    u8 playerMonId;
    bool8 inEnemyScreen; // Choosing from the beaten trainer's Pokémon
    bool8 fromSummaryScreen;
    bool8 monSwapped;
    u8 yesNoCursorPos;
    u8 actionsCount;
    const struct SwapScreenAction *actionsData;
    struct FactoryMonPic monPic;
};

static void SpriteCB_Pokeball(struct Sprite *sprite);
static void SetMonPicWindow(s16 left, s16 top, s16 bottom);
static void ShowMonPicBg(void);
static void SpriteCB_OpenMonPic(struct Sprite *sprite);
static void Task_OpenMonPic(u8 taskId);
static void Task_CloseMonPic(u8 taskId);

static void SetPokeballSelected(u8 spriteId, bool8 selected);
static void CB2_InitSelectScreen(void);
static void Select_InitAllSprites(void);
static void Select_PrintSelectMonString(void);
static void Select_PrintMonAtCursor(void);
static void Select_Task_HandleChooseMons(u8 taskId);
static void Select_Task_HandleMenu(u8 taskId);
static void Select_OptionSummary(u8 taskId);
static void Select_OptionRentDeselect(u8 taskId);
static void Select_OptionOthers(u8 taskId);
static void Select_Task_OpenSummaryScreen(u8 taskId);
static void Select_CreateChosenMonsSprites(void);
static void Select_Task_HandleYesNo(u8 taskId);
static void Select_Task_Exit(u8 taskId);

static void CB2_InitSwapScreen(void);
static void Swap_InitActions(bool8 inEnemyScreen);
static struct Pokemon *Swap_GetMonAtCursor(void);
static void Swap_InitAllSprites(void);
static void Swap_PrintButtonText(u8 actionId, u8 windowId);
static void Swap_PrintSpeciesAtFade(void);
static void Swap_Task_HandleChooseMons(u8 taskId);
static void Swap_ActionMon(u8 taskId);
static void Swap_ActionPkmnForSwap(u8 taskId);
static void Swap_ActionCancel(u8 taskId);
static void Swap_Task_HandleMenu(u8 taskId);
static void Swap_OptionSummary(u8 taskId);
static void Swap_OptionSwap(u8 taskId);
static void Swap_OptionRechoose(u8 taskId);
static void Swap_Task_OpenSummaryScreen(u8 taskId);
static void Swap_AskQuitSwapping(u8 taskId);
static void Swap_AskAcceptMon(u8 taskId);
static void Swap_HandleAcceptMonResponse(u8 taskId);
static void Swap_Task_Exit(u8 taskId);
static void Swap_Task_ScreenInfoTransitionOut(u8 taskId);
static void Swap_Task_ScreenInfoTransitionIn(u8 taskId);
static void Swap_Task_SwitchPartyScreen(u8 taskId);

// Only one of the screens is open at a time
static EWRAM_DATA struct FactorySelectScreen *sFactorySelectScreen = NULL;
static EWRAM_DATA struct FactorySwapScreen *sFactorySwapScreen = NULL;
static EWRAM_DATA u8 *sMonPicBgTilemapBuffer = NULL;
static EWRAM_DATA struct SpeciesNameFade sSpeciesNameFade = {0};
static EWRAM_DATA bool8 sMonPicAnimating = FALSE;

static const u16 sPokeballGray_Pal[]         = INCBIN_U16("graphics/battle_frontier/factory_screen/pokeball_gray.gbapal");
static const u16 sPokeballSelected_Pal[]     = INCBIN_U16("graphics/battle_frontier/factory_screen/pokeball_selected.gbapal");
static const u16 sInterface_Pal[]            = INCBIN_U16("graphics/battle_frontier/factory_screen/interface.gbapal");
static const u32 sPokeball_Gfx[]             = INCBIN_U32("graphics/battle_frontier/factory_screen/pokeball.4bpp.lz");
static const u8 sArrow_Gfx[]                 = INCBIN_U8("graphics/battle_frontier/factory_screen/arrow.4bpp");
static const u8 sMenuHighlightLeft_Gfx[]     = INCBIN_U8("graphics/battle_frontier/factory_screen/menu_highlight_left.4bpp");
static const u8 sMenuHighlightRight_Gfx[]    = INCBIN_U8("graphics/battle_frontier/factory_screen/menu_highlight_right.4bpp");
static const u8 sActionBoxLeft_Gfx[]         = INCBIN_U8("graphics/battle_frontier/factory_screen/action_box_left.4bpp");
static const u8 sActionBoxRight_Gfx[]        = INCBIN_U8("graphics/battle_frontier/factory_screen/action_box_right.4bpp");
static const u8 sActionHighlightLeft_Gfx[]   = INCBIN_U8("graphics/battle_frontier/factory_screen/action_highlight_left.4bpp");
static const u8 sActionHighlightMiddle_Gfx[] = INCBIN_U8("graphics/battle_frontier/factory_screen/action_highlight_middle.4bpp");
static const u8 sActionHighlightRight_Gfx[]  = INCBIN_U8("graphics/battle_frontier/factory_screen/action_highlight_right.4bpp");
static const u8 sMonPicBgAnim_Gfx[]          = INCBIN_U8("graphics/battle_frontier/factory_screen/mon_pic_bg_anim.4bpp");
static const u8 sMonPicBg_Tilemap[]          = INCBIN_U8("graphics/battle_frontier/factory_screen/mon_pic_bg.bin");
static const u16 sMonPicBg_Gfx[]             = INCBIN_U16("graphics/battle_frontier/factory_screen/mon_pic_bg.4bpp");
static const u16 sMonPicBg_Pal[]             = INCBIN_U16("graphics/battle_frontier/factory_screen/mon_pic_bg.gbapal");
static const u16 sMenu_Gfx[]                 = INCBIN_U16("graphics/battle_frontier/factory_screen/menu.4bpp");
static const u16 sMenu_Pal[]                 = INCBIN_U16("graphics/battle_frontier/factory_screen/menu.gbapal");
static const u16 sMenu_Tilemap[]             = INCBIN_U16("graphics/battle_frontier/factory_screen/menu.bin");
static const u16 sText_Pal[]                 = INCBIN_U16("graphics/battle_frontier/factory_screen/text.gbapal");

static const struct SpriteSheet sSpriteSheets[] =
{
    {sArrow_Gfx,                 sizeof(sArrow_Gfx),                 GFXTAG_ARROW},
    {sMenuHighlightLeft_Gfx,     sizeof(sMenuHighlightLeft_Gfx),     GFXTAG_MENU_HIGHLIGHT_LEFT},
    {sMenuHighlightRight_Gfx,    sizeof(sMenuHighlightRight_Gfx),    GFXTAG_MENU_HIGHLIGHT_RIGHT},
    {sActionBoxLeft_Gfx,         sizeof(sActionBoxLeft_Gfx),         GFXTAG_ACTION_BOX_LEFT},
    {sActionBoxRight_Gfx,        sizeof(sActionBoxRight_Gfx),        GFXTAG_ACTION_BOX_RIGHT},
    {sActionHighlightLeft_Gfx,   sizeof(sActionHighlightLeft_Gfx),   GFXTAG_ACTION_HIGHLIGHT_LEFT},
    {sActionHighlightMiddle_Gfx, sizeof(sActionHighlightMiddle_Gfx), GFXTAG_ACTION_HIGHLIGHT_MIDDLE},
    {sActionHighlightRight_Gfx,  sizeof(sActionHighlightRight_Gfx),  GFXTAG_ACTION_HIGHLIGHT_RIGHT},
    {sMonPicBgAnim_Gfx,          sizeof(sMonPicBgAnim_Gfx),          GFXTAG_MON_PIC_BG_ANIM},
    {},
};

static const struct CompressedSpriteSheet sPokeballSpriteSheet = {sPokeball_Gfx, 0x800, GFXTAG_BALL};

static const struct SpritePalette sSpritePalettes[] =
{
    {sPokeballGray_Pal,     PALTAG_BALL_GRAY},
    {sPokeballSelected_Pal, PALTAG_BALL_SELECTED},
    {sInterface_Pal,        PALTAG_INTERFACE},
    {sMonPicBg_Pal,         PALTAG_MON_PIC_BG},
    {},
};

static const TaskFunc sSelect_MenuOptionFuncs[] =
{
    Select_OptionSummary,
    Select_OptionRentDeselect,
    Select_OptionOthers
};

static const TaskFunc sSwap_MenuOptionFuncs[] =
{
    Swap_OptionSummary,
    Swap_OptionSwap,
    Swap_OptionRechoose,
};

#define SWAPACTION_MON           1
#define SWAPACTION_PKMN_FOR_SWAP 2
#define SWAPACTION_CANCEL        3

static const struct SwapScreenAction sSwap_PlayerScreenActions[] =
{
    {.id = SWAPACTION_MON, .func = Swap_ActionMon},
    {.id = SWAPACTION_MON, .func = Swap_ActionMon},
    {.id = SWAPACTION_MON, .func = Swap_ActionMon},
    {.id = SWAPACTION_CANCEL, .func = Swap_ActionCancel},
};

static const struct SwapScreenAction sSwap_EnemyScreenActions[] =
{
    {.id = SWAPACTION_MON, .func = Swap_ActionMon},
    {.id = SWAPACTION_MON, .func = Swap_ActionMon},
    {.id = SWAPACTION_MON, .func = Swap_ActionMon},
    {.id = SWAPACTION_PKMN_FOR_SWAP, .func = Swap_ActionPkmnForSwap},
    {.id = SWAPACTION_CANCEL, .func = Swap_ActionCancel},
};

static const struct BgTemplate sBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 24,
        .priority = 1,
    },
    {
        .bg = 1,
        .charBaseIndex = 1,
        .mapBaseIndex = 25,
        .priority = 3,
    },
    {
        .bg = 2,
        .charBaseIndex = 2,
        .mapBaseIndex = 26,
        .priority = 0,
    },
    {
        .bg = 3,
        .charBaseIndex = 2,
        .mapBaseIndex = 27,
        .priority = 2,
    },
};

static const u8 sText_RentalPokemon[]     = _("RENTAL POKéMON");
static const u8 sText_SelectFirst[]       = _("Select the first POKéMON.");
static const u8 sText_SelectSecond[]      = _("Select the second POKéMON.");
static const u8 sText_SelectThird[]       = _("Select the third POKéMON.");
static const u8 sText_TheseThreeOkay[]    = _("Are these three POKéMON OK?");
static const u8 sText_Summary[]           = _("SUMMARY");
static const u8 sText_Rent[]              = _("RENT");
static const u8 sText_Deselect[]          = _("DESELECT");
static const u8 sText_Others[]            = _("OTHERS");
static const u8 sText_Yes[]               = _("YES");
static const u8 sText_No[]                = _("NO");
static const u8 sText_PokemonSwap[]       = _("POKéMON SWAP");
static const u8 sText_SelectToSwap[]      = _("Select POKéMON to swap.");
static const u8 sText_SelectToAccept[]    = _("Select POKéMON to accept.");
static const u8 sText_AcceptThis[]        = _("Accept this POKéMON?");
static const u8 sText_QuitSwapping[]      = _("Quit swapping?");
static const u8 sText_Swap[]              = _("SWAP");
static const u8 sText_Rechoose[]          = _("RECHOOSE");
static const u8 sText_PkmnForSwap[]       = _("{PKMN} FOR SWAP");
static const u8 sText_Cancel[]            = _("CANCEL");
static const u8 sText_Pokemon[]           = _(" POKéMON"); // After its category

static const struct WindowTemplate sSelect_WindowTemplates[] =
{
    [MENU_WIN_TITLE] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 2,
        .width = 12,
        .height = 2,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x0001,
    },
    [MENU_WIN_SPECIES] = {
        .bg = 0,
        .tilemapLeft = 19,
        .tilemapTop = 2,
        .width = 11,
        .height = 2,
        .paletteNum = PALNUM_FADE_TEXT,
        .baseBlock = 0x0019,
    },
    [MENU_WIN_INFO] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 15,
        .width = 20,
        .height = 3,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x002f,
    },
    [MENU_WIN_OPTIONS] = {
        .bg = 0,
        .tilemapLeft = 22,
        .tilemapTop = 14,
        .width = 8,
        .height = 6,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x006b,
    },
    [MENU_WIN_YES_NO] = {
        .bg = 0,
        .tilemapLeft = 22,
        .tilemapTop = 14,
        .width = 8,
        .height = 4,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x009b,
    },
    [MENU_WIN_MON_CATEGORY] = {
        .bg = 0,
        .tilemapLeft = 15,
        .tilemapTop = 0,
        .width = 15,
        .height = 2,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x00bb,
    },
    DUMMY_WIN_TEMPLATE,
};

static const struct WindowTemplate sSwap_WindowTemplates[] =
{
    [MENU_WIN_TITLE] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 2,
        .width = 12,
        .height = 2,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x0001,
    },
    [MENU_WIN_SPECIES] = {
        .bg = 2,
        .tilemapLeft = 19,
        .tilemapTop = 2,
        .width = 11,
        .height = 2,
        .paletteNum = PALNUM_FADE_TEXT,
        .baseBlock = 0x0019,
    },
    [MENU_WIN_INFO] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 15,
        .width = 20,
        .height = 3,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x002f,
    },
    [MENU_WIN_OPTIONS] = {
        .bg = 0,
        .tilemapLeft = 21,
        .tilemapTop = 14,
        .width = 9,
        .height = 6,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x006b,
    },
    [MENU_WIN_YES_NO] = {
        .bg = 0,
        .tilemapLeft = 22,
        .tilemapTop = 14,
        .width = 8,
        .height = 4,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x00a1,
    },
    [MENU_WIN_MON_CATEGORY] = {
        .bg = 0,
        .tilemapLeft = 15,
        .tilemapTop = 0,
        .width = 15,
        .height = 2,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x00df,
    },
    [SWAP_WIN_ACTION_FADE] = {
        .bg = 2,
        .tilemapLeft = 21,
        .tilemapTop = 15,
        .width = 9,
        .height = 5,
        .paletteNum = PALNUM_FADE_TEXT,
        .baseBlock = 0x006b,
    },
    [SWAP_WIN_SPECIES_AT_FADE] = {
        .bg = 0,
        .tilemapLeft = 19,
        .tilemapTop = 2,
        .width = 11,
        .height = 2,
        .paletteNum = PALNUM_TEXT,
        .baseBlock = 0x00c9,
    },
    DUMMY_WIN_TEMPLATE,
};

static const u8 sOptionTextColors[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_TRANSPARENT};
static const u8 sSpeciesNameTextColors[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_RED, TEXT_COLOR_TRANSPARENT};

static const struct OamData sOam_Pokeball =
{
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 3,
};

static const struct OamData sOam_Arrow =
{
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = 3,
};

static const struct OamData sOam_MenuHighlight =
{
    .shape = SPRITE_SHAPE(32x16),
    .size = SPRITE_SIZE(32x16),
    .priority = 2,
};

static const struct OamData sOam_MonPicBgAnim =
{
    .affineMode = ST_OAM_AFFINE_DOUBLE,
    .objMode = ST_OAM_OBJ_BLEND,
    .shape = SPRITE_SHAPE(64x64),
    .size = SPRITE_SIZE(64x64),
    .priority = 0,
};

static const union AnimCmd sAnim_Pokeball_Still[] =
{
    ANIMCMD_FRAME(0, 30),
    ANIMCMD_END,
};

static const union AnimCmd sAnim_Pokeball_Moving[] =
{
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(16, 4),
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(32, 4),
    ANIMCMD_FRAME(0, 4),
    ANIMCMD_FRAME(0, 32),
    ANIMCMD_FRAME(16, 8),
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(32, 8),
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(16, 8),
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_FRAME(32, 8),
    ANIMCMD_FRAME(0, 8),
    ANIMCMD_END,
};

static const union AnimCmd *const sAnims_Pokeball[] =
{
    sAnim_Pokeball_Still,
    sAnim_Pokeball_Moving,
};

static const union AffineAnimCmd sAffineAnim_MonPicBg_Opening[] =
{
    AFFINEANIMCMD_FRAME(5, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(16, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(32, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(64, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(128, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(256, 5, 0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_MonPicBg_Closing[] =
{
    AFFINEANIMCMD_FRAME(128, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(64, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(32, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(16, 5, 0, 0),
    AFFINEANIMCMD_FRAME(0, 0, 0, 1),
    AFFINEANIMCMD_FRAME(5, 5, 0, 0),
    AFFINEANIMCMD_END,
};

static const union AffineAnimCmd sAffineAnim_MonPicBg_Open[] =
{
    AFFINEANIMCMD_FRAME(256, 256, 0, 0),
    AFFINEANIMCMD_END,
};

#define MON_PIC_ANIM_CLOSING 1
#define MON_PIC_ANIM_OPEN    2

static const union AffineAnimCmd *const sAffineAnims_MonPicBgAnim[] =
{
    sAffineAnim_MonPicBg_Opening,
    [MON_PIC_ANIM_CLOSING] = sAffineAnim_MonPicBg_Closing,
    [MON_PIC_ANIM_OPEN] = sAffineAnim_MonPicBg_Open,
};

static const struct SpriteTemplate sSpriteTemplate_Pokeball =
{
    .tileTag = GFXTAG_BALL,
    .paletteTag = PALTAG_BALL_GRAY,
    .oam = &sOam_Pokeball,
    .anims = sAnims_Pokeball,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Pokeball
};

static const struct SpriteTemplate sSpriteTemplate_Arrow =
{
    .tileTag = GFXTAG_ARROW,
    .paletteTag = PALTAG_INTERFACE,
    .oam = &sOam_Arrow,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy
};

static const struct SpriteTemplate sSpriteTemplate_MenuHighlight =
{
    .tileTag = GFXTAG_MENU_HIGHLIGHT_LEFT,
    .paletteTag = PALTAG_INTERFACE,
    .oam = &sOam_MenuHighlight,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy
};

static const struct SpriteTemplate sSpriteTemplate_MonPicBgAnim =
{
    .tileTag = GFXTAG_MON_PIC_BG_ANIM,
    .paletteTag = PALTAG_MON_PIC_BG,
    .oam = &sOam_MonPicBgAnim,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = sAffineAnims_MonPicBgAnim,
    .callback = SpriteCallbackDummy
};

// The window with a Pokémon in the middle of the screen opens as a sprite, and then as a
// background that shows more and more of itself. The three rented Pokémon can be shown at once.
#define MON_PIC_WIN_LEFT     88
#define MON_PIC_WIN_LEFT_ALL 16

static void CB2_FactoryScreen(void)
{
    AnimateSprites();
    BuildOamBuffer();
    RunTextPrinters();
    UpdatePaletteFade();
    RunTasks();
}

static void VBlankCB_FactoryScreen(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

// Returns TRUE once the graphics of the screen are ready
static bool8 InitFactoryScreen(const struct WindowTemplate *windowTemplates)
{
    s32 i;

    switch (gMain.state)
    {
    case 0:
        HelpSystem_Disable();
        SetHBlankCallback(NULL);
        SetVBlankCallback(NULL);
        CpuFill32(0, (void *)VRAM, VRAM_SIZE);
        ResetBgsAndClearDma3BusyFlags(FALSE);
        InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
        InitWindows(windowTemplates);
        for (i = 0; windowTemplates[i].bg != 0xFF; i++)
            FillWindowPixelBuffer(i, PIXEL_FILL(0));
        DeactivateAllTextPrinters();
        break;
    case 1:
        for (i = 0; i < (s32)ARRAY_COUNT(sBgTemplates); i++)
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
        SetGpuReg(REG_OFFSET_WINOUT, 0);
        break;
    case 2:
        ResetPaletteFade();
        ResetSpriteData();
        ResetTasks();
        FreeAllSpritePalettes();
        ResetAllPicSprites();
        LoadBgTiles(1, sMenu_Gfx, sizeof(sMenu_Gfx), 0);
        LoadBgTiles(3, sMonPicBg_Gfx, sizeof(sMonPicBg_Gfx), 0);
        LoadBgTilemap(1, sMenu_Tilemap, sizeof(sMenu_Tilemap), 0);
        LoadPalette(sMenu_Pal, BG_PLTT_ID(0), 2 * PLTT_SIZE_4BPP);
        LoadPalette(sMonPicBg_Pal, BG_PLTT_ID(2), PLTT_SIZEOF(2));
        LoadPalette(sText_Pal, BG_PLTT_ID(PALNUM_TEXT), sizeof(sText_Pal));
        LoadPalette(sText_Pal, BG_PLTT_ID(PALNUM_FADE_TEXT), sizeof(sText_Pal));
        break;
    case 3:
        sMonPicBgTilemapBuffer = AllocZeroed(BG_SCREEN_SIZE);
        SetBgTilemapBuffer(3, sMonPicBgTilemapBuffer);
        CopyToBgTilemapBufferRect(3, sMonPicBg_Tilemap,  2, 4, 8, 8);
        CopyToBgTilemapBufferRect(3, sMonPicBg_Tilemap, 11, 4, 8, 8);
        CopyToBgTilemapBufferRect(3, sMonPicBg_Tilemap, 20, 4, 8, 8);
        CopyBgTilemapBufferToVram(3);
        break;
    case 4:
        LoadSpritePalettes(sSpritePalettes);
        LoadSpriteSheets(sSpriteSheets);
        LoadCompressedSpriteSheet(&sPokeballSpriteSheet);
        SetVBlankCallback(VBlankCB_FactoryScreen);
        break;
    default:
        return TRUE;
    }
    gMain.state++;
    return FALSE;
}

static void ShowFactoryScreen(bool8 showMonPicBg)
{
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    if (showMonPicBg)
    {
        SetMonPicWindow(MON_PIC_WIN_LEFT, 32, 96);
        ShowMonPicBg();
    }
    else
    {
        HideBg(3);
    }
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
}

static void FreeFactoryScreen(void)
{
    FreeAllWindowBuffers();
    FREE_AND_SET_NULL(sMonPicBgTilemapBuffer);
    HelpSystem_Enable();
}

static void ExitFactoryScreen(void)
{
    FreeFactoryScreen();
    TRY_FREE_AND_SET_NULL(sFactorySelectScreen);
    TRY_FREE_AND_SET_NULL(sFactorySwapScreen);
    SetMainCallback2(CB2_ReturnToFieldContinueScript);
}

static u8 WrapCursor(u8 cursorPos, s8 direction, u8 count)
{
    if (direction > 0)
        return cursorPos == count - 1 ? 0 : cursorPos + 1;
    else
        return cursorPos == 0 ? count - 1 : cursorPos - 1;
}

static void PrintOption(u8 windowId, u8 x, u8 line, const u8 *str)
{
    AddTextPrinterParameterized3(windowId, FONT_NORMAL, x, 1 + line * 16, sOptionTextColors, 0, str);
}

static void PrintRightAligned(u8 windowId, u8 fontId, const u8 *str, u8 right, u8 y, const u8 *colors)
{
    AddTextPrinterParameterized3(windowId, fontId, right - GetStringWidth(fontId, str, -1), y, colors, 0, str);
}

static void PrintTitle(const u8 *str)
{
    FillWindowPixelBuffer(MENU_WIN_TITLE, PIXEL_FILL(0));
    AddTextPrinterParameterized3(MENU_WIN_TITLE, FONT_NORMAL, 2, 1, sOptionTextColors, 0, str);
    PutWindowTilemap(MENU_WIN_TITLE);
    CopyWindowToVram(MENU_WIN_TITLE, COPYWIN_FULL);
}

static void PrintInfo(const u8 *str)
{
    FillWindowPixelBuffer(MENU_WIN_INFO, PIXEL_FILL(0));
    AddTextPrinterParameterized3(MENU_WIN_INFO, FONT_NORMAL, 2, 5, sOptionTextColors, 0, str);
    CopyWindowToVram(MENU_WIN_INFO, COPYWIN_GFX);
}

// None if the cursor is on a button
static void PrintSpecies(u8 windowId, struct Pokemon *mon)
{
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    if (mon != NULL)
        PrintRightAligned(windowId, FONT_NORMAL, gSpeciesNames[GetMonData(mon, MON_DATA_SPECIES, NULL)], 86, 1, sSpeciesNameTextColors);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void PrintCategory(struct Pokemon *mon)
{
    FillWindowPixelBuffer(MENU_WIN_MON_CATEGORY, PIXEL_FILL(0));
    if (mon != NULL)
    {
        StringCopy(gStringVar4, gPokedexEntries[SpeciesToNationalPokedexNum(GetMonData(mon, MON_DATA_SPECIES, NULL))].categoryName);
        StringAppend(gStringVar4, sText_Pokemon);
        PrintRightAligned(MENU_WIN_MON_CATEGORY, FONT_NORMAL, gStringVar4, 118, 1, sOptionTextColors);
    }
    CopyWindowToVram(MENU_WIN_MON_CATEGORY, COPYWIN_GFX);
}

static u8 CreatePokeball(s16 x, bool8 selected)
{
    u8 spriteId = CreateSprite(&sSpriteTemplate_Pokeball, x, 64, 1);

    SetPokeballSelected(spriteId, selected);
    return spriteId;
}

static void SetPokeballSelected(u8 spriteId, bool8 selected)
{
    gSprites[spriteId].oam.paletteNum = IndexOfSpritePaletteTag(selected ? PALTAG_BALL_SELECTED : PALTAG_BALL_GRAY);
}

// The selected ones rock now and then
static void SpriteCB_Pokeball(struct Sprite *sprite)
{
    if (sprite->oam.paletteNum != IndexOfSpritePaletteTag(PALTAG_BALL_SELECTED))
    {
        StartSpriteAnimIfDifferent(sprite, 0);
    }
    else if (!sprite->animEnded)
    {
        StartSpriteAnimIfDifferent(sprite, 1);
    }
    else if (sprite->data[0] != 0)
    {
        sprite->data[0]--;
    }
    else if (Random() % 5 == 0)
    {
        StartSpriteAnim(sprite, 0);
        sprite->data[0] = 32;
    }
    else
    {
        StartSpriteAnim(sprite, 1);
    }
}

// A sprite placed by its top left corner
static u8 CreateCornerSprite(const struct SpriteTemplate *template, u16 tileTag, s16 x, s16 y, u8 subpriority, bool8 invisible)
{
    u8 spriteId;
    struct SpriteTemplate spriteTemplate = *template;

    spriteTemplate.tileTag = tileTag;
    spriteId = CreateSprite(&spriteTemplate, x, y, subpriority);
    gSprites[spriteId].centerToCornerVecX = 0;
    gSprites[spriteId].centerToCornerVecY = 0;
    gSprites[spriteId].invisible = invisible;
    return spriteId;
}

// The highlight of the open menu has two halves
static void SetMenuCursor(u8 leftSpriteId, u8 rightSpriteId, u8 cursorPos)
{
    gSprites[leftSpriteId].x = 176;
    gSprites[leftSpriteId].y = cursorPos * 16 + 112;
    gSprites[leftSpriteId].invisible = FALSE;
    gSprites[rightSpriteId].x = 208;
    gSprites[rightSpriteId].y = cursorPos * 16 + 112;
    gSprites[rightSpriteId].invisible = FALSE;
}

static void EraseMenu(u8 windowId, u8 leftSpriteId, u8 rightSpriteId)
{
    gSprites[leftSpriteId].invisible = TRUE;
    gSprites[rightSpriteId].invisible = TRUE;
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    CopyWindowToVram(windowId, COPYWIN_GFX);
    ClearWindowTilemap(windowId);
}

static void PrintYesNoOptions(void)
{
    PutWindowTilemap(MENU_WIN_YES_NO);
    FillWindowPixelBuffer(MENU_WIN_YES_NO, PIXEL_FILL(0));
    PrintOption(MENU_WIN_YES_NO, 7, 0, sText_Yes);
    PrintOption(MENU_WIN_YES_NO, 7, 1, sText_No);
    CopyWindowToVram(MENU_WIN_YES_NO, COPYWIN_FULL);
}

static void Task_FadeSpeciesName(u8 taskId)
{
    struct SpeciesNameFade *fade = &sSpeciesNameFade;

    switch (gTasks[taskId].tState)
    {
    case FADESTATE_INIT:
        fade->coeffDelay = 0;
        fade->coeff = 0;
        fade->fadeOut = TRUE;
        gTasks[taskId].tState = FADESTATE_RUN;
        break;
    case FADESTATE_RUN:
        if (!fade->active)
            break;
        if (fade->delay != 0)
        {
            gTasks[taskId].tState = FADESTATE_DELAY;
            break;
        }
        if (++fade->coeffDelay > 6)
        {
            fade->coeffDelay = 0;
            if (fade->fadeOut)
                fade->coeff++;
            else
                fade->coeff--;
        }
        BlendPalettes(1 << PALNUM_FADE_TEXT, fade->coeff, RGB_BLACK);
        if (fade->coeff > 5)
        {
            fade->fadeOut = FALSE;
        }
        else if (fade->coeff == 0)
        {
            gTasks[taskId].tState = FADESTATE_DELAY;
            fade->fadeOut = TRUE;
        }
        break;
    case FADESTATE_DELAY:
        if (++fade->delay > 15)
        {
            fade->delay = 0;
            gTasks[taskId].tState = FADESTATE_RUN;
        }
        break;
    }
}

static void SetSpeciesNameFadePalette(void)
{
    LoadPalette(sText_Pal, BG_PLTT_ID(PALNUM_FADE_TEXT), sizeof(sText_Pal));
    BlendPalettes(1 << PALNUM_FADE_TEXT, sSpeciesNameFade.coeff, RGB_BLACK);
}

// Makes the color that the name has now the normal one of the given text palette, for it to stay
// like that while the menu is open. Nothing else uses the red.
static void FreezeSpeciesNameColor(u8 palNum)
{
    SetSpeciesNameFadePalette();
    LoadPalette(&gPlttBufferFaded[BG_PLTT_ID(PALNUM_FADE_TEXT) + 4], BG_PLTT_ID(palNum) + 4, PLTT_SIZEOF(1));
}

static void StartSpeciesNameFade(u8 state)
{
    sSpeciesNameFade.active = FALSE;
    sSpeciesNameFade.taskId = CreateTask(Task_FadeSpeciesName, 0);
    gTasks[sSpeciesNameFade.taskId].tState = state;
}

#define tWinLeft    data[1]
#define tWinTop     data[2]
#define tWinBottom  data[3]
#define tBgSpriteId data[4]

#define sWinLeft    data[0] // 0 if another sprite takes care of the background

static void SetMonPicWindow(s16 left, s16 top, s16 bottom)
{
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(left, DISPLAY_WIDTH - left));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(top, bottom));
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_CLR | WININ_WIN0_OBJ);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0 | WINOUT_WIN01_BG1 | WINOUT_WIN01_BG2 | WINOUT_WIN01_CLR | WINOUT_WIN01_OBJ);
}

static void ShowMonPicBg(void)
{
    ShowBg(3);
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG3 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BG1 | BLDCNT_TGT2_OBJ);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(11, 4));
}

static void CreateMonSprite(struct FactoryMonPic *pic, struct Pokemon *mon, s16 x, u8 paletteSlot)
{
    u16 species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    u32 personality = GetMonData(mon, MON_DATA_PERSONALITY, NULL);
    u32 otId = GetMonData(mon, MON_DATA_OT_ID, NULL);

    pic->monSpriteId = CreateMonPicSprite_HandleDeoxys(species, otId, personality, TRUE, x, 32, paletteSlot, TAG_NONE);
    gSprites[pic->monSpriteId].centerToCornerVecX = 0;
    gSprites[pic->monSpriteId].centerToCornerVecY = 0;
}

static void CreateMonPicBgSprite(struct FactoryMonPic *pic, s16 x, s16 winLeft)
{
    pic->bgSpriteId = CreateSprite(&sSpriteTemplate_MonPicBgAnim, x, 64, 1);
    gSprites[pic->bgSpriteId].callback = SpriteCB_OpenMonPic;
    gSprites[pic->bgSpriteId].sWinLeft = winLeft;
}

static void OpenMonPic(struct FactoryMonPic *pic)
{
    CreateMonPicBgSprite(pic, 120, MON_PIC_WIN_LEFT);
    sMonPicAnimating = TRUE;
}

// Back from the summary screen, it's open from the start
static void ReshowMonPic(struct FactoryMonPic *pic, struct Pokemon *mon)
{
    pic->bgSpriteId = CreateSprite(&sSpriteTemplate_MonPicBgAnim, 120, 64, 1);
    StartSpriteAffineAnim(&gSprites[pic->bgSpriteId], MON_PIC_ANIM_OPEN);
    gSprites[pic->bgSpriteId].invisible = TRUE;
    CreateMonSprite(pic, mon, 88, 15);
}

static void CloseMonPicBg(struct FactoryMonPic *pic, s16 winLeft)
{
    u8 taskId = CreateTask(Task_CloseMonPic, 1);

    gTasks[taskId].tWinLeft = winLeft;
    gTasks[taskId].tBgSpriteId = pic->bgSpriteId;
    gTasks[taskId].func(taskId);
    sMonPicAnimating = TRUE;
}

static void CloseMonPic(struct FactoryMonPic *pic)
{
    FreeAndDestroyMonPicSprite(pic->monSpriteId);
    CloseMonPicBg(pic, MON_PIC_WIN_LEFT);
}

// At once, to open the summary screen
static void HideMonPic(struct FactoryMonPic *pic)
{
    FreeAndDestroyMonPicSprite(pic->monSpriteId);
    FreeOamMatrix(gSprites[pic->bgSpriteId].oam.matrixNum);
    DestroySprite(&gSprites[pic->bgSpriteId]);
}

static void SpriteCB_OpenMonPic(struct Sprite *sprite)
{
    if (sprite->affineAnimEnded)
    {
        sprite->invisible = TRUE;
        sprite->callback = SpriteCallbackDummy;
        if (sprite->sWinLeft != 0)
        {
            u8 taskId = CreateTask(Task_OpenMonPic, 1);

            gTasks[taskId].tWinLeft = sprite->sWinLeft;
            gTasks[taskId].func(taskId);
        }
    }
}

static void SpriteCB_CloseMonPic(struct Sprite *sprite)
{
    if (sprite->affineAnimEnded)
    {
        FreeOamMatrix(sprite->oam.matrixNum);
        DestroySprite(sprite);
        sMonPicAnimating = FALSE;
    }
}

static void StartClosingMonPicSprite(u8 spriteId)
{
    gSprites[spriteId].invisible = FALSE;
    gSprites[spriteId].callback = SpriteCB_CloseMonPic;
    StartSpriteAffineAnim(&gSprites[spriteId], MON_PIC_ANIM_CLOSING);
}

static void Task_OpenMonPic(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tWinTop = 64;
        task->tWinBottom = 65;
        SetMonPicWindow(task->tWinLeft, task->tWinTop, task->tWinBottom);
        task->tState++;
        break;
    case 1:
        ShowMonPicBg();
        task->tState++;
        break;
    case 2:
        task->tWinTop -= 4;
        task->tWinBottom += 4;
        if (task->tWinTop <= 32 || task->tWinBottom >= 96)
        {
            task->tWinTop = 32;
            task->tWinBottom = 96;
            task->tState++;
        }
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(task->tWinTop, task->tWinBottom));
        break;
    default:
        if (task->tWinLeft == MON_PIC_WIN_LEFT_ALL)
            Select_CreateChosenMonsSprites();
        else if (sFactorySelectScreen != NULL)
            CreateMonSprite(&sFactorySelectScreen->monPics[1], &sFactorySelectScreen->party[sFactorySelectScreen->cursorPos], 88, 15);
        else
            CreateMonSprite(&sFactorySwapScreen->monPic, Swap_GetMonAtCursor(), 88, 15);
        sMonPicAnimating = FALSE;
        DestroyTask(taskId);
        break;
    }
}

static void Task_CloseMonPic(u8 taskId)
{
    s32 i;
    struct Task *task = &gTasks[taskId];

    switch (task->tState)
    {
    case 0:
        task->tWinTop = 32;
        task->tWinBottom = 96;
        SetMonPicWindow(task->tWinLeft, task->tWinTop, task->tWinBottom);
        task->tState++;
        break;
    case 1:
        task->tWinTop += 4;
        task->tWinBottom -= 4;
        if (task->tWinTop >= 64 || task->tWinBottom <= 65)
        {
            task->tWinTop = 64;
            task->tWinBottom = 65;
            task->tState++;
        }
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(task->tWinTop, task->tWinBottom));
        break;
    default:
        HideBg(3);
        ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON);
        if (task->tWinLeft == MON_PIC_WIN_LEFT_ALL)
        {
            for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
                StartClosingMonPicSprite(sFactorySelectScreen->monPics[i].bgSpriteId);
        }
        else
        {
            StartClosingMonPicSprite(task->tBgSpriteId);
        }
        DestroyTask(taskId);
        break;
    }
}

#undef tWinLeft
#undef tWinTop
#undef tWinBottom
#undef tBgSpriteId
#undef sWinLeft

void DoBattleFactorySelectScreen(void)
{
    s32 i;

    CleanupOverworldWindowsAndTilemaps();
    sFactorySelectScreen = AllocZeroed(sizeof(*sFactorySelectScreen));
    sFactorySelectScreen->nextSelectedId = 1;
    for (i = 0; i < SELECTABLE_MONS_COUNT; i++)
        sFactorySelectScreen->mons[i].monId = CreateFactoryRentalChoice(i, &sFactorySelectScreen->party[i]);
    sMonPicAnimating = FALSE;
    SetMainCallback2(CB2_InitSelectScreen);
}

static void CB2_InitSelectScreen(void)
{
    u8 taskId;

    if (!InitFactoryScreen(sSelect_WindowTemplates))
        return;

    if (sFactorySelectScreen->fromSummaryScreen)
        sFactorySelectScreen->cursorPos = GetLastViewedMonIndex();
    Select_InitAllSprites();
    PrintTitle(sText_RentalPokemon);
    Select_PrintSelectMonString();
    PutWindowTilemap(MENU_WIN_INFO);
    Select_PrintMonAtCursor();
    PutWindowTilemap(MENU_WIN_MON_CATEGORY);
    PutWindowTilemap(MENU_WIN_SPECIES);
    CopyWindowToVram(MENU_WIN_SPECIES, COPYWIN_MAP);

    if (!sFactorySelectScreen->fromSummaryScreen)
    {
        StartSpeciesNameFade(FADESTATE_INIT);
        taskId = CreateTask(Select_Task_HandleChooseMons, 0);
        gTasks[taskId].tState = STATE_CHOOSE_MONS_INIT;
    }
    else
    {
        FreezeSpeciesNameColor(PALNUM_FADE_TEXT);
        ReshowMonPic(&sFactorySelectScreen->monPics[1], &sFactorySelectScreen->party[sFactorySelectScreen->cursorPos]);
        StartSpeciesNameFade(FADESTATE_RUN);
        taskId = CreateTask(Select_Task_HandleMenu, 0);
        gTasks[taskId].tState = STATE_MENU_RESHOW;
    }
    ShowFactoryScreen(sFactorySelectScreen->fromSummaryScreen);
    SetMainCallback2(CB2_FactoryScreen);
}

static void Select_InitAllSprites(void)
{
    s32 i;
    struct FactorySelectScreen *screen = sFactorySelectScreen;

    for (i = 0; i < SELECTABLE_MONS_COUNT; i++)
        screen->mons[i].ballSpriteId = CreatePokeball(35 * i + 32, screen->mons[i].selectedId != 0);
    screen->cursorSpriteId = CreateSprite(&sSpriteTemplate_Arrow, 35 * screen->cursorPos + 32, 88, 0);
    screen->menuCursor1SpriteId = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_MENU_HIGHLIGHT_LEFT, 176, 112, 0, TRUE);
    screen->menuCursor2SpriteId = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_MENU_HIGHLIGHT_RIGHT, 208, 112, 0, TRUE);
}

static void Select_PrintSelectMonString(void)
{
    static const u8 *const sTexts[] =
    {
        sText_SelectFirst,
        sText_SelectSecond,
        sText_SelectThird,
        sText_TheseThreeOkay,
    };

    PrintInfo(sTexts[sFactorySelectScreen->nextSelectedId - 1]);
}

static void Select_PrintMonAtCursor(void)
{
    struct Pokemon *mon = &sFactorySelectScreen->party[sFactorySelectScreen->cursorPos];

    PrintCategory(mon);
    PrintSpecies(MENU_WIN_SPECIES, mon);
}

static void Select_MoveCursor(s8 direction)
{
    PlaySE(SE_SELECT);
    sFactorySelectScreen->cursorPos = WrapCursor(sFactorySelectScreen->cursorPos, direction, SELECTABLE_MONS_COUNT);
    gSprites[sFactorySelectScreen->cursorSpriteId].x = 35 * sFactorySelectScreen->cursorPos + 32;
    Select_PrintMonAtCursor();
}

static void Select_SetMenuCursor(u8 cursorPos)
{
    SetMenuCursor(sFactorySelectScreen->menuCursor1SpriteId, sFactorySelectScreen->menuCursor2SpriteId, cursorPos);
}

static void Select_EraseMenu(u8 windowId)
{
    EraseMenu(windowId, sFactorySelectScreen->menuCursor1SpriteId, sFactorySelectScreen->menuCursor2SpriteId);
}

static void Select_ShowMenuOptions(void)
{
    bool8 selected = sFactorySelectScreen->mons[sFactorySelectScreen->cursorPos].selectedId != 0;

    if (!sFactorySelectScreen->fromSummaryScreen)
        sFactorySelectScreen->menuCursorPos = 0;
    Select_SetMenuCursor(sFactorySelectScreen->menuCursorPos);
    PutWindowTilemap(MENU_WIN_OPTIONS);
    FillWindowPixelBuffer(MENU_WIN_OPTIONS, PIXEL_FILL(0));
    PrintOption(MENU_WIN_OPTIONS, 7, 0, sText_Summary);
    PrintOption(MENU_WIN_OPTIONS, 7, 1, selected ? sText_Deselect : sText_Rent);
    PrintOption(MENU_WIN_OPTIONS, 7, 2, sText_Others);
    CopyWindowToVram(MENU_WIN_OPTIONS, COPYWIN_FULL);
}

static void Select_ToggleMonAtCursor(void)
{
    s32 i;
    struct FactorySelectScreen *screen = sFactorySelectScreen;
    struct FactorySelectableMon *mon = &screen->mons[screen->cursorPos];

    if (mon->selectedId != 0)
    {
        for (i = 0; i < SELECTABLE_MONS_COUNT; i++)
        {
            if (screen->mons[i].selectedId > mon->selectedId)
                screen->mons[i].selectedId--;
        }
        mon->selectedId = 0;
        screen->nextSelectedId--;
    }
    else
    {
        mon->selectedId = screen->nextSelectedId++;
    }
    SetPokeballSelected(mon->ballSpriteId, mon->selectedId != 0);
    Select_PrintSelectMonString();
}

static void Select_ReturnToChooseMons(u8 taskId)
{
    sSpeciesNameFade.active = TRUE;
    gTasks[taskId].tState = STATE_CHOOSE_MONS_HANDLE_INPUT;
    gTasks[taskId].func = Select_Task_HandleChooseMons;
}

static void Select_Task_HandleChooseMons(u8 taskId)
{
    if (sMonPicAnimating)
        return;

    switch (gTasks[taskId].tState)
    {
    case STATE_CHOOSE_MONS_INIT:
        if (!gPaletteFade.active)
            Select_ReturnToChooseMons(taskId);
        break;
    case STATE_CHOOSE_MONS_HANDLE_INPUT:
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            sSpeciesNameFade.active = FALSE;
            gTasks[taskId].tState = STATE_MENU_INIT;
            gTasks[taskId].func = Select_Task_HandleMenu;
        }
        else if (JOY_REPT(DPAD_LEFT))
        {
            Select_MoveCursor(-1);
        }
        else if (JOY_REPT(DPAD_RIGHT))
        {
            Select_MoveCursor(1);
        }
        break;
    }
}

static void Select_MoveMenuCursor(s8 direction)
{
    PlaySE(SE_SELECT);
    sFactorySelectScreen->menuCursorPos = WrapCursor(sFactorySelectScreen->menuCursorPos, direction, ARRAY_COUNT(sSelect_MenuOptionFuncs));
    Select_SetMenuCursor(sFactorySelectScreen->menuCursorPos);
}

static void Select_Task_HandleMenu(u8 taskId)
{
    switch (gTasks[taskId].tState)
    {
    case STATE_MENU_INIT:
        OpenMonPic(&sFactorySelectScreen->monPics[1]);
        gTasks[taskId].tState = STATE_MENU_SHOW_OPTIONS;
        break;
    case STATE_MENU_SHOW_OPTIONS:
        if (!sMonPicAnimating)
        {
            Select_ShowMenuOptions();
            gTasks[taskId].tState = STATE_MENU_HANDLE_INPUT;
        }
        break;
    case STATE_MENU_RESHOW:
        Select_ShowMenuOptions();
        sFactorySelectScreen->fromSummaryScreen = FALSE;
        gTasks[taskId].tState = STATE_MENU_REINIT;
        break;
    case STATE_MENU_REINIT:
        if (!gPaletteFade.active)
        {
            SetSpeciesNameFadePalette();
            gTasks[taskId].tState = STATE_MENU_HANDLE_INPUT;
        }
        break;
    case STATE_MENU_HANDLE_INPUT:
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            sSelect_MenuOptionFuncs[sFactorySelectScreen->menuCursorPos](taskId);
        }
        else if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            Select_OptionOthers(taskId);
        }
        else if (JOY_REPT(DPAD_UP))
        {
            Select_MoveMenuCursor(-1);
        }
        else if (JOY_REPT(DPAD_DOWN))
        {
            Select_MoveMenuCursor(1);
        }
        break;
    }
}

static void Select_OptionSummary(u8 taskId)
{
    gTasks[taskId].tState = STATE_SUMMARY_FADE;
    gTasks[taskId].func = Select_Task_OpenSummaryScreen;
}

static void Select_OptionRentDeselect(u8 taskId)
{
    CloseMonPic(&sFactorySelectScreen->monPics[1]);
    Select_EraseMenu(MENU_WIN_OPTIONS);
    Select_ToggleMonAtCursor();
    if (sFactorySelectScreen->nextSelectedId > FRONTIER_PARTY_SIZE)
    {
        gTasks[taskId].tState = STATE_YESNO_SHOW_MONS;
        gTasks[taskId].func = Select_Task_HandleYesNo;
    }
    else
    {
        Select_ReturnToChooseMons(taskId);
    }
}

static void Select_OptionOthers(u8 taskId)
{
    CloseMonPic(&sFactorySelectScreen->monPics[1]);
    Select_EraseMenu(MENU_WIN_OPTIONS);
    Select_ReturnToChooseMons(taskId);
}

static void Select_Task_OpenSummaryScreen(u8 taskId)
{
    switch (gTasks[taskId].tState)
    {
    case STATE_SUMMARY_FADE:
        FreezeSpeciesNameColor(PALNUM_FADE_TEXT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].tState = STATE_SUMMARY_CLEAN;
        break;
    case STATE_SUMMARY_CLEAN:
        if (!gPaletteFade.active)
        {
            HideMonPic(&sFactorySelectScreen->monPics[1]);
            FreeFactoryScreen();
            sFactorySelectScreen->fromSummaryScreen = TRUE;
            ShowPokemonSummaryScreen(sFactorySelectScreen->party, sFactorySelectScreen->cursorPos, SELECTABLE_MONS_COUNT - 1, CB2_InitSelectScreen, PSS_MODE_NORMAL);
            DestroyTask(taskId);
        }
        break;
    }
}

static void Select_CreateChosenMonsSprites(void)
{
    s32 i;

    for (i = 0; i < SELECTABLE_MONS_COUNT; i++)
    {
        u8 selectedId = sFactorySelectScreen->mons[i].selectedId;

        if (selectedId != 0)
            CreateMonSprite(&sFactorySelectScreen->monPics[selectedId - 1], &sFactorySelectScreen->party[i], 72 * selectedId - 56, 12 + selectedId);
    }
}

static void Select_ShowChosenMons(void)
{
    CreateMonPicBgSprite(&sFactorySelectScreen->monPics[1], 120, MON_PIC_WIN_LEFT_ALL);
    CreateMonPicBgSprite(&sFactorySelectScreen->monPics[0], 44, 0);
    CreateMonPicBgSprite(&sFactorySelectScreen->monPics[2], 196, 0);
    sMonPicAnimating = TRUE;
}

static void Select_HideChosenMons(void)
{
    s32 i;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        FreeAndDestroyMonPicSprite(sFactorySelectScreen->monPics[i].monSpriteId);
    CloseMonPicBg(&sFactorySelectScreen->monPics[1], MON_PIC_WIN_LEFT_ALL);
}

static void Select_MoveYesNoCursor(void)
{
    PlaySE(SE_SELECT);
    sFactorySelectScreen->yesNoCursorPos ^= 1;
    Select_SetMenuCursor(sFactorySelectScreen->yesNoCursorPos);
}

// Whether the three Pokémon chosen are right
static void Select_Task_HandleYesNo(u8 taskId)
{
    if (sMonPicAnimating)
        return;

    switch (gTasks[taskId].tState)
    {
    case STATE_YESNO_SHOW_MONS:
        Select_ShowChosenMons();
        gTasks[taskId].tState = STATE_YESNO_SHOW_OPTIONS;
        break;
    case STATE_YESNO_SHOW_OPTIONS:
        sFactorySelectScreen->yesNoCursorPos = 0;
        Select_SetMenuCursor(0);
        PrintYesNoOptions();
        gTasks[taskId].tState = STATE_YESNO_HANDLE_INPUT;
        break;
    case STATE_YESNO_HANDLE_INPUT:
        if (JOY_NEW(A_BUTTON) && sFactorySelectScreen->yesNoCursorPos == 0)
        {
            PlaySE(SE_SELECT);
            Select_HideChosenMons();
            gTasks[taskId].tState = 0;
            gTasks[taskId].func = Select_Task_Exit;
        }
        else if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            // The last one goes back
            PlaySE(SE_SELECT);
            Select_HideChosenMons();
            Select_EraseMenu(MENU_WIN_YES_NO);
            Select_ToggleMonAtCursor();
            Select_ReturnToChooseMons(taskId);
        }
        else if (JOY_REPT(DPAD_UP) || JOY_REPT(DPAD_DOWN))
        {
            Select_MoveYesNoCursor();
        }
        break;
    }
}

static void Select_Task_Exit(u8 taskId)
{
    s32 i;

    if (sMonPicAnimating)
        return;

    switch (gTasks[taskId].tState)
    {
    case 0:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].tState++;
        break;
    case 1:
        if (!gPaletteFade.active)
        {
            for (i = 0; i < SELECTABLE_MONS_COUNT; i++)
            {
                if (sFactorySelectScreen->mons[i].selectedId != 0)
                    SetFactoryRental(sFactorySelectScreen->mons[i].selectedId - 1, sFactorySelectScreen->mons[i].monId, &sFactorySelectScreen->party[i]);
            }
            DestroyTask(taskId);
            ExitFactoryScreen();
        }
        break;
    }
}

void DoBattleFactorySwapScreen(void)
{
    CleanupOverworldWindowsAndTilemaps();
    sFactorySwapScreen = AllocZeroed(sizeof(*sFactorySwapScreen));
    sMonPicAnimating = FALSE;
    Swap_InitActions(FALSE);
    SetMainCallback2(CB2_InitSwapScreen);
}

static void CB2_InitSwapScreen(void)
{
    u8 taskId;

    if (!InitFactoryScreen(sSwap_WindowTemplates))
        return;

    if (sFactorySwapScreen->fromSummaryScreen)
        sFactorySwapScreen->cursorPos = GetLastViewedMonIndex();
    Swap_InitAllSprites();
    PrintTitle(sText_PokemonSwap);
    PrintInfo(sText_SelectToSwap);
    PutWindowTilemap(MENU_WIN_INFO);
    PrintCategory(Swap_GetMonAtCursor());
    PutWindowTilemap(MENU_WIN_MON_CATEGORY);
    PutWindowTilemap(MENU_WIN_SPECIES);
    CopyWindowToVram(MENU_WIN_SPECIES, COPYWIN_MAP);
    PutWindowTilemap(MENU_WIN_OPTIONS);

    if (!sFactorySwapScreen->fromSummaryScreen)
    {
        PrintSpecies(MENU_WIN_SPECIES, Swap_GetMonAtCursor());
        Swap_PrintButtonText(SWAPACTION_CANCEL, MENU_WIN_OPTIONS);
        StartSpeciesNameFade(FADESTATE_INIT);
        taskId = CreateTask(Swap_Task_HandleChooseMons, 0);
        gTasks[taskId].tState = STATE_CHOOSE_MONS_INIT;
    }
    else
    {
        Swap_PrintSpeciesAtFade();
        ReshowMonPic(&sFactorySwapScreen->monPic, Swap_GetMonAtCursor());
        StartSpeciesNameFade(FADESTATE_RUN);
        taskId = CreateTask(Swap_Task_HandleMenu, 0);
        gTasks[taskId].tState = STATE_MENU_RESHOW;
    }
    CopyBgTilemapBufferToVram(0);
    ShowFactoryScreen(sFactorySwapScreen->fromSummaryScreen);
    SetMainCallback2(CB2_FactoryScreen);
}

static void Swap_InitActions(bool8 inEnemyScreen)
{
    sFactorySwapScreen->inEnemyScreen = inEnemyScreen;
    sFactorySwapScreen->cursorPos = 0;
    if (inEnemyScreen)
    {
        sFactorySwapScreen->actionsCount = ARRAY_COUNT(sSwap_EnemyScreenActions);
        sFactorySwapScreen->actionsData = sSwap_EnemyScreenActions;
    }
    else
    {
        sFactorySwapScreen->actionsCount = ARRAY_COUNT(sSwap_PlayerScreenActions);
        sFactorySwapScreen->actionsData = sSwap_PlayerScreenActions;
    }
}

// NULL if it's on a button
static struct Pokemon *Swap_GetMonAtCursor(void)
{
    u8 cursorPos = sFactorySwapScreen->cursorPos;

    if (cursorPos >= FRONTIER_PARTY_SIZE)
        return NULL;
    return sFactorySwapScreen->inEnemyScreen ? &gEnemyParty[cursorPos] : &gPlayerParty[cursorPos];
}

static s16 Swap_GetBallX(u8 i)
{
    return i * 48 + 72;
}

// The buttons wait off screen when they aren't shown
#define BUTTON_X_HIDDEN DISPLAY_WIDTH

static s16 Swap_GetButtonX(u8 actionId)
{
    return actionId == SWAPACTION_PKMN_FOR_SWAP ? 160 : 192;
}

static void Swap_SetButtonX(u8 actionId, s16 x)
{
    s32 i;
    struct FactorySwapScreen *screen = sFactorySwapScreen;

    for (i = 0; i < 2; i++)
    {
        if (actionId == SWAPACTION_PKMN_FOR_SWAP)
        {
            gSprites[screen->pkmnForSwapButtonSpriteIds[i][0]].x = x;
            gSprites[screen->pkmnForSwapButtonSpriteIds[i][1]].x = x + 16;
            gSprites[screen->pkmnForSwapButtonSpriteIds[i][2]].x = x + 48;
        }
        else
        {
            gSprites[screen->cancelButtonSpriteIds[i][0]].x = x;
            gSprites[screen->cancelButtonSpriteIds[i][1]].x = x + 16;
        }
    }
}

// SWAPACTION_MON for none
static void Swap_HighlightButton(u8 actionId)
{
    s32 i;

    for (i = 0; i < (s32)ARRAY_COUNT(sFactorySwapScreen->pkmnForSwapButtonSpriteIds[1]); i++)
        gSprites[sFactorySwapScreen->pkmnForSwapButtonSpriteIds[1][i]].invisible = (actionId != SWAPACTION_PKMN_FOR_SWAP);
    for (i = 0; i < (s32)ARRAY_COUNT(sFactorySwapScreen->cancelButtonSpriteIds[1]); i++)
        gSprites[sFactorySwapScreen->cancelButtonSpriteIds[1][i]].invisible = (actionId != SWAPACTION_CANCEL);
}

static void Swap_InitAllSprites(void)
{
    s32 i;
    struct FactorySwapScreen *screen = sFactorySwapScreen;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        screen->ballSpriteIds[i] = CreatePokeball(Swap_GetBallX(i), TRUE);
    screen->cursorSpriteId = CreateSprite(&sSpriteTemplate_Arrow, Swap_GetBallX(screen->cursorPos), 88, 0);
    screen->menuCursor1SpriteId = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_MENU_HIGHLIGHT_LEFT, 176, 112, 0, TRUE);
    screen->menuCursor2SpriteId = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_MENU_HIGHLIGHT_RIGHT, 208, 112, 0, TRUE);

    screen->pkmnForSwapButtonSpriteIds[0][0] = CreateCornerSprite(&sSpriteTemplate_Arrow, GFXTAG_ACTION_BOX_LEFT, 0, 120, 10, FALSE);
    screen->pkmnForSwapButtonSpriteIds[0][1] = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_ACTION_BOX_RIGHT, 0, 120, 10, FALSE);
    screen->pkmnForSwapButtonSpriteIds[0][2] = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_ACTION_BOX_RIGHT, 0, 120, 10, FALSE);
    screen->pkmnForSwapButtonSpriteIds[1][0] = CreateCornerSprite(&sSpriteTemplate_Arrow, GFXTAG_ACTION_HIGHLIGHT_LEFT, 0, 120, 1, TRUE);
    screen->pkmnForSwapButtonSpriteIds[1][1] = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_ACTION_HIGHLIGHT_MIDDLE, 0, 120, 1, TRUE);
    screen->pkmnForSwapButtonSpriteIds[1][2] = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_ACTION_HIGHLIGHT_RIGHT, 0, 120, 1, TRUE);
    screen->cancelButtonSpriteIds[0][0] = CreateCornerSprite(&sSpriteTemplate_Arrow, GFXTAG_ACTION_BOX_LEFT, 0, 144, 10, FALSE);
    screen->cancelButtonSpriteIds[0][1] = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_ACTION_BOX_RIGHT, 0, 144, 10, FALSE);
    screen->cancelButtonSpriteIds[1][0] = CreateCornerSprite(&sSpriteTemplate_Arrow, GFXTAG_ACTION_HIGHLIGHT_LEFT, 0, 144, 1, TRUE);
    screen->cancelButtonSpriteIds[1][1] = CreateCornerSprite(&sSpriteTemplate_MenuHighlight, GFXTAG_ACTION_HIGHLIGHT_RIGHT, 0, 144, 1, TRUE);
    Swap_SetButtonX(SWAPACTION_PKMN_FOR_SWAP, BUTTON_X_HIDDEN);
    Swap_SetButtonX(SWAPACTION_CANCEL, screen->fromSummaryScreen ? BUTTON_X_HIDDEN : Swap_GetButtonX(SWAPACTION_CANCEL));
}

static void Swap_PrintButtonText(u8 actionId, u8 windowId)
{
    const u8 *str = actionId == SWAPACTION_PKMN_FOR_SWAP ? sText_PkmnForSwap : sText_Cancel;
    u8 y = actionId == SWAPACTION_PKMN_FOR_SWAP ? 8 : 32;

    // It starts a line below the other window
    if (windowId == SWAP_WIN_ACTION_FADE)
        y -= 8;
    PrintRightAligned(windowId, FONT_SMALL, str, 70, y, sOptionTextColors);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void Swap_PrintFadingButtonTexts(void)
{
    FillWindowPixelBuffer(SWAP_WIN_ACTION_FADE, PIXEL_FILL(0));
    if (sFactorySwapScreen->inEnemyScreen)
        Swap_PrintButtonText(SWAPACTION_PKMN_FOR_SWAP, SWAP_WIN_ACTION_FADE);
    Swap_PrintButtonText(SWAPACTION_CANCEL, SWAP_WIN_ACTION_FADE);
    PutWindowTilemap(SWAP_WIN_ACTION_FADE);
    CopyWindowToVram(SWAP_WIN_ACTION_FADE, COPYWIN_FULL);
}

static void ClearWindow(u8 windowId)
{
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void Swap_PrintSpeciesAtFade(void)
{
    FreezeSpeciesNameColor(PALNUM_TEXT);
    PrintSpecies(SWAP_WIN_SPECIES_AT_FADE, Swap_GetMonAtCursor());
    PutWindowTilemap(SWAP_WIN_SPECIES_AT_FADE);
    CopyWindowToVram(SWAP_WIN_SPECIES_AT_FADE, COPYWIN_FULL);
    ClearWindow(MENU_WIN_SPECIES);
}

static void Swap_PrintSpeciesInFadePalette(void)
{
    SetSpeciesNameFadePalette();
    PrintSpecies(MENU_WIN_SPECIES, Swap_GetMonAtCursor());
}

static void Swap_SetMenuCursor(u8 cursorPos)
{
    SetMenuCursor(sFactorySwapScreen->menuCursor1SpriteId, sFactorySwapScreen->menuCursor2SpriteId, cursorPos);
}

static void Swap_EraseMenu(u8 windowId)
{
    EraseMenu(windowId, sFactorySwapScreen->menuCursor1SpriteId, sFactorySwapScreen->menuCursor2SpriteId);
}

static void Swap_ShowMenuOptions(void)
{
    if (!sFactorySwapScreen->fromSummaryScreen)
        sFactorySwapScreen->menuCursorPos = 0;
    Swap_SetMenuCursor(sFactorySwapScreen->menuCursorPos);
    PutWindowTilemap(MENU_WIN_OPTIONS);
    FillWindowPixelBuffer(MENU_WIN_OPTIONS, PIXEL_FILL(0));
    PrintOption(MENU_WIN_OPTIONS, 15, 0, sText_Summary);
    PrintOption(MENU_WIN_OPTIONS, 15, 1, sText_Swap);
    PrintOption(MENU_WIN_OPTIONS, 15, 2, sText_Rechoose);
    CopyWindowToVram(MENU_WIN_OPTIONS, COPYWIN_FULL);
}

static void Swap_MoveCursorTo(u8 cursorPos)
{
    struct FactorySwapScreen *screen = sFactorySwapScreen;

    PlaySE(SE_SELECT);
    screen->cursorPos = cursorPos;
    gSprites[screen->cursorSpriteId].invisible = (cursorPos >= FRONTIER_PARTY_SIZE);
    if (cursorPos < FRONTIER_PARTY_SIZE)
        gSprites[screen->cursorSpriteId].x = Swap_GetBallX(cursorPos);
    Swap_HighlightButton(screen->actionsData[cursorPos].id);
    PrintCategory(Swap_GetMonAtCursor());
    PrintSpecies(MENU_WIN_SPECIES, Swap_GetMonAtCursor());
}

// Up and down go between the Pokémon and the buttons
static u8 Swap_GetVerticalCursorPos(s8 direction)
{
    u8 cursorPos = sFactorySwapScreen->cursorPos;

    if (cursorPos >= FRONTIER_PARTY_SIZE)
        return WrapCursor(cursorPos, direction, sFactorySwapScreen->actionsCount);
    return direction > 0 ? FRONTIER_PARTY_SIZE : sFactorySwapScreen->actionsCount - 1;
}

#define tSaidYes           data[1]
#define tFollowUpTaskState data[5]
#define FOLLOW_UP_FUNC_ARG 6 // Takes two

static void Swap_SetFollowUp(u8 taskId, TaskFunc func, s16 state)
{
    SetWordTaskArg(taskId, FOLLOW_UP_FUNC_ARG, (u32)func);
    gTasks[taskId].tFollowUpTaskState = state;
}

static void Swap_RunFollowUp(u8 taskId)
{
    gTasks[taskId].tState = gTasks[taskId].tFollowUpTaskState;
    gTasks[taskId].func = (TaskFunc)GetWordTaskArg(taskId, FOLLOW_UP_FUNC_ARG);
}

// The buttons leave, and then the given function goes on
static void Swap_TransitionOutTo(u8 taskId, TaskFunc func, s16 state)
{
    Swap_SetFollowUp(taskId, func, state);
    gTasks[taskId].tState = 0;
    gTasks[taskId].func = Swap_Task_ScreenInfoTransitionOut;
}

static void Swap_ReturnToChooseMons(u8 taskId)
{
    Swap_SetFollowUp(taskId, Swap_Task_HandleChooseMons, STATE_CHOOSE_MONS_HANDLE_INPUT);
    gTasks[taskId].tState = 0;
    gTasks[taskId].func = Swap_Task_ScreenInfoTransitionIn;
}

static void Swap_Task_HandleChooseMons(u8 taskId)
{
    u8 cursorPos = sFactorySwapScreen->cursorPos;

    switch (gTasks[taskId].tState)
    {
    case STATE_CHOOSE_MONS_INIT:
        if (!gPaletteFade.active)
        {
            sSpeciesNameFade.active = TRUE;
            gTasks[taskId].tState = STATE_CHOOSE_MONS_HANDLE_INPUT;
        }
        break;
    case STATE_CHOOSE_MONS_HANDLE_INPUT:
        if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            PlaySE(SE_SELECT);
            sSpeciesNameFade.active = FALSE;
            Swap_PrintSpeciesAtFade();
            if (JOY_NEW(A_BUTTON))
                sFactorySwapScreen->actionsData[cursorPos].func(taskId);
            else
                Swap_ActionCancel(taskId);
        }
        else if (JOY_REPT(DPAD_LEFT))
        {
            Swap_MoveCursorTo(WrapCursor(cursorPos, -1, sFactorySwapScreen->actionsCount));
        }
        else if (JOY_REPT(DPAD_RIGHT))
        {
            Swap_MoveCursorTo(WrapCursor(cursorPos, 1, sFactorySwapScreen->actionsCount));
        }
        else if (JOY_REPT(DPAD_UP))
        {
            Swap_MoveCursorTo(Swap_GetVerticalCursorPos(-1));
        }
        else if (JOY_REPT(DPAD_DOWN))
        {
            Swap_MoveCursorTo(Swap_GetVerticalCursorPos(1));
        }
        break;
    }
}

static void Swap_ActionMon(u8 taskId)
{
    if (sFactorySwapScreen->inEnemyScreen)
        Swap_TransitionOutTo(taskId, Swap_AskAcceptMon, 0);
    else
        Swap_TransitionOutTo(taskId, Swap_Task_HandleMenu, STATE_MENU_INIT);
}

// Back to the player's Pokémon
static void Swap_ActionPkmnForSwap(u8 taskId)
{
    Swap_TransitionOutTo(taskId, Swap_Task_SwitchPartyScreen, 0);
}

static void Swap_ActionCancel(u8 taskId)
{
    Swap_TransitionOutTo(taskId, Swap_AskQuitSwapping, 0);
}

static void Swap_MoveMenuCursor(s8 direction)
{
    PlaySE(SE_SELECT);
    sFactorySwapScreen->menuCursorPos = WrapCursor(sFactorySwapScreen->menuCursorPos, direction, ARRAY_COUNT(sSwap_MenuOptionFuncs));
    Swap_SetMenuCursor(sFactorySwapScreen->menuCursorPos);
}

static void Swap_Task_HandleMenu(u8 taskId)
{
    switch (gTasks[taskId].tState)
    {
    case STATE_MENU_INIT:
        OpenMonPic(&sFactorySwapScreen->monPic);
        gTasks[taskId].tState = STATE_MENU_SHOW_OPTIONS;
        break;
    case STATE_MENU_SHOW_OPTIONS:
        if (!sMonPicAnimating)
        {
            Swap_ShowMenuOptions();
            gTasks[taskId].tState = STATE_MENU_HANDLE_INPUT;
        }
        break;
    case STATE_MENU_RESHOW:
        Swap_ShowMenuOptions();
        sFactorySwapScreen->fromSummaryScreen = FALSE;
        gTasks[taskId].tState = STATE_MENU_REINIT;
        break;
    case STATE_MENU_REINIT:
        if (!gPaletteFade.active)
            gTasks[taskId].tState = STATE_MENU_HANDLE_INPUT;
        break;
    case STATE_MENU_HANDLE_INPUT:
        if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            sSwap_MenuOptionFuncs[sFactorySwapScreen->menuCursorPos](taskId);
        }
        else if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            Swap_OptionRechoose(taskId);
        }
        else if (JOY_REPT(DPAD_UP))
        {
            Swap_MoveMenuCursor(-1);
        }
        else if (JOY_REPT(DPAD_DOWN))
        {
            Swap_MoveMenuCursor(1);
        }
        break;
    }
}

static void Swap_OptionSummary(u8 taskId)
{
    gTasks[taskId].tState = STATE_SUMMARY_FADE;
    gTasks[taskId].func = Swap_Task_OpenSummaryScreen;
}

static void Swap_OptionSwap(u8 taskId)
{
    CloseMonPic(&sFactorySwapScreen->monPic);
    Swap_EraseMenu(MENU_WIN_OPTIONS);
    sFactorySwapScreen->playerMonId = sFactorySwapScreen->cursorPos;
    gTasks[taskId].tState = 0;
    gTasks[taskId].func = Swap_Task_SwitchPartyScreen;
}

static void Swap_OptionRechoose(u8 taskId)
{
    CloseMonPic(&sFactorySwapScreen->monPic);
    Swap_EraseMenu(MENU_WIN_OPTIONS);
    Swap_ReturnToChooseMons(taskId);
}

static void Swap_Task_OpenSummaryScreen(u8 taskId)
{
    switch (gTasks[taskId].tState)
    {
    case STATE_SUMMARY_FADE:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].tState = STATE_SUMMARY_CLEAN;
        break;
    case STATE_SUMMARY_CLEAN:
        if (!gPaletteFade.active)
        {
            HideMonPic(&sFactorySwapScreen->monPic);
            FreeFactoryScreen();
            sFactorySwapScreen->fromSummaryScreen = TRUE;
            ShowPokemonSummaryScreen(gPlayerParty, sFactorySwapScreen->cursorPos, FRONTIER_PARTY_SIZE - 1, CB2_InitSwapScreen, PSS_MODE_NORMAL);
            DestroyTask(taskId);
        }
        break;
    }
}

// The answer goes to the follow-up function in tSaidYes
static void Swap_Task_HandleYesNo(u8 taskId)
{
    if (sMonPicAnimating)
        return;

    switch (gTasks[taskId].tState)
    {
    case STATE_YESNO_SHOW_OPTIONS:
        sFactorySwapScreen->yesNoCursorPos = 0;
        Swap_SetMenuCursor(0);
        PrintYesNoOptions();
        gTasks[taskId].tState = STATE_YESNO_HANDLE_INPUT;
        break;
    case STATE_YESNO_HANDLE_INPUT:
        if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            PlaySE(SE_SELECT);
            gTasks[taskId].tSaidYes = JOY_NEW(A_BUTTON) && sFactorySwapScreen->yesNoCursorPos == 0;
            if (!gTasks[taskId].tSaidYes)
                Swap_EraseMenu(MENU_WIN_YES_NO);
            Swap_RunFollowUp(taskId);
        }
        else if (JOY_REPT(DPAD_UP) || JOY_REPT(DPAD_DOWN))
        {
            PlaySE(SE_SELECT);
            sFactorySwapScreen->yesNoCursorPos ^= 1;
            Swap_SetMenuCursor(sFactorySwapScreen->yesNoCursorPos);
        }
        break;
    }
}

static void Swap_AskYesNo(u8 taskId, const u8 *question, TaskFunc responseFunc)
{
    PrintInfo(question);
    Swap_SetFollowUp(taskId, responseFunc, 0);
    gTasks[taskId].tState = STATE_YESNO_SHOW_OPTIONS;
    gTasks[taskId].func = Swap_Task_HandleYesNo;
}

static void Swap_ExitOrReturn(u8 taskId)
{
    if (gTasks[taskId].tSaidYes)
    {
        gTasks[taskId].tState = 0;
        gTasks[taskId].func = Swap_Task_Exit;
    }
    else
    {
        Swap_ReturnToChooseMons(taskId);
    }
}

static void Swap_AskQuitSwapping(u8 taskId)
{
    sFactorySwapScreen->monSwapped = FALSE;
    Swap_AskYesNo(taskId, sText_QuitSwapping, Swap_ExitOrReturn);
}

static void Swap_AskAcceptMon(u8 taskId)
{
    OpenMonPic(&sFactorySwapScreen->monPic);
    sFactorySwapScreen->monSwapped = TRUE;
    Swap_AskYesNo(taskId, sText_AcceptThis, Swap_HandleAcceptMonResponse);
}

static void Swap_HandleAcceptMonResponse(u8 taskId)
{
    CloseMonPic(&sFactorySwapScreen->monPic);
    Swap_ExitOrReturn(taskId);
}

// Returns TRUE in gSpecialVar_Result if there was a swap
static void Swap_Task_Exit(u8 taskId)
{
    if (sMonPicAnimating)
        return;

    switch (gTasks[taskId].tState)
    {
    case 0:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].tState++;
        break;
    case 1:
        if (!gPaletteFade.active)
        {
            if (sFactorySwapScreen->monSwapped)
                SwapFactoryRental(sFactorySwapScreen->playerMonId, sFactorySwapScreen->cursorPos);
            gSpecialVar_Result = sFactorySwapScreen->monSwapped;
            DestroyTask(taskId);
            ExitFactoryScreen();
        }
        break;
    }
}

#undef tSaidYes

// The fade of the name goes on until it's gone
static void Swap_Task_FadeOutSpeciesName(u8 taskId)
{
    switch (gTasks[taskId].tState)
    {
    case 0:
        sSpeciesNameFade.coeffDelay = 0;
        LoadPalette(&gPlttBufferUnfaded[BG_PLTT_ID(PALNUM_TEXT)], BG_PLTT_ID(PALNUM_FADE_TEXT), sizeof(sText_Pal));
        gTasks[taskId].tState++;
        break;
    case 1:
        if (++sSpeciesNameFade.coeffDelay > 3)
        {
            sSpeciesNameFade.coeffDelay = 0;
            sSpeciesNameFade.coeff++;
        }
        if (sSpeciesNameFade.coeff > 15)
            gTasks[taskId].tState++;
        BlendPalettes(1 << PALNUM_FADE_TEXT, sSpeciesNameFade.coeff, RGB_BLACK);
        break;
    case 2: // Finished
        break;
    }
}

// The three balls roll out to the right, and the other trainer's roll in from the left
#define tBallCycled(i) data[(i) + 1]

static void Swap_Task_SlideCycleBalls(u8 taskId)
{
    s32 i;
    bool8 finished = TRUE;

    for (i = FRONTIER_PARTY_SIZE - 1; i >= 0; i--)
    {
        struct Sprite *ball = &gSprites[sFactorySwapScreen->ballSpriteIds[i]];
        s16 destX = Swap_GetBallX(i);

        if (gTasks[taskId].tBallCycled(i) && ball->x >= destX)
            continue;

        ball->x += 10;
        if (gTasks[taskId].tBallCycled(i) && ball->x >= destX)
        {
            ball->x = destX;
            continue;
        }
        if (ball->x - 16 > DISPLAY_WIDTH)
        {
            ball->x = -16;
            SetPokeballSelected(sFactorySwapScreen->ballSpriteIds[i], sFactorySwapScreen->inEnemyScreen);
            gTasks[taskId].tBallCycled(i) = TRUE;
        }
        finished = FALSE;
    }
    if (finished)
        DestroyTask(taskId);
}

#undef tBallCycled

#define tActionId     data[0]
#define tParentTaskId data[1]
#define tSlidingOn    data[2]

// Of the task that makes them slide
#define tSecondSlideDelay data[2]
#define tButtonsSliding   data[3]

static void Swap_Task_SlideButton(u8 taskId)
{
    u8 actionId = gTasks[taskId].tActionId;
    bool8 finished;
    s16 destX, x;

    if (actionId == SWAPACTION_PKMN_FOR_SWAP)
        x = gSprites[sFactorySwapScreen->pkmnForSwapButtonSpriteIds[0][0]].x;
    else
        x = gSprites[sFactorySwapScreen->cancelButtonSpriteIds[0][0]].x;

    if (gTasks[taskId].tSlidingOn)
    {
        destX = Swap_GetButtonX(actionId);
        x -= 6;
        finished = (x <= destX);
    }
    else
    {
        destX = BUTTON_X_HIDDEN;
        x += 6;
        finished = (x >= destX);
    }

    Swap_SetButtonX(actionId, finished ? destX : x);
    if (finished)
    {
        gTasks[gTasks[taskId].tParentTaskId].tButtonsSliding--;
        DestroyTask(taskId);
    }
}

static void Swap_SlideButton(u8 parentTaskId, u8 actionId, bool8 slidingOn)
{
    u8 taskId = CreateTask(Swap_Task_SlideButton, 0);

    gTasks[taskId].tActionId = actionId;
    gTasks[taskId].tParentTaskId = parentTaskId;
    gTasks[taskId].tSlidingOn = slidingOn;
    gTasks[parentTaskId].tButtonsSliding++;
}

// Returns TRUE when they have stopped. The second button follows the first after a delay
static bool8 Swap_SlideButtons(u8 taskId, bool8 slidingOn, u8 delay)
{
    struct Task *task = &gTasks[taskId];

    if (task->tSecondSlideDelay == 0)
    {
        task->tButtonsSliding = 0;
        if (sFactorySwapScreen->inEnemyScreen)
            Swap_SlideButton(taskId, SWAPACTION_PKMN_FOR_SWAP, slidingOn);
        else
            task->tSecondSlideDelay = delay;
    }
    if (task->tSecondSlideDelay == delay)
        Swap_SlideButton(taskId, SWAPACTION_CANCEL, slidingOn);
    if (task->tSecondSlideDelay <= delay)
        task->tSecondSlideDelay++;
    return task->tSecondSlideDelay > delay && task->tButtonsSliding == 0;
}

// The gray of the buttons' background, for their texts to disappear in it
#define BUTTON_COLOR (sInterface_Pal[5])

static void Swap_Task_ScreenInfoTransitionOut(u8 taskId)
{
    switch (gTasks[taskId].tState)
    {
    case 0:
        LoadPalette(sText_Pal, BG_PLTT_ID(PALNUM_FADE_TEXT), sizeof(sText_Pal));
        Swap_PrintFadingButtonTexts();
        gTasks[taskId].tState++;
        break;
    case 1:
        Swap_EraseMenu(MENU_WIN_OPTIONS);
        BeginNormalPaletteFade(1 << PALNUM_FADE_TEXT, 0, 0, 16, BUTTON_COLOR);
        gTasks[taskId].tState++;
        break;
    case 2:
        if (!gPaletteFade.active)
        {
            ClearWindow(SWAP_WIN_ACTION_FADE);
            gTasks[taskId].tSecondSlideDelay = 0;
            gTasks[taskId].tState++;
        }
        break;
    case 3:
        if (Swap_SlideButtons(taskId, FALSE, 5))
            Swap_RunFollowUp(taskId);
        break;
    }
}

static void Swap_Task_ScreenInfoTransitionIn(u8 taskId)
{
    if (sMonPicAnimating)
        return;

    switch (gTasks[taskId].tState)
    {
    case 0:
        gTasks[taskId].tSecondSlideDelay = 0;
        gTasks[taskId].tState++;
        break;
    case 1:
        if (Swap_SlideButtons(taskId, TRUE, 10))
        {
            LoadPalette(sText_Pal, BG_PLTT_ID(PALNUM_FADE_TEXT), sizeof(sText_Pal));
            gPlttBufferFaded[BG_PLTT_ID(PALNUM_FADE_TEXT) + 2] = BUTTON_COLOR;
            Swap_PrintFadingButtonTexts();
            BeginNormalPaletteFade(1 << PALNUM_FADE_TEXT, 0, 16, 0, BUTTON_COLOR);
            gTasks[taskId].tState++;
        }
        break;
    case 2:
        if (!gPaletteFade.active)
        {
            FillWindowPixelBuffer(MENU_WIN_OPTIONS, PIXEL_FILL(0));
            if (sFactorySwapScreen->inEnemyScreen)
                Swap_PrintButtonText(SWAPACTION_PKMN_FOR_SWAP, MENU_WIN_OPTIONS);
            Swap_PrintButtonText(SWAPACTION_CANCEL, MENU_WIN_OPTIONS);
            PutWindowTilemap(MENU_WIN_OPTIONS);
            CopyWindowToVram(MENU_WIN_OPTIONS, COPYWIN_FULL);
            gTasks[taskId].tState++;
        }
        break;
    case 3:
        ClearWindow(SWAP_WIN_ACTION_FADE);
        PrintInfo(sFactorySwapScreen->inEnemyScreen ? sText_SelectToAccept : sText_SelectToSwap);
        gSprites[sFactorySwapScreen->cursorSpriteId].invisible = (sFactorySwapScreen->cursorPos >= FRONTIER_PARTY_SIZE);
        PrintCategory(Swap_GetMonAtCursor());
        gTasks[taskId].tState++;
        break;
    case 4:
        Swap_PrintSpeciesInFadePalette();
        ClearWindow(SWAP_WIN_SPECIES_AT_FADE);
        sSpeciesNameFade.active = TRUE;
        Swap_RunFollowUp(taskId);
        break;
    }
}

#undef tActionId
#undef tParentTaskId
#undef tSlidingOn
#undef tSecondSlideDelay
#undef tButtonsSliding

// Between the player's Pokémon and the beaten trainer's
static void Swap_Task_SwitchPartyScreen(u8 taskId)
{
    struct Task *fadeTask = &gTasks[sSpeciesNameFade.taskId];

    if (sMonPicAnimating)
        return;

    switch (gTasks[taskId].tState)
    {
    case 0:
        Swap_PrintSpeciesInFadePalette();
        gTasks[taskId].tState++;
        break;
    case 1:
        ClearWindow(SWAP_WIN_SPECIES_AT_FADE);
        gSprites[sFactorySwapScreen->cursorSpriteId].invisible = TRUE;
        Swap_HighlightButton(SWAPACTION_MON);
        CreateTask(Swap_Task_SlideCycleBalls, 0);
        fadeTask->tState = 0;
        fadeTask->func = Swap_Task_FadeOutSpeciesName;
        gTasks[taskId].tState++;
        break;
    case 2:
        if (!FuncIsActiveTask(Swap_Task_SlideCycleBalls) && fadeTask->tState == 2)
        {
            ClearWindow(MENU_WIN_SPECIES);
            Swap_InitActions(!sFactorySwapScreen->inEnemyScreen);
            gSprites[sFactorySwapScreen->cursorSpriteId].x = Swap_GetBallX(0);
            sSpeciesNameFade.coeffDelay = 0;
            sSpeciesNameFade.coeff = 6;
            sSpeciesNameFade.fadeOut = FALSE;
            fadeTask->tState = FADESTATE_RUN;
            fadeTask->func = Task_FadeSpeciesName;
            Swap_ReturnToChooseMons(taskId);
        }
        break;
    }
}
