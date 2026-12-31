// What the Battle Dome's info cards say

static const u8 sText_Potential1[] = _("The best candidate to be a champ!");
static const u8 sText_Potential2[] = _("A sure-finalist team.");
static const u8 sText_Potential3[] = _("A likely top-three finisher.");
static const u8 sText_Potential4[] = _("A candidate to finish first.");
static const u8 sText_Potential5[] = _("A team with top-class potential.");
static const u8 sText_Potential6[] = _("The dark horse team this tournament.");
static const u8 sText_Potential7[] = _("A better-than-average team.");
static const u8 sText_Potential8[] = _("This tournament's average team.");
static const u8 sText_Potential9[] = _("A team with average potential.");
static const u8 sText_Potential10[] = _("A weaker-than-average team.");
static const u8 sText_Potential11[] = _("A team looking for its first win.");
static const u8 sText_Potential12[] = _("One win will make this team proud.");
static const u8 sText_Potential13[] = _("Overall, a weak team.");
static const u8 sText_Potential14[] = _("A team with very low potential.");
static const u8 sText_Potential15[] = _("Unlikely to win the tournament.");
static const u8 sText_Potential16[] = _("The team most unlikely to win.");
static const u8 sText_PotentialDomeAceTucker[] = _("The perfect, invincible superstar!");

// By seed
static const u8 *const sPotentialTexts[DOME_TRAINERS_COUNT] =
{
    sText_Potential1,
    sText_Potential2,
    sText_Potential3,
    sText_Potential4,
    sText_Potential5,
    sText_Potential6,
    sText_Potential7,
    sText_Potential8,
    sText_Potential9,
    sText_Potential10,
    sText_Potential11,
    sText_Potential12,
    sText_Potential13,
    sText_Potential14,
    sText_Potential15,
    sText_Potential16,
};

static const u8 sText_EmphasizesHP[] = _("Emphasizes HP.");
static const u8 sText_EmphasizesHPAndAtk[] = _("Emphasizes HP and ATTACK.");
static const u8 sText_EmphasizesHPAndDef[] = _("Emphasizes HP and DEFENSE.");
static const u8 sText_EmphasizesHPAndSpeed[] = _("Emphasizes HP and SPEED.");
static const u8 sText_EmphasizesHPAndSpAtk[] = _("Emphasizes HP and SP. ATK.");
static const u8 sText_EmphasizesHPAndSpDef[] = _("Emphasizes HP and SP. DEF.");
static const u8 sText_EmphasizesAtk[] = _("Emphasizes ATTACK.");
static const u8 sText_EmphasizesAtkAndDef[] = _("Emphasizes ATTACK and DEFENSE.");
static const u8 sText_EmphasizesAtkAndSpeed[] = _("Emphasizes ATTACK and SPEED.");
static const u8 sText_EmphasizesAtkAndSpAtk[] = _("Emphasizes ATTACK and SP. ATK.");
static const u8 sText_EmphasizesAtkAndSpDef[] = _("Emphasizes ATTACK and SP. DEF.");
static const u8 sText_EmphasizesDef[] = _("Emphasizes DEFENSE.");
static const u8 sText_EmphasizesDefAndSpeed[] = _("Emphasizes DEFENSE and SPEED.");
static const u8 sText_EmphasizesDefAndSpAtk[] = _("Emphasizes DEFENSE and SP. ATK.");
static const u8 sText_EmphasizesDefAndSpDef[] = _("Emphasizes DEFENSE and SP. DEF.");
static const u8 sText_EmphasizesSpeed[] = _("Emphasizes SPEED.");
static const u8 sText_EmphasizesSpeedAndSpAtk[] = _("Emphasizes SPEED and SP. ATK.");
static const u8 sText_EmphasizesSpeedAndSpDef[] = _("Emphasizes SPEED and SP. DEF.");
static const u8 sText_EmphasizesSpAtk[] = _("Emphasizes SP. ATK.");
static const u8 sText_EmphasizesSpAtkAndSpDef[] = _("Emphasizes SP. ATK and SP. DEF.");
static const u8 sText_EmphasizesSpDef[] = _("Emphasizes SP. DEF.");
static const u8 sText_NeglectsHP[] = _("Neglects HP.");
static const u8 sText_NeglectsHPAndAtk[] = _("Neglects HP and ATTACK.");
static const u8 sText_NeglectsHPAndDef[] = _("Neglects HP and DEFENSE.");
static const u8 sText_NeglectsHPAndSpeed[] = _("Neglects HP and SPEED.");
static const u8 sText_NeglectsHPAndSpAtk[] = _("Neglects HP and SP. ATK.");
static const u8 sText_NeglectsHPAndSpDef[] = _("Neglects HP and SP. DEF.");
static const u8 sText_NeglectsAtk[] = _("Neglects ATTACK.");
static const u8 sText_NeglectsAtkAndDef[] = _("Neglects ATTACK and DEFENSE.");
static const u8 sText_NeglectsAtkAndSpeed[] = _("Neglects ATTACK and SPEED.");
static const u8 sText_NeglectsAtkAndSpAtk[] = _("Neglects ATTACK and SP. ATK.");
static const u8 sText_NeglectsAtkAndSpDef[] = _("Neglects ATTACK and SP. DEF.");
static const u8 sText_NeglectsDef[] = _("Neglects DEFENSE.");
static const u8 sText_NeglectsDefAndSpeed[] = _("Neglects DEFENSE and SPEED.");
static const u8 sText_NeglectsDefAndSpAtk[] = _("Neglects DEFENSE and SP. ATK.");
static const u8 sText_NeglectsDefAndSpDef[] = _("Neglects DEFENSE and SP. DEF.");
static const u8 sText_NeglectsSpeed[] = _("Neglects SPEED.");
static const u8 sText_NeglectsSpeedAndSpAtk[] = _("Neglects SPEED and SP. ATK.");
static const u8 sText_NeglectsSpeedAndSpDef[] = _("Neglects SPEED and SP. DEF.");
static const u8 sText_NeglectsSpAtk[] = _("Neglects SP. ATK.");
static const u8 sText_NeglectsSpAtkAndSpDef[] = _("Neglects SP. ATK and SP. DEF.");
static const u8 sText_NeglectsSpDef[] = _("Neglects SP. DEF.");
static const u8 sText_RaisesMonsWellBalanced[] = _("Raises POKéMON in a balanced way.");

// By one or two stats, in order
static const u8 *const sEmphasizesTexts[NUM_STATS][NUM_STATS] =
{
    [STAT_HP] =
    {
        [STAT_HP] = sText_EmphasizesHP,
        [STAT_ATK] = sText_EmphasizesHPAndAtk,
        [STAT_DEF] = sText_EmphasizesHPAndDef,
        [STAT_SPEED] = sText_EmphasizesHPAndSpeed,
        [STAT_SPATK] = sText_EmphasizesHPAndSpAtk,
        [STAT_SPDEF] = sText_EmphasizesHPAndSpDef,
    },
    [STAT_ATK] =
    {
        [STAT_ATK] = sText_EmphasizesAtk,
        [STAT_DEF] = sText_EmphasizesAtkAndDef,
        [STAT_SPEED] = sText_EmphasizesAtkAndSpeed,
        [STAT_SPATK] = sText_EmphasizesAtkAndSpAtk,
        [STAT_SPDEF] = sText_EmphasizesAtkAndSpDef,
    },
    [STAT_DEF] =
    {
        [STAT_DEF] = sText_EmphasizesDef,
        [STAT_SPEED] = sText_EmphasizesDefAndSpeed,
        [STAT_SPATK] = sText_EmphasizesDefAndSpAtk,
        [STAT_SPDEF] = sText_EmphasizesDefAndSpDef,
    },
    [STAT_SPEED] =
    {
        [STAT_SPEED] = sText_EmphasizesSpeed,
        [STAT_SPATK] = sText_EmphasizesSpeedAndSpAtk,
        [STAT_SPDEF] = sText_EmphasizesSpeedAndSpDef,
    },
    [STAT_SPATK] =
    {
        [STAT_SPATK] = sText_EmphasizesSpAtk,
        [STAT_SPDEF] = sText_EmphasizesSpAtkAndSpDef,
    },
    [STAT_SPDEF] =
    {
        [STAT_SPDEF] = sText_EmphasizesSpDef,
    },
};

// By one or two stats, in order
static const u8 *const sNeglectsTexts[NUM_STATS][NUM_STATS] =
{
    [STAT_HP] =
    {
        [STAT_HP] = sText_NeglectsHP,
        [STAT_ATK] = sText_NeglectsHPAndAtk,
        [STAT_DEF] = sText_NeglectsHPAndDef,
        [STAT_SPEED] = sText_NeglectsHPAndSpeed,
        [STAT_SPATK] = sText_NeglectsHPAndSpAtk,
        [STAT_SPDEF] = sText_NeglectsHPAndSpDef,
    },
    [STAT_ATK] =
    {
        [STAT_ATK] = sText_NeglectsAtk,
        [STAT_DEF] = sText_NeglectsAtkAndDef,
        [STAT_SPEED] = sText_NeglectsAtkAndSpeed,
        [STAT_SPATK] = sText_NeglectsAtkAndSpAtk,
        [STAT_SPDEF] = sText_NeglectsAtkAndSpDef,
    },
    [STAT_DEF] =
    {
        [STAT_DEF] = sText_NeglectsDef,
        [STAT_SPEED] = sText_NeglectsDefAndSpeed,
        [STAT_SPATK] = sText_NeglectsDefAndSpAtk,
        [STAT_SPDEF] = sText_NeglectsDefAndSpDef,
    },
    [STAT_SPEED] =
    {
        [STAT_SPEED] = sText_NeglectsSpeed,
        [STAT_SPATK] = sText_NeglectsSpeedAndSpAtk,
        [STAT_SPDEF] = sText_NeglectsSpeedAndSpDef,
    },
    [STAT_SPATK] =
    {
        [STAT_SPATK] = sText_NeglectsSpAtk,
        [STAT_SPDEF] = sText_NeglectsSpAtkAndSpDef,
    },
    [STAT_SPDEF] =
    {
        [STAT_SPDEF] = sText_NeglectsSpDef,
    },
};

static const u8 sText_Round1Match1[] = _("Round 1, Match 1");
static const u8 sText_Round1Match2[] = _("Round 1, Match 2");
static const u8 sText_Round1Match3[] = _("Round 1, Match 3");
static const u8 sText_Round1Match4[] = _("Round 1, Match 4");
static const u8 sText_Round1Match5[] = _("Round 1, Match 5");
static const u8 sText_Round1Match6[] = _("Round 1, Match 6");
static const u8 sText_Round1Match7[] = _("Round 1, Match 7");
static const u8 sText_Round1Match8[] = _("Round 1, Match 8");
static const u8 sText_Round2Match1[] = _("Round 2, Match 1");
static const u8 sText_Round2Match2[] = _("Round 2, Match 2");
static const u8 sText_Round2Match3[] = _("Round 2, Match 3");
static const u8 sText_Round2Match4[] = _("Round 2, Match 4");
static const u8 sText_SemifinalMatch1[] = _("Semifinal Match 1");
static const u8 sText_SemifinalMatch2[] = _("Semifinal Match 2");
static const u8 sText_FinalMatch[] = _("Final Match");

static const u8 *const sMatchNames[DOME_MATCHES_COUNT] =
{
    sText_Round1Match1,
    sText_Round1Match2,
    sText_Round1Match3,
    sText_Round1Match4,
    sText_Round1Match5,
    sText_Round1Match6,
    sText_Round1Match7,
    sText_Round1Match8,
    sText_Round2Match1,
    sText_Round2Match2,
    sText_Round2Match3,
    sText_Round2Match4,
    sText_SemifinalMatch1,
    sText_SemifinalMatch2,
    sText_FinalMatch,
};

static const u8 sText_LetTheBattleBegin[] = _("Let the battle begin!");
static const u8 sText_TrainerWonUsingMove[] = _("{STR_VAR_1} won using {STR_VAR_2}!");
static const u8 sText_TrainerBecameChamp[] = _("{STR_VAR_1} became the champ!");
static const u8 sText_TrainerWonByDefault[] = _("{STR_VAR_1} won by default!");
static const u8 sText_TrainerWonOutrightByDefault[] = _("{STR_VAR_1} won outright by default!");
static const u8 sText_TrainerWonNoMoves[] = _("{STR_VAR_1} won without using a move!");
static const u8 sText_TrainerWonOutrightNoMoves[] = _("{STR_VAR_1} won outright with no moves!");
static const u8 sText_BattleTourney[] = _("BATTLE TOURNEY");
