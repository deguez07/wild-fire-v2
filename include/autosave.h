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

// Called when the field controls get locked (a script or menu starts). A
// running autosave keeps going, but remembers what the save data looks like,
// and is dropped later if the script or menu changed it.
void Autosave_OnFieldControlsLocked(void);

// Called when the player is about to go to another map (a warp or a map
// connection), before the new map's data is loaded. A running autosave stays a
// save of the area where it started.
void Autosave_OnMapChangeStart(void);

// Called by the async save each time it copies a sector from the save data.
void Autosave_OnSectorTaken(u16 sectorId);

// TRUE while an autosave is writing its sectors. The encryption key must not
// change then, so all the sectors use the same one.
bool8 Autosave_IsWritingSave(void);

// Called before any other save, load or special sector access. A running
// autosave is dropped, since it shares the save buffer and counters.
void Autosave_OnOtherSaveAccess(void);

// Called by every function that changes the PC storage (or hands out a pointer
// into it). The PC storage is left out of the hash because it's large.
void Autosave_OnPcStorageChanged(void);

// Called when a battle that isn't against a trainer starts. An autosave that is
// already running keeps going in the background during the battle, and one
// that is only queued is dropped, so the game doesn't save after a wild battle.
void Autosave_OnWildBattleStart(void);

// Called when the battle transition ends, right before the battle starts.
void Autosave_OnBattleTransitionEnd(void);

// Runs once per battle frame, from BattleMainCB2
void Autosave_UpdateInBattle(void);

// Called when the overworld is set up again (warp, return from a menu or battle).
// An unfinished autosave keeps going if it can tell whether the data changed.
void Autosave_OnOverworldReset(void);

#endif // GUARD_AUTOSAVE_H
