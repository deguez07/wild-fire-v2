@ Unused
EventScript_CheckFallDownHole::
	map_script_2 VAR_ICE_STEP_COUNT, 0, EventScript_FallDownHole
	.2byte 0

@ Unused
EventScript_FixCrackedGround::
	copyvar VAR_ICE_STEP_COUNT, 1
	end

EventScript_FallDownHole::
	lockall
	specialvar VAR_RESULT, IsFastMapChange
	goto_if_eq VAR_RESULT, TRUE, EventScript_FallDownHoleFast
	delay 20
	applymovement LOCALID_PLAYER, Movement_SetInvisible
	waitmovement 0
	playse SE_FALL
	delay 60
	warphole MAP_UNDEFINED
	waitstate
	end

@ Differs from the script above by assuming the warp destination has already been set
EventScript_DoFallWarp::
	lockall
	specialvar VAR_RESULT, IsFastMapChange
	goto_if_eq VAR_RESULT, TRUE, EventScript_DoFallWarpFast
	delay 20
	applymovement LOCALID_PLAYER, Movement_SetInvisible
	waitmovement 0
	playse SE_FALL
	delay 60
	special DoFallWarp
	waitstate
	end

Movement_SetInvisible:
	set_invisible
	step_end

@ GAME SPEED: FAST
EventScript_FallDownHoleFast::
	delay 4
	applymovement LOCALID_PLAYER, Movement_SetInvisible
	waitmovement 0
	playse SE_FALL
	delay 6
	warphole MAP_UNDEFINED
	waitstate
	end

EventScript_DoFallWarpFast::
	delay 4
	applymovement LOCALID_PLAYER, Movement_SetInvisible
	waitmovement 0
	playse SE_FALL
	delay 6
	special DoFallWarp
	waitstate
	end
