#ifndef GUARD_BATTLE_PALACE_H
#define GUARD_BATTLE_PALACE_H

u16 BattlePalace_ChooseMoveAndTarget(void);
bool8 BattlePalace_StartsActingInPinch(u8 battler);
u16 BattlePalace_GetPinchStringId(u8 battler);
bool8 BattlePalace_TryEscapeStatus(u8 battler);

#endif // GUARD_BATTLE_PALACE_H
