EventScript_RemoveStaticMon::
    fadescreen FADE_TO_BLACK
    removeobject VAR_LAST_TALKED
    fadescreen FADE_FROM_BLACK
    release
    end

EventScript_MonFlewAway::
    fadescreen FADE_TO_BLACK
    removeobject VAR_LAST_TALKED
    fadescreen FADE_FROM_BLACK
    bufferspeciesname STR_VAR_1, VAR_0x8004
    msgbox Text_MonFlewAway
    release
    end

EventScript_AwakenSnorlax::
    message Text_PlayedPokeFlute
    waitmessage
    playfanfare MUS_POKE_FLUTE
    waitfanfare
    msgbox Text_SnorlaxWokeUp
    return

@ Used by Prof. Oak's time machine. Each map's OnTransition script shows its
@ legendary again as long as its FLAG_FOUGHT_* flag is unset.
EventScript_ResetAllLegendaryEncounters::
    call EventScript_ResetLegendaries
    clearflag FLAG_FOUGHT_ARTICUNO
    clearflag FLAG_FOUGHT_ZAPDOS
    clearflag FLAG_FOUGHT_MOLTRES
    clearflag FLAG_FOUGHT_MEWTWO
    clearflag FLAG_FOUGHT_MEW
    clearflag FLAG_FOUGHT_RAIKOU
    clearflag FLAG_FOUGHT_ENTEI
    clearflag FLAG_FOUGHT_SUICUNE
    clearflag FLAG_FOUGHT_LUGIA
    clearflag FLAG_FOUGHT_HO_OH
    clearflag FLAG_FOUGHT_CELEBI
    clearflag FLAG_FOUGHT_REGIROCK
    clearflag FLAG_FOUGHT_REGICE
    clearflag FLAG_FOUGHT_REGISTEEL
    clearflag FLAG_FOUGHT_LATIAS
    clearflag FLAG_FOUGHT_LATIOS
    clearflag FLAG_FOUGHT_KYOGRE
    clearflag FLAG_FOUGHT_GROUDON
    clearflag FLAG_FOUGHT_RAYQUAZA
    clearflag FLAG_FOUGHT_JIRACHI
    clearflag FLAG_FOUGHT_DEOXYS
    return
