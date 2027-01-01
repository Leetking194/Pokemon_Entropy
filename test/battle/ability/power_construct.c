#include "global.h"
#include "test/battle.h"
#include "battle_controllers.h"
#include "battle_util.h"
#include "constants/battle_info.h"

u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label);
bool32 SampleScrolledEffect(enum BattlerId battler, enum BattleInfoLabels label);

SINGLE_BATTLE_TEST("Power Construct switches Zygarde's form when HP is below half")
{
    enum Species baseSpecies;
    PARAMETRIZE { baseSpecies = SPECIES_ZYGARDE_10_POWER_CONSTRUCT; }
    PARAMETRIZE { baseSpecies = SPECIES_ZYGARDE_50_POWER_CONSTRUCT; }

    GIVEN {
        PLAYER(baseSpecies)
        {
            Ability(ABILITY_POWER_CONSTRUCT);
            HP((GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP) / 2) + 1);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("You sense the presence of many!");
        ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_POWER_CONSTRUCT, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_ZYGARDE_COMPLETE);
    }
}

WILD_BATTLE_TEST("Power Construct Zygarde reverts to its original form upon catching")
{
    enum Species baseSpecies;
    PARAMETRIZE { baseSpecies = SPECIES_ZYGARDE_10_POWER_CONSTRUCT; }
    PARAMETRIZE { baseSpecies = SPECIES_ZYGARDE_50_POWER_CONSTRUCT; }

    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(baseSpecies)
        {
            Ability(ABILITY_POWER_CONSTRUCT);
            HP((GetMonData(&OPPONENT_PARTY[0], MON_DATA_MAX_HP) / 2) + 1);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
        TURN { USE_ITEM(player, ITEM_MASTER_BALL); }
    } SCENE {
        // Turn 1
        MESSAGE("You sense the presence of many!");
        ABILITY_POPUP(opponent, ABILITY_POWER_CONSTRUCT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_POWER_CONSTRUCT, opponent);

        // Turn 2
        ANIMATION(ANIM_TYPE_SPECIAL, B_ANIM_BALL_THROW, player);
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_SPECIES), baseSpecies);
    }
}

SINGLE_BATTLE_TEST("Power Construct does not switch Zygarde's form if end-turn healing brings it above half HP")
{
    enum Species baseSpecies;
    PARAMETRIZE { baseSpecies = SPECIES_ZYGARDE_10_POWER_CONSTRUCT; }
    PARAMETRIZE { baseSpecies = SPECIES_ZYGARDE_50_POWER_CONSTRUCT; }

    GIVEN {
        ASSUME(gItemsInfo[ITEM_LEFTOVERS].holdEffect == HOLD_EFFECT_LEFTOVERS);
        PLAYER(baseSpecies)
        {
            Ability(ABILITY_POWER_CONSTRUCT);
            MaxHP(160);
            HP(78);
            Item(ITEM_LEFTOVERS);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
        HP_BAR(player, damage: -10);
        NONE_OF {
            MESSAGE("You sense the presence of many!");
            ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_POWER_CONSTRUCT, player);
        }
    } THEN {
        EXPECT_EQ(player->species, baseSpecies);
        EXPECT_EQ(player->hp, 88);
    }
}

SINGLE_BATTLE_TEST("Power Construct does not switch Zygarde's form if end-turn damage makes it faint")
{
    enum Species baseSpecies;
    PARAMETRIZE { baseSpecies = SPECIES_ZYGARDE_10_POWER_CONSTRUCT; }
    PARAMETRIZE { baseSpecies = SPECIES_ZYGARDE_50_POWER_CONSTRUCT; }

    GIVEN {
        PLAYER(baseSpecies)
        {
            Ability(ABILITY_POWER_CONSTRUCT);
            HP(1);
            Status1(STATUS1_POISON);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SEND_OUT(player, 1); }
    } SCENE {
        HP_BAR(player);
        NONE_OF {
            MESSAGE("You sense the presence of many!");
            ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_POWER_CONSTRUCT, player);
        }
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), baseSpecies);
    }
}

#define CONSTRUCT_IVS HPIV(31); DefenseIV(31); SpDefenseIV(31); Nature(NATURE_HARDY)

SINGLE_BATTLE_TEST("Power Construct grants exactly the maximum HP delta once and publishes Active")
{
    enum Species species;
    u32 level, base, maximum, def, spdef, hp;
    // Independent A012-218C neutral fixtures at half, quarter and one HP.
    PARAMETRIZE { species = SPECIES_PIKACHU; level = 50; base = 110; maximum = 153; def = 102; spdef = 110; hp = 55; }
    PARAMETRIZE { species = SPECIES_PIKACHU; level = 50; base = 110; maximum = 153; def = 102; spdef = 110; hp = 27; }
    PARAMETRIZE { species = SPECIES_PIKACHU; level = 50; base = 110; maximum = 153; def = 102; spdef = 110; hp = 1; }
    PARAMETRIZE { species = SPECIES_PIKACHU; level = 100; base = 211; maximum = 297; def = 200; spdef = 216; hp = 105; }
    PARAMETRIZE { species = SPECIES_PIKACHU; level = 100; base = 211; maximum = 297; def = 200; spdef = 216; hp = 52; }
    PARAMETRIZE { species = SPECIES_PIKACHU; level = 100; base = 211; maximum = 297; def = 200; spdef = 216; hp = 1; }
    PARAMETRIZE { species = SPECIES_CHANSEY; level = 50; base = 325; maximum = 325; def = 33; spdef = 130; hp = 162; }
    PARAMETRIZE { species = SPECIES_CHANSEY; level = 50; base = 325; maximum = 325; def = 33; spdef = 130; hp = 81; }
    PARAMETRIZE { species = SPECIES_CHANSEY; level = 50; base = 325; maximum = 325; def = 33; spdef = 130; hp = 1; }
    PARAMETRIZE { species = SPECIES_CHANSEY; level = 100; base = 641; maximum = 641; def = 62; spdef = 256; hp = 320; }
    PARAMETRIZE { species = SPECIES_CHANSEY; level = 100; base = 641; maximum = 641; def = 62; spdef = 256; hp = 160; }
    PARAMETRIZE { species = SPECIES_CHANSEY; level = 100; base = 641; maximum = 641; def = 62; spdef = 256; hp = 1; }
    PARAMETRIZE { species = SPECIES_SHUCKLE; level = 50; base = 95; maximum = 100; def = 250; spdef = 250; hp = 47; }
    PARAMETRIZE { species = SPECIES_SHUCKLE; level = 50; base = 95; maximum = 100; def = 250; spdef = 250; hp = 23; }
    PARAMETRIZE { species = SPECIES_SHUCKLE; level = 50; base = 95; maximum = 100; def = 250; spdef = 250; hp = 1; }
    PARAMETRIZE { species = SPECIES_SHUCKLE; level = 100; base = 181; maximum = 191; def = 496; spdef = 496; hp = 90; }
    PARAMETRIZE { species = SPECIES_SHUCKLE; level = 100; base = 181; maximum = 191; def = 496; spdef = 496; hp = 45; }
    PARAMETRIZE { species = SPECIES_SHUCKLE; level = 100; base = 181; maximum = 191; def = 496; spdef = 496; hp = 1; }
    PARAMETRIZE { species = SPECIES_DUSKULL; level = 50; base = 95; maximum = 133; def = 129; spdef = 128; hp = 47; }
    PARAMETRIZE { species = SPECIES_DUSKULL; level = 50; base = 95; maximum = 133; def = 129; spdef = 128; hp = 23; }
    PARAMETRIZE { species = SPECIES_DUSKULL; level = 50; base = 95; maximum = 133; def = 129; spdef = 128; hp = 1; }
    PARAMETRIZE { species = SPECIES_DUSKULL; level = 100; base = 181; maximum = 257; def = 254; spdef = 252; hp = 90; }
    PARAMETRIZE { species = SPECIES_DUSKULL; level = 100; base = 181; maximum = 257; def = 254; spdef = 252; hp = 45; }
    PARAMETRIZE { species = SPECIES_DUSKULL; level = 100; base = 181; maximum = 257; def = 254; spdef = 252; hp = 1; }
    PARAMETRIZE { species = SPECIES_DUSCLOPS; level = 50; base = 115; maximum = 130; def = 155; spdef = 155; hp = 57; }
    PARAMETRIZE { species = SPECIES_DUSCLOPS; level = 50; base = 115; maximum = 130; def = 155; spdef = 155; hp = 28; }
    PARAMETRIZE { species = SPECIES_DUSCLOPS; level = 50; base = 115; maximum = 130; def = 155; spdef = 155; hp = 1; }
    PARAMETRIZE { species = SPECIES_DUSCLOPS; level = 100; base = 221; maximum = 251; def = 306; spdef = 306; hp = 110; }
    PARAMETRIZE { species = SPECIES_DUSCLOPS; level = 100; base = 221; maximum = 251; def = 306; spdef = 306; hp = 55; }
    PARAMETRIZE { species = SPECIES_DUSCLOPS; level = 100; base = 221; maximum = 251; def = 306; spdef = 306; hp = 1; }
    PARAMETRIZE { species = SPECIES_PHEROMOSA; level = 50; base = 146; maximum = 169; def = 87; spdef = 86; hp = 73; }
    PARAMETRIZE { species = SPECIES_PHEROMOSA; level = 50; base = 146; maximum = 169; def = 87; spdef = 86; hp = 36; }
    PARAMETRIZE { species = SPECIES_PHEROMOSA; level = 50; base = 146; maximum = 169; def = 87; spdef = 86; hp = 1; }
    PARAMETRIZE { species = SPECIES_PHEROMOSA; level = 100; base = 283; maximum = 329; def = 170; spdef = 168; hp = 141; }
    PARAMETRIZE { species = SPECIES_PHEROMOSA; level = 100; base = 283; maximum = 329; def = 170; spdef = 168; hp = 70; }
    PARAMETRIZE { species = SPECIES_PHEROMOSA; level = 100; base = 283; maximum = 329; def = 170; spdef = 168; hp = 1; }
    PARAMETRIZE { species = SPECIES_REGIELEKI; level = 50; base = 155; maximum = 180; def = 101; spdef = 101; hp = 77; }
    PARAMETRIZE { species = SPECIES_REGIELEKI; level = 50; base = 155; maximum = 180; def = 101; spdef = 101; hp = 38; }
    PARAMETRIZE { species = SPECIES_REGIELEKI; level = 50; base = 155; maximum = 180; def = 101; spdef = 101; hp = 1; }
    PARAMETRIZE { species = SPECIES_REGIELEKI; level = 100; base = 301; maximum = 351; def = 198; spdef = 198; hp = 150; }
    PARAMETRIZE { species = SPECIES_REGIELEKI; level = 100; base = 301; maximum = 351; def = 198; spdef = 198; hp = 75; }
    PARAMETRIZE { species = SPECIES_REGIELEKI; level = 100; base = 301; maximum = 351; def = 198; spdef = 198; hp = 1; }
    PARAMETRIZE { species = SPECIES_DEOXYS_ATTACK; level = 50; base = 125; maximum = 138; def = 56; spdef = 56; hp = 62; }
    PARAMETRIZE { species = SPECIES_DEOXYS_ATTACK; level = 50; base = 125; maximum = 138; def = 56; spdef = 56; hp = 31; }
    PARAMETRIZE { species = SPECIES_DEOXYS_ATTACK; level = 50; base = 125; maximum = 138; def = 56; spdef = 56; hp = 1; }
    PARAMETRIZE { species = SPECIES_DEOXYS_ATTACK; level = 100; base = 241; maximum = 267; def = 108; spdef = 108; hp = 120; }
    PARAMETRIZE { species = SPECIES_DEOXYS_ATTACK; level = 100; base = 241; maximum = 267; def = 108; spdef = 108; hp = 60; }
    PARAMETRIZE { species = SPECIES_DEOXYS_ATTACK; level = 100; base = 241; maximum = 267; def = 108; spdef = 108; hp = 1; }
    PARAMETRIZE { species = SPECIES_WIGLETT; level = 50; base = 85; maximum = 146; def = 101; spdef = 100; hp = 42; }
    PARAMETRIZE { species = SPECIES_WIGLETT; level = 50; base = 85; maximum = 146; def = 101; spdef = 100; hp = 21; }
    PARAMETRIZE { species = SPECIES_WIGLETT; level = 50; base = 85; maximum = 146; def = 101; spdef = 100; hp = 1; }
    PARAMETRIZE { species = SPECIES_WIGLETT; level = 100; base = 161; maximum = 283; def = 198; spdef = 196; hp = 80; }
    PARAMETRIZE { species = SPECIES_WIGLETT; level = 100; base = 161; maximum = 283; def = 198; spdef = 196; hp = 40; }
    PARAMETRIZE { species = SPECIES_WIGLETT; level = 100; base = 161; maximum = 283; def = 198; spdef = 196; hp = 1; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_POWER_CONSTRUCT); CONSTRUCT_IVS; Level(level); HP(hp); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
        TURN {}
    } SCENE {
        ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
        NOT ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
    } THEN {
        EXPECT_EQ(player->hp, hp + maximum - base);
        EXPECT_EQ(player->maxHP, maximum);
        EXPECT_EQ(player->defense, def);
        EXPECT_EQ(player->spDefense, spdef);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_ACTIVE), 1);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), 0);
    }
}

SINGLE_BATTLE_TEST("Power Construct assigned and temporary reentry preserve history independently")
{
    bool32 temporary;
    PARAMETRIZE { temporary = FALSE; }
    PARAMETRIZE { temporary = TRUE; }
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); Ability(temporary ? ABILITY_STATIC : ABILITY_POWER_CONSTRUCT); HP(55); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_POWER_CONSTRUCT); }
    } WHEN {
        TURN { MOVE(player, temporary ? MOVE_ROLE_PLAY : MOVE_CELEBRATE); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
        NOT ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
    } THEN {
        EXPECT_EQ(player->hp, 98);
        EXPECT_EQ(player->maxHP, temporary ? 110 : 153);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), temporary);
    }
}

SINGLE_BATTLE_TEST("Power Construct AI rejects lethal and above-half outcomes without changing live state")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { CONSTRUCT_IVS; Level(50); Ability(ABILITY_POWER_CONSTRUCT); HP(48); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
    } THEN {
        struct BattlePokemon next;
        EXPECT(!ProjectConstruction(0, 0, &next));
        EXPECT(!ProjectConstruction(0, 48, &next));
        EXPECT(ProjectConstruction(0, 47, &next));
        EXPECT_EQ(next.hp, 85);
        EXPECT_EQ(next.maxHP, 133);
        EXPECT_EQ(player->hp, 48);
        EXPECT_EQ(*ConstructState(0), 0);
    }
}

SINGLE_BATTLE_TEST("Power Construct native forms use Complete HP through reentry")
{
    bool32 ten;
    PARAMETRIZE { ten = TRUE; }
    PARAMETRIZE { ten = FALSE; }
    GIVEN {
        PLAYER(ten ? SPECIES_ZYGARDE_10_POWER_CONSTRUCT : SPECIES_ZYGARDE_50_POWER_CONSTRUCT) {
            Ability(ABILITY_POWER_CONSTRUCT); CONSTRUCT_IVS; Level(50); HP(ten ? 64 : 91);
        }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_ZYGARDE_COMPLETE);
        EXPECT_EQ(player->maxHP, 291);
        EXPECT_EQ(player->hp, ten ? 226 : 199);
    }
}

SINGLE_BATTLE_TEST("Power Construct Transform and Imposter distinguish snapshots from hybrid activation")
{
    bool32 late = FALSE, imposter = FALSE;
    for (u32 i = 0; i < 4; i++)
        PARAMETRIZE { late = i & 1; imposter = i >> 1; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); CONSTRUCT_IVS; Level(50); HP(60); }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_POWER_CONSTRUCT); CONSTRUCT_IVS; Level(50); HP(late ? 60 : 123); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
        TURN { SWITCH(player, 1); }
        if (!imposter) {
            TURN { MOVE(player, MOVE_TRANSFORM); }
        }
        TURN { SWITCH(opponent, 1); }
    } THEN {
        EXPECT_EQ(player->maxHP, late ? 123 : 161);
        EXPECT_EQ(player->hp, late ? 60 : 98);
        EXPECT_EQ(player->defense, 106);
        EXPECT_EQ(player->spDefense, 106);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_COPIED), late);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_ACTIVE), !late);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_TRANSFORMED), 1);
    }
}

SINGLE_BATTLE_TEST("Power Construct Mega loss, retention and acquisition rebase without a second grant")
{
    u32 mode;
    PARAMETRIZE { mode = 0; }
    PARAMETRIZE { mode = 1; }
    PARAMETRIZE { mode = 2; }
    GIVEN {
        PLAYER(SPECIES_AGGRON) {
            Ability(mode == 2 ? ABILITY_STURDY : ABILITY_POWER_CONSTRUCT); Item(ITEM_AGGRONITE);
            CONSTRUCT_IVS; Level(50); HP(72);
            FormAbility(SPECIES_AGGRON_MEGA, mode ? ABILITY_POWER_CONSTRUCT : ABILITY_FILTER);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->maxHP, mode ? 148 : 145);
        EXPECT_EQ(player->hp, mode == 2 ? 75 : 82);
        EXPECT_EQ(player->spDefense, mode ? 103 : 100);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), !mode);
    }
}

SINGLE_BATTLE_TEST("Power Construct preserves scaled missing HP on Max and G-Max and through expiration")
{
    bool32 early = FALSE, gmax = FALSE, expire = FALSE;
    for (u32 i = 0; i < 8; i++)
        PARAMETRIZE { early = i & 1; gmax = !!(i & 2); expire = !!(i & 4); }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_POWER_CONSTRUCT); CONSTRUCT_IVS; Level(50); HP(76);
            GigantamaxFactor(gmax); DynamaxLevel(10);
            FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_POWER_CONSTRUCT);
        }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(1000); HP(1000); }
    } WHEN {
        if (early) { TURN {} }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_ENDURE); }
            TURN { MOVE(player, MOVE_SCRATCH); }
        }
    } THEN {
        EXPECT_EQ(player->maxHP, expire ? 169 : 338);
        EXPECT_EQ(player->hp, expire ? 92 : 184);
        EXPECT_EQ(player->defense, 114);
    }
}

SINGLE_BATTLE_TEST("Power Construct withstands Mold Breaker control moves before and after construction")
{
    enum Move move = MOVE_NONE;
    bool32 early = FALSE;
    static const enum Move moves[] = { MOVE_GASTRO_ACID, MOVE_SKILL_SWAP, MOVE_SIMPLE_BEAM, MOVE_WORRY_SEED, MOVE_ENTRAINMENT };
    for (u32 i = 0; i < 2 * ARRAY_COUNT(moves); i++)
        PARAMETRIZE { move = moves[i / 2]; early = i & 1; }
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN {
        if (early) { TURN {} }
        TURN { MOVE(opponent, move); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(0), ABILITY_POWER_CONSTRUCT);
        EXPECT_EQ(player->hp, 98);
    }
}

SINGLE_BATTLE_TEST("Power Construct withstands contact and Gas with Tera")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; }
    PARAMETRIZE { ability = ABILITY_MUMMY; }
    PARAMETRIZE { ability = ABILITY_LINGERING_AROMA; }
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_MEW) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(0), ABILITY_POWER_CONSTRUCT);
        EXPECT_EQ(player->hp, 98);
    }
}

SINGLE_BATTLE_TEST("Power Construct via Trace, Entrainment, Role Play or Doodle waits for settled HP")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_ROLE_PLAY; }
    PARAMETRIZE { move = MOVE_DOODLE; }
    PARAMETRIZE { move = MOVE_ENTRAINMENT; }
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(move == MOVE_CELEBRATE ? ABILITY_TRACE : ABILITY_STATIC); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_POWER_CONSTRUCT); }
    } WHEN {
        if (move == MOVE_ENTRAINMENT)
            TURN { MOVE(opponent, move); }
        else
            TURN { MOVE(player, move); }
    } THEN {
        EXPECT_EQ(player->hp, 98);
        EXPECT(*ConstructState(0) & CONSTRUCT_TEMPORARY);
    }
}

DOUBLE_BATTLE_TEST("Power Construct inheritance builds from the survivor")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_RECEIVER; }
    PARAMETRIZE { ability = ABILITY_POWER_OF_ALCHEMY; }
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ability); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_POWER_CONSTRUCT); HP(1); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
    } THEN {
        EXPECT_EQ(playerLeft->hp, 98);
        EXPECT(*ConstructState(0) & CONSTRUCT_TEMPORARY);
    }
}

DOUBLE_BATTLE_TEST("Power Construct public evidence follows Ally Switch and hides private history")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_CONSTRUCT_ACTIVE), 0);
        EXPECT_EQ(SampleBattleInfoEffect(3, INFO_CONSTRUCT_ACTIVE), 1);
        *ConstructState(3) &= ~CONSTRUCT_PUBLIC;
        EXPECT_EQ(SampleBattleInfoEffect(3, INFO_CONSTRUCT_ACTIVE), 0);
        EXPECT_EQ(SampleBattleInfoEffect(3, INFO_CONSTRUCT_SPENT), 0);
    }
}

SINGLE_BATTLE_TEST("Power Construct does not transfer via Baton Pass")
{
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SWORDS_DANCE); }
        TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 1); }
    } THEN {
        EXPECT_EQ(*ConstructState(0), 0);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
    }
}

SINGLE_BATTLE_TEST("Power Construct fainting removes enhanced HP and neither Revive nor Revival Blessing refreshes it")
{
    bool32 item;
    PARAMETRIZE { item = FALSE; }
    PARAMETRIZE { item = TRUE; }
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW) { Level(100); }
    } WHEN {
        TURN {}
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); SEND_OUT(player, 1); }
        if (item)
            TURN { USE_ITEM(player, ITEM_REVIVE, partyIndex: 0); }
        else
            TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->maxHP, 110);
        EXPECT_EQ(player->hp, 55);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), 1);
    }
}

SINGLE_BATTLE_TEST("Power Construct survives Haze and Power Trick exchanges the resulting defense exactly once")
{
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; AttackIV(31); Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_POWER_TRICK); }
        TURN { MOVE(opponent, MOVE_HAZE); }
    } THEN {
        EXPECT_EQ(player->attack, 102);
        EXPECT_EQ(player->defense, 75);
    }
}

SINGLE_BATTLE_TEST("Power Construct settlement follows damage and recovery, even for odd maxima")
{
    bool32 heal;
    PARAMETRIZE { heal = TRUE; }
    PARAMETRIZE { heal = FALSE; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            CONSTRUCT_IVS; Level(50); HP(heal ? 47 : 48); Ability(ABILITY_POWER_CONSTRUCT);
            Item(heal ? ITEM_LEFTOVERS : ITEM_BLACK_SLUDGE);
        }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(player->maxHP, heal ? 95 : 133);
        EXPECT_EQ(player->hp, heal ? 52 : 75);
    }
}

SINGLE_BATTLE_TEST("Power Construct preserves Substitute through construction in both scenes")
{
    bool32 off;
    PARAMETRIZE { off = TRUE; }
    PARAMETRIZE { off = FALSE; }
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(82); Ability(ABILITY_POWER_CONSTRUCT); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
        MESSAGE("Pikachu reinforced its defenses!");
    } THEN {
        EXPECT(player->volatiles.substitute);
        EXPECT_EQ(player->hp, 98);
    }
}

SINGLE_BATTLE_TEST("Power Construct inherited spent survives removal of a prior construction on Transform")
{
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_POWER_CONSTRUCT); }
    } WHEN {
        TURN {}
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        EXPECT_EQ(player->maxHP, 110);
        EXPECT_EQ(player->hp, 98);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), 1);
    }
}

SINGLE_BATTLE_TEST("Power Construct copied and public rows survive scrolling")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); }
    } WHEN {
        TURN {}
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        u32 saved = gFieldStatuses;
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM | STATUS_FIELD_MAGIC_ROOM | STATUS_FIELD_WONDER_ROOM
                       | STATUS_FIELD_GRAVITY | STATUS_FIELD_MUDSPORT | STATUS_FIELD_WATERSPORT | STATUS_FIELD_FAIRY_LOCK;
        bool32 local = SampleScrolledEffect(0, INFO_CONSTRUCT_COPIED);
        bool32 remote = SampleScrolledEffect(1, INFO_CONSTRUCT_ACTIVE);
        gFieldStatuses = saved;
        EXPECT(local && remote);
    }
}

SINGLE_BATTLE_TEST("Power Construct Complete endpoint is spent and cannot grant HP to an Imposter")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); CONSTRUCT_IVS; Level(50); HP(60); }
        OPPONENT(SPECIES_ZYGARDE_COMPLETE) { Ability(ABILITY_POWER_CONSTRUCT); CONSTRUCT_IVS; Level(50); HP(1); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(player->hp, 60);
        EXPECT_EQ(player->maxHP, 123);
        EXPECT_EQ(opponent->maxHP, 291);
        EXPECT_EQ(opponent->species, SPECIES_ZYGARDE_COMPLETE);
        EXPECT_EQ(*ConstructState(1), CONSTRUCT_NATIVE | CONSTRUCT_SPENT);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(*ConstructState(0), CONSTRUCT_SPENT | CONSTRUCT_COPY);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_COPIED), 0); // Playback has no private knowledge.
        u8 saved = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        u32 row = SampleBattleInfoEffect(0, INFO_CONSTRUCT_COPIED);
        gBattlerBattleController[0] = saved;
        EXPECT_EQ(row, 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_CONSTRUCT_ACTIVE), 0);
    }
}

SINGLE_BATTLE_TEST("Power Construct Z-Move execution and Clear Smog preserve active history")
{
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); Item(ITEM_NORMALIUM_Z); }
        OPPONENT(SPECIES_MEW) { Level(5); MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWORDS_DANCE); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_Z_MOVE); MOVE(opponent, MOVE_CLEAR_SMOG); }
    } THEN {
        EXPECT_EQ(player->defense, 102);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_ACTIVE), 1);
    }
}

SINGLE_BATTLE_TEST("Power Construct unmodified party level refresh never grants construction twice")
{
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        // THEN runs after party cleanup. Restore the live overlay before
        // exercising the ordinary level recalculation at unchanged EXP.
        RefreshConstruction(0, player->hp, FALSE);
        EXPECT_EQ(GetBattlerMon(0)->maxHP, 153);
        EXPECT(LevelUpConstruction(0));
        EXPECT_EQ(GetBattlerMon(0)->hp, 98);
        EXPECT_EQ(GetBattlerMon(0)->maxHP, 153);
        EXPECT_EQ(GetBattlerMon(0)->defense, 102);
        struct BattlePokemon next;
        EXPECT(!ProjectConstruction(0, 1, &next));
        u32 bases[] = {255, 250, 250};
        CalculateConstructBases(bases, 125);
        EXPECT_EQ(bases[0], 256);
        EXPECT_EQ(bases[1], 252);
        EXPECT_EQ(bases[2], 252);
        EXPECT_EQ(ConstructBudget(45, 100), 180);
        EXPECT_EQ(ConstructBudget(150, 180), 33);
        EXPECT_EQ(ConstructBudget(765, 255), 5);
    }
}

SINGLE_BATTLE_TEST("Power Construct Ditto uses the copied high attack and defenses even after departure")
{
    bool32 kartana;
    PARAMETRIZE { kartana = TRUE; }
    PARAMETRIZE { kartana = FALSE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { CONSTRUCT_IVS; Level(50); HP(90); Ability(ABILITY_LIMBER); }
        OPPONENT(kartana ? SPECIES_KARTANA : SPECIES_DEOXYS_ATTACK) { CONSTRUCT_IVS; Level(50); Ability(ABILITY_POWER_CONSTRUCT); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Level(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->maxHP, kartana ? 131 : 137);
        EXPECT_EQ(player->hp, kartana ? 48 : 54);
        EXPECT_EQ(player->defense, kartana ? 154 : 56);
        EXPECT_EQ(player->spDefense, kartana ? 60 : 56);
    }
}

SINGLE_BATTLE_TEST("Power Construct preserves Guard Split and Speed Swap")
{
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(80); Ability(ABILITY_POWER_CONSTRUCT); Speed(110); }
        OPPONENT(SPECIES_MEW) { Level(50); Defense(100); SpDefense(100); Speed(101); }
    } WHEN {
        TURN { MOVE(player, MOVE_GUARD_SPLIT); }
        TURN { MOVE(opponent, MOVE_SPEED_SWAP); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->hp, 73);
        EXPECT_EQ(player->defense, 80);
        EXPECT_EQ(player->spDefense, 85);
        EXPECT_EQ(player->speed, 101);
    }
}

SINGLE_BATTLE_TEST("Power Construct appearance under Illusion never reports a hidden activation")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_PIKACHU) { Ability(ABILITY_POWER_CONSTRUCT); HP(1); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_CONSTRUCT_ACTIVE), 0);
    }
}

SINGLE_BATTLE_TEST("Power Construct Aura Break form with Role Play uses universal stats")
{
    GIVEN {
        PLAYER(SPECIES_ZYGARDE_50) { Ability(ABILITY_AURA_BREAK); CONSTRUCT_IVS; Level(50); HP(91); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_POWER_CONSTRUCT); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_ZYGARDE_50);
        EXPECT_EQ(player->maxHP, 190);
        EXPECT_EQ(player->hp, 98);
    }
}

SINGLE_BATTLE_TEST("Power Construct native fainting restores the original form but leaves spent history")
{
    GIVEN {
        PLAYER(SPECIES_ZYGARDE_50_POWER_CONSTRUCT) { CONSTRUCT_IVS; Level(50); HP(1); Ability(ABILITY_POWER_CONSTRUCT); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
        TURN { MOVE(player, MOVE_MEMENTO); SEND_OUT(player, 1); }
        TURN { USE_ITEM(player, ITEM_REVIVE, partyIndex: 0); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_ZYGARDE_50_POWER_CONSTRUCT);
        EXPECT_EQ(player->maxHP, 183);
        EXPECT_EQ(player->hp, 91);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), 1);
    }
}

SINGLE_BATTLE_TEST("Power Construct native Complete Mega retains spent history")
{
    GIVEN {
        PLAYER(SPECIES_ZYGARDE_10_POWER_CONSTRUCT) {
            CONSTRUCT_IVS; Level(50); HP(64); Ability(ABILITY_POWER_CONSTRUCT); Item(ITEM_ZYGARDITE);
        }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_ZYGARDE_MEGA);
        EXPECT_EQ(player->maxHP, 291);
        EXPECT_EQ(player->hp, 226);
        EXPECT(*ConstructState(0) & CONSTRUCT_SPENT);
    }
}

AI_SINGLE_BATTLE_TEST("Power Construct AI recovery sees the original hit and a single settled projection")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY);
        PLAYER(SPECIES_MEW) { Level(50); Speed(80); Moves(MOVE_SEISMIC_TOSS); }
        OPPONENT(SPECIES_PIKACHU) {
            CONSTRUCT_IVS; Level(50); Speed(100); HP(51);
            Ability(ABILITY_POWER_CONSTRUCT); Moves(MOVE_RECOVER);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_SEISMIC_TOSS); EXPECT_MOVE(opponent, MOVE_RECOVER); }
    } THEN {
        EXPECT_EQ(opponent->hp, 56);
        EXPECT_EQ(opponent->maxHP, 110);
        EXPECT_EQ(*ConstructState(1), 0);
        struct BattlePokemon live = *opponent, next;
        EXPECT(ProjectConstruction(1, 55, &next));
        EXPECT_EQ(next.hp, 98);
        EXPECT_EQ(memcmp(&live, opponent, sizeof(live)), 0);
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
    }
}

SINGLE_BATTLE_TEST("Power Construct spent temporary recipient cannot rebuild after reacquisition")
{
    bool32 heal;
    PARAMETRIZE { heal = TRUE; }
    PARAMETRIZE { heal = FALSE; }
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(1); Ability(ABILITY_STATIC); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_POWER_CONSTRUCT); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY); }
        if (heal)
            TURN { MOVE(player, MOVE_RECOVER); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_ROLE_PLAY); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
        NOT ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
    } THEN {
        EXPECT_EQ(player->hp, heal ? 110 : 44);
        EXPECT_EQ(player->maxHP, 110);
        EXPECT_EQ(player->defense, 60);
        EXPECT_EQ(player->ability, ABILITY_POWER_CONSTRUCT);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), 1);
    }
}

SINGLE_BATTLE_TEST("Power Construct copied spent history outlives withdrawal and subsequent acquisition")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { CONSTRUCT_IVS; Level(50); HP(1); Ability(ABILITY_LIMBER); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {}
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_ROLE_PLAY); }
    } THEN {
        EXPECT_EQ(player->hp, 1);
        EXPECT_EQ(player->maxHP, 123);
        EXPECT_EQ(player->defense, 68);
        EXPECT_EQ(player->ability, ABILITY_POWER_CONSTRUCT);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), 1);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_COPIED), 0);
    }
}

SINGLE_BATTLE_TEST("Power Construct transformed native donor uses the hybrid instead of Complete")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { CONSTRUCT_IVS; Level(50); HP(60); Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_ZYGARDE_10_POWER_CONSTRUCT) { CONSTRUCT_IVS; Level(50); Ability(ABILITY_POWER_CONSTRUCT); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_ZYGARDE_10_POWER_CONSTRUCT);
        EXPECT_EQ(player->hp, 88);
        EXPECT_EQ(player->maxHP, 151);
        EXPECT_EQ(player->defense, 115);
        EXPECT_EQ(player->spDefense, 126);
    }
}

SINGLE_BATTLE_TEST("Power Construct never triggers at one HP on fixed-HP Shedinja")
{
    GIVEN {
        PLAYER(SPECIES_SHEDINJA) { Ability(ABILITY_POWER_CONSTRUCT); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
    } THEN {
        EXPECT_EQ(player->maxHP, 1);
        EXPECT_EQ(player->hp, 1);
        EXPECT_EQ(*ConstructState(0), 0);
    }
}

SINGLE_BATTLE_TEST("Power Construct unscaled and scaled grants can exceed one byte")
{
    bool32 maxed;
    PARAMETRIZE { maxed = FALSE; }
    PARAMETRIZE { maxed = TRUE; }
    GIVEN {
        PLAYER(SPECIES_ZYGARDE_10_POWER_CONSTRUCT) { CONSTRUCT_IVS; Level(100); HP(1); DynamaxLevel(10); Ability(ABILITY_POWER_CONSTRUCT); }
        OPPONENT(SPECIES_GENGAR);
    } WHEN {
        if (maxed)
            TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        else
            TURN {}
    } THEN {
        EXPECT_EQ(player->maxHP, maxed ? 1146 : 573);
        EXPECT_EQ(player->hp, maxed ? 650 : 325);
    }
}

SINGLE_BATTLE_TEST("Power Construct spent Ditto can copy the same constructed snapshot again after reentry")
{
    u32 lastTurn;
    PARAMETRIZE { lastTurn = 2; }
    PARAMETRIZE { lastTurn = 4; }
    PARAMETRIZE { lastTurn = 5; }
    PARAMETRIZE { lastTurn = 7; }

    GIVEN {
        PLAYER(SPECIES_DITTO) { CONSTRUCT_IVS; Level(50); HP(60); Ability(ABILITY_LIMBER); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_PIKACHU) { CONSTRUCT_IVS; Level(50); HP(55); Ability(ABILITY_POWER_CONSTRUCT); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_TRANSFORM); }
        if (lastTurn >= 4)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
        if (lastTurn >= 5)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        if (lastTurn == 7)
        {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_POWER_CONSTRUCT);
        NOT ABILITY_POPUP(player, ABILITY_POWER_CONSTRUCT);
    } THEN {
        bool32 copied = lastTurn == 2 || lastTurn == 5;
        EXPECT_EQ(opponent->hp, 98);
        EXPECT_EQ(opponent->maxHP, 153);
        EXPECT_EQ(opponent->defense, 102);
        EXPECT_EQ(opponent->spDefense, 110);
        EXPECT_EQ(player->hp, 60);
        EXPECT_EQ(player->maxHP, 123);
        EXPECT_EQ(player->species, copied ? SPECIES_PIKACHU : SPECIES_DITTO);
        EXPECT_EQ(player->ability, copied ? ABILITY_POWER_CONSTRUCT : ABILITY_LIMBER);
        EXPECT_EQ(player->defense, copied ? 102 : 68);
        EXPECT_EQ(player->spDefense, copied ? 110 : 68);
        EXPECT(*ConstructState(0) & CONSTRUCT_SPENT);
        EXPECT_EQ(!!(*ConstructState(0) & CONSTRUCT_COPY), copied);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_COPIED), copied);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_SPENT), !copied);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_CONSTRUCT_ACTIVE), 0);
    }
}
