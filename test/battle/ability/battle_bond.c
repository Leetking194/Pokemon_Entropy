#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_stat_change.h"
#include "battle_set_effect.h"
#include "constants/battle_info.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"

u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label);
bool32 SampleScrolledEffect(enum BattlerId battler, enum BattleInfoLabels label);

ASSUMPTIONS
{
    ASSUME(GetMoveCategory(MOVE_WATER_GUN) != DAMAGE_CATEGORY_STATUS);
}

// Legacy Battle Bond also transforms after an allied knockout.
SINGLE_BATTLE_TEST("Battle Bond transforms player's Greninja - Singles")
{
    u32 monsCountPlayer, monsCountOpponent;

    PARAMETRIZE { monsCountPlayer = 1; monsCountOpponent = 1; }
    PARAMETRIZE { monsCountPlayer = 1; monsCountOpponent = 2; }
    PARAMETRIZE { monsCountPlayer = 2; monsCountOpponent = 1; }
    PARAMETRIZE { monsCountPlayer = 2; monsCountOpponent = 2; }

    GIVEN {
        WITH_CONFIG(B_BATTLE_BOND, GEN_8);
        PLAYER(SPECIES_GRENINJA_BATTLE_BOND);
        if (monsCountPlayer == 2) {
            PLAYER(SPECIES_WOBBUFFET);
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        if (monsCountOpponent == 2) {
            OPPONENT(SPECIES_WOBBUFFET);
        }
    } WHEN {
        if (monsCountOpponent == 2) {
            TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
        } else {
            TURN { MOVE(player, MOVE_WATER_GUN); }
        }

    } SCENE {
        HP_BAR(opponent);
        MESSAGE("The opposing Wobbuffet fainted!");
        if (monsCountOpponent != 1) {
            ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
            MESSAGE("Greninja became fully charged due to its bond with its trainer!");
            MESSAGE("Greninja became Ash-Greninja!");
        } else {
            NONE_OF {
                ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
                MESSAGE("Greninja became fully charged due to its bond with its trainer!");
            }
        }
    } FINALLY {
        if (monsCountOpponent != 1) {
            EXPECT(player->species == SPECIES_GRENINJA_ASH);
            EXPECT_EQ(player->attack, 295);
            EXPECT_EQ(player->spAttack, 311);
            EXPECT_EQ(player->speed, 269);
        } else {
            EXPECT(player->species == SPECIES_GRENINJA_BATTLE_BOND);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Bond transforms opponent's Greninja - Singles")
{
    u32 monsCountPlayer, monsCountOpponent;

    PARAMETRIZE { monsCountPlayer = 1; monsCountOpponent = 1; }
    PARAMETRIZE { monsCountPlayer = 1; monsCountOpponent = 2; }
    PARAMETRIZE { monsCountPlayer = 2; monsCountOpponent = 1; }
    PARAMETRIZE { monsCountPlayer = 2; monsCountOpponent = 2; }

    GIVEN {
        WITH_CONFIG(B_BATTLE_BOND, GEN_8);
        OPPONENT(SPECIES_GRENINJA_BATTLE_BOND);
        if (monsCountOpponent == 2) {
            OPPONENT(SPECIES_WOBBUFFET);
        }
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        if (monsCountPlayer == 2) {
            PLAYER(SPECIES_WOBBUFFET);
        }
    } WHEN {
        if (monsCountPlayer == 2) {
            TURN { MOVE(opponent, MOVE_WATER_GUN); SEND_OUT(player, 1); }
        } else {
            TURN { MOVE(opponent, MOVE_WATER_GUN); }
        }

    } SCENE {
        HP_BAR(player);
        MESSAGE("Wobbuffet fainted!");
        if (monsCountPlayer != 1) {
            ABILITY_POPUP(opponent, ABILITY_BATTLE_BOND);
            MESSAGE("The opposing Greninja became fully charged due to its bond with its trainer!");
            MESSAGE("The opposing Greninja became Ash-Greninja!");
        } else {
            NONE_OF {
                ABILITY_POPUP(opponent, ABILITY_BATTLE_BOND);
                MESSAGE("The opposing Greninja became fully charged due to its bond with its trainer!");
            }
        }
    } FINALLY {
        if (monsCountPlayer != 1) {
            EXPECT(opponent->species == SPECIES_GRENINJA_ASH);
        } else {
            EXPECT(opponent->species == SPECIES_GRENINJA_BATTLE_BOND);
        }
    }
}

DOUBLE_BATTLE_TEST("Battle Bond transforms player's Greninja when fainting its Ally")
{
    u32 monsCountPlayer, monsCountOpponent;

    PARAMETRIZE { monsCountPlayer = 2; monsCountOpponent = 2; }
    PARAMETRIZE { monsCountPlayer = 2; monsCountOpponent = 3; }
    PARAMETRIZE { monsCountPlayer = 3; monsCountOpponent = 2; }
    PARAMETRIZE { monsCountPlayer = 3; monsCountOpponent = 3; }

    GIVEN {
        WITH_CONFIG(B_BATTLE_BOND, GEN_8);
        PLAYER(SPECIES_GRENINJA_BATTLE_BOND);
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        if (monsCountPlayer == 3) {
            PLAYER(SPECIES_WOBBUFFET);
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
        if (monsCountOpponent == 3) {
            OPPONENT(SPECIES_WOBBUFFET);
        }
    } WHEN {
        if (monsCountPlayer == 3) {
            TURN { MOVE(playerLeft, MOVE_WATER_GUN, target:playerRight); SEND_OUT(playerRight, 2); }
        } else {
            TURN { MOVE(playerLeft, MOVE_WATER_GUN, target:playerRight); }
        }

    } SCENE {
        HP_BAR(playerRight);
        MESSAGE("Wobbuffet fainted!");
        ABILITY_POPUP(playerLeft, ABILITY_BATTLE_BOND);
        MESSAGE("Greninja became fully charged due to its bond with its trainer!");
        MESSAGE("Greninja became Ash-Greninja!");
    } FINALLY {
        EXPECT(playerLeft->species == SPECIES_GRENINJA_ASH);
    }
}

SINGLE_BATTLE_TEST("Battle Bond increases Atk, SpAtk and Speed by 1 stage (Gen9+)")
{
    GIVEN {
        WITH_CONFIG(B_BATTLE_BOND, GEN_9);
        PLAYER(SPECIES_GRENINJA_BATTLE_BOND) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
    } SCENE {
        HP_BAR(opponent);
        MESSAGE("The opposing Wobbuffet fainted!");
        ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT(player->species != SPECIES_GRENINJA_ASH);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Battle Bond increases a Stat even if only one can be increased (Gen9+)")
{
    GIVEN {
        WITH_CONFIG(B_BATTLE_BOND, GEN_9);
        PLAYER(SPECIES_GRENINJA_BATTLE_BOND) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_DRAGON_DANCE); }
        TURN { MOVE(player, MOVE_DRAGON_DANCE); }
        TURN { MOVE(player, MOVE_DRAGON_DANCE); }
        TURN { MOVE(player, MOVE_DRAGON_DANCE); }
        TURN { MOVE(player, MOVE_DRAGON_DANCE); }
        TURN { MOVE(player, MOVE_DRAGON_DANCE); }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
    } SCENE {
        HP_BAR(opponent);
        MESSAGE("The opposing Wobbuffet fainted!");
        ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT(player->species != SPECIES_GRENINJA_ASH);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 6);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 6);
    }
}

#if B_BATTLE_BOND >= GEN_9
SINGLE_BATTLE_TEST("Battle Bond credits a damaging move once per entry even after stage resets")
{
    enum Move move = MOVE_NONE;
    bool32 leave, haze;
    PARAMETRIZE { move = MOVE_QUICK_ATTACK; leave = FALSE; haze = TRUE; }
    PARAMETRIZE { move = MOVE_DOUBLE_KICK; leave = FALSE; haze = FALSE; }
    PARAMETRIZE { move = MOVE_WATER_GUN; leave = TRUE; haze = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        PLAYER(SPECIES_CHANSEY);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move); SEND_OUT(opponent, 1); }
        TURN { MOVE(opponent, haze ? MOVE_HAZE : MOVE_CLEAR_SMOG); }
        if (leave) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 2); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        if (leave)
            ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + leave);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + leave);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + leave);
        EXPECT_EQ(gBattleStruct->battleBond[0], BOND_PUBLIC | BOND_SPENT);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), 1);
    }
}

SINGLE_BATTLE_TEST("Battle Bond stays available at three caps and can activate after Haze")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        for (u32 i = 0; i < 3; i++)
            TURN { MOVE(player, MOVE_SHELL_SMASH); }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
        TURN { MOVE(opponent, MOVE_HAZE); }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 2); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HAZE, opponent);
        ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

DOUBLE_BATTLE_TEST("Battle Bond credits a spread KO once and ignores ally-only and partner KOs")
{
    enum Move move = MOVE_NONE;
    PARAMETRIZE { move = MOVE_EARTHQUAKE; }
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); Speed(100); }
        PLAYER(SPECIES_ABRA) { HP(1); Speed(200); }
        OPPONENT(SPECIES_ABRA) { HP(1); Speed(50); }
        OPPONENT(SPECIES_ABRA) { HP(1); Speed(50); }
        OPPONENT(SPECIES_ABRA) { Speed(50); }
    } WHEN {
        if (move == MOVE_EARTHQUAKE) {
            TURN { MOVE(playerLeft, move); SEND_OUT(opponentLeft, 2); }
        } else {
            TURN { MOVE(playerRight, move, target: opponentLeft); MOVE(playerLeft, move, target: playerRight); SEND_OUT(opponentLeft, 2); }
        }
    } THEN {
        EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + (move == MOVE_EARTHQUAKE));
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), move == MOVE_EARTHQUAKE);
    }
}

SINGLE_BATTLE_TEST("Battle Bond credits delayed KOs to the present original party member at impact")
{
    enum Move move = MOVE_NONE;
    enum { STAY, ABSENT, RETURNED, FAINTED, GAS, ACQUIRE, TERMINAL, SPENT, CAPPED };
    u32 mode = 0;
    for (u32 i = 0; i <= CAPPED; i++)
        PARAMETRIZE { mode = i; move = i % 2 ? MOVE_DOOM_DESIRE : MOVE_FUTURE_SIGHT; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(mode == ACQUIRE ? ABILITY_SYNCHRONIZE : ABILITY_BATTLE_BOND); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW) { HP(1); Ability(mode == GAS ? ABILITY_NEUTRALIZING_GAS : ABILITY_BATTLE_BOND); }
        if (mode != TERMINAL)
            OPPONENT(SPECIES_MEW) { HP(1); }
        if (mode == SPENT)
            OPPONENT(SPECIES_MEW);
    } WHEN {
        if (mode == CAPPED) {
            for (u32 i = 0; i < 3; i++)
                TURN { MOVE(player, MOVE_SHELL_SMASH); }
        }
        if (mode == SPENT)
            TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
        TURN { MOVE(player, move); }
        if (mode == ABSENT || mode == RETURNED) {
            TURN { SWITCH(player, 1); }
        } else if (mode == FAINTED) {
            TURN { MOVE(player, MOVE_MEMENTO); SEND_OUT(player, 1); }
        } else if (mode == ACQUIRE) {
            TURN { MOVE(player, MOVE_ROLE_PLAY); }
        } else {
            TURN {}
        }
        TURN {
            if (mode == RETURNED)
                SWITCH(player, 0);
            if (mode != TERMINAL)
                SEND_OUT(opponent, mode == SPENT ? 2 : 1);
        }
    } SCENE {
        if (mode == SPENT)
            ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        HP_BAR(opponent);
        if (mode == STAY || mode == RETURNED || mode == ACQUIRE)
            ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        if (mode != TERMINAL)
            EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), mode == STAY || mode == RETURNED || mode == ACQUIRE || mode == SPENT);
    }
}

SINGLE_BATTLE_TEST("Battle Bond is silent on the last KO, indirect deaths and lethal retaliation")
{
    enum { FINAL, POISON, SEED, SAND, RECOIL, SURVIVE, DESTINY, CONTACT, HELMET, FOE_RECOIL, BURN, HAZARD };
    u32 mode = 0;
    for (u32 i = 0; i <= HAZARD; i++)
        PARAMETRIZE { mode = i; }
    GIVEN {
        PLAYER(SPECIES_MEW) {
            Ability(ABILITY_BATTLE_BOND);
            Speed(100);
            if (mode == RECOIL) HP(1);
            if (mode == HELMET) Item(ITEM_ROCKY_HELMET);
        }
        PLAYER(SPECIES_MEW) { Speed(100); }
        OPPONENT(SPECIES_MEW) {
            Speed(200);
            HP(1);
            if (mode == POISON) Status1(STATUS1_POISON);
            if (mode == BURN) Status1(STATUS1_BURN);
        }
        if (mode != FINAL)
            OPPONENT(SPECIES_MEW) { Speed(50); }
    } WHEN {
        TURN {
            if (mode == DESTINY)
                MOVE(opponent, MOVE_DESTINY_BOND);
            if (mode == SEED)
                MOVE(player, MOVE_LEECH_SEED);
            else if (mode == SAND)
                MOVE(player, MOVE_SANDSTORM);
            else if (mode == RECOIL || mode == SURVIVE)
                MOVE(player, MOVE_DOUBLE_EDGE);
            else if (mode == HELMET)
                MOVE(opponent, MOVE_TACKLE);
            else if (mode == FOE_RECOIL)
                MOVE(opponent, MOVE_DOUBLE_EDGE);
            else if (mode == FINAL || mode == DESTINY)
                MOVE(player, MOVE_WATER_GUN);
            else if (mode == HAZARD)
                MOVE(player, MOVE_SPIKES);
            else if (mode == CONTACT)
                MOVE(player, MOVE_SPIKY_SHIELD);
            if (mode == CONTACT)
                MOVE(opponent, MOVE_TACKLE);
            if (mode != FINAL && mode != HAZARD)
                SEND_OUT(opponent, 1);
            if (mode == DESTINY || mode == RECOIL)
                SEND_OUT(player, 1);
        }
        if (mode == HAZARD) {
            TURN { SWITCH(opponent, 1); }
            TURN { SWITCH(opponent, 0); SEND_OUT(opponent, 1); }
        }
    } SCENE {
        if (mode == SURVIVE)
            ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        if (mode != FINAL)
            EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), mode == SURVIVE);
    }
}

SINGLE_BATTLE_TEST("Battle Bond does not claim a nonlethal hit followed by poison")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); Level(50); }
        OPPONENT(SPECIES_MEW) { HP(51); MaxHP(200); Status1(STATUS1_POISON); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_SEISMIC_TOSS); SEND_OUT(opponent, 1); }
    } SCENE {
        HP_BAR(opponent, damage: 50);
        HP_BAR(opponent, damage: 1);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT_EQ(gBattleStruct->battleBond[0], 0);
    }
}

SINGLE_BATTLE_TEST("Battle Bond credits the executor of Copycat")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); Speed(100); }
        OPPONENT(SPECIES_MEW) { HP(1); Speed(200); }
        OPPONENT(SPECIES_MEW) { Speed(200); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_POUND); MOVE(player, MOVE_COPYCAT); SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Battle Bond does not receive retroactive Gas credit and respects Ability Shield")
{
    bool32 shield;
    PARAMETRIZE { shield = FALSE; }
    PARAMETRIZE { shield = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); Item(shield ? ITEM_ABILITY_SHIELD : ITEM_NONE); }
        OPPONENT(SPECIES_WEEZING) { HP(1); Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 2); }
    } SCENE {
        if (shield)
            ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        if (!shield)
            ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Battle Bond is acquired by Trace, Role Play, Doodle, Skill Swap and Entrainment")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_NONE; }
    PARAMETRIZE { move = MOVE_ROLE_PLAY; }
    PARAMETRIZE { move = MOVE_DOODLE; }
    PARAMETRIZE { move = MOVE_SKILL_SWAP; }
    PARAMETRIZE { move = MOVE_ENTRAINMENT; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(move == MOVE_NONE ? ABILITY_TRACE : ABILITY_SYNCHRONIZE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); HP(1); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        if (move == MOVE_ENTRAINMENT) {
            TURN { MOVE(opponent, move); }
        } else if (move != MOVE_NONE) {
            TURN { MOVE(player, move); }
        }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_BATTLE_BOND);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

DOUBLE_BATTLE_TEST("Battle Bond can be inherited without claiming the donor's knockout")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_RECEIVER; }
    PARAMETRIZE { ability = ABILITY_POWER_OF_ALCHEMY; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ability); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); HP(1); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); }
    } THEN {
        EXPECT_EQ(playerLeft->ability, ABILITY_BATTLE_BOND);
        EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Battle Bond remains spent through suppression, overwrite and reacquisition")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SIMPLE_BEAM; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW) { HP(1); Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
        TURN { MOVE(opponent, move); }
        if (move == MOVE_SIMPLE_BEAM || move == MOVE_WORRY_SEED)
            TURN { MOVE(player, MOVE_ROLE_PLAY); }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 2); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, player);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), 1);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
        if (move == MOVE_GASTRO_ACID)
            EXPECT(player->volatiles.gastroAcid);
        else
            EXPECT_EQ(player->ability, ABILITY_BATTLE_BOND);
    }
}

SINGLE_BATTLE_TEST("Battle Bond yields to contact replacement")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_MUMMY; }
    PARAMETRIZE { ability = ABILITY_LINGERING_AROMA; }
    PARAMETRIZE { ability = ABILITY_WANDERING_SPIRIT; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->ability, ability);
    }
}

SINGLE_BATTLE_TEST("Battle Bond revival and reentry begin another deployment")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Speed(150); HP(1); Ability(ABILITY_BATTLE_BOND); }
        PLAYER(SPECIES_PAWMOT) { Speed(140); }
        OPPONENT(SPECIES_MEW) { Speed(50); HP(1); }
        OPPONENT(SPECIES_MEW) { Speed(50); HP(1); }
        OPPONENT(SPECIES_MEW) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
        TURN { MOVE(opponent, MOVE_QUICK_ATTACK); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 2); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    }
}

SINGLE_BATTLE_TEST("Battle Bond stages pass but history does not")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
        TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 2); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 2);
    }
}

DOUBLE_BATTLE_TEST("Battle Bond history follows Ally Switch then clears for the replacement")
{
    bool32 replace;
    PARAMETRIZE { replace = FALSE; }
    PARAMETRIZE { replace = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { HP(1); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_WATER_GUN, target: playerLeft); }
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); }
        if (replace)
            TURN { SWITCH(opponentRight, 2); }
    } THEN {
        EXPECT_EQ(gBattleStruct->battleBond[1], 0);
        EXPECT_EQ(gBattleStruct->battleBond[3], replace ? 0 : BOND_PUBLIC | BOND_SPENT);
        EXPECT_EQ(SampleBattleInfoEffect(3, INFO_BATTLE_BOND_SPENT), !replace);
    }
}

SINGLE_BATTLE_TEST("Battle Bond Transform and Imposter inherit witnessed history after Haze and ability loss")
{
    bool32 imposter, spent;
    PARAMETRIZE { imposter = FALSE; spent = FALSE; }
    PARAMETRIZE { imposter = TRUE; spent = FALSE; }
    PARAMETRIZE { imposter = FALSE; spent = TRUE; }
    PARAMETRIZE { imposter = TRUE; spent = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { HP(1); }
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); HP(1); Moves(MOVE_WATER_GUN, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        if (spent) {
            TURN { MOVE(opponent, MOVE_WATER_GUN); SEND_OUT(player, 1); }
            TURN { MOVE(player, MOVE_HAZE); }
            TURN { MOVE(player, MOVE_WORRY_SEED); }
        }
        TURN { SWITCH(player, 2); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 0); SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + !spent);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_TRANSFORMED), 1);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_BATTLE_BOND_SPENT), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Bond shared transformation keeps private history private and never copies pending credit")
{
    u32 flags = 0;
    for (u32 i = 0; i < 8; i++)
        PARAMETRIZE { flags = i; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
    } WHEN {
        TURN {}
    } THEN {
        gBattleStruct->battleBond[1] = (flags & 1) ? BOND_SPENT : 0;
        gBattleStruct->battleBond[0] = BOND_KO | BOND_RAISING;
        if (flags & 2)
            gBattleStruct->battleBond[0] |= BOND_SPENT;
        if ((flags & 6) == 6)
            gBattleStruct->battleBond[0] |= BOND_PUBLIC;
        opponent->statStages[STAT_ATK] = MAX_STAT_STAGE;
        TryTransformBattler(1, 0);
        gBattleStruct->battleBond[0] = 0;
        EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(gBattleStruct->battleBond[1] & BOND_SPENT, !!(flags & 3));
        EXPECT_EQ(gBattleStruct->battleBond[1] & (BOND_KO | BOND_RAISING), 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_BATTLE_BOND_SPENT), (flags & 6) == 6);
    }
}

SINGLE_BATTLE_TEST("Battle Bond spent copier keeps history through successful or failed Transform")
{
    bool32 fail;
    PARAMETRIZE { fail = FALSE; }
    PARAMETRIZE { fail = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
        if (fail)
            TURN { MOVE(opponent, MOVE_TRANSFORM); }
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        EXPECT_EQ((bool32)player->volatiles.transformed, !fail);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + fail);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), 1);
        u32 saved = gFieldStatuses;
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM | STATUS_FIELD_MAGIC_ROOM | STATUS_FIELD_WONDER_ROOM
                       | STATUS_FIELD_GRAVITY | STATUS_FIELD_MUDSPORT | STATUS_FIELD_WATERSPORT | STATUS_FIELD_FAIRY_LOCK;
        bool32 visible = SampleScrolledEffect(0, INFO_BATTLE_BOND_SPENT);
        gFieldStatuses = saved;
        EXPECT(visible);
    }
}

SINGLE_BATTLE_TEST("Battle Bond remains spent on Mega retention or loss and works on Mega gain")
{
    u32 mode = 0;
    for (u32 i = 0; i < 3; i++)
        PARAMETRIZE { mode = i; }
    GIVEN {
        PLAYER(SPECIES_AGGRON) {
            Ability(mode == 2 ? ABILITY_STURDY : ABILITY_BATTLE_BOND);
            Item(ITEM_AGGRONITE);
            FormAbility(SPECIES_AGGRON_MEGA, mode == 1 ? ABILITY_FILTER : ABILITY_BATTLE_BOND);
        }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_MEGA); SEND_OUT(opponent, 2); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_AGGRON_MEGA);
        EXPECT_EQ(player->ability, mode == 1 ? ABILITY_FILTER : ABILITY_BATTLE_BOND);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), 1);
    }
}

SINGLE_BATTLE_TEST("Battle Bond credits Max, G-Max, Tera and Z attacks without refreshing on form changes")
{
    u32 mode = 0;
    for (u32 i = 0; i < 5; i++)
        PARAMETRIZE { mode = i; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_BATTLE_BOND);
            FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_BATTLE_BOND);
            if (mode < 2) { DynamaxLevel(10); GigantamaxFactor(mode == 1); }
            Item(mode == 2 ? ITEM_NORMALIUM_Z : ITEM_NONE);
        }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {
            MOVE(player, MOVE_SCRATCH, gimmick: mode < 2 ? GIMMICK_DYNAMAX : mode == 2 ? GIMMICK_Z_MOVE : mode == 3 ? GIMMICK_TERA : GIMMICK_NONE);
            SEND_OUT(opponent, 1);
        }
        if (mode < 2) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: mode == 4 ? GIMMICK_TERA : GIMMICK_NONE); SEND_OUT(opponent, 2); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), 1);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Bond AI scores relevant headroom, spent state, survival and order without changing stages")
{
    bool32 last;
    PARAMETRIZE { last = FALSE; }
    PARAMETRIZE { last = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_MEW) { Speed(120); Moves(MOVE_CELEBRATE); }
        if (!last)
            PLAYER(SPECIES_MEW) { Speed(120); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Speed(100); Ability(ABILITY_BATTLE_BOND); Moves(MOVE_SCRATCH, MOVE_WATER_GUN); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        struct BattlePokemon before = *opponent;
        EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_SCRATCH, TRUE), last ? 0 : 3);
        EXPECT_EQ(memcmp(&before, opponent, sizeof(before)), 0);
        EXPECT_EQ(AI_BattleBondKOValue(1, 1, MOVE_SCRATCH, TRUE), 0);
        EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_EXPLOSION, TRUE), 0);
        EXPECT_EQ(gBattleStruct->battleBond[1], 0);
        EXPECT_EQ(opponent->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
        EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(opponent->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        if (!last) {
            gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
            gFieldTimers.trickRoomTimer = 4;
            EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_SCRATCH, TRUE), 1);
            gFieldStatuses &= ~STATUS_FIELD_TRICK_ROOM;
            gAiLogicData->speedStats[1] = 200;
            EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_SCRATCH, TRUE), 2);
            gAiLogicData->aiPredictionInProgress = TRUE;
            EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_SCRATCH, TRUE), 0);
            gAiLogicData->aiPredictionInProgress = FALSE;
            gBattleStruct->battleBond[1] = BOND_SPENT;
            EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_SCRATCH, TRUE), 0);
            gBattleStruct->battleBond[1] = 0;
            gAiLogicData->abilities[1] = ABILITY_NONE;
            EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_SCRATCH, TRUE), 0);
            gAiLogicData->abilities[1] = ABILITY_BATTLE_BOND;
            opponent->statStages[STAT_ATK] = MAX_STAT_STAGE;
            EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_SCRATCH, TRUE), 1);
            opponent->statStages[STAT_SPATK] = MAX_STAT_STAGE;
            opponent->statStages[STAT_SPEED] = MAX_STAT_STAGE;
            EXPECT_EQ(AI_BattleBondKOValue(1, 0, MOVE_SCRATCH, TRUE), 0);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Battle Bond AI predicts a physical or special knockout within six frames")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    PARAMETRIZE { move = MOVE_SCRATCH; }
    GIVEN {
        AI_FLAGS(AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_MEW) { Speed(50); HP(1); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_MEW) { Speed(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Speed(100); Ability(ABILITY_BATTLE_BOND); Moves(move, MOVE_CELEBRATE); }
    } WHEN {
        TURN { EXPECT_MOVE(opponent, move); SEND_OUT(player, 1); }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_BATTLE_BOND_SPENT), 1);
    }
}

AI_DOUBLE_BATTLE_TEST("Battle Bond AI considers a spread knockout within six frames")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_MEW) { HP(1); Speed(60); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_MEW) { HP(1); Speed(50); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_MEW) { Speed(40); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Speed(100); Ability(ABILITY_BATTLE_BOND); Moves(MOVE_DAZZLING_GLEAM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Speed(80); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { EXPECT_MOVE(opponentLeft, MOVE_DAZZLING_GLEAM); SEND_OUT(playerLeft, 2); }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
        EXPECT_EQ(opponentLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

DOUBLE_BATTLE_TEST("Battle Bond only spends on the holder when observers mirror its boosts")
{
    bool32 herb;
    PARAMETRIZE { herb = FALSE; }
    PARAMETRIZE { herb = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW) { Ability(herb ? ABILITY_SYNCHRONIZE : ABILITY_OPPORTUNIST); Item(herb ? ITEM_MIRROR_HERB : ITEM_NONE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUBSTITUTE); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); }
    } THEN {
        EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(opponentRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
        EXPECT_EQ(gBattleStruct->battleBond[3], 0);
    }
}

DOUBLE_BATTLE_TEST("Battle Bond respects redirection and does not credit ally damage")
{
    bool32 direct;
    PARAMETRIZE { direct = FALSE; }
    PARAMETRIZE { direct = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        PLAYER(SPECIES_MEW) { HP(1); Ability(ABILITY_ROUGH_SKIN); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW) { HP(1); }
    } WHEN {
        if (direct) {
            TURN { MOVE(opponentRight, MOVE_FOLLOW_ME); MOVE(playerLeft, MOVE_WATER_GUN, target: opponentLeft); }
        } else {
            TURN { MOVE(playerLeft, MOVE_WATER_GUN, target: playerRight); }
        }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), direct);
    }
}

SINGLE_BATTLE_TEST("Battle Bond cannot pay out when the holder dies to Rough Skin")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { HP(1); Ability(ABILITY_BATTLE_BOND); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW) { HP(1); Ability(ABILITY_ROUGH_SKIN); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(player, 1); SEND_OUT(opponent, 1); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT_EQ(gBattleStruct->battleBond[0], 0);
    }
}

DOUBLE_BATTLE_TEST("Battle Bond keeps an already spent copier spent after copying a spent donor")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        PLAYER(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW) { HP(1); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentRight); MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
        TURN { MOVE(playerLeft, MOVE_TRANSFORM, target: opponentLeft); }
    } THEN {
        EXPECT_EQ(gBattleStruct->battleBond[0], BOND_SPENT | BOND_PUBLIC);
        EXPECT_EQ(gBattleStruct->battleBond[1], BOND_SPENT | BOND_PUBLIC);
        EXPECT(playerLeft->volatiles.transformed);
    }
}

SINGLE_BATTLE_TEST("Battle Bond loses the ability through Role Play but keeps its public history")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { HP(1); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_WATER_GUN); SEND_OUT(player, 1); }
        TURN { MOVE(opponent, MOVE_ROLE_PLAY); }
        TURN { MOVE(player, MOVE_HAZE); }
    } THEN {
        EXPECT_EQ(opponent->ability, ABILITY_SYNCHRONIZE);
        EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_BATTLE_BOND_SPENT), 1);
    }
}

SINGLE_BATTLE_TEST("Battle Bond credits the lethal second hit through Focus Sash")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_RATTATA) { Level(1); Item(ITEM_FOCUS_SASH); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_DOUBLE_KICK); SEND_OUT(opponent, 1); }
    } SCENE {
        HP_BAR(opponent);
        HP_BAR(opponent);
        ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    }
}

SINGLE_BATTLE_TEST("Battle Bond capped or suppressed deployments do not publish history")
{
    bool32 capped;
    PARAMETRIZE { capped = TRUE; }
    PARAMETRIZE { capped = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        if (capped) {
            for (u32 i = 0; i < 3; i++)
                TURN { MOVE(player, MOVE_SHELL_SMASH); }
        } else {
            TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
        }
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        NOT ABILITY_POPUP(player, ABILITY_BATTLE_BOND);
    } THEN {
        EXPECT_EQ(gBattleStruct->battleBond[0], 0);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_BATTLE_BOND_SPENT), 0);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Bond AI scores only the first eligible KO and keeps its boosts over a refresh switch")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_TRY_TO_FAINT | AI_FLAG_SMART_SWITCHING);
        PLAYER(SPECIES_MEW) { HP(1); Speed(50); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_MEW) { HP(1); Speed(50); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_MEW) { Speed(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); Speed(100); Moves(MOVE_SCRATCH, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); Speed(100); Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN {
            EXPECT_MOVE(opponent, MOVE_SCRATCH);
            SCORE_EQ_VAL(opponent, MOVE_SCRATCH, AI_SCORE_DEFAULT + FAST_KILL + 1);
            SEND_OUT(player, 1);
        }
        TURN {
            EXPECT_MOVE(opponent, MOVE_SCRATCH);
            SCORE_EQ_VAL(opponent, MOVE_SCRATCH, AI_SCORE_DEFAULT + FAST_KILL);
            SEND_OUT(player, 2);
        }
    } THEN {
        EXPECT_EQ(opponent->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Bond AI skips a Gas-suppressed KO even when the Gas source faints")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); HP(1); Speed(50); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_MEW) { Speed(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); Speed(100); Moves(MOVE_WATER_GUN, MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            EXPECT_MOVE(opponent, MOVE_WATER_GUN);
            SCORE_EQ_VAL(opponent, MOVE_WATER_GUN, AI_SCORE_DEFAULT + FAST_KILL);
            SEND_OUT(player, 1);
        }
    } THEN {
        EXPECT_EQ(gBattleStruct->battleBond[1], 0);
    }
}

DOUBLE_BATTLE_TEST("Battle Bond delayed hits follow the original party member through Ally Switch")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_FUTURE_SIGHT; }
    PARAMETRIZE { move = MOVE_DOOM_DESIRE; }
    GIVEN {
        // Keep Celebrate in the same slot for both occupants after Ally Switch.
        PLAYER(SPECIES_ALAKAZAM) { Ability(ABILITY_BATTLE_BOND); Moves(MOVE_CELEBRATE, move, MOVE_ALLY_SWITCH); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); Moves(MOVE_CELEBRATE, move, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(playerLeft, move, target: opponentLeft); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ALLY_SWITCH, playerLeft);
        HP_BAR(opponentLeft);
    } THEN {
        EXPECT_EQ(gBattleMons[2].species, SPECIES_ALAKAZAM);
        EXPECT_EQ(gBattlerPartyIndexes[2], 0);
        EXPECT_EQ(gBattleStruct->battleBond[0], 0);
        EXPECT_EQ(gBattleStruct->battleBond[2], BOND_SPENT | BOND_PUBLIC);
        EXPECT_EQ(playerLeft->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
        EXPECT_EQ(playerRight->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
    }
}

SINGLE_BATTLE_TEST("Battle Bond interrupted queues discard pending credit without erasing deployment history")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_BATTLE_BOND); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        // Exercise the two boundaries directly, without inventing an interrupting move.
        gBattleStruct->battleBond[0] = BOND_RAISING;
        SetStatChange(0, STAT_SPEED, 1);
        ClearStatChangeValues();
        EXPECT_EQ(gBattleStruct->battleBond[0], 0);
        EXPECT_EQ((u32)gSpecialStatuses[0].statStageAmount, 0);
        gBattleStruct->battleBond[0] = BOND_KO | BOND_RAISING;
        gBattleStruct->battleBond[1] = BOND_SPENT | BOND_PUBLIC;
        ClearDamageCalcResults();
        EXPECT_EQ(gBattleStruct->battleBond[0], 0);
        EXPECT_EQ(gBattleStruct->battleBond[1], BOND_SPENT | BOND_PUBLIC);
    }
}
#endif
