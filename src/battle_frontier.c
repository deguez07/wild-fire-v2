#include "global.h"
#include "gflib.h"
#include "battle_frontier.h"
#include "event_data.h"
#include "event_scripts.h"
#include "field_message_box.h"
#include "pokemon.h"
#include "random.h"
#include "constants/region_map_sections.h"

bool8 IsInBattleFrontierArea(void)
{
    return gMapHeader.regionMapSectionId == MAPSEC_KANTO_BATTLE_FRONTIER
        || gMapHeader.regionMapSectionId == MAPSEC_KANTO_ARTISAN_CAVE;
}

// For the breeder in Lounge 1. Expects a party slot in gSpecialVar_0x8004.
// Sets gSpecialVar_0x8005 to the sum of the Pokémon's IVs, gSpecialVar_0x8006
// to the stat with the best one and gSpecialVar_0x8007 to that IV.
void BufferVarsForIVRater(void)
{
    static const u8 sIVs[NUM_STATS] = {
        [STAT_HP] = MON_DATA_HP_IV,
        [STAT_ATK] = MON_DATA_ATK_IV,
        [STAT_DEF] = MON_DATA_DEF_IV,
        [STAT_SPEED] = MON_DATA_SPEED_IV,
        [STAT_SPATK] = MON_DATA_SPATK_IV,
        [STAT_SPDEF] = MON_DATA_SPDEF_IV,
    };
    u8 i;

    gSpecialVar_0x8005 = 0;
    for (i = 0; i < NUM_STATS; i++)
    {
        u32 iv = GetMonData(&gPlayerParty[gSpecialVar_0x8004], sIVs[i]);

        gSpecialVar_0x8005 += iv;
        // Ties are settled at random
        if (i == 0 || iv > gSpecialVar_0x8007 || (iv == gSpecialVar_0x8007 && (Random() & 1)))
        {
            gSpecialVar_0x8006 = i;
            gSpecialVar_0x8007 = iv;
        }
    }
}

// For the girl in Lounge 5
void ShowNatureGirlMessage(void)
{
    static const u8 *const sNatureGirlMessages[NUM_NATURES] = {
        [NATURE_HARDY]   = BattleFrontier_Lounge5_Text_NatureGirlHardy,
        [NATURE_LONELY]  = BattleFrontier_Lounge5_Text_NatureGirlLonely,
        [NATURE_BRAVE]   = BattleFrontier_Lounge5_Text_NatureGirlBrave,
        [NATURE_ADAMANT] = BattleFrontier_Lounge5_Text_NatureGirlAdamant,
        [NATURE_NAUGHTY] = BattleFrontier_Lounge5_Text_NatureGirlNaughty,
        [NATURE_BOLD]    = BattleFrontier_Lounge5_Text_NatureGirlBold,
        [NATURE_DOCILE]  = BattleFrontier_Lounge5_Text_NatureGirlDocileNaiveQuietQuirky,
        [NATURE_RELAXED] = BattleFrontier_Lounge5_Text_NatureGirlRelaxed,
        [NATURE_IMPISH]  = BattleFrontier_Lounge5_Text_NatureGirlImpish,
        [NATURE_LAX]     = BattleFrontier_Lounge5_Text_NatureGirlLax,
        [NATURE_TIMID]   = BattleFrontier_Lounge5_Text_NatureGirlTimid,
        [NATURE_HASTY]   = BattleFrontier_Lounge5_Text_NatureGirlHasty,
        [NATURE_SERIOUS] = BattleFrontier_Lounge5_Text_NatureGirlSerious,
        [NATURE_JOLLY]   = BattleFrontier_Lounge5_Text_NatureGirlJolly,
        [NATURE_NAIVE]   = BattleFrontier_Lounge5_Text_NatureGirlDocileNaiveQuietQuirky,
        [NATURE_MODEST]  = BattleFrontier_Lounge5_Text_NatureGirlModest,
        [NATURE_MILD]    = BattleFrontier_Lounge5_Text_NatureGirlMild,
        [NATURE_QUIET]   = BattleFrontier_Lounge5_Text_NatureGirlDocileNaiveQuietQuirky,
        [NATURE_BASHFUL] = BattleFrontier_Lounge5_Text_NatureGirlBashful,
        [NATURE_RASH]    = BattleFrontier_Lounge5_Text_NatureGirlRash,
        [NATURE_CALM]    = BattleFrontier_Lounge5_Text_NatureGirlCalm,
        [NATURE_GENTLE]  = BattleFrontier_Lounge5_Text_NatureGirlGentle,
        [NATURE_SASSY]   = BattleFrontier_Lounge5_Text_NatureGirlSassy,
        [NATURE_CAREFUL] = BattleFrontier_Lounge5_Text_NatureGirlCareful,
        [NATURE_QUIRKY]  = BattleFrontier_Lounge5_Text_NatureGirlDocileNaiveQuietQuirky,
    };

    if (gSpecialVar_0x8004 >= PARTY_SIZE)
        gSpecialVar_0x8004 = 0;
    ShowFieldMessage(sNatureGirlMessages[GetNature(&gPlayerParty[gSpecialVar_0x8004])]);
}
