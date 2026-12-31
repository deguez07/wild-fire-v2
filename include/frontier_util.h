#ifndef GUARD_FRONTIER_UTIL_H
#define GUARD_FRONTIER_UTIL_H

struct FrontierBrainMon
{
    u16 species;
    u16 heldItem;
    u8 fixedIV;
    u8 nature;
    u8 evs[NUM_STATS];
    u16 moves[MAX_MON_MOVES];
};

extern const u16 gFrontierBannedSpecies[];
extern const u8 *const gFrontierFacilityNames[];
extern const u8 *const gFrontierEventNames[][FRONTIER_MODE_COUNT];

void CallFrontierUtilFunc(void);
bool8 IsFrontierChallengeInProgress(void);
void GiveFrontierBattlePoints(void);
void TakeFrontierBattlePoints(void);
u16 GetFrontierBattlePoints(void);
u8 GetFrontierPartySize(void);
void SwapSelectedPartyMons(u8 battleSlot1, u8 battleSlot2);
bool8 IsTowerMultiBattle(void);
bool8 IsFrontierWinStreakActive(u8 facility, u8 battleMode);
u8 GetFrontierFacilitySymbolCount(u8 facility);
u16 GetFrontierWinStreak(void);
u16 GetFrontierChallengeNum(void);
u8 GetFrontierAiLevel(void);
u8 GetFrontierBrainStatus(void);
u8 GetFrontierBrainStatusAfterWins(u8 wins);
u8 GetFrontierBrainSymbol(void);
void SetFrontierBrainObject(void);
const struct FrontierBrainMon *GetFrontierBrainMon(u8 facility, u8 symbol, u8 monId);
void CreateFrontierBrainPokemon(void);
u8 GetFrontierBrainTrainerPicIndex(void);
u8 GetFrontierBrainTrainerClass(void);
const u8 *GetFrontierBrainName(void);
const u8 *GetFrontierBrainText(bool8 playerWon);

#endif // GUARD_FRONTIER_UTIL_H
