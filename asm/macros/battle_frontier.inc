	@ The rules shared by the facilities of the Battle Frontier, in src/frontier_util.c.
	@ They work on the facility in VAR_FRONTIER_FACILITY and the mode in VAR_FRONTIER_BATTLE_MODE.

	@ Sets VAR_TEMP_CHALLENGE_STATUS to the state of the current challenge, for the lobby's scripts
	.macro frontier_getstatus
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_GET_STATUS
	special CallFrontierUtilFunc
	.endm

	@ Returns the given FRONTIER_DATA_* in VAR_RESULT
	.macro frontier_get data:req
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_GET_DATA
	setvar VAR_0x8005, \data
	special CallFrontierUtilFunc
	.endm

	@ Sets the given FRONTIER_DATA_*. Some take no value
	.macro frontier_set data:req, val=0
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SET_DATA
	setvar VAR_0x8005, \data
	setvar VAR_0x8006, \val
	special CallFrontierUtilFunc
	.endm

	@ Leaves only the Pokémon entered in the player's party
	.macro frontier_setpartyorder
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SET_PARTY_ORDER
	special CallFrontierUtilFunc
	.endm

	@ Goes back to the title screen
	.macro frontier_reset
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SOFT_RESET
	special CallFrontierUtilFunc
	.endm

	@ Starts a new challenge, which goes on with the win streak if there's one
	.macro frontier_startchallenge
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_START_CHALLENGE
	special CallFrontierUtilFunc
	.endm

	@ Saves the game with the given FRONTIER_STATUS_*, to continue from the lobby
	.macro frontier_save status:req
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SAVE
	setvar VAR_0x8005, \status
	special CallFrontierUtilFunc
	.endm

	@ Shows the win streaks of a battle mode. CloseFrontierResultsWindow removes them
	.macro frontier_results facility:req, mode:req
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_RESULTS_WINDOW
	setvar VAR_0x8005, \facility
	setvar VAR_0x8006, \mode
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT whether the Frontier Brain is next (FRONTIER_BRAIN_*)
	.macro frontier_getbrainstatus
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_GET_BRAIN_STATUS
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT whether the last opponent was the Frontier Brain
	.macro frontier_isbrain
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_IS_BRAIN
	special CallFrontierUtilFunc
	.endm

	@ Gives the Battle Points for the challenge just won, and buffers them to STR_VAR_1
	.macro frontier_givepoints
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_GIVE_BATTLE_POINTS
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT how many symbols of this facility the player has
	.macro frontier_getsymbols
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_GET_SYMBOLS
	special CallFrontierUtilFunc
	.endm

	@ Gives the next symbol of this facility
	.macro frontier_givesymbol
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_GIVE_SYMBOL
	special CallFrontierUtilFunc
	.endm

	@ Returns TRUE in VAR_RESULT if the party doesn't have enough Pokémon that can enter
	.macro frontier_checkineligible
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_CHECK_INELIGIBLE
	special CallFrontierUtilFunc
	.endm

	@ Buffers to gStringVar4 which of the Pokémon the player has caught can't enter
	.macro frontier_bufferbanned
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_BUFFER_BANNED
	special CallFrontierUtilFunc
	.endm

	@ Adds a win to the streak. Returns in VAR_RESULT the battles won in this challenge
	.macro frontier_battlewon
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_BATTLE_WON
	special CallFrontierUtilFunc
	.endm

	@ Gives back the held items used or lost in the battle
	.macro frontier_restorehelditems
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_RESTORE_HELD_ITEMS
	special CallFrontierUtilFunc
	.endm

	@ Undoes the moves learned with Sketch
	.macro frontier_resetsketch
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_RESET_SKETCH_MOVES
	special CallFrontierUtilFunc
	.endm

	@ Makes the Frontier Brain the opponent, and OBJ_EVENT_GFX_VAR_0 their sprite
	.macro frontier_setbrainobj
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SET_BRAIN_OBJECT
	special CallFrontierUtilFunc
	.endm

	@ Chooses the next opponent, and makes OBJ_EVENT_GFX_VAR_0 their sprite. In Multi
	@ Battles there are two, and OBJ_EVENT_GFX_VAR_1 is the sprite of the second one
	.macro frontier_setopponent
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SET_OPPONENT
	special CallFrontierUtilFunc
	.endm

	@ Buffers what the opponent says before the battle to gStringVar4. The second one of a
	@ Multi Battle is 1
	.macro frontier_getopponentintro opponent=0
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_OPPONENT_INTRO
	setvar VAR_0x8005, \opponent
	special CallFrontierUtilFunc
	.endm

	@ Returns TRUE in VAR_RESULT if any of the Pokémon entered got a ribbon
	.macro frontier_giveribbons
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_GIVE_RIBBONS
	special CallFrontierUtilFunc
	.endm

	@ Fills the Battle Salon with trainers, unless the partner has been chosen already, and makes
	@ OBJ_EVENT_GFX_VAR_0 to 5 their sprites. FLAG_TEMP_12 to 17 hide the ones who left
	.macro frontier_loadpartners
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_LOAD_PARTNERS
	special CallFrontierUtilFunc
	.endm

	@ Shows what the last talked trainer of the Battle Salon says (PARTNER_MSG_*).
	@ PARTNER_MSG_ACCEPT makes them the partner
	.macro frontier_partnermsg msg:req
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PARTNER_MSG
	setvar VAR_0x8005, \msg
	special CallFrontierUtilFunc
	.endm

	@ Buffers the name of the opponent, also a Frontier Brain's, to STR_VAR_1
	.macro frontier_getopponentname
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_OPPONENT_NAME
	special CallFrontierUtilFunc
	.endm

	@ Makes OBJ_EVENT_GFX_VAR_E the partner's sprite and OBJ_EVENT_GFX_VAR_F the player's
	.macro frontier_setpartnerobj
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SET_PARTNER_OBJECT
	special CallFrontierUtilFunc
	.endm

	@ Makes OBJ_EVENT_GFX_VAR_F the player's sprite
	.macro frontier_setplayerobj
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SET_PLAYER_OBJECT
	special CallFrontierUtilFunc
	.endm

	@ The Battle Factory's own, in src/battle_factory.c

	@ Chooses the six Pokémon that the player can rent
	.macro factory_generaterentals
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_GENERATE_RENTALS
	special CallFrontierUtilFunc
	.endm

	@ Opens the screen to rent three. They become the player's party. Needs a waitstate
	.macro factory_rentmons
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_RENT_MONS
	special CallFrontierUtilFunc
	.endm

	@ Opens the screen to swap one for one of the last opponent's. Needs a waitstate. Returns TRUE
	@ in VAR_RESULT if there was a swap
	.macro factory_swapmons
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SWAP_MONS
	special CallFrontierUtilFunc
	.endm

	@ After a win, offers the opponent's Pokémon for the swap and restores the player's held items
	.macro factory_prepareswap
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PREPARE_SWAP
	special CallFrontierUtilFunc
	.endm

	@ After a rest, gives the player the rented Pokémon again
	.macro factory_resume
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_RESUME_FACTORY
	special CallFrontierUtilFunc
	.endm

	@ Buffers to gStringVar4 which type the next opponent prefers, after frontier_setopponent
	.macro factory_typehint
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_TYPE_HINT
	special CallFrontierUtilFunc
	.endm

	@ Buffers to gStringVar4 how the next opponent battles, after frontier_setopponent
	.macro factory_stylehint
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_STYLE_HINT
	special CallFrontierUtilFunc
	.endm

	@ The Battle Dome's own, in src/battle_dome.c. The ones that open a screen need a waitstate

	@ Makes up the last tournament's results, if there wasn't any yet
	.macro dome_initresults
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_INIT_DOME_RESULTS
	special CallFrontierUtilFunc
	.endm

	@ Starts a tournament with the three Pokémon in the player's party
	.macro dome_inittournament
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_INIT_DOME
	special CallFrontierUtilFunc
	.endm

	@ Opens the party menu for two of the three Pokémon. They're left alone in the party. Returns
	@ FALSE in VAR_RESULT if the player cancels
	.macro dome_choosemons
	special ChoosePartyForBattleDome
	.endm

	@ Remembers the two Pokémon that are going to battle
	.macro dome_savechosenmons
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SELECT_DOME_MONS
	special CallFrontierUtilFunc
	.endm

	@ Records how the player's match ended (DOME_PLAYER_*), and decides the round's other matches,
	@ or the rest of the tournament if the player is out
	.macro dome_resolveround result:req
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_RESOLVE_DOME
	setvar VAR_0x8005, \result
	special CallFrontierUtilFunc
	.endm

	@ Ends the tournament that was interrupted by turning the game off
	.macro dome_disqualify
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DISQUALIFY_DOME
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT how well the player is known (DOME_REPUTATION_*)
	.macro dome_getreputation
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DOME_REPUTATION
	special CallFrontierUtilFunc
	.endm

	@ Returns TRUE in VAR_RESULT if the player had a better seed than the opponent
	.macro dome_compareseeds
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DOME_SEEDS
	special CallFrontierUtilFunc
	.endm

	@ Buffers the name of the current round to STR_VAR_2
	.macro dome_getroundname
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DOME_ROUND_NAME
	special CallFrontierUtilFunc
	.endm

	@ Buffers the name of the last tournament's winner to STR_VAR_1
	.macro dome_getchampionname
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DOME_CHAMPION_NAME
	special CallFrontierUtilFunc
	.endm

	@ Opens the card of the next opponent
	.macro dome_showopponentinfo
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DOME_OPPONENT_INFO
	special CallFrontierUtilFunc
	.endm

	@ Opens the tournament tree, where every trainer's and match's card can be seen
	.macro dome_showtree
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DOME_TREE
	special CallFrontierUtilFunc
	.endm

	@ The same for the last tournament, which is over
	.macro dome_showprevioustree
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DOME_PREVIOUS_TREE
	special CallFrontierUtilFunc
	.endm

	@ Shows in the tree who won in the round that just ended
	.macro dome_showroundresults
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_DOME_ROUND_RESULTS
	special CallFrontierUtilFunc
	.endm

	@ The Battle Pike's own, in src/battle_pike.c

	@ Goes to the first room, and remembers the held items of the Pokémon entered. With the whole
	@ party, after frontier_startchallenge
	.macro pike_startchallenge
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_START
	special CallFrontierUtilFunc
	.endm

	@ Decides what is behind one of the three doors. Returns TRUE in VAR_RESULT if the Pike Queen
	@ is behind all of them
	.macro pike_sethint
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_SET_HINT
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT what can be said of it (PIKE_HINT_*)
	.macro pike_gethint
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_GET_HINT
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT which door that is (PIKE_DOOR_*)
	.macro pike_gethinteddoor
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_HINTED_DOOR
	special CallFrontierUtilFunc
	.endm

	@ Decides the room behind the door in VAR_0x8007, and gives the status conditions if they come
	@ from it. Returns the room in VAR_RESULT (PIKE_ROOM_*)
	.macro pike_enterroom
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_ENTER_ROOM
	special CallFrontierUtilFunc
	.endm

	@ Returns the current room in VAR_RESULT (PIKE_ROOM_*)
	.macro pike_getroomtype
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_ROOM_TYPE
	special CallFrontierUtilFunc
	.endm

	@ Chooses who is in the room, also the opponents, and makes OBJ_EVENT_GFX_VAR_0 and 1 their sprites
	.macro pike_setroomobjects
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_SET_OBJECTS
	special CallFrontierUtilFunc
	.endm

	@ Checks if the Pokémon need healing, for the next room
	.macro pike_leaveroom
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_LEAVE_ROOM
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT the status condition that the Pokémon got (PIKE_STATUS_*)
	.macro pike_getstatus
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_STATUS
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT who gave it to them (PIKE_STATUSMON_*)
	.macro pike_getstatusmon
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_STATUS_MON
	special CallFrontierUtilFunc
	.endm

	@ Flashes the screen for its attack. Needs a waitstate
	.macro pike_flashscreen
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_FLASH
	special CallFrontierUtilFunc
	.endm

	@ Heals one or two Pokémon. Returns how many in VAR_RESULT
	.macro pike_healmons
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_HEAL
	special CallFrontierUtilFunc
	.endm

	@ Heals none, one or two before the Pike Queen, by the door in VAR_0x8007. Returns how many in
	@ VAR_RESULT
	.macro pike_prequeenheal
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_QUEEN_HEAL
	special CallFrontierUtilFunc
	.endm

	@ Buffers what the person in PIKE_ROOM_NPC says to gStringVar4
	.macro pike_getnpcspeech
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_NPC_SPEECH
	special CallFrontierUtilFunc
	.endm

	@ Gives back to the whole party the held items from before the challenge
	.macro pike_restorehelditems
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_RESTORE_ITEMS
	special CallFrontierUtilFunc
	.endm

	@ Returns TRUE in VAR_RESULT in the rooms of a challenge
	.macro pike_isinside
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PIKE_IS_INSIDE
	special CallFrontierUtilFunc
	.endm

	@ Sets where the game continues after saving in the Battle Pike or the Battle Pyramid
	@ (FRONTIER_SAVE_SPOT_*)
	.macro frontier_setsavespot spot:req
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_SAVE_SPOT
	setvar VAR_0x8005, \spot
	special CallFrontierUtilFunc
	.endm

	@ The Battle Pyramid's own, in src/battle_pyramid.c

	@ Decides the first floor, and what the BATTLE BAG has if this is a new streak. After
	@ frontier_startchallenge
	.macro pyramid_startchallenge
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_START
	special CallFrontierUtilFunc
	.endm

	@ Decides the next floor, before going there
	.macro pyramid_startfloor
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_FLOOR
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_0x8000 what the item in VAR_LAST_TALKED is
	.macro pyramid_getitem
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_GET_ITEM
	special CallFrontierUtilFunc
	.endm

	@ Makes sure that the item in VAR_LAST_TALKED is not there anymore when the floor is loaded again
	.macro pyramid_removeitem
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_REMOVE_ITEM
	special CallFrontierUtilFunc
	.endm

	@ Makes the Trainer in VAR_LAST_TALKED the opponent, and plays their music. Returns TRUE in
	@ VAR_RESULT if they were already battled
	.macro pyramid_setopponent
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_OPPONENT
	special CallFrontierUtilFunc
	.endm

	@ Remembers that the opponent was battled, and lets them walk around
	.macro pyramid_settrainerbattled
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_BATTLED
	special CallFrontierUtilFunc
	.endm

	@ Buffers to gStringVar4 what the opponent says of the floor
	.macro pyramid_gethint
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_HINT
	special CallFrontierUtilFunc
	.endm

	@ Lets the player see a bit farther. Needs a waitstate
	.macro pyramid_growlight
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_LIGHT
	special CallFrontierUtilFunc
	.endm

	@ Returns TRUE in VAR_RESULT on the floors and at the top
	.macro pyramid_isinside
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_IS_INSIDE
	special CallFrontierUtilFunc
	.endm

	@ Returns in VAR_RESULT which kind of wild Pokémon are in the Pyramid, from 0 to 19
	.macro pyramid_getround
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_ROUND
	special CallFrontierUtilFunc
	.endm

	@ Returns TRUE in VAR_RESULT if any of the Pokémon entered holds an item
	.macro pyramid_hashelditems
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_HAS_ITEMS
	special CallFrontierUtilFunc
	.endm

	@ Takes the held items from the Pokémon that were entered, with the whole party loaded
	.macro pyramid_clearhelditems
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_PYRAMID_CLEAR_ITEMS
	special CallFrontierUtilFunc
	.endm

	@ Gives the player the BATTLE BAG if TRUE, or their own one if FALSE. The other one is kept as it is
	.macro battlebag_exchange inPyramid:req
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_BATTLE_BAG_EXCHANGE
	setvar VAR_0x8005, \inPyramid
	special CallFrontierUtilFunc
	.endm

	@ Puts the held items of the Pokémon entered in the BATTLE BAG. Returns FALSE in VAR_RESULT if there's
	@ no room for one
	.macro battlebag_storehelditems
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_BATTLE_BAG_STORE
	special CallFrontierUtilFunc
	.endm

	@ Opens the BATTLE BAG. Needs a waitstate
	.macro battlebag_open
	setvar VAR_0x8004, FRONTIER_UTIL_FUNC_BATTLE_BAG_OPEN
	special CallFrontierUtilFunc
	.endm
