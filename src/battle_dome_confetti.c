#include "global.h"
#include "gflib.h"
#include "battle_dome.h"
#include "decompress.h"
#include "graphics.h"
#include "random.h"
#include "trig.h"

// The confetti that falls on the arena when the player wins a tournament. The audience and the
// trainers take most of the sprites there can be, so all the pieces are parts of only two: one
// for each half of the screen.

#define TAG_CONFETTI 1001
#define CONFETTI_KINDS 17

#define SIDES_COUNT     2
#define PIECES_PER_SIDE 20
#define SPAWN_DELAY     3
#define SPAWN_DURATION  180

// The pieces' positions are relative to the center of their sprite
#define SIDE_WIDTH   (DISPLAY_WIDTH / SIDES_COUNT)
#define SIDE_CENTER_Y 56
#define LOWEST_Y     (112 - SIDE_CENTER_Y)
#define HIDDEN_Y     -128

struct ConfettiPiece
{
    s8 x; // Without the sway
    u8 swayPhase;
    u8 speed;
};

struct Confetti
{
    u8 timer;
    u8 sidesLeft;
    struct SubspriteTable subspriteTables[SIDES_COUNT];
    struct Subsprite subsprites[SIDES_COUNT][PIECES_PER_SIDE];
    struct ConfettiPiece pieces[SIDES_COUNT][PIECES_PER_SIDE];
};

static void SpriteCB_ConfettiSide(struct Sprite *sprite);

static EWRAM_DATA struct Confetti *sConfetti = NULL;

static const struct CompressedSpriteSheet sConfettiSpriteSheet = {gFile_graphics_misc_confetti_sheet, CONFETTI_KINDS * TILE_SIZE_4BPP, TAG_CONFETTI};
static const struct CompressedSpritePalette sConfettiSpritePalette = {gFile_graphics_misc_confetti_palette, TAG_CONFETTI};

static const struct OamData sOam_Confetti =
{
    .shape = SPRITE_SHAPE(8x8),
    .size = SPRITE_SIZE(8x8)
};

static const struct SpriteTemplate sSpriteTemplate_Confetti =
{
    .tileTag = TAG_CONFETTI,
    .paletteTag = TAG_CONFETTI,
    .oam = &sOam_Confetti,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_ConfettiSide
};

#define sSide data[0]

void StartDomeConfetti(void)
{
    s32 i, j;

    sConfetti = AllocZeroed(sizeof(*sConfetti));
    if (sConfetti == NULL)
        return;

    // Without this, the pieces would take the place of half of the audience. It lasts until the
    // map changes
    gOamLimit = 128;
    LoadCompressedSpriteSheet(&sConfettiSpriteSheet);
    LoadCompressedSpritePalette(&sConfettiSpritePalette);
    for (i = 0; i < SIDES_COUNT; i++)
    {
        u8 spriteId = CreateSprite(&sSpriteTemplate_Confetti, SIDE_WIDTH * i + SIDE_WIDTH / 2, SIDE_CENTER_Y, 0);

        if (spriteId == MAX_SPRITES)
            continue;
        for (j = 0; j < PIECES_PER_SIDE; j++)
            sConfetti->subsprites[i][j].y = HIDDEN_Y;
        sConfetti->subspriteTables[i].subspriteCount = PIECES_PER_SIDE;
        sConfetti->subspriteTables[i].subsprites = sConfetti->subsprites[i];
        SetSubspriteTables(&gSprites[spriteId], &sConfetti->subspriteTables[i]);
        gSprites[spriteId].subspriteMode = SUBSPRITES_IGNORE_PRIORITY;
        gSprites[spriteId].sSide = i;
        sConfetti->sidesLeft++;
    }
}

static void AddPiece(u8 side)
{
    s32 i;

    for (i = 0; i < PIECES_PER_SIDE; i++)
    {
        struct Subsprite *subsprite = &sConfetti->subsprites[side][i];
        struct ConfettiPiece *piece = &sConfetti->pieces[side][i];

        if (subsprite->y != HIDDEN_Y)
            continue;
        subsprite->y = -SIDE_CENTER_Y - 8 + Random() % 8;
        subsprite->tileOffset = Random() % CONFETTI_KINDS;
        piece->x = Random() % SIDE_WIDTH - SIDE_WIDTH / 2;
        piece->swayPhase = 0;
        piece->speed = (Random() % 4 == 0) ? 2 : 1;
        return;
    }
}

// It goes on until it's over or the map changes, which frees everything
static void SpriteCB_ConfettiSide(struct Sprite *sprite)
{
    u8 side = sprite->sSide;
    bool8 anyLeft = FALSE;
    s32 i;

    // The first side counts for both
    if (side == 0 && sConfetti->timer <= SPAWN_DURATION)
        sConfetti->timer++;
    if (sConfetti->timer <= SPAWN_DURATION)
    {
        anyLeft = TRUE;
        if (sConfetti->timer % (SPAWN_DELAY * SIDES_COUNT) == side * SPAWN_DELAY)
            AddPiece(side);
    }

    for (i = 0; i < PIECES_PER_SIDE; i++)
    {
        struct Subsprite *subsprite = &sConfetti->subsprites[side][i];
        struct ConfettiPiece *piece = &sConfetti->pieces[side][i];

        if (subsprite->y == HIDDEN_Y)
            continue;
        if (subsprite->y + piece->speed > LOWEST_Y)
        {
            subsprite->y = HIDDEN_Y;
            continue;
        }
        anyLeft = TRUE;
        subsprite->y += piece->speed;
        subsprite->x = piece->x + (Random() % 4 + 8) * gSineTable[piece->swayPhase] / 256;
        piece->swayPhase += 4;
    }

    if (!anyLeft)
    {
        DestroySprite(sprite);
        if (--sConfetti->sidesLeft == 0)
        {
            FreeSpriteTilesByTag(TAG_CONFETTI);
            FreeSpritePaletteByTag(TAG_CONFETTI);
            FREE_AND_SET_NULL(sConfetti);
        }
    }
}
