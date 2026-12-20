Route101_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route101_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, Route101_OnFrame
	.byte 0

Route101_OnTransition:
	setflag FLAG_HIDE_ROUTE_101_ZIGZAGOON
	call ProfBirch_EventScript_UpdateLocation
	end

Route101_OnFrame:
	map_script_2 VAR_ROUTE101_STATE, 0, Route101_EventScript_HideMapNamePopup
	.2byte 0

Route101_EventScript_HideMapNamePopup::
	setflag FLAG_HIDE_MAP_NAME_POPUP
	setvar VAR_ROUTE101_STATE, 1
	end

Route101_EventScript_FieldTrial::
	setflag FLAG_HIDE_MAP_NAME_POPUP
	lockall
	applymovement LOCALID_PLAYER, Route101_Movement_EnterScene
	waitmovement 0
	playse SE_M_HEAL_BELL
	dofieldeffectsparkle 9, 14, 0
	delay 12
	dofieldeffectsparkle 8, 14, 0
	delay 12
	dofieldeffectsparkle 7, 14, 0
	delay 16
	applymovement LOCALID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	goto_if_eq VAR_ROUTE101_STATE, 4, Route101_SakuraWave
	goto_if_eq VAR_ROUTE101_STATE, 5, Route101_SakuraArrow
	msgbox Route101_Text_ThreeLights, MSGBOX_DEFAULT
	goto Route101_ShowBag

Route101_SakuraWave:
	msgbox Route101_Text_Wave, MSGBOX_DEFAULT
	goto Route101_ShowBag

Route101_SakuraArrow:
	msgbox Route101_Text_Arrow, MSGBOX_DEFAULT

Route101_ShowBag:
	closemessage
	playse SE_SHINY
	dofieldeffectsparkle 7, 14, 0
	delay 18
	setvar VAR_ROUTE101_STATE, 2
	msgbox Route101_Text_FieldTrial, MSGBOX_DEFAULT
	goto Route101_AskPartner

Route101_EventScript_Sakura::
	lockall
	applymovement LOCALID_ROUTE101_BIRCH, Common_Movement_FacePlayer
	waitmovement 0
Route101_AskPartner:
	goto_if_set FLAG_SYS_POKEMON_GET, Route101_EndOffer
	msgbox Route101_Text_Ready, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, Route101_ChoosePartner
	msgbox Route101_Text_Wait, MSGBOX_DEFAULT
Route101_EndOffer:
	closemessage
	releaseall
	end

Route101_EventScript_PreventExitSouth::
	lockall
	msgbox Route101_Text_DontLeaveMe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Route101_Movement_PreventExitSouth
	waitmovement 0
	releaseall
	end

Route101_EventScript_PreventExitWest::
	lockall
	msgbox Route101_Text_DontLeaveMe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Route101_Movement_PreventExitWest
	waitmovement 0
	releaseall
	end

Route101_EventScript_PreventExitNorth::
	lockall
	msgbox Route101_Text_DontLeaveMe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Route101_Movement_PreventExitNorth
	waitmovement 0
	releaseall
	end

Route101_Movement_PreventExitSouth:
	walk_up
	step_end

Route101_Movement_PreventExitWest:
	walk_right
	step_end

Route101_Movement_PreventExitNorth:
	walk_down
	step_end

Route101_Movement_EnterScene:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_in_place_faster_left
	step_end

Route101_EventScript_Youngster::
	msgbox Route101_Text_TakeTiredPokemonToPokeCenter, MSGBOX_NPC
	end

Route101_EventScript_Boy::
	msgbox Route101_Text_WildPokemonInTallGrass, MSGBOX_NPC
	end

Route101_EventScript_RouteSign::
	msgbox Route101_Text_RouteSign, MSGBOX_SIGN
	end

Route101_EventScript_BirchsBag::
	lockall
	goto_if_set FLAG_SYS_POKEMON_GET, Route101_EndOffer
Route101_ChoosePartner:
	closemessage
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_RESCUED_BIRCH
	fadescreen FADE_TO_BLACK
	special ChooseStarter
	special HealPlayerParty
	msgbox Route101_Text_AfterTrial, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_HIDE_ROUTE_101_BIRCH_ZIGZAGOON_BATTLE
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_BIRCHS_LAB_BIRCH
	setflag FLAG_HIDE_ROUTE_101_BIRCH_STARTERS_BAG
	setvar VAR_BIRCH_LAB_STATE, 2
	setvar VAR_ROUTE101_STATE, 3
	clearflag FLAG_HIDE_MAP_NAME_POPUP
	checkplayergender
	call_if_eq VAR_RESULT, MALE, Route101_EventScript_HideMayInBedroom
	call_if_eq VAR_RESULT, FEMALE, Route101_EventScript_HideBrendanInBedroom
	warp MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB, 6, 5
	waitstate
	releaseall
	end

Route101_EventScript_HideMayInBedroom::
	setflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_BEDROOM
	return

Route101_EventScript_HideBrendanInBedroom::
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_BEDROOM
	return

Route101_Text_Wave:
	.string "PROF. SAKURA: You waved back!\p"
	.string "I saw you in my camera lens.\n"
	.string "I took that photo years ago.\p"
	.string "Look! The lights followed you!$"

Route101_Text_Arrow:
	.string "PROF. SAKURA: You saw the arrow?\p"
	.string "I drew it on my camera lens\n"
	.string "years ago, on a foggy morning.\p"
	.string "It pointed right here. Look!$"

Route101_Text_ThreeLights:
	.string "PROF. SAKURA: {PLAYER}?\n"
	.string "I know that face…\p"
	.string "Wait. Did you bring those lights?\n"
	.string "Look at my bag!$"

Route101_Text_FieldTrial:
	.string "Three POKé BALLS, all shaking\n"
	.string "at once. That's a first!\p"
	.string "Pick a partner from my bag.\n"
	.string "Let's try a practice battle\l"
	.string "with a wild ZIGZAGOON.$"

Route101_Text_Ready:
	.string "PROF. SAKURA: Ready to choose\n"
	.string "your first partner?$"

Route101_Text_Wait:
	.string "Take your time. Talk to me or\n"
	.string "open my bag when you're ready.$"

Route101_Text_DontLeaveMe:
	.string "PROF. SAKURA: Over here!\n"
	.string "Choose a partner first.$"

Route101_Text_AfterTrial:
	.string "PROF. SAKURA: Your photo…\n"
	.string "There's a new shape in the window!\p"
	.string "Come to my lab. I still have\n"
	.string "the original negative.$"

Route101_Text_TakeTiredPokemonToPokeCenter:
	.string "If POKéMON get tired, take them to\n"
	.string "a POKéMON CENTER.\p"
	.string "MEADOWREST TOWN is close by.\n"
	.string "It has a POKéMON CENTER.$"

Route101_Text_WildPokemonInTallGrass:
	.string "Wild POKéMON will jump out at you in\n"
	.string "tall grass.\p"
	.string "If you want to catch POKéMON, you have\n"
	.string "to go into the tall grass and search.$"

Route101_Text_RouteSign:
	.string "ROUTE 101\n"
	.string "{UP_ARROW} MEADOWREST TOWN$"

