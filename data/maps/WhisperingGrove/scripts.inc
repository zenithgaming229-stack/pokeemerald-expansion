@ Stage 0 preserves older saves. 1-4 home/trail, 5 rescue, 6 battle,
@ 7 debrief, 8 farewell, 9 free travel, 10 new game test menu.
WhisperingGrove_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Grove_Load
	map_script MAP_SCRIPT_ON_FRAME_TABLE, Grove_Frame
	.byte 0

Grove_Frame:
	map_script_2 VAR_GROVE_STAGE, 5, Grove_Start
	map_script_2 VAR_GROVE_STAGE, 6, Grove_Fight
	.2byte 0

Grove_Load:
	call Common_EventScript_SetupRivalGfxId
	setflag FLAG_TEMP_6
	setflag FLAG_TEMP_8
	setflag FLAG_TEMP_B
	setflag FLAG_TEMP_C
	setflag FLAG_TEMP_D
	setflag FLAG_TEMP_F
	setflag FLAG_TEMP_10
	setflag FLAG_TEMP_11
	setflag FLAG_TEMP_12
	setflag FLAG_TEMP_13
	goto_if_ge VAR_GROVE_STAGE, 7, Grove_Populate
	goto_if_eq VAR_GROVE_STAGE, 0, Grove_Populate
	end

Grove_Populate:
	setflag FLAG_TEMP_5
	setflag FLAG_TEMP_7
	setflag FLAG_TEMP_A
	goto_if_unset FLAG_SYS_POKEMON_GET, Grove_LoadDone
	goto_if_eq VAR_GROVE_LIGHT, 1, Grove_Day
	goto_if_eq VAR_GROVE_LIGHT, 2, Grove_Night
	gettime
	goto_if_lt VAR_0x8000, 6, Grove_Night
	goto_if_ge VAR_0x8000, 18, Grove_Night
Grove_Day:
	clearflag FLAG_TEMP_B
	clearflag FLAG_TEMP_C
	clearflag FLAG_TEMP_D
	random 16
	goto_if_eq VAR_RESULT, 0, Grove_Rare
	clearflag FLAG_TEMP_F
	end
Grove_Night:
	clearflag FLAG_TEMP_10
	clearflag FLAG_TEMP_11
	clearflag FLAG_TEMP_12
	random 8
	goto_if_eq VAR_RESULT, 0, Grove_Rare
	end
Grove_Rare:
	clearflag FLAG_TEMP_13
Grove_LoadDone:
	end

Grove_Wake::
	lockall
	playse SE_DING_DONG
	delay 18
	msgbox Grove_WakeText, MSGBOX_DEFAULT
	setvar VAR_GROVE_STAGE, 2
	releaseall
	end

Grove_HomeCheck::
	goto_if_eq VAR_GROVE_STAGE, 2, Grove_SetBreakfast
	goto_if_eq VAR_GROVE_STAGE, 8, Grove_SetBye
	return
Grove_SetBreakfast:
	setvar VAR_TEMP_D, 1
	return
Grove_SetBye:
	setvar VAR_TEMP_D, 3
	return
Grove_NeighborCheck::
	goto_if_ne VAR_GROVE_STAGE, 3, Grove_Return
	setvar VAR_TEMP_D, 2
Grove_Return:
	return
Grove_Breakfast::
	lockall
	setvar VAR_TEMP_D, 0
	msgbox Grove_Food, MSGBOX_DEFAULT
	setvar VAR_GROVE_STAGE, 3
	releaseall
	end
Grove_Clue::
	lockall
	setvar VAR_TEMP_D, 0
	msgbox Grove_Note, MSGBOX_DEFAULT
	setvar VAR_GROVE_STAGE, 4
	releaseall
	end
Grove_NorthGuard::
	goto_if_eq VAR_GROVE_STAGE, 8, Grove_Reminder
	msgbox Grove_Block, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Grove_South
	waitmovement 0
	releaseall
	end
Grove_Reminder:
	msgbox Grove_GoHome, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Grove_South
	waitmovement 0
	releaseall
	end
Grove_GoHome:
	.string "You promised to see Mum before\n"
	.string "leaving for ROUTE 103.$"
Grove_South:
	walk_down
	step_end
Grove_Entrance::
	lockall
	goto_if_eq VAR_GROVE_STAGE, 6, Grove_QuickScene
	goto_if_set FLAG_SYS_POKEMON_GET, Grove_Enter
	goto_if_ge VAR_GROVE_STAGE, 4, Grove_Enter
	msgbox Grove_TrailClosed, MSGBOX_DEFAULT
	releaseall
	end
Grove_Enter:
	msgbox Grove_Entry, MSGBOX_DEFAULT
	closemessage
	warp MAP_WHISPERING_GROVE, 3, 20
	waitstate
	releaseall
	end
Grove_Back::
	lockall
	setvar VAR_GROVE_LIGHT, 0
	setvar VAR_GROVE_SHINY, 0
	warp MAP_LITTLEROOT_TOWN, 36, 10
	waitstate
	releaseall
	end
Grove_TownBoard::
	msgbox Grove_EastSign, MSGBOX_SIGN
	end
Grove_Board::
	msgbox Grove_WestSign, MSGBOX_SIGN
	end
Grove_BridgeSign::
	msgbox Grove_Sign, MSGBOX_SIGN
	end
Grove_Watch::
	lock
	faceplayer
	msgbox Grove_Wild, MSGBOX_DEFAULT
	release
	end
Grove_Seal::
	lockall
	goto_if_unset FLAG_UNUSED_0x02E, Grove_Closed
	msgbox Grove_TunnelText, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Grove_Stay
	closemessage
	playse SE_SLIDING_DOOR
	waitse
	setvar VAR_GROVE_LIGHT, 0
	setvar VAR_GROVE_SHINY, 0
	warp MAP_PETALBROOK_ECHO_CHAMBER, 6, 8
	waitstate
	releaseall
	end
Grove_Closed:
	msgbox Grove_SealText, MSGBOX_DEFAULT
Grove_Stay:
	releaseall
	end
Grove_TunnelText:
	.string "The bell below Petalbrook answers!\n"
	.string "Take the tunnel back to town?$"
Grove_RescueTalk::
	goto_if_eq VAR_GROVE_STAGE, 4, Grove_Rescue
	end
Grove_Rescue::
	lockall
	playmoncry SPECIES_RALTS, CRY_MODE_NORMAL
	msgbox Grove_Cry, MSGBOX_DEFAULT
	closemessage
	setvar VAR_GROVE_STAGE, 5
	warp MAP_WHISPERING_GROVE, 24, 8
	waitstate
	releaseall
	end

Grove_Start::
	lockall
	turnobject LOCALID_PLAYER, DIR_NORTH
	msgbox Grove_FriendText, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_POOCHYENA, CRY_MODE_NORMAL
	clearflag FLAG_TEMP_6
	addobject LOCALID_GROVE_ASSISTANT
	applymovement LOCALID_GROVE_ASSISTANT, Grove_AssistantApproach
	waitmovement LOCALID_GROVE_ASSISTANT
	msgbox Grove_AideText, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	special ChooseStarter
	setflag FLAG_SYS_POKEMON_GET
	setvar VAR_GROVE_STAGE, 6
Grove_Fight::
	lockall
	special HealPlayerParty
	goto_if_eq VAR_GROVE_CHECKPOINT, 3, Grove_Vision
	setwildbattle SPECIES_POOCHYENA, 2
	dowildbattle
	special HealPlayerParty
Grove_Vision:
	setvar VAR_GROVE_CHECKPOINT, 0
	setflag FLAG_TEMP_7
	removeobject LOCALID_GROVE_GUARD
	removeobject LOCALID_GROVE_PACK
	msgbox Grove_Safe, MSGBOX_DEFAULT
	closemessage
	clearflag FLAG_TEMP_8
	addobject LOCALID_GROVE_OMEN
	playmoncry SPECIES_ABSOL, CRY_MODE_NORMAL
	turnobject LOCALID_PLAYER, DIR_NORTH
	delay 30
	playse SE_M_HEAL_BELL
	fadescreen FADE_TO_WHITE
	delay 20
	removeobject LOCALID_GROVE_OMEN
	fadescreen FADE_FROM_WHITE
	msgbox Grove_Memory, MSGBOX_DEFAULT
	msgbox Grove_FriendReturn, MSGBOX_DEFAULT
	closemessage
	setvar VAR_GROVE_STAGE, 7
	setflag FLAG_RESCUED_BIRCH
	setvar VAR_ROUTE101_STATE, 3
	goto OracleExpedition_WarpLab

Grove_Debrief::
	msgbox Grove_LabText, MSGBOX_DEFAULT
	closemessage
	call LittlerootTown_ProfessorBirchsLab_EventScript_ReceivePokedex
	closemessage
	giveitem ITEM_POKE_BALL, 5
	giveitem ITEM_POTION, 2
	msgbox Grove_Journal, MSGBOX_DEFAULT
	setflag FLAG_ADVENTURE_STARTED
	setflag FLAG_HIDE_LITTLEROOT_TOWN_BIRCHS_LAB_RIVAL
	setflag FLAG_RIVAL_LEFT_FOR_ROUTE103
	clearflag FLAG_HIDE_ROUTE_103_RIVAL
	clearflag FLAG_HIDE_ROUTE_101_BOY
	setvar VAR_OLDALE_TOWN_STATE, 1
	setvar VAR_BIRCH_LAB_STATE, 3
	setvar VAR_GROVE_STAGE, 8
	setvar VAR_LITTLEROOT_TOWN_STATE, 0
	releaseall
	end

Grove_Goodbye::
	lockall
	setvar VAR_TEMP_D, 0
	msgbox Grove_Bye, MSGBOX_DEFAULT
	setflag FLAG_SYS_B_DASH
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setvar VAR_LITTLEROOT_TOWN_STATE, 4
	setvar VAR_GROVE_STAGE, 9
	releaseall
	end

@ Only direction-confirmed New Games enter this menu.
Grove_TestMenu::
	lockall
Grove_Options:
	dynmultipush Grove_LabOption, 0
	dynmultipush Grove_TownOption, 1
	dynmultipush Grove_TrailOption, 2
	dynmultipush Grove_StartOption, 3
	dynmultipush Grove_BattleOption, 4
	dynmultipush Grove_VisionOption, 5
	dynmultipush Grove_AfterOption, 6
	dynmultipush Grove_DayOption, 7
	dynmultipush Grove_NightOption, 8
	dynmultipush Grove_ShinyOption, 9
	dynmultipush Grove_HomeOption, 10
	dynmultistack 1, 1, TRUE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, 0, Grove_QuickLab
	goto_if_eq VAR_RESULT, 10, Grove_QuickHome
	setvar VAR_GROVE_STAGE, 4
	goto_if_eq VAR_RESULT, 1, Grove_QuickTown
	goto_if_eq VAR_RESULT, 2, Grove_Enter
	setvar VAR_GROVE_STAGE, 5
	goto_if_eq VAR_RESULT, 3, Grove_QuickScene
	copyvar VAR_GROVE_CHECKPOINT, VAR_RESULT
	givemon SPECIES_ROWLET, 5
	setvar VAR_STARTER_MON, 0
	setflag FLAG_SYS_POKEMON_GET
	setvar VAR_GROVE_STAGE, 6
	goto_if_eq VAR_GROVE_CHECKPOINT, 4, Grove_QuickScene
	goto_if_eq VAR_GROVE_CHECKPOINT, 5, Grove_QuickVision
	setflag FLAG_RESCUED_BIRCH
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	setflag FLAG_RECEIVED_POKEDEX_FROM_BIRCH
	setflag FLAG_ADVENTURE_STARTED
	setflag FLAG_RIVAL_LEFT_FOR_ROUTE103
	clearflag FLAG_HIDE_ROUTE_103_RIVAL
	clearflag FLAG_HIDE_ROUTE_101_BOY
	setvar VAR_CABLE_CLUB_TUTORIAL_STATE, 1
	setvar VAR_OLDALE_TOWN_STATE, 1
	setvar VAR_ROUTE101_STATE, 3
	setvar VAR_BIRCH_LAB_STATE, 3
	setvar VAR_LITTLEROOT_TOWN_STATE, 4
	setvar VAR_GROVE_STAGE, 9
	setflag FLAG_SYS_B_DASH
	setflag FLAG_RECEIVED_RUNNING_SHOES
	giveitem ITEM_POKE_BALL, 5
	giveitem ITEM_POTION, 2
	goto_if_eq VAR_GROVE_CHECKPOINT, 6, Grove_QuickTown
	setvar VAR_GROVE_LIGHT, 1
	goto_if_eq VAR_GROVE_CHECKPOINT, 8, Grove_QuickNight
	goto_if_eq VAR_GROVE_CHECKPOINT, 9, Grove_QuickShiny
	goto Grove_Enter
Grove_QuickVision:
	setvar VAR_GROVE_CHECKPOINT, 3
Grove_QuickScene:
	warp MAP_WHISPERING_GROVE, 24, 8
	waitstate
	releaseall
	end
Grove_QuickNight:
	setvar VAR_GROVE_LIGHT, 2
	goto Grove_Enter
Grove_QuickShiny:
	setvar VAR_GROVE_SHINY, 1
	goto Grove_Enter
Grove_QuickLab:
	setvar VAR_GROVE_STAGE, 0
	goto OracleExpedition_WarpLab
Grove_QuickTown:
	setvar VAR_GROVE_CHECKPOINT, 0
	releaseall
	end
Grove_QuickHome:
	setvar VAR_GROVE_STAGE, 1
	checkplayergender
	goto_if_eq VAR_RESULT, FEMALE, Grove_QuickHikari
	warp MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F, 3, 6
	waitstate
	releaseall
	end
Grove_QuickHikari:
	warp MAP_LITTLEROOT_TOWN_MAYS_HOUSE_2F, 5, 6
	waitstate
	releaseall
	end

Grove_WakeText:
	.string "MUM: {PLAYER}! That's the second bell!\n"
	.string "Breakfast is getting cold.$"
Grove_Food:
	.string "MUM: Take a rice ball for the walk.\p"
	.string "I thought {RIVAL} would be here\n"
	.string "by now. Try the house next door.$"
Grove_Note:
	.string "I found this note on the step.\p"
	.string "“Something's crying in the grove.\n"
	.string "I'm following it past the bridge.”\p"
	.string "I sent for SAKURA's assistant.\n"
	.string "Show them the trail east of town!$"
Grove_Block:
	.string "The northern trail is closed.\p"
	.string "Check the houses by the square.\n"
	.string "The forest path is east of town.$"
Grove_EastSign:
	.string "WHISPERING GROVE {RIGHT_ARROW}\n"
	.string "Follow the stone path east.$"
Grove_WestSign:
	.string "{LEFT_ARROW} PETALBROOK\n"
	.string "Follow the stone path west.\p"
	.string "To reach the shrine, cross the\n"
	.string "bridge and head north.$"
Grove_TrailClosed:
	.string "The grove trail is closed.\n"
	.string "Check the houses by the square.$"
Grove_Entry:
	.string "WHISPERING GROVE\n"
	.string "Survey trail beyond this point.\p"
	.string "Stay on the path. Cross the stream\n"
	.string "and take the stone path north.$"
Grove_Sign:
	.string "East bank: old shrine.\n"
	.string "West bank: PETALBROOK.$"
Grove_Wild:
	.string "It tilts its head and listens.\n"
	.string "There's a cry beyond the water.$"
Grove_SealText:
	.string "A stairway drops into the dark.\n"
	.string "Try the bell beneath Petalbrook.$"
Grove_Cry:
	.string "{RIVAL}: Over here! Keep your\n"
	.string "voice down. You'll scare it!$"
Grove_FriendText:
	.string "{RIVAL}: This RALTS hurt its foot.\n"
	.string "I can't get it past the pack.\p"
	.string "Wait… There's another one!$"
Grove_AideText:
	.string "AIDE: I'll keep the others back.\n"
	.string "{PLAYER}, take one of these three!\p"
	.string "Let your partner lead. We only need\n"
	.string "enough room to get RALTS out.$"
Grove_Safe:
	.string "{RIVAL}: They're leaving! I can\n"
	.string "get the bandage on now.\p"
	.string "Did you hear that bell? There's\n"
	.string "no one inside that shrine.$"
Grove_Memory:
	.string "For a moment the steps are whole.\n"
	.string "A hand presses against the stone.\p"
	.string "“The river remembers the way.”\p"
	.string "A flower glows on the door.\n"
	.string "Then the light goes out.$"
Grove_FriendReturn:
	.string "{RIVAL}: You went quiet. Are you OK?\p"
	.string "I'll carry RALTS. Let's get back\n"
	.string "to Professor SAKURA.$"
Grove_LabText:
	.string "SAKURA: RALTS will be fine.\n"
	.string "Now, draw that flower for me.\p"
	.string "It's here too, on the last page\n"
	.string "of this field journal.\p"
	.string "Take this to record what you find.$"
Grove_Journal:
	.string "SAKURA: The journal mentions a\n"
	.string "second mark along ROUTE 103.\p"
	.string "{RIVAL} will meet you there.\n"
	.string "Go home before you set out.$"
Grove_Bye:
	.string "MUM: I used to cross that bridge\n"
	.string "on my way to school.\p"
	.string "Never once heard a bell, though.\n"
	.string "Here, try these RUNNING SHOES.\p"
	.string "Head north through the village.\n"
	.string "Come home and tell me everything!$"
Grove_LabOption:
	.string "Original lab test$"
Grove_TownOption:
	.string "Petalbrook$"
Grove_TrailOption:
	.string "Forest entrance$"
Grove_StartOption:
	.string "Starter rescue$"
Grove_BattleOption:
	.string "First battle$"
Grove_VisionOption:
	.string "Shrine vision$"
Grove_AfterOption:
	.string "After lab$"
Grove_DayOption:
	.string "Day encounters$"
Grove_NightOption:
	.string "Night encounters$"
Grove_ShinyOption:
	.string "Shiny test$"
Grove_HomeOption:
	.string "Full opening$"

Grove_Followup::
	msgbox Grove_FollowupText, MSGBOX_DEFAULT
	setvar VAR_BIRCH_LAB_STATE, 5
	setvar VAR_LITTLEROOT_RIVAL_STATE, 4
	releaseall
	end
Grove_FollowupText:
	.string "SAKURA: Your first field report!\p"
	.string "Keep that sketch of the flower.\n"
	.string "It may turn up again.$"

Grove_AssistantApproach:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	walk_up
	walk_up
	face_right
	step_end
