#ifndef GUARD_BATTLE_PYRAMID_H
#define GUARD_BATTLE_PYRAMID_H

bool8 InBattlePyramid(void);
bool8 InBattlePyramidFloor(void);
bool8 IsUsingBattleBag(void);

// Called while a floor is loaded, instead of using the map's data
void GeneratePyramidFloor(void);
void LoadPyramidFloorObjects(void);
void LoadPyramidFloorObjectScripts(void);
void LoadPyramidFloorPalette(void);
void WritePyramidLightScanlineEffectBuffer(void);
bool8 IsPyramidExitAt(s16 x, s16 y);

bool8 WasPyramidTrainerBattled(u8 objectEventId);
bool8 TryGeneratePyramidWildMon(bool8 checkAbility);
u8 GetPyramidWildEncounterRate(void);
u8 GetPyramidRunMultiplier(void);
u16 GetPyramidPickupItem(void);

void StartPyramidChallenge(void);
void StartPyramidFloor(void);
void GetPyramidItem(void);
void RemovePyramidItem(void);
void SetPyramidOpponent(void);
void SetPyramidTrainerBattled(void);
void BufferPyramidHint(void);
void GrowPyramidLight(void);
void IsInBattlePyramid(void);
void GetPyramidRound(void);
void DoPyramidMonsHaveHeldItems(void);
void ClearPyramidHeldItems(void);
void ExchangeBattleBag(void);
void StoreHeldItemsInBattleBag(void);
void OpenBattleBag(void);

#endif // GUARD_BATTLE_PYRAMID_H
