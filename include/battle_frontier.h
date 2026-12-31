#ifndef GUARD_BATTLE_FRONTIER_H
#define GUARD_BATTLE_FRONTIER_H

bool8 IsInBattleFrontierArea(void);
void UpdateFrontierNews(u8 facility, u8 battleMode, bool8 won);
void ShowFrontierTutorMoveDescription(u8 tutor, u8 index);

#endif // GUARD_BATTLE_FRONTIER_H
