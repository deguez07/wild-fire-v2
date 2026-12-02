#ifndef GUARD_AUTOSAVE_H
#define GUARD_AUTOSAVE_H

// Queues an autosave. It starts once the player is free to move in the overworld.
void Autosave_Request(void);

// Records the play time of a save that was just written or loaded. An autosave
// is skipped if less than a minute of play time has passed since then.
void Autosave_OnGameSavedOrLoaded(void);

// Forgets the last save time when a new game starts.
void Autosave_OnNewGame(void);

// Runs once per overworld frame. Starts a queued autosave and writes it a
// little at a time, using the time left in each frame, while showing
// "Saving..." in the top right corner.
void Autosave_Update(void);

// Called when a battle that isn't against a trainer starts. An autosave that is
// already running keeps going in the background during the battle, and one
// that is only queued is dropped, so the game doesn't save after a wild battle.
void Autosave_OnWildBattleStart(void);

// Called when the battle transition ends, right before the battle starts.
void Autosave_OnBattleTransitionEnd(void);

// Runs once per battle frame, from BattleMainCB2
void Autosave_UpdateInBattle(void);

// Called when the overworld is set up again (warp, return from a menu or battle).
// An unfinished autosave is dropped and queued again.
void Autosave_OnOverworldReset(void);

#endif // GUARD_AUTOSAVE_H
