#include "global.h"
#include "save.h"
#include "autosave.h"
#include "decompress.h"
#include "item.h"
#include "overworld.h"
#include "load_save.h"
#include "task.h"
#include "link.h"
#include "save_failed_screen.h"
#include "fieldmap.h"
#include "pokemon_storage_system.h"
#include "gba/flash_internal.h"
#include "sloopsvc.h"

static u8 HandleWriteSector(u16 sectorId, const struct SaveSectorLocation *locations);
static u8 TryWriteSector(u8 sectorNum, u8 *data);
static u8 HandleReplaceSector(u16 sectorId, const struct SaveSectorLocation *locations);
static u8 CopySaveSlotData(u16 sectorId, const struct SaveSectorLocation *locations);
static u8 GetSaveValidStatus(const struct SaveSectorLocation *locations);
static u8 ReadFlashSector(u8 sectorId, struct SaveSector *sector);
static u16 CalculateChecksum(void *data, u16 size);

/*
 * Sector Layout:
 *
 * Sectors 0 - 13:      Save Slot 1
 * Sectors 14 - 27:     Save Slot 2
 * Sectors 28 - 29:     Hall of Fame
 * Sectors 30 - 31:     Trainer Tower
 *
 * There are two save slots for saving the player's game data. We alternate between
 * them each time the game is saved, so that if the current save slot is corrupt,
 * we can load the previous one. We also rotate the sectors in each save slot
 * so that the same data is not always being written to the same sector. This
 * might be done to reduce wear on the flash memory, but I'm not sure, since all
 * 14 sectors get written anyway.
 *
 * See SECTOR_ID_* constants in save.h
 */

// (u8 *)structure was removed from the first statement of the macro in Emerald
// and Fire Red/Leaf Green. This is because malloc is used to allocate addresses
// so storing the raw addresses should not be done in the offsets information.
#define SAVEBLOCK_CHUNK(structure, chunkNum)                                   \
{                                                                              \
    chunkNum * SECTOR_DATA_SIZE,                                               \
    sizeof(structure) >= chunkNum * SECTOR_DATA_SIZE ?                         \
    min(sizeof(structure) - chunkNum * SECTOR_DATA_SIZE, SECTOR_DATA_SIZE) : 0 \
}

struct
{
    u16 offset;
    u16 size;
} static const sSaveSlotLayout[NUM_SECTORS_PER_SLOT] =
{
    SAVEBLOCK_CHUNK(struct SaveBlock2, 0), // SECTOR_ID_SAVEBLOCK2

    SAVEBLOCK_CHUNK(struct SaveBlock1, 0), // SECTOR_ID_SAVEBLOCK1_START
    SAVEBLOCK_CHUNK(struct SaveBlock1, 1),
    SAVEBLOCK_CHUNK(struct SaveBlock1, 2),
    SAVEBLOCK_CHUNK(struct SaveBlock1, 3), // SECTOR_ID_SAVEBLOCK1_END

    SAVEBLOCK_CHUNK(struct PokemonStorage, 0), // SECTOR_ID_PKMN_STORAGE_START
    SAVEBLOCK_CHUNK(struct PokemonStorage, 1),
    SAVEBLOCK_CHUNK(struct PokemonStorage, 2),
    SAVEBLOCK_CHUNK(struct PokemonStorage, 3),
    SAVEBLOCK_CHUNK(struct PokemonStorage, 4),
    SAVEBLOCK_CHUNK(struct PokemonStorage, 5),
    SAVEBLOCK_CHUNK(struct PokemonStorage, 6),
    SAVEBLOCK_CHUNK(struct PokemonStorage, 7),
    SAVEBLOCK_CHUNK(struct PokemonStorage, 8), // SECTOR_ID_PKMN_STORAGE_END
};

// These will produce an error if a save struct is larger than the space
// alloted for it in the flash.
STATIC_ASSERT(sizeof(struct SaveBlock2) <= SECTOR_DATA_SIZE, SaveBlock2FreeSpace);
STATIC_ASSERT(sizeof(struct SaveBlock1) <= SECTOR_DATA_SIZE * (SECTOR_ID_SAVEBLOCK1_END - SECTOR_ID_SAVEBLOCK1_START + 1), SaveBlock1FreeSpace);
STATIC_ASSERT(sizeof(struct PokemonStorage) <= SECTOR_DATA_SIZE * (SECTOR_ID_PKMN_STORAGE_END - SECTOR_ID_PKMN_STORAGE_START + 1), PokemonStorageFreeSpace);

// Sector num to begin writing save data. Sectors are rotated each time the game is saved. (possibly to avoid wear on flash memory?)
COMMON_DATA u16 gLastWrittenSector = 0;
COMMON_DATA u32 gLastSaveCounter = 0;
COMMON_DATA u16 gLastKnownGoodSector = 0;
COMMON_DATA u32 gDamagedSaveSectors = 0;
COMMON_DATA u32 gSaveCounter = 0;
COMMON_DATA struct SaveSector *gSaveDataBufferPtr = NULL; // the pointer is in fast IWRAM but points to the slower EWRAM.
COMMON_DATA u16 gIncrementalSectorId = 0;
COMMON_DATA u16 gSaveUnusedVar = 0;
COMMON_DATA u16 gSaveFileStatus = 0;
COMMON_DATA void (*gGameContinueCallback)(void) = NULL;
COMMON_DATA struct SaveSectorLocation gRamSaveSectorLocations[NUM_SECTORS_PER_SLOT] = {0};
COMMON_DATA u16 gSaveAttemptStatus = 0;

EWRAM_DATA struct SaveSector gSaveDataBuffer = {0};
EWRAM_DATA u32 gSaveUnusedVar2 = 0;

void ClearSaveData(void)
{
    u16 i;

    for (i = 0; i < SECTORS_COUNT; i++)
        EraseFlashSector(i);
}

void Save_ResetSaveCounters(void)
{
    gSaveCounter = 0;
    gLastWrittenSector = 0;
    gDamagedSaveSectors = 0;
}

static bool32 SetDamagedSectorBits(u8 op, u8 sectorNum)
{
    bool32 retVal = FALSE;

    switch (op)
    {
    case ENABLE:
        gDamagedSaveSectors |= (1 << sectorNum);
        break;
    case DISABLE:
        gDamagedSaveSectors &= ~(1 << sectorNum);
        break;
    case CHECK: // unused
        if (gDamagedSaveSectors & (1 << sectorNum))
            retVal = TRUE;
        break;
    }

    return retVal;
}

static u8 WriteSaveSectorOrSlot(u16 sectorId, const struct SaveSectorLocation *locations)
{
    u32 status;
    u16 i;

    gSaveDataBufferPtr = &gSaveDataBuffer;

    if (sectorId != FULL_SAVE_SLOT)  // write single sector
        status = HandleWriteSector(sectorId, locations);

    else  // write all sectors
    {
        gLastKnownGoodSector = gLastWrittenSector; // backup the current written sector before attempting to write.
        gLastSaveCounter = gSaveCounter;
        gLastWrittenSector++;
        gLastWrittenSector %= NUM_SECTORS_PER_SLOT; // array count save sector locations
        gSaveCounter++;
        status = SAVE_STATUS_OK;

        for (i = 0; i < NUM_SECTORS_PER_SLOT; i++)
            HandleWriteSector(i, locations);

        // Check for any bad sectors
        if (gDamagedSaveSectors != 0) // skip the damaged sector.
        {
            status = SAVE_STATUS_ERROR;
            gLastWrittenSector = gLastKnownGoodSector;
            gSaveCounter = gLastSaveCounter;
        }
    }

    return status;
}

static u8 HandleWriteSector(u16 sectorId, const struct SaveSectorLocation *locations)
{
    u16 i;
    u16 sectorNum;
    u8 *data;
    u16 size;

    sectorNum = gLastWrittenSector + sectorId;
    sectorNum %= NUM_SECTORS_PER_SLOT;
    sectorNum += NUM_SECTORS_PER_SLOT * (gSaveCounter % NUM_SAVE_SLOTS);

    data = locations[sectorId].data;
    size = locations[sectorId].size;

    // clear buffer
    for (i = 0; i < SECTOR_SIZE; i++)
        ((char *)gSaveDataBufferPtr)[i] = 0;

    // fill buffer with save data
    gSaveDataBufferPtr->id = sectorId;
    gSaveDataBufferPtr->signature = SECTOR_SIGNATURE;
    gSaveDataBufferPtr->counter = gSaveCounter;

    for (i = 0; i < size; i++)
        gSaveDataBufferPtr->data[i] = data[i];

    gSaveDataBufferPtr->checksum = CalculateChecksum(data, size);
    return TryWriteSector(sectorNum, gSaveDataBufferPtr->data);
}

static u8 HandleWriteSectorNBytes(u8 sectorId, u8 *data, u16 size)
{
    u16 i;
    struct SaveSector *sector = &gSaveDataBuffer;

    for (i = 0; i < SECTOR_SIZE; i++)
        ((char *)sector)[i] = 0;

    sector->signature = SECTOR_SIGNATURE;

    for (i = 0; i < size; i++)
        sector->data[i] = data[i];

    sector->id = CalculateChecksum(data, size); // though this appears to be incorrect, it might be some sector checksum instead of a whole save checksum and only appears to be relevent to HOF data, if used.
    return TryWriteSector(sectorId, sector->data);
}

static u8 TryWriteSector(u8 sectorNum, u8 *data)
{
#if REVISION >= 0xA
    svc_WriteSector(sectorNum, data);
    SetDamagedSectorBits(DISABLE, sectorNum);
    return SAVE_STATUS_OK;
#else
    if (ProgramFlashSectorAndVerify(sectorNum, data)) // is damaged?
    {
        SetDamagedSectorBits(ENABLE, sectorNum); // set damaged sector bits.
        return SAVE_STATUS_ERROR;
    }
    else
    {
        SetDamagedSectorBits(DISABLE, sectorNum); // unset damaged sector bits. it's safe now.
        return SAVE_STATUS_OK;
    }
#endif
}

static u32 RestoreSaveBackupVarsAndIncrement(const struct SaveSectorLocation *locations)
{
    gSaveDataBufferPtr = &gSaveDataBuffer;
    gLastKnownGoodSector = gLastWrittenSector;
    gLastSaveCounter = gSaveCounter;
    gLastWrittenSector++;
    gLastWrittenSector %= NUM_SECTORS_PER_SLOT;
    gSaveCounter++;
    gIncrementalSectorId = 0;
    gDamagedSaveSectors = 0;
    return 0;
}

static u32 RestoreSaveBackupVars(const struct SaveSectorLocation *locations)
{
    gSaveDataBufferPtr = &gSaveDataBuffer;
    gLastKnownGoodSector = gLastWrittenSector;
    gLastSaveCounter = gSaveCounter;
    gIncrementalSectorId = 0;
    gDamagedSaveSectors = 0;
    return 0;
}

static u8 HandleWriteIncrementalSector(u16 numSectors, const struct SaveSectorLocation *locations)
{
    u8 status;

    if (gIncrementalSectorId < numSectors - 1)
    {
        status = SAVE_STATUS_OK;
        HandleWriteSector(gIncrementalSectorId, locations);
        gIncrementalSectorId++;
        if (gDamagedSaveSectors)
        {
            status = SAVE_STATUS_ERROR;
            gLastWrittenSector = gLastKnownGoodSector;
            gSaveCounter = gLastSaveCounter;
        }
    }
    else
        status = SAVE_STATUS_ERROR;

    return status;
}

static u8 HandleReplaceSectorAndVerify(u16 sectorId, const struct SaveSectorLocation *locations)
{
    u8 status = SAVE_STATUS_OK;

    HandleReplaceSector(sectorId - 1, locations);

    if (gDamagedSaveSectors)
    {
        status = SAVE_STATUS_ERROR;
        gLastWrittenSector = gLastKnownGoodSector;
        gSaveCounter = gLastSaveCounter;
    }
    return status;
}

static u8 HandleReplaceSector(u16 sectorId, const struct SaveSectorLocation *locations)
{
    u16 i;
    u16 sectorNum;
    u8 *data;
    u16 size;
    u8 status;

    sectorNum = gLastWrittenSector + sectorId;
    sectorNum %= NUM_SECTORS_PER_SLOT;
    sectorNum += NUM_SECTORS_PER_SLOT * (gSaveCounter % NUM_SAVE_SLOTS);

    data = locations[sectorId].data;
    size = locations[sectorId].size;

    // clear buffer
    for (i = 0; i < SECTOR_SIZE; i++)
        ((char *)gSaveDataBufferPtr)[i] = 0;

    // fill buffer with save data
    gSaveDataBufferPtr->id = sectorId;
    gSaveDataBufferPtr->signature = SECTOR_SIGNATURE;
    gSaveDataBufferPtr->counter = gSaveCounter;
    for (i = 0; i < size; i++)
        gSaveDataBufferPtr->data[i] = data[i];

    gSaveDataBufferPtr->checksum = CalculateChecksum(data, size);

#if REVISION >= 0xA
    svc_ReplaceSector(sectorNum, (u8*)gSaveDataBufferPtr);
    SetDamagedSectorBits(DISABLE, sectorNum);
    return SAVE_STATUS_OK;
#else
    // erase old save data
    EraseFlashSector(sectorNum);

    status = SAVE_STATUS_OK;

    // write new save data, excluding the signature and counter fields
    for (i = 0; i < SECTOR_SIGNATURE_OFFSET; i++)
    {
        if (ProgramFlashByte(sectorNum, i, gSaveDataBufferPtr->data[i]))
        {
            status = SAVE_STATUS_ERROR;
            break;
        }
    }

    if (status == SAVE_STATUS_ERROR)
    {
        SetDamagedSectorBits(ENABLE, sectorNum);
        return SAVE_STATUS_ERROR;
    }
    else
    {
        status = SAVE_STATUS_OK;

        // write signature (skipping the first byte) and counter fields
        // the first signature byte skipped is instead written in WriteSectorSignatureByte
        for (i = 0; i < SECTOR_SIZE - (SECTOR_SIGNATURE_OFFSET + 1); i++)
        {
            if (ProgramFlashByte(sectorNum, SECTOR_SIGNATURE_OFFSET + 1 + i, ((u8 *)gSaveDataBufferPtr)[SECTOR_SIGNATURE_OFFSET + 1 + i]))
            {
                status = SAVE_STATUS_ERROR;
                break;
            }
        }

        if (status == SAVE_STATUS_ERROR)
        {
            SetDamagedSectorBits(ENABLE, sectorNum);
            return SAVE_STATUS_ERROR;
        }
        else
        {
            SetDamagedSectorBits(DISABLE, sectorNum);
            return SAVE_STATUS_OK;
        }
    }
#endif
}

static u8 CopySectorSignatureByte(u16 sectorId, const struct SaveSectorLocation *locations)
{
    u16 sector;

    sector = gLastWrittenSector + sectorId - 1;
    sector %= NUM_SECTORS_PER_SLOT;
    sector += NUM_SECTORS_PER_SLOT * (gSaveCounter % NUM_SAVE_SLOTS);

    if (ProgramFlashByte(sector, SECTOR_SIGNATURE_OFFSET, ((u8 *)gSaveDataBufferPtr)[SECTOR_SIGNATURE_OFFSET]))
    {
        // sector is damaged, so enable the bit in gDamagedSaveSectors and restore the last written sector and save counter.
        SetDamagedSectorBits(ENABLE, sector);
        gLastWrittenSector = gLastKnownGoodSector;
        gSaveCounter = gLastSaveCounter;
        return SAVE_STATUS_ERROR;
    }
    else
    {
        SetDamagedSectorBits(DISABLE, sector);
        return SAVE_STATUS_OK;
    }
}

static u8 WriteSectorSignatureByte(u16 sectorId, const struct SaveSectorLocation *locations)
{
    u16 sector;

    sector = gLastWrittenSector + sectorId - 1;
    sector %= NUM_SECTORS_PER_SLOT;
    sector += NUM_SECTORS_PER_SLOT * (gSaveCounter % NUM_SAVE_SLOTS);

    // write only the first byte of the signature, which was skipped in HandleReplaceSector
    if (ProgramFlashByte(sector, SECTOR_SIGNATURE_OFFSET, SECTOR_SIGNATURE & 0xFF))
    {
        // sector is damaged, so enable the bit in gDamagedSaveSectors and restore the last written sector and save counter.
        SetDamagedSectorBits(ENABLE, sector);
        gLastWrittenSector = gLastKnownGoodSector;
        gSaveCounter = gLastSaveCounter;
        return SAVE_STATUS_ERROR;
    }
    else
    {
        SetDamagedSectorBits(DISABLE, sector);
        return SAVE_STATUS_OK;
    }
}

static u8 TryLoadSaveSlot(u16 sectorId, const struct SaveSectorLocation *locations)
{
    u8 status;
    gSaveDataBufferPtr = &gSaveDataBuffer;
    if (sectorId != FULL_SAVE_SLOT)
        status = SAVE_STATUS_ERROR;

    else
    {
        status = GetSaveValidStatus(locations);
        CopySaveSlotData(FULL_SAVE_SLOT, locations);
    }

    return status;
}

// sectorId is unused. All sectors in the save slot are read and copied.
static u8 CopySaveSlotData(u16 sectorId, const struct SaveSectorLocation *locations)
{
    u16 i;
    u16 checksum;
    u16 sector = NUM_SECTORS_PER_SLOT * (gSaveCounter % NUM_SAVE_SLOTS);
    u16 id;

    for (i = 0; i < NUM_SECTORS_PER_SLOT; i++)
    {
        ReadFlashSector(i + sector, gSaveDataBufferPtr);
        id = gSaveDataBufferPtr->id;
        if (id == 0)
            gLastWrittenSector = i;

        checksum = CalculateChecksum(gSaveDataBufferPtr->data, locations[id].size);
        if (gSaveDataBufferPtr->signature == SECTOR_SIGNATURE && gSaveDataBufferPtr->checksum == checksum)
        {
            u16 j;
            for (j = 0; j < locations[id].size; j++)
                locations[id].data[j] = gSaveDataBufferPtr->data[j];
        }
    }

    return SAVE_STATUS_OK;
}

static u8 GetSaveValidStatus(const struct SaveSectorLocation *locations)
{
    u16 sector;
    bool8 signatureValid;
    u16 checksum;
    u32 slot1saveCounter = 0;
    u32 slot2saveCounter = 0;
    u8 slot1Status;
    u8 slot2Status;
    u32 validSectors;
    const u32 ALL_SECTORS = (1 << NUM_SECTORS_PER_SLOT) - 1;  // bitmask of all saveblock sectors

    // check save slot 1.
    validSectors = 0;
    signatureValid = FALSE;
    for (sector = 0; sector < NUM_SECTORS_PER_SLOT; sector++)
    {
        ReadFlashSector(sector, gSaveDataBufferPtr);
        if (gSaveDataBufferPtr->signature == SECTOR_SIGNATURE)
        {
            signatureValid = TRUE;
            checksum = CalculateChecksum(gSaveDataBufferPtr->data, locations[gSaveDataBufferPtr->id].size);
            if (gSaveDataBufferPtr->checksum == checksum)
            {
                slot1saveCounter = gSaveDataBufferPtr->counter;
                validSectors |= 1 << gSaveDataBufferPtr->id;
            }
        }
    }

    if (signatureValid)
    {
        if (validSectors == ALL_SECTORS)
            slot1Status = SAVE_STATUS_OK;
        else
            slot1Status = SAVE_STATUS_ERROR;
    }
    else
        slot1Status = SAVE_STATUS_EMPTY;

    // check save slot 2.
    validSectors = 0;
    signatureValid = FALSE;
    for (sector = 0; sector < NUM_SECTORS_PER_SLOT; sector++)
    {
        ReadFlashSector(NUM_SECTORS_PER_SLOT + sector, gSaveDataBufferPtr);
        if (gSaveDataBufferPtr->signature == SECTOR_SIGNATURE)
        {
            signatureValid = TRUE;
            checksum = CalculateChecksum(gSaveDataBufferPtr->data, locations[gSaveDataBufferPtr->id].size);
            if (gSaveDataBufferPtr->checksum == checksum)
            {
                slot2saveCounter = gSaveDataBufferPtr->counter;
                validSectors |= 1 << gSaveDataBufferPtr->id;
            }
        }
    }

    if (signatureValid)
    {
        if (validSectors == ALL_SECTORS)
            slot2Status = SAVE_STATUS_OK;
        else
            slot2Status = SAVE_STATUS_ERROR;
    }
    else
        slot2Status = SAVE_STATUS_EMPTY;

    if (slot1Status == SAVE_STATUS_OK && slot2Status == SAVE_STATUS_OK)
    {
        // Choose counter of the most recent save file
        if ((slot1saveCounter == -1 && slot2saveCounter == 0) || (slot1saveCounter == 0 && slot2saveCounter == -1))
        {
            if ((unsigned)(slot1saveCounter + 1) < (unsigned)(slot2saveCounter + 1))
                gSaveCounter = slot2saveCounter;
            else
                gSaveCounter = slot1saveCounter;
        }
        else
        {
            if (slot1saveCounter < slot2saveCounter)
                gSaveCounter = slot2saveCounter;
            else
                gSaveCounter = slot1saveCounter;
        }
        return SAVE_STATUS_OK;
    }

    if (slot1Status == SAVE_STATUS_OK)
    {
        gSaveCounter = slot1saveCounter;
        if (slot2Status == SAVE_STATUS_ERROR)
            return SAVE_STATUS_ERROR;
        else
            return SAVE_STATUS_OK;
    }

    if (slot2Status == SAVE_STATUS_OK)
    {
        gSaveCounter = slot2saveCounter;
        if (slot1Status == SAVE_STATUS_ERROR)
            return SAVE_STATUS_ERROR;
        else
            return SAVE_STATUS_OK;
    }

    if (slot1Status == SAVE_STATUS_EMPTY && slot2Status == SAVE_STATUS_EMPTY)
    {
        gSaveCounter = 0;
        gLastWrittenSector = 0;
        return SAVE_STATUS_EMPTY;
    }

    gSaveCounter = 0;
    gLastWrittenSector = 0;
    return SAVE_STATUS_INVALID;
}

static u8 TryLoadSaveSector(u8 sectorId, u8 *data, u16 size)
{
    u16 i;
    struct SaveSector *sector = &gSaveDataBuffer;

    ReadFlashSector(sectorId, sector);
    if (sector->signature == SECTOR_SIGNATURE)
    {
        u16 checksum = CalculateChecksum(sector->data, size);
        if (sector->id == checksum)
        {
            for (i = 0; i < size; i++)
                data[i] = sector->data[i];

            return SAVE_STATUS_OK;
        }
        else
            return SAVE_STATUS_INVALID;

    }
    else
        return SAVE_STATUS_EMPTY;
}

static u8 ReadFlashSector(u8 sectorId, struct SaveSector *sector)
{
    ReadFlash(sectorId, 0, sector->data, SECTOR_SIZE);
    return 1;
}

static u16 CalculateChecksum(void *data, u16 size)
{
    u16 i;
    u32 checksum = 0;

    for (i = 0; i < (size / 4); i++)
    {
        // checksum += *(u32 *)data++;
        // For compatibility with modern gcc, these statements were separated.
        checksum += *(u32 *)data;
        data += 4;
    }

    return ((checksum >> 16) + checksum);
}

static void UpdateSaveAddresses(void)
{
    int i = 0;

    gRamSaveSectorLocations[i].data = (void *)(gSaveBlock2Ptr) + sSaveSlotLayout[i].offset;
    gRamSaveSectorLocations[i].size = sSaveSlotLayout[i].size;

    for (i = SECTOR_ID_SAVEBLOCK1_START; i <= SECTOR_ID_SAVEBLOCK1_END; i++)
    {
        gRamSaveSectorLocations[i].data = (void *)(gSaveBlock1Ptr) + sSaveSlotLayout[i].offset;
        gRamSaveSectorLocations[i].size = sSaveSlotLayout[i].size;
    }

    for (/*i = SECTOR_ID_PKMN_STORAGE_START*/; i <= SECTOR_ID_PKMN_STORAGE_END; i++) // do not initialize here to ensure matching
    {
        gRamSaveSectorLocations[i].data = (void *)(gPokemonStoragePtr) + sSaveSlotLayout[i].offset;
        gRamSaveSectorLocations[i].size = sSaveSlotLayout[i].size;
    }
}

u8 HandleSavingData(u8 saveType)
{
    u8 i;
    u32 *backupPtr = gMain.vblankCounter1;
    u8 *tempAddr;

    gMain.vblankCounter1 = NULL;
    UpdateSaveAddresses();
    switch (saveType)
    {
    case SAVE_HALL_OF_FAME_ERASE_BEFORE: // Unused
        for (i = SECTOR_ID_HOF_1; i < SECTORS_COUNT; i++)
            EraseFlashSector(i);
        // fallthrough
    case SAVE_HALL_OF_FAME:
        if (GetGameStat(GAME_STAT_ENTERED_HOF) < 999)
            IncrementGameStat(GAME_STAT_ENTERED_HOF);
        tempAddr = gDecompressionBuffer;
        HandleWriteSectorNBytes(SECTOR_ID_HOF_1, tempAddr, SECTOR_DATA_SIZE);
        HandleWriteSectorNBytes(SECTOR_ID_HOF_2, tempAddr + SECTOR_DATA_SIZE, SECTOR_DATA_SIZE);
        // fallthrough
    case SAVE_NORMAL:
    default:
        SaveSerializedGame();
        WriteSaveSectorOrSlot(FULL_SAVE_SLOT, gRamSaveSectorLocations);
        break;
    case SAVE_LINK:
        SaveSerializedGame();
        // only SaveBlock2 and SaveBlock1 (ignores storage in PC)
        for(i = SECTOR_ID_SAVEBLOCK2; i <= SECTOR_ID_SAVEBLOCK1_END; i++)
            WriteSaveSectorOrSlot(i, gRamSaveSectorLocations);
        break;
    case SAVE_EREADER: // unused
        SaveSerializedGame();
        // only SaveBlock2
        WriteSaveSectorOrSlot(SECTOR_ID_SAVEBLOCK2, gRamSaveSectorLocations);
        break;
    case SAVE_OVERWRITE_DIFFERENT_FILE:
        for (i = SECTOR_ID_HOF_1; i < SECTORS_COUNT; i++)
            EraseFlashSector(i);
        SaveSerializedGame();
        WriteSaveSectorOrSlot(FULL_SAVE_SLOT, gRamSaveSectorLocations);
        break;
    }
    gMain.vblankCounter1 = backupPtr;
#if REVISION >= 0xA
    svc_FinishSave();
#endif
    return 0;
}

u8 TrySavingData(u8 saveType)
{
    Autosave_OnOtherSaveAccess();
    if (gFlashMemoryPresent != TRUE)
    {
        gSaveAttemptStatus = SAVE_STATUS_ERROR;
        return SAVE_STATUS_ERROR;
    }

    HandleSavingData(saveType);
    if (!gDamagedSaveSectors)
    {
        Autosave_OnGameSavedOrLoaded();
        gSaveAttemptStatus = SAVE_STATUS_OK;
        return SAVE_STATUS_OK;
    }
    else
    {
        DoSaveFailedScreen(saveType);
        gSaveAttemptStatus = SAVE_STATUS_ERROR;
        return SAVE_STATUS_ERROR;
    }
}

bool8 LinkFullSave_Init(void)
{
    Autosave_OnOtherSaveAccess();
    if (gFlashMemoryPresent != TRUE)
        return TRUE;

    UpdateSaveAddresses();
    SaveSerializedGame();
    RestoreSaveBackupVarsAndIncrement(gRamSaveSectorLocations);
    return FALSE;
}

bool8 LinkFullSave_WriteSector(void) 
{
    u8 status = HandleWriteIncrementalSector(NUM_SECTORS_PER_SLOT, gRamSaveSectorLocations);
    if (gDamagedSaveSectors)
        DoSaveFailedScreen(SAVE_NORMAL);

    if (status == SAVE_STATUS_ERROR)
        return TRUE;
    else
        return FALSE;
}

bool8 LinkFullSave_ReplaceLastSector(void)
{
    HandleReplaceSectorAndVerify(NUM_SECTORS_PER_SLOT, gRamSaveSectorLocations);
    if (gDamagedSaveSectors)
        DoSaveFailedScreen(SAVE_NORMAL);

    return FALSE;
}

bool8 LinkFullSave_SetLastSectorSignature(void)
{
    CopySectorSignatureByte(NUM_SECTORS_PER_SLOT, gRamSaveSectorLocations);
    if (gDamagedSaveSectors)
        DoSaveFailedScreen(SAVE_NORMAL);

    return FALSE;
}

bool8 WriteSaveBlock2(void)
{
    Autosave_OnOtherSaveAccess();
    if (gFlashMemoryPresent != TRUE)
        return TRUE;

    UpdateSaveAddresses();
    SaveSerializedGame();
    RestoreSaveBackupVars(gRamSaveSectorLocations);

    // Because RestoreSaveBackupVars is called immediately prior,
    // gIncrementalSectorId will always be 0 (SECTOR_ID_SAVEBLOCK2) at this point,
    // so this function only saves the first sector (SECTOR_ID_SAVEBLOCK2)
    HandleReplaceSectorAndVerify(gIncrementalSectorId + 1, gRamSaveSectorLocations);
    return FALSE;
}

// Used in conjunction with WriteSaveBlock2 to write both for certain link saves.
// This is called repeatedly in a task, writing one sector of SaveBlock1 each time it is called.
// Returns TRUE when all sectors of SaveBlock1 have been written.
bool8 WriteSaveBlock1Sector(void)
{
    u8 finished = FALSE;
    u16 sectorId = ++gIncrementalSectorId;
    if (sectorId <= SECTOR_ID_SAVEBLOCK1_END)
    {
        HandleReplaceSectorAndVerify(gIncrementalSectorId + 1, gRamSaveSectorLocations);
        WriteSectorSignatureByte(sectorId, gRamSaveSectorLocations);
    }
    else
    {
        WriteSectorSignatureByte(sectorId, gRamSaveSectorLocations);
        finished = TRUE;
    }
    if (gDamagedSaveSectors)
        DoSaveFailedScreen(SAVE_LINK);

    return finished;
}

u8 LoadGameSave(u8 saveType)
{
    u8 result;

    Autosave_OnOtherSaveAccess();

    if (gFlashMemoryPresent != TRUE)
    {
        gSaveFileStatus = SAVE_STATUS_NO_FLASH;
        return SAVE_STATUS_ERROR;
    }

    UpdateSaveAddresses();
    switch (saveType)
    {
    case SAVE_NORMAL:
    default:
        result = TryLoadSaveSlot(FULL_SAVE_SLOT, gRamSaveSectorLocations);
        LoadSerializedGame();
        UpdateKeyItemsFromOldSave();
        if (result == SAVE_STATUS_OK)
            Autosave_OnGameSavedOrLoaded();
        gSaveFileStatus = result;
        gGameContinueCallback = NULL;
        break;
    case SAVE_HALL_OF_FAME:
        result = TryLoadSaveSector(SECTOR_ID_HOF_1, gDecompressionBuffer, SECTOR_DATA_SIZE);
        if (result == SAVE_STATUS_OK)
            result = TryLoadSaveSector(SECTOR_ID_HOF_2, gDecompressionBuffer + SECTOR_DATA_SIZE, SECTOR_DATA_SIZE);
        break;
    }

    return result;
}

u32 TryReadSpecialSaveSector(u8 sectorId, u8 *dst)
{
    s32 i;
    s32 size;
    u8 *savData;

    Autosave_OnOtherSaveAccess();

    if (sectorId != SECTOR_ID_TRAINER_TOWER_1 && sectorId != SECTOR_ID_TRAINER_TOWER_2)
        return SAVE_STATUS_ERROR;

    ReadFlash(sectorId, 0, (u8 *)&gSaveDataBuffer, SECTOR_SIZE);
    if (*(u32 *)(&gSaveDataBuffer.data[0]) != SPECIAL_SECTOR_SENTINEL)
        return SAVE_STATUS_ERROR;

    // copies whole save sector except the counter field
    i = 0;
    size = SECTOR_COUNTER_OFFSET - 1;
    savData = &gSaveDataBuffer.data[4]; // to skip past SPECIAL_SECTOR_SENTINEL
    for (; i <= size; i++)
        dst[i] = savData[i];

    return SAVE_STATUS_OK;
}

u32 TryWriteSpecialSaveSector(u8 sector, u8 *src)
{
    s32 i;
    s32 size;
    u8 *savData;
    void *savDataBuffer;

    Autosave_OnOtherSaveAccess();

    if (sector != SECTOR_ID_TRAINER_TOWER_1 && sector != SECTOR_ID_TRAINER_TOWER_2)
        return SAVE_STATUS_ERROR;

    savDataBuffer = &gSaveDataBuffer;
    *(u32 *)(savDataBuffer) = SPECIAL_SECTOR_SENTINEL;

    // copies whole save sector except the counter field
    i = 0;
    size = SECTOR_COUNTER_OFFSET - 1;
    savData = &gSaveDataBuffer.data[4]; // to skip past SPECIAL_SECTOR_SENTINEL
    for (; i <= size; i++)
        savData[i] = src[i];

    if (ProgramFlashSectorAndVerify(sector, savDataBuffer) != 0)
        return SAVE_STATUS_ERROR;

    return SAVE_STATUS_OK;
}

// Asynchronous full save, used by autosave.
//
// Flash is programmed one byte at a time and the chip needs time for each byte,
// so a 4 KB sector takes many frames' worth of CPU time. To keep the game running
// at full speed, each sector is written in small pieces: every frame, bytes are
// programmed only until the frame's time runs out, then the work continues on
// the next frame.
//
// The new save slot only becomes valid once AsyncSave_Commit writes the last
// sector's first signature byte, so a save that is aborted midway leaves the
// previous save slot as the one that gets loaded.

enum
{
    ASYNC_PHASE_PREPARE,
    ASYNC_PHASE_ERASE,
    ASYNC_PHASE_PROGRAM,
    ASYNC_PHASE_VERIFY,
};

// Scanlines per frame, including VBlank
#define SCANLINES_PER_FRAME 228
// Stop this many scanlines before the next VBlank, to leave time for the rest
// of the main loop. Programming one byte takes about one scanline.
#define ASYNC_SAVE_FRAME_MARGIN 24
// Bytes programmed between checks of the time left. About one scanline per byte.
#define ASYNC_SAVE_PROGRAM_CHUNK 8
#define ASYNC_SAVE_VERIFY_CHUNK 64
#define ASYNC_SAVE_MAX_TRIES 3
// Scanlines needed by the steps that can't be split up
#define ASYNC_SAVE_PREPARE_SCANLINES 64
#define ASYNC_SAVE_ERASE_SCANLINES   48
// After waiting this many frames for enough time, do the step anyway
#define ASYNC_SAVE_MAX_WAIT_FRAMES 8

// Sector write order. The first SaveBlock1 sector holds the player's position,
// map, party, money, bag and flags, so it is written first: when a wild battle
// starts during the save, that sector is already captured from before the battle
// and the rest can keep being written while the battle runs.
//
// The new slot stays invalid until AsyncSave_Commit: the last sector's signature
// is written only then, and any partly written slot that contains the new first
// SaveBlock1 sector is missing at least one sector id (each sector moves two
// places from where it was in the save that used this slot before), so loading
// falls back to the previous save.
static const u8 sAsyncSectorOrder[NUM_SECTORS_PER_SLOT] =
{
    SECTOR_ID_SAVEBLOCK1_START,
    SECTOR_ID_SAVEBLOCK2,
    2, 3, 4,
    5, 6, 7, 8, 9, 10, 11, 12, 13,
};
STATIC_ASSERT(SECTOR_ID_SAVEBLOCK1_START == 1 && SECTOR_ID_SAVEBLOCK2 == 0 && NUM_SECTORS_PER_SLOT == 14, AsyncSaveSectorOrder);

static EWRAM_DATA u8 sAsyncStep = 0;    // index into sAsyncSectorOrder
static EWRAM_DATA u8 sAsyncPhase = 0;
static EWRAM_DATA u8 sAsyncTries = 0;
static EWRAM_DATA u8 sAsyncWaitFrames = 0;
static EWRAM_DATA bool8 sAsyncNoTimeLimit = FALSE;
static EWRAM_DATA u32 sAsyncFrame = 0;   // VBlank count when this frame's work started
static EWRAM_DATA u16 sAsyncOffset = 0;
static EWRAM_DATA u16 sAsyncFlashSector = 0;
static EWRAM_DATA struct Coords16 sAsyncPlayerPos = {0};

// The main loop runs once per frame, starting when VBlank begins (scanline 160),
// and waits for the next VBlank when it's done. Returns how many scanlines are
// left before the next VBlank.
u16 AsyncSave_ScanlinesLeft(void)
{
    u16 vcount = REG_VCOUNT;
    u16 elapsed;

    if (sAsyncNoTimeLimit)
        return SCANLINES_PER_FRAME;

    if (vcount >= DISPLAY_HEIGHT)
        elapsed = vcount - DISPLAY_HEIGHT;
    else
        elapsed = vcount + (SCANLINES_PER_FRAME - DISPLAY_HEIGHT);
    return SCANLINES_PER_FRAME - elapsed;
}

static bool8 AsyncSave_HasFrameTime(void)
{
    if (sAsyncNoTimeLimit)
        return TRUE;
    // A VBlank went by during the work: this frame is already over
    if (gMain.vblankCounter2 != sAsyncFrame)
        return FALSE;
    return AsyncSave_ScanlinesLeft() > ASYNC_SAVE_FRAME_MARGIN;
}

// TRUE if more bytes can be written in this frame. When a frame has no time
// left and nothing was written yet, wait a few frames before writing anyway,
// so a busy scene can't stall the save.
static bool8 AsyncSave_MayContinue(u16 chunksDone)
{
    if (AsyncSave_HasFrameTime())
    {
        sAsyncWaitFrames = 0;
        return TRUE;
    }
    if (chunksDone == 0 && ++sAsyncWaitFrames > ASYNC_SAVE_MAX_WAIT_FRAMES)
    {
        sAsyncWaitFrames = 0;
        return TRUE;
    }
    return FALSE;
}

// TRUE when a step that needs this many scanlines fits in the rest of the frame.
// Gives up waiting after a few frames, so a busy scene can't stall the save.
static bool8 AsyncSave_FitsInFrame(u16 scanlines)
{
    if ((AsyncSave_HasFrameTime() && AsyncSave_ScanlinesLeft() >= scanlines + ASYNC_SAVE_FRAME_MARGIN)
     || ++sAsyncWaitFrames > ASYNC_SAVE_MAX_WAIT_FRAMES)
    {
        sAsyncWaitFrames = 0;
        return TRUE;
    }
    return FALSE;
}

static u16 CurrentSectorId(void)
{
    return sAsyncSectorOrder[sAsyncStep];
}

static bool8 IsLastSectorOfSlot(void)
{
    return CurrentSectorId() == NUM_SECTORS_PER_SLOT - 1;
}

// The last sector's first signature byte is written by AsyncSave_Commit
static bool8 IsDeferredByte(u16 offset)
{
    return IsLastSectorOfSlot() && offset == SECTOR_SIGNATURE_OFFSET;
}

// Builds the sector image in gSaveDataBuffer from the save data in RAM
static void AsyncSave_PrepareSector(void)
{
    u16 sectorId = CurrentSectorId();
    u8 *data = gRamSaveSectorLocations[sectorId].data;
    u16 size = gRamSaveSectorLocations[sectorId].size;
    u16 i;

    Autosave_OnSectorTaken(sectorId);

    sAsyncFlashSector = gLastWrittenSector + sectorId;
    sAsyncFlashSector %= NUM_SECTORS_PER_SLOT;
    sAsyncFlashSector += NUM_SECTORS_PER_SLOT * (gSaveCounter % NUM_SAVE_SLOTS);

    gSaveDataBufferPtr = &gSaveDataBuffer;

    // Unused bytes are left at 0xFF, the erased value, so they normally don't need programming
    CpuFill32(0xFFFFFFFF, gSaveDataBufferPtr, sizeof(struct SaveSector));
    // Copy whole words with the BIOS (much faster than a byte loop), then any
    // leftover bytes. The save blocks are word aligned.
    CpuCopy32(data, gSaveDataBufferPtr->data, size & ~3);
    for (i = size & ~3; i < size; i++)
        gSaveDataBufferPtr->data[i] = data[i];

    // The player keeps walking while the save is written. Save the position from
    // when the save started, which matches the map view and object events saved then.
    if (sectorId == SECTOR_ID_SAVEBLOCK1_START)
        memcpy(gSaveDataBufferPtr->data + offsetof(struct SaveBlock1, pos), &sAsyncPlayerPos, sizeof(sAsyncPlayerPos));

    gSaveDataBufferPtr->id = sectorId;
    gSaveDataBufferPtr->signature = SECTOR_SIGNATURE;
    gSaveDataBufferPtr->counter = gSaveCounter;
    gSaveDataBufferPtr->checksum = CalculateChecksum(gSaveDataBufferPtr->data, size);
}

static u8 AsyncSave_FailSector(void)
{
    SetDamagedSectorBits(ENABLE, sAsyncFlashSector);
    gLastWrittenSector = gLastKnownGoodSector;
    gSaveCounter = gLastSaveCounter;
    return ASYNC_SAVE_ERROR;
}

// Starts the current sector over, or gives up after too many tries
static bool8 AsyncSave_RetrySector(void)
{
    if (++sAsyncTries >= ASYNC_SAVE_MAX_TRIES)
        return FALSE;
    sAsyncPhase = ASYNC_PHASE_ERASE;
    return TRUE;
}

bool8 AsyncSave_Begin(void)
{
    if (gFlashMemoryPresent != TRUE)
        return FALSE;

    UpdateSaveAddresses();
    SaveSerializedGame();
    RestoreSaveBackupVarsAndIncrement(gRamSaveSectorLocations);
    sAsyncPlayerPos = gSaveBlock1Ptr->pos;
    sAsyncStep = 0;
    sAsyncPhase = ASYNC_PHASE_PREPARE;
    sAsyncWaitFrames = 0;
    return TRUE;
}

// Call once per frame. Writes as much of the slot as fits in the rest of the frame.
// Returns ASYNC_SAVE_DONE once every sector is written and the slot is ready to commit.
u8 AsyncSave_Continue(void)
{
    u16 count = 0;
    u8 verifyBuffer[ASYNC_SAVE_VERIFY_CHUNK];
    u16 i, n;

    sAsyncFrame = gMain.vblankCounter2;

    // The save block pointers can move, so refresh them before every step
    UpdateSaveAddresses();

    while (sAsyncStep < NUM_SECTORS_PER_SLOT)
    {
        switch (sAsyncPhase)
        {
        case ASYNC_PHASE_PREPARE:
            if (!AsyncSave_FitsInFrame(ASYNC_SAVE_PREPARE_SCANLINES))
                return ASYNC_SAVE_CONTINUE;
            AsyncSave_PrepareSector();
            sAsyncTries = 0;
            sAsyncPhase = ASYNC_PHASE_ERASE;
            return ASYNC_SAVE_CONTINUE;
        case ASYNC_PHASE_ERASE:
#if REVISION >= 0xA
            svc_WriteSector(sAsyncFlashSector, (u8 *)gSaveDataBufferPtr);
            SetDamagedSectorBits(DISABLE, sAsyncFlashSector);
            sAsyncStep++;
            sAsyncPhase = ASYNC_PHASE_PREPARE;
            return ASYNC_SAVE_CONTINUE;
#else
            if (!AsyncSave_FitsInFrame(ASYNC_SAVE_ERASE_SCANLINES))
                return ASYNC_SAVE_CONTINUE;
            if (EraseFlashSector(sAsyncFlashSector) != 0 && !AsyncSave_RetrySector())
                return AsyncSave_FailSector();
            sAsyncOffset = 0;
            sAsyncPhase = ASYNC_PHASE_PROGRAM;
            return ASYNC_SAVE_CONTINUE;
#endif
        case ASYNC_PHASE_PROGRAM:
            while (sAsyncOffset < SECTOR_SIZE)
            {
                if (!AsyncSave_MayContinue(count))
                    return ASYNC_SAVE_CONTINUE;
                if (IsDeferredByte(sAsyncOffset))
                {
                    sAsyncOffset++;
                    continue;
                }
                n = SECTOR_SIZE - sAsyncOffset;
                if (n > ASYNC_SAVE_PROGRAM_CHUNK)
                    n = ASYNC_SAVE_PROGRAM_CHUNK;
                // Stop the chunk before the deferred signature byte
                if (IsLastSectorOfSlot() && sAsyncOffset < SECTOR_SIGNATURE_OFFSET && sAsyncOffset + n > SECTOR_SIGNATURE_OFFSET)
                    n = SECTOR_SIGNATURE_OFFSET - sAsyncOffset;
                count++;
                if (ProgramFlashBytes_MX(sAsyncFlashSector, sAsyncOffset, (u8 *)gSaveDataBufferPtr + sAsyncOffset, n) != 0)
                {
                    if (!AsyncSave_RetrySector())
                        return AsyncSave_FailSector();
                    return ASYNC_SAVE_CONTINUE;
                }
                sAsyncOffset += n;
            }
            sAsyncOffset = 0;
            sAsyncPhase = ASYNC_PHASE_VERIFY;
            break;
        case ASYNC_PHASE_VERIFY:
            while (sAsyncOffset < SECTOR_SIZE)
            {
                if (!AsyncSave_MayContinue(count))
                    return ASYNC_SAVE_CONTINUE;
                count++;
                n = SECTOR_SIZE - sAsyncOffset;
                if (n > ASYNC_SAVE_VERIFY_CHUNK)
                    n = ASYNC_SAVE_VERIFY_CHUNK;
                ReadFlash(sAsyncFlashSector, sAsyncOffset, verifyBuffer, n);
                for (i = 0; i < n; i++)
                {
                    if (IsDeferredByte(sAsyncOffset + i))
                        continue;
                    if (verifyBuffer[i] != ((u8 *)gSaveDataBufferPtr)[sAsyncOffset + i])
                    {
                        if (!AsyncSave_RetrySector())
                            return AsyncSave_FailSector();
                        return ASYNC_SAVE_CONTINUE;
                    }
                }
                sAsyncOffset += n;
            }
            SetDamagedSectorBits(DISABLE, sAsyncFlashSector);
            sAsyncStep++;
            sAsyncPhase = ASYNC_PHASE_PREPARE;
            // Prepare the next sector in a new frame
            return sAsyncStep < NUM_SECTORS_PER_SLOT ? ASYNC_SAVE_CONTINUE : ASYNC_SAVE_DONE;
        }
    }
    return ASYNC_SAVE_DONE;
}

// Writes the last signature byte, which makes the new slot valid.
bool8 AsyncSave_Commit(void)
{
    u8 status = SAVE_STATUS_OK;

#if REVISION >= 0xA
    svc_FinishSave();
#else
    status = WriteSectorSignatureByte(NUM_SECTORS_PER_SLOT, gRamSaveSectorLocations);
#endif
    if (status == SAVE_STATUS_ERROR)
    {
        gSaveAttemptStatus = SAVE_STATUS_ERROR;
        return FALSE;
    }
    gSaveAttemptStatus = SAVE_STATUS_OK;
    return TRUE;
}

// Drops an unfinished save and restores the counters, so the next save
// writes to the same slot again instead of overwriting the last good one.
// With no time limit, the save steps run in full instead of stopping when the
// frame's time runs out. Used to finish a save in one go.
void AsyncSave_SetNoTimeLimit(bool8 noTimeLimit)
{
    sAsyncNoTimeLimit = noTimeLimit;
}

// Only call it after AsyncSave_Begin.
void AsyncSave_Abort(void)
{
    gLastWrittenSector = gLastKnownGoodSector;
    gSaveCounter = gLastSaveCounter;
    sAsyncStep = 0;
    sAsyncPhase = ASYNC_PHASE_PREPARE;
}

// Makes sure the first sector's image (position, party, money, bag, flags) is
// built now, from the current data. Call after AsyncSave_Begin, before
// something like a battle changes that data. Its image stays in the save
// buffer until it has been written.
void AsyncSave_LockInFirstSector(void)
{
    if (sAsyncStep == 0 && sAsyncPhase == ASYNC_PHASE_PREPARE)
    {
        UpdateSaveAddresses();
        AsyncSave_PrepareSector();
        sAsyncTries = 0;
        sAsyncWaitFrames = 0;
        sAsyncPhase = ASYNC_PHASE_ERASE;
    }
}

// TRUE once the sector's image was built from the save data, so changes to that
// data no longer get into this save
bool8 AsyncSave_IsSectorTaken(u16 sectorId)
{
    u8 i;

    for (i = 0; i < NUM_SECTORS_PER_SLOT; i++)
    {
        if (sAsyncSectorOrder[i] == sectorId)
            break;
    }
    return i < sAsyncStep || (i == sAsyncStep && sAsyncPhase != ASYNC_PHASE_PREPARE);
}

// Erases one of the Hall of Fame and Trainer Tower sectors, like
// SAVE_OVERWRITE_DIFFERENT_FILE does. index goes from 0 to ASYNC_SAVE_NUM_SPECIAL_SECTORS - 1.
void AsyncSave_EraseSpecialSector(u8 index)
{
    EraseFlashSector(SECTOR_ID_HOF_1 + index);
}

void Task_LinkFullSave(u8 taskId)
{
    switch (gTasks[taskId].data[0])
    {
    case 0:
        gSoftResetDisabled = TRUE;
        gTasks[taskId].data[0] = 1;
        break;
    case 1:
#if REVISION >= 0xA
        if (!IsLinkTaskFinished()) break;
#endif
        SetLinkStandbyCallback();
        gTasks[taskId].data[0] = 2;
        break;
    case 2:
        if (IsLinkTaskFinished())
        {
            SaveMapView();
            gTasks[taskId].data[0] = 3;
        }
        break;
    case 3:
        SetContinueGameWarpStatusToDynamicWarp();
        LinkFullSave_Init();
        gTasks[taskId].data[0] = 4;
        break;
    case 4:
        if (++gTasks[taskId].data[1] == 5)
        {
            gTasks[taskId].data[1] = 0;
            gTasks[taskId].data[0] = 5;
        }
        break;
    case 5:
        if (LinkFullSave_WriteSector())
            gTasks[taskId].data[0] = 6;
        else
            gTasks[taskId].data[0] = 4;
        break;
    case 6:
        LinkFullSave_ReplaceLastSector();
        gTasks[taskId].data[0] = 7;
        break;
    case 7:
#if REVISION >= 0xA
        if (!IsLinkTaskFinished()) break;
#endif
        ClearContinueGameWarpStatus2();
        SetLinkStandbyCallback();
        gTasks[taskId].data[0] = 8;
        break;
    case 8:
        if (IsLinkTaskFinished())
        {
            LinkFullSave_SetLastSectorSignature();
#if REVISION >= 0xA
            svc_FinishSave();
#endif
            gTasks[taskId].data[0] = 9;
        }
        break;
    case 9:
#if REVISION >= 0xA
        if (!IsLinkTaskFinished()) break;
#endif
        SetLinkStandbyCallback();
        gTasks[taskId].data[0] = 10;
        break;
    case 10:
        if (IsLinkTaskFinished())
            gTasks[taskId].data[0]++;
        break;
    case 11:
        if (++gTasks[taskId].data[1] > 5)
        {
            gSoftResetDisabled = FALSE;
            DestroyTask(taskId);
        }
        break;
    }
}
