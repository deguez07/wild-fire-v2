#ifndef GUARD_CONSTANTS_BATTLE_ARENA_H
#define GUARD_CONSTANTS_BATTLE_ARENA_H

// How many turns a pair of Pokémon has before the referee decides
#define ARENA_TURNS 3

#define ARENA_JUDGMENT_WINDOWS 3

#define ARENA_CATEGORY_MIND  0
#define ARENA_CATEGORY_SKILL 1
#define ARENA_CATEGORY_BODY  2

// BattleArena_ShowJudgmentWindow
#define ARENA_RESULT_RUNNING     0 // Call it again
#define ARENA_RESULT_STEP_DONE   1 // The script can go on
#define ARENA_RESULT_PLAYER_WON  2
#define ARENA_RESULT_PLAYER_LOST 3
#define ARENA_RESULT_TIE         4

// arenarefereetext
#define ARENA_REF_COMMENCE_BATTLE 0
#define ARENA_REF_THATS_IT        1
#define ARENA_REF_JUDGE_MIND      2
#define ARENA_REF_JUDGE_SKILL     3
#define ARENA_REF_JUDGE_BODY      4
#define ARENA_REF_PLAYER_WON      5
#define ARENA_REF_OPPONENT_WON    6
#define ARENA_REF_DRAW            7

#endif // GUARD_CONSTANTS_BATTLE_ARENA_H
