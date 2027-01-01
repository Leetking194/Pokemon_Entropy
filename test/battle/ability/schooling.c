#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "constants/battle_info.h"
#include "battle_main.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "battle_gfx_sfx_util.h"
#include "decompress.h"
#include "malloc.h"
#include "graphics.h"

bool32 SampleScrolledEffect(enum BattlerId battler, enum BattleInfoLabels label);
u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label);

SINGLE_BATTLE_TEST("Schooling switches Level 20+ Wishiwashi's form when HP is 25-percent or less at the end of the turn")
{
    u16 level;
    PARAMETRIZE { level = 19; }
    PARAMETRIZE { level = 20; }

    GIVEN {
        ASSUME(GetSpeciesBaseHP(SPECIES_WISHIWASHI_SOLO) == GetSpeciesBaseHP(SPECIES_WISHIWASHI_SCHOOL));
        PLAYER(SPECIES_WISHIWASHI_SOLO)
        {
            Level(level);
            HP(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP) / 2);
            Ability(ABILITY_SCHOOLING);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SUPER_FANG); }
    } SCENE {
        if (level >= 20)
        {
            ABILITY_POPUP(player, ABILITY_SCHOOLING);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        }
        MESSAGE("Wishiwashi used Celebrate!");
        MESSAGE("The opposing Wobbuffet used Super Fang!");
        HP_BAR(player);
        if (level >= 20)
        {
            ABILITY_POPUP(player, ABILITY_SCHOOLING);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_WISHIWASHI_SOLO);
    }
}

SINGLE_BATTLE_TEST("Schooling switches Level 20+ Wishiwashi's form when HP is over 25-percent before the first turn")
{
    u16 level;
    bool32 overQuarterHP;
    PARAMETRIZE { level = 19; overQuarterHP = FALSE; }
    PARAMETRIZE { level = 20; overQuarterHP = FALSE; }
    PARAMETRIZE { level = 19; overQuarterHP = TRUE; }
    PARAMETRIZE { level = 20; overQuarterHP = TRUE; }

    GIVEN {
        ASSUME(GetSpeciesBaseHP(SPECIES_WISHIWASHI_SOLO) == GetSpeciesBaseHP(SPECIES_WISHIWASHI_SCHOOL));
        PLAYER(SPECIES_WISHIWASHI_SOLO)
        {
            Level(level);
            HP(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP) / (overQuarterHP ? 2 : 4));
            Ability(ABILITY_SCHOOLING);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        if (level >= 20 && overQuarterHP)
        {
            ABILITY_POPUP(player, ABILITY_SCHOOLING);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        }
        MESSAGE("Wishiwashi used Celebrate!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
    } THEN {
        if (level >= 20 && overQuarterHP)
            EXPECT_EQ(player->species, SPECIES_WISHIWASHI_SCHOOL);
        else
            EXPECT_EQ(player->species, SPECIES_WISHIWASHI_SOLO);
    }
}

SINGLE_BATTLE_TEST("Schooling switches Level 20+ Wishiwashi's form when HP is healed above 25-percent")
{
    u16 level;
    PARAMETRIZE { level = 19; }
    PARAMETRIZE { level = 20; }

    GIVEN {
        ASSUME(GetSpeciesBaseHP(SPECIES_WISHIWASHI_SOLO) == GetSpeciesBaseHP(SPECIES_WISHIWASHI_SCHOOL));
        PLAYER(SPECIES_WISHIWASHI_SOLO)
        {
            Level(level);
            HP(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP) / 4);
            Ability(ABILITY_SCHOOLING);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_HEAL_PULSE); }
    } SCENE {
        MESSAGE("Wishiwashi used Celebrate!");
        MESSAGE("The opposing Wobbuffet used Heal Pulse!");
        HP_BAR(player);
        if (level >= 20)
        {
            ABILITY_POPUP(player, ABILITY_SCHOOLING);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        }
    } THEN {
        if (level >= 20)
            EXPECT_EQ(player->species, SPECIES_WISHIWASHI_SCHOOL);
        else
            EXPECT_EQ(player->species, SPECIES_WISHIWASHI_SOLO);
    }
}

TEST("Schooling interpolates both curves exactly")
{
    static const u16 bonus[][4] = {
        {175, 300, 300, 299},
        {200, 276, 275, 274},
        {250, 226, 225, 224},
        {300, 181, 180, 179},
        {350, 141, 140, 139},
        {400, 106, 105, 105},
        {450, 81, 80, 80},
        {500, 60, 60, 60},
        {550, 45, 45, 45},
        {600, 30, 30, 30},
        {650, 20, 20, 20},
        {700, 15, 15, 15},
        {750, 10, 10, 10},

    };
    static const u16 weights[] = {500,450,375,300,225,150,100,75,50,25};
    for (u32 i = 0; i < ARRAY_COUNT(bonus); i++)
        for (u32 j = 1; j <= 3; j++)
            EXPECT_EQ(SchoolingBonus(bonus[i][0] + j - 2), bonus[i][j]);
    for (u32 i = 0; i < ARRAY_COUNT(weights); i++)
        EXPECT_EQ(SchoolingWeight5(i * 25), weights[i]);
    EXPECT_EQ(SchoolingWeight5(254), 25);
    EXPECT_EQ(SchoolingWeight5(26), 447);
    EXPECT_EQ(SchoolingBonus(255), 221);
}

TEST("Schooling conserves every point including revised Buneary priority and Sunkern fallback")
{
    static const struct {
        enum Species species;
        u16 expected[NUM_STATS];
    } cases[] = {
        {SPECIES_CHANSEY, {250, 33, 33, 38, 58, 118}},
        {SPECIES_MAGIKARP, {20, 89, 117, 60, 93, 96}},
        {SPECIES_SUNKERN, {30, 106, 106, 23, 105, 105}},
        {SPECIES_SHUCKLE, {20, 38, 232, 4, 38, 232}},
        {SPECIES_DUSKULL, {20, 94, 130, 19, 87, 130}},
        {SPECIES_BUNEARY, {55, 104, 86, 64, 85, 96}},
        {SPECIES_GARCHOMP, {108, 141, 109, 77, 95, 100}},
        {SPECIES_ARCEUS_NORMAL, {120, 131, 131, 90, 131, 130}},
        {SPECIES_KARTANA, {59, 186, 143, 82, 82, 57}},
        {SPECIES_REGIELEKI, {80, 118, 75, 150, 118, 75}},
    };
    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        u32 bases[NUM_STATS], total = 0;
        for (u32 j = 0; j < NUM_STATS; j++)
            bases[j] = GetSpeciesBaseStat(cases[i].species, j);
        CalculateSchoolingBases(bases);
        for (u32 j = 0; j < NUM_STATS; j++)
        {
            EXPECT_EQ(bases[j], cases[i].expected[j]);
            total += bases[j];
        }
        u32 original = GetSpeciesBaseStatTotal(cases[i].species);
        EXPECT_EQ(total, original + SchoolingBonus(original));
    }
    u32 high[] = {255,255,255,255,255,255};
    CalculateSchoolingBases(high);
    EXPECT_EQ(high[STAT_ATK], 274);
    EXPECT_EQ(high[STAT_SPDEF], 273);
    EXPECT_EQ(high[STAT_SPEED], 191);
    for (u32 speed = 1; speed <= 2; speed++)
    {
        u32 extreme[] = {1,255,1,speed,1,1};
        CalculateSchoolingBases(extreme);
        EXPECT_EQ(extreme[STAT_SPEED], speed);
        EXPECT_EQ(extreme[STAT_ATK], speed == 1 ? 258 : 259);
    }
}

SINGLE_BATTLE_TEST("Schooling checks level and exact live quarter at settled entry")
{
    u32 level = 20, hp = 26;
    PARAMETRIZE { level = 19; hp = 26; }
    PARAMETRIZE { level = 20; hp = 24; }
    PARAMETRIZE { level = 20; hp = 25; }
    PARAMETRIZE { level = 20; hp = 26; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); Level(level); MaxHP(hp == 26 ? 103 : 100); HP(hp); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
        TURN {}
    } SCENE {
        if (level == 20 && hp == 26) {
            ABILITY_POPUP(player, ABILITY_SCHOOLING);
            MESSAGE("Mew formed a school!");
        }
        NOT ABILITY_POPUP(player, ABILITY_SCHOOLING);
    } THEN {
        EXPECT_EQ(gBattleStruct->school[0].active, level == 20 && hp == 26);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), level == 20 && hp == 26);
    }
}

SINGLE_BATTLE_TEST("Schooling cycles at turn end without stacking and projects the next settled spread")
{
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); Level(50); HP(80); MaxHP(100);
            AttackIV(31); DefenseIV(31); SpeedIV(31);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Level(55); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWORDS_DANCE); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(opponent, MOVE_HEAL_PULSE); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(opponent, MOVE_HEAL_PULSE); }
    } SCENE {
        MESSAGE("Shuckle formed a school!");
        MESSAGE("Shuckle's school dispersed!");
        MESSAGE("Shuckle formed a school!");
        MESSAGE("Shuckle's school dispersed!");
        MESSAGE("Shuckle formed a school!");
    } THEN {
        struct BattlePokemon next;
        EXPECT_EQ(player->attack, 58);
        EXPECT_EQ(player->defense, 252);
        EXPECT_EQ(player->speed, 24);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        EXPECT(ProjectSchooling(0, 25, &next));
        EXPECT_EQ(next.attack, 30);
        EXPECT_EQ(next.speed, 25);
        EXPECT_EQ(player->speed, 24);
        EXPECT(!ProjectSchooling(0, 26, &next));
    }
}

SINGLE_BATTLE_TEST("Schooling acquisition from Wishiwashi uses recipient investment")
{
    enum Move move = MOVE_NONE;
    PARAMETRIZE { move = MOVE_ROLE_PLAY; }
    PARAMETRIZE { move = MOVE_DOODLE; }
    PARAMETRIZE { move = MOVE_ENTRAINMENT; }
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Level(50); Nature(NATURE_HARDY); AttackIV(31); Ability(move == MOVE_CELEBRATE ? ABILITY_TRACE : ABILITY_STURDY); }
        OPPONENT(SPECIES_WISHIWASHI) { Ability(ABILITY_SCHOOLING); }
    } WHEN {
        if (move == MOVE_ENTRAINMENT)
            TURN { MOVE(opponent, move); }
        else
            TURN { MOVE(player, move); }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_SCHOOLING);
        EXPECT_EQ(player->attack, 58);
        EXPECT_EQ(opponent->species, SPECIES_WISHIWASHI_SCHOOL);
    }
}

DOUBLE_BATTLE_TEST("Schooling inheritance activates from the survivor and clears a fainted partner")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_RECEIVER; }
    PARAMETRIZE { ability = ABILITY_POWER_OF_ALCHEMY; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ability); Level(50); AttackIV(31); Nature(NATURE_HARDY); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); HP(1); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
    } THEN {
        EXPECT_EQ(playerLeft->attack, 58);
        EXPECT(gBattleStruct->school[0].active);
        EXPECT(!gBattleStruct->school[2].active);
    }
}

SINGLE_BATTLE_TEST("Schooling checked after Healing Wish, hazard, berry and lethal entry")
{
    u32 route = 0;
    for (u32 variant = 0; variant < 4; variant++)
        PARAMETRIZE { route = variant; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); MaxHP(100); HP(route < 2 ? 37 : 1); Item(route == 1 ? ITEM_SITRUS_BERRY : ITEM_NONE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SPIKES); }
        if (route == 2)
            TURN { MOVE(player, MOVE_HEALING_WISH); SEND_OUT(player, 1); }
        else if (route == 3)
            TURN { SWITCH(player, 1); SEND_OUT(player, 2); }
        else
            TURN { SWITCH(player, 1); }
    } SCENE {
        if (route == 1 || route == 2)
            ABILITY_POPUP(player, ABILITY_SCHOOLING);
        NOT ABILITY_POPUP(player, ABILITY_SCHOOLING);
    } THEN {
        EXPECT_EQ(gBattleStruct->school[0].active, route == 1 || route == 2);
        if (route != 3)
            EXPECT_EQ(player->hp, route == 2 ? 88 : route == 1 ? 50 : 25);
    }
}

SINGLE_BATTLE_TEST("Schooling uses original entry order and waits for a reversed threshold crossing")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); HP(80); MaxHP(100); Speed(120); Level(50); }
        OPPONENT(SPECIES_REGIELEKI) { Ability(ABILITY_SCHOOLING); Speed(100); Level(55); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); MOVE(player, MOVE_RECOVER); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_SCHOOLING);
        ABILITY_POPUP(opponent, ABILITY_SCHOOLING);
        MESSAGE("The opposing Regieleki used Seismic Toss!");
        MESSAGE("Mew used Recover!");
        NOT ABILITY_POPUP(player, ABILITY_SCHOOLING);
    } THEN {
        EXPECT_EQ(player->hp, 75);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING), 1);
    }
}

SINGLE_BATTLE_TEST("Schooling fixed copies ignore own HP and donor departure")
{
    bool32 low = FALSE, imposter = FALSE, faint = FALSE;
    for (u32 mask = 0; mask < 8; mask++)
        PARAMETRIZE { low = mask & 1; imposter = !!(mask & 2); faint = !!(mask & 4); }
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_DITTO) { Level(61); Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); MaxHP(150); HP(low ? 140 : 35); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_SCHOOLING); AttackIV(31); Nature(NATURE_HARDY); Level(50); HP(low ? 20 : 90);
            Moves(MOVE_CELEBRATE, MOVE_MEMENTO);
        }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        if (faint)
            TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_MEMENTO); SEND_OUT(opponent, 1); }
        else
            TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
    } THEN {
        struct BattlePokemon next;
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->hp, low ? 140 : 35);
        EXPECT_EQ(player->attack, low ? 30 : 58);
        EXPECT(gBattleStruct->school[0].fixed);
        EXPECT(!ProjectSchooling(0, player->hp, &next));
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_TRANSFORMED), 1);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING_COPIED), !low);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), 0);
    }
}

SINGLE_BATTLE_TEST("Schooling acquired after Transform uses departed donor IVs at the user's level")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Level(61); Ability(ABILITY_LIMBER); MaxHP(150); HP(100); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_STURDY); AttackIV(31); Nature(NATURE_HARDY); Level(50); Moves(MOVE_ROLE_PLAY, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); Level(70); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
    } THEN {
        struct BattlePokemon next;
        EXPECT_EQ(player->attack, 70);
        EXPECT(!gBattleStruct->school[0].fixed);
        EXPECT(ProjectSchooling(0, 35, &next));
        EXPECT_EQ(next.attack, 36);
    }
}

SINGLE_BATTLE_TEST("Schooling respects Power Trick, split ownership and Speed Swap when dispersing")
{
    bool32 restore = FALSE;
    bool32 split;
    PARAMETRIZE { split = FALSE; }
    PARAMETRIZE { split = TRUE; }
    PARAMETRIZE { split = FALSE; restore = TRUE; }
    PARAMETRIZE { split = TRUE; restore = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); Level(50); HP(75); MaxHP(100); Speed(25);
            AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); SpeedIV(31);
        }
        OPPONENT(SPECIES_MEW) { Level(50); Attack(100); Defense(100); SpAttack(100); SpDefense(100); Speed(101); }
    } WHEN {
        if (split) {
            TURN { MOVE(player, MOVE_POWER_SPLIT); }
            TURN { MOVE(player, MOVE_GUARD_SPLIT); }
        }
        TURN { MOVE(player, MOVE_POWER_TRICK); }
        TURN { MOVE(opponent, MOVE_SPEED_SWAP); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (restore)
            TURN { MOVE(opponent, MOVE_HEAL_PULSE); }
    } THEN {
        EXPECT_EQ(gBattleStruct->school[0].active, restore);
        EXPECT_EQ(player->speed, 101);
        EXPECT_EQ(player->attack, split ? 176 : restore ? 252 : 250);
        EXPECT_EQ(player->defense, split ? 79 : restore ? 58 : 30);
        EXPECT_EQ(player->spAttack, split ? 79 : restore ? 58 : 30);
        EXPECT_EQ(player->spDefense, split ? 176 : restore ? 252 : 250);
    }
}

SINGLE_BATTLE_TEST("Schooling rebases Mega and removes a lost ability")
{
    bool32 retain;
    PARAMETRIZE { retain = FALSE; }
    PARAMETRIZE { retain = TRUE; }
    GIVEN {
        PLAYER(SPECIES_AGGRON) {
            Ability(ABILITY_SCHOOLING); Item(ITEM_AGGRONITE); Nature(NATURE_HARDY);
            AttackIV(31); DefenseIV(31); SpeedIV(31); Level(50);
            FormAbility(SPECIES_AGGRON_MEGA, retain ? ABILITY_SCHOOLING : ABILITY_FILTER);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_AGGRON_MEGA);
        EXPECT_EQ(player->attack, retain ? 168 : 160);
        EXPECT_EQ(player->defense, retain ? 252 : 250);
        EXPECT_EQ(player->speed, retain ? 58 : 70);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), retain);
    }
}

SINGLE_BATTLE_TEST("Schooling checks odd quarter during Max, G-Max and expiration")
{
    bool32 gmax = FALSE, expire = FALSE, low = FALSE;
    for (u32 mask = 0; mask < 8; mask++)
        PARAMETRIZE { gmax = mask & 1; expire = !!(mask & 2); low = !!(mask & 4); }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_SCHOOLING); AttackIV(31); Nature(NATURE_HARDY); HPIV(26); Level(50);
            GigantamaxFactor(gmax); DynamaxLevel(10); HP(63);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Level(low ? 51 : 50); MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (expire) {
            TURN { MOVE(player, MOVE_ENDURE); }
            TURN { MOVE(player, MOVE_SCRATCH); }
        }
    } THEN {
        EXPECT_EQ(player->species, gmax && !expire ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        EXPECT_EQ(player->maxHP, expire ? 151 : 302);
        EXPECT_EQ(player->hp, expire ? 38 : low ? 75 : 76);
        EXPECT_EQ(player->attack, gBattleStruct->school[0].active ? 123 : 104);
        // Expiry rounds both paths up to 38/151 after the form checkpoint.
        EXPECT_EQ(gBattleStruct->school[0].active, !low);
    }
}

SINGLE_BATTLE_TEST("Schooling resists suppression, overwriting and swaps")
{
    enum Move move = MOVE_NONE;
    PARAMETRIZE { move = MOVE_SKILL_SWAP; }
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_SIMPLE_BEAM; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    PARAMETRIZE { move = MOVE_ENTRAINMENT; }
    PARAMETRIZE { move = MOVE_CORE_ENFORCER; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, move); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(0), ABILITY_SCHOOLING);
        EXPECT(!player->volatiles.gastroAcid);
        EXPECT(gBattleStruct->school[0].active);
    }
}

SINGLE_BATTLE_TEST("Schooling withstands contact abilities and Neutralizing Gas under Tera")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; }
    PARAMETRIZE { ability = ABILITY_MUMMY; }
    PARAMETRIZE { ability = ABILITY_WANDERING_SPIRIT; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_MEW) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(0), ABILITY_SCHOOLING);
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_TERA);
        EXPECT(gBattleStruct->school[0].active);
    }
}

SINGLE_BATTLE_TEST("Schooling clears on Baton Pass and rechecks on return")
{
    bool32 back;
    PARAMETRIZE { back = FALSE; }
    PARAMETRIZE { back = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); AttackIV(31); Level(50); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 1); }
        if (back)
            TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), back);
        EXPECT_EQ(gBattleStruct->school[0].active, back);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK), 30);
        if (back)
            EXPECT_EQ(player->attack, 58);
    }
}

DOUBLE_BATTLE_TEST("Schooling public evidence follows Ally Switch and never infers a hidden mode")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_ALAKAZAM) { Ability(ABILITY_SCHOOLING); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SCHOOLING); HP(1); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); MOVE(opponentRight, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING), 0);
        EXPECT_EQ(SampleBattleInfoEffect(3, INFO_SCHOOLING), 1);
        gBattleStruct->school[3].visible = SCHOOL_UNSEEN;
        EXPECT(gBattleStruct->school[3].active);
        EXPECT_EQ(SampleBattleInfoEffect(3, INFO_SCHOOLING), 0);
    }
}

SINGLE_BATTLE_TEST("Schooling ends silently with the battle and leaves party stats unchanged")
{
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { AttackIV(31); Nature(NATURE_HARDY); Level(50); Ability(ABILITY_SCHOOLING); }
        OPPONENT(SPECIES_MEW) { HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); }
    } SCENE {
        MESSAGE("Shuckle formed a school!");
        NOT MESSAGE("Shuckle's school dispersed!");
    } THEN {
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_WON);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPECIES), SPECIES_SHUCKLE);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK), 30);
    }
}

SINGLE_BATTLE_TEST("Schooling keeps Substitute and ordinary ability state across Haze and Clear Smog")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); AttackIV(31); Nature(NATURE_HARDY); Level(50); HP(160); MaxHP(160); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(5); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWORDS_DANCE); MOVE(opponent, MOVE_CLEAR_SMOG); }
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_HAZE); }
    } THEN {
        EXPECT(player->volatiles.substitute);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->attack, 134);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), 1);
    }
}

AI_SINGLE_BATTLE_TEST("Schooling AI observes restored Speed after settled damage in and out of Trick Room")
{
    bool32 room;
    PARAMETRIZE { room = FALSE; }
    PARAMETRIZE { room = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY);
        PLAYER(SPECIES_WOBBUFFET) { Level(50); Speed(105); HP(1000); MaxHP(1000); Moves(MOVE_SEISMIC_TOSS, MOVE_TRICK_ROOM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); AttackIV(31); SpeedIV(31); DefenseIV(31); Level(50);
            Speed(120); MaxHP(100); HP(75); Moves(MOVE_SCRATCH);
        }
    } WHEN {
        TURN { MOVE(player, room ? MOVE_TRICK_ROOM : MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SEISMIC_TOSS); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        struct BattlePokemon next;
        EXPECT_EQ(opponent->attack, 120);
        EXPECT_EQ(opponent->defense, 120);
        EXPECT_EQ(opponent->speed, 120);
        EXPECT_EQ(gAiLogicData->speedStats[1], 120);
        EXPECT(ProjectSchooling(1, 26, &next));
        EXPECT_EQ(next.attack, 134);
        EXPECT_EQ(next.speed, 95);
        EXPECT_EQ(gBattleHistory->abilities[1], ABILITY_SCHOOLING);
        EXPECT_EQ(opponent->hp, 25);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING), 0);
    }
}

AI_SINGLE_BATTLE_TEST("Schooling AI considers restoring offense before a knockout")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_SNORLAX) { HP(34); MaxHP(200); Defense(100); Speed(10); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SUNKERN) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); AttackIV(31); SpeedIV(31); Level(50);
            Speed(50); MaxHP(100); HP(25); Moves(MOVE_STRENGTH, MOVE_RECOVER);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_RECOVER); }
    } THEN {
        EXPECT_EQ(opponent->attack, 126);
        EXPECT_EQ(gAiLogicData->speedStats[1], 43);
        EXPECT_EQ(opponent->speed, 43);
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
    }
}

AI_SINGLE_BATTLE_TEST("Schooling AI cannot infer unrevealed silent Schooling from the species slot")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); HP(20); MaxHP(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_NE(gAiLogicData->abilities[0], ABILITY_SCHOOLING);
        EXPECT_EQ(gBattleStruct->school[0].visible, SCHOOL_UNSEEN);
    }
}

SINGLE_BATTLE_TEST("Schooling consumes nature, hyper training, EVs and unequal IVs without compounding")
{
    GIVEN {
        PLAYER(SPECIES_SUNKERN) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_ADAMANT);
            AttackIV(1); DefenseIV(7); SpAttackIV(13); SpDefenseIV(23); SpeedIV(17);
            Level(50); Attack(82);
            u8 ev = 252;
            SetMonData(&PLAYER_PARTY[0], MON_DATA_ATK_EV, &ev);
            ev = 100;
            SetMonData(&PLAYER_PARTY[0], MON_DATA_DEF_EV, &ev);
            ev = 12;
            SetMonData(&PLAYER_PARTY[0], MON_DATA_SPATK_EV, &ev);
            MaxHP(100); HP(80);
        }
        // The fixture finalizes personality while preserving the prior effective nature.
        u8 effectiveNature = NATURE_ADAMANT;
        SetMonData(&PLAYER_PARTY[0], MON_DATA_HIDDEN_NATURE, &effectiveNature);
        OPPONENT(SPECIES_MEW) { Level(55); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(opponent, MOVE_HEAL_PULSE); }
    } THEN {
        EXPECT_EQ(player->hp, 75);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_HIDDEN_NATURE), NATURE_ADAMANT);
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_ATK_IV), 1);
        EXPECT(GetMonData(&PLAYER_PARTY[0], MON_DATA_HYPER_TRAINED_ATK));
        EXPECT_EQ(player->attack, 173);
        EXPECT_EQ(player->defense, 127);
        EXPECT_EQ(player->spAttack, 106);
        EXPECT_EQ(player->spDefense, 121);
        EXPECT_EQ(player->speed, 36);
        struct BattlePokemon live = *player, next;
        for (u32 i = 0; i < 2; i++)
        {
            EXPECT(ProjectSchooling(0, 25, &next));
            EXPECT_EQ(next.attack, 90);
            EXPECT_EQ(next.speed, 43);
            EXPECT_EQ(next.hp, 25);
        }
        EXPECT_EQ(memcmp(&live, player, sizeof(live)), 0);
    }
}

SINGLE_BATTLE_TEST("Schooling evaluates residual changes and publishes only the settled remote state")
{
    bool32 heal = FALSE;
    PARAMETRIZE { heal = FALSE; }
    PARAMETRIZE { heal = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_SCHOOLING); Level(50); Nature(NATURE_HARDY); SpeedIV(31);
            MaxHP(160); HP(heal ? 31 : 50);
            if (heal) { Item(ITEM_LEFTOVERS); }
            else { Status1(STATUS1_POISON); }
        }
    } WHEN {
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        if (!heal)
            MESSAGE("The opposing Shuckle formed a school!");
        MESSAGE("The opposing Shuckle used Celebrate!");
        ABILITY_POPUP(opponent, ABILITY_SCHOOLING);
        if (heal)
            MESSAGE("The opposing Shuckle formed a school!");
        else
            MESSAGE("The opposing Shuckle's school dispersed!");
        NOT ABILITY_POPUP(opponent, ABILITY_SCHOOLING);
    } THEN {
        EXPECT_EQ(opponent->hp, heal ? 41 : 30);
        EXPECT_EQ(opponent->speed, heal ? 24 : 25);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING), heal);
    }
}

SINGLE_BATTLE_TEST("Schooling native form and canonical stats survive a fixed copy across opposite HP changes")
{
    bool32 school = FALSE, imposter = FALSE;
    for (u32 variant = 0; variant < 4; variant++)
        PARAMETRIZE { school = !!(variant & 1); imposter = !!(variant & 2); }
    GIVEN {
        PLAYER(SPECIES_WISHIWASHI) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); SpeedIV(31);
            Level(50); MaxHP(100); HP(school ? 80 : 25); Speed(school ? 50 : 60);
            Moves(MOVE_SEISMIC_TOSS, MOVE_RECOVER, MOVE_HEAL_PULSE, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_MEW) { Speed(90); }
        OPPONENT(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Level(55); MaxHP(100); HP(school ? 75 : 25); Speed(80); }
    } WHEN {
        TURN { SWITCH(opponent, 1); MOVE(player, MOVE_CELEBRATE); }
        if (!imposter)
            TURN { MOVE(opponent, MOVE_TRANSFORM); MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, moveSlot: school ? 0 : 2); MOVE(player, school ? MOVE_SEISMIC_TOSS : MOVE_HEAL_PULSE); }
    } THEN {
        EXPECT_EQ(opponent->hp, school ? 25 : 75);
        EXPECT_EQ(player->species, school ? SPECIES_WISHIWASHI_SOLO : SPECIES_WISHIWASHI_SCHOOL);
        EXPECT_EQ(player->attack, school ? 40 : 160);
        EXPECT_EQ(opponent->attack, school ? 160 : 40);
        EXPECT_EQ(opponent->defense, school ? 150 : 40);
        EXPECT_EQ(opponent->spAttack, school ? 160 : 45);
        EXPECT_EQ(opponent->spDefense, school ? 155 : 45);
        EXPECT_EQ(opponent->speed, school ? 50 : 60);
        EXPECT(gBattleStruct->school[1].fixed);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING_COPIED), school);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_TRANSFORMED), 1);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), !school);
    }
}

SINGLE_BATTLE_TEST("Schooling native party restores Solo after switching, fainting or victory")
{
    u32 route = 0;
    for (u32 variant = 0; variant < 3; variant++)
        PARAMETRIZE { route = variant; }
    GIVEN {
        PLAYER(SPECIES_WISHIWASHI) { Ability(ABILITY_SCHOOLING); Level(50); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW) { HP(1); }
    } WHEN {
        if (!route) {
            TURN { SWITCH(player, 1); }
        } else if (route == 1) {
            TURN { MOVE(player, MOVE_MEMENTO); SEND_OUT(player, 1); }
        } else {
            TURN { MOVE(player, MOVE_WATER_GUN); }
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        NOT MESSAGE("Wishiwashi's school dispersed!");
    } THEN {
        EXPECT_EQ(GetMonData(&PLAYER_PARTY[0], MON_DATA_SPECIES), SPECIES_WISHIWASHI_SOLO);
        if (route != 2)
            EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), 0);
    }
}

SINGLE_BATTLE_TEST("Schooling acquired at exactly a quarter waits until healed and keeps Tera typing")
{
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STURDY); Level(50); Nature(NATURE_HARDY); AttackIV(31); TeraType(TYPE_FIRE); MaxHP(100); HP(25); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY, gimmick: GIMMICK_TERA); }
        TURN { MOVE(player, MOVE_RECOVER); }
    } SCENE {
        MESSAGE("Shuckle used Role Play!");
        NOT MESSAGE("Shuckle formed a school!");
        MESSAGE("Shuckle used Recover!");
        MESSAGE("Shuckle formed a school!");
        NOT MESSAGE("Shuckle formed a school!");
    } THEN {
        EXPECT_EQ(player->attack, 58);
        EXPECT_EQ(player->hp, 75);
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_TERA);
        EXPECT(IS_BATTLER_OF_TYPE(0, TYPE_FIRE));
    }
}

SINGLE_BATTLE_TEST("Schooling keeps effective defenses under Wonder Room and Eviolite", s16 damage)
{
    bool32 room = FALSE, item = FALSE;
    for (u32 variant = 0; variant < 4; variant++)
        PARAMETRIZE { room = !!(variant & 1); item = !!(variant & 2); }
    GIVEN {
        PLAYER(SPECIES_CHANSEY) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); Level(50); DefenseIV(31); SpDefenseIV(31);
            MaxHP(900); HP(900); Item(item ? ITEM_EVIOLITE : ITEM_NONE);
        }
        OPPONENT(SPECIES_MEW) { Attack(200); }
    } WHEN {
        TURN { MOVE(player, room ? MOVE_WONDER_ROOM : MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(player, captureDamage: &results[i].damage);
    } THEN {
        EXPECT_EQ(player->item, item ? ITEM_EVIOLITE : ITEM_NONE);
        EXPECT_EQ(!!(gFieldStatuses & STATUS_FIELD_WONDER_ROOM), room);
        EXPECT_EQ(player->defense, 53);
        EXPECT_EQ(player->spDefense, 138);
    } FINALLY {
        EXPECT_GT(results[0].damage, results[2].damage);
        EXPECT_GT(results[2].damage, results[1].damage);
        EXPECT_GT(results[1].damage, results[3].damage);
    }
}

SINGLE_BATTLE_TEST("Schooling applies Choice Scarf to current Speed and keeps inactive Mega eligibility")
{
    bool32 mega;
    PARAMETRIZE { mega = FALSE; }
    PARAMETRIZE { mega = TRUE; }
    GIVEN {
        PLAYER(SPECIES_AGGRON) {
            Ability(ABILITY_SCHOOLING); Level(50); Nature(NATURE_HARDY); SpeedIV(31);
            Item(mega ? ITEM_AGGRONITE : ITEM_CHOICE_SCARF); HP(mega ? 25 : 80); MaxHP(100);
            FormAbility(SPECIES_AGGRON_MEGA, ABILITY_SCHOOLING);
        }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        if (mega) {
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
        } else {
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(player->species, mega ? SPECIES_AGGRON_MEGA : SPECIES_AGGRON);
        EXPECT_EQ(player->speed, mega ? 70 : 58);
        EXPECT_EQ(GetBattlerTotalSpeedStat(0, player->ability, GetBattlerHoldEffect(0)), mega ? 70 : 87);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), !mega);
    }
}

SINGLE_BATTLE_TEST("Schooling honors inactive entry through Max or Z and live eligibility after healing")
{
    u32 mode = 0;
    bool32 heal = FALSE;
    for (u32 variant = 0; variant < 6; variant++)
        PARAMETRIZE { mode = variant / 2; heal = variant & 1; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); AttackIV(31); Level(50);
            if (mode != 2) { DynamaxLevel(10); GigantamaxFactor(mode == 1); }
            HP(20);
            Item(mode == 2 ? ITEM_NORMALIUM_Z : ITEM_NONE);
        }
        OPPONENT(SPECIES_MEW) { HP(500); MaxHP(500); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: mode == 2 ? GIMMICK_Z_MOVE : GIMMICK_DYNAMAX);
               MOVE(opponent, heal ? MOVE_HEAL_PULSE : MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->species, mode == 1 ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        EXPECT_EQ(player->attack, heal ? 123 : 104);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), heal);
    }
}

SINGLE_BATTLE_TEST("Schooling G-Max losing the ability clears the public and reactive overlay")
{
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_SCHOOLING); Level(50); Nature(NATURE_HARDY); AttackIV(31);
            GigantamaxFactor(TRUE); FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_BLAZE);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_GMAX);
        EXPECT_EQ(player->ability, ABILITY_BLAZE);
        EXPECT_EQ(player->attack, 104);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), 0);
        EXPECT_EQ(gBattleStruct->school[0].visible, SCHOOL_UNSEEN);
    }
}

SINGLE_BATTLE_TEST("Schooling distinguishes Illusion from a real recipient and clears the remote row on exit")
{
    bool32 back;
    PARAMETRIZE { back = FALSE; }
    PARAMETRIZE { back = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SCHOOLING); }
    } WHEN {
        TURN { SWITCH(opponent, 1); }
        if (back)
            TURN { SWITCH(opponent, 0); }
    } SCENE {
        MESSAGE("The opposing Shuckle formed a school!");
        NONE_OF {
            MESSAGE("The opposing Shuckle's school dispersed!");
            ABILITY_POPUP(opponent, ABILITY_SCHOOLING);
        }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING), !back);
        if (back)
            EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
    }
}

SINGLE_BATTLE_TEST("Schooling does not follow a fixed Transform snapshot back into battle")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SCHOOLING); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT(!gBattleStruct->school[0].fixed);
        EXPECT(!gBattleStruct->school[0].active);
        EXPECT_EQ(player->ability, ABILITY_LIMBER);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING_COPIED), 0);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_TRANSFORMED), 0);
    }
}

static EWRAM_DATA u32 sSchoolHP, sSchoolSpeed, sSchoolAttack, sSchoolStatus;

static void CaptureSchoolSwitch(struct SwitchAiContext *ctx)
{
    if (ctx->partyMonIndex != PARTY_SLOT_1)
        return;
    enum BattlerId b = ctx->battler;
    sSchoolHP = gBattleMons[b].hp;
    sSchoolSpeed = gAiLogicData->speedStats[b];
    sSchoolAttack = gBattleMons[b].attack;
    sSchoolStatus = gBattleMons[b].status1;
}

AI_SINGLE_BATTLE_TEST("Schooling switch chooser settles hazards and berry before projecting without live writes")
{
    enum Move hazard = MOVE_NONE;
    enum Item item = ITEM_NONE;
    u32 hp = 0;
    PARAMETRIZE { hazard = MOVE_STEALTH_ROCK; item = ITEM_NONE; hp = 80; }
    PARAMETRIZE { hazard = MOVE_STEALTH_ROCK; item = ITEM_SITRUS_BERRY; hp = 80; }
    PARAMETRIZE { hazard = MOVE_STEALTH_ROCK; item = ITEM_NONE; hp = 20; }
    PARAMETRIZE { hazard = MOVE_SPIKES; item = ITEM_NONE; hp = 100; }
    PARAMETRIZE { hazard = MOVE_TOXIC_SPIKES; item = ITEM_NONE; hp = 100; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT | AI_FLAG_SMART_MON_CHOICES);
        PLAYER(SPECIES_WOBBUFFET) { Speed(90); Moves(hazard, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_SCHOOLING); HP(1); Speed(80); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); AttackIV(31); SpeedIV(31); Level(50);
            MaxHP(160); HP(hp); Speed(25); Item(item); Moves(MOVE_FIRE_PUNCH);
        }
    } WHEN {
        TURN { MOVE(player, hazard); }
    } THEN {
        AiMonChoiceFunc saved = gDynamicAiMonChoiceFunc;
        struct Pokemon mon = gParties[B_TRAINER_OPPONENT_A][1];
        struct BattlePokemon live = *opponent;
        sSchoolHP = sSchoolSpeed = sSchoolAttack = sSchoolStatus = 0;
        gDynamicAiMonChoiceFunc = CaptureSchoolSwitch;
        GetMostSuitableMonToSwitchInto(B_BATTLER_1, SWITCH_AFTER_KO);
        gDynamicAiMonChoiceFunc = saved;
        EXPECT_EQ(sSchoolHP, hp == 20 ? 0 : hazard == MOVE_SPIKES ? 80 : hazard == MOVE_TOXIC_SPIKES ? 100 : item ? 80 : 40);
        if (hp != 20)
        {
            EXPECT_EQ(sSchoolSpeed, sSchoolHP <= 40 ? 25 : 24);
            EXPECT_EQ(sSchoolAttack, sSchoolHP <= 40 ? 30 : 58);
            EXPECT_EQ(!!sSchoolStatus, hazard == MOVE_TOXIC_SPIKES);
        }
        EXPECT_EQ(memcmp(&live, opponent, sizeof(live)), 0);
        EXPECT_EQ(memcmp(&mon, &gParties[B_TRAINER_OPPONENT_A][1], sizeof(mon)), 0);
    }
}

AI_DOUBLE_BATTLE_TEST("Schooling doubles keeps active and inactive occupants separate within the frame budget")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SCHOOLING); HP(1); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); Moves(MOVE_CELEBRATE, MOVE_RECOVER, MOVE_DEFENSE_CURL, MOVE_WORK_UP); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SCHOOLING); Moves(MOVE_CELEBRATE, MOVE_SWORDS_DANCE, MOVE_DEFENSE_CURL, MOVE_WORK_UP); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
        EXPECT_EQ(gAiLogicData->abilities[0], ABILITY_SCHOOLING);
        EXPECT_NE(gAiLogicData->abilities[2], ABILITY_SCHOOLING);
        EXPECT_EQ(gBattleHistory->abilities[0], ABILITY_SCHOOLING);
        EXPECT(gBattleStruct->school[1].active && gBattleStruct->school[3].active);
    }
}

SINGLE_BATTLE_TEST("Schooling distinguishes native, universal and doll back tiles")
{
    u32 variant = 0;
    bool32 off = FALSE;
    for (u32 mask = 0; mask < 8; mask++)
        PARAMETRIZE { variant = mask % 4; off = !!(mask & 4); }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(variant < 2 ? SPECIES_WISHIWASHI : SPECIES_SHUCKLE) {
            Ability(variant == 0 ? ABILITY_STURDY : ABILITY_SCHOOLING);
            MaxHP(100); HP(variant == 3 ? 50 : 100);
        }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, variant == 3 ? MOVE_SUBSTITUTE : MOVE_CELEBRATE); }
    } THEN {
        enum Species species = variant == 0 ? SPECIES_WISHIWASHI_SOLO : variant == 1 ? SPECIES_WISHIWASHI_SCHOOL : SPECIES_SHUCKLE;
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING), variant == 1 || variant == 2);
        const struct Sprite *sprite = &gSprites[gBattlerSpriteIds[0]];
        EXPECT(sprite->inUse && !sprite->invisible);
        u8 *tiles = AllocZeroed(MON_PIC_SIZE * MAX_MON_PIC_FRAMES);
        EXPECT(tiles != NULL);
        if (variant == 3)
            DecompressDataWithHeaderWram(gBattleAnimSpriteGfx_SubstituteBack, tiles);
        else
            HandleLoadSpecialPokePic(FALSE, tiles, species, 0);
        const u8 *obj = (const u8 *)(OBJ_VRAM0 + TILE_SIZE_4BPP * sprite->oam.tileNum);
        bool32 matches = !memcmp(tiles, obj, MON_PIC_SIZE);
        Free(tiles);
        EXPECT(matches);
    }
}

SINGLE_BATTLE_TEST("Schooling active and copied rows scroll into view below seven other effects")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SCHOOLING); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        u32 saved = gFieldStatuses;
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM | STATUS_FIELD_MAGIC_ROOM | STATUS_FIELD_WONDER_ROOM
                       | STATUS_FIELD_GRAVITY | STATUS_FIELD_MUDSPORT | STATUS_FIELD_WATERSPORT | STATUS_FIELD_FAIRY_LOCK;
        bool32 local = SampleScrolledEffect(0, INFO_SCHOOLING_COPIED);
        bool32 remote = SampleScrolledEffect(1, INFO_SCHOOLING);
        gFieldStatuses = saved;
        EXPECT(local && remote);
    }
}

SINGLE_BATTLE_TEST("Schooling fixed copies resist overwrites and Max refresh while the donor disperses")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); HP(20); MaxHP(100); Level(50); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_SCHOOLING); AttackIV(31); Nature(NATURE_HARDY); Level(50);
            MaxHP(100); HP(75); Moves(MOVE_SEISMIC_TOSS, MOVE_WORRY_SEED, MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_WORRY_SEED); }
        TURN { MOVE(player, moveSlot: 2, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(opponent->hp, 25);
        EXPECT_EQ(opponent->attack, 30);
        EXPECT_EQ(player->ability, ABILITY_SCHOOLING);
        EXPECT_EQ(player->attack, 58);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SCHOOLING_COPIED), 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING), 0);
    }
}

SINGLE_BATTLE_TEST("Schooling fainting removes the public evidence before the next occupant")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SCHOOLING); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_MEMENTO); SEND_OUT(opponent, 1); }
    } SCENE {
        MESSAGE("The opposing Shuckle formed a school!");
        NOT MESSAGE("The opposing Shuckle's school dispersed!");
    } THEN {
        EXPECT_EQ(gBattleStruct->school[1].visible, SCHOOL_UNSEEN);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING), 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SCHOOLING_COPIED), 0);
    }
}

SINGLE_BATTLE_TEST("Schooling stays inactive through Tera and activates only after recovery resolves")
{
    GIVEN {
        PLAYER(SPECIES_MEW) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); SpeedIV(31); Level(50);
            HP(25); MaxHP(100); TeraType(TYPE_FIRE);
        }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        TURN { MOVE(player, MOVE_RECOVER); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_SCHOOLING);
        MESSAGE("Mew used Recover!");
        MESSAGE("The opposing Mew used Celebrate!");
        ABILITY_POPUP(player, ABILITY_SCHOOLING);
        MESSAGE("Mew formed a school!");
    } THEN {
        EXPECT_EQ(player->hp, 75);
        EXPECT_EQ(player->speed, 95);
        EXPECT(IS_BATTLER_OF_TYPE(0, TYPE_FIRE));
    }
}

AI_SINGLE_BATTLE_TEST("Schooling AI uses the inactive spread before recovery and leaves it intact when projecting")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY);
        PLAYER(SPECIES_MEW) { Speed(90); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SUNKERN) {
            Ability(ABILITY_SCHOOLING); Nature(NATURE_HARDY); AttackIV(31); SpeedIV(31); Level(50);
            Speed(50); HP(25); MaxHP(100); Moves(MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(gAiLogicData->speedStats[1], 50);
        struct BattlePokemon live = *opponent, projected;
        struct SchoolState state = gBattleStruct->school[1];
        EXPECT_EQ(live.attack, 50);
        EXPECT(ProjectSchooling(1, 26, &projected));
        EXPECT_EQ(projected.speed, 43);
        EXPECT_EQ(projected.attack, 126);
        EXPECT_EQ(memcmp(&live, opponent, sizeof(live)), 0);
        EXPECT_EQ(memcmp(&state, &gBattleStruct->school[1], sizeof(state)), 0);
    }
}
