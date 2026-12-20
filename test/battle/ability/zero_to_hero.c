#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Zero to Hero transforms Palafin when it switches out")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        SWITCH_OUT_MESSAGE("Palafin");
        SEND_IN_MESSAGE("Wobbuffet");
        SWITCH_OUT_MESSAGE("Wobbuffet");
        SEND_IN_MESSAGE("Palafin");
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
    } THEN { EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO); }
}

SINGLE_BATTLE_TEST("Zero to Hero can't be suppressed by Neutralizing Gas")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_KOFFING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_NEUTRALIZING_GAS);
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
    } THEN { EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO); }
}

SINGLE_BATTLE_TEST("Zero to Hero transforms both player and opponent")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); SWITCH(opponent, 1); }
        TURN { SWITCH(player, 0); SWITCH(opponent, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
        ABILITY_POPUP(opponent, ABILITY_ZERO_TO_HERO);
        MESSAGE("The opposing Palafin underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
        EXPECT_EQ(opponent->species, SPECIES_PALAFIN_HERO);
        }
}

SINGLE_BATTLE_TEST("Zero to Hero will activate if a switch move is used")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_FLIP_TURN) == EFFECT_HIT_ESCAPE);
        PLAYER(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_FLIP_TURN); SEND_OUT(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_FLIP_TURN, player);
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
    } THEN { EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO); }
}

SINGLE_BATTLE_TEST("Gastro Acid, Worry Seed, and Simple Beam fail if the target has the Ability Zero to Hero")
{
    enum Move move;

    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    PARAMETRIZE { move = MOVE_SIMPLE_BEAM; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_GASTRO_ACID) == EFFECT_GASTRO_ACID);
        ASSUME(GetMoveEffect(MOVE_WORRY_SEED) == EFFECT_OVERWRITE_ABILITY);
        ASSUME(GetMoveEffect(MOVE_SIMPLE_BEAM) == EFFECT_OVERWRITE_ABILITY);
        PLAYER(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        NOT ANIMATION(ANIM_TYPE_MOVE, move, player);
        MESSAGE("But it failed!");
    }
}

SINGLE_BATTLE_TEST("Transform doesn't apply the heroic transformation message when copying Palafin")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_TRANSFORM); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, opponent);
        MESSAGE("The opposing Wobbuffet transformed into Palafin!");
        NOT ABILITY_POPUP(opponent, ABILITY_ZERO_TO_HERO);
    } THEN { EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO); }
}

SINGLE_BATTLE_TEST("Imposter doesn't apply the heroic transformation message when copying Palafin")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); SWITCH(opponent, 1); }
        TURN { SWITCH(player, 0); SWITCH(opponent, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
        ABILITY_POPUP(opponent, ABILITY_IMPOSTER);
        MESSAGE("The opposing Ditto transformed into Palafin!");
        NONE_OF {
            ABILITY_POPUP(opponent, ABILITY_ZERO_TO_HERO);
            MESSAGE("The opposing Ditto underwent a heroic transformation!");
        }
    } THEN { EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO); }
}

SINGLE_BATTLE_TEST("Zero to Hero's message displays correctly after all battlers fainted - Player")
{
    GIVEN {
        ASSUME(IsExplosionMove(MOVE_EXPLOSION));
        PLAYER(SPECIES_PALAFIN_ZERO);
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_FLIP_TURN); SEND_OUT(player, 1); }
        TURN { MOVE(opponent, MOVE_EXPLOSION); SEND_OUT(player, 0); SEND_OUT(opponent, 1); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(opponent, hp: 0);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EXPLOSION, opponent);
        // Everyone faints.
        SEND_IN_MESSAGE("Palafin");
        MESSAGE("2 sent out Wobbuffet!");
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
    }
}

SINGLE_BATTLE_TEST("Zero to Hero's message displays correctly after all battlers fainted - Opponent")
{
    GIVEN {
        ASSUME(IsExplosionMove(MOVE_EXPLOSION));
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_PALAFIN_ZERO);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_FLIP_TURN); SEND_OUT(opponent, 1); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); MOVE(player, MOVE_EXPLOSION); SEND_OUT(player, 1); SEND_OUT(opponent, 0); }
        TURN { MOVE(opponent, MOVE_SCRATCH); MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(player, hp: 0);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EXPLOSION, player);
        // Everyone faints.
        SEND_IN_MESSAGE("Wobbuffet");
        MESSAGE("2 sent out Palafin!");
        ABILITY_POPUP(opponent, ABILITY_ZERO_TO_HERO);
        MESSAGE("The opposing Palafin underwent a heroic transformation!");
    }
}

// Write Trace test and move this one to that file (including every other ability that can't be copied)
SINGLE_BATTLE_TEST("Zero to Hero cannot be copied by Trace")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN_ZERO) { Ability(ABILITY_ZERO_TO_HERO); }
        OPPONENT(SPECIES_RALTS) { Ability(ABILITY_TRACE); }
    } WHEN {
        TURN {}
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(opponent, ABILITY_TRACE);
            MESSAGE("The opposing Ralts Traced Palafin's Zero to Hero!");
        }
    }
}

// Pokemon Entropy: Universal Zero to Hero tests.

SINGLE_BATTLE_TEST("Zero to Hero activates on a non-native Pokemon")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Level(50);
            Nature(NATURE_HARDY);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        SWITCH_OUT_MESSAGE("Duskull");
        SEND_IN_MESSAGE("Wobbuffet");
        SWITCH_OUT_MESSAGE("Wobbuffet");
        SEND_IN_MESSAGE("Duskull");
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero grants correct heroic stats to Duskull")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not boost stats before switching")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->attack, 60);
        EXPECT_EQ(player->defense, 110);
        EXPECT_EQ(player->spAttack, 50);
        EXPECT_EQ(player->spDefense, 110);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not stack after repeated switching")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero preserves permanent party stats")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
    } THEN {
        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);

        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPECIES),
                  SPECIES_DUSKULL);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP), 95);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK), 60);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_DEF), 110);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPATK), 50);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPDEF), 110);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero scales bonuses according to species BST")
{
    enum Species species;
    u32 atkBonus, defBonus, spAtkBonus, spDefBonus;

    PARAMETRIZE {
        species = SPECIES_DUSKULL;
        atkBonus = 90;
        defBonus = 25;
        spAtkBonus = 53;
        spDefBonus = 25;
    }
    PARAMETRIZE {
        species = SPECIES_PIKACHU;
        atkBonus = 85;
        defBonus = 24;
        spAtkBonus = 50;
        spDefBonus = 23;
    }
    PARAMETRIZE {
        species = SPECIES_DUSCLOPS;
        atkBonus = 48;
        defBonus = 13;
        spAtkBonus = 28;
        spDefBonus = 13;
    }
    PARAMETRIZE {
        species = SPECIES_ALAKAZAM;
        atkBonus = 35;
        defBonus = 10;
        spAtkBonus = 20;
        spDefBonus = 10;
    }
    PARAMETRIZE {
        species = SPECIES_CHARIZARD;
        atkBonus = 27;
        defBonus = 8;
        spAtkBonus = 16;
        spDefBonus = 7;
    }
    PARAMETRIZE {
        species = SPECIES_GARCHOMP;
        atkBonus = 14;
        defBonus = 4;
        spAtkBonus = 8;
        spDefBonus = 4;
    }
    PARAMETRIZE {
        species = SPECIES_ARCEUS;
        atkBonus = 6;
        defBonus = 2;
        spAtkBonus = 3;
        spDefBonus = 2;
    }

    GIVEN {
        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
    } THEN {
        EXPECT_EQ(player->species, species);

        EXPECT_EQ(player->attack,
            GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK)
            + atkBonus);

        EXPECT_EQ(player->defense,
            GetMonData(&PLAYER_PARTY[0], MON_DATA_DEF)
            + defBonus);

        EXPECT_EQ(player->spAttack,
            GetMonData(&PLAYER_PARTY[0], MON_DATA_SPATK)
            + spAtkBonus);

        EXPECT_EQ(player->spDefense,
            GetMonData(&PLAYER_PARTY[0], MON_DATA_SPDEF)
            + spDefBonus);

        EXPECT_EQ(player->maxHP,
            GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP));
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not modify Speed")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Level(50);
            Speed(45);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
    } THEN {
        EXPECT_EQ(player->speed, 45);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero grants heroic stats to non-native opponents")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(opponent, 1); }
        TURN { SWITCH(opponent, 0); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_ZERO_TO_HERO);
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_DUSKULL);
        EXPECT_EQ(opponent->maxHP, 95);
        EXPECT_EQ(opponent->attack, 150);
        EXPECT_EQ(opponent->defense, 135);
        EXPECT_EQ(opponent->spAttack, 103);
        EXPECT_EQ(opponent->spDefense, 135);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero tracks activation independently for each Pokemon")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->attack, 60);
        EXPECT_EQ(player->defense, 110);
        EXPECT_EQ(player->spAttack, 50);
        EXPECT_EQ(player->spDefense, 110);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates on non-native Pokemon using U-turn")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_U_TURN); SEND_OUT(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate when U-turn is blocked")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {
            MOVE(opponent, MOVE_PROTECT);
            MOVE(player, MOVE_U_TURN);
        }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->attack, 60);
        EXPECT_EQ(player->defense, 110);
        EXPECT_EQ(player->spAttack, 50);
        EXPECT_EQ(player->spDefense, 110);
        EXPECT(!GetBattlerPartyState(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT))->zeroToHeroTriggered);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate without an available replacement")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_U_TURN); }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->attack, 60);
        EXPECT_EQ(player->defense, 110);
        EXPECT_EQ(player->spAttack, 50);
        EXPECT_EQ(player->spDefense, 110);
        EXPECT(!GetBattlerPartyState(GetBattlerAtPosition(B_POSITION_PLAYER_LEFT))->zeroToHeroTriggered);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero native Palafin activates after Roar")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN_ZERO) {
            Ability(ABILITY_ZERO_TO_HERO);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_ROAR); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        MESSAGE("Wobbuffet was dragged out!");
        SEND_IN_MESSAGE("Palafin");
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates on non-native Pokemon after Roar")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_ROAR); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        MESSAGE("Wobbuffet was dragged out!");
        SEND_IN_MESSAGE("Duskull");
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates when switching Pokemon survives Pursuit")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) {
            Level(5);
        }
    } WHEN {
        TURN {
            SWITCH(player, 1);
            MOVE(opponent, MOVE_PURSUIT);
        }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PURSUIT, opponent);
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT(player->hp > 0);
        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate when Pursuit prevents switching")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Level(50);
            HP(1);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {
            SWITCH(player, 1);
            MOVE(opponent, MOVE_PURSUIT);
            SEND_OUT(player, 1);
        }
    } SCENE {
        SWITCH_OUT_MESSAGE("Duskull");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PURSUIT, opponent);
        HP_BAR(player);
        MESSAGE("Duskull fainted!");
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
        SEND_IN_MESSAGE("Wobbuffet");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_WOBBUFFET);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero heroic stats are not removed by Haze")
{
    GIVEN {
        ASSUME_STAT_CHANGE(MOVE_SWORDS_DANCE, attack: +2);

        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_SWORDS_DANCE); }
        TURN { MOVE(opponent, MOVE_HAZE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SWORDS_DANCE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HAZE, opponent);
        MESSAGE("All stat changes were eliminated!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);

        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);
        EXPECT_EQ(player->speed, 45);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero heroic stats are not removed by Clear Smog")
{
    GIVEN {
        ASSUME_STAT_CHANGE(MOVE_SWORDS_DANCE, attack: +2);

        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_SWORDS_DANCE); }
        TURN { MOVE(opponent, MOVE_CLEAR_SMOG); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SWORDS_DANCE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CLEAR_SMOG, opponent);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT(player->hp > 0);

        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);
        EXPECT_EQ(player->speed, 45);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero heroic stats are not ignored by Unaware", s16 damage)
{
    bool32 heroic;
    bool32 boosted;
    enum Ability ability;

    PARAMETRIZE { heroic = FALSE; boosted = FALSE; ability = ABILITY_UNAWARE; }
    PARAMETRIZE { heroic = FALSE; boosted = TRUE;  ability = ABILITY_UNAWARE; }
    PARAMETRIZE { heroic = TRUE;  boosted = FALSE; ability = ABILITY_UNAWARE; }
    PARAMETRIZE { heroic = TRUE;  boosted = TRUE;  ability = ABILITY_UNAWARE; }
    PARAMETRIZE { heroic = TRUE;  boosted = FALSE; ability = ABILITY_DAMP; }
    PARAMETRIZE { heroic = TRUE;  boosted = TRUE;  ability = ABILITY_DAMP; }

    GIVEN {
        ASSUME_STAT_CHANGE(MOVE_SWORDS_DANCE, attack: +2);
        ASSUME(GetMoveCategory(MOVE_SHADOW_PUNCH) == DAMAGE_CATEGORY_PHYSICAL);

        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_QUAGSIRE) {
            Ability(ability);
            Level(50);
            MaxHP(500);
            HP(500);
            Defense(100);
            Speed(20);
        }
    } WHEN {
        if (heroic)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        if (boosted)
            TURN { MOVE(player, MOVE_SWORDS_DANCE); }

        TURN { MOVE(player, MOVE_SHADOW_PUNCH, criticalHit: FALSE); }
    } SCENE {
        if (heroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }

        if (boosted)
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SWORDS_DANCE, player);

        ANIMATION(ANIM_TYPE_MOVE, MOVE_SHADOW_PUNCH, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        // Unaware ignores ordinary Attack stage boosts.
        EXPECT_EQ(results[0].damage, results[1].damage);
        EXPECT_EQ(results[2].damage, results[3].damage);

        // Unaware does not ignore heroic base stat bonuses.
        EXPECT_GT(results[2].damage, results[0].damage);

        // Unaware does not reduce unboosted heroic damage.
        EXPECT_EQ(results[2].damage, results[4].damage);

        // Swords Dance increases damage without Unaware.
        EXPECT_GT(results[5].damage, results[4].damage);
    }
}

AI_SINGLE_BATTLE_TEST("Zero to Hero heroic stats are recalculated after leveling up")
{
    u32 level;
    bool32 switchAgain;

    PARAMETRIZE { switchAgain = FALSE; }
    PARAMETRIZE { switchAgain = TRUE; }

    GIVEN {
        AI_FLAGS(0);

        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Moves(MOVE_BRICK_BREAK);
        }
        PLAYER(SPECIES_WOBBUFFET);

        OPPONENT(SPECIES_BLISSEY) {
            Level(100);
            HP(1);
            Moves(MOVE_SPLASH);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Moves(MOVE_SPLASH);
        }
    } WHEN {
        TURN {
            SWITCH(player, 1);
            EXPECT_MOVE(opponent, MOVE_SPLASH);
        }
        TURN {
            SWITCH(player, 0);
            EXPECT_MOVE(opponent, MOVE_SPLASH);
        }
                TURN {
            MOVE(player, MOVE_BRICK_BREAK);
            EXPECT_MOVE(opponent, MOVE_SPLASH);
            EXPECT_SEND_OUT(opponent, 1);
        }

        if (switchAgain)
        {
            TURN {
                SWITCH(player, 1);
                EXPECT_MOVE(opponent, MOVE_SPLASH);
            }
            TURN {
                SWITCH(player, 0);
                EXPECT_MOVE(opponent, MOVE_SPLASH);
            }
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BRICK_BREAK, player);
        HP_BAR(opponent, hp: 0);
        EXPERIENCE_BAR(player);
    } THEN {
        level = GetMonData(
            &gParties[B_TRAINER_PLAYER][0],
            MON_DATA_LEVEL
        );

        EXPECT_GT(level, 50);
        EXPECT_EQ(player->level, level);
        EXPECT_EQ(player->species, SPECIES_DUSKULL);

        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);

        // Heroic battle stats.
        EXPECT_EQ(player->attack, (291 * level) / 100 + 5);
        EXPECT_EQ(player->defense, (261 * level) / 100 + 5);
        EXPECT_EQ(player->spAttack, (197 * level) / 100 + 5);
        EXPECT_EQ(player->spDefense, (261 * level) / 100 + 5);

        // Permanent party stats remain unboosted.
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK),
            (111 * level) / 100 + 5
        );
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF),
            (211 * level) / 100 + 5
        );
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPATK),
            (91 * level) / 100 + 5
        );
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPDEF),
            (211 * level) / 100 + 5
        );
    }
}

SINGLE_BATTLE_TEST("Zero to Hero recalculates heroic stats when Mega Evolution retains the ability")
{
    bool32 switchAgain;

    PARAMETRIZE { switchAgain = FALSE; }
    PARAMETRIZE { switchAgain = TRUE; }

    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_CHARIZARDITE_X);
            Nature(NATURE_HARDY);
            Level(50);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA);
        }

        if (switchAgain)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Charizard underwent a heroic transformation!");

        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);

        // Heroic Mega Charizard X stats.
        EXPECT_EQ(player->attack, 161);
        EXPECT_EQ(player->defense, 134);
        EXPECT_EQ(player->spAttack, 156);
        EXPECT_EQ(player->spDefense, 108);

        // Heroic bonuses must not become stat stages.
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero removes heroic stats when Mega Evolution changes the ability")
{
    bool32 switchAgain;

    PARAMETRIZE { switchAgain = FALSE; }
    PARAMETRIZE { switchAgain = TRUE; }

    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_ZERO_TO_HERO);
            FormAbility(SPECIES_CHARIZARD_MEGA_X, ABILITY_TOUGH_CLAWS);
            Item(ITEM_CHARIZARDITE_X);
            Nature(NATURE_HARDY);
            Level(50);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA);
        }

        if (switchAgain)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Charizard underwent a heroic transformation!");

        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
        EXPECT_EQ(player->ability, ABILITY_TOUGH_CLAWS);

        // Losing Zero to Hero clears both transformation flags.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        // Unmodified Mega Charizard X stats.
        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 131);
        EXPECT_EQ(player->spAttack, 150);
        EXPECT_EQ(player->spDefense, 105);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero gained through Mega Evolution requires a fresh switch")
{
    bool32 activateAfterMega;

    PARAMETRIZE { activateAfterMega = FALSE; }
    PARAMETRIZE { activateAfterMega = TRUE; }

    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_BLAZE);
            FormAbility(SPECIES_CHARIZARD_MEGA_X, ABILITY_ZERO_TO_HERO);
            Item(ITEM_CHARIZARDITE_X);
            Nature(NATURE_HARDY);
            Level(50);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        // Switching before gaining Zero to Hero must not count.
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA);
        }

        if (activateAfterMega)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_MEGA_EVOLUTION, player);

        if (activateAfterMega)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Charizard underwent a heroic transformation!");
        }
        else
        {
            NONE_OF {
                ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
                MESSAGE("Charizard underwent a heroic transformation!");
            }
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        if (activateAfterMega)
        {
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 161);
            EXPECT_EQ(player->defense, 134);
            EXPECT_EQ(player->spAttack, 156);
            EXPECT_EQ(player->spDefense, 108);
        }
        else
        {
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 131);
            EXPECT_EQ(player->spAttack, 150);
            EXPECT_EQ(player->spDefense, 105);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero preserves correct stats during and after Dynamax")
{
    bool32 heroic;
    bool32 expire;

    PARAMETRIZE { heroic = FALSE; expire = FALSE; }
    PARAMETRIZE { heroic = FALSE; expire = TRUE; }
    PARAMETRIZE { heroic = TRUE; expire = FALSE; }
    PARAMETRIZE { heroic = TRUE; expire = TRUE; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            Level(50);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            DynamaxLevel(10);
            Speed(45);
            Moves(MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        if (heroic)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX);
        }

        if (expire)
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } SCENE {
        if (heroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
        else
        {
            NONE_OF {
                ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
                MESSAGE("Duskull underwent a heroic transformation!");
            }
        }

        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GUARD, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        if (heroic)
        {
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);

            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
        }
        else
        {
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);

            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
        }

        if (expire)
        {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->hp, 95);
        }
        else
        {
            EXPECT_EQ(player->maxHP, 190);
            EXPECT_EQ(player->hp, 190);
        }

        EXPECT_EQ(player->speed, 45);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates correctly when switching out of Dynamax")
{
    bool32 alreadyHeroic;

    PARAMETRIZE { alreadyHeroic = FALSE; }
    PARAMETRIZE { alreadyHeroic = TRUE; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            Level(50);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            DynamaxLevel(10);
            Speed(45);
            Moves(MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        if (alreadyHeroic)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX);
        }

        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }

    } SCENE {
        if (alreadyHeroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }

        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GUARD, player);

        if (!alreadyHeroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->hp, 95);
        EXPECT_EQ(player->attack, 150);
        EXPECT_EQ(player->defense, 135);
        EXPECT_EQ(player->spAttack, 103);
        EXPECT_EQ(player->spDefense, 135);
        EXPECT_EQ(player->speed, 45);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero preserves correct stats during and after Gigantamax")
{
    bool32 heroic;
    bool32 expire;

    PARAMETRIZE { heroic = FALSE; expire = FALSE; }
    PARAMETRIZE { heroic = FALSE; expire = TRUE; }
    PARAMETRIZE { heroic = TRUE; expire = FALSE; }
    PARAMETRIZE { heroic = TRUE; expire = TRUE; }

    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            Level(50);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            DynamaxLevel(10);
            GigantamaxFactor(TRUE);
            Speed(120);
            Moves(MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        if (heroic)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX);
        }

        if (expire)
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } SCENE {
        if (heroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Charizard underwent a heroic transformation!");
        }
        else
        {
            NONE_OF {
                ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
                MESSAGE("Charizard underwent a heroic transformation!");
            }
        }

        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GUARD, player);

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Charizard underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        if (heroic)
        {
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 131);
            EXPECT_EQ(player->defense, 106);
            EXPECT_EQ(player->spAttack, 145);
            EXPECT_EQ(player->spDefense, 112);
        }
        else
        {
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 104);
            EXPECT_EQ(player->defense, 98);
            EXPECT_EQ(player->spAttack, 129);
            EXPECT_EQ(player->spDefense, 105);
        }

        if (expire)
        {
            EXPECT_EQ(player->species, SPECIES_CHARIZARD);
            EXPECT_EQ(player->maxHP, 153);
            EXPECT_EQ(player->hp, 153);
        }
        else
        {
            EXPECT_EQ(player->species, SPECIES_CHARIZARD_GMAX);
            EXPECT_EQ(player->maxHP, 306);
            EXPECT_EQ(player->hp, 306);
        }

        EXPECT_EQ(player->speed, 120);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates correctly when switching out of Gigantamax")
{
    bool32 alreadyHeroic;

    PARAMETRIZE { alreadyHeroic = FALSE; }
    PARAMETRIZE { alreadyHeroic = TRUE; }

    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            Level(50);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            DynamaxLevel(10);
            GigantamaxFactor(TRUE);
            Speed(120);
            Moves(MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        if (alreadyHeroic)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX);
        }

        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }

    } SCENE {
        if (alreadyHeroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Charizard underwent a heroic transformation!");
        }

        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GUARD, player);

        if (!alreadyHeroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Charizard underwent a heroic transformation!");
        }

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Charizard underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD);
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        EXPECT_EQ(player->maxHP, 153);
        EXPECT_EQ(player->hp, 153);
        EXPECT_EQ(player->attack, 131);
        EXPECT_EQ(player->defense, 106);
        EXPECT_EQ(player->spAttack, 145);
        EXPECT_EQ(player->spDefense, 112);
        EXPECT_EQ(player->speed, 120);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero preserves correct stats and typing during Terastallization")
{
    bool32 heroic;
    bool32 switchAgain;

    PARAMETRIZE { heroic = FALSE; switchAgain = FALSE; }
    PARAMETRIZE { heroic = FALSE; switchAgain = TRUE; }
    PARAMETRIZE { heroic = TRUE; switchAgain = FALSE; }
    PARAMETRIZE { heroic = TRUE; switchAgain = TRUE; }

        GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            TeraType(TYPE_GROUND);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
            Moves(MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        if (heroic)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA);
            MOVE(opponent, MOVE_THUNDERBOLT);
        }

        if (switchAgain)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }

            TURN {
                MOVE(player, MOVE_CELEBRATE);
                MOVE(opponent, MOVE_THUNDERBOLT);
            }
        }
        } SCENE {
        if (heroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }

        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_TERA_ACTIVATE, player);

        MESSAGE("The opposing Wobbuffet used Thunderbolt!");
        MESSAGE("It doesn't affect Duskull…");

        if (switchAgain)
        {
            if (!heroic)
            {
                ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
                MESSAGE("Duskull underwent a heroic transformation!");
            }

            MESSAGE("The opposing Wobbuffet used Thunderbolt!");
            MESSAGE("It doesn't affect Duskull…");
        }

        NONE_OF {
            HP_BAR(player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        if (heroic || switchAgain)
        {
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
        }
        else
        {
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
        }

        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->hp, 95);
        EXPECT_EQ(player->speed, 45);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero preserves correct stats when using an offensive Z-Move")
{
    bool32 heroic;
    bool32 switchAgain;

    PARAMETRIZE { heroic = FALSE; switchAgain = FALSE; }
    PARAMETRIZE { heroic = FALSE; switchAgain = TRUE; }
    PARAMETRIZE { heroic = TRUE; switchAgain = FALSE; }
    PARAMETRIZE { heroic = TRUE; switchAgain = TRUE; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_GHOSTIUM_Z);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
            Moves(MOVE_SHADOW_PUNCH, MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            MaxHP(1000);
            HP(1000);
            Defense(100);
            Speed(20);
        }
    } WHEN {
        if (heroic)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        TURN {
            MOVE(player, MOVE_SHADOW_PUNCH, gimmick: GIMMICK_Z_MOVE);
        }

        if (switchAgain)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } SCENE {
        if (heroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }

        ANIMATION(ANIM_TYPE_MOVE, MOVE_NEVER_ENDING_NIGHTMARE, player);
        HP_BAR(opponent);

        if (!heroic && switchAgain)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        if (heroic || switchAgain)
        {
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
        }
        else
        {
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
        }

        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->hp, 95);
        EXPECT_EQ(player->speed, 45);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero remains independent of status Z-Move stat boosts")
{
    bool32 heroic;
    bool32 switchAgain;

    PARAMETRIZE { heroic = FALSE; switchAgain = FALSE; }
    PARAMETRIZE { heroic = FALSE; switchAgain = TRUE; }
    PARAMETRIZE { heroic = TRUE; switchAgain = FALSE; }
    PARAMETRIZE { heroic = TRUE; switchAgain = TRUE; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_NORMALIUM_Z);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
            Moves(MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Speed(20);
        }
    } WHEN {
        if (heroic)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_Z_MOVE);
        }

        if (switchAgain)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } SCENE {
        if (heroic)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }

        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);

        if (!heroic && switchAgain)
        {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->ability, ABILITY_ZERO_TO_HERO);

        if (heroic || switchAgain)
        {
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
        }
        else
        {
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
        }

        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->hp, 95);
        EXPECT_EQ(player->speed, 45);

        if (switchAgain)
        {
            EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
            EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
            EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
            EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
            EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
        }
        else
        {
            EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 1);
            EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 1);
            EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
            EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE + 1);
            EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + 1);
        }
    }
}

SINGLE_BATTLE_TEST("Zero to Hero native Palafin requires the correct ability to transform")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN) {
            Ability(ABILITY_DAMP);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_PALAFIN);
        EXPECT_EQ(player->ability, ABILITY_DAMP);
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES),
            SPECIES_PALAFIN);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero native Palafin does not transform when Pursuit prevents switching")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN) {
            Ability(ABILITY_ZERO_TO_HERO);
            Level(50);
            HP(1);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {
            SWITCH(player, 1);
            MOVE(opponent, MOVE_PURSUIT);
            SEND_OUT(player, 1);
        }
    } SCENE {
        SWITCH_OUT_MESSAGE("Palafin");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PURSUIT, opponent);
        HP_BAR(player);
        MESSAGE("Palafin fainted!");
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Palafin underwent a heroic transformation!");
        }
        SEND_IN_MESSAGE("Wobbuffet");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_WOBBUFFET);

        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP),
            0);

        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES),
            SPECIES_PALAFIN);

        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero native Palafin uses Zero Form Defense when intercepted by Pursuit", s16 damage)
{
    bool32 hasZeroToHero;

    PARAMETRIZE { hasZeroToHero = FALSE; }
    PARAMETRIZE { hasZeroToHero = TRUE; }

    GIVEN {
        PLAYER(SPECIES_PALAFIN) {
            Ability(hasZeroToHero ? ABILITY_ZERO_TO_HERO : ABILITY_DAMP);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Nature(NATURE_HARDY);
            AttackIV(31);
            Level(50);
        }
    } WHEN {
        TURN {
            SWITCH(player, 1);
            MOVE(opponent, MOVE_PURSUIT, criticalHit: FALSE);
        }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PURSUIT, opponent);
        HP_BAR(player, captureDamage: &results[i].damage);

        if (hasZeroToHero) {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT(player->hp > 0);

        if (hasZeroToHero)
            EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
        else
            EXPECT_EQ(player->species, SPECIES_PALAFIN);
    } FINALLY {
        EXPECT_GT(results[0].damage, 0);
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero native Palafin retains Hero Form Defense on subsequent switches", s16 damage)
{
    bool32 alreadyHeroic;

    PARAMETRIZE { alreadyHeroic = FALSE; }
    PARAMETRIZE { alreadyHeroic = TRUE; }

    GIVEN {
        PLAYER(SPECIES_PALAFIN) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Nature(NATURE_HARDY);
            AttackIV(31);
            Level(50);
        }
    } WHEN {
        if (alreadyHeroic) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }

        TURN {
            SWITCH(player, 1);
            MOVE(opponent, MOVE_PURSUIT, criticalHit: FALSE);
        }

        TURN { SWITCH(player, 0); }
    } SCENE {
        if (alreadyHeroic) {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Palafin underwent a heroic transformation!");
        }

        ANIMATION(ANIM_TYPE_MOVE, MOVE_PURSUIT, opponent);
        HP_BAR(player, captureDamage: &results[i].damage);

        if (!alreadyHeroic) {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Palafin underwent a heroic transformation!");
        }

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
        EXPECT_EQ(player->defense, 117);
        EXPECT(player->hp > 0);
    } FINALLY {
        EXPECT_GT(results[1].damage, 0);
        EXPECT_GT(results[0].damage, results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero preserves ordinary permanent stats after winning a battle")
{
    GIVEN {
    PLAYER(SPECIES_DUSKULL) {
        Ability(ABILITY_ZERO_TO_HERO);
        Nature(NATURE_HARDY);
        HPIV(31);
        AttackIV(31);
        DefenseIV(31);
        SpAttackIV(31);
        SpDefenseIV(31);
        SpeedIV(31);
        Level(50);
        Speed(45);
    }
    PLAYER(SPECIES_WOBBUFFET) {
        Speed(30);
    }
    OPPONENT(SPECIES_WOBBUFFET) {
        HP(1);
        Speed(20);
    }
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN {
            MOVE(player, MOVE_SHADOW_PUNCH);
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SHADOW_PUNCH, player);
        HP_BAR(opponent, hp: 0);
    } THEN {
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_WON);

        EXPECT_EQ(
            GetMonData(&PLAYER_PARTY[0], MON_DATA_SPECIES),
            SPECIES_DUSKULL);

        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_LEVEL), 50);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP), 95);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK), 60);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_DEF), 110);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPATK), 50);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPDEF), 110);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPEED), 45);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero native Palafin reverts to Zero Form after winning a battle")
{
    GIVEN {
        PLAYER(SPECIES_PALAFIN) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(120);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            HP(1);
            Speed(20);
        }
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN {
            MOVE(player, MOVE_AQUA_JET);
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AQUA_JET, player);
        HP_BAR(opponent, hp: 0);
    } THEN {
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_WON);

        EXPECT_EQ(
            GetMonData(&PLAYER_PARTY[0], MON_DATA_SPECIES),
            SPECIES_PALAFIN_ZERO);

        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_LEVEL), 50);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP), 175);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK), 90);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_DEF), 92);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPATK), 73);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPDEF), 82);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPEED), 120);
    }
}

AI_SINGLE_BATTLE_TEST("Zero to Hero preserves ordinary permanent stats after losing a battle")
{
    bool32 heroic;

    PARAMETRIZE { heroic = FALSE; }
    PARAMETRIZE { heroic = TRUE; }

    GIVEN {
        AI_FLAGS(0);

        PLAYER(SPECIES_DUSKULL) {
            Ability(heroic ? ABILITY_ZERO_TO_HERO : ABILITY_DAMP);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
            Moves(MOVE_MEMENTO);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Level(50);
            Speed(30);
            Moves(MOVE_MEMENTO);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Level(50);
            SpAttack(40);
            Speed(20);
            Moves(MOVE_SHADOW_BALL);
        }
    } WHEN {
        TURN {
            SWITCH(player, 1);
            EXPECT_MOVE(opponent, MOVE_SHADOW_BALL);
        }
        TURN {
            SWITCH(player, 0);
            EXPECT_MOVE(opponent, MOVE_SHADOW_BALL);
        }
        TURN {
            MOVE(player, MOVE_MEMENTO);
            EXPECT_MOVE(opponent, MOVE_SHADOW_BALL);
            SEND_OUT(player, 1);
        }
        TURN {
            MOVE(player, MOVE_MEMENTO);
            EXPECT_MOVE(opponent, MOVE_SHADOW_BALL);
        }
    } SCENE {
        if (heroic) {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
        } else {
            NONE_OF {
                ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
                MESSAGE("Duskull underwent a heroic transformation!");
            }
        }

        MESSAGE("Duskull fainted!");
        SEND_IN_MESSAGE("Wobbuffet");
        MESSAGE("Wobbuffet fainted!");
    } THEN {
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_LOST);

        EXPECT_EQ(
            GetMonData(&PLAYER_PARTY[0], MON_DATA_SPECIES),
            SPECIES_DUSKULL);

        // Permanent current HP is intentionally not asserted.
        // The Damp control also exhibits HP restoration
        // following battle defeat.

        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_LEVEL), 50);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP), 95);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK), 60);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_DEF), 110);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPATK), 50);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPDEF), 110);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPEED), 45);
    }
}

AI_SINGLE_BATTLE_TEST("Zero to Hero native Palafin reverts to Zero Form after losing a battle")
{
    bool32 heroic;

    PARAMETRIZE { heroic = FALSE; }
    PARAMETRIZE { heroic = TRUE; }

    GIVEN {
        AI_FLAGS(0);

        PLAYER(SPECIES_PALAFIN) {
            Ability(heroic ? ABILITY_ZERO_TO_HERO : ABILITY_DAMP);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(120);
            Moves(MOVE_MEMENTO);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Level(50);
            Speed(30);
            Moves(MOVE_MEMENTO);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Level(50);
            SpAttack(40);
            Speed(20);
            Moves(MOVE_SHADOW_BALL);
        }
    } WHEN {
        TURN {
            SWITCH(player, 1);
            EXPECT_MOVE(opponent, MOVE_SHADOW_BALL);
        }
        TURN {
            SWITCH(player, 0);
            EXPECT_MOVE(opponent, MOVE_SHADOW_BALL);
        }
        TURN {
            MOVE(player, MOVE_MEMENTO);
            EXPECT_MOVE(opponent, MOVE_SHADOW_BALL);
            SEND_OUT(player, 1);
        }
        TURN {
            MOVE(player, MOVE_MEMENTO);
            EXPECT_MOVE(opponent, MOVE_SHADOW_BALL);
        }
    } SCENE {
        if (heroic) {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Palafin underwent a heroic transformation!");
        } else {
            NONE_OF {
                ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
                MESSAGE("Palafin underwent a heroic transformation!");
            }
        }

        MESSAGE("Palafin fainted!");
        SEND_IN_MESSAGE("Wobbuffet");
        MESSAGE("Wobbuffet fainted!");
    } THEN {
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_LOST);

        EXPECT_EQ(
            GetMonData(&PLAYER_PARTY[0], MON_DATA_SPECIES),
            SPECIES_PALAFIN_ZERO);

        // Current HP validation is deferred under ENG-001.

        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_LEVEL), 50);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP), 175);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK), 90);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_DEF), 92);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPATK), 73);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPDEF), 82);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPEED), 120);
    }
}

WILD_BATTLE_TEST("Zero to Hero preserves ordinary permanent stats after escaping a wild battle")
{
    GIVEN {
        ASSUME(gItemsInfo[ITEM_POKE_TOY].battleUsage == EFFECT_ITEM_ESCAPE);

        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            SWITCH(player, 1);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            USE_ITEM(player, ITEM_POKE_TOY);
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);

        MESSAGE("{PLAY_SE SE_FLEE}You got away safely!\p");
    } THEN {
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES),
            SPECIES_DUSKULL);

        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 50);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP), 95);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_MAX_HP), 95);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK), 60);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF), 110);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPATK), 50);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPDEF), 110);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPEED), 45);
    }
}

WILD_BATTLE_TEST("Zero to Hero native Palafin reverts to Zero Form after escaping a wild battle")
{
    GIVEN {
        ASSUME(gItemsInfo[ITEM_POKE_TOY].battleUsage == EFFECT_ITEM_ESCAPE);

        PLAYER(SPECIES_PALAFIN) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(120);
        }
        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            SWITCH(player, 1);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            USE_ITEM(player, ITEM_POKE_TOY);
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Palafin underwent a heroic transformation!");

        MESSAGE("{PLAY_SE SE_FLEE}You got away safely!\p");
    } THEN {
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES),
            SPECIES_PALAFIN_ZERO);

        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 50);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP), 175);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_MAX_HP), 175);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK), 90);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF), 92);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPATK), 73);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPDEF), 82);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPEED), 120);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates when switching out through Baton Pass")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_BATON_PASS) == EFFECT_BATON_PASS);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_BATON_PASS);
            SEND_OUT(player, 1);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BATON_PASS, player);
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);

        if (native)
            MESSAGE("Palafin underwent a heroic transformation!");
        else
            MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        if (native) {
            EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
            EXPECT_EQ(player->attack, 180);
            EXPECT_EQ(player->defense, 117);
            EXPECT_EQ(player->spAttack, 126);
            EXPECT_EQ(player->spDefense, 107);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->species, SPECIES_DUSKULL);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero heroic stat bonuses are not transferred through Baton Pass")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_BATON_PASS) == EFFECT_BATON_PASS);
        ASSUME_STAT_CHANGE(MOVE_SWORDS_DANCE, attack: +2);

        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
        }

        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(45);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            SWITCH(player, 1);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            MOVE(player, MOVE_SWORDS_DANCE);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            MOVE(player, MOVE_BATON_PASS);
            SEND_OUT(player, 2);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
        MESSAGE("Duskull underwent a heroic transformation!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SWORDS_DANCE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BATON_PASS, player);
        NOT ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(gBattlerPartyIndexes[0], 2);

        // Heroic activation belongs to the original party member.
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][2].zeroToHeroTriggered);

        // The recipient retains its ordinary stats.
        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->attack, 60);
        EXPECT_EQ(player->defense, 110);
        EXPECT_EQ(player->spAttack, 50);
        EXPECT_EQ(player->spDefense, 110);
        EXPECT_EQ(player->speed, 45);

        // Only the ordinary stat-stage boost is transferred.
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates when switching out through Eject Button")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_EJECT_BUTTON) == HOLD_EFFECT_EJECT_BUTTON);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_EJECT_BUTTON);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Level(50);
            Attack(50);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_BITE, criticalHit: FALSE);
            SEND_OUT(player, 1);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BITE, opponent);
        HP_BAR(player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);

        if (native)
            MESSAGE("Palafin is switched out with the Eject Button!");
        else
            MESSAGE("Duskull is switched out with the Eject Button!");

        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);

        if (native)
            MESSAGE("Palafin underwent a heroic transformation!");
        else
            MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT(player->hp > 0);
        EXPECT(player->hp < player->maxHP);
        EXPECT_EQ(player->item, ITEM_NONE);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);

        if (native) {
            EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 180);
            EXPECT_EQ(player->defense, 117);
            EXPECT_EQ(player->spAttack, 126);
            EXPECT_EQ(player->spDefense, 107);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->species, SPECIES_DUSKULL);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate when an Eject Button holder faints")
{
    enum Species species;

    PARAMETRIZE { species = SPECIES_DUSKULL; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_EJECT_BUTTON) == HOLD_EFFECT_EJECT_BUTTON);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_EJECT_BUTTON);
            Level(50);
            HP(1);
            Speed(120);
        }

        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Level(50);
            Attack(50);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_BITE, criticalHit: FALSE);
            SEND_OUT(player, 1);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BITE, opponent);
        HP_BAR(player, hp: 0);

        if (species == SPECIES_PALAFIN_ZERO)
            MESSAGE("Palafin fainted!");
        else
            MESSAGE("Duskull fainted!");

        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Palafin underwent a heroic transformation!");
            MESSAGE("Duskull underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_WOBBUFFET);
        EXPECT_EQ(gBattlerPartyIndexes[0], 1);

        // Fainting must not count as a successful switch-out.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        // The replacement must not inherit heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // The original Pokemon retains its species and unconsumed item.
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES),
            species);

        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM),
            ITEM_EJECT_BUTTON);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate through Eject Button without an available replacement")
{
    enum Species species;
    bool32 native;
    bool32 faintedTeammate;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; faintedTeammate = FALSE; }
    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; faintedTeammate = TRUE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; faintedTeammate = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; faintedTeammate = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_EJECT_BUTTON) == HOLD_EFFECT_EJECT_BUTTON);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_EJECT_BUTTON);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        if (faintedTeammate) {
            PLAYER(SPECIES_WOBBUFFET) {
                Ability(ABILITY_DAMP);
                HP(0);
                Speed(30);
            }
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Level(50);
            Attack(50);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_BITE, criticalHit: FALSE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BITE, opponent);
        HP_BAR(player);

        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull is switched out with the Eject Button!");
            MESSAGE("Palafin is switched out with the Eject Button!");
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT(player->hp > 0);
        EXPECT(player->hp < player->maxHP);

        EXPECT_EQ(player->species, species);
        EXPECT_EQ(player->item, ITEM_EJECT_BUTTON);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);

        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates when switching out through Eject Pack")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_EJECT_PACK) == HOLD_EFFECT_EJECT_PACK);
        ASSUME_STAT_CHANGE(MOVE_CHARM, attack: -2);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_EJECT_PACK);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_CHARM);
            SEND_OUT(player, 1);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CHARM, opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);

        if (native)
            MESSAGE("Palafin is switched out with the Eject Pack!");
        else
            MESSAGE("Duskull is switched out with the Eject Pack!");

        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);

        if (native)
            MESSAGE("Palafin underwent a heroic transformation!");
        else
            MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->item, ITEM_NONE);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);

        if (native) {
            EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 180);
            EXPECT_EQ(player->defense, 117);
            EXPECT_EQ(player->spAttack, 126);
            EXPECT_EQ(player->spDefense, 107);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->species, SPECIES_DUSKULL);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);

        // Switching removes the negative stat stages from Charm.
        // Heroic bonuses remain independent of those stat stages.
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate through Eject Pack without an available replacement")
{
    enum Species species;
    bool32 native;
    bool32 faintedTeammate;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; faintedTeammate = FALSE; }
    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; faintedTeammate = TRUE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; faintedTeammate = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; faintedTeammate = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_EJECT_PACK) == HOLD_EFFECT_EJECT_PACK);
        ASSUME_STAT_CHANGE(MOVE_CHARM, attack: -2);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_EJECT_PACK);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        if (faintedTeammate) {
            PLAYER(SPECIES_WOBBUFFET) {
                Ability(ABILITY_DAMP);
                HP(0);
                Speed(30);
            }
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_CHARM);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CHARM, opponent);

        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull is switched out with the Eject Pack!");
            MESSAGE("Palafin is switched out with the Eject Pack!");
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(player->item, ITEM_EJECT_PACK);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);

        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        // Charm succeeds, but no switch occurs to reset the stat stages.
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 2);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate through Eject Pack when stat reduction is prevented")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_EJECT_PACK) == HOLD_EFFECT_EJECT_PACK);
        ASSUME_STAT_CHANGE(MOVE_CHARM, attack: -2);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_EJECT_PACK);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_PROTECT);
            MOVE(opponent, MOVE_CHARM);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PROTECT, player);

        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull is switched out with the Eject Pack!");
            MESSAGE("Palafin is switched out with the Eject Pack!");
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(player->item, ITEM_EJECT_PACK);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);

        // Neither party member should record heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // Both Pokemon retain their ordinary stats.
        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        // Protect prevents Charm from lowering Attack.
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates when forced out by Red Card")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_RED_CARD) == HOLD_EFFECT_RED_CARD);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Item(ITEM_RED_CARD);
            Level(50);
            MaxHP(500);
            HP(500);
            Defense(100);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_SCRATCH, criticalHit: FALSE);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent);
        ITEM_POPUP(opponent, ITEM_RED_CARD);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, opponent);

        if (native)
            MESSAGE("The opposing Wobbuffet held up its Red Card against Palafin!");
        else
            MESSAGE("The opposing Wobbuffet held up its Red Card against Duskull!");

        MESSAGE("Wynaut was dragged out!");

        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);

        if (native)
            MESSAGE("Palafin underwent a heroic transformation!");
        else
            MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(opponent->item, ITEM_NONE);
        EXPECT(opponent->hp > 0);
        EXPECT(opponent->hp < opponent->maxHP);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);

        if (native) {
            EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 180);
            EXPECT_EQ(player->defense, 117);
            EXPECT_EQ(player->spAttack, 126);
            EXPECT_EQ(player->spDefense, 107);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->species, SPECIES_DUSKULL);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
            EXPECT_EQ(player->speed, 45);
        }

        // The replacement must not inherit heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // The Red Card holder must not inherit heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate through Red Card without an available replacement")
{
    enum Species species;
    bool32 native;
    bool32 faintedTeammate;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; faintedTeammate = FALSE; }
    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; faintedTeammate = TRUE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; faintedTeammate = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; faintedTeammate = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_RED_CARD) == HOLD_EFFECT_RED_CARD);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        if (faintedTeammate) {
            PLAYER(SPECIES_WYNAUT) {
                Ability(ABILITY_DAMP);
                HP(0);
                Speed(30);
            }
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Item(ITEM_RED_CARD);
            Level(50);
            MaxHP(500);
            HP(500);
            Defense(100);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_SCRATCH, criticalHit: FALSE);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent);

        NONE_OF {
            ITEM_POPUP(opponent, ITEM_RED_CARD);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, opponent);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("The opposing Wobbuffet held up its Red Card against Duskull!");
            MESSAGE("The opposing Wobbuffet held up its Red Card against Palafin!");
            MESSAGE("Wynaut was dragged out!");
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(opponent->item, ITEM_RED_CARD);
        EXPECT(opponent->hp > 0);
        EXPECT(opponent->hp < opponent->maxHP);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);

        // No successful switch means no heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        if (faintedTeammate) {
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);
        }

        // The Red Card holder also remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate through Red Card when the item holder faints")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_RED_CARD) == HOLD_EFFECT_RED_CARD);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Item(ITEM_RED_CARD);
            Level(50);
            HP(1);
            Defense(100);
            Speed(20);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(10);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_SCRATCH, criticalHit: FALSE);
            SEND_OUT(opponent, 1);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent, hp: 0);
        MESSAGE("The opposing Wobbuffet fainted!");

        NONE_OF {
            ITEM_POPUP(opponent, ITEM_RED_CARD);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, opponent);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("The opposing Wobbuffet held up its Red Card against Duskull!");
            MESSAGE("The opposing Wobbuffet held up its Red Card against Palafin!");
            MESSAGE("Wynaut was dragged out!");
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 1);

        // The fainted opponent must retain its unconsumed Red Card.
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_HELD_ITEM),
            ITEM_RED_CARD
        );

        // Neither player party member has successfully switched out.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // Neither opponent inherits heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].transformZeroToHero);

        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate for the Red Card holder when the attacker switches out")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_RED_CARD) == HOLD_EFFECT_RED_CARD);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Item(ITEM_RED_CARD);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Level(50);
            Attack(50);
            Speed(20);
        }

        OPPONENT(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(10);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_CELEBRATE);
            MOVE(opponent, MOVE_BITE, criticalHit: FALSE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BITE, opponent);
        HP_BAR(player);
        ITEM_POPUP(player, ITEM_RED_CARD);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);

        if (native)
            MESSAGE("Palafin held up its Red Card against the opposing Wobbuffet!");
        else
            MESSAGE("Duskull held up its Red Card against the opposing Wobbuffet!");

        MESSAGE("The opposing Wynaut was dragged out!");

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            ABILITY_POPUP(opponent, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT(player->hp > 0);
        EXPECT(player->hp < player->maxHP);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(player->item, ITEM_NONE);

        // Only the opposing attacker was switched out.
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 1);
        EXPECT_EQ(opponent->species, SPECIES_WYNAUT);

        // The Red Card holder never left the battlefield.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        // The player's reserve Pokemon remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // Neither opposing Pokemon inherits heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].transformZeroToHero);

        // The Red Card holder retains its ordinary stats.
        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate when Red Card switching is prevented by Ingrain")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_RED_CARD) == HOLD_EFFECT_RED_CARD);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Item(ITEM_RED_CARD);
            Level(50);
            MaxHP(500);
            HP(500);
            Defense(100);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_INGRAIN);
            MOVE(opponent, MOVE_CELEBRATE);
        }
        TURN {
            MOVE(player, MOVE_SCRATCH, criticalHit: FALSE);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_INGRAIN, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent);
        ITEM_POPUP(opponent, ITEM_RED_CARD);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, opponent);

        if (native) {
            MESSAGE("The opposing Wobbuffet held up its Red Card against Palafin!");
            MESSAGE("Palafin is anchored in place with its roots!");
        } else {
            MESSAGE("The opposing Wobbuffet held up its Red Card against Duskull!");
            MESSAGE("Duskull is anchored in place with its roots!");
        }

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Wynaut was dragged out!");
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(opponent->item, ITEM_NONE);
        EXPECT(opponent->hp > 0);
        EXPECT(opponent->hp < opponent->maxHP);

        // Red Card was consumed, but the attacker never switched.
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 0);

        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        // Both Pokemon retain their ordinary stats.
        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate when Red Card switching is prevented by Dynamax")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetItemHoldEffect(ITEM_RED_CARD) == HOLD_EFFECT_RED_CARD);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            DynamaxLevel(10);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Item(ITEM_RED_CARD);
            Level(50);
            MaxHP(500);
            HP(500);
            Defense(100);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_STRIKE, player);
        HP_BAR(opponent);
        ITEM_POPUP(opponent, ITEM_RED_CARD);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, opponent);

        if (native)
            MESSAGE("The opposing Wobbuffet held up its Red Card against Palafin!");
        else
            MESSAGE("The opposing Wobbuffet held up its Red Card against Duskull!");

        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Wynaut was dragged out!");
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(opponent->item, ITEM_NONE);
        EXPECT(opponent->hp > 0);
        EXPECT(opponent->hp < opponent->maxHP);

        // Dynamax prevents Red Card from forcing a switch.
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 0);

        // Neither Dynamax nor the failed switch triggers Zero to Hero.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        // Dynamax doubles HP but does not grant heroic stat bonuses.
        if (native) {
            EXPECT_EQ(player->maxHP, 350);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 190);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);

        // Max Strike still successfully lowers the opponent's Speed.
        EXPECT_EQ(opponent->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 1);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates when switching out through Teleport")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_TELEPORT) == EFFECT_TELEPORT);
        WITH_CONFIG(B_TELEPORT_BEHAVIOR, GEN_8);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_TELEPORT);
            MOVE(opponent, MOVE_CELEBRATE);
            SEND_OUT(player, 1);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        // Teleport has negative priority despite the user's higher Speed.
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TELEPORT, player);
        SEND_IN_MESSAGE("Wynaut");

        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);

        if (native)
            MESSAGE("Palafin underwent a heroic transformation!");
        else
            MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 0);

        if (native) {
            EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 180);
            EXPECT_EQ(player->defense, 117);
            EXPECT_EQ(player->spAttack, 126);
            EXPECT_EQ(player->spDefense, 107);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->species, SPECIES_DUSKULL);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
            EXPECT_EQ(player->speed, 45);
        }

        // The heroic transformation has been announced.
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        // The replacement does not inherit heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // The opponent remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        // Heroic bonuses are independent of stat stages.
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate through Teleport without an available replacement")
{
    enum Species species;
    bool32 native;
    bool32 faintedTeammate;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; faintedTeammate = FALSE; }
    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; faintedTeammate = TRUE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; faintedTeammate = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; faintedTeammate = TRUE; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_TELEPORT) == EFFECT_TELEPORT);
        WITH_CONFIG(B_TELEPORT_BEHAVIOR, GEN_8);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        if (faintedTeammate) {
            PLAYER(SPECIES_WYNAUT) {
                Ability(ABILITY_DAMP);
                HP(0);
                Speed(30);
            }
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_TELEPORT);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);

        if (native)
            MESSAGE("Palafin used Teleport!");
        else
            MESSAGE("Duskull used Teleport!");

        MESSAGE("But it failed!");

        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_TELEPORT, player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 0);

        // A failed Teleport must not trigger heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        if (faintedTeammate) {
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
            EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);
        }

        // The opponent remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        // Both Pokemon retain their ordinary stats.
        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate when the user faints before executing Teleport")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_TELEPORT) == EFFECT_TELEPORT);
        WITH_CONFIG(B_TELEPORT_BEHAVIOR, GEN_8);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            HP(1);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Level(50);
            Attack(50);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_TELEPORT);
            MOVE(opponent, MOVE_BITE, criticalHit: FALSE);
            SEND_OUT(player, 1);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BITE, opponent);
        HP_BAR(player, hp: 0);

        if (native)
            MESSAGE("Palafin fainted!");
        else
            MESSAGE("Duskull fainted!");

        SEND_IN_MESSAGE("Wynaut");

        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_TELEPORT, player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull used Teleport!");
            MESSAGE("Palafin used Teleport!");
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        // The fainted Pokemon was replaced by Wynaut.
        EXPECT_EQ(player->species, SPECIES_WYNAUT);
        EXPECT_EQ(gBattlerPartyIndexes[0], 1);
        EXPECT_EQ(gBattlerPartyIndexes[1], 0);
        EXPECT(player->hp > 0);

        // Fainting must not count as a successful switch.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        // The replacement must not inherit heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // The opponent remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        // The fainted Pokemon retains its original species.
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES),
            species
        );

        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP),
            0
        );

        // The fainted Pokemon retains its ordinary permanent stats.
        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK),
            native ? 90 : 60
        );

        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF),
            native ? 92 : 110
        );

        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPATK),
            native ? 73 : 50
        );

        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPDEF),
            native ? 82 : 110
        );

        EXPECT_EQ(
            GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPEED),
            native ? 120 : 45
        );
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate when Teleport is prevented by Taunt")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_TELEPORT) == EFFECT_TELEPORT);
        ASSUME(GetMoveEffect(MOVE_TAUNT) == EFFECT_TAUNT);
        WITH_CONFIG(B_TELEPORT_BEHAVIOR, GEN_8);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_TELEPORT);
            MOVE(opponent, MOVE_TAUNT);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TAUNT, opponent);

        if (native)
            MESSAGE("Palafin fell for the taunt!");
        else
            MESSAGE("Duskull fell for the taunt!");

        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_TELEPORT, player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);

        // Neither Pokemon switched out.
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 0);

        // Taunt prevented heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        // The available replacement remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // The opponent remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        // Both Pokemon retain their ordinary stats.
        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates when Teleport bypasses Arena Trap")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_TELEPORT) == EFFECT_TELEPORT);
        WITH_CONFIG(B_TELEPORT_BEHAVIOR, GEN_8);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Item(ITEM_SHED_SHELL);
            Speed(30);
        }

        OPPONENT(SPECIES_DIGLETT) {
            Ability(ABILITY_ARENA_TRAP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_TELEPORT);
            MOVE(opponent, MOVE_CELEBRATE);
            SEND_OUT(player, 1);
        }
        TURN {
            SWITCH(player, 0);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TELEPORT, player);
        SEND_IN_MESSAGE("Wynaut");

        ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);

        if (native)
            MESSAGE("Palafin underwent a heroic transformation!");
        else
            MESSAGE("Duskull underwent a heroic transformation!");
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 0);
        EXPECT_EQ(opponent->species, SPECIES_DIGLETT);
        EXPECT_EQ(opponent->ability, ABILITY_ARENA_TRAP);

        if (native) {
            EXPECT_EQ(player->species, SPECIES_PALAFIN_HERO);
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 180);
            EXPECT_EQ(player->defense, 117);
            EXPECT_EQ(player->spAttack, 126);
            EXPECT_EQ(player->spDefense, 107);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->species, SPECIES_DUSKULL);
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 150);
            EXPECT_EQ(player->defense, 135);
            EXPECT_EQ(player->spAttack, 103);
            EXPECT_EQ(player->spDefense, 135);
            EXPECT_EQ(player->speed, 45);
        }

        // Heroic transformation was successfully announced.
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        // The replacement does not inherit heroic activation.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // The trapping opponent remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero does not activate when Teleport fails under pre-Generation 8 rules")
{
    enum Species species;
    bool32 native;

    PARAMETRIZE { species = SPECIES_DUSKULL; native = FALSE; }
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; native = TRUE; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_TELEPORT) == EFFECT_TELEPORT);
        WITH_CONFIG(B_TELEPORT_BEHAVIOR, GEN_7);

        PLAYER(species) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            HPIV(31);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            SpeedIV(31);
            Level(50);
            Speed(native ? 120 : 45);
        }

        PLAYER(SPECIES_WYNAUT) {
            Ability(ABILITY_DAMP);
            Speed(30);
        }

        OPPONENT(SPECIES_WOBBUFFET) {
            Ability(ABILITY_DAMP);
            Speed(20);
        }
    } WHEN {
        TURN {
            MOVE(player, MOVE_TELEPORT);
            MOVE(opponent, MOVE_CELEBRATE);
        }
    } SCENE {
        if (native)
            MESSAGE("Palafin used Teleport!");
        else
            MESSAGE("Duskull used Teleport!");

        MESSAGE("But it failed!");

        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_TELEPORT, player);
            ABILITY_POPUP(player, ABILITY_ZERO_TO_HERO);
            MESSAGE("Duskull underwent a heroic transformation!");
            MESSAGE("Palafin underwent a heroic transformation!");
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species);

        // Neither Pokemon switched out.
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 0);

        // Generation 7 Teleport cannot trigger heroic activation
        // in a trainer battle.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].transformZeroToHero);

        // The healthy replacement remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].transformZeroToHero);

        // The opponent remains unaffected.
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].transformZeroToHero);

        // Both Pokemon retain their ordinary stats.
        if (native) {
            EXPECT_EQ(player->maxHP, 175);
            EXPECT_EQ(player->attack, 90);
            EXPECT_EQ(player->defense, 92);
            EXPECT_EQ(player->spAttack, 73);
            EXPECT_EQ(player->spDefense, 82);
            EXPECT_EQ(player->speed, 120);
        } else {
            EXPECT_EQ(player->maxHP, 95);
            EXPECT_EQ(player->attack, 60);
            EXPECT_EQ(player->defense, 110);
            EXPECT_EQ(player->spAttack, 50);
            EXPECT_EQ(player->spDefense, 110);
            EXPECT_EQ(player->speed, 45);
        }

        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE);
    }
}
SINGLE_BATTLE_TEST("Zero to Hero follows Parting Shot switch eligibility, not the direction of stat changes")
{
    enum Ability ability;
    u32 gen;
    bool32 switches;

    PARAMETRIZE { ability = ABILITY_DAMP; gen = GEN_7; switches = TRUE; }
    PARAMETRIZE { ability = ABILITY_CONTRARY; gen = GEN_7; switches = TRUE; }
    PARAMETRIZE { ability = ABILITY_CLEAR_BODY; gen = GEN_7; switches = FALSE; }
    PARAMETRIZE { ability = ABILITY_CLEAR_BODY; gen = GEN_6; switches = TRUE; }
    PARAMETRIZE { ability = ABILITY_SOUNDPROOF; gen = GEN_7; switches = FALSE; }

    GIVEN {
        WITH_CONFIG(B_PARTING_SHOT_SWITCH, gen);
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
    } WHEN {
        TURN {
            MOVE(player, MOVE_PARTING_SHOT);
            MOVE(opponent, MOVE_CELEBRATE);
            if (switches)
                SEND_OUT(player, 1);
        }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[0], switches ? 1 : 0);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered == switches);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
        if (ability == ABILITY_CONTRARY)
            EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 1);
        else if (ability == ABILITY_DAMP)
            EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1);
        else
            EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero checks the actual switcher after Parting Shot reflection")
{
    bool32 magicCoat;

    PARAMETRIZE { magicCoat = FALSE; }
    PARAMETRIZE { magicCoat = TRUE; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_ESPEON) { Ability(magicCoat ? ABILITY_ZERO_TO_HERO : ABILITY_MAGIC_BOUNCE); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN {
            if (magicCoat)
                MOVE(opponent, MOVE_MAGIC_COAT);
            MOVE(player, MOVE_PARTING_SHOT);
            SEND_OUT(opponent, 1);
        }
    } THEN {
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(gBattlerPartyIndexes[1], 1);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].zeroToHeroTriggered == magicCoat);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].zeroToHeroTriggered);
    }
}

WILD_BATTLE_TEST("Zero to Hero does not activate when Roar ends a wild battle")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ZERO_TO_HERO); Level(50); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); Level(51); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_ROAR); }
    } THEN {
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_MON_TELEPORTED);
        EXPECT(gBattleStruct != NULL);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero requires a replacement for Parting Shot, Chilly Reception and Shed Tail")
{
    enum Move move;

    PARAMETRIZE { move = MOVE_PARTING_SHOT; }
    PARAMETRIZE { move = MOVE_CHILLY_RECEPTION; }
    PARAMETRIZE { move = MOVE_SHED_TAIL; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ZERO_TO_HERO); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, move); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        if (move == MOVE_PARTING_SHOT) {
            EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE - 1);
            EXPECT_EQ(opponent->statStages[STAT_SPATK], DEFAULT_STAT_STAGE - 1);
        } else if (move == MOVE_CHILLY_RECEPTION) {
            EXPECT(gBattleWeather & B_WEATHER_ICY_ANY);
        } else {
            EXPECT(!player->volatiles.substitute);
            EXPECT_EQ(player->hp, player->maxHP);
        }
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates through Chilly Reception even when primal weather blocks snow")
{
    bool32 primal;

    PARAMETRIZE { primal = FALSE; }
    PARAMETRIZE { primal = TRUE; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_KYOGRE) { Item(primal ? ITEM_BLUE_ORB : ITEM_NONE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CHILLY_RECEPTION); MOVE(opponent, MOVE_CELEBRATE); SEND_OUT(player, 1); }
    } THEN {
        EXPECT(gBattleWeather & (primal ? B_WEATHER_RAIN_PRIMAL : B_WEATHER_ICY_ANY));
        EXPECT_EQ(gBattlerPartyIndexes[0], 1);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].zeroToHeroTriggered);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero activates on Shed Tail but only the Substitute transfers")
{
    bool32 alreadyHeroic;

    PARAMETRIZE { alreadyHeroic = FALSE; }
    PARAMETRIZE { alreadyHeroic = TRUE; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ZERO_TO_HERO); HPIV(31); Level(50); }
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            Nature(NATURE_HARDY);
            AttackIV(31);
            DefenseIV(31);
            SpAttackIV(31);
            SpDefenseIV(31);
            Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        if (alreadyHeroic) {
            TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
            TURN { SWITCH(player, 0); MOVE(opponent, MOVE_CELEBRATE); }
        }
        TURN { MOVE(player, MOVE_SHED_TAIL); MOVE(opponent, MOVE_CELEBRATE); SEND_OUT(player, 2); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[0], 2);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][2].zeroToHeroTriggered);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][2].transformZeroToHero);
        EXPECT(player->volatiles.substitute);
        EXPECT_EQ(player->attack, 60);
        EXPECT_EQ(player->defense, 110);
        EXPECT_EQ(player->spAttack, 50);
        EXPECT_EQ(player->spDefense, 110);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero stays inactive when Shed Tail cannot create a Substitute")
{
    bool32 existingSubstitute;

    PARAMETRIZE { existingSubstitute = FALSE; }
    PARAMETRIZE { existingSubstitute = TRUE; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ZERO_TO_HERO);
            HPIV(31);
            Level(50);
            // Shed Tail costs 48 of 95 HP. Exactly 48 HP is insufficient.
            HP(existingSubstitute ? 95 : 48);
        }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        if (existingSubstitute) {
            TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_CELEBRATE); }
        }
        TURN { MOVE(player, MOVE_SHED_TAIL); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(player->hp, existingSubstitute ? 72 : 48);
        EXPECT(player->volatiles.substitute == existingSubstitute);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
    }
}

SINGLE_BATTLE_TEST("Zero to Hero stays inactive when Protect or Taunt blocks Parting Shot")
{
    enum Move blocker;

    PARAMETRIZE { blocker = MOVE_PROTECT; }
    PARAMETRIZE { blocker = MOVE_TAUNT; }

    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ZERO_TO_HERO); Speed(45); }
        PLAYER(SPECIES_WYNAUT) { Speed(30); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); Speed(90); }
    } WHEN {
        TURN { MOVE(opponent, blocker); MOVE(player, MOVE_PARTING_SHOT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, blocker, opponent);
    } THEN {
        EXPECT_EQ(opponent->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(opponent->statStages[STAT_SPATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].zeroToHeroTriggered);
    }
}
