#ifndef GUARD_BATTLE_TOWER_H
#define GUARD_BATTLE_TOWER_H

#include "global.h"

struct BattleFrontierTrainer
{
    u8 facilityClass;
    u8 trainerName[PLAYER_NAME_LENGTH + 1];
    u16 speechBefore[EASY_CHAT_BATTLE_WORDS_COUNT];
    u16 speechWin[EASY_CHAT_BATTLE_WORDS_COUNT];
    u16 speechLose[EASY_CHAT_BATTLE_WORDS_COUNT];
    const u16 *monSet; // Ends with 0xFFFF
};

struct FacilityMon
{
    u16 species;
    u16 moves[MAX_MON_MOVES];
    u8 itemTableId;
    u8 evSpread;
    u8 nature;
};

#define TRAINER_ID_NONE 0xFFFF

extern const struct FacilityMon gBattleFrontierMons[];
extern const struct BattleFrontierTrainer gBattleFrontierTrainers[];

u16 GetFacilityMonHeldItem(const struct FacilityMon *facilityMon);
void CreateFacilityMon(struct Pokemon *mon, const struct FacilityMon *facilityMon, u8 fixedIV, u32 otId);
void CreateFacilityMonWithPersonality(struct Pokemon *mon, const struct FacilityMon *facilityMon, u8 fixedIV, u32 personality, u32 otId);

// Battle Frontier trainers
u16 GetRandomScaledFrontierTrainerId(u16 challengeNum, u8 battleNum);
u16 GetRandomFrontierMon(u16 trainerId);
u8 GetFrontierTrainerFixedIvs(u16 trainerId);
void SetNextFrontierOpponent(void);
void SetNextPikeOpponents(u8 roomType);
u8 ChoosePyramidTrainer(u8 floor, u8 trainersBefore);
u8 GetFrontierTrainerGender(u16 trainerId);
u8 GetFrontierTrainerFrontSpriteId(u16 trainerId);
u8 GetFrontierOpponentClass(u16 trainerId);
void GetFrontierTrainerName(u8 *dst, u16 trainerId);
void CopyFrontierTrainerText(u8 whichText, u16 trainerId);
void FrontierSpeechToString(const u16 *words);
void StartSpecialBattle(void);

// The partner in the Battle Tower's Multi Battles
bool8 HasTowerPartner(void);
void LoadTowerPartnerCandidates(void);
void ShowTowerPartnerMessage(void);
u8 GetTowerPartnerGfx(void);

// Trainer received by Mystery Event, for the house in Seven Island
void ClearEReaderTrainer(struct BattleTowerEReaderTrainer *ereaderTrainer);
void ValidateEReaderTrainer(void);
u8 GetEreaderTrainerFrontSpriteId(void);
u8 GetEreaderTrainerClassId(void);
void CopyEReaderTrainerName5(u8 *trainerName);

#endif //GUARD_BATTLE_TOWER_H
