Route16_House_MapScripts::
	.byte 0

Route16_House_EventScript_Woman::
	lock
	faceplayer
	goto_if_set FLAG_GOT_FLIGHT_PASS, Route16_House_EventScript_AlreadyGotFlightPass
	msgbox Route16_House_Text_FoundMySecretRetreat
	checkitemspace ITEM_FLIGHT_PASS
	goto_if_eq VAR_RESULT, FALSE, Route16_House_EventScript_NoRoomForFlightPass
	giveitem_msg Route16_House_Text_ReceivedFlightPassFromGirl, ITEM_FLIGHT_PASS, 1, MUS_OBTAIN_KEY_ITEM
	msgbox Route16_House_Text_ExplainFlightPass
	setflag FLAG_GOT_FLIGHT_PASS
	release
	end

Route16_House_EventScript_NoRoomForFlightPass::
	msgbox Route16_House_Text_DontHaveAnyRoomForThis
	release
	end

Route16_House_EventScript_AlreadyGotFlightPass::
	msgbox Route16_House_Text_ExplainFlightPass
	release
	end

Route16_House_EventScript_Fearow::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_FEAROW, CRY_MODE_NORMAL
	msgbox Route16_House_Text_Fearow
	waitmoncry
	release
	end
