#ifndef GUARD_BATTLE_DOME_H
#define GUARD_BATTLE_DOME_H

#include "constants/battle_dome.h"

// The trainers of a tournament are known by their seed, from 0 for the favorite to
// DOME_TRAINERS_COUNT - 1. Their position is where their name is in the tournament tree.
#define DOME_NO_SEED 0xFF

// The tournament, in src/battle_dome.c
u8 GetDomePosition(u8 seed);
u8 GetDomeSeedAtPosition(u8 position);
u8 GetDomePlayerSeed(void);
u8 GetFirstDomeMatchOfRound(u8 round);
u8 GetDomeMatchRound(u8 match);
u8 GetDomeMatchOfTrainer(u8 seed, u8 round);
void GetDomeMatchSeeds(u8 match, u8 *seeds);
bool8 IsEliminatedInDomeRound(u8 seed, u8 round);
u8 GetDomeRoundsWon(u8 seed);
bool8 HasForfeitedDomeMatch(u8 seed);
u16 GetDomeMoveThatEliminated(u8 seed);
bool8 HasReachedDomeRound(u8 seed, u8 round);
u16 GetDomeTrainerId(u8 seed);
void CopyDomeTrainerName(u8 *dst, u8 seed);
u16 GetDomeTrainerSpecies(u8 seed, u8 monId);
u16 GetDomeTrainerMove(u8 seed, u8 monId, u8 moveSlot);
u8 GetDomeTrainerNature(u8 seed, u8 monId);
void GetDomeTrainerEvs(u8 seed, u8 monId, u8 *evs);
u16 GetDomePlayerOpponentId(void);
void FillDomeOpponentParty(void);

// Called by scripts, through CallFrontierUtilFunc
void InitDomeResults(void);
void InitDomeTournament(void);
void ResolveDomeRound(void);
void DisqualifyFromDomeTournament(void);
void SaveDomeSelectedMons(void);
void GetDomeReputation(void);
void IsDomePlayerSeededHigher(void);
void BufferDomeRoundName(void);
void BufferDomeChampionName(void);

// The screens, in src/battle_dome_screen.c
void ShowDomeOpponentInfo(void);
void ShowDomeTournamentTree(void);
void ShowDomePreviousTree(void);
void ShowDomeRoundResults(void);

// In src/battle_dome_confetti.c
void StartDomeConfetti(void);

#endif // GUARD_BATTLE_DOME_H
