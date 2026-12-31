#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_dome.h"
#include "battle_main.h"
#include "battle_script_commands.h"
#include "battle_setup.h"
#include "battle_tower.h"
#include "event_data.h"
#include "frontier_util.h"
#include "party_menu.h"
#include "pokemon.h"
#include "random.h"
#include "strings.h"
#include "util.h"
#include "constants/abilities.h"
#include "constants/battle_frontier_mons.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/trainers.h"

// The Battle Dome's tournament of 16 trainers: who enters, their seeds, and who wins the
// matches that the player isn't in. src/battle_dome_screen.c shows it.

#define FRONTIER (&gSaveBlock2Ptr->frontier)
#define TRAINERS (gSaveBlock2Ptr->frontier.domeTrainers)

// The trainers from the harder group of the ones for this win streak. The rest are from the easier one
#define HARD_TRAINERS_COUNT 5

// The first trainers, for the tournament before the player's first one
#define PAST_TRAINERS_RANGE 40

// While the trainers are being chosen
#define TRAINER_UNDECIDED 1021

#define MOVES_PER_TEAM (FRONTIER_PARTY_SIZE * MAX_MON_MOVES)

enum {
    EFFECT_x0,
    EFFECT_x0_25,
    EFFECT_x0_5,
    EFFECT_x1,
    EFFECT_x2,
    EFFECT_x4,
};

enum {
    POINTS_MOST_EFFECTIVE,  // To choose the Pokémon with the best moves against the player's
    POINTS_LEAST_EFFECTIVE, // To choose the ones with the worst
    POINTS_MATCH,           // To decide a match between two other trainers
};

static const s8 sEffectivenessPoints[][EFFECT_x4 + 1] =
{
    //                          x0  x0.25  x0.5  x1  x2  x4
    [POINTS_MOST_EFFECTIVE]  = {  0,   0,   0,   2,   4,   8},
    [POINTS_LEAST_EFFECTIVE] = {  8,   4,   2,   0,  -2,  -4},
    [POINTS_MATCH]           = {-16,  -8,   0,   4,  12,  20},
};

// By position in the tree. The best two can only meet in the final, the best four in the semifinals
static const u8 sSeedsByPosition[DOME_TRAINERS_COUNT] = {0, 8, 12, 4, 7, 15, 11, 3, 2, 10, 14, 6, 5, 13, 9, 1};

static const u8 *const sRoundNames[DOME_ROUNDS_COUNT] =
{
    [DOME_ROUND1]    = gText_DomeRound1,
    [DOME_ROUND2]    = gText_DomeRound2,
    [DOME_SEMIFINAL] = gText_DomeSemifinal,
    [DOME_FINAL]     = gText_DomeFinal,
};

u8 GetDomeSeedAtPosition(u8 position)
{
    return sSeedsByPosition[position];
}

u8 GetDomePosition(u8 seed)
{
    u8 i;

    for (i = 0; i < DOME_TRAINERS_COUNT - 1; i++)
    {
        if (sSeedsByPosition[i] == seed)
            break;
    }
    return i;
}

static u8 GetSeedOfTrainer(u16 trainerId)
{
    u8 i;

    for (i = 0; i < DOME_TRAINERS_COUNT; i++)
    {
        if (TRAINERS[i].trainerId == trainerId)
            return i;
    }
    return DOME_NO_SEED;
}

// DOME_NO_SEED in the made up tournament that was before the player's first one
u8 GetDomePlayerSeed(void)
{
    return GetSeedOfTrainer(TRAINER_PLAYER);
}

u16 GetDomeTrainerId(u8 seed)
{
    return TRAINERS[seed].trainerId;
}

static bool8 IsTournamentOver(void)
{
    u8 i, remaining = 0;

    for (i = 0; i < DOME_TRAINERS_COUNT; i++)
        remaining += !TRAINERS[i].isEliminated;
    return remaining == 1;
}

bool8 IsEliminatedInDomeRound(u8 seed, u8 round)
{
    return TRAINERS[seed].isEliminated && TRAINERS[seed].eliminatedAt == round;
}

// Out of the ones up to the round that's next, or of all if the tournament is over
u8 GetDomeRoundsWon(u8 seed)
{
    if (TRAINERS[seed].isEliminated)
        return TRAINERS[seed].eliminatedAt;
    return IsTournamentOver() ? DOME_ROUNDS_COUNT : FRONTIER->curChallengeBattleNum;
}

// Retired or disqualified. Only the player can
bool8 HasForfeitedDomeMatch(u8 seed)
{
    return TRAINERS[seed].forfeited;
}

// MOVE_NONE if there wasn't any
u16 GetDomeMoveThatEliminated(u8 seed)
{
    return FRONTIER->domeWinningMoves[seed];
}

// Only for the rounds up to the one that's next
bool8 HasReachedDomeRound(u8 seed, u8 round)
{
    return !TRAINERS[seed].isEliminated || TRAINERS[seed].eliminatedAt >= round;
}

// The matches are numbered from the top of the tree to the bottom in each round, with the left
// side before the right one
u8 GetFirstDomeMatchOfRound(u8 round)
{
    return DOME_TRAINERS_COUNT - (DOME_TRAINERS_COUNT >> round);
}

u8 GetDomeMatchRound(u8 match)
{
    u8 round = DOME_ROUND1;

    while (round < DOME_FINAL && match >= GetFirstDomeMatchOfRound(round + 1))
        round++;
    return round;
}

u8 GetDomeMatchOfTrainer(u8 seed, u8 round)
{
    return GetFirstDomeMatchOfRound(round) + (GetDomePosition(seed) >> (round + 1));
}

// The one who got to a round from some neighboring positions, as many as 1 << round
static u8 GetSeedInRound(u8 firstPosition, u8 round)
{
    u8 i;

    for (i = firstPosition; i < firstPosition + (1 << round); i++)
    {
        if (HasReachedDomeRound(sSeedsByPosition[i], round))
            return sSeedsByPosition[i];
    }
    return DOME_NO_SEED;
}

// The upper trainer in the tree is the first, or the left one in the final
void GetDomeMatchSeeds(u8 match, u8 *seeds)
{
    u8 round = GetDomeMatchRound(match);
    u8 firstPosition = (match - GetFirstDomeMatchOfRound(round)) << (round + 1);

    seeds[0] = GetSeedInRound(firstPosition, round);
    seeds[1] = GetSeedInRound(firstPosition + (1 << round), round);
}

static u8 GetOpponentSeed(u8 seed, u8 round)
{
    return GetSeedInRound(((GetDomePosition(seed) >> round) ^ 1) << round, round);
}

void CopyDomeTrainerName(u8 *dst, u8 seed)
{
    u16 trainerId = TRAINERS[seed].trainerId;

    if (trainerId == TRAINER_PLAYER)
        StringCopy(dst, gSaveBlock2Ptr->playerName);
    else
        GetFrontierTrainerName(dst, trainerId);
}

// The player's Pokémon and the Frontier Brain's are saved by species
static bool8 IsFacilityTrainer(u8 seed)
{
    return TRAINERS[seed].trainerId != TRAINER_PLAYER && TRAINERS[seed].trainerId != TRAINER_FRONTIER_BRAIN;
}

static const struct FrontierBrainMon *GetTuckerMon(u8 monId)
{
    return GetFrontierBrainMon(FRONTIER_FACILITY_DOME, FRONTIER->domeBrainSymbol, monId);
}

u16 GetDomeTrainerSpecies(u8 seed, u8 monId)
{
    u16 id = FRONTIER->domeMonIds[seed][monId];

    return IsFacilityTrainer(seed) ? gBattleFrontierMons[id].species : id;
}

u16 GetDomeTrainerMove(u8 seed, u8 monId, u8 moveSlot)
{
    switch (TRAINERS[seed].trainerId)
    {
    case TRAINER_PLAYER:
        return FRONTIER->domePlayerMons[monId].moves[moveSlot];
    case TRAINER_FRONTIER_BRAIN:
        return GetTuckerMon(monId)->moves[moveSlot];
    default:
        return gBattleFrontierMons[FRONTIER->domeMonIds[seed][monId]].moves[moveSlot];
    }
}

u8 GetDomeTrainerNature(u8 seed, u8 monId)
{
    switch (TRAINERS[seed].trainerId)
    {
    case TRAINER_PLAYER:
        return FRONTIER->domePlayerMons[monId].nature;
    case TRAINER_FRONTIER_BRAIN:
        return GetTuckerMon(monId)->nature;
    default:
        return gBattleFrontierMons[FRONTIER->domeMonIds[seed][monId]].nature;
    }
}

void GetDomeTrainerEvs(u8 seed, u8 monId, u8 *evs)
{
    s32 i;
    u8 spread, count;

    switch (TRAINERS[seed].trainerId)
    {
    case TRAINER_PLAYER:
        for (i = 0; i < NUM_STATS; i++)
            evs[i] = FRONTIER->domePlayerMons[monId].evs[i];
        break;
    case TRAINER_FRONTIER_BRAIN:
        for (i = 0; i < NUM_STATS; i++)
            evs[i] = GetTuckerMon(monId)->evs[i];
        break;
    default:
        spread = gBattleFrontierMons[FRONTIER->domeMonIds[seed][monId]].evSpread;
        for (i = 0, count = 0; i < NUM_STATS; i++)
            count += (spread >> i) & 1;
        for (i = 0; i < NUM_STATS; i++)
            evs[i] = (spread >> i) & 1 ? min(MAX_TOTAL_EVS / count, MAX_PER_STAT_EVS) : 0;
        break;
    }
}

// Seeding

static void AddMonToScore(struct Pokemon *mon, u16 *score, u32 *types)
{
    const struct SpeciesInfo *speciesInfo = &gSpeciesInfo[GetMonData(mon, MON_DATA_SPECIES, NULL)];

    *score += GetMonData(mon, MON_DATA_MAX_HP, NULL);
    *score += GetMonData(mon, MON_DATA_ATK, NULL);
    *score += GetMonData(mon, MON_DATA_DEF, NULL);
    *score += GetMonData(mon, MON_DATA_SPEED, NULL);
    *score += GetMonData(mon, MON_DATA_SPATK, NULL);
    *score += GetMonData(mon, MON_DATA_SPDEF, NULL);
    *types |= gBitTable[speciesInfo->types[0]] | gBitTable[speciesInfo->types[1]];
}

// How strong a team looks: its stats, and a bit more for each type in it
static u16 GetTeamScore(u8 seed)
{
    s32 i;
    u16 trainerId = TRAINERS[seed].trainerId;
    u16 score = 0;
    u32 types = 0;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        if (trainerId == TRAINER_PLAYER)
        {
            AddMonToScore(&gPlayerParty[i], &score, &types);
        }
        else
        {
            struct Pokemon mon;
            const struct FacilityMon *facilityMon = &gBattleFrontierMons[FRONTIER->domeMonIds[seed][i]];

            // A personality as low as this is the nature itself
            CreateFacilityMonWithPersonality(&mon, facilityMon, GetFrontierTrainerFixedIvs(trainerId), facilityMon->nature, 0);
            AddMonToScore(&mon, &score, &types);
        }
    }

    for (; types != 0; types >>= 1)
    {
        if (types & 1)
            score += FRONTIER_LEVEL / 20;
    }
    return score;
}

static void SwapSeeds(u8 seed1, u8 seed2, u16 *scores)
{
    s32 i;
    u16 temp;

    SWAP(scores[seed1], scores[seed2], temp);
    temp = TRAINERS[seed1].trainerId;
    TRAINERS[seed1].trainerId = TRAINERS[seed2].trainerId;
    TRAINERS[seed2].trainerId = temp;
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        SWAP(FRONTIER->domeMonIds[seed1][i], FRONTIER->domeMonIds[seed2][i], temp);
}

// The best teams become the first seeds. A tie is good for the player
static void SortTrainersByScore(void)
{
    s32 i, j;
    u16 scores[DOME_TRAINERS_COUNT];

    for (i = 0; i < DOME_TRAINERS_COUNT; i++)
        scores[i] = GetTeamScore(i);

    for (i = 0; i < DOME_TRAINERS_COUNT - 1; i++)
    {
        for (j = i + 1; j < DOME_TRAINERS_COUNT; j++)
        {
            if (scores[i] < scores[j]
             || (scores[i] == scores[j] && TRAINERS[j].trainerId == TRAINER_PLAYER))
                SwapSeeds(i, j, scores);
        }
    }
}

static void ChooseTrainerMons(u8 seed)
{
    s32 i, j;

    for (i = 0; i < FRONTIER_PARTY_SIZE;)
    {
        u16 monId = GetRandomFrontierMon(TRAINERS[seed].trainerId);
        u16 heldItem = GetFacilityMonHeldItem(&gBattleFrontierMons[monId]);

        for (j = 0; j < i; j++)
        {
            const struct FacilityMon *otherMon = &gBattleFrontierMons[FRONTIER->domeMonIds[seed][j]];

            if (otherMon->species == gBattleFrontierMons[monId].species)
                break;
            if (heldItem != ITEM_NONE && GetFacilityMonHeldItem(otherMon) == heldItem)
                break;
        }
        if (j == i)
            FRONTIER->domeMonIds[seed][i++] = monId;
    }
}

static void ClearTrainers(void)
{
    s32 i;

    for (i = 0; i < DOME_TRAINERS_COUNT; i++)
    {
        TRAINERS[i].trainerId = TRAINER_UNDECIDED;
        TRAINERS[i].isEliminated = FALSE;
        TRAINERS[i].eliminatedAt = 0;
        TRAINERS[i].forfeited = FALSE;
        FRONTIER->domeWinningMoves[i] = MOVE_NONE;
    }
}

static void EnterPlayer(u8 seed)
{
    s32 i, j;

    TRAINERS[seed].trainerId = TRAINER_PLAYER;
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        struct BattleDomePlayerMon *domeMon = &FRONTIER->domePlayerMons[i];

        FRONTIER->domeMonIds[seed][i] = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL);
        for (j = 0; j < MAX_MON_MOVES; j++)
            domeMon->moves[j] = GetMonData(&gPlayerParty[i], MON_DATA_MOVE1 + j, NULL);
        for (j = 0; j < NUM_STATS; j++)
            domeMon->evs[j] = GetMonData(&gPlayerParty[i], MON_DATA_HP_EV + j, NULL);
        domeMon->nature = GetNature(&gPlayerParty[i]);
    }
}

// Tucker takes the place of the favorite of the half of the tree without the player,
// so they can only meet in the final
static void EnterTucker(void)
{
    s32 i;
    u8 seed = GetDomePosition(GetDomePlayerSeed()) < DOME_TRAINERS_COUNT / 2 ? 1 : 0;

    TRAINERS[seed].trainerId = TRAINER_FRONTIER_BRAIN;
    FRONTIER->domeBrainSymbol = GetFrontierBrainSymbol();
    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        FRONTIER->domeMonIds[seed][i] = GetTuckerMon(i)->species;
}

// Expects only the player's three Pokémon in their party
void InitDomeTournament(void)
{
    s32 i;
    u16 challengeNum = GetFrontierChallengeNum();

    FRONTIER->domeBattleMode = VarGet(VAR_FRONTIER_BATTLE_MODE) + 1;
    ClearTrainers();
    EnterPlayer(0);
    for (i = 1; i < DOME_TRAINERS_COUNT; i++)
    {
        u16 trainerId;

        do
        {
            trainerId = GetRandomScaledFrontierTrainerId(i <= HARD_TRAINERS_COUNT ? challengeNum + 1 : challengeNum, 0);
        } while (GetSeedOfTrainer(trainerId) != DOME_NO_SEED);
        TRAINERS[i].trainerId = trainerId;
        ChooseTrainerMons(i);
    }
    SortTrainersByScore();
    if (GetFrontierBrainStatus() != FRONTIER_BRAIN_NOT_READY)
        EnterTucker();
}

// The matches

static u8 GetEffectiveness(u16 move, u16 targetSpecies)
{
    s32 i;
    u8 power = 20;
    u8 moveType = gBattleMoves[move].type;
    u8 ability = gSpeciesInfo[targetSpecies].abilities[0];
    const u8 *types = gSpeciesInfo[targetSpecies].types;

    if (ability == ABILITY_LEVITATE && moveType == TYPE_GROUND)
        return EFFECT_x0;

    for (i = 0; TYPE_EFFECT_ATK_TYPE(i) != TYPE_ENDTABLE; i += 3)
    {
        if (TYPE_EFFECT_ATK_TYPE(i) != moveType)
            continue;
        if (TYPE_EFFECT_DEF_TYPE(i) == types[0])
            power = power * TYPE_EFFECT_MULTIPLIER(i) / 10;
        if (TYPE_EFFECT_DEF_TYPE(i) == types[1] && types[0] != types[1])
            power = power * TYPE_EFFECT_MULTIPLIER(i) / 10;
    }
    if (ability == ABILITY_WONDER_GUARD && power <= 20)
        return EFFECT_x0;

    switch (power)
    {
    case 0:
        return EFFECT_x0;
    case 5:
        return EFFECT_x0_25;
    case 10:
        return EFFECT_x0_5;
    case 20:
        return EFFECT_x1;
    case 40:
        return EFFECT_x2;
    default:
        return EFFECT_x4;
    }
}

// For the moves of one Pokémon against the three of another trainer
static s16 GetMonPoints(u8 seed, u8 monId, u8 targetSeed, u8 pointsType)
{
    s32 i, j;
    s16 points = 0;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u16 move = GetDomeTrainerMove(seed, monId, i);

        if (move == MOVE_NONE || gBattleMoves[move].power == 0)
            continue;
        for (j = 0; j < FRONTIER_PARTY_SIZE; j++)
            points += sEffectivenessPoints[pointsType][GetEffectiveness(move, GetDomeTrainerSpecies(targetSeed, j))];
    }
    return points;
}

static s16 GetMatchPoints(u8 seed, u8 opponentSeed)
{
    s32 i;
    s16 points = (Random() % 32) + seed; // The underdogs have a bit of an edge

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        const struct SpeciesInfo *speciesInfo = &gSpeciesInfo[GetDomeTrainerSpecies(seed, i)];

        points += GetMonPoints(seed, i, opponentSeed, POINTS_MATCH);
        points += (speciesInfo->baseHP + speciesInfo->baseAttack + speciesInfo->baseDefense
                 + speciesInfo->baseSpeed + speciesInfo->baseSpAttack + speciesInfo->baseSpDefense) / 10;
    }
    return points;
}

// 0 or 1. Tucker always wins
static u8 ChooseMatchWinner(const u8 *seeds)
{
    s16 points[2];

    if (TRAINERS[seeds[0]].trainerId == TRAINER_FRONTIER_BRAIN)
        return 0;
    if (TRAINERS[seeds[1]].trainerId == TRAINER_FRONTIER_BRAIN)
        return 1;

    points[0] = GetMatchPoints(seeds[0], seeds[1]);
    points[1] = GetMatchPoints(seeds[1], seeds[0]);
    if (points[0] == points[1])
        return seeds[1] > seeds[0];
    return points[1] > points[0];
}

static u16 GetWinningMoveScore(u16 move, u8 loser)
{
    s32 i;
    u16 score = 0;
    u16 power = gBattleMoves[move].power;

    if (move == MOVE_NONE)
        return 0;
    if (power == 0)
        power = 40; // Moves without damage can also decide a battle
    else if (power == 1)
        power = 60; // The power depends on something else
    else if (move == MOVE_SELF_DESTRUCT || move == MOVE_EXPLOSION)
        power /= 2;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        u16 species = GetDomeTrainerSpecies(loser, i);
        u8 ability = gSpeciesInfo[species].abilities[0];
        u8 result;

        if (gSpeciesInfo[species].abilities[1] != ABILITY_NONE && Random() & 1)
            ability = gSpeciesInfo[species].abilities[1];

        result = AI_TypeCalc(move, species, ability);
        if (result & MOVE_RESULT_NO_EFFECT)
            continue;
        switch (result & (MOVE_RESULT_SUPER_EFFECTIVE | MOVE_RESULT_NOT_VERY_EFFECTIVE))
        {
        case MOVE_RESULT_SUPER_EFFECTIVE:
            score += power * 2;
            break;
        case MOVE_RESULT_NOT_VERY_EFFECTIVE:
            score += power / 2;
            break;
        default:
            score += power;
            break;
        }
    }
    return score;
}

// Whether that move already won an earlier match for the trainer
static bool8 IsMoveAlreadyDecisive(u8 seed, u16 move, u8 round)
{
    s32 i;

    for (i = DOME_ROUND1; i < round; i++)
    {
        if (FRONTIER->domeWinningMoves[GetOpponentSeed(seed, i)] == move)
            return TRUE;
    }
    return FALSE;
}

static u16 ChooseWinningMove(u8 winner, u8 loser, u8 round)
{
    s32 i;
    u16 bestMove = MOVE_NONE, bestNewMove = MOVE_NONE;
    u16 bestScore = 0, bestNewScore = 0;

    for (i = 0; i < MOVES_PER_TEAM; i++)
    {
        u16 move = GetDomeTrainerMove(winner, i / MAX_MON_MOVES, i % MAX_MON_MOVES);
        u16 score = GetWinningMoveScore(move, loser);

        if (score > bestScore)
        {
            bestScore = score;
            bestMove = move;
        }
        if (score > bestNewScore && !IsMoveAlreadyDecisive(winner, move, round))
        {
            bestNewScore = score;
            bestNewMove = move;
        }
    }
    return bestNewMove != MOVE_NONE ? bestNewMove : bestMove;
}

static void EliminateTrainer(u8 seed, u8 round, u16 winningMove)
{
    TRAINERS[seed].isEliminated = TRUE;
    TRAINERS[seed].eliminatedAt = round;
    FRONTIER->domeWinningMoves[seed] = winningMove;
}

// All of a round but the player's
static void DecideOtherMatches(u8 round)
{
    u8 match;
    u8 seeds[2];

    for (match = GetFirstDomeMatchOfRound(round); match < GetFirstDomeMatchOfRound(round + 1); match++)
    {
        u8 winner;

        GetDomeMatchSeeds(match, seeds);
        if (seeds[0] == DOME_NO_SEED || seeds[1] == DOME_NO_SEED)
            continue;
        if (seeds[0] == GetDomePlayerSeed() || seeds[1] == GetDomePlayerSeed())
            continue;
        winner = ChooseMatchWinner(seeds);
        EliminateTrainer(seeds[winner ^ 1], round, ChooseWinningMove(seeds[winner], seeds[winner ^ 1], round));
    }
}

static void SetAttempted(void)
{
    FRONTIER->domeAttemptedFlags |= 1 << VarGet(VAR_FRONTIER_BATTLE_MODE);
}

static void LoseTournament(u16 winningMove, bool8 forfeited)
{
    s32 i;
    u8 playerSeed = GetDomePlayerSeed();
    u8 round = FRONTIER->curChallengeBattleNum;

    EliminateTrainer(playerSeed, round, winningMove);
    TRAINERS[playerSeed].forfeited = forfeited;
    for (i = round; i < DOME_ROUNDS_COUNT; i++)
        DecideOtherMatches(i);
    SetAttempted();
}

// After the player's match, before adding it to the battles won. Expects a DOME_PLAYER_* in
// gSpecialVar_0x8005
void ResolveDomeRound(void)
{
    u8 round = FRONTIER->curChallengeBattleNum;

    switch (gSpecialVar_0x8005)
    {
    case DOME_PLAYER_WON:
        EliminateTrainer(GetOpponentSeed(GetDomePlayerSeed(), round), round, gBattleResults.lastUsedMovePlayer);
        DecideOtherMatches(round);
        if (round == DOME_FINAL)
            SetAttempted();
        break;
    case DOME_PLAYER_LOST:
        LoseTournament(gBattleResults.lastUsedMoveOpponent, FALSE);
        break;
    case DOME_PLAYER_RETIRED:
        LoseTournament(MOVE_NONE, TRUE);
        break;
    }
}

// The game was turned off in the middle of a challenge. If that was after a rest, the tournament
// that was saved goes on without the player. If not, what was saved is the results of the last one.
void DisqualifyFromDomeTournament(void)
{
    if (!IsTournamentOver())
        LoseTournament(MOVE_NONE, TRUE);
    SetAttempted();
}

// Makes up the last tournament before the player's first one, for the results in the lobby
void InitDomeResults(void)
{
    s32 i;

    if (FRONTIER->domeBattleMode != 0)
        return;

    FRONTIER->domeBattleMode = FRONTIER_MODE_SINGLES + 1;
    ClearTrainers();
    for (i = 0; i < DOME_TRAINERS_COUNT; i++)
    {
        u16 trainerId;

        do
        {
            trainerId = Random() % PAST_TRAINERS_RANGE;
        } while (GetSeedOfTrainer(trainerId) != DOME_NO_SEED);
        TRAINERS[i].trainerId = trainerId;
        ChooseTrainerMons(i);
    }
    SortTrainersByScore();
    for (i = 0; i < DOME_ROUNDS_COUNT; i++)
        DecideOtherMatches(i);
}

// The player's battle

u16 GetDomePlayerOpponentId(void)
{
    return TRAINERS[GetOpponentSeed(GetDomePlayerSeed(), FRONTIER->curChallengeBattleNum)].trainerId;
}

// Orders the opponent's Pokémon by how good their moves are against the three that the player
// entered. They don't know which two the player chose. The higher their AI level, the more likely
// that they choose the best two and not the worst. Tucker always does.
static void ChooseOpponentMons(u8 seed, u8 *order)
{
    s32 i, j;
    u8 temp;
    s16 points[FRONTIER_PARTY_SIZE];
    u8 playerSeed = GetDomePlayerSeed();
    u8 pointsType = Random() % 10 <= GetFrontierAiLevel() ? POINTS_MOST_EFFECTIVE : POINTS_LEAST_EFFECTIVE;

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
    {
        order[i] = i;
        points[i] = GetMonPoints(seed, i, playerSeed, pointsType);
    }
    // Ties are decided at random
    for (i = FRONTIER_PARTY_SIZE - 1; i > 0; i--)
    {
        j = Random() % (i + 1);
        SWAP(order[i], order[j], temp);
    }
    for (i = 0; i < FRONTIER_PARTY_SIZE - 1; i++)
    {
        for (j = FRONTIER_PARTY_SIZE - 1; j > i; j--)
        {
            if (points[order[j]] > points[order[j - 1]])
                SWAP(order[j], order[j - 1], temp);
        }
    }
    // Which of the two comes out first is random too
    if (Random() & 1)
        SWAP(order[0], order[1], temp);
}

void FillDomeOpponentParty(void)
{
    s32 i;
    u8 order[FRONTIER_PARTY_SIZE];
    u16 trainerId = gTrainerBattleOpponent_A;
    u8 seed = GetSeedOfTrainer(trainerId);
    u32 otId = Random32();
    struct Pokemon *mons = Alloc(sizeof(struct Pokemon) * FRONTIER_PARTY_SIZE);

    if (trainerId == TRAINER_FRONTIER_BRAIN)
    {
        CreateFrontierBrainPokemon();
    }
    else
    {
        for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
            CreateFacilityMon(&gEnemyParty[i], &gBattleFrontierMons[FRONTIER->domeMonIds[seed][i]], GetFrontierTrainerFixedIvs(trainerId), otId);
    }

    for (i = 0; i < FRONTIER_PARTY_SIZE; i++)
        mons[i] = gEnemyParty[i];
    ZeroEnemyPartyMons();
    ChooseOpponentMons(seed, order);
    for (i = 0; i < DOME_BATTLE_PARTY_SIZE; i++)
        gEnemyParty[i] = mons[order[i]];
    Free(mons);
}

// The two chosen in the party menu, which stay alone in the party until the battle is over
void SaveDomeSelectedMons(void)
{
    s32 i;

    for (i = 0; i < DOME_BATTLE_PARTY_SIZE; i++)
        FRONTIER->domeSelectedMons[i] = gSelectedOrderFromParty[i];
}

void GetDomeReputation(void)
{
    u8 battleMode = VarGet(VAR_FRONTIER_BATTLE_MODE);

    if (GetFrontierWinStreak() != 0)
        gSpecialVar_Result = DOME_REPUTATION_CHAMPION;
    else if (FRONTIER->recordWinStreaks[FRONTIER_FACILITY_DOME][battleMode] != 0)
        gSpecialVar_Result = DOME_REPUTATION_FORMER_CHAMPION;
    else if ((FRONTIER->domeAttemptedFlags >> battleMode) & 1)
        gSpecialVar_Result = DOME_REPUTATION_NEVER_WON;
    else
        gSpecialVar_Result = DOME_REPUTATION_NEW;
}

// For draws
void IsDomePlayerSeededHigher(void)
{
    gSpecialVar_Result = GetDomePlayerSeed() < GetSeedOfTrainer(gTrainerBattleOpponent_A);
}

void BufferDomeRoundName(void)
{
    StringCopy(gStringVar2, sRoundNames[FRONTIER->curChallengeBattleNum]);
}

void BufferDomeChampionName(void)
{
    CopyDomeTrainerName(gStringVar1, GetSeedInRound(0, DOME_ROUNDS_COUNT));
}
