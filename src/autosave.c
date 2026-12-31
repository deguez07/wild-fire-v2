#include "global.h"
#include "gflib.h"
#include "autosave.h"
#include "fieldmap.h"
#include "frontier_util.h"
#include "link.h"
#include "load_save.h"
#include "new_game.h"
#include "overworld.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "quest_log.h"
#include "safari_zone.h"
#include "save.h"
#include "save_failed_screen.h"
#include "script.h"
#include "constants/quest_log.h"

// Autosave writes a full save while the player keeps walking around.
//
// Writing flash is slow, so the save is done a little at a time, using only the
// time left in each frame, and the game never slows down. Steps that can't be
// split up wait for a frame with enough time left.
//
// The new save slot only becomes valid when the last step commits it, so if the
// save is dropped midway, the previous save stays the one that loads, and the
// autosave is queued again for when the player is free.
//
// Each sector is copied from the live save data when its turn comes. While the
// player walks around, the only things that change are the player's position,
// play time and step counters, so the save stays consistent. The position saved
// is the one from when the save started.
//
// A script or menu (talking to someone, the start menu, the bag...) doesn't
// stop the save. When the player loses control, a hash of the save data is
// taken (the PC storage is tracked through its setters instead); the save keeps
// being written in the background, but isn't committed.
// When the player can move again, the data is hashed again: if nothing changed,
// the save goes on, and if something did (an item was used, a flag was set...),
// it is dropped and queued again.
//
// Going to another map (a warp or a map connection) doesn't stop the save
// either: it stays a save of the area where it started. The first sector, taken
// right at the start, holds the location, position and the area's objects, so
// they stay the old ones. The hash is kept per sector: on the new map, the save
// goes on if the sectors it hasn't taken yet still match it, so nothing the map
// change did (an entry script's flag, the temporary vars it clears...) gets in.
// Any sector taken in the meantime is checked against its hash when taken.
//
// A wild battle is the other exception: the save keeps going in the background
// during the battle, and after it if needed. The first sector written holds the
// position, map, party, money, bag and flags; if it isn't written yet when the
// battle starts, its image is built right then, so the save still matches the
// moment before the battle. A whiteout moves the player to another map, which
// drops the save as usual (a new one is made at the Pokémon Center).
//
// The encrypted values (money, bag quantities, game stats...) get a new key
// whenever the save blocks move (battles, returning from a menu). The key is
// kept while a save is being written, so all its sectors use the same key.

enum
{
    AUTOSAVE_STATE_IDLE,
    AUTOSAVE_STATE_START,         // preparing, one step per frame
    AUTOSAVE_STATE_WRITE_SECTORS,
    AUTOSAVE_STATE_COMMIT,
    AUTOSAVE_STATE_FINISHED,      // save is done, indicator still on screen
};

// Steps of AUTOSAVE_STATE_START, each done in its own frame
enum
{
    START_STEP_QUEST_LOG,
    START_STEP_ERASE_SPECIAL_SECTORS, // only when replacing a different save file
    START_STEP_SNAPSHOT = START_STEP_ERASE_SPECIAL_SECTORS + ASYNC_SAVE_NUM_SPECIAL_SECTORS,
};

// Scanlines left in the frame needed to run a start step (about 3/4 of them is
// the actual work, the rest is margin). After a few frames without enough time,
// the step runs anyway.
#define START_STEP_SCANLINES  100
#define START_STEP_MAX_WAIT   8

// Keep the "..." on screen at least this long so it can be noticed
#define INDICATOR_MIN_FRAMES 60

// Skip an autosave if the game was saved less than this long ago. Measured in
// play time rather than frames or real time, so it behaves the same when an
// emulator runs the game faster.
#define MIN_SECONDS_BETWEEN_SAVES 60

#define TAG_AUTOSAVE_INDICATOR 0x5AF1

// Indicator sprite: 64x32, drawn in graphics/misc/autosave_indicator.png
#define INDICATOR_WIDTH   64
#define INDICATOR_HEIGHT  32
#define INDICATOR_X       (DISPLAY_WIDTH - INDICATOR_WIDTH / 2)
#define INDICATOR_Y       (INDICATOR_HEIGHT / 2)

static EWRAM_DATA bool8 sAutosavePending = FALSE;
static EWRAM_DATA u8 sAutosaveState = AUTOSAVE_STATE_IDLE;
static EWRAM_DATA u8 sStartStep = 0;
static EWRAM_DATA u8 sStartWaitFrames = 0;
static EWRAM_DATA bool8 sIndicatorShown = FALSE;
static EWRAM_DATA u8 sIndicatorSpriteId = 0;
static EWRAM_DATA u16 sAutosaveTimer = 0;
static EWRAM_DATA s8 sAutosaveMapGroup = 0;
static EWRAM_DATA s8 sAutosaveMapNum = 0;
static EWRAM_DATA bool8 sReplacingDifferentFile = FALSE;
// A wild battle started during the save: keep going through the battle, until
// the player is free again in the overworld
static EWRAM_DATA bool8 sInWildBattle = FALSE;
// A script, menu or map change is running: hash of each save block sector and
// of the party from when it started, whether the PC storage (not hashed) changed
// since then, and whether a sector taken since then didn't match its hash
#define NUM_HASHED_SECTORS (SECTOR_ID_SAVEBLOCK1_END + 1)
static EWRAM_DATA bool8 sHasDataHash = FALSE;
static EWRAM_DATA u32 sSectorHashes[NUM_HASHED_SECTORS] = {0};
static EWRAM_DATA u32 sPartyHash = 0;
static EWRAM_DATA bool8 sPcStorageChanged = FALSE;
static EWRAM_DATA bool8 sTakenSectorChanged = FALSE;
// Play time, in seconds, of the last save written or loaded
static EWRAM_DATA bool8 sHasLastSaveTime = FALSE;
static EWRAM_DATA u32 sLastSaveTime = 0;

// Pre-drawn so showing it costs only a copy. Drawing the text at runtime took
// most of a frame.
static const u32 sIndicatorGfx[] = INCBIN_U32("graphics/misc/autosave_indicator.4bpp");
static const u16 sIndicatorPalette[] = INCBIN_U16("graphics/misc/autosave_indicator.gbapal");

static const struct OamData sOam_Indicator =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x32),
    .x = 0,
    .size = SPRITE_SIZE(64x32),
    .tileNum = 0,
    // Behind the text windows (BG0), so the start menu and message boxes
    // cover it, but in front of the map
    .priority = 1,
    .paletteNum = 0,
};

static const struct SpriteTemplate sSpriteTemplate_Indicator =
{
    .tileTag = TAG_AUTOSAVE_INDICATOR,
    .paletteTag = TAG_AUTOSAVE_INDICATOR,
    .oam = &sOam_Indicator,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static const struct SpriteSheet sSpriteSheet_Indicator =
{
    .data = sIndicatorGfx,
    .size = INDICATOR_WIDTH * INDICATOR_HEIGHT / 2,
    .tag = TAG_AUTOSAVE_INDICATOR,
};

static const struct SpritePalette sSpritePalette_Indicator =
{
    .data = sIndicatorPalette,
    .tag = TAG_AUTOSAVE_INDICATOR,
};

static void ShowIndicator(void)
{
    u8 spriteId;

    if (sIndicatorShown)
        return;

    LoadSpriteSheet(&sSpriteSheet_Indicator);
    if (GetSpriteTileStartByTag(TAG_AUTOSAVE_INDICATOR) == 0xFFFF)
        return;
    if (LoadSpritePalette(&sSpritePalette_Indicator) == 0xFF)
    {
        FreeSpriteTilesByTag(TAG_AUTOSAVE_INDICATOR);
        return;
    }

    spriteId = CreateSprite(&sSpriteTemplate_Indicator, INDICATOR_X, INDICATOR_Y, 0);
    if (spriteId == MAX_SPRITES)
    {
        FreeSpriteTilesByTag(TAG_AUTOSAVE_INDICATOR);
        FreeSpritePaletteByTag(TAG_AUTOSAVE_INDICATOR);
        return;
    }

    sIndicatorSpriteId = spriteId;
    sIndicatorShown = TRUE;
}

static void HideIndicator(void)
{
    struct Sprite *sprite;

    if (!sIndicatorShown)
        return;

    // The sprite may already be gone if the sprites were reset
    sprite = &gSprites[sIndicatorSpriteId];
    if (sprite->inUse && sprite->template == &sSpriteTemplate_Indicator)
        DestroySprite(sprite);
    FreeSpriteTilesByTag(TAG_AUTOSAVE_INDICATOR);
    FreeSpritePaletteByTag(TAG_AUTOSAVE_INDICATOR);
    sIndicatorShown = FALSE;
}

// TRUE while the player is walking around freely, with no script, menu,
// screen fade or quest log playback, and where the start menu allows saving.
static bool8 IsPlayerFreeInOverworld(void)
{
    if (ArePlayerFieldControlsLocked() || ScriptContext_IsEnabled())
        return FALSE;
    if (gPaletteFade.active)
        return FALSE;
    if (gMain.callback1 != CB1_Overworld)
        return FALSE;
    if (QL_IS_PLAYBACK_STATE || QL_GetPlaybackState() == QL_PLAYBACK_STATE_RUNNING)
        return FALSE;
    if (IsUpdateLinkStateCBActive() == TRUE || InUnionRoom() == TRUE || GetSafariZoneFlag() == TRUE)
        return FALSE;
    return TRUE;
}

static bool8 HasMapChanged(void)
{
    return gSaveBlock1Ptr->location.mapGroup != sAutosaveMapGroup
        || gSaveBlock1Ptr->location.mapNum != sAutosaveMapNum;
}

// TRUE when the player can take a step: no script, and the field controls
// aren't locked by a menu. Unlike IsPlayerFreeInOverworld, a screen fade
// doesn't count, because the player can already move during it.
static bool8 CanPlayerMove(void)
{
    return !ArePlayerFieldControlsLocked()
        && !ScriptContext_IsEnabled()
        && gMain.callback1 == CB1_Overworld;
}

// The snapshot step ran: the save counters changed and sectors are being taken
static bool8 IsWritingSectors(void)
{
    return sAutosaveState == AUTOSAVE_STATE_WRITE_SECTORS
        || sAutosaveState == AUTOSAVE_STATE_COMMIT;
}

// Hashes whole words; the sizes and offsets passed are word aligned. Each step
// can be undone (33 is odd), so changing any single word always changes the
// hash. Unrolled, since it runs over about 14 KB in one frame.
static u32 HashWords(u32 hash, const void *data, u32 size)
{
    const u32 *words = data;
    const u32 *end = words + size / 4;

    while (words + 4 <= end)
    {
        hash = (hash * 33) ^ words[0];
        hash = (hash * 33) ^ words[1];
        hash = (hash * 33) ^ words[2];
        hash = (hash * 33) ^ words[3];
        words += 4;
    }
    while (words < end)
        hash = (hash * 33) ^ *words++;
    return hash;
}

STATIC_ASSERT(offsetof(struct SaveBlock1, questLog) % 4 == 0, AutosaveQuestLogAligned);
STATIC_ASSERT(sizeof(((struct SaveBlock1 *)0)->questLog) % 4 == 0, AutosaveQuestLogSize);
STATIC_ASSERT(sizeof(struct SaveBlock1) % 4 == 0, AutosaveSaveBlock1Size);
STATIC_ASSERT(sizeof(struct SaveBlock2) % 4 == 0, AutosaveSaveBlock2Size);
STATIC_ASSERT(SECTOR_DATA_SIZE % 4 == 0, AutosaveSectorSize);
STATIC_ASSERT(sizeof(gPlayerParty) % 4 == 0, AutosavePartySize);
STATIC_ASSERT(SECTOR_ID_SAVEBLOCK2 == 0 && SECTOR_ID_SAVEBLOCK1_START == 1, AutosaveHashedSectors);

// Hashes [start, end) of a save block, leaving out [skipStart, skipEnd)
static u32 HashRange(u32 hash, const void *block, u32 start, u32 end, u32 skipStart, u32 skipEnd)
{
    const u8 *data = block;

    if (skipStart > start)
        hash = HashWords(hash, data + start, min(end, skipStart) - start);
    if (skipEnd < end)
    {
        u32 from = max(start, skipEnd);
        hash = HashWords(hash, data + from, end - from);
    }
    return hash;
}

// Hash of the live data of one SaveBlock2 or SaveBlock1 sector. Left out: the
// play time, which keeps running, and the quest log, which records what happens
// and doesn't need to match the rest of the save. The PC storage sectors are
// large and tracked by Autosave_OnPcStorageChanged instead.
static u32 HashSector(u8 sectorId)
{
    u32 hash = 5381;

    if (sectorId == SECTOR_ID_SAVEBLOCK2)
    {
        u16 hours = gSaveBlock2Ptr->playTimeHours;
        u8 minutes = gSaveBlock2Ptr->playTimeMinutes;
        u8 seconds = gSaveBlock2Ptr->playTimeSeconds;
        u8 vblanks = gSaveBlock2Ptr->playTimeVBlanks;

        // The play time only changes in the main loop, so it can be cleared
        // for the hash and put back
        gSaveBlock2Ptr->playTimeHours = 0;
        gSaveBlock2Ptr->playTimeMinutes = 0;
        gSaveBlock2Ptr->playTimeSeconds = 0;
        gSaveBlock2Ptr->playTimeVBlanks = 0;
        hash = HashWords(hash, gSaveBlock2Ptr, sizeof(struct SaveBlock2));
        gSaveBlock2Ptr->playTimeHours = hours;
        gSaveBlock2Ptr->playTimeMinutes = minutes;
        gSaveBlock2Ptr->playTimeSeconds = seconds;
        gSaveBlock2Ptr->playTimeVBlanks = vblanks;
    }
    else
    {
        u32 start = (sectorId - SECTOR_ID_SAVEBLOCK1_START) * SECTOR_DATA_SIZE;
        u32 end = min(start + SECTOR_DATA_SIZE, sizeof(struct SaveBlock1));
        u32 questLogStart = offsetof(struct SaveBlock1, questLog);
        u32 questLogEnd = questLogStart + sizeof(gSaveBlock1Ptr->questLog);

        hash = HashRange(hash, gSaveBlock1Ptr, start, end, questLogStart, questLogEnd);
    }
    return hash;
}

// The party is copied into SaveBlock1 only by the snapshot step, so the live
// one is hashed too
static u32 HashParty(void)
{
    return HashWords(5381, gPlayerParty, sizeof(gPlayerParty)) ^ gPlayerPartyCount;
}

// The player lost control (a script, menu or map change started) while sectors
// are being written: remember what the save data looks like now
static void TakeDataHash(void)
{
    u8 i;

    if (!sHasDataHash && IsWritingSectors() && !sInWildBattle)
    {
        for (i = 0; i < NUM_HASHED_SECTORS; i++)
            sSectorHashes[i] = HashSector(i);
        sPartyHash = HashParty();
        sHasDataHash = TRUE;
        sPcStorageChanged = FALSE;
        sTakenSectorChanged = FALSE;
    }
}

static bool8 DoesSectorMatchHash(u8 sectorId)
{
    if (sectorId < NUM_HASHED_SECTORS)
        return HashSector(sectorId) == sSectorHashes[sectorId];
    else
        return !sPcStorageChanged;
}

// Back on the same map: nothing in the save may have changed, so the save
// matches the data as it is now
static bool8 DoesDataMatchHash(void)
{
    u8 i;

    if (sPcStorageChanged || sTakenSectorChanged || HashParty() != sPartyHash)
        return FALSE;
    for (i = 0; i < NUM_HASHED_SECTORS; i++)
    {
        if (!DoesSectorMatchHash(i))
            return FALSE;
    }
    return TRUE;
}

// On another map: the save stays one of the area where it started. The sectors
// already taken hold that area's data; the ones still to take must not have
// changed, or the new map's data would get into the save.
static bool8 DoesDataMatchHashAfterMapChange(void)
{
    u8 i;

    if (sTakenSectorChanged)
        return FALSE;
    for (i = 0; i < NUM_SECTORS_PER_SLOT; i++)
    {
        if (!AsyncSave_IsSectorTaken(i) && !DoesSectorMatchHash(i))
            return FALSE;
    }
    return TRUE;
}

// Checks the data against the hash taken when the player lost control, and
// forgets the hash. After a map change, the save goes on from the new map.
static bool8 CheckDataHash(void)
{
    bool8 mapChanged = HasMapChanged();
    bool8 match = mapChanged ? DoesDataMatchHashAfterMapChange() : DoesDataMatchHash();

    sHasDataHash = FALSE;
    if (match && mapChanged)
    {
        sAutosaveMapGroup = gSaveBlock1Ptr->location.mapGroup;
        sAutosaveMapNum = gSaveBlock1Ptr->location.mapNum;
    }
    return match;
}

static void AbortAutosave(void)
{
    if (IsWritingSectors())
        AsyncSave_Abort();
    HideIndicator();
    sAutosaveState = AUTOSAVE_STATE_IDLE;
    sAutosavePending = TRUE;
    sInWildBattle = FALSE;
    sHasDataHash = FALSE;
}

static void FailAutosave(void)
{
    // The save functions already restored the save counters.
    HideIndicator();
    sAutosaveState = AUTOSAVE_STATE_IDLE;
    sInWildBattle = FALSE;
    sHasDataHash = FALSE;
    DoSaveFailedScreen(SAVE_NORMAL);
}

static u32 GetPlayTimeSeconds(void)
{
    return gSaveBlock2Ptr->playTimeHours * 3600
         + gSaveBlock2Ptr->playTimeMinutes * 60
         + gSaveBlock2Ptr->playTimeSeconds;
}

static bool8 WasSavedRecently(void)
{
    u32 now;

    if (!sHasLastSaveTime)
        return FALSE;
    // Play time stops at 999:59:59, so stop throttling there
    if (gSaveBlock2Ptr->playTimeHours >= 999)
        return FALSE;
    now = GetPlayTimeSeconds();
    return now >= sLastSaveTime && now - sLastSaveTime < MIN_SECONDS_BETWEEN_SAVES;
}

static bool8 CanAutosave(void)
{
    if (gSaveBlock2Ptr->optionsAutosaveOff || gFlashMemoryPresent != TRUE)
        return FALSE;

    if (WasSavedRecently())
        return FALSE;

    // Challenges are saved by their scripts, with the player back in the lobby.
    if (IsFrontierChallengeInProgress())
        return FALSE;

    // After starting a new game over an existing file, leave it to the manual
    // save, which asks before replacing the old file.
    if (gDifferentSaveFile == TRUE && gSaveFileStatus != SAVE_STATUS_EMPTY && gSaveFileStatus != SAVE_STATUS_INVALID)
        return FALSE;

    return TRUE;
}

static void StartAutosave(void)
{
    sReplacingDifferentFile = (gDifferentSaveFile == TRUE);
    sAutosaveMapGroup = gSaveBlock1Ptr->location.mapGroup;
    sAutosaveMapNum = gSaveBlock1Ptr->location.mapNum;
    sAutosaveTimer = 0;
    sStartStep = START_STEP_QUEST_LOG;
    sStartWaitFrames = 0;
    sHasDataHash = FALSE;
    sAutosaveState = AUTOSAVE_STATE_START;
    ShowIndicator();
}

// Runs the next start step if it fits in this frame
static void RunStartStep(void)
{
    if (AsyncSave_ScanlinesLeft() < START_STEP_SCANLINES && ++sStartWaitFrames <= START_STEP_MAX_WAIT)
        return;
    sStartWaitFrames = 0;

    if (sStartStep == START_STEP_QUEST_LOG)
    {
        SaveQuestLogData();
        sStartStep = sReplacingDifferentFile ? START_STEP_ERASE_SPECIAL_SECTORS : START_STEP_SNAPSHOT;
    }
    else if (sStartStep < START_STEP_SNAPSHOT)
    {
        AsyncSave_EraseSpecialSector(sStartStep - START_STEP_ERASE_SPECIAL_SECTORS);
        sStartStep++;
    }
    else
    {
        // The map view, party, objects and player position are all taken
        // here, in the same frame, so they match.
        SaveMapView();
        if (AsyncSave_Begin())
            sAutosaveState = AUTOSAVE_STATE_WRITE_SECTORS;
        else
            AbortAutosave();
    }
}

static bool8 IsAutosaveRunning(void)
{
    return sAutosaveState == AUTOSAVE_STATE_START
        || sAutosaveState == AUTOSAVE_STATE_WRITE_SECTORS
        || sAutosaveState == AUTOSAVE_STATE_COMMIT;
}

// Runs the next part of a running autosave
static void RunAutosaveStep(void)
{
    switch (sAutosaveState)
    {
    case AUTOSAVE_STATE_START:
        RunStartStep();
        break;
    case AUTOSAVE_STATE_WRITE_SECTORS:
        switch (AsyncSave_Continue())
        {
        case ASYNC_SAVE_DONE:
            sAutosaveState = AUTOSAVE_STATE_COMMIT;
            break;
        case ASYNC_SAVE_ERROR:
            FailAutosave();
            break;
        }
        break;
    case AUTOSAVE_STATE_COMMIT:
        if (AsyncSave_Commit())
        {
            if (sReplacingDifferentFile)
                gDifferentSaveFile = FALSE;
            Autosave_OnGameSavedOrLoaded();
            sAutosaveState = AUTOSAVE_STATE_FINISHED;
            sInWildBattle = FALSE;
        }
        else
        {
            FailAutosave();
        }
        break;
    }
}

void Autosave_Request(void)
{
    sAutosavePending = TRUE;
}

void Autosave_OnGameSavedOrLoaded(void)
{
    sLastSaveTime = GetPlayTimeSeconds();
    sHasLastSaveTime = TRUE;
}

void Autosave_OnNewGame(void)
{
    sHasLastSaveTime = FALSE;
}

void Autosave_Update(void)
{
    if (sAutosaveTimer < 0xFFFF)
        sAutosaveTimer++;

    switch (sAutosaveState)
    {
    case AUTOSAVE_STATE_IDLE:
        if (sAutosavePending && IsPlayerFreeInOverworld())
        {
            // Wait for a frame with time left, e.g. not the frame that loads a
            // connected map
            if (AsyncSave_ScanlinesLeft() < START_STEP_SCANLINES && ++sStartWaitFrames <= START_STEP_MAX_WAIT)
                break;
            sStartWaitFrames = 0;
            sAutosavePending = FALSE;
            if (CanAutosave())
                StartAutosave();
        }
        break;
    case AUTOSAVE_STATE_START:
    case AUTOSAVE_STATE_WRITE_SECTORS:
    case AUTOSAVE_STATE_COMMIT:
        if (sInWildBattle)
        {
            // Battle transition, or back from the battle: keep going while the
            // player is locked. A whiteout moves the player to another map and
            // drops the save; a new one is made where the player wakes up.
            if (HasMapChanged())
            {
                AbortAutosave();
                break;
            }
            if (IsPlayerFreeInOverworld())
                sInWildBattle = FALSE;
        }
        else if (CanPlayerMove())
        {
            // Back from a script, menu or map change: keep the save only if
            // the data it still has to take didn't change. Checked before the
            // player can take a step.
            if (sHasDataHash)
            {
                if (!CheckDataHash())
                {
                    AbortAutosave();
                    break;
                }
            }
            else if (HasMapChanged())
            {
                // Without a hash, there's no way to know what the map change
                // did. Before the snapshot, the save is simply made on the
                // new map.
                if (IsWritingSectors())
                {
                    AbortAutosave();
                    break;
                }
                sAutosaveMapGroup = gSaveBlock1Ptr->location.mapGroup;
                sAutosaveMapNum = gSaveBlock1Ptr->location.mapNum;
            }
        }
        else
        {
            // Normally taken when the field controls were locked
            TakeDataHash();
        }

        // The start steps take the snapshot, which must be from a moment the
        // player is free. The commit waits until the data is known to match.
        if (sAutosaveState == AUTOSAVE_STATE_START && !IsPlayerFreeInOverworld())
            break;
        if (sAutosaveState == AUTOSAVE_STATE_COMMIT && sHasDataHash)
            break;
        if (!sIndicatorShown && IsPlayerFreeInOverworld())
            ShowIndicator();
        RunAutosaveStep();
        break;
    case AUTOSAVE_STATE_FINISHED:
        if (!IsPlayerFreeInOverworld() || sAutosaveTimer >= INDICATOR_MIN_FRAMES)
        {
            HideIndicator();
            sAutosaveState = AUTOSAVE_STATE_IDLE;
        }
        break;
    }
}

void Autosave_OnFieldControlsLocked(void)
{
    TakeDataHash();
}

void Autosave_OnMapChangeStart(void)
{
    TakeDataHash();
}

void Autosave_OnSectorTaken(u16 sectorId)
{
    // A sector taken while a script, menu or map change runs must still match
    // the data from when it started
    if (sHasDataHash && !DoesSectorMatchHash(sectorId))
        sTakenSectorChanged = TRUE;
}

bool8 Autosave_IsWritingSave(void)
{
    return IsWritingSectors();
}

void Autosave_OnOtherSaveAccess(void)
{
    // The other save would use the same buffer and save counters
    if (IsAutosaveRunning())
        AbortAutosave();
}

void Autosave_OnPcStorageChanged(void)
{
    sPcStorageChanged = TRUE;
}

void Autosave_OnWildBattleStart(void)
{
    // A wild battle started from a menu (Sweet Scent, a fishing rod): keep the
    // save only if the menu didn't change anything
    if (IsAutosaveRunning() && sHasDataHash && !CheckDataHash())
        AbortAutosave();

    if (IsAutosaveRunning())
    {
        sInWildBattle = TRUE;

        // The battle can change the party, bag and money. Take the save's data
        // now if it isn't taken yet: finish the start steps (a few scanlines
        // of work, plus the special sector erases on a new game) and build the
        // first sector's image, which holds that data.
        if (sAutosaveState == AUTOSAVE_STATE_START)
        {
            AsyncSave_SetNoTimeLimit(TRUE);
            while (sAutosaveState == AUTOSAVE_STATE_START)
                RunStartStep();
            AsyncSave_SetNoTimeLimit(FALSE);
        }
        if (sAutosaveState == AUTOSAVE_STATE_WRITE_SECTORS)
            AsyncSave_LockInFirstSector();
    }
    else if (sAutosaveState == AUTOSAVE_STATE_FINISHED)
    {
        HideIndicator();
        sAutosaveState = AUTOSAVE_STATE_IDLE;
    }
    sAutosavePending = FALSE;
    sStartWaitFrames = 0;
}

void Autosave_OnBattleTransitionEnd(void)
{
    // The battle resets the sprites. The indicator comes back after the
    // battle if the save is still running.
    HideIndicator();
}

void Autosave_UpdateInBattle(void)
{
    if (sInWildBattle && IsAutosaveRunning())
        RunAutosaveStep();
}

void Autosave_OnOverworldReset(void)
{
    switch (sAutosaveState)
    {
    case AUTOSAVE_STATE_START:
    case AUTOSAVE_STATE_WRITE_SECTORS:
    case AUTOSAVE_STATE_COMMIT:
        // Back from a battle or a menu. The sprites were reset, so the
        // indicator is shown again once the player is free.
        HideIndicator();
        // The save keeps going after a wild battle, or when the data hash from
        // when the player was locked tells whether something changed. Without
        // it there's no way to know, so the save is dropped.
        if (IsWritingSectors() && !sInWildBattle && !sHasDataHash)
            AbortAutosave();
        break;
    case AUTOSAVE_STATE_FINISHED:
        HideIndicator();
        sAutosaveState = AUTOSAVE_STATE_IDLE;
        break;
    }
}
