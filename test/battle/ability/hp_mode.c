#include "global.h"
#include "test/battle.h"
#include "battle_util.h"

SINGLE_BATTLE_TEST("HP modes resolve even and odd thresholds before the next action")
{
    u32 maxHP, initial;
    PARAMETRIZE { maxHP = 200; initial = 150; }
    PARAMETRIZE { maxHP = 201; initial = 150; }
    PARAMETRIZE { maxHP = 201; initial = 151; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(maxHP); HP(initial); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        HP_BAR(player, damage: 50);
        if (initial == 150) {
            ABILITY_POPUP(player, ABILITY_RAGE_MODE);
            MESSAGE("Rage Mode triggered!");
        }
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
    } THEN {
        EXPECT_EQ(player->hp, initial - 50);
        EXPECT_EQ(player->maxHP, maxHP);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), initial == 150 ? ABILITY_RAGE_MODE : ABILITY_NONE);
        EXPECT_EQ(player->types[2], initial == 150 ? TYPE_FIRE : TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("HP modes wait for every strike including Parental Bond before native or virtual activation")
{
    enum Species species;
    bool32 bond;
    PARAMETRIZE { species = SPECIES_DARMANITAN; bond = FALSE; }
    PARAMETRIZE { species = SPECIES_GARCHOMP; bond = FALSE; }
    PARAMETRIZE { species = SPECIES_DARMANITAN; bond = TRUE; }
    PARAMETRIZE { species = SPECIES_GARCHOMP; bond = TRUE; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ZEN_MODE); MaxHP(500); HP(251); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(bond ? ABILITY_PARENTAL_BOND : ABILITY_SKILL_LINK); }
    } WHEN {
        TURN { MOVE(opponent, bond ? MOVE_SCRATCH : MOVE_DOUBLE_SLAP); MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        for (u32 hit = 0; hit < (bond ? 2 : 5); hit++) {
            NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
            HP_BAR(player);
        }
        ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        if (species == SPECIES_DARMANITAN)
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Zen Mode triggered!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
    } THEN {
        EXPECT_EQ(player->species, species == SPECIES_DARMANITAN ? SPECIES_DARMANITAN_ZEN : species);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), species == SPECIES_DARMANITAN ? ABILITY_NONE : ABILITY_ZEN_MODE);
    }
}

SINGLE_BATTLE_TEST("HP modes allow immediate Sitrus recovery to prevent a transient activation")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_DARMANITAN_GALAR; }
    PARAMETRIZE { species = SPECIES_GARCHOMP; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_RAGE_MODE); MaxHP(200); HP(125); Item(ITEM_SITRUS_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        HP_BAR(player, damage: 50);
        NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
        HP_BAR(player, damage: -50);
        NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
    } THEN {
        EXPECT_EQ(player->hp, 125);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes settle recoil and draining on the attacker before the defender acts")
{
    bool32 drain;
    PARAMETRIZE { drain = TRUE; }
    PARAMETRIZE { drain = FALSE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(400); HP(drain ? 200 : 201); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(player, drain ? MOVE_DRAIN_PUNCH : MOVE_DOUBLE_EDGE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        if (drain)
            MESSAGE("Rage Mode triggered!");
        HP_BAR(opponent);
        HP_BAR(player);
        if (drain)
            MESSAGE("Rage Mode ended!");
        else
            MESSAGE("Rage Mode triggered!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
        NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
    } THEN {
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), drain ? ABILITY_NONE : ABILITY_RAGE_MODE);
    }
}

SINGLE_BATTLE_TEST("HP modes retain the active edge when Life Orb cancels a small drain")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); MaxHP(500); HP(250); Item(ITEM_LIFE_ORB); }
        OPPONENT(SPECIES_WOBBUFFET) { SpDefense(500); }
    } WHEN {
        TURN { MOVE(player, MOVE_ABSORB); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Zen Mode triggered!");
        HP_BAR(opponent);
        HP_BAR(player);
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        HP_BAR(player);
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
    } THEN {
        EXPECT_LE(player->hp, 250);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_ZEN_MODE);
    }
}

SINGLE_BATTLE_TEST("HP modes cycle across separate moves without accumulating stat changes")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); DefenseIV(31); Level(50); Speed(110); MaxHP(200); HP(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); Speed(300); }
    } WHEN {
        for (u32 turn = 0; turn < 3; turn++) {
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); MOVE(player, MOVE_RECOVER); }
        }
    } SCENE {
        for (u32 turn = 0; turn < 3; turn++) {
            HP_BAR(player, damage: 100);
            MESSAGE("Zen Mode triggered!");
            ANIMATION(ANIM_TYPE_MOVE, MOVE_RECOVER, player);
            HP_BAR(player, damage: -100);
            MESSAGE("Zen Mode ended!");
        }
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
    } THEN {
        EXPECT_EQ(player->defense, 115);
        EXPECT_EQ(player->hp, 200);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes resolve sand damage and Leftovers as distinct residual events")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ZEN_MODE); MaxHP(160); HP(85); Item(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_GEODUDE);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SANDSTORM); }
    } SCENE {
        HP_BAR(player, damage: 10);
        MESSAGE("Zen Mode triggered!");
        HP_BAR(player, damage: -10);
        MESSAGE("Zen Mode ended!");
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
    } THEN {
        EXPECT_EQ(player->hp, 85);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes check poison and burn after any immediate berry healing")
{
    u32 status;
    enum Item item;
    PARAMETRIZE { status = STATUS1_POISON; item = ITEM_NONE; }
    PARAMETRIZE { status = STATUS1_BURN; item = ITEM_NONE; }
    PARAMETRIZE { status = STATUS1_POISON; item = ITEM_SITRUS_BERRY; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(160); HP(85); Status1(status); Item(item); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        HP_BAR(player);
        if (item == ITEM_NONE) {
            MESSAGE("Rage Mode triggered!");
        } else {
            NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
            HP_BAR(player, damage: -40);
        }
        NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
    } THEN {
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), item == ITEM_NONE ? ABILITY_RAGE_MODE : ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes wait for both halves of Leech Seed before reconciling both holders")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); MaxHP(160); HP(90); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_RAGE_MODE); MaxHP(160); HP(70); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_LEECH_SEED); }
    } SCENE {
        MESSAGE("Rage Mode triggered!");
        HP_BAR(player, damage: 20);
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        HP_BAR(opponent, damage: -20);
        ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        MESSAGE("Zen Mode triggered!");
        ABILITY_POPUP(opponent, ABILITY_RAGE_MODE);
        MESSAGE("Rage Mode ended!");
    } THEN {
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_ZEN_MODE);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_1), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes release after Wish and reactivate on later poison damage")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); MaxHP(160); HP(35); Status1(STATUS1_POISON); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_WISH); }
        TURN {}
    } SCENE {
        MESSAGE("Zen Mode triggered!");
        HP_BAR(player, damage: 20);
        HP_BAR(player, damage: -80);
        MESSAGE("Zen Mode ended!");
        HP_BAR(player, damage: 20);
        MESSAGE("Zen Mode triggered!");
    }
}

SINGLE_BATTLE_TEST("HP modes evaluate native and virtual entrants after both hazards and before a pending move")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_DARMANITAN; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(species) { Ability(ABILITY_ZEN_MODE); MaxHP(160); HP(95); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SPIKES); }
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_STEALTH_ROCK, opponent);
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        HP_BAR(player, damage: 20);
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        HP_BAR(player, damage: species == SPECIES_DARMANITAN ? 40 : 20);
        ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        MESSAGE("Zen Mode triggered!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
    } THEN {
        EXPECT_EQ(player->species, species == SPECIES_DARMANITAN ? SPECIES_DARMANITAN_ZEN : species);
    }
}

SINGLE_BATTLE_TEST("HP modes never activate for an entrant knocked out by hazards")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SPIKES); }
        TURN { SWITCH(player, 1); SEND_OUT(player, 2); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_RAGE_MODE);
        }
        SEND_IN_MESSAGE("Wobbuffet");
        NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_WOBBUFFET);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes never activate for a weakened entrant ejected by Sticky Web")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); Item(ITEM_EJECT_PACK); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_STICKY_WEB); }
        TURN { SWITCH(player, 1); SEND_OUT(player, 2); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
        ITEM_POPUP(player, ITEM_EJECT_PACK);
        NOT ABILITY_POPUP(player, ABILITY_RAGE_MODE);
        SEND_IN_MESSAGE("Wobbuffet");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_WOBBUFFET);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes apply a copied ability immediately and clear it on departure")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { ability = ABILITY_RAGE_MODE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ROUGH_SKIN); SpeedIV(31); Level(50); Speed(122); HP(1); }
        PLAYER(SPECIES_WYNAUT) { Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); Speed(5); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ROLE_PLAY, player);
        ABILITY_POPUP(player, ability);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
        SEND_IN_MESSAGE("Wynaut");
        SEND_IN_MESSAGE("Garchomp");
        NOT ABILITY_POPUP(player, ability);
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_ROUGH_SKIN);
        EXPECT_EQ(player->speed, GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPEED));
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes retain acquired native identity on activation and healing")
{
    GIVEN {
        PLAYER(SPECIES_DARMANITAN_GALAR) { Ability(ABILITY_TELEPATHY); MaxHP(200); HP(80); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_RAGE_MODE); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY); MOVE(opponent, MOVE_HEAL_PULSE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ROLE_PLAY, player);
        ABILITY_POPUP(player, ABILITY_RAGE_MODE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Rage Mode triggered!");
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_RAGE_MODE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Rage Mode ended!");
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_RAGE_MODE);
        EXPECT_EQ(player->species, SPECIES_DARMANITAN_GALAR_STANDARD);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("HP modes use Standard bases for the opposite region and never animate a native replacement")
{
    enum Species species;
    enum Ability ability;
    PARAMETRIZE { species = SPECIES_DARMANITAN_STANDARD; ability = ABILITY_RAGE_MODE; }
    PARAMETRIZE { species = SPECIES_DARMANITAN_GALAR_STANDARD; ability = ABILITY_ZEN_MODE; }
    GIVEN {
        PLAYER(species) {
            Ability(ability); AttackIV(31); DefenseIV(31); SpAttackIV(31); SpeedIV(31); Level(50); HP(1);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(player, ability);
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    } THEN {
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ability);
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(player->types[2], ability == ABILITY_ZEN_MODE ? TYPE_PSYCHIC : TYPE_MYSTERY);
        EXPECT_EQ(player->attack, ability == ABILITY_RAGE_MODE ? 180 : 160);
        EXPECT_EQ(player->defense, ability == ABILITY_RAGE_MODE ? 75 : 125);
        EXPECT_EQ(player->speed, ability == ABILITY_RAGE_MODE ? 155 : 75);
        EXPECT_EQ(player->spAttack, 50);
    }
}

SINGLE_BATTLE_TEST("HP modes preserve current overwrite restrictions and release on legal ability loss")
{
    bool32 native;
    PARAMETRIZE { native = FALSE; }
    PARAMETRIZE { native = TRUE; }
    GIVEN {
        PLAYER(native ? SPECIES_DARMANITAN : SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); HP(1); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(500); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SIMPLE_BEAM); MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Zen Mode triggered!");
        if (gAbilitiesInfo[ABILITY_ZEN_MODE].cantBeOverwritten) {
            MESSAGE("But it failed!");
            NOT MESSAGE("Zen Mode ended!");
        } else {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SIMPLE_BEAM, opponent);
            MESSAGE("Zen Mode ended!");
        }
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    } THEN {
        bool32 retained = gAbilitiesInfo[ABILITY_ZEN_MODE].cantBeOverwritten;
        EXPECT_EQ(player->ability, retained ? ABILITY_ZEN_MODE : ABILITY_SIMPLE);
        EXPECT_EQ(player->types[2], retained && !native ? TYPE_PSYCHIC : TYPE_MYSTERY);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), retained && !native ? ABILITY_ZEN_MODE : ABILITY_NONE);
        if (native)
            EXPECT_EQ(player->species, retained ? SPECIES_DARMANITAN_ZEN : SPECIES_DARMANITAN_STANDARD);
        else if (!retained)
            EXPECT_EQ(player->defense, GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF));
    }
}

SINGLE_BATTLE_TEST("HP modes respect Gas immunity, Ability Shield and fresh activation after legal suppression")
{
    enum Item item;
    bool32 native;
    PARAMETRIZE { item = ITEM_NONE; native = FALSE; }
    PARAMETRIZE { item = ITEM_NONE; native = TRUE; }
    PARAMETRIZE { item = ITEM_ABILITY_SHIELD; native = FALSE; }
    GIVEN {
        PLAYER(native ? SPECIES_DARMANITAN_GALAR : SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); Item(item); }
        OPPONENT(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { SWITCH(opponent, 1); MOVE(player, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 0); MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Rage Mode triggered!");
        ABILITY_POPUP(opponent, ABILITY_NEUTRALIZING_GAS);
        if (!gAbilitiesInfo[ABILITY_RAGE_MODE].cantBeSuppressed && item == ITEM_NONE) {
            MESSAGE("Rage Mode ended!");
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
            MESSAGE("Rage Mode triggered!");
        } else {
            NOT MESSAGE("Rage Mode ended!");
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
            NOT MESSAGE("Rage Mode triggered!");
        }
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_RAGE_MODE);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), native ? ABILITY_NONE : ABILITY_RAGE_MODE);
        if (native)
            EXPECT_EQ(player->species, SPECIES_DARMANITAN_GALAR_ZEN);
    }
}

SINGLE_BATTLE_TEST("HP modes clear on faint and activate again after Revival Blessing and reentry")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); MaxHP(200); HP(1); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Zen Mode triggered!");
        MESSAGE("Garchomp fainted!");
        SEND_IN_MESSAGE("Pawmot");
        NOT ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        SEND_IN_MESSAGE("Garchomp");
        MESSAGE("Zen Mode triggered!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
    } THEN {
        EXPECT_EQ(player->hp, 100);
        EXPECT_EQ(player->types[2], TYPE_PSYCHIC);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_ZEN_MODE);
    }
}

SINGLE_BATTLE_TEST("HP modes do not pass to a replacement via Baton Pass or Roar")
{
    bool32 baton;
    PARAMETRIZE { baton = TRUE; }
    PARAMETRIZE { baton = FALSE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); AttackIV(0); Level(50); HP(1); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        if (baton) {
            TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 1); }
        } else {
            TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_ROAR); }
        }
    } SCENE {
        MESSAGE("Rage Mode triggered!");
        NOT MESSAGE("Rage Mode ended!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_WOBBUFFET);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
        EXPECT_EQ(player->attack, GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_ATK));
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK), 135);
    }
}

SINGLE_BATTLE_TEST("HP modes restore Standard before an eligible opposite mode after a legal exchange")
{
    GIVEN {
        PLAYER(SPECIES_DARMANITAN_STANDARD) { Ability(ABILITY_ZEN_MODE); AttackIV(31); DefenseIV(31); Level(50); HP(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_RAGE_MODE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
    } SCENE {
        MESSAGE("Zen Mode triggered!");
        if (gAbilitiesInfo[ABILITY_ZEN_MODE].cantBeSwapped) {
            MESSAGE("But it failed!");
            NOT MESSAGE("Zen Mode ended!");
        } else {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, player);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            MESSAGE("Zen Mode ended!");
            MESSAGE("Rage Mode triggered!");
        }
    } THEN {
        if (gAbilitiesInfo[ABILITY_ZEN_MODE].cantBeSwapped) {
            EXPECT_EQ(player->species, SPECIES_DARMANITAN_ZEN);
            EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
        } else {
            EXPECT_EQ(player->species, SPECIES_DARMANITAN_STANDARD);
            EXPECT_EQ(player->ability, ABILITY_RAGE_MODE);
            EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_RAGE_MODE);
            EXPECT_EQ(player->attack, 180);
            EXPECT_EQ(player->defense, 75);
        }
    }
}

DOUBLE_BATTLE_TEST("HP modes reorder only pending actions in dynamic Speed generations")
{
    u32 gen;
    PARAMETRIZE { gen = GEN_7; }
    PARAMETRIZE { gen = GEN_8; }
    GIVEN {
        WITH_CONFIG(B_RECALC_TURN_AFTER_ACTIONS, gen);
        PLAYER(SPECIES_WYNAUT) { Speed(200); }
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); SpeedIV(31); Level(50); Speed(122); MaxHP(200); HP(150); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); Speed(250); }
        OPPONENT(SPECIES_CHANSEY) { Speed(130); }
    } WHEN {
        TURN {
            MOVE(opponentLeft, MOVE_SEISMIC_TOSS, target: playerRight);
            MOVE(playerLeft, MOVE_CELEBRATE);
            MOVE(opponentRight, MOVE_CELEBRATE);
            MOVE(playerRight, MOVE_CELEBRATE);
        }
    } SCENE {
        HP_BAR(playerRight, damage: 50);
        ABILITY_POPUP(playerRight, ABILITY_RAGE_MODE);
        MESSAGE("Rage Mode triggered!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, playerLeft);
        if (gen >= GEN_8) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, playerRight);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponentRight);
        } else {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponentRight);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, playerRight);
        }
        NOT ABILITY_POPUP(playerRight, ABILITY_RAGE_MODE);
    } THEN {
        EXPECT_EQ(playerRight->speed, 142);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_2), ABILITY_RAGE_MODE);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

DOUBLE_BATTLE_TEST("HP modes respect Trick Room while slowing an opposing battler")
{
    GIVEN {
        WITH_CONFIG(B_RECALC_TURN_AFTER_ACTIONS, GEN_8);
        PLAYER(SPECIES_WYNAUT) { Level(50); Speed(10); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_CHANSEY) { Speed(150); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); SpeedIV(31); Level(50); Speed(122); MaxHP(200); HP(150); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_TRICK_ROOM); }
        TURN { MOVE(playerLeft, MOVE_SEISMIC_TOSS, target: opponentRight); }
    } SCENE {
        HP_BAR(opponentRight, damage: 50);
        ABILITY_POPUP(opponentRight, ABILITY_ZEN_MODE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponentRight);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, playerRight);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponentLeft);
    } THEN {
        EXPECT_EQ(opponentRight->speed, 82);
    }
}

DOUBLE_BATTLE_TEST("HP modes respect priority even when Rage becomes faster")
{
    GIVEN {
        WITH_CONFIG(B_RECALC_TURN_AFTER_ACTIONS, GEN_8);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); SpeedIV(31); Level(50); Speed(122); MaxHP(500); HP(251); }
        PLAYER(SPECIES_WYNAUT) { Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(200); }
        OPPONENT(SPECIES_CHANSEY) { Speed(130); }
    } WHEN {
        TURN {
            MOVE(opponentLeft, MOVE_EXTREME_SPEED, target: playerLeft);
            MOVE(opponentRight, MOVE_QUICK_ATTACK, target: playerRight);
        }
    } SCENE {
        HP_BAR(playerLeft);
        ABILITY_POPUP(playerLeft, ABILITY_RAGE_MODE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_QUICK_ATTACK, opponentRight);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, playerLeft);
    } THEN {
        EXPECT_EQ(playerLeft->speed, 142);
    }
}

SINGLE_BATTLE_TEST("HP modes keep split pairs and exchanged Speed on activation and healing")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { ability = ABILITY_RAGE_MODE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ability); MaxHP(200); HP(150); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(75); Level(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_POWER_SPLIT); MOVE(opponent, MOVE_GUARD_SPLIT); }
        TURN { MOVE(player, MOVE_SPEED_SWAP); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(opponent, MOVE_HEAL_PULSE); }
    } SCENE {
        HP_BAR(player, damage: 50);
        ABILITY_POPUP(player, ability);
        HP_BAR(player, damage: -100);
        ABILITY_POPUP(player, ability);
    } THEN {
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ(player->defense, opponent->defense);
        EXPECT_EQ(player->spAttack, opponent->spAttack);
        EXPECT_EQ(player->spDefense, opponent->spDefense);
        EXPECT_EQ(player->speed, 75);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
    }
}

DOUBLE_BATTLE_TEST("HP modes present both spread targets only after all damage is settled")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(500); }
        PLAYER(SPECIES_CHANSEY) { Speed(400); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); MaxHP(500); HP(251); Speed(200); }
        OPPONENT(SPECIES_DARMANITAN_GALAR) { Ability(ABILITY_RAGE_MODE); MaxHP(500); HP(251); Speed(150); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SWIFT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SWIFT, playerLeft);
        HP_BAR(opponentLeft);
        NOT ABILITY_POPUP(opponentLeft, ABILITY_ZEN_MODE);
        HP_BAR(opponentRight);
        ABILITY_POPUP(opponentLeft, ABILITY_ZEN_MODE);
        MESSAGE("Zen Mode triggered!");
        ABILITY_POPUP(opponentRight, ABILITY_RAGE_MODE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponentRight);
        MESSAGE("Rage Mode triggered!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, playerRight);
        NONE_OF {
            ABILITY_POPUP(opponentLeft, ABILITY_ZEN_MODE);
            ABILITY_POPUP(opponentRight, ABILITY_RAGE_MODE);
        }
    } THEN {
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_1), ABILITY_ZEN_MODE);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_3), ABILITY_NONE);
        EXPECT_EQ(opponentRight->species, SPECIES_DARMANITAN_GALAR_ZEN);
    }
}

SINGLE_BATTLE_TEST("HP modes preserve split stats and exchanged Speed across a native form copy")
{
    GIVEN {
        PLAYER(SPECIES_DARMANITAN_STANDARD) { Ability(ABILITY_ZEN_MODE); MaxHP(200); HP(150); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(75); Level(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_POWER_SPLIT); MOVE(opponent, MOVE_GUARD_SPLIT); }
        TURN { MOVE(player, MOVE_SPEED_SWAP); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } SCENE {
        HP_BAR(player, damage: 50);
        ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DARMANITAN_ZEN);
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ(player->defense, opponent->defense);
        EXPECT_EQ(player->spAttack, opponent->spAttack);
        EXPECT_EQ(player->spDefense, opponent->spDefense);
        EXPECT_EQ(player->speed, 75);
    }
}
