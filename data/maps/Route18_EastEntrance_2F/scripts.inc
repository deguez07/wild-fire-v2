.equ ABILITY_REQUIRED_CAUGHT_MONS, 175
.equ ABILITY_PRICE, 40000

Route18_EastEntrance_2F_MapScripts::
	.byte 0

Route18_EastEntrance_2F_EventScript_LeftBinoculars::
	msgbox Route18_EastEntrance_2F_Text_PalletTownInWest, MSGBOX_SIGN
	end

Route18_EastEntrance_2F_EventScript_RightBinoculars::
	msgbox Route18_EastEntrance_2F_Text_PeopleSwimming, MSGBOX_SIGN
	end

Route18_EastEntrance_2F_EventScript_Haden::
	lock
	faceplayer
	setvar VAR_0x8008, INGAME_TRADE_LICKITUNG
	call EventScript_GetInGameTradeSpeciesInfo
	goto_if_set FLAG_DID_MARC_TRADE, Route18_EastEntrance_2F_EventScript_AlreadyTraded
	msgbox Trade_Text_LookingForMonWannaTradeForMon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route18_EastEntrance_2F_EventScript_DeclineTrade
	call EventScript_ChooseMonForInGameTrade
	goto_if_ge VAR_0x8004, PARTY_SIZE, Route18_EastEntrance_2F_EventScript_DeclineTrade
	call EventScript_GetInGameTradeSpecies
	goto_if_ne VAR_RESULT, VAR_0x8009, Route18_EastEntrance_2F_EventScript_NotRequestedMon
	call EventScript_DoInGameTrade
	msgbox Trade_Text_HeyThanks
	setflag FLAG_DID_MARC_TRADE
	release
	end

Route18_EastEntrance_2F_EventScript_DeclineTrade::
	msgbox Trade_Text_AwwOhWell
	release
	end

Route18_EastEntrance_2F_EventScript_NotRequestedMon::
	bufferspeciesname STR_VAR_1, VAR_0x8009
	msgbox Trade_Text_WhatThatsNoMon
	release
	end

Route18_EastEntrance_2F_EventScript_AlreadyTraded::
	msgbox Trade_Text_IsntMyOldMonGreat
	release
	end

@ Switches a party mon to its species' other ability for a fee
Route18_EastEntrance_2F_EventScript_AbilityAide::
	goto_if_questlog EventScript_ReleaseEnd
	special QuestLog_CutRecording
	lock
	faceplayer
	buffernumberstring STR_VAR_1, ABILITY_REQUIRED_CAUGHT_MONS
	setvar VAR_0x8004, 1
	specialvar VAR_RESULT, GetPokedexCount
	buffernumberstring STR_VAR_3, VAR_0x8006
	goto_if_lt VAR_0x8006, ABILITY_REQUIRED_CAUGHT_MONS, Route18_EastEntrance_2F_EventScript_AbilityHaventCaughtEnough
	showmoneybox 0, 0
	msgbox Route18_EastEntrance_2F_Text_AbilityOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route18_EastEntrance_2F_EventScript_AbilityDecline
	checkmoney ABILITY_PRICE
	goto_if_eq VAR_RESULT, FALSE, Route18_EastEntrance_2F_EventScript_AbilityNotEnoughMoney
	hidemoneybox
	goto Route18_EastEntrance_2F_EventScript_AbilityChooseMon
	end

Route18_EastEntrance_2F_EventScript_AbilityChooseMon::
	msgbox Route18_EastEntrance_2F_Text_AbilityWhichMon
	special ChooseMonForAbilityChange
	waitstate
	goto_if_ge VAR_0x8004, PARTY_SIZE, Route18_EastEntrance_2F_EventScript_AbilityCancel
	showmoneybox 0, 0
	special BufferMonAbilityChange
	msgbox Route18_EastEntrance_2F_Text_AbilityConfirm, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route18_EastEntrance_2F_EventScript_AbilityChooseAnother
	special ChangeMonAbility
	removemoney ABILITY_PRICE
	playse SE_SHOP
	updatemoneybox
	waitse
	textcolor NPC_TEXT_COLOR_NEUTRAL
	msgbox Route18_EastEntrance_2F_Text_AbilityPaidMoney
	call EventScript_RestorePrevTextColor
	@ Re-buffer: STR_VAR_2 is now the new ability
	special BufferMonAbilityChange
	msgbox Route18_EastEntrance_2F_Text_AbilityChanged
	hidemoneybox
	release
	end

@ Not charged; back to the party menu so another mon can be picked
Route18_EastEntrance_2F_EventScript_AbilityChooseAnother::
	hidemoneybox
	goto Route18_EastEntrance_2F_EventScript_AbilityChooseMon
	end

Route18_EastEntrance_2F_EventScript_AbilityHaventCaughtEnough::
	msgbox Route18_EastEntrance_2F_Text_AbilityHaventCaughtEnough
	release
	end

Route18_EastEntrance_2F_EventScript_AbilityNotEnoughMoney::
	msgbox Route18_EastEntrance_2F_Text_AbilityNotEnoughMoney
	hidemoneybox
	release
	end

Route18_EastEntrance_2F_EventScript_AbilityCancel::
	msgbox Route18_EastEntrance_2F_Text_AbilityComeBack
	release
	end

Route18_EastEntrance_2F_EventScript_AbilityDecline::
	msgbox Route18_EastEntrance_2F_Text_AbilityComeBack
	hidemoneybox
	release
	end
