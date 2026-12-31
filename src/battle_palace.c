#include "global.h"
#include "battle.h"
#include "battle_ai_script_commands.h"
#include "battle_ai_util.h"
#include "battle_anim.h"
#include "battle_controllers.h"
#include "battle_palace.h"
#include "battle_script_commands.h"
#include "battle_scripts.h"
#include "battle_util.h"
#include "pokemon.h"
#include "random.h"
#include "util.h"
#include "constants/battle_palace.h"
#include "constants/battle_string_ids.h"
#include "constants/moves.h"

// The rules of the Battle Palace: trainers only switch, and the Pokémon choose their own moves.
// A Pokémon's nature decides which kind of move it goes for, and the trainer AI picks the best one
// of that kind, at the same level for both sides. If it knows none, it tries one that it dislikes,
// and half of the time it can't. Some natures act differently once half of the HP is gone.

struct PalaceNature
{
    u8 attack[2]; // Chance of an attacking move, before and after losing half of the HP
    u8 defense[2]; // Of a move that it uses on itself. The rest are moves that trouble the foe
    u8 target;
    u16 pinchStringId;
};

static const struct PalaceNature sPalaceNatures[NUM_NATURES] =
{
    [NATURE_HARDY]   = {{61, 61}, { 7,  7}, PALACE_TARGET_STRONGER, STRINGID_PKMNEAGERFORMORE},
    [NATURE_LONELY]  = {{20, 84}, {25,  8}, PALACE_TARGET_STRONGER, STRINGID_GLINTAPPEARSINEYE},
    [NATURE_BRAVE]   = {{70, 32}, {15, 60}, PALACE_TARGET_WEAKER,   STRINGID_PKMNGETTINGINTOPOSITION},
    [NATURE_ADAMANT] = {{38, 70}, {31, 15}, PALACE_TARGET_STRONGER, STRINGID_GLINTAPPEARSINEYE},
    [NATURE_NAUGHTY] = {{20, 70}, {70, 22}, PALACE_TARGET_WEAKER,   STRINGID_GLINTAPPEARSINEYE},
    [NATURE_BOLD]    = {{30, 32}, {20, 58}, PALACE_TARGET_WEAKER,   STRINGID_PKMNGETTINGINTOPOSITION},
    [NATURE_DOCILE]  = {{56, 56}, {22, 22}, PALACE_TARGET_RANDOM,   STRINGID_PKMNEAGERFORMORE},
    [NATURE_RELAXED] = {{25, 75}, {15, 15}, PALACE_TARGET_STRONGER, STRINGID_GLINTAPPEARSINEYE},
    [NATURE_IMPISH]  = {{69, 28}, { 6, 55}, PALACE_TARGET_STRONGER, STRINGID_PKMNGETTINGINTOPOSITION},
    [NATURE_LAX]     = {{35, 29}, {10,  6}, PALACE_TARGET_STRONGER, STRINGID_PKMNBEGANGROWLINGDEEPLY},
    [NATURE_TIMID]   = {{62, 30}, {10, 20}, PALACE_TARGET_WEAKER,   STRINGID_PKMNBEGANGROWLINGDEEPLY},
    [NATURE_HASTY]   = {{58, 88}, {37,  6}, PALACE_TARGET_WEAKER,   STRINGID_GLINTAPPEARSINEYE},
    [NATURE_SERIOUS] = {{34, 29}, {11, 11}, PALACE_TARGET_WEAKER,   STRINGID_PKMNEAGERFORMORE},
    [NATURE_JOLLY]   = {{35, 35}, { 5, 60}, PALACE_TARGET_STRONGER, STRINGID_PKMNGETTINGINTOPOSITION},
    [NATURE_NAIVE]   = {{56, 56}, {22, 22}, PALACE_TARGET_RANDOM,   STRINGID_PKMNEAGERFORMORE},
    [NATURE_MODEST]  = {{35, 34}, {45, 60}, PALACE_TARGET_WEAKER,   STRINGID_PKMNGETTINGINTOPOSITION},
    [NATURE_MILD]    = {{44, 34}, {50,  6}, PALACE_TARGET_STRONGER, STRINGID_PKMNBEGANGROWLINGDEEPLY},
    [NATURE_QUIET]   = {{56, 56}, {22, 22}, PALACE_TARGET_WEAKER,   STRINGID_PKMNEAGERFORMORE},
    [NATURE_BASHFUL] = {{30, 30}, {58, 58}, PALACE_TARGET_WEAKER,   STRINGID_PKMNEAGERFORMORE},
    [NATURE_RASH]    = {{30, 27}, {13,  6}, PALACE_TARGET_STRONGER, STRINGID_PKMNBEGANGROWLINGDEEPLY},
    [NATURE_CALM]    = {{40, 25}, {50, 62}, PALACE_TARGET_STRONGER, STRINGID_PKMNGETTINGINTOPOSITION},
    [NATURE_GENTLE]  = {{18, 90}, {70,  5}, PALACE_TARGET_STRONGER, STRINGID_GLINTAPPEARSINEYE},
    [NATURE_SASSY]   = {{88, 22}, { 6, 20}, PALACE_TARGET_WEAKER,   STRINGID_PKMNBEGANGROWLINGDEEPLY},
    [NATURE_CAREFUL] = {{42, 42}, {50,  5}, PALACE_TARGET_WEAKER,   STRINGID_PKMNBEGANGROWLINGDEEPLY},
    [NATURE_QUIRKY]  = {{56, 56}, {22, 22}, PALACE_TARGET_STRONGER, STRINGID_PKMNEAGERFORMORE},
};

static const struct PalaceNature *GetPalaceNature(u8 battler)
{
    return &sPalaceNatures[GetNatureFromPersonality(gBattleMons[battler].personality)];
}

static u8 GetMoveGroup(u16 move)
{
    switch (gBattleMoves[move].target)
    {
    case MOVE_TARGET_USER:
        return PALACE_MOVE_GROUP_DEFENSE;
    case MOVE_TARGET_DEPENDS: // Counter, Metronome and so on
    case MOVE_TARGET_OPPONENTS_FIELD:
        return PALACE_MOVE_GROUP_SUPPORT;
    default:
        return gBattleMoves[move].power != 0 ? PALACE_MOVE_GROUP_ATTACK : PALACE_MOVE_GROUP_SUPPORT;
    }
}

// Bits for the slots with a move of the given group that has PP left
static u8 GetSlotsOfGroup(u8 battler, u8 group)
{
    u8 i, slots = 0;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (gBattleMons[battler].moves[i] != MOVE_NONE && gBattleMons[battler].pp[i] != 0
         && GetMoveGroup(gBattleMons[battler].moves[i]) == group)
            slots |= gBitTable[i];
    }
    return slots;
}

static u8 CountSlots(u8 slots)
{
    u8 i, count = 0;

    for (i = 0; i < MAX_MON_MOVES; i++)
        count += (slots >> i) & 1;
    return count;
}

static u8 GetRandomSlot(u8 slots)
{
    u8 i, chosen = Random() % CountSlots(slots);

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if ((slots & gBitTable[i]) && chosen-- == 0)
            break;
    }
    return i;
}

static u8 ChooseMoveGroup(u8 battler)
{
    const struct PalaceNature *nature = GetPalaceNature(battler);
    bool8 inPinch = (gBattleStruct->palacePinchBattlers & gBitTable[battler]) != 0;
    u8 roll = Random() % 100;

    if (roll < nature->attack[inPinch])
        return PALACE_MOVE_GROUP_ATTACK;
    if (roll < nature->attack[inPinch] + nature->defense[inPinch])
        return PALACE_MOVE_GROUP_DEFENSE;
    return PALACE_MOVE_GROUP_SUPPORT;
}

static u8 ChooseTarget(u8 battler)
{
    u8 left = BATTLE_OPPOSITE(GetBattlerSide(battler));
    u8 right = BATTLE_PARTNER(left);

    if (!(gBattleTypeFlags & BATTLE_TYPE_DOUBLE) || gAbsentBattlerFlags & gBitTable[right])
        return left;
    if (gAbsentBattlerFlags & gBitTable[left])
        return right;
    if (gBattleMons[left].hp != gBattleMons[right].hp)
    {
        switch (GetPalaceNature(battler)->target)
        {
        case PALACE_TARGET_STRONGER:
            return gBattleMons[left].hp > gBattleMons[right].hp ? left : right;
        case PALACE_TARGET_WEAKER:
            return gBattleMons[left].hp < gBattleMons[right].hp ? left : right;
        }
    }
    return Random() & 1 ? left : right;
}

// The trainer AI's favorite among the given slots
static u8 ChooseBestSlot(u8 target, u8 slots)
{
    u8 i;

    BattleAI_SetupAIData();
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (!(slots & gBitTable[i]))
            AI_THINKING_STRUCT->score[i] = 0;
    }
    gBattlerTarget = target;
    return BattleAI_ChooseMoveOrAction();
}

// It knows no move that it likes. If it has several of just one kind, it uses one of those
static u8 ChooseDislikedSlot(u8 battler, u8 usableSlots)
{
    u8 group, slots, groupSlots, numLargeGroups = 0;

    slots = usableSlots;
    for (group = 0; group < PALACE_MOVE_GROUP_COUNT; group++)
    {
        groupSlots = GetSlotsOfGroup(battler, group) & usableSlots;
        if (CountSlots(groupSlots) > 1)
        {
            slots = groupSlots;
            numLargeGroups++;
        }
    }
    return GetRandomSlot(numLargeGroups == 1 ? slots : usableSlots);
}

// What happens to a Pokémon that goes for a move that it isn't allowed to use
static const u8 *GetForbiddenMoveScript(u8 battler, u16 move)
{
    if (gDisableStructs[battler].disabledMove == move)
        return BattleScript_PalaceMoveIsDisabled;
    if (gLastMoves[battler] == move && gBattleMons[battler].status2 & STATUS2_TORMENT)
        return BattleScript_PalaceMoveIsTormented;
    if (gDisableStructs[battler].tauntTimer != 0 && gBattleMoves[move].power == 0)
        return BattleScript_PalaceMoveIsTaunted;
    if (GetImprisonedMovesCount(battler, move))
        return BattleScript_PalaceMoveIsImprisoned;
    return BattleScript_PalaceUnableToUseMove; // Choice Band
}

// For the battle controllers. Returns the move's slot, and the target in the upper byte. If the
// Pokémon won't manage to use it, its script waits in palaceFailScripts until its turn comes.
// The battle has already checked that it can use at least one of its moves.
u16 BattlePalace_ChooseMoveAndTarget(void)
{
    u8 battler = gActiveBattler;
    u8 usableSlots = ~CheckMoveLimitations(battler, 0, MOVE_LIMITATIONS_ALL) & ALL_MOVES_MASK;
    u8 likedSlots = GetSlotsOfGroup(battler, ChooseMoveGroup(battler));
    u8 target = ChooseTarget(battler);
    u8 slot, moveTarget;
    u16 move;

    gBattleStruct->palaceFailScripts[battler] = NULL;
    if (likedSlots & usableSlots)
    {
        slot = ChooseBestSlot(target, likedSlots & usableSlots);
    }
    else if (likedSlots != 0)
    {
        slot = GetRandomSlot(likedSlots);
        gBattleStruct->palaceFailScripts[battler] = GetForbiddenMoveScript(battler, gBattleMons[battler].moves[slot]);
    }
    else
    {
        slot = ChooseDislikedSlot(battler, usableSlots);
        if (Random() & 1)
            gBattleStruct->palaceFailScripts[battler] = BattleScript_PalaceUnableToUseMove;
    }

    move = gBattleMons[battler].moves[slot];
    moveTarget = gBattleMoves[move].target;
    if (moveTarget & (MOVE_TARGET_USER | MOVE_TARGET_USER_OR_SELECTED)
     && !(move == MOVE_CURSE && IS_BATTLER_OF_TYPE(battler, TYPE_GHOST)))
        target = battler;
    else if (moveTarget & MOVE_TARGET_BOTH && !(gAbsentBattlerFlags & gBitTable[BATTLE_OPPOSITE(GetBattlerSide(battler))]))
        target = BATTLE_OPPOSITE(GetBattlerSide(battler)); // Hits the left one first
    return slot | (target << 8);
}

// Half of the HP is gone. A Pokémon that sleeps shows it when it wakes up. It lasts until the
// Pokémon leaves the battle, even if it recovers
bool8 BattlePalace_StartsActingInPinch(u8 battler)
{
    if (gBattleStruct->palacePinchBattlers & gBitTable[battler]
     || gBattleMons[battler].hp == 0
     || gBattleMons[battler].hp > gBattleMons[battler].maxHP / 2
     || gBattleMons[battler].status1 & STATUS1_SLEEP)
        return FALSE;

    gBattleStruct->palacePinchBattlers |= gBitTable[battler];
    return TRUE;
}

u16 BattlePalace_GetPinchStringId(u8 battler)
{
    return GetPalaceNature(battler)->pinchStringId;
}

// A Pokémon that can't use its move still sleeps a turn less or may thaw out. Returns TRUE if
// gBattlescriptCurrInstr goes to the script for that. When it wakes up, that script comes back here
bool8 BattlePalace_TryEscapeStatus(u8 battler)
{
    struct BattlePokemon *mon = &gBattleMons[battler];
    u8 turns = mon->ability == ABILITY_EARLY_BIRD ? 2 : 1;

    if (gBattleCommunication[MULTIUSE_STATE] != 0)
        return FALSE;
    gBattleCommunication[MULTIUSE_STATE]++;

    if (mon->status1 & STATUS1_SLEEP)
    {
        if (UproarWakeUpCheck(battler))
        {
            mon->status1 &= ~STATUS1_SLEEP;
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_WOKE_UP_UPROAR;
        }
        else
        {
            if ((mon->status1 & STATUS1_SLEEP) < turns)
                mon->status1 &= ~STATUS1_SLEEP;
            else
                mon->status1 -= turns;
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_WOKE_UP;
        }

        if (mon->status1 & STATUS1_SLEEP)
        {
            gBattlescriptCurrInstr = BattleScript_MoveUsedIsAsleep;
        }
        else
        {
            mon->status2 &= ~STATUS2_NIGHTMARE;
            BattleScriptPushCursor();
            gBattlescriptCurrInstr = BattleScript_MoveUsedWokeUp;
        }
    }
    else if (mon->status1 & STATUS1_FREEZE)
    {
        if (Random() % 5 != 0)
        {
            gBattlescriptCurrInstr = BattleScript_MoveUsedIsFrozen;
        }
        else
        {
            mon->status1 &= ~STATUS1_FREEZE;
            BattleScriptPushCursor();
            gBattlescriptCurrInstr = BattleScript_MoveUsedUnfroze;
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_DEFROSTED;
        }
    }
    else
    {
        return FALSE;
    }

    gActiveBattler = battler;
    BtlController_EmitSetMonData(BUFFER_A, REQUEST_STATUS_BATTLE, 0, sizeof(mon->status1), &mon->status1);
    MarkBattlerForControllerExec(battler);
    return TRUE;
}
