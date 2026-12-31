#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_arena.h"
#include "battle_controllers.h"
#include "battle_message.h"
#include "battle_script_commands.h"
#include "decompress.h"
#include "m4a.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "util.h"
#include "constants/battle_arena.h"
#include "constants/battle_move_effects.h"
#include "constants/battle_string_ids.h"
#include "constants/songs.h"

// The rules of the Battle Arena: three turns for each pair of Pokémon, and if both are still
// standing, the referee compares their Mind, Skill and Body. The one that loses is out.

#define TAG_JUDGMENT_ICON 1000

#define JUDGMENT_ICON_PAL 15

// Everything but the text boxes, the window and the icons is darkened
#define JUDGMENT_FADE_PALETTES (PALETTES_ALL & ~((1 << 0) | (1 << 1) | (1 << 5) | (1 << 6) | (1 << 7) | (1u << (16 + JUDGMENT_ICON_PAL))))

#define JUDGMENT_WINDOW_FRAME 5, 0, 24, 13

// Of BattleArena_ShowJudgmentWindow. The icons go away after JUDGMENT_STATE_REMOVE_ICONS
enum
{
    JUDGMENT_STATE_DARKEN,
    JUDGMENT_STATE_DRAW_FRAME,
    JUDGMENT_STATE_PRINT_TEXTS,
    JUDGMENT_STATE_REVEAL,
    JUDGMENT_STATE_MIND,
    JUDGMENT_STATE_SKILL,
    JUDGMENT_STATE_BODY,
    JUDGMENT_STATE_RESULT,
    JUDGMENT_STATE_REMOVE_ICONS,
    JUDGMENT_STATE_CLOSE,
    JUDGMENT_STATE_WAIT_FADE,
};

enum
{
    ANIM_ICON_LOST,
    ANIM_ICON_TIED,
    ANIM_ICON_WON,
    ANIM_ICON_LINE, // Above the totals
};

enum
{
    JUDGMENT_WIN_NAMES,
    JUDGMENT_WIN_CATEGORIES,
    JUDGMENT_WIN_TOTALS,
};

static void SpriteCB_JudgmentIcon(struct Sprite *sprite);

static const u32 sJudgmentIcons_Gfx[] = INCBIN_U32("graphics/battle_frontier/arena_judgment_symbols.4bpp.lz");
static const u32 sJudgmentIcons_Pal[] = INCBIN_U32("graphics/battle_frontier/arena_judgment_symbols.gbapal.lz");

static const u8 sText_PlayerMonName[] = _("{B_PLAYER_MON1_NAME}");
static const u8 sText_Vs[] = _("VS");
static const u8 sText_OpponentMonName[] = _("{B_OPPONENT_MON1_NAME}");
static const u8 sText_Mind[] = _("Mind");
static const u8 sText_Skill[] = _("Skill");
static const u8 sText_Body[] = _("Body");
static const u8 sText_Totals[] = _("{B_BUFF1}{CLEAR 13}Judgment{CLEAR 13}{B_BUFF2}");

static const u8 sText_RefCommenceBattle[] = _("REFEREE: {B_PLAYER_MON1_NAME} VS\n{B_OPPONENT_MON1_NAME}! Commence battling!");
static const u8 sText_RefThatsIt[] = _("REFEREE: That's it! We will now go\nto judging to determine the winner!");
static const u8 sText_RefJudgeMind[] = _("REFEREE: Judging category 1, Mind!\nThe POKéMON showing the most guts!\p");
static const u8 sText_RefJudgeSkill[] = _("REFEREE: Judging category 2, Skill!\nThe POKéMON using moves the best!\p");
static const u8 sText_RefJudgeBody[] = _("REFEREE: Judging category 3, Body!\nThe POKéMON with the most vitality!\p");
static const u8 sText_RefPlayerWon[] = _("REFEREE: Judgment: {B_BUFF1} to {B_BUFF2}!\nThe winner is {B_PLAYER_NAME}'s {B_PLAYER_MON1_NAME}!\p");
static const u8 sText_RefOpponentWon[] = _("REFEREE: Judgment: {B_BUFF1} to {B_BUFF2}!\nThe winner is {B_TRAINER1_NAME}'s {B_OPPONENT_MON1_NAME}!\p");
static const u8 sText_RefDraw[] = _("REFEREE: Judgment: 3 to 3!\nWe have a draw!\p");

static const u8 *const sRefereeTexts[] =
{
    [ARENA_REF_COMMENCE_BATTLE] = sText_RefCommenceBattle,
    [ARENA_REF_THATS_IT]        = sText_RefThatsIt,
    [ARENA_REF_JUDGE_MIND]      = sText_RefJudgeMind,
    [ARENA_REF_JUDGE_SKILL]     = sText_RefJudgeSkill,
    [ARENA_REF_JUDGE_BODY]      = sText_RefJudgeBody,
    [ARENA_REF_PLAYER_WON]      = sText_RefPlayerWon,
    [ARENA_REF_OPPONENT_WON]    = sText_RefOpponentWon,
    [ARENA_REF_DRAW]            = sText_RefDraw,
};

static const struct WindowTemplate sJudgmentWindowTemplates[ARENA_JUDGMENT_WINDOWS] =
{
    [JUDGMENT_WIN_NAMES] =
    {
        .bg = 0,
        .tilemapLeft = 6,
        .tilemapTop = 1,
        .width = 18,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x100
    },
    [JUDGMENT_WIN_CATEGORIES] =
    {
        .bg = 0,
        .tilemapLeft = 12,
        .tilemapTop = 4,
        .width = 6,
        .height = 6,
        .paletteNum = 5,
        .baseBlock = 0x124
    },
    [JUDGMENT_WIN_TOTALS] =
    {
        .bg = 0,
        .tilemapLeft = 8,
        .tilemapTop = 11,
        .width = 14,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x148
    },
};

static const u8 sJudgmentTextColors[] = {14, 13, 15};

static const struct OamData sOam_JudgmentIcon =
{
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = 0,
    .paletteNum = JUDGMENT_ICON_PAL,
};

static const union AnimCmd sAnim_JudgmentIcon_Lost[] =
{
    ANIMCMD_FRAME(0, 1),
    ANIMCMD_END
};

static const union AnimCmd sAnim_JudgmentIcon_Tied[] =
{
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END
};

static const union AnimCmd sAnim_JudgmentIcon_Won[] =
{
    ANIMCMD_FRAME(8, 1),
    ANIMCMD_END
};

static const union AnimCmd sAnim_JudgmentIcon_Line[] =
{
    ANIMCMD_FRAME(12, 1),
    ANIMCMD_END
};

static const union AnimCmd *const sAnims_JudgmentIcon[] =
{
    [ANIM_ICON_LOST] = sAnim_JudgmentIcon_Lost,
    [ANIM_ICON_TIED] = sAnim_JudgmentIcon_Tied,
    [ANIM_ICON_WON]  = sAnim_JudgmentIcon_Won,
    [ANIM_ICON_LINE] = sAnim_JudgmentIcon_Line,
};

static const struct SpriteTemplate sSpriteTemplate_JudgmentIcon =
{
    .tileTag = TAG_JUDGMENT_ICON,
    .paletteTag = TAG_NONE,
    .oam = &sOam_JudgmentIcon,
    .anims = sAnims_JudgmentIcon,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_JudgmentIcon,
};

static const struct CompressedSpriteSheet sSpriteSheet_JudgmentIcons =
{
    sJudgmentIcons_Gfx, 0x200, TAG_JUDGMENT_ICON
};

// ---------------------------------------------------------------------------
// The points
// ---------------------------------------------------------------------------

// Whenever a Pokémon comes in, the count starts again for both
void BattleArena_InitPoints(void)
{
    s32 i;

    for (i = 0; i < 2; i++)
    {
        gBattleStruct->arenaMindPoints[i] = 0;
        gBattleStruct->arenaSkillPoints[i] = 0;
        gBattleStruct->arenaStartHp[i] = gBattleMons[i].hp;
    }
}

// Choosing to attack is worth a point, and keeping safe costs one
s32 BattleArena_GetMindPoints(u16 move)
{
    switch (gBattleMoves[move].effect)
    {
    case EFFECT_PROTECT:
    case EFFECT_ENDURE:
    case EFFECT_FAKE_OUT:
        return -1;
    case EFFECT_COUNTER:
    case EFFECT_MIRROR_COAT:
    case EFFECT_BIDE:
        return 0;
    default:
        return gBattleMoves[move].power != 0;
    }
}

void BattleArena_AddMindPoints(u8 battler)
{
    gBattleStruct->arenaMindPoints[battler] += BattleArena_GetMindPoints(gCurrentMove);
}

// At the end of a move, by how well it worked
void BattleArena_AddSkillPoints(u8 battler)
{
    s8 *skillPoints = &gBattleStruct->arenaSkillPoints[battler];

    if (!(gHitMarker & HITMARKER_OBEYS))
        return;

    if (gBattleStruct->arenaRepeatedStatus & gBitTable[battler])
    {
        gBattleStruct->arenaRepeatedStatus &= ~gBitTable[battler];
        *skillPoints -= 2;
    }
    else if (gMoveResultFlags & MOVE_RESULT_NO_EFFECT)
    {
        if (!(gMoveResultFlags & MOVE_RESULT_MISSED) || gBattleCommunication[MISS_TYPE] != B_MSG_PROTECTED)
            *skillPoints -= 2;
    }
    else if ((gMoveResultFlags & MOVE_RESULT_SUPER_EFFECTIVE) && (gMoveResultFlags & MOVE_RESULT_NOT_VERY_EFFECTIVE))
    {
        *skillPoints += 1;
    }
    else if (gMoveResultFlags & MOVE_RESULT_SUPER_EFFECTIVE)
    {
        *skillPoints += 2;
    }
    else if (gMoveResultFlags & MOVE_RESULT_NOT_VERY_EFFECTIVE)
    {
        *skillPoints -= 1;
    }
    else if (!gProtectStructs[battler].protected)
    {
        *skillPoints += 1;
    }
}

// The foe already had the status that the move causes
void BattleArena_SetRepeatedStatus(u8 battler)
{
    gBattleStruct->arenaRepeatedStatus |= gBitTable[battler];
}

// Using a move that the foe's ability stops costs Skill points
void BattleArena_DeductSkillPoints(u8 battler, u16 stringId)
{
    switch (stringId)
    {
    case STRINGID_PKMNSXMADEYUSELESS:
    case STRINGID_PKMNSXMADEITINEFFECTIVE:
    case STRINGID_PKMNSXPREVENTSFLINCHING:
    case STRINGID_PKMNSXBLOCKSY2:
    case STRINGID_PKMNSXPREVENTSYLOSS:
    case STRINGID_PKMNSXMADEYINEFFECTIVE:
    case STRINGID_PKMNSXPREVENTSBURNS:
    case STRINGID_PKMNSXBLOCKSY:
    case STRINGID_PKMNPROTECTEDBY:
    case STRINGID_PKMNPREVENTSUSAGE:
    case STRINGID_PKMNRESTOREDHPUSING:
    case STRINGID_PKMNPREVENTSPARALYSISWITH:
    case STRINGID_PKMNPREVENTSROMANCEWITH:
    case STRINGID_PKMNPREVENTSPOISONINGWITH:
    case STRINGID_PKMNPREVENTSCONFUSIONWITH:
    case STRINGID_PKMNRAISEDFIREPOWERWITH:
    case STRINGID_PKMNANCHORSITSELFWITH:
    case STRINGID_PKMNPREVENTSSTATLOSSWITH:
    case STRINGID_PKMNSTAYEDAWAKEUSING:
        gBattleStruct->arenaSkillPoints[battler] -= 3;
        break;
    }
}

// The referee's decision takes a Pokémon out, as if it had fainted. Its HP goes to 0 in the
// party too, so the rest of the battle needs to know nothing about it.
void BattleArena_LoseMon(u8 battler)
{
    gBattleMons[battler].hp = 0;
    gHitMarker |= HITMARKER_FAINTED(battler);
    if (GetBattlerSide(battler) == B_SIDE_PLAYER)
        gHitMarker |= HITMARKER_PLAYER_FAINTED;
    gActiveBattler = battler;
    BtlController_EmitSetMonData(BUFFER_A, REQUEST_HP_BATTLE, 0, sizeof(gBattleMons[battler].hp), &gBattleMons[battler].hp);
    MarkBattlerForControllerExec(battler);
}

// ---------------------------------------------------------------------------
// The referee
// ---------------------------------------------------------------------------

void BattleArena_PrintRefereeText(u8 textId)
{
    BattleStringExpandPlaceholdersToDisplayedString(sRefereeTexts[textId]);
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_OAK_OLD_MAN);
}

static void PrintJudgmentText(u8 window, const u8 *text, u8 left, u8 width, u8 y)
{
    u8 x;

    BattleStringExpandPlaceholdersToDisplayedString(text);
    x = left + (width - GetStringWidth(FONT_NORMAL, gDisplayedStringBattle, 0)) / 2;
    AddTextPrinterParameterized4(gBattleStruct->arenaWindowIds[window], FONT_NORMAL, x, y, 0, 0, sJudgmentTextColors, TEXT_SKIP_DRAW, gDisplayedStringBattle);
}

static void PrintJudgmentTotals(void)
{
    u8 windowId = gBattleStruct->arenaWindowIds[JUDGMENT_WIN_TOTALS];

    FillWindowPixelBuffer(windowId, PIXEL_FILL(14));
    PrintJudgmentText(JUDGMENT_WIN_TOTALS, sText_Totals, 0, 14 * 8, 1);
    CopyWindowToVram(windowId, COPYWIN_GFX);
}

static void OpenJudgmentWindows(void)
{
    s32 i;

    for (i = 0; i < ARENA_JUDGMENT_WINDOWS; i++)
    {
        gBattleStruct->arenaWindowIds[i] = AddWindow(&sJudgmentWindowTemplates[i]);
        FillWindowPixelBuffer(gBattleStruct->arenaWindowIds[i], PIXEL_FILL(14));
    }
    PrintJudgmentText(JUDGMENT_WIN_NAMES, sText_PlayerMonName, 0, 64, 1);
    PrintJudgmentText(JUDGMENT_WIN_NAMES, sText_Vs, 64, 16, 1);
    PrintJudgmentText(JUDGMENT_WIN_NAMES, sText_OpponentMonName, 80, 64, 1);
    PrintJudgmentText(JUDGMENT_WIN_CATEGORIES, sText_Mind, 0, 48, 1);
    PrintJudgmentText(JUDGMENT_WIN_CATEGORIES, sText_Skill, 0, 48, 17);
    PrintJudgmentText(JUDGMENT_WIN_CATEGORIES, sText_Body, 0, 48, 33);
    PrintJudgmentTotals();
    for (i = 0; i < ARENA_JUDGMENT_WINDOWS; i++)
    {
        PutWindowTilemap(gBattleStruct->arenaWindowIds[i]);
        CopyWindowToVram(gBattleStruct->arenaWindowIds[i], COPYWIN_FULL);
    }
}

static void CloseJudgmentWindows(void)
{
    s32 i;

    for (i = 0; i < ARENA_JUDGMENT_WINDOWS; i++)
        RemoveWindow(gBattleStruct->arenaWindowIds[i]);
    HandleBattleWindow(JUDGMENT_WINDOW_FRAME, WINDOW_CLEAR);
    CopyBgTilemapBufferToVram(0);
}

static void CreateJudgmentIcon(s16 x, s16 y, u8 anim)
{
    u8 spriteId = CreateSprite(&sSpriteTemplate_JudgmentIcon, x, y, 0);

    if (spriteId != MAX_SPRITES)
        StartSpriteAnim(&gSprites[spriteId], anim);
}

static void SpriteCB_JudgmentIcon(struct Sprite *sprite)
{
    if (gBattleCommunication[0] > JUDGMENT_STATE_REMOVE_ICONS)
        DestroySprite(sprite);
}

static s32 GetPercentOfStartHp(u8 battler)
{
    return gBattleMons[battler].hp * 100 / gBattleStruct->arenaStartHp[battler];
}

// The winner of a category gets 2 points, and both get 1 if they are tied
static void JudgeCategory(u8 category, s16 y)
{
    s32 player, opponent;

    switch (category)
    {
    case ARENA_CATEGORY_MIND:
        player = gBattleStruct->arenaMindPoints[0];
        opponent = gBattleStruct->arenaMindPoints[1];
        break;
    case ARENA_CATEGORY_SKILL:
        player = gBattleStruct->arenaSkillPoints[0];
        opponent = gBattleStruct->arenaSkillPoints[1];
        break;
    default:
        player = GetPercentOfStartHp(0);
        opponent = GetPercentOfStartHp(1);
        break;
    }

    if (player > opponent)
    {
        gBattleTextBuff1[0] += 2;
        CreateJudgmentIcon(80, y, ANIM_ICON_WON);
        CreateJudgmentIcon(160, y, ANIM_ICON_LOST);
    }
    else if (player < opponent)
    {
        gBattleTextBuff2[0] += 2;
        CreateJudgmentIcon(80, y, ANIM_ICON_LOST);
        CreateJudgmentIcon(160, y, ANIM_ICON_WON);
    }
    else
    {
        gBattleTextBuff1[0]++;
        gBattleTextBuff2[0]++;
        CreateJudgmentIcon(80, y, ANIM_ICON_TIED);
        CreateJudgmentIcon(160, y, ANIM_ICON_TIED);
    }
    PlaySE(SE_ARENA_TIMEUP1);
    PrintJudgmentTotals();
}

// The script calls it again while it returns ARENA_RESULT_RUNNING. Between the other results,
// the referee talks. The totals are kept as text in gBattleTextBuff1 and 2 for them.
u8 BattleArena_ShowJudgmentWindow(u8 *state)
{
    s32 i;
    u8 result = ARENA_RESULT_RUNNING;
    s8 fadeDelay = IsGameSpeedFast() ? 1 : 4;

    switch (*state)
    {
    case JUDGMENT_STATE_DARKEN:
        BeginNormalPaletteFade(JUDGMENT_FADE_PALETTES, fadeDelay, 0, 8, RGB_BLACK);
        // Hides the window until it's complete
        SetGpuReg(REG_OFFSET_WININ, (WININ_WIN0_ALL & ~WININ_WIN0_BG0) | WININ_WIN1_ALL);
        gBattle_WIN0H = WIN_RANGE(0, DISPLAY_WIDTH);
        gBattle_WIN0V = WIN_RANGE(0, 14 * 8);
        LoadCompressedSpriteSheet(&sSpriteSheet_JudgmentIcons);
        LoadCompressedPalette(sJudgmentIcons_Pal, OBJ_PLTT_ID(JUDGMENT_ICON_PAL), PLTT_SIZE_4BPP);
        (*state)++;
        break;
    case JUDGMENT_STATE_DRAW_FRAME:
        if (!gPaletteFade.active)
        {
            HandleBattleWindow(JUDGMENT_WINDOW_FRAME, 0);
            (*state)++;
        }
        break;
    case JUDGMENT_STATE_PRINT_TEXTS:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            gBattleTextBuff1[0] = CHAR_0;
            gBattleTextBuff1[1] = EOS;
            gBattleTextBuff2[0] = CHAR_0;
            gBattleTextBuff2[1] = EOS;
            OpenJudgmentWindows();
            (*state)++;
        }
        break;
    case JUDGMENT_STATE_REVEAL:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_ALL | WININ_WIN1_ALL);
            for (i = 0; i < 8; i++)
                CreateJudgmentIcon(64 + i * 16, 84, ANIM_ICON_LINE);
            result = ARENA_RESULT_STEP_DONE;
            (*state)++;
        }
        break;
    case JUDGMENT_STATE_MIND:
        JudgeCategory(ARENA_CATEGORY_MIND, 40);
        result = ARENA_RESULT_STEP_DONE;
        (*state)++;
        break;
    case JUDGMENT_STATE_SKILL:
        JudgeCategory(ARENA_CATEGORY_SKILL, 56);
        result = ARENA_RESULT_STEP_DONE;
        (*state)++;
        break;
    case JUDGMENT_STATE_BODY:
        JudgeCategory(ARENA_CATEGORY_BODY, 72);
        result = ARENA_RESULT_STEP_DONE;
        (*state)++;
        break;
    case JUDGMENT_STATE_RESULT:
        PlaySE(SE_ARENA_TIMEUP2);
        if (gBattleTextBuff1[0] > gBattleTextBuff2[0])
            result = ARENA_RESULT_PLAYER_WON;
        else if (gBattleTextBuff1[0] < gBattleTextBuff2[0])
            result = ARENA_RESULT_PLAYER_LOST;
        else
            result = ARENA_RESULT_TIE;
        (*state)++;
        break;
    case JUDGMENT_STATE_REMOVE_ICONS:
        (*state)++;
        break;
    case JUDGMENT_STATE_CLOSE:
        SetGpuReg(REG_OFFSET_WININ, (WININ_WIN0_ALL & ~WININ_WIN0_BG0) | WININ_WIN1_ALL);
        CloseJudgmentWindows();
        m4aMPlayVolumeControl(&gMPlayInfo_BGM, TRACKS_ALL, 256);
        BeginNormalPaletteFade(JUDGMENT_FADE_PALETTES, fadeDelay, 8, 0, RGB_BLACK);
        (*state)++;
        break;
    case JUDGMENT_STATE_WAIT_FADE:
        if (!gPaletteFade.active)
        {
            SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_ALL | WININ_WIN1_ALL);
            gBattle_WIN0H = 0;
            gBattle_WIN0V = 0;
            FreeSpriteTilesByTag(TAG_JUDGMENT_ICON);
            result = ARENA_RESULT_STEP_DONE;
            (*state)++;
        }
        break;
    }

    return result;
}
