Route101_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, Route101_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, Route101_OnFrame
	.byte 0

Route101_OnTransition:
	call ProfBirch_EventScript_UpdateLocation
	end

Route101_OnFrame:
	@ Recover saves made before picking a partner on the old route.
	map_script_2 VAR_ROUTE101_STATE, 0, OracleLab_Resume
	map_script_2 VAR_ROUTE101_STATE, 1, OracleLab_Resume
	map_script_2 VAR_ROUTE101_STATE, 2, OracleLab_Resume
	map_script_2 VAR_ROUTE101_STATE, 4, OracleLab_Resume
	map_script_2 VAR_ROUTE101_STATE, 5, OracleLab_Resume
	.2byte 0

OracleLab_Resume:
	goto_if_unset FLAG_SYS_POKEMON_GET, OracleLab_Invite
	setvar VAR_ROUTE101_STATE, 3
	clearflag FLAG_HIDE_MAP_NAME_POPUP
	end

Route101_EventScript_Youngster::
	msgbox Route101_Text_TakeTiredPokemonToPokeCenter, MSGBOX_NPC
	end

Route101_EventScript_Boy::
	msgbox Route101_Text_WildPokemonInTallGrass, MSGBOX_NPC
	end

Route101_EventScript_RouteSign::
	msgbox Route101_Text_RouteSign, MSGBOX_SIGN
	end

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

