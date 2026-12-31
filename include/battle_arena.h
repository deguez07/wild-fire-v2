#ifndef GUARD_BATTLE_ARENA_H
#define GUARD_BATTLE_ARENA_H

void BattleArena_InitPoints(void);
s32 BattleArena_GetMindPoints(u16 move);
void BattleArena_AddMindPoints(u8 battler);
void BattleArena_AddSkillPoints(u8 battler);
void BattleArena_SetRepeatedStatus(u8 battler);
void BattleArena_DeductSkillPoints(u8 battler, u16 stringId);
void BattleArena_LoseMon(u8 battler);
void BattleArena_PrintRefereeText(u8 textId);
u8 BattleArena_ShowJudgmentWindow(u8 *state);

#endif // GUARD_BATTLE_ARENA_H
