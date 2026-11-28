@ The HMs were replaced by key items. Each prompt checks for the item and the badge its HM needed.

EventScript_CutTree::
	goto_if_questlog EventScript_ReleaseEnd
	lockall
	checkitem ITEM_CHAINSAW
	goto_if_eq VAR_RESULT, FALSE, EventScript_CantCutTree
	goto_if_unset FLAG_BADGE02_GET, EventScript_CutTreeNeedsBadge
	setfieldeffectargument 0, FIELD_MOVE_USER_KEY_ITEM
	msgbox Text_CutTreeDown, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, EventScript_DontCutTree
	msgbox Text_PlayerUsedChainsaw
	closemessage
	dofieldeffect FLDEFF_USE_CUT_ON_TREE
	waitstate
	goto EventScript_CutTreeDown
	end

EventScript_FldEffCut::
	lockall
	dofieldeffect FLDEFF_USE_CUT_ON_TREE
	waitstate
	goto EventScript_CutTreeDown
	end

EventScript_CutTreeDown::
	applymovement VAR_LAST_TALKED, Movement_CutTreeDown
	waitmovement 0
	removeobject VAR_LAST_TALKED
	releaseall
	end

Movement_CutTreeDown::
	cut_tree
	step_end

EventScript_CantCutTree::
	msgbox Text_TreeCanBeCutDown, MSGBOX_SIGN
	releaseall
	end

EventScript_CutTreeNeedsBadge::
	msgbox Text_ChainsawNeedsBadge, MSGBOX_SIGN
	releaseall
	end

EventScript_DontCutTree::
	closemessage
	releaseall
	end

Text_CutTreeDown::
	.string "This tree looks like it can be cut\n"
	.string "down!\p"
	.string "Would you like to use the\n"
	.string "CHAINSAW?$"

Text_PlayerUsedChainsaw::
	.string "{PLAYER} used the CHAINSAW!$"

Text_TreeCanBeCutDown::
	.string "This tree looks like it can be cut\n"
	.string "down!$"

Text_ChainsawNeedsBadge::
	.string "This tree looks like it can be cut\n"
	.string "down!\p"
	.string "But the CHAINSAW can't be used\n"
	.string "without the CASCADEBADGE.$"

EventScript_RockSmash::
	goto_if_questlog EventScript_ReleaseEnd
	lockall
	checkitem ITEM_IRON_GLOVES
	goto_if_eq VAR_RESULT, FALSE, EventScript_CantSmashRock
	goto_if_unset FLAG_BADGE06_GET, EventScript_SmashRockNeedsBadge
	setfieldeffectargument 0, FIELD_MOVE_USER_KEY_ITEM
	msgbox Text_UseRockSmash, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, EventScript_DontSmashRock
	msgbox Text_PlayerUsedIronGloves
	closemessage
	dofieldeffect FLDEFF_USE_ROCK_SMASH
	waitstate
	goto EventScript_UseRockSmash
	end

EventScript_FldEffRockSmash::
	lockall
	dofieldeffect FLDEFF_USE_ROCK_SMASH
	waitstate
	goto EventScript_UseRockSmash
	end

EventScript_UseRockSmash::
	applymovement VAR_LAST_TALKED, Movement_BreakRock
	waitmovement 0
	removeobject VAR_LAST_TALKED
	special RockSmashWildEncounter
	goto_if_eq VAR_RESULT, FALSE, EventScript_RockSmashNoEncounter
	waitstate
	releaseall
	end

EventScript_RockSmashNoEncounter::
	releaseall
	end

Movement_BreakRock::
	rock_smash_break
	step_end

EventScript_CantSmashRock::
	msgbox Text_MaySmashRock, MSGBOX_SIGN
	end

EventScript_SmashRockNeedsBadge::
	msgbox Text_IronGlovesNeedBadge, MSGBOX_SIGN
	end

EventScript_DontSmashRock::
	closemessage
	releaseall
	end

Text_UseRockSmash::
	.string "This rock appears to be breakable.\n"
	.string "Would you like to use the\l"
	.string "IRON GLOVES?$"

Text_PlayerUsedIronGloves::
	.string "{PLAYER} used the IRON GLOVES!$"

Text_MaySmashRock::
	.string "It's a rugged rock, but it may be\n"
	.string "possible to smash it.$"

Text_IronGlovesNeedBadge::
	.string "It's a rugged rock, but it may be\n"
	.string "possible to smash it.\p"
	.string "But the IRON GLOVES can't be used\n"
	.string "without the MARSHBADGE.$"

EventScript_StrengthBoulder::
	goto_if_questlog EventScript_ReleaseEnd
	lockall
	goto_if_set FLAG_SYS_USE_STRENGTH, EventScript_AlreadyUsedStrength
	checkitem ITEM_EXOSKELETON
	goto_if_eq VAR_RESULT, FALSE, EventScript_CantMoveBoulder
	goto_if_unset FLAG_BADGE04_GET, EventScript_StrengthNeedsBadge
	setfieldeffectargument 0, FIELD_MOVE_USER_KEY_ITEM
	msgbox Text_UseStrength, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, EventScript_DontUseStrength
	closemessage
	dofieldeffect FLDEFF_USE_STRENGTH
	waitstate
	goto EventScript_UseStrength
	end

EventScript_FldEffStrength::
	lockall
	dofieldeffect FLDEFF_USE_STRENGTH
	waitstate
	goto EventScript_UseStrength
	end

EventScript_UseStrength::
	setflag FLAG_SYS_USE_STRENGTH
	msgbox Text_PlayerUsedExoskeleton, MSGBOX_SIGN
	end

EventScript_CantMoveBoulder::
	msgbox Text_MayPushBoulder, MSGBOX_SIGN
	end

EventScript_StrengthNeedsBadge::
	msgbox Text_ExoskeletonNeedsBadge, MSGBOX_SIGN
	end

EventScript_AlreadyUsedStrength::
	msgbox Text_ExoskeletonMadeMovingBouldersPossible, MSGBOX_SIGN
	end

EventScript_DontUseStrength::
	closemessage
	releaseall
	end

Text_UseStrength::
	.string "It's a big boulder, but it may be\n"
	.string "possible to push it aside.\p"
	.string "Would you like to use the\n"
	.string "EXOSKELETON?$"

Text_PlayerUsedExoskeleton::
	.string "{PLAYER} put on the EXOSKELETON!\p"
	.string "The EXOSKELETON made it possible\n"
	.string "to move boulders around!$"

Text_MayPushBoulder::
	.string "It's a big boulder, but it may be\n"
	.string "possible to push it aside.$"

Text_ExoskeletonNeedsBadge::
	.string "It's a big boulder, but it may be\n"
	.string "possible to push it aside.\p"
	.string "But the EXOSKELETON can't be used\n"
	.string "without the RAINBOWBADGE.$"

Text_ExoskeletonMadeMovingBouldersPossible::
	.string "The EXOSKELETON made it possible\n"
	.string "to move boulders around.$"

EventScript_Waterfall::
	goto_if_questlog EventScript_ReleaseEnd
	lockall
	checkitem ITEM_AQUA_ASCENDER
	goto_if_eq VAR_RESULT, FALSE, EventScript_WaterCrashingDown
	setfieldeffectargument 0, FIELD_MOVE_USER_KEY_ITEM
	msgbox Text_UseWaterfall, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, EventScript_EndWaterfall
	msgbox Text_PlayerUsedAquaAscender
	dofieldeffect FLDEFF_USE_WATERFALL
	goto EventScript_EndWaterfall

EventScript_WaterfallNeedsBadge::
	lockall
	msgbox Text_AquaAscenderNeedsBadge
	goto EventScript_EndWaterfall

EventScript_CantUseWaterfall::
	lockall
EventScript_WaterCrashingDown:
	msgbox Text_WallOfWaterCrashingDown
EventScript_EndWaterfall:
	releaseall
	end

Text_WallOfWaterCrashingDown::
	.string "A wall of water is crashing down\n"
	.string "with a mighty roar.$"

Text_UseWaterfall::
	.string "It's a large waterfall.\n"
	.string "Would you like to use the\l"
	.string "AQUA ASCENDER?$"

Text_PlayerUsedAquaAscender::
	.string "{PLAYER} used the AQUA ASCENDER!$"

Text_AquaAscenderNeedsBadge::
	.string "A wall of water is crashing down\n"
	.string "with a mighty roar.\p"
	.string "But the AQUA ASCENDER can't be\n"
	.string "used without the VOLCANOBADGE.$"

@ Unused leftover from R/S
EventScript_DeepWater::
	lockall
	checkpartymove MOVE_DIVE
	goto_if_eq VAR_RESULT, PARTY_SIZE, EventScript_MayGoUnderwater
	bufferpartymonnick STR_VAR_1, VAR_RESULT
	setfieldeffectargument 0, VAR_RESULT
	setfieldeffectargument 1, 1
	msgbox Text_SeaIsDeepUseDive, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, EventScript_EndDive
	msgbox Text_MonUsedDive
	dofieldeffect FLDEFF_USE_DIVE
	goto EventScript_EndDive

EventScript_CantDive::
	lockall
EventScript_MayGoUnderwater:
	msgbox Text_MonMayGoUnderwater
EventScript_EndDive:
	releaseall
	end

EventScript_TrySurface::
	lockall
	checkpartymove MOVE_DIVE
	goto_if_eq VAR_RESULT, PARTY_SIZE, EventScript_CantSurface
	bufferpartymonnick STR_VAR_1, VAR_RESULT
	setfieldeffectargument 0, VAR_RESULT
	setfieldeffectargument 1, 1
	msgbox Text_LightFilteringUseDive, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, EventScript_EndSurface
	msgbox Text_MonUsedDive
	dofieldeffect FLDEFF_USE_DIVE
	goto EventScript_EndSurface

EventScript_CantSurface::
	lockall
	msgbox Text_MonMaySurface
	goto EventScript_EndSurface

EventScript_ObstacleCantSurface::
	lockall
	msgbox Text_DiveCantBeUsedHere
EventScript_EndSurface:
	releaseall
	end

Text_MonMayGoUnderwater::
	.string "The sea is deep here. A POKéMON\n"
	.string "may be able to go underwater.$"

Text_SeaIsDeepUseDive::
	.string "The sea is deep here.\n"
	.string "Would you like to use DIVE?$"

Text_MonUsedDive::
	.string "{STR_VAR_1} used DIVE.$"

Text_MonMaySurface::
	.string "Light is filtering down from above.\n"
	.string "A POKéMON may be able to surface.$"

Text_LightFilteringUseDive::
	.string "Light is filtering down from above.\n"
	.string "Would you like to use DIVE?$"

Text_DiveCantBeUsedHere::
	.string "There is an obstacle above.\n"
	.string "DIVE can't be used here.$"

EventScript_FailSweetScent::
	msgbox Text_LooksLikeNothingHere, MSGBOX_SIGN
	end

Text_LooksLikeNothingHere::
	.string "Looks like there's nothing here…$"
