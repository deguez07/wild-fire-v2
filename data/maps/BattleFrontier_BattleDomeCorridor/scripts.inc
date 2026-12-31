BattleFrontier_BattleDomeCorridor_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, BattleFrontier_BattleDomeCorridor_OnFrame
	.byte 0

BattleFrontier_BattleDomeCorridor_OnFrame::
	map_script_2 VAR_TEMP_0, 0, BattleFrontier_BattleDomeCorridor_EventScript_WalkThroughCorridor
	.2byte 0

@ Single Battles are to the left and Double Battles to the right
BattleFrontier_BattleDomeCorridor_EventScript_WalkThroughCorridor::
	lockall
	delay 16
	setvar VAR_TEMP_0, 1
	setvar VAR_TEMP_2, 13
	goto_if_eq VAR_FRONTIER_BATTLE_MODE, FRONTIER_MODE_DOUBLES, BattleFrontier_BattleDomeCorridor_EventScript_WalkRight
	applymovement LOCALID_DOME_CORRIDOR_ATTENDANT, BattleFrontier_BattleDomeCorridor_Movement_AttendantWalkToSinglesDoor
	applymovement LOCALID_PLAYER, BattleFrontier_BattleDomeCorridor_Movement_PlayerWalkToSinglesDoor
	goto BattleFrontier_BattleDomeCorridor_EventScript_EnterDoor
	end

BattleFrontier_BattleDomeCorridor_EventScript_WalkRight::
	setvar VAR_TEMP_2, 37
	applymovement LOCALID_DOME_CORRIDOR_ATTENDANT, BattleFrontier_BattleDomeCorridor_Movement_AttendantWalkToDoublesDoor
	applymovement LOCALID_PLAYER, BattleFrontier_BattleDomeCorridor_Movement_PlayerWalkToDoublesDoor
BattleFrontier_BattleDomeCorridor_EventScript_EnterDoor::
	waitmovement 0
	opendoor VAR_TEMP_2, 3
	waitdooranim
	applymovement LOCALID_DOME_CORRIDOR_ATTENDANT, BattleFrontier_BattleDomeCorridor_Movement_AttendantEnterDoor
	applymovement LOCALID_PLAYER, BattleFrontier_BattleDomeCorridor_Movement_PlayerEnterDoor
	waitmovement 0
	closedoor VAR_TEMP_2, 3
	waitdooranim
	warp MAP_BATTLE_FRONTIER_BATTLE_DOME_PRE_BATTLE_ROOM, 5, 7
	waitstate
	end

BattleFrontier_BattleDomeCorridor_Movement_PlayerWalkToSinglesDoor::
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_in_place_faster_up
	step_end

BattleFrontier_BattleDomeCorridor_Movement_AttendantWalkToSinglesDoor::
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	step_end

BattleFrontier_BattleDomeCorridor_Movement_PlayerWalkToDoublesDoor::
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_faster_up
	step_end

BattleFrontier_BattleDomeCorridor_Movement_AttendantWalkToDoublesDoor::
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	step_end

BattleFrontier_BattleDomeCorridor_Movement_PlayerEnterDoor::
	walk_up
BattleFrontier_BattleDomeCorridor_Movement_AttendantEnterDoor::
	walk_up
	set_invisible
	step_end
