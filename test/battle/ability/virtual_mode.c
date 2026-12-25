#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_script_commands.h"

TEST("Virtual modes round the final BST bonus at knots, half ties and tails")
{
    static const u16 knots[][2] = {
        {200, 150}, {250, 130}, {300, 110}, {350, 95}, {400, 80},
        {450, 67}, {480, 60}, {500, 55}, {550, 42}, {600, 30},
        {650, 20}, {700, 10}, {750, 5},
    };
    for (u32 i = 0; i < ARRAY_COUNT(knots); i++)
    {
        // Both immediate neighbors round to the same value at every knot.
        for (s32 offset = -1; offset <= 1; offset++)
            EXPECT_EQ(GetVirtualModeBonus(knots[i][0] + offset), knots[i][1]);
    }
    EXPECT_EQ(GetVirtualModeBonus(0), 150);
    EXPECT_EQ(GetVirtualModeBonus(1125), 5);
    EXPECT_EQ(GetVirtualModeBonus(325), 103);
    EXPECT_EQ(GetVirtualModeBonus(425), 74);
    EXPECT_EQ(GetVirtualModeBonus(490), 58);
    EXPECT_EQ(GetVirtualModeBonus(525), 49);
    EXPECT_EQ(GetVirtualModeBonus(745), 6);
    EXPECT_EQ(GetZenModeSpeedCost(0), 0);
    EXPECT_EQ(GetZenModeSpeedCost(1), 0);
    EXPECT_EQ(GetZenModeSpeedCost(2), 1);
    EXPECT_EQ(GetZenModeSpeedCost(3), 1);
    EXPECT_EQ(GetZenModeSpeedCost(4), 2);
    EXPECT_EQ(GetZenModeSpeedCost(93), 39);
    EXPECT_EQ(GetZenModeSpeedCost(95), 40);
    EXPECT_EQ(GetZenModeSpeedCost(200), 40);
}

TEST("Virtual modes conserve the budget on every eligible linked form")
{
    u32 bases[NUM_STATS];
    EXPECT(!CalculateVirtualModeBases(SPECIES_NONE, ABILITY_ZEN_MODE, bases));
    EXPECT(!CalculateVirtualModeBases(SPECIES_GARCHOMP, ABILITY_NONE, bases));
    for (enum Species species = SPECIES_NONE + 1; species < NUM_SPECIES; species++)
    {
        if (!IsSpeciesEnabled(species))
            continue;

        u32 natural[NUM_STATS], bst = 0;
        for (u32 stat = 0; stat < NUM_STATS; stat++)
        {
            natural[stat] = GetSpeciesBaseStat(species, stat);
            bst += natural[stat];
        }

        for (u32 rage = 0; rage < 2; rage++)
        {
            enum Ability ability = rage ? ABILITY_RAGE_MODE : ABILITY_ZEN_MODE;
            bool32 eligible = CalculateVirtualModeBases(species, ability, bases);
            if (species == SPECIES_DARMANITAN_ZEN || species == SPECIES_DARMANITAN_GALAR_ZEN
             || species == (rage ? SPECIES_DARMANITAN_GALAR_STANDARD : SPECIES_DARMANITAN_STANDARD))
            {
                EXPECT(!eligible);
                continue;
            }

            EXPECT(eligible);
            u32 total = 0;
            for (u32 stat = 0; stat < NUM_STATS; stat++)
                total += bases[stat];
            EXPECT_EQ(total, bst + GetVirtualModeBonus(bst));
            EXPECT_EQ(bases[STAT_HP], natural[STAT_HP]);
            EXPECT_EQ(bases[rage ? STAT_DEF : STAT_ATK], natural[rage ? STAT_DEF : STAT_ATK]);
            EXPECT_EQ(bases[rage ? STAT_SPDEF : STAT_SPATK], natural[rage ? STAT_SPDEF : STAT_SPATK]);
            EXPECT_GE(bases[STAT_SPEED], 1);
        }
    }
}

TEST("Virtual modes allocate odd points, preserve wide bases and distinguish opposite regions")
{
    static const struct {
        enum Species species;
        enum Ability ability;
        u16 expected[NUM_STATS];
    } cases[] = {
        // HP, Attack, Defense, Speed, Special Attack, Special Defense
        {SPECIES_ALAKAZAM, ABILITY_ZEN_MODE, {55, 50, 93, 80, 135, 142}},
        {SPECIES_SHEDINJA, ABILITY_ZEN_MODE, {1, 90, 121, 23, 30, 107}},
        {SPECIES_WARTORTLE, ABILITY_ZEN_MODE, {59, 63, 132, 34, 65, 131}},
        {SPECIES_SHUCKLE, ABILITY_ZEN_MODE, {20, 10, 258, 3, 10, 258}},
        {SPECIES_ETERNATUS_ETERNAMAX, ABILITY_ZEN_MODE, {255, 115, 273, 90, 125, 272}},
        {SPECIES_GARCHOMP, ABILITY_RAGE_MODE, {108, 140, 95, 122, 80, 85}},
        {SPECIES_ALAKAZAM, ABILITY_RAGE_MODE, {55, 50, 45, 157, 153, 95}},
        {SPECIES_KAKUNA, ABILITY_RAGE_MODE, {45, 50, 50, 134, 49, 25}},
        {SPECIES_REGIELEKI, ABILITY_RAGE_MODE, {80, 106, 50, 223, 106, 50}},
        {SPECIES_DARMANITAN_GALAR_STANDARD, ABILITY_ZEN_MODE, {105, 140, 105, 55, 30, 105}},
        {SPECIES_DARMANITAN_STANDARD, ABILITY_RAGE_MODE, {105, 160, 55, 135, 30, 55}},
    };

    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        u32 bases[NUM_STATS];
        EXPECT(CalculateVirtualModeBases(cases[i].species, cases[i].ability, bases));
        for (u32 stat = 0; stat < NUM_STATS; stat++)
            EXPECT_EQ(bases[stat], cases[i].expected[stat]);
    }
}

SINGLE_BATTLE_TEST("Virtual modes cycle without drift or changes to HP, typing, stages or party stats")
{
    enum Species species;
    enum Ability ability;
    u32 atk, def, speed, spAtk, spDef;
    PARAMETRIZE { species = SPECIES_SHUCKLE; ability = ABILITY_ZEN_MODE; atk = 10; def = 258; speed = 3; spAtk = 10; spDef = 258; }
    PARAMETRIZE { species = SPECIES_SHEDINJA; ability = ABILITY_RAGE_MODE; atk = 135; def = 45; speed = 131; spAtk = 30; spDef = 30; }
    PARAMETRIZE { species = SPECIES_ALAKAZAM; ability = ABILITY_RAGE_MODE; atk = 50; def = 45; speed = 157; spAtk = 153; spDef = 95; }
    PARAMETRIZE { species = SPECIES_KAKUNA; ability = ABILITY_RAGE_MODE; atk = 50; def = 50; speed = 134; spAtk = 49; spDef = 25; }

    GIVEN {
        PLAYER(species) {
            Ability(ability); Nature(NATURE_HARDY);
            AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); SpeedIV(31); Level(50);
            // Avoid the runner's synthetic turn-order speeds.
            Speed(GetSpeciesBaseStat(species, STAT_SPEED) + 20);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWORDS_DANCE); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
        struct BattlePokemon original = *player;
        if (species == SPECIES_SHEDINJA)
            EXPECT_EQ(player->maxHP, 1);
        for (u32 i = 0; i < 4; i++)
        {
            EXPECT(ApplyVirtualModeStats(B_BATTLER_0, mon));
            EXPECT(!ApplyVirtualModeStats(B_BATTLER_0, mon));
            EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ability);
            EXPECT_EQ(player->attack, atk + 20);
            EXPECT_EQ(player->defense, def + 20);
            EXPECT_EQ(player->speed, speed + 20);
            EXPECT_EQ(player->spAttack, spAtk + 20);
            EXPECT_EQ(player->spDefense, spDef + 20);
            EXPECT_EQ(player->hp, original.hp);
            EXPECT_EQ(player->maxHP, original.maxHP);
            EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
            for (u32 j = 0; j < 3; j++)
                EXPECT_EQ(player->types[j], original.types[j]);
            EXPECT(ReleaseVirtualModeStats(B_BATTLER_0, mon));
            EXPECT(!ReleaseVirtualModeStats(B_BATTLER_0, mon));
            EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_NONE);
            EXPECT_EQ(player->attack, original.attack);
            EXPECT_EQ(player->defense, original.defense);
            EXPECT_EQ(player->speed, original.speed);
            EXPECT_EQ(player->spAttack, original.spAttack);
            EXPECT_EQ(player->spDefense, original.spDefense);
            EXPECT_EQ(player->hp, original.hp);
            EXPECT_EQ(player->maxHP, original.maxHP);
            for (u32 j = 0; j < NUM_BATTLE_STATS; j++)
                EXPECT_EQ(player->statStages[j], original.statStages[j]);
            for (u32 stat = 0; stat < NUM_STATS; stat++)
                EXPECT_EQ(GetMonData(mon, MON_DATA_MAX_HP + stat), stat == STAT_HP ? original.maxHP : GetSpeciesBaseStat(species, stat) + 20);
        }
    }
}

SINGLE_BATTLE_TEST("Virtual modes use effective nature, IVs, EVs and hyper training on both edges")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); DefenseIV(0); SpDefenseIV(17); SpeedIV(31); Level(50); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_IRON_DEFENSE); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        struct Pokemon mon = gParties[B_TRAINER_PLAYER][0];
        u32 nature = NATURE_TIMID, trained = TRUE, ev = 252;
        SetMonData(&mon, MON_DATA_HIDDEN_NATURE, &nature);
        SetMonData(&mon, MON_DATA_HYPER_TRAINED_DEF, &trained);
        SetMonData(&mon, MON_DATA_SPEED_EV, &ev);
        EXPECT(ApplyVirtualModeStats(B_BATTLER_0, &mon));
        EXPECT_EQ(player->defense, 150);
        EXPECT_EQ(player->spDefense, 133);
        EXPECT_EQ(player->speed, 125);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 2);
        // Haze calls this same stage reset.
        EXPECT(TryResetBattlerStatChanges(B_BATTLER_0));
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->defense, 150);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_ZEN_MODE);
        EXPECT(ReleaseVirtualModeStats(B_BATTLER_0, &mon));
        EXPECT_EQ(player->defense, 115);
        EXPECT_EQ(player->spDefense, 98);
        EXPECT_EQ(player->speed, 169);
    }
}

SINGLE_BATTLE_TEST("Virtual modes protect independent split and Speed Swap values on both sides")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_RAGE_MODE); }
    } WHEN {
        TURN { MOVE(player, MOVE_GUARD_SPLIT); MOVE(opponent, MOVE_POWER_SPLIT); }
        TURN { MOVE(player, MOVE_SPEED_SWAP); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        struct BattlePokemon original = *player;
        u32 speed = opponent->speed;
        for (enum BattlerId i = B_BATTLER_0; i <= B_BATTLER_1; i++)
        {
            EXPECT(ApplyVirtualModeStats(i, GetBattlerMon(i)));
            EXPECT_EQ(gBattleMons[i].defense, original.defense);
            EXPECT_EQ(gBattleMons[i].spDefense, original.spDefense);
            EXPECT_EQ(gBattleMons[i].attack, original.attack);
            EXPECT_EQ(gBattleMons[i].spAttack, original.spAttack);
            EXPECT_EQ(gBattleMons[i].speed, i == B_BATTLER_0 ? original.speed : speed);
            EXPECT(ReleaseVirtualModeStats(i, GetBattlerMon(i)));
            EXPECT_EQ(gBattleMons[i].defense, original.defense);
            EXPECT_EQ(gBattleMons[i].spDefense, original.spDefense);
            EXPECT_EQ(gBattleMons[i].attack, original.attack);
            EXPECT_EQ(gBattleMons[i].spAttack, original.spAttack);
            EXPECT_EQ(gBattleMons[i].speed, i == B_BATTLER_0 ? original.speed : speed);
        }
    }
}

SINGLE_BATTLE_TEST("Virtual modes track logical Attack and Defense through Power Trick and either split order")
{
    enum Ability ability;
    enum Move split;
    bool32 trickFirst;
    PARAMETRIZE { ability = ABILITY_ZEN_MODE;  split = MOVE_POWER_SPLIT; trickFirst = FALSE; }
    PARAMETRIZE { ability = ABILITY_ZEN_MODE;  split = MOVE_POWER_SPLIT; trickFirst = TRUE; }
    PARAMETRIZE { ability = ABILITY_RAGE_MODE; split = MOVE_GUARD_SPLIT; trickFirst = FALSE; }
    PARAMETRIZE { ability = ABILITY_RAGE_MODE; split = MOVE_GUARD_SPLIT; trickFirst = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) {
            Ability(ability); Nature(NATURE_HARDY);
            AttackIV(31); DefenseIV(31); SpDefenseIV(31); Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, trickFirst ? MOVE_POWER_TRICK : split); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, trickFirst ? split : MOVE_POWER_TRICK); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        struct BattlePokemon original = *player;
        EXPECT(player->volatiles.powerTrick);
        EXPECT(ApplyVirtualModeStats(B_BATTLER_0, GetBattlerMon(B_BATTLER_0)));
        EXPECT_EQ(player->attack, ability == ABILITY_ZEN_MODE && !trickFirst ? 150 : original.attack);
        EXPECT_EQ(player->defense, ability == ABILITY_RAGE_MODE && !trickFirst ? 160 : original.defense);
        EXPECT_EQ(player->spDefense, ability == ABILITY_ZEN_MODE ? 140 : original.spDefense);
        EXPECT_EQ(player->spAttack, original.spAttack);
        EXPECT(ReleaseVirtualModeStats(B_BATTLER_0, GetBattlerMon(B_BATTLER_0)));
        EXPECT_EQ(player->attack, original.attack);
        EXPECT_EQ(player->defense, original.defense);
        EXPECT_EQ(player->spDefense, original.spDefense);
        EXPECT_EQ(player->spAttack, original.spAttack);
    }
}

SINGLE_BATTLE_TEST("Virtual modes distinguish owned states and release by recorded identity after ability replacement")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        struct BattlerState *state = &gBattleStruct->battlerState[B_BATTLER_0];
        struct Pokemon *mon = GetBattlerMon(B_BATTLER_0);
        struct BattlePokemon original = *player;
        EXPECT(state->virtualMode == VIRTUAL_MODE_INACTIVE);
        EXPECT(ApplyVirtualModeStats(B_BATTLER_0, mon));
        EXPECT(state->virtualMode == VIRTUAL_ZEN);
        state->virtualMode = VIRTUAL_ZEN_OWNS_PSYCHIC;
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_ZEN_MODE);
        gBattleMons[B_BATTLER_0].ability = ABILITY_RAGE_MODE;
        EXPECT(!ApplyVirtualModeStats(B_BATTLER_0, mon));
        EXPECT(ReleaseVirtualModeStats(B_BATTLER_0, mon));
        EXPECT_EQ(player->defense, original.defense);
        EXPECT(ApplyVirtualModeStats(B_BATTLER_0, mon));
        EXPECT(state->virtualMode == VIRTUAL_RAGE);
        state->virtualMode = VIRTUAL_RAGE_OWNS_FIRE;
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_RAGE_MODE);
        u32 speed = player->speed;
        ResetVirtualModeState(B_BATTLER_0);
        EXPECT(state->virtualMode == VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->speed, speed);
        EXPECT_EQ(player->ability, ABILITY_RAGE_MODE);
    }
}
