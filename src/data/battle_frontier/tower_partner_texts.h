// What the trainers of the Battle Salon say, by class. The texts are in
// data/maps/BattleFrontier_BattleTowerMultiPartnerRoom/text.inc

#define PARTNER_TEXTS(X) \
    X(FACILITY_CLASS_RS_LASS,                Lass) \
    X(FACILITY_CLASS_RS_YOUNGSTER,           Youngster) \
    X(FACILITY_CLASS_RS_HIKER,               Hiker) \
    X(FACILITY_CLASS_RS_BEAUTY,              Beauty) \
    X(FACILITY_CLASS_RS_FISHERMAN,           Fisherman) \
    X(FACILITY_CLASS_RS_LADY,                Lady) \
    X(FACILITY_CLASS_CYCLING_TRIATHLETE_F,   CyclingTriathleteF) \
    X(FACILITY_CLASS_RS_BUG_CATCHER,         BugCatcher) \
    X(FACILITY_CLASS_SCHOOL_KID_M,           SchoolKidM) \
    X(FACILITY_CLASS_RICH_BOY,               RichBoy) \
    X(FACILITY_CLASS_RS_BLACK_BELT,          BlackBelt) \
    X(FACILITY_CLASS_RS_TUBER_F,             TuberF) \
    X(FACILITY_CLASS_HEX_MANIAC,             HexManiac) \
    X(FACILITY_CLASS_RS_PKMN_BREEDER_M,      PkmnBreederM) \
    X(FACILITY_CLASS_RUNNING_TRIATHLETE_F,   RunningTriathleteF) \
    X(FACILITY_CLASS_RUNNING_TRIATHLETE_M,   RunningTriathleteM) \
    X(FACILITY_CLASS_BATTLE_GIRL,            BattleGirl) \
    X(FACILITY_CLASS_CYCLING_TRIATHLETE_M,   CyclingTriathleteM) \
    X(FACILITY_CLASS_RS_TUBER_M,             TuberM) \
    X(FACILITY_CLASS_GUITARIST,              Guitarist) \
    X(FACILITY_CLASS_RS_GENTLEMAN,           Gentleman) \
    X(FACILITY_CLASS_POKEFAN_M,              PokefanM) \
    X(FACILITY_CLASS_EXPERT_M,               ExpertM) \
    X(FACILITY_CLASS_EXPERT_F,               ExpertF) \
    X(FACILITY_CLASS_DRAGON_TAMER,           DragonTamer) \
    X(FACILITY_CLASS_RS_BIRD_KEEPER,         BirdKeeper) \
    X(FACILITY_CLASS_NINJA_BOY,              NinjaBoy) \
    X(FACILITY_CLASS_PARASOL_LADY,           ParasolLady) \
    X(FACILITY_CLASS_BUG_MANIAC,             BugManiac) \
    X(FACILITY_CLASS_RS_SAILOR,              Sailor) \
    X(FACILITY_CLASS_COLLECTOR,              Collector) \
    X(FACILITY_CLASS_RS_PKMN_RANGER_M,       PkmnRangerM) \
    X(FACILITY_CLASS_RS_PKMN_RANGER_F,       PkmnRangerF) \
    X(FACILITY_CLASS_RS_AROMA_LADY,          AromaLady) \
    X(FACILITY_CLASS_RS_RUIN_MANIAC,         RuinManiac) \
    X(FACILITY_CLASS_RS_COOLTRAINER_M,       CoolTrainerM) \
    X(FACILITY_CLASS_RS_COOLTRAINER_F,       CoolTrainerF) \
    X(FACILITY_CLASS_RS_POKEMANIAC,          Pokemaniac) \
    X(FACILITY_CLASS_KINDLER,                Kindler) \
    X(FACILITY_CLASS_RS_CAMPER,              Camper) \
    X(FACILITY_CLASS_RS_PICNICKER,           Picnicker) \
    X(FACILITY_CLASS_RS_PSYCHIC_M,           PsychicM) \
    X(FACILITY_CLASS_RS_PSYCHIC_F,           PsychicF) \
    X(FACILITY_CLASS_SCHOOL_KID_F,           SchoolKidF) \
    X(FACILITY_CLASS_RS_PKMN_BREEDER_F,      PkmnBreederF) \
    X(FACILITY_CLASS_POKEFAN_F,              PokefanF) \
    X(FACILITY_CLASS_RS_SWIMMER_F,           SwimmerF) \
    X(FACILITY_CLASS_SWIMMING_TRIATHLETE_M,  SwimmingTriathleteM) \
    X(FACILITY_CLASS_SWIMMING_TRIATHLETE_F,  SwimmingTriathleteF) \
    X(FACILITY_CLASS_RS_SWIMMER_M,           SwimmerM)

#define DECLARE_PARTNER_TEXTS(facilityClass, name) \
    extern const u8 BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Intro[]; \
    extern const u8 BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Mon1[]; \
    extern const u8 BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Mon2Ask[]; \
    extern const u8 BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Accept[]; \
    extern const u8 BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Reject[];

PARTNER_TEXTS(DECLARE_PARTNER_TEXTS)

#define PARTNER_TEXTS_ENTRY(facilityClass_, name) \
    { \
        .facilityClass = facilityClass_, \
        .texts = { \
            [PARTNER_MSG_INTRO] = BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Intro, \
            [PARTNER_MSG_MON1] = BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Mon1, \
            [PARTNER_MSG_MON2_ASK] = BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Mon2Ask, \
            [PARTNER_MSG_ACCEPT] = BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Accept, \
            [PARTNER_MSG_REJECT] = BattleFrontier_BattleTowerMultiPartnerRoom_Text_##name##Reject, \
        } \
    },

static const struct
{
    u8 facilityClass;
    const u8 *texts[PARTNER_MSG_COUNT];
} sTowerPartnerTexts[] =
{
    PARTNER_TEXTS(PARTNER_TEXTS_ENTRY)
};

#undef PARTNER_TEXTS
#undef DECLARE_PARTNER_TEXTS
#undef PARTNER_TEXTS_ENTRY
