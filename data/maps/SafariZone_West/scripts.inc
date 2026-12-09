SafariZone_West_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, SafariZone_West_OnResume
	map_script MAP_SCRIPT_ON_TRANSITION, SafariZone_West_OnTransition
	.byte 0

SafariZone_West_OnResume::
	call_if_set FLAG_SYS_SPECIAL_WILD_BATTLE, SafariZone_West_EventScript_TryRemoveStaticMon
	end

SafariZone_West_EventScript_TryRemoveStaticMon::
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, EventScript_Return
	removeobject VAR_LAST_TALKED
	return

SafariZone_West_OnTransition::
	call_if_unset FLAG_FOUGHT_JIRACHI, SafariZone_West_EventScript_ShowJirachi
	end

SafariZone_West_EventScript_ShowJirachi::
	clearflag FLAG_HIDE_JIRACHI
	return

SafariZone_West_EventScript_Jirachi::
	goto_if_questlog EventScript_ReleaseEnd
	special QuestLog_CutRecording
	lock
	faceplayer
	setwildbattle SPECIES_JIRACHI, 85
	waitse
	playmoncry SPECIES_JIRACHI, CRY_MODE_ENCOUNTER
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
	goto_if_eq VAR_RESULT, B_OUTCOME_WON, SafariZone_West_EventScript_DefeatedJirachi
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, SafariZone_West_EventScript_RanFromJirachi
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, SafariZone_West_EventScript_RanFromJirachi
	setflag FLAG_FOUGHT_JIRACHI
	release
	end

SafariZone_West_EventScript_DefeatedJirachi::
	setflag FLAG_FOUGHT_JIRACHI
	goto EventScript_RemoveStaticMon
	end

SafariZone_West_EventScript_RanFromJirachi::
	setvar VAR_0x8004, SPECIES_JIRACHI
	goto EventScript_MonFlewAway
	end

SafariZone_West_EventScript_RestHouseSign::
	msgbox SafariZone_West_Text_RestHouse, MSGBOX_SIGN
	end

SafariZone_West_EventScript_LostTeethNotice::
	msgbox SafariZone_West_Text_PleaseFindWardensLostTeeth, MSGBOX_SIGN
	end

SafariZone_West_EventScript_TrainerTips::
	msgbox SafariZone_West_Text_SearchForSecretHouse, MSGBOX_SIGN
	end

SafariZone_West_EventScript_AreaSign::
	msgbox SafariZone_West_Text_AreaSign, MSGBOX_SIGN
	end
