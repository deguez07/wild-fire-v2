#ifndef GUARD_BATTLE_PIKE_H
#define GUARD_BATTLE_PIKE_H

bool8 InBattlePike(void);
bool8 InPikeWildMonRoom(void);
bool8 TryGeneratePikeWildMon(bool8 checkAbility);
void CloseBattlePikeCurtain(void);

void StartPikeChallenge(void);
void SetPikeHint(void);
void GetPikeHint(void);
void GetPikeHintedDoor(void);
void EnterPikeRoom(void);
void GetPikeRoomType(void);
void SetPikeRoomObjects(void);
void LeavePikeRoom(void);
void GetPikeStatus(void);
void GetPikeStatusMon(void);
void FlashPikeScreen(void);
void HealOneOrTwoPikeMons(void);
void HealBeforePikeQueen(void);
void BufferPikeNpcSpeech(void);
void RestorePikeHeldItems(void);
void IsInBattlePike(void);

#endif // GUARD_BATTLE_PIKE_H
