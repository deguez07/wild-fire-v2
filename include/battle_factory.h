#ifndef GUARD_BATTLE_FACTORY_H
#define GUARD_BATTLE_FACTORY_H

#define FACTORY_RENTAL_CHOICES (FRONTIER_PARTY_SIZE * 2)

bool8 IsFactoryChallengeInProgress(void);
void ResetFactoryRentsCount(void);

// For scripts, through CallFrontierUtilFunc
void GenerateFactoryRentals(void);
void RentFactoryMons(void);
void SwapFactoryMons(void);
void PrepareFactorySwap(void);
void ResumeFactoryChallenge(void);
void BufferFactoryTypeHint(void);
void BufferFactoryStyleHint(void);

// The opponent's team is chosen before the player's, to give hints about it
void ChooseFactoryOpponentMons(void);
void FillFactoryOpponentParty(void);

// For the screens
u16 CreateFactoryRentalChoice(u8 choice, struct Pokemon *mon);
void SetFactoryRental(u8 slot, u16 monId, struct Pokemon *mon);
void SwapFactoryRental(u8 slot, u8 opponentSlot);

// battle_factory_screen.c
void DoBattleFactorySelectScreen(void);
void DoBattleFactorySwapScreen(void);

#endif // GUARD_BATTLE_FACTORY_H
