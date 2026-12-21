Petalbrook_EchoChamber_MapScripts::
	.byte 0

LittlerootTown_EventScript_OracleBell::
	lockall
	playse SE_M_HEAL_BELL
	waitse
	goto_if_unset FLAG_SYS_POKEMON_GET, Echo_Quiet
	msgbox Echo_Ask, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Echo_Cancel
	closemessage
	playse SE_SLIDING_DOOR
	waitse
	warp MAP_PETALBROOK_ECHO_CHAMBER, 6, 8
	waitstate
	releaseall
	end

Echo_Quiet:
	msgbox Echo_QuietText, MSGBOX_DEFAULT
Echo_Cancel:
	releaseall
	end

Echo_Return::
	lockall
	warp MAP_LITTLEROOT_TOWN, 32, 8
	waitstate
	releaseall
	end

Echo_West::
	msgbox Echo_WestText, MSGBOX_SIGN
	end
Echo_East::
	msgbox Echo_EastText, MSGBOX_SIGN
	end
Echo_Bell::
	lockall
	playse SE_M_HEAL_BELL
	waitse
	goto_if_set FLAG_UNUSED_0x02E, Echo_Again
	delay 24
	playse SE_M_HEAL_BELL
	waitse
	msgbox Echo_Answer, MSGBOX_DEFAULT
	setflag FLAG_UNUSED_0x02E
	releaseall
	end
Echo_Again:
	msgbox Echo_AgainText, MSGBOX_DEFAULT
	releaseall
	end

Echo_Ask:
	.string "A second bell answers below.\p"
	.string "Steps open beneath the shrine.\n"
	.string "Follow the sound?$"
Echo_QuietText:
	.string "A tiny paw print marks the bell.\n"
	.string "Come back with a partner.$"
Echo_WestText:
	.string "A boat is carved in the stone.\p"
	.string "Two children sit in the bow.\n"
	.string "Only one casts a shadow.$"
Echo_EastText:
	.string "Someone kept a flood record.\p"
	.string "The night the river ran uphill,\n"
	.string "we heard our own voices below.$"
Echo_Answer:
	.string "The bell has no clapper.\n"
	.string "What made that second sound?\p"
	.string "A voice rises from the water.\p"
	.string "{PLAYER}... You came back.$"
Echo_AgainText:
	.string "Your reflection is still ringing\n"
	.string "the bell. Your hands are still.$"
