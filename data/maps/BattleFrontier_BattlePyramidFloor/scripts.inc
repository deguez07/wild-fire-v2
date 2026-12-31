@ The floors are built by src/battle_pyramid.c. VAR_TEMP_1 is 1 after losing a battle, and VAR_TEMP_2 after winning one
BattleFrontier_BattlePyramidFloor_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, BattleFrontier_BattlePyramidFloor_OnResume
	map_script MAP_SCRIPT_ON_FRAME_TABLE, BattleFrontier_BattlePyramidFloor_OnFrame
	.byte 0

@ After a rest, the whole party is still loaded
BattleFrontier_BattlePyramidFloor_OnResume::
	frontier_getstatus
	goto_if_eq VAR_TEMP_CHALLENGE_STATUS, FRONTIER_STATUS_PAUSED, BattleFrontier_BattlePyramidFloor_EventScript_EndOnResume
	frontier_resetsketch
	frontier_get FRONTIER_DATA_BATTLE_OUTCOME
	switch VAR_RESULT
	case 0, BattleFrontier_BattlePyramidFloor_EventScript_EndOnResume
	case B_OUTCOME_RAN, BattleFrontier_BattlePyramidFloor_EventScript_EndOnResume
	case B_OUTCOME_PLAYER_TELEPORTED, BattleFrontier_BattlePyramidFloor_EventScript_EndOnResume
	case B_OUTCOME_LOST, BattleFrontier_BattlePyramidFloor_EventScript_BattleLost
	case B_OUTCOME_DREW, BattleFrontier_BattlePyramidFloor_EventScript_BattleLost
	case B_OUTCOME_FORFEITED, BattleFrontier_BattlePyramidFloor_EventScript_BattleLost
	setvar VAR_TEMP_2, 1
BattleFrontier_BattlePyramidFloor_EventScript_EndOnResume::
	end

BattleFrontier_BattlePyramidFloor_EventScript_BattleLost::
	setvar VAR_TEMP_1, 1
	end

BattleFrontier_BattlePyramidFloor_OnFrame::
	map_script_2 VAR_TEMP_1, 1, BattleFrontier_BattlePyramid_EventScript_WarpToLobbyLost
	map_script_2 VAR_TEMP_CHALLENGE_STATUS, FRONTIER_STATUS_PAUSED, BattleFrontier_BattlePyramid_EventScript_ResumeChallenge
	map_script_2 VAR_TEMP_2, 1, BattleFrontier_BattlePyramidFloor_EventScript_GrowLight
	.2byte 0

BattleFrontier_BattlePyramid_EventScript_WhitedOut::
	msgbox Text_WhitedOut
BattleFrontier_BattlePyramid_EventScript_WarpToLobbyLost::
	lockall
	closemessage
	setvar VAR_TEMP_1, 0
	frontier_set FRONTIER_DATA_CHALLENGE_STATUS, FRONTIER_STATUS_LOST
	warp MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_LOBBY, 7, 13
	waitstate
	end

@ From here on, the challenge is lost if the game is turned off without resting again
BattleFrontier_BattlePyramid_EventScript_ResumeChallenge::
	lockall
	textcolor NPC_TEXT_COLOR_NEUTRAL
	message BattleFrontier_BattlePyramidFloor_Text_ResumingQuest
	waitmessage
	frontier_setsavespot FRONTIER_SAVE_SPOT_LOBBY
	frontier_save FRONTIER_STATUS_SAVING
	playse SE_SAVE
	waitse
	setvar VAR_TEMP_CHALLENGE_STATUS, FRONTIER_STATUS_HANDLED
	special SavePlayerParty
	frontier_setpartyorder
	closemessage
	releaseall
	end

BattleFrontier_BattlePyramidFloor_EventScript_GrowLight::
	lockall
	setvar VAR_TEMP_2, 0
	pyramid_growlight
	waitstate
	releaseall
	end

@ When the player steps on the exit
BattlePyramid_EventScript_NextFloor::
	lockall
	frontier_battlewon
	goto_if_eq VAR_RESULT, FRONTIER_STAGES_PER_CHALLENGE, BattlePyramid_EventScript_GoToTop
	pyramid_startfloor
	warp MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR, 1, 1 @ Moved to the floor's entrance
	waitstate
	end

BattlePyramid_EventScript_GoToTop::
	warp MAP_BATTLE_FRONTIER_BATTLE_PYRAMID_TOP, 17, 17
	waitstate
	end

@ When a Trainer sees the player
BattlePyramid_EventScript_TrainerApproach::
	lock
	pyramid_setopponent
	special EndTrainerApproach
	waitstate
	goto BattlePyramid_EventScript_BattleTrainer
	end

BattlePyramid_EventScript_Trainer::
	lock
	faceplayer
	pyramid_setopponent
	goto_if_eq VAR_RESULT, TRUE, BattlePyramid_EventScript_TrainerHint
	special SetUpTrainerMovement
BattlePyramid_EventScript_BattleTrainer::
	frontier_getopponentintro
	msgbox gStringVar4
	closemessage
	setvar VAR_0x8004, SPECIAL_BATTLE_TOWER
	special StartSpecialBattle
	waitstate
	goto_if_eq VAR_TEMP_1, 1, BattleFrontier_BattlePyramid_EventScript_WarpToLobbyLost
	pyramid_settrainerbattled
BattlePyramid_EventScript_TrainerHint::
	pyramid_gethint
	msgbox gStringVar4
	release
	end

BattlePyramid_EventScript_Item::
	lock
	textcolor NPC_TEXT_COLOR_NEUTRAL
	waitse
	pyramid_getitem
	copyvar VAR_0x8004, VAR_0x8000
	setvar VAR_0x8005, 1
	bufferitemname STR_VAR_2, VAR_0x8000
	checkitemspace VAR_0x8000
	goto_if_eq VAR_RESULT, FALSE, BattlePyramid_EventScript_NoRoomForItem
	removeobject VAR_LAST_TALKED
	additem VAR_0x8000
	pyramid_removeitem
	playfanfare MUS_LEVEL_UP
	message Text_FoundOneItem
	waitfanfare
	waitmessage
	msgbox BattleFrontier_BattlePyramidFloor_Text_PutItemInBattleBag
	release
	end

BattlePyramid_EventScript_NoRoomForItem::
	msgbox Text_FoundOneItem
	msgbox BattleFrontier_BattlePyramidFloor_Text_BattleBagFull
	release
	end

@ From the START menu
BattlePyramid_EventScript_Rest::
	lockall
	textcolor NPC_TEXT_COLOR_NEUTRAL
	msgbox BattleFrontier_BattlePyramidFloor_Text_ConfirmRest, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, BattlePyramid_EventScript_CloseMenuPrompt
	message BattleFrontier_BattlePyramidFloor_Text_SavingQuest
	waitmessage
	frontier_resetsketch
	frontier_setsavespot FRONTIER_SAVE_SPOT_HERE
	frontier_save FRONTIER_STATUS_PAUSED
	playse SE_SAVE
	waitse
	fadescreen FADE_TO_BLACK
	frontier_reset
	end

BattlePyramid_EventScript_Retire::
	lockall
	textcolor NPC_TEXT_COLOR_NEUTRAL
	message BattleFrontier_BattlePyramidFloor_Text_ConfirmRetire
	waitmessage
	multichoicedefault 20, 8, MULTICHOICE_YES_NO, 1, FALSE
	goto_if_eq VAR_RESULT, 0, BattleFrontier_BattlePyramid_EventScript_WarpToLobbyLost
BattlePyramid_EventScript_CloseMenuPrompt::
	closemessage
	releaseall
	end
