.equ MOVE_TUTOR_PRICE, 10000
.equ REQUIRED_CAUGHT_MONS, 50

TwoIsland_House_MapScripts::
	.byte 0

TwoIsland_House_EventScript_Aide::
	goto_if_questlog EventScript_ReleaseEnd
	special QuestLog_CutRecording
	lock
	faceplayer
	buffernumberstring STR_VAR_1, REQUIRED_CAUGHT_MONS
	setvar VAR_0x8004, 1
	specialvar VAR_RESULT, GetPokedexCount
	buffernumberstring STR_VAR_3, VAR_0x8006
	goto_if_lt VAR_0x8006, REQUIRED_CAUGHT_MONS, TwoIsland_House_EventScript_HaventCaughtEnough
	showmoneybox 0, 0
	msgbox TwoIsland_House_Text_TeachMonMoveForMoney, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, TwoIsland_House_EventScript_EndTutorMove
	checkmoney MOVE_TUTOR_PRICE
	goto_if_eq VAR_RESULT, FALSE, TwoIsland_House_EventScript_NotEnoughMoney
	hidemoneybox
	goto TwoIsland_House_EventScript_ChooseMonToTutor
	end

TwoIsland_House_EventScript_ChooseMonToTutor::
	msgbox TwoIsland_House_Text_TutorWhichMon
	special ChooseMonForMoveRelearner
	waitstate
	goto_if_ge VAR_0x8004, PARTY_SIZE, TwoIsland_House_EventScript_CancelTutorMove
	special IsSelectedMonEgg
	goto_if_eq VAR_RESULT, TRUE, TwoIsland_House_EventScript_CantTutorEgg
	goto_if_eq VAR_0x8005, 0, TwoIsland_House_EventScript_NoMoveToTutorMon
	goto TwoIsland_House_EventScript_ChooseMoveToTeach
	end

TwoIsland_House_EventScript_ChooseMoveToTeach::
	msgbox TwoIsland_House_Text_TeachWhichMove
	special TeachMoveRelearnerMove
	waitstate
	goto_if_eq VAR_0x8004, 0, TwoIsland_House_EventScript_ChooseMonToTutor
	showmoneybox 0, 0
	removemoney MOVE_TUTOR_PRICE
	playse SE_SHOP
	updatemoneybox
	waitse
	textcolor NPC_TEXT_COLOR_NEUTRAL
	msgbox TwoIsland_House_Text_HandedOverMoney
	call EventScript_RestorePrevTextColor
	goto TwoIsland_House_EventScript_EndTutorMove
	end

TwoIsland_House_EventScript_NoMoveToTutorMon::
	msgbox TwoIsland_House_Text_NoMoveICanTeachThatMon
	goto TwoIsland_House_EventScript_ChooseMonToTutor
	end

TwoIsland_House_EventScript_CantTutorEgg::
	msgbox TwoIsland_House_Text_CantTeachAnEgg
	goto TwoIsland_House_EventScript_ChooseMonToTutor
	end

TwoIsland_House_EventScript_CancelTutorMove::
	showmoneybox 0, 0
	goto TwoIsland_House_EventScript_EndTutorMove
	end

TwoIsland_House_EventScript_HaventCaughtEnough::
	msgbox TwoIsland_House_Text_HaventCaughtEnough
	release
	end

TwoIsland_House_EventScript_NotEnoughMoney::
	msgbox TwoIsland_House_Text_NotEnoughMoney
	hidemoneybox
	release
	end

TwoIsland_House_EventScript_EndTutorMove::
	msgbox TwoIsland_House_Text_ComeBackToLearnMove
	hidemoneybox
	release
	end
