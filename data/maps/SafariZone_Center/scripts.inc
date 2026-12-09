SafariZone_Center_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, SafariZone_Center_OnResume
	map_script MAP_SCRIPT_ON_TRANSITION, SafariZone_Center_OnTransition
	.byte 0

SafariZone_Center_OnResume::
	call_if_set FLAG_SYS_SPECIAL_WILD_BATTLE, SafariZone_Center_EventScript_TryRemoveStaticMon
	end

SafariZone_Center_EventScript_TryRemoveStaticMon::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, EventScript_Return
	removeobject VAR_LAST_TALKED
	return

SafariZone_Center_OnTransition::
	setworldmapflag FLAG_WORLD_MAP_SAFARI_ZONE_CENTER
	call_if_unset FLAG_FOUGHT_REGISTEEL, SafariZone_Center_EventScript_ShowRegisteel
	end

SafariZone_Center_EventScript_ShowRegisteel::
	clearflag FLAG_HIDE_REGISTEEL
	return

SafariZone_Center_EventScript_Registeel::
	goto_if_questlog EventScript_ReleaseEnd
	special QuestLog_CutRecording
	lock
	faceplayer
	setwildbattle SPECIES_REGISTEEL, 85
	waitse
	playmoncry SPECIES_REGISTEEL, CRY_MODE_ENCOUNTER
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
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, SafariZone_Center_EventScript_DefeatedRegisteel
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, SafariZone_Center_EventScript_RanFromRegisteel
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, SafariZone_Center_EventScript_RanFromRegisteel
	setflag FLAG_FOUGHT_REGISTEEL
	release
	end

SafariZone_Center_EventScript_DefeatedRegisteel::
	setflag FLAG_FOUGHT_REGISTEEL
	goto EventScript_RemoveStaticMon
	end

SafariZone_Center_EventScript_RanFromRegisteel::
	setvar VAR_0x8004, SPECIES_REGISTEEL
	goto EventScript_MonFlewAway
	end

SafariZone_Center_EventScript_RestHouseSign::
	msgbox SafariZone_Center_Text_RestHouse, MSGBOX_SIGN
	end

SafariZone_Center_EventScript_TrainerTips::
	msgbox SafariZone_Center_Text_WarpPanelTips, MSGBOX_SIGN
	end

SafariZone_Center_EventScript_AreaSign::
	msgbox SafariZone_Center_Text_CenterArea, MSGBOX_SIGN
	end

SafariZone_Center_EventScript_RockSlideWorker::
	msgbox SafariZone_Center_Text_RockSlideEntranceClosed, MSGBOX_NPC
	end

SafariZone_Center_EventScript_RockSlideBoulder::
	msgbox SafariZone_Center_Text_RocksBlockTheWay, MSGBOX_SIGN
	end
