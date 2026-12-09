SSAnne_Exterior_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, SSAnne_Exterior_OnResume
	map_script MAP_SCRIPT_ON_TRANSITION, SSAnne_Exterior_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, SSAnne_Exterior_OnFrame
	.byte 0

SSAnne_Exterior_OnResume::
	call_if_set FLAG_SYS_SPECIAL_WILD_BATTLE, SSAnne_Exterior_EventScript_TryRemoveStaticMon
	end

SSAnne_Exterior_EventScript_TryRemoveStaticMon::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, EventScript_Return
	removeobject VAR_LAST_TALKED
	return

SSAnne_Exterior_OnTransition::
	setworldmapflag FLAG_WORLD_MAP_SSANNE_EXTERIOR
	call_if_unset FLAG_FOUGHT_SUICUNE, SSAnne_Exterior_EventScript_ShowSuicune
	call_if_unset FLAG_FOUGHT_MEW, SSAnne_Exterior_EventScript_ShowMew
	call_if_unset FLAG_HIDE_SS_ANNE, SSAnne_Exterior_EventScript_HideWorkers
	call_if_ge VAR_MAP_SCENE_VERMILION_CITY, 3, SSAnne_Exterior_EventScript_SkipTicketCheck
	end

@ The dock workers only stand at the empty berth once the ship has sailed.
SSAnne_Exterior_EventScript_HideWorkers::
	setflag FLAG_TEMP_1
	return

@ After the ship has sailed the player can only get here by the wooden pier,
@ so walking back up the gangway into Vermilion must not run the ticket check.
SSAnne_Exterior_EventScript_SkipTicketCheck::
	setvar VAR_VERMILION_CITY_TICKET_CHECK_TRIGGER, 1
	return

SSAnne_Exterior_EventScript_ShowSuicune::
	clearflag FLAG_HIDE_SUICUNE
	return

SSAnne_Exterior_EventScript_ShowMew::
	clearflag FLAG_HIDE_MEW
	return

SSAnne_Exterior_EventScript_Suicune::
	goto_if_questlog EventScript_ReleaseEnd
	special QuestLog_CutRecording
	lock
	faceplayer
	setwildbattle SPECIES_SUICUNE, 85
	waitse
	playmoncry SPECIES_SUICUNE, CRY_MODE_ENCOUNTER
	message Text_Gyaoo
	waitmessage
	waitmoncry
	delay 10
	playbgm MUS_ENCOUNTER_GYM_LEADER, 0
	waitbuttonpress
	setflag FLAG_SYS_SPECIAL_WILD_BATTLE
	special StartLegendaryBattle
	waitstate
	clearflag FLAG_SYS_SPECIAL_WILD_BATTLE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, SSAnne_Exterior_EventScript_DefeatedSuicune
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, SSAnne_Exterior_EventScript_RanFromSuicune
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, SSAnne_Exterior_EventScript_RanFromSuicune
	setflag FLAG_FOUGHT_SUICUNE
	release
	end

SSAnne_Exterior_EventScript_DefeatedSuicune::
	setflag FLAG_FOUGHT_SUICUNE
	goto EventScript_RemoveStaticMon
	end

SSAnne_Exterior_EventScript_RanFromSuicune::
	setvar VAR_0x8004, SPECIES_SUICUNE
	goto EventScript_MonFlewAway
	end

SSAnne_Exterior_EventScript_Mew::
	goto_if_questlog EventScript_ReleaseEnd
	special QuestLog_CutRecording
	lock
	faceplayer
	setwildbattle SPECIES_MEW, 85
	waitse
	playmoncry SPECIES_MEW, CRY_MODE_ENCOUNTER
	message SSAnne_Exterior_Text_Mew
	waitmessage
	waitmoncry
	delay 10
	playbgm MUS_ENCOUNTER_GYM_LEADER, 0
	waitbuttonpress
	setflag FLAG_SYS_SPECIAL_WILD_BATTLE
	special StartLegendaryBattle
	waitstate
	clearflag FLAG_SYS_SPECIAL_WILD_BATTLE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, SSAnne_Exterior_EventScript_DefeatedMew
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, SSAnne_Exterior_EventScript_RanFromMew
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, SSAnne_Exterior_EventScript_RanFromMew
	setflag FLAG_FOUGHT_MEW
	release
	end

SSAnne_Exterior_EventScript_DefeatedMew::
	setflag FLAG_FOUGHT_MEW
	goto EventScript_RemoveStaticMon
	end

SSAnne_Exterior_EventScript_RanFromMew::
	setvar VAR_0x8004, SPECIES_MEW
	goto EventScript_MonFlewAway
	end

SSAnne_Exterior_Text_Mew::
	.string "Mew!$"

SSAnne_Exterior_EventScript_Worker1::
	msgbox SSAnne_Exterior_Text_Worker1, MSGBOX_NPC
	end

SSAnne_Exterior_EventScript_Worker2::
	msgbox SSAnne_Exterior_Text_Worker2, MSGBOX_NPC
	end

SSAnne_Exterior_Text_Worker1::
	.string "Sorry, kid, the berth is closed.\p"
	.string "We're fixing up the dock now that\n"
	.string "the S.S. ANNE has set sail.\p"
	.string "There's nothing but open sea out\n"
	.string "there anyway.$"

SSAnne_Exterior_Text_Worker2::
	.string "Phew… That ship sure does a number\n"
	.string "on this pier every time she docks.\p"
	.string "She won't be back until this time\n"
	.string "next year, so we've got plenty of\l"
	.string "time to get it shipshape.$"

SSAnne_Exterior_OnFrame::
	map_script_2 VAR_MAP_SCENE_VERMILION_CITY, 1, SSAnne_Exterior_ExitSSAnne
	.2byte 0

SSAnne_Exterior_ExitSSAnne::
	lockall
	getplayerxy VAR_0x8004, VAR_0x8005
	call_if_le VAR_0x8005, 6, SSAnne_Exterior_WalkDown
	call_if_ge VAR_0x8005, 7, SSAnne_Exterior_WalkInPlaceDown
	fadenewbgm MUS_SURF
	delay 50
	special DoSSAnneDepartureCutscene
	waitstate
	removeobject LOCALID_SS_ANNE
	applymovement LOCALID_PLAYER, SSAnne_Exterior_Movement_Exit
	waitmovement 0
	setvar VAR_MAP_SCENE_VERMILION_CITY, 2
	setvar VAR_VERMILION_CITY_TICKET_CHECK_TRIGGER, 0
	warp MAP_VERMILION_CITY, 23, 34
	waitstate
	releaseall
	end

SSAnne_Exterior_WalkDown::
	applymovement LOCALID_PLAYER, SSAnne_Exterior_Movement_WalkDown
	waitmovement 0
	return

SSAnne_Exterior_WalkInPlaceDown::
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	return

SSAnne_Exterior_Movement_Exit::
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

SSAnne_Exterior_Movement_WalkDown::
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end
