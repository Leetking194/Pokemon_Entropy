#include "global.h"
#include "test/battle.h"
#include "battle_controllers.h"
#include "battle_ai_main.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "constants/battle_info.h"
#include "battle_info.h"
#include "battle_util.h"
#include "battle_set_effect.h"
#include "battle_gfx_sfx_util.h"
#include "data.h"
#include "decompress.h"
#include "palette.h"
#include "malloc.h"
#include "graphics.h"

u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label);

// The headless battle runner normally uses the recorded-player controller.
static void ExpectLocalStance(bool32 active, bool32 blade)
{
    u8 controller = gBattlerBattleController[0];
    gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
    EXPECT_EQ(SampleBattleInfoEffect(0, INFO_STANCE_SHIELD), active && !blade);
    EXPECT_EQ(SampleBattleInfoEffect(0, INFO_STANCE_BLADE), active && blade);
    EXPECT_EQ(SampleBattleInfoEffect(0, INFO_COPIED_ZEN), 0);
    EXPECT_EQ(SampleBattleInfoEffect(0, INFO_COPIED_RAGE), 0);
    gBattlerBattleController[0] = controller;
}

SINGLE_BATTLE_TEST("Stance Change changes Aegislash from Shield to Blade when using a damaging move")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SCRATCH; }
    PARAMETRIZE { move = MOVE_SWIFT; }
    PARAMETRIZE { move = MOVE_GROWL; }
    GIVEN {
        PLAYER(SPECIES_AEGISLASH_SHIELD);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        if (move != MOVE_GROWL) {
            ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        } else {
            NONE_OF {
                ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
                ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            }
        }
        ANIMATION(ANIM_TYPE_MOVE, move, player);
    } THEN {
        if (move != MOVE_GROWL)
            EXPECT_EQ(player->species, SPECIES_AEGISLASH_BLADE);
        else
            EXPECT_EQ(player->species, SPECIES_AEGISLASH_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change changes Aegislash from Blade to Shield when using protection")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_ENDURE; }
    PARAMETRIZE { move = MOVE_PROTECT; }
    PARAMETRIZE { move = MOVE_KINGS_SHIELD; }
    GIVEN {
        PLAYER(SPECIES_AEGISLASH_BLADE);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        if (move != MOVE_ENDURE) {
            ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        } else {
            NONE_OF {
                ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
                ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            }
        }
        ANIMATION(ANIM_TYPE_MOVE, move, player);
    } THEN {
        if (move != MOVE_ENDURE)
            EXPECT_EQ(player->species, SPECIES_AEGISLASH_SHIELD);
        else
            EXPECT_EQ(player->species, SPECIES_AEGISLASH_BLADE);
    }
}

SINGLE_BATTLE_TEST("Stance Change restores Shield when Sleep Talk calls King's Shield")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_SLEEP_TALK) == EFFECT_SLEEP_TALK);
        PLAYER(SPECIES_AEGISLASH_BLADE) { Moves(MOVE_KINGS_SHIELD, MOVE_SLEEP_TALK); Status1(STATUS1_SLEEP_TURN(3)); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SLEEP_TALK); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_KINGS_SHIELD, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_AEGISLASH_SHIELD);
    }
}

TEST("Stance Change maps bases before applying destination investment")
{
    // HP, Attack, Defense, Special Attack, Special Defense, Speed.
    static const struct
    {
        enum Species species;
        u16 bst;
        u16 shield[6];
        u16 blade[6];
    } fixtures[] = {
        {SPECIES_SHUCKLE, 505, {95, 68, 237, 32, 252, 33}, {95, 310, 17, 230, 32, 33}},
        {SPECIES_TOXAPEX, 495, {125, 126, 159, 71, 164, 63}, {125, 224, 70, 151, 75, 63}},
        {SPECIES_AGGRON, 530, {145, 178, 187, 77, 82, 78}, {145, 255, 117, 77, 82, 78}},
        {SPECIES_ALAKAZAM, 500, {130, 112, 52, 144, 117, 148}, {130, 106, 57, 108, 157, 148}},
        {SPECIES_MEW, 600, {175, 167, 107, 113, 122, 128}, {175, 167, 107, 113, 122, 128}},
        {SPECIES_AEGISLASH, 500, {135, 112, 147, 68, 162, 88}, {135, 211, 57, 149, 72, 88}},
    };
    static const enum Stat stats[] = {STAT_HP, STAT_ATK, STAT_DEF, STAT_SPATK, STAT_SPDEF, STAT_SPEED};
    static const u8 iv[] = {31, 31, 4, 13, 26, 21};
    static const u8 ev[] = {0, 252, 0, 120, 36, 100};
    struct Pokemon mon;
    for (u32 i = 0; i < ARRAY_COUNT(fixtures); i++)
    {
        enum Species species = fixtures[i].species;
        CreateMon(&mon, species, 50, 0, OTID_STRUCT_PLAYER_ID);
        u32 nature = NATURE_ADAMANT;
        SetMonData(&mon, MON_DATA_HIDDEN_NATURE, &nature);
        for (u32 j = 0; j < ARRAY_COUNT(stats); j++)
        {
            SetMonData(&mon, MON_DATA_HP_IV + stats[j], &iv[j]);
            SetMonData(&mon, MON_DATA_HP_EV + stats[j], &ev[j]);
        }
        CalculateMonStats(&mon);
        EXPECT_EQ(GetSpeciesBaseStatTotal(species), fixtures[i].bst);
        for (u32 j = 0; j < ARRAY_COUNT(stats); j++)
            EXPECT_EQ(GetMonData(&mon, MON_DATA_MAX_HP + stats[j]), fixtures[i].shield[j]);

        if (species == SPECIES_AEGISLASH)
        {
            species = SPECIES_AEGISLASH_BLADE;
            SetMonData(&mon, MON_DATA_SPECIES, &species);
            CalculateMonStats(&mon);
            for (u32 j = 0; j < ARRAY_COUNT(stats); j++)
                EXPECT_EQ(GetMonData(&mon, MON_DATA_MAX_HP + stats[j]), fixtures[i].blade[j]);
        }
        else
        {
            for (u32 j = 1; j <= 4; j++)
            {
                EXPECT_EQ(CalculateStanceStat(&mon, species, stats[j], STANCE_BLADE), fixtures[i].blade[j]);
                EXPECT_EQ(CalculateStanceStat(&mon, species, stats[j], STANCE_SHIELD), fixtures[i].shield[j]);
            }
        }
        if (species == SPECIES_SHUCKLE)
        {
            u32 neutral = NATURE_HARDY, perfect = 31, zero = 0;
            SetMonData(&mon, MON_DATA_HIDDEN_NATURE, &neutral);
            for (u32 j = 0; j < NUM_STATS; j++)
            {
                SetMonData(&mon, MON_DATA_HP_IV + j, &perfect);
                SetMonData(&mon, MON_DATA_HP_EV + j, &zero);
            }
            CalculateMonStats(&mon);
            EXPECT_EQ(GetMonData(&mon, MON_DATA_MAX_HP), 95);
            EXPECT_EQ(GetMonData(&mon, MON_DATA_SPEED), 25);
            SetMonData(&mon, MON_DATA_DEF_IV, &zero);
            EXPECT_EQ(CalculateStanceStat(&mon, species, STAT_DEF, STANCE_BLADE), 15);
            u32 trained = TRUE;
            SetMonData(&mon, MON_DATA_HYPER_TRAINED_DEF, &trained);
            EXPECT_EQ(CalculateStanceStat(&mon, species, STAT_DEF, STANCE_BLADE), 30);
        }
    }
}

SINGLE_BATTLE_TEST("Stance Change announces each genuine transition once without changing identity")
{
    bool32 off, finishBlade;
    for (u32 scene = 0; scene < 2; scene++)
    {
        PARAMETRIZE { off = scene; finishBlade = FALSE; }
        PARAMETRIZE { off = scene; finishBlade = TRUE; }
    }
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY);
            HPIV(31); AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); SpeedIV(31); Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); MaxHP(2000); HP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_IRON_DEFENSE); }
        TURN { MOVE(player, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SWIFT); }
        TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SCRATCH); }
        if (!finishBlade)
            TURN { MOVE(player, MOVE_PROTECT); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        MESSAGE("Shuckle switched to Blade Stance!");
        MESSAGE("Shuckle used Scratch!");
        NOT ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        MESSAGE("Shuckle used Swift!");
        ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        MESSAGE("Shuckle switched to Shield Stance!");
        MESSAGE("Shuckle used Protect!");
        ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        MESSAGE("Shuckle switched to Blade Stance!");
        MESSAGE("Shuckle used Scratch!");
        if (!finishBlade) {
            ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
            MESSAGE("Shuckle switched to Shield Stance!");
        }
        NOT ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_SHUCKLE);
        EXPECT_EQ(player->types[0], TYPE_BUG);
        EXPECT_EQ(player->types[1], TYPE_ROCK);
        EXPECT_EQ(player->hp, 95);
        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->attack, finishBlade ? 250 : 30);
        EXPECT_EQ(player->defense, finishBlade ? 30 : 250);
        EXPECT_EQ(player->spAttack, finishBlade ? 250 : 30);
        EXPECT_EQ(player->spDefense, finishBlade ? 30 : 250);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(GetMonData(GetBattlerMon(0), MON_DATA_ATK), 30);
        EXPECT_EQ(GetMonData(GetBattlerMon(0), MON_DATA_DEF), 250);
    }
}

SINGLE_BATTLE_TEST("Stance Change checks immediate protection even when the attempt fails")
{
    static const enum Move guards[] = {
        MOVE_KINGS_SHIELD, MOVE_PROTECT, MOVE_DETECT, MOVE_SPIKY_SHIELD, MOVE_BANEFUL_BUNKER,
        MOVE_OBSTRUCT, MOVE_SILK_TRAP, MOVE_BURNING_BULWARK, MOVE_WIDE_GUARD, MOVE_QUICK_GUARD,
        MOVE_CRAFTY_SHIELD, MOVE_MAT_BLOCK, MOVE_MAX_GUARD,
    };
    enum Move move = MOVE_NONE;
    bool32 native = FALSE;
    for (u32 guard = 0; guard < ARRAY_COUNT(guards); guard++)
    {
        PARAMETRIZE { move = guards[guard]; native = FALSE; }
        PARAMETRIZE { move = guards[guard]; native = TRUE; }
    }
    GIVEN {
        PLAYER(native ? SPECIES_AEGISLASH : SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
        if (move == MOVE_MAX_GUARD) {
            TURN { MOVE(player, MOVE_ENDURE, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
        } else {
            TURN { MOVE(player, move); MOVE(opponent, MOVE_CELEBRATE); }
        }
    } SCENE {
        if (native) {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        } else {
            MESSAGE("Mew switched to Blade Stance!");
            MESSAGE("Mew switched to Shield Stance!");
        }
        if (move == MOVE_MAT_BLOCK)
            MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(player->species, native ? SPECIES_AEGISLASH_SHIELD : SPECIES_MEW);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change commits attacks before target, hit and effect failure checks")
{
    enum Move move;
    enum Move reply = MOVE_CELEBRATE;
    PARAMETRIZE { move = MOVE_COUNTER; }
    PARAMETRIZE { move = MOVE_SUCKER_PUNCH; }
    PARAMETRIZE { move = MOVE_STRUGGLE; }
    PARAMETRIZE { move = MOVE_DOUBLE_KICK; }
    PARAMETRIZE { move = MOVE_FUTURE_SIGHT; }
    PARAMETRIZE { move = MOVE_EXPLOSION; }
    PARAMETRIZE { move = MOVE_THUNDER; }
    PARAMETRIZE { move = MOVE_POUND; }
    PARAMETRIZE { move = MOVE_WATER_GUN; reply = MOVE_PROTECT; }
    PARAMETRIZE { move = MOVE_SCRATCH; reply = MOVE_SELF_DESTRUCT; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); Speed(1); MaxHP(2000); HP(2000); }
        OPPONENT(move == MOVE_POUND ? SPECIES_GASTLY : SPECIES_WOBBUFFET) {
            Ability(move == MOVE_EXPLOSION ? ABILITY_DAMP : ABILITY_SYNCHRONIZE); Speed(2);
        }
        OPPONENT(SPECIES_MEW) { Speed(3); }
    } WHEN {
        if (reply == MOVE_SELF_DESTRUCT) {
            TURN { MOVE(opponent, reply); MOVE(player, move); SEND_OUT(opponent, 1); }
        } else if (move == MOVE_THUNDER) {
            TURN { MOVE(opponent, reply); MOVE(player, move, hit: FALSE); }
        } else {
            TURN { MOVE(opponent, reply); MOVE(player, move); }
        }
    } SCENE {
        MESSAGE("Mew switched to Blade Stance!");
        NOT ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_BLADE);
        EXPECT(player->hp);
    }
}

SINGLE_BATTLE_TEST("Stance Change retains Shield on pre-execution interruptions")
{
    enum Move reply = MOVE_CELEBRATE;
    u32 status = 0;
    PARAMETRIZE { reply = MOVE_FAKE_OUT; }
    PARAMETRIZE { reply = MOVE_CONFUSE_RAY; }
    PARAMETRIZE { reply = MOVE_SCRATCH; }
    PARAMETRIZE { status = STATUS1_SLEEP_TURN(3); }
    PARAMETRIZE { status = STATUS1_PARALYSIS; }
    PARAMETRIZE { status = STATUS1_FREEZE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); Status1(status); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {
            MOVE(opponent, reply);
            if (reply == MOVE_CONFUSE_RAY)
                MOVE(player, MOVE_POUND, WITH_RNG(RNG_CONFUSION, TRUE));
            else if (status == STATUS1_PARALYSIS)
                MOVE(player, MOVE_POUND, WITH_RNG(RNG_PARALYSIS, TRUE));
            else if (status == STATUS1_FREEZE)
                MOVE(player, MOVE_POUND, WITH_RNG(RNG_FROZEN, FALSE));
            else
                MOVE(player, reply == MOVE_SCRATCH ? MOVE_FOCUS_PUNCH : MOVE_POUND);
        }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_POUND, player);
        }
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change handles charge, delayed impact and recharge only on actual actions")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SOLAR_BEAM; }
    PARAMETRIZE { move = MOVE_HYPER_BEAM; }
    PARAMETRIZE { move = MOVE_FUTURE_SIGHT; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(2000); HP(2000); }
    } WHEN {
        TURN { MOVE(player, move); }
        if (move == MOVE_FUTURE_SIGHT) {
            TURN { MOVE(player, MOVE_PROTECT); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        } else {
            TURN { SKIP_TURN(player); }
        }
    } SCENE {
        MESSAGE("Mew switched to Blade Stance!");
        if (move == MOVE_FUTURE_SIGHT)
            MESSAGE("Mew switched to Shield Stance!");
        NOT ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], move == MOVE_FUTURE_SIGHT ? STANCE_SHIELD : STANCE_BLADE);
    }
}

SINGLE_BATTLE_TEST("Stance Change uses called moves including damaging and protective submoves")
{
    enum Move caller, child;
    PARAMETRIZE { caller = MOVE_SLEEP_TALK; child = MOVE_EARTHQUAKE; }
    PARAMETRIZE { caller = MOVE_METRONOME; child = MOVE_SCRATCH; }
    PARAMETRIZE { caller = MOVE_METRONOME; child = MOVE_BURNING_BULWARK; }
    PARAMETRIZE { caller = MOVE_METRONOME; child = MOVE_RECOVER; }
    PARAMETRIZE { caller = MOVE_NATURE_POWER; child = MOVE_TRI_ATTACK; }
    PARAMETRIZE { caller = MOVE_COPYCAT; child = MOVE_POUND; }
    GIVEN {
        PLAYER(SPECIES_MEW) {
            Ability(ABILITY_STANCE_CHANGE);
            if (caller == MOVE_SLEEP_TALK) {
                Status1(STATUS1_SLEEP_TURN(3)); Moves(MOVE_SLEEP_TALK, MOVE_EARTHQUAKE);
            }
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (child == MOVE_BURNING_BULWARK || child == MOVE_RECOVER) {
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_POUND); }
        }
        if (caller == MOVE_METRONOME) {
            TURN { MOVE(player, caller, WITH_RNG(RNG_METRONOME, child)); }
        } else if (caller == MOVE_COPYCAT) {
            TURN { MOVE(opponent, child); MOVE(player, caller); }
        } else {
            TURN { MOVE(player, caller); }
        }
    } SCENE {
        MESSAGE("Mew switched to Blade Stance!");
        if (child == MOVE_BURNING_BULWARK)
            MESSAGE("Mew switched to Shield Stance!");
        NOT ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        if (caller != MOVE_NATURE_POWER)
            ANIMATION(ANIM_TYPE_MOVE, child, player);
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], child == MOVE_BURNING_BULWARK ? STANCE_SHIELD : STANCE_BLADE);
    }
}

DOUBLE_BATTLE_TEST("Stance Change follows the thief of a snatchable guard")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_POUND, target: opponentLeft); MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft); }
        TURN { MOVE(playerLeft, MOVE_SNATCH); MOVE(opponentLeft, MOVE_WIDE_GUARD); MOVE(playerRight, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Mew snatched the opposing Mew's move!");
        MESSAGE("Mew switched to Shield Stance!");
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
        EXPECT_EQ(gBattleStruct->stance[1], STANCE_BLADE);
    }
}

SINGLE_BATTLE_TEST("Stance Change follows Pursuit and avoids a second popup on Instruct")
{
    bool32 pursuit;
    PARAMETRIZE { pursuit = TRUE; }
    PARAMETRIZE { pursuit = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        if (pursuit) {
            TURN { SWITCH(opponent, 1); MOVE(player, MOVE_PURSUIT); }
        } else {
            TURN { MOVE(player, MOVE_POUND); MOVE(opponent, MOVE_INSTRUCT); }
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        ANIMATION(ANIM_TYPE_MOVE, pursuit ? MOVE_PURSUIT : MOVE_POUND, player);
        if (!pursuit) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_INSTRUCT, opponent);
            NOT ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_POUND, player);
        }
    }
}

SINGLE_BATTLE_TEST("Stance Change initializes the recipient independently through Trace, Role Play, Doodle or Entrainment")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_ROLE_PLAY; }
    PARAMETRIZE { move = MOVE_DOODLE; }
    PARAMETRIZE { move = MOVE_ENTRAINMENT; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(move == MOVE_CELEBRATE ? ABILITY_TRACE : ABILITY_STURDY);
            Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); Level(50);
        }
        OPPONENT(SPECIES_AEGISLASH_BLADE);
    } WHEN {
        if (move == MOVE_ENTRAINMENT) {
            TURN { MOVE(opponent, move); }
        } else {
            TURN { MOVE(player, move); }
        }
        TURN { MOVE(player, MOVE_WATER_GUN); }
    } SCENE {
        MESSAGE("Shuckle switched to Blade Stance!");
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_STANCE_CHANGE);
        EXPECT_EQ(player->attack, 250);
        EXPECT_EQ(player->defense, 30);
        EXPECT_EQ(player->species, SPECIES_SHUCKLE);
    }
}

DOUBLE_BATTLE_TEST("Stance Change inheritance gives a fresh stance to Receiver and Power of Alchemy")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_RECEIVER; }
    PARAMETRIZE { ability = ABILITY_POWER_OF_ALCHEMY; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ability); }
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); HP(1); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(playerRight, MOVE_WATER_GUN, target: opponentLeft); MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); }
    } SCENE {
        MESSAGE("Shuckle switched to Blade Stance!");
        ABILITY_POPUP(playerLeft, ability);
        MESSAGE("Mew switched to Blade Stance!");
    } THEN {
        EXPECT_EQ(playerLeft->ability, ABILITY_STANCE_CHANGE);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_BLADE);
        EXPECT_EQ(gBattleStruct->stance[2], STANCE_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change acquisition resets a directly supplied Blade but an unrelated ability does not react")
{
    bool32 acquire;
    PARAMETRIZE { acquire = FALSE; }
    PARAMETRIZE { acquire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_AEGISLASH_BLADE) { Ability(ABILITY_STURDY); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
    } WHEN {
        TURN { MOVE(player, MOVE_PROTECT); }
        if (acquire) {
            TURN { MOVE(player, MOVE_ROLE_PLAY); }
        }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PROTECT, player);
        if (acquire)
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->species, acquire ? SPECIES_AEGISLASH_SHIELD : SPECIES_AEGISLASH_BLADE);
        EXPECT_EQ(player->ability, acquire ? ABILITY_STANCE_CHANGE : ABILITY_STURDY);
    }
}

SINGLE_BATTLE_TEST("Stance Change rejects suppression and exchange without resetting Blade")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_CORE_ENFORCER; }
    PARAMETRIZE { move = MOVE_SKILL_SWAP; }
    PARAMETRIZE { move = MOVE_SIMPLE_BEAM; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    PARAMETRIZE { move = MOVE_ENTRAINMENT; }
    PARAMETRIZE { move = MOVE_ROLE_PLAY; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_MEW) { Ability(move == MOVE_ROLE_PLAY ? ABILITY_STANCE_CHANGE : ABILITY_SYNCHRONIZE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, move); }
    } SCENE {
        MESSAGE("Mew switched to Blade Stance!");
        if (move == MOVE_CORE_ENFORCER) {
            ANIMATION(ANIM_TYPE_MOVE, move, opponent);
            NOT MESSAGE("Mew's Ability was suppressed!");
        } else {
            if (move == MOVE_GASTRO_ACID)
                MESSAGE("The opposing Mew used Gastro Acid!");
            NOT ANIMATION(ANIM_TYPE_MOVE, move, opponent);
            MESSAGE("But it failed!");
        }
    } THEN {
        EXPECT(!player->volatiles.gastroAcid);
        EXPECT_EQ(GetBattlerAbility(0), ABILITY_STANCE_CHANGE);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_BLADE);
    }
}

SINGLE_BATTLE_TEST("Stance Change resists Gas and contact replacement with a suppressible control")
{
    enum Ability ability = ABILITY_NONE;
    bool32 control = FALSE;
    static const enum Ability abilities[] = {ABILITY_MUMMY, ABILITY_LINGERING_AROMA, ABILITY_WANDERING_SPIRIT, ABILITY_NEUTRALIZING_GAS};
    for (u32 j = 0; j < ARRAY_COUNT(abilities); j++)
    {
        PARAMETRIZE { ability = abilities[j]; control = FALSE; }
        PARAMETRIZE { ability = abilities[j]; control = TRUE; }
    }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(control ? ABILITY_SYNCHRONIZE : ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_MEW) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_POUND); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(0), control ? (ability == ABILITY_NEUTRALIZING_GAS ? ABILITY_NONE : ability) : ABILITY_STANCE_CHANGE);
        EXPECT_EQ(gBattleStruct->stance[0], control ? STANCE_SHIELD : STANCE_BLADE);
    }
}

SINGLE_BATTLE_TEST("Stance Change copying respects the recipient's Ability Shield")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); Item(ITEM_ABILITY_SHIELD); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY); }
        TURN { MOVE(opponent, MOVE_ENTRAINMENT); }
        TURN { MOVE(player, MOVE_POUND); }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_SYNCHRONIZE);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change keeps independently replaced stats through Power Trick and either split order")
{
    bool32 native = FALSE, power = FALSE, trickFirst = FALSE, bladeFirst = FALSE;
    for (u32 mask = 0; mask < 16; mask++)
    {
        PARAMETRIZE {
            native = (mask & 1) != 0;
            power = (mask & 2) != 0;
            trickFirst = (mask & 4) != 0;
            bladeFirst = (mask & 8) != 0;
        }
    }
    enum Move split = power ? MOVE_POWER_SPLIT : MOVE_GUARD_SPLIT;
    GIVEN {
        PLAYER(native ? SPECIES_AEGISLASH : SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31);
            SpAttackIV(31); SpDefenseIV(31); Level(50);
        }
        OPPONENT(SPECIES_MEW) {
            Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); Level(50);
        }
    } WHEN {
        if (bladeFirst) {
            TURN { MOVE(player, MOVE_WATER_GUN); }
        }
        if (trickFirst) {
            TURN { MOVE(player, MOVE_POWER_TRICK); MOVE(opponent, split); }
        } else {
            TURN { MOVE(opponent, split); MOVE(player, MOVE_POWER_TRICK); }
        }
        TURN { MOVE(player, bladeFirst ? MOVE_PROTECT : MOVE_WATER_GUN); }
    } THEN {
        u32 low = native ? 70 : 30, high = native ? 160 : 250;
        u32 priorAtk = bladeFirst ? high : low;
        u32 priorDef = bladeFirst ? low : high;
        u32 newAtk = priorDef, newDef = priorAtk;
        EXPECT(player->volatiles.powerTrick);
        EXPECT_EQ(player->attack, power == trickFirst ? (priorDef + 120) / 2 : newDef);
        EXPECT_EQ(player->defense, power == trickFirst ? newAtk : (priorAtk + 120) / 2);
        EXPECT_EQ(player->spAttack, power ? (priorAtk + 120) / 2 : newAtk);
        EXPECT_EQ(player->spDefense, power ? newDef : (priorDef + 120) / 2);
    }
}

SINGLE_BATTLE_TEST("Stance Change preserves Speed Swap and exchanged stages through two Power Tricks")
{
    bool32 native;
    PARAMETRIZE { native = FALSE; }
    PARAMETRIZE { native = TRUE; }
    GIVEN {
        PLAYER(native ? SPECIES_AEGISLASH : SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY);
            AttackIV(31); DefenseIV(31); Level(50); Speed(25);
        }
        OPPONENT(SPECIES_MEW) { Speed(120); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_IRON_DEFENSE); MOVE(player, MOVE_HEART_SWAP); }
        TURN { MOVE(opponent, MOVE_SPEED_SWAP); MOVE(player, MOVE_POWER_TRICK); }
        TURN { MOVE(player, MOVE_WATER_GUN); }
        TURN { MOVE(player, MOVE_POWER_TRICK); }
        TURN { MOVE(player, MOVE_PROTECT); }
    } THEN {
        EXPECT(!player->volatiles.powerTrick);
        EXPECT_EQ(player->attack, native ? 70 : 30);
        EXPECT_EQ(player->defense, native ? 160 : 250);
        EXPECT_EQ(player->speed, 120);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 2);
    }
}

SINGLE_BATTLE_TEST("Stance Change clears on withdrawal, pivot, pass, forced switch and faint")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_NONE; }
    PARAMETRIZE { move = MOVE_BATON_PASS; }
    PARAMETRIZE { move = MOVE_SHED_TAIL; }
    PARAMETRIZE { move = MOVE_U_TURN; }
    PARAMETRIZE { move = MOVE_ROAR; }
    PARAMETRIZE { move = MOVE_MEMENTO; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); AttackIV(31); Nature(NATURE_HARDY); Level(50); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); }
        if (move == MOVE_NONE) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        } else if (move == MOVE_ROAR) {
            TURN { MOVE(opponent, MOVE_ROAR); }
        } else {
            TURN { MOVE(player, move); SEND_OUT(player, 1); }
        }
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
        EXPECT_EQ(player->species, move == MOVE_NONE ? SPECIES_SHUCKLE : SPECIES_MEW);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK), 30);
        if (move == MOVE_NONE)
            EXPECT_EQ(player->attack, 30);
        if (move == MOVE_SHED_TAIL)
            EXPECT(player->volatiles.substituteHP);
    }
}

DOUBLE_BATTLE_TEST("Stance Change follows the occupant through Ally Switch in both scenes")
{
    bool32 off;
    PARAMETRIZE { off = TRUE; }
    PARAMETRIZE { off = FALSE; }
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); AttackIV(31); Nature(NATURE_HARDY); Level(50); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_WATER_GUN, target: opponentLeft); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
    } THEN {
        u8 controller = gBattlerBattleController[2];
        gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER_PARTNER;
        EXPECT_EQ(SampleBattleInfoEffect(2, INFO_STANCE_BLADE), 1);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_STANCE_SHIELD), 0);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_STANCE_BLADE), 0);
        gBattlerBattleController[2] = controller;
        EXPECT_EQ(gBattleMons[2].species, SPECIES_SHUCKLE);
        EXPECT_EQ(gBattleMons[2].attack, 250);
        EXPECT_EQ(gBattleStruct->stance[2], STANCE_BLADE);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change leaves ordinary party stats intact on victory and defeat")
{
    bool32 victory;
    PARAMETRIZE { victory = FALSE; }
    PARAMETRIZE { victory = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); Level(50);
            if (!victory)
                HP(1);
        }
        OPPONENT(SPECIES_MEW) {
            if (victory)
                HP(1);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); MOVE(opponent, MOVE_POUND); }
    } THEN {
        EXPECT_EQ(gBattleOutcome, victory ? B_OUTCOME_WON : B_OUTCOME_LOST);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_SHUCKLE);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK), 30);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF), 250);
    }
}

SINGLE_BATTLE_TEST("Stance Change restores Shield before failed consecutive protection following Endure")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_POUND); }
        TURN { MOVE(player, MOVE_ENDURE); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_PROTECT, WITH_RNG(RNG_PROTECT_FAIL, 2)); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Mew switched to Blade Stance!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ENDURE, player);
        MESSAGE("Mew switched to Shield Stance!");
        MESSAGE("Mew used Protect!");
        MESSAGE("But it failed!");
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change keeps the actual ability and type across acquired native form transitions")
{
    GIVEN {
        PLAYER(SPECIES_AEGISLASH) { Ability(ABILITY_STURDY); FormAbility(SPECIES_AEGISLASH_BLADE, ABILITY_STURDY); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY); MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_WIDE_GUARD); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_STANCE_CHANGE);
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->species, SPECIES_AEGISLASH);
    }
}

SINGLE_BATTLE_TEST("Stance Change preserves an actual Blade attack when recalculating base stats")
{
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); Level(50); Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_SWIFT); }
    } THEN {
        struct Pokemon mon = *GetBattlerMon(0);
        u32 ev = 252;
        SetMonData(&mon, MON_DATA_ATK_EV, &ev);
        CalculateMonStats(&mon);
        CopyMonLevelAndBaseStatsToBattleMon(0, &mon, TRUE);
        EXPECT_EQ(player->attack, 282);
        EXPECT_EQ(player->defense, 30);
        EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK), 62);
    }
}

SINGLE_BATTLE_TEST("Stance Change uses a real Sleep Talk Protect without raising a second caller popup")
{
    GIVEN {
        PLAYER(SPECIES_AEGISLASH_BLADE) { Moves(MOVE_SLEEP_TALK, MOVE_PROTECT); Status1(STATUS1_SLEEP_TURN(3)); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_SLEEP_TALK); MOVE(opponent, MOVE_WATER_GUN); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SLEEP_TALK, player);
        ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        NOT ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_PROTECT, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_AEGISLASH_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change commits converted damaging Max and Z attacks")
{
    bool32 maxMove;
    PARAMETRIZE { maxMove = TRUE; }
    PARAMETRIZE { maxMove = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MEW) {
            Ability(ABILITY_STANCE_CHANGE);
            if (!maxMove)
                Item(ITEM_NORMALIUM_Z);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: maxMove ? GIMMICK_DYNAMAX : GIMMICK_Z_MOVE); }
    } SCENE {
        MESSAGE("Mew switched to Blade Stance!");
        ANIMATION(ANIM_TYPE_MOVE, maxMove ? MOVE_MAX_STRIKE : MOVE_BREAKNECK_BLITZ, player);
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_BLADE);
    }
}

DOUBLE_BATTLE_TEST("Stance Change uses the instructed guard without switching either actor twice")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); MOVE(playerRight, MOVE_WATER_GUN, target: opponentLeft); }
        TURN { MOVE(playerLeft, MOVE_WIDE_GUARD); MOVE(playerRight, MOVE_INSTRUCT, target: playerLeft); MOVE(opponentLeft, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Mew switched to Shield Stance!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WIDE_GUARD, playerLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_INSTRUCT, playerRight);
        NOT ABILITY_POPUP(playerLeft, ABILITY_STANCE_CHANGE);
        MESSAGE("Mew used Wide Guard!");
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
        EXPECT_EQ(gBattleStruct->stance[2], STANCE_BLADE);
    }
}

SINGLE_BATTLE_TEST("Stance Change retains Battle Test fixed-stat overrides and normal Speed")
{
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); Attack(111); Defense(222); Speed(25); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(10); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_BLADE);
        EXPECT_EQ(player->attack, 111);
        EXPECT_EQ(player->defense, 222);
        EXPECT_EQ(player->speed, 25);
    }
}

SINGLE_BATTLE_TEST("Stance Change respects Gravity on a called attack without refunding caller PP")
{
    bool32 holder;
    PARAMETRIZE { holder = FALSE; }
    PARAMETRIZE { holder = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(holder ? ABILITY_STANCE_CHANGE : ABILITY_SYNCHRONIZE); Moves(MOVE_METRONOME); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_GRAVITY); MOVE(player, MOVE_METRONOME, WITH_RNG(RNG_METRONOME, MOVE_JUMP_KICK)); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_METRONOME, player);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_STANCE_CHANGE);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_JUMP_KICK, player);
        }
        MESSAGE("Mew can't use Jump Kick because of gravity!");
    } THEN {
        EXPECT_EQ(player->pp[0], GetMovePP(MOVE_METRONOME) - 1);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
    }
}

SINGLE_BATTLE_TEST("Stance Change preserves both split pairs under Power Trick on fixed damage and return")
{
    bool32 shield;
    PARAMETRIZE { shield = FALSE; }
    PARAMETRIZE { shield = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31);
            SpAttackIV(31); SpDefenseIV(31); Level(50);
        }
        OPPONENT(SPECIES_MEW) {
            Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); Level(50);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_POWER_SPLIT); MOVE(opponent, MOVE_GUARD_SPLIT); }
        TURN { MOVE(player, MOVE_POWER_TRICK); }
        TURN { MOVE(player, MOVE_NIGHT_SHADE); }
        if (shield) {
            TURN { MOVE(player, MOVE_PROTECT); }
        }
    } SCENE {
        MESSAGE("Shuckle switched to Blade Stance!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_NIGHT_SHADE, player);
        HP_BAR(opponent, damage: 50);
        if (shield)
            MESSAGE("Shuckle switched to Shield Stance!");
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], shield ? STANCE_SHIELD : STANCE_BLADE);
        EXPECT_EQ(player->attack, 185);
        EXPECT_EQ(player->defense, 75);
        EXPECT_EQ(player->spAttack, 75);
        EXPECT_EQ(player->spDefense, 185);
    }
}

static void ExpectCopiedArt(enum Species species, bool32 shiny, bool32 doll)
{
    const struct BattleSpriteInfo *info = &gBattleSpritesDataPtr->battlerData[0];
    EXPECT_EQ(info->transformSpecies, species);
    EXPECT_EQ(!!info->behindSubstitute, doll);
    const struct Sprite *sprite = &gSprites[gBattlerSpriteIds[0]];
    EXPECT(sprite->inUse && !sprite->invisible);
    u8 *tiles = AllocZeroed(MON_PIC_SIZE * MAX_MON_PIC_FRAMES);
    EXPECT(tiles != NULL);
    if (doll)
        DecompressDataWithHeaderWram(gBattleAnimSpriteGfx_SubstituteBack, tiles);
    else
        HandleLoadSpecialPokePic(FALSE, tiles, species, 0);
    const u8 *obj = (const u8 *)(OBJ_VRAM0 + TILE_SIZE_4BPP * sprite->oam.tileNum);
    bool32 matches = !memcmp(tiles, obj, MON_PIC_SIZE);
    Free(tiles);
    EXPECT(matches);
    const u16 *colors = doll ? gBattleAnimSpritePal_Substitute : GetMonSpritePalFromSpeciesAndPersonality(species, shiny, 0);
    for (u32 i = 0; i < 16; i++)
    {
        u16 value = colors[i];
        if (!doll)
            for (u32 shift = 0; shift < 15; shift += 5)
                value += ((31 - ((value >> shift) & 31)) * 6 / 16) << shift;
        EXPECT_EQ(gPlttBufferUnfaded[OBJ_PLTT_ID(0) + i], value);
    }
}

SINGLE_BATTLE_TEST("Stance Change copies live stats and cycles independently after the donor leaves")
{
    bool32 imposter = FALSE, native = FALSE, blade = FALSE, off = FALSE;
    u32 actions = 0;
    for (u32 mask = 0; mask < 16; mask++)
        for (u32 j = 0; j <= 3; j++)
            PARAMETRIZE { imposter = mask & 1; native = !!(mask & 2); blade = !!(mask & 4); off = !!(mask & 8); actions = j; }

    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Level(90); Speed(200); }
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Level(61); Speed(100); Nature(NATURE_MODEST); HP(101); MaxHP(151); }
        OPPONENT(native ? SPECIES_AEGISLASH : SPECIES_SHUCKLE) {
            Shiny(imposter); Speed(native ? 75 : 20); Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY);
            AttackIV(31); DefenseIV(4); SpAttackIV(13); SpDefenseIV(26); SpeedIV(21); Level(50);
            Moves(MOVE_NIGHT_SHADE, MOVE_PROTECT, MOVE_CELEBRATE, MOVE_IRON_DEFENSE);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(5); HP(500); MaxHP(500); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_IRON_DEFENSE); }
        if (blade)
            TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_NIGHT_SHADE); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        for (u32 i = 0; i < actions; i++)
            TURN {
                if (i == 0)
                    SWITCH(opponent, 1);
                MOVE(player, moveSlot: (blade ^ (i & 1)) ? 1 : 0);
            }
    } THEN {
        ExpectLocalStance(TRUE, blade ^ (actions & 1));
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_TRANSFORMED), 1);
        bool32 endBlade = blade ^ (actions & 1);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->species, native ? (endBlade ? SPECIES_AEGISLASH_BLADE : SPECIES_AEGISLASH) : SPECIES_SHUCKLE);
        EXPECT_EQ(gBattleStruct->stance[0], endBlade);
        ExpectCopiedArt(player->species, imposter, FALSE);
        EXPECT_EQ(player->level, 61);
        EXPECT_EQ(player->hp, 101);
        EXPECT_EQ(player->maxHP, 151);
        EXPECT_EQ(player->speed, native ? 75 : 20);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(player->attack, native ? (endBlade ? 160 : 70) : (endBlade ? 250 : 30));
        EXPECT_EQ(player->defense, native ? (endBlade ? 57 : 147) : (endBlade ? 17 : 237));
        EXPECT_EQ(player->spAttack, native ? (endBlade ? 151 : 61) : (endBlade ? 241 : 21));
        EXPECT_EQ(player->spDefense, native ? (endBlade ? 68 : 158) : (endBlade ? 28 : 248));
        EXPECT_EQ(GetMonData(GetBattlerMon(0), MON_DATA_SPECIES), SPECIES_DITTO);
        EXPECT_EQ(player->moves[0], MOVE_NIGHT_SHADE);
        EXPECT_EQ(player->pp[0], 5 - (actions + !blade) / 2);
        if (!actions)
        {
            EXPECT_EQ(player->attack, opponent->attack);
            EXPECT_EQ(player->defense, opponent->defense);
            EXPECT_EQ(player->spAttack, opponent->spAttack);
            EXPECT_EQ(player->spDefense, opponent->spDefense);
        }
    }
}

SINGLE_BATTLE_TEST("Stance Change activates dormant donor investment through Role Play")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Level(61); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STURDY); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(4); Level(50);
            Moves(MOVE_ROLE_PLAY, MOVE_NIGHT_SHADE, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
        TURN { MOVE(player, moveSlot: 1); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(0), ABILITY_STANCE_CHANGE);
        EXPECT_EQ(player->attack, 250);
        EXPECT_EQ(player->defense, 17);
        EXPECT_EQ(player->species, SPECIES_SHUCKLE);
    }
}

SINGLE_BATTLE_TEST("Stance Change rebases Mega Aggron before its action")
{
    bool32 blade = FALSE, retain = FALSE, attack = FALSE;
    for (u32 mask = 0; mask < 8; mask++)
        PARAMETRIZE { blade = mask & 1; retain = !!(mask & 2); attack = !!(mask & 4); }
    GIVEN {
        PLAYER(SPECIES_AGGRON) {
            Ability(ABILITY_STANCE_CHANGE); Item(ITEM_AGGRONITE); Nature(NATURE_HARDY);
            Level(50); AttackIV(31); DefenseIV(31);
            FormAbility(SPECIES_AGGRON_MEGA, retain ? ABILITY_STANCE_CHANGE : ABILITY_FILTER);
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(500); MaxHP(500); }
    } WHEN {
        if (blade)
            TURN { MOVE(player, MOVE_NIGHT_SHADE); }
        TURN { MOVE(player, attack ? MOVE_NIGHT_SHADE : MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        ExpectLocalStance(retain, attack);
        EXPECT_EQ(gBattleStruct->publicStance[0], retain && attack ? PUBLIC_STANCE_BLADE : PUBLIC_STANCE_UNKNOWN);
        EXPECT_EQ(player->species, SPECIES_AGGRON_MEGA);
        EXPECT_EQ(player->ability, retain ? ABILITY_STANCE_CHANGE : ABILITY_FILTER);
        EXPECT_EQ(player->attack, retain && attack ? 250 : 160);
        EXPECT_EQ(player->defense, retain && attack ? 160 : 250);
        EXPECT_EQ(gBattleStruct->stance[0], retain && attack);
    }
}

SINGLE_BATTLE_TEST("Stance Change alternates Max Guard and attacks through Max expiration")
{
    bool32 gmax = FALSE, blade = FALSE, guard = FALSE;
    u32 turns = 0;
    for (u32 mask = 0; mask < 8; mask++)
        for (u32 j = 1; j <= 3; j++)
            PARAMETRIZE { gmax = mask & 1; blade = !!(mask & 2); guard = !!(mask & 4); turns = j; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); HPIV(26); Level(50);
            GigantamaxFactor(gmax); DynamaxLevel(10); HP(101);
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN {
        if (blade)
            TURN { MOVE(player, MOVE_NIGHT_SHADE); }
        TURN { MOVE(player, guard ? MOVE_ENDURE : MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        if (turns >= 2)
            TURN { MOVE(player, guard ? MOVE_SCRATCH : MOVE_ENDURE); }
        if (turns == 3)
            TURN { MOVE(player, guard ? MOVE_ENDURE : MOVE_SCRATCH); }
    } THEN {
        if (turns > 1 || blade || !guard)
            EXPECT_EQ(gBattleStruct->publicStance[0], (guard ^ (turns & 1)) ? PUBLIC_STANCE_BLADE : PUBLIC_STANCE_SHIELD);
        else
            EXPECT_EQ(gBattleStruct->publicStance[0], PUBLIC_STANCE_UNKNOWN);
        ExpectLocalStance(TRUE, guard ^ (turns & 1));
        bool32 endBlade = guard ^ (turns & 1);
        EXPECT_EQ(player->species, gmax && turns < 3 ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        EXPECT_EQ(player->ability, ABILITY_STANCE_CHANGE);
        EXPECT_EQ(player->attack, endBlade ? 98 : 104);
        EXPECT_EQ(player->defense, endBlade ? 104 : 98);
        EXPECT_EQ(player->hp, turns == 3 ? 101 : 202);
        EXPECT_EQ(player->maxHP, turns == 3 ? 151 : 302);
    }
}

SINGLE_BATTLE_TEST("Stance Change preserves copied placement and splits before and after Transform")
{
    bool32 before = FALSE, trickFirst = FALSE, power = FALSE, both = FALSE, native = FALSE;
    for (u32 mask = 0; mask < 24; mask++)
        PARAMETRIZE {
            before = mask & 1;
            trickFirst = !!(mask & 2);
            native = !!(mask & 4);
            power = mask >= 8;
            both = mask >= 16;
        }
    enum Move split = power ? MOVE_POWER_SPLIT : MOVE_GUARD_SPLIT;
    GIVEN {
        PLAYER(SPECIES_MEW) {
            Ability(ABILITY_SYNCHRONIZE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31);
            SpAttackIV(31); SpDefenseIV(31); Level(50);
        }
        OPPONENT(native ? SPECIES_AEGISLASH : SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31);
            SpAttackIV(31); SpDefenseIV(31); Level(50);
            Moves(MOVE_POWER_TRICK, MOVE_NIGHT_SHADE, MOVE_CELEBRATE, MOVE_PROTECT);
        }
        OPPONENT(SPECIES_MEW) {
            Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); Level(50);
        }
    } WHEN {
        if (before) {
            if (trickFirst)
                TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_POWER_TRICK); }
            TURN { MOVE(player, split); MOVE(opponent, MOVE_CELEBRATE); }
            if (both)
                TURN { MOVE(player, MOVE_GUARD_SPLIT); MOVE(opponent, MOVE_CELEBRATE); }
            if (!trickFirst)
                TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_POWER_TRICK); }
        }
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 2); }
        if (!before) {
            if (trickFirst)
                TURN { MOVE(player, moveSlot: 0); }
            TURN { MOVE(opponent, split); MOVE(player, moveSlot: 2); }
            if (both)
                TURN { MOVE(opponent, MOVE_GUARD_SPLIT); MOVE(player, moveSlot: 2); }
            if (!trickFirst)
                TURN { MOVE(player, moveSlot: 0); }
        }
        TURN { MOVE(player, moveSlot: 1); }
        TURN { MOVE(player, moveSlot: 0); }
        TURN { MOVE(player, moveSlot: 3); }
        TURN { MOVE(player, moveSlot: 0); }
        TURN { MOVE(player, moveSlot: 1); }
    } THEN {
        u32 low = native ? 70 : 30, high = native ? 160 : 250;
        EXPECT(player->volatiles.powerTrick);
        EXPECT_EQ(player->attack, both || power == trickFirst ? (high + 120) / 2 : low);
        EXPECT_EQ(player->defense, both || power != trickFirst ? (low + 120) / 2 : high);
        EXPECT_EQ(player->spAttack, power ? (low + 120) / 2 : high);
        EXPECT_EQ(player->spDefense, both || !power ? (high + 120) / 2 : low);
        EXPECT_EQ(opponent->hp, opponent->maxHP - 100);
        struct StanceStats shield;
        EXPECT(ProjectStance(0, STANCE_SHIELD, STANCE_CURRENT_HOLDER, &shield));
        EXPECT_EQ(shield.attack, both || power == trickFirst ? player->attack : high);
        EXPECT_EQ(shield.defense, both || power != trickFirst ? player->defense : low);
        EXPECT_EQ(shield.spAttack, power ? player->spAttack : low);
        EXPECT_EQ(shield.spDefense, both || !power ? player->spDefense : high);
    }
}

SINGLE_BATTLE_TEST("Stance Change classifies damaging and status Z actions")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SCRATCH; }
    PARAMETRIZE { move = MOVE_PROTECT; }
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); Item(ITEM_NORMALIUM_Z); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); }
    } WHEN {
        if (move != MOVE_SCRATCH)
            TURN { MOVE(player, MOVE_NIGHT_SHADE); }
        TURN { MOVE(player, move, gimmick: GIMMICK_Z_MOVE); }
    } THEN {
        EXPECT_EQ(gBattleStruct->stance[0], move != MOVE_PROTECT);
    }
}

SINGLE_BATTLE_TEST("Stance Change retains a transformed distribution during Tera Blast")
{
    enum Type type;
    PARAMETRIZE { type = TYPE_FIRE; }
    PARAMETRIZE { type = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); TeraType(type); }
        OPPONENT(SPECIES_AGGRON) {
            Ability(ABILITY_STANCE_CHANGE); AttackIV(31); DefenseIV(4); Nature(NATURE_HARDY); Level(50);
            Moves(MOVE_TERA_BLAST, MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_TERA_BLAST, gimmick: GIMMICK_TERA); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicStance[0], PUBLIC_STANCE_BLADE);
        ExpectLocalStance(TRUE, TRUE);
        EXPECT_EQ(player->attack, 200);
        EXPECT_EQ(player->defense, 117);
        EXPECT_EQ(player->types[0], TYPE_STEEL);
        EXPECT_EQ(player->types[1], TYPE_ROCK);
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_TERA);
    }
}


SINGLE_BATTLE_TEST("Stance Change hides the copied Blade behind the doll until it breaks")
{
    bool32 off = FALSE, remove = FALSE;
    for (u32 mask = 0; mask < 4; mask++)
        PARAMETRIZE { off = mask & 1; remove = !!(mask & 2); }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); MaxHP(160); HP(160); }
        OPPONENT(SPECIES_AEGISLASH) {
            Level(50); Moves(MOVE_SUBSTITUTE, MOVE_NIGHT_SHADE, MOVE_CELEBRATE, MOVE_PROTECT);
        }
    } WHEN {
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, moveSlot: 1); MOVE(opponent, MOVE_CELEBRATE); }
        if (remove)
            TURN { MOVE(player, moveSlot: 2); MOVE(opponent, MOVE_NIGHT_SHADE); }
    } THEN {
        ExpectLocalStance(TRUE, TRUE);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SUBSTITUTE), !remove);
        EXPECT_EQ(player->hp, 120);
        EXPECT_EQ(player->species, SPECIES_AEGISLASH_BLADE);
        ExpectCopiedArt(SPECIES_AEGISLASH_BLADE, FALSE, !remove);
    }
}

SINGLE_BATTLE_TEST("Stance Change discards a copied Blade on withdrawal and slot reuse")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_AEGISLASH_BLADE) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DITTO);
        EXPECT(!player->volatiles.transformed);
        EXPECT(!gBattleStruct->stanceSnapshot[0].valid);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[0].transformSpecies, SPECIES_NONE);
    }
}

SINGLE_BATTLE_TEST("Stance Change snapshots full asymmetric donor investment by value")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Level(62); }
        OPPONENT(SPECIES_SHUCKLE) { Level(50); }
    } WHEN {
        TURN {}
    } THEN {
        static const struct
        {
            enum Species species;
            u16 bst;
            u16 shield[6];
            u16 blade[6];
        } fixtures[] = {
            {SPECIES_SHUCKLE, 505, {95, 68, 237, 32, 252, 33}, {95, 310, 17, 230, 32, 33}},
            {SPECIES_TOXAPEX, 495, {125, 126, 159, 71, 164, 63}, {125, 224, 70, 151, 75, 63}},
            {SPECIES_AGGRON, 530, {145, 178, 187, 77, 82, 78}, {145, 255, 117, 77, 82, 78}},
            {SPECIES_ALAKAZAM, 500, {130, 112, 52, 144, 117, 148}, {130, 106, 57, 108, 157, 148}},
            {SPECIES_MEW, 600, {175, 167, 107, 113, 122, 128}, {175, 167, 107, 113, 122, 128}},
            {SPECIES_AEGISLASH, 500, {135, 112, 147, 68, 162, 88}, {135, 211, 57, 149, 72, 88}},
        };
        static const enum Stat stats[] = {STAT_HP, STAT_ATK, STAT_DEF, STAT_SPATK, STAT_SPDEF, STAT_SPEED};
        static const u8 iv[] = {31, 31, 4, 13, 26, 21};
        static const u8 ev[] = {0, 252, 0, 120, 36, 100};
        // Engine-level fixture. The battle DSL does not expose arbitrary EVs.
        struct Pokemon *mon = GetBattlerMon(1);
        for (u32 i = 0; i < ARRAY_COUNT(fixtures); i++)
        {
            CreateMon(mon, fixtures[i].species, 50, 0, OTID_STRUCT_PLAYER_ID);
            u32 nature = NATURE_ADAMANT;
            SetMonData(mon, MON_DATA_HIDDEN_NATURE, &nature);
            for (u32 j = 0; j < ARRAY_COUNT(stats); j++)
            {
                SetMonData(mon, MON_DATA_HP_IV + stats[j], &iv[j]);
                SetMonData(mon, MON_DATA_HP_EV + stats[j], &ev[j]);
            }
            CalculateMonStats(mon);
            opponent->species = fixtures[i].species;
            CopyStanceSnapshot(0, 1);
            CreateMon(mon, SPECIES_DITTO, 1, 0, OTID_STRUCT_PLAYER_ID);
            for (u32 j = 0; j < 4; j++)
            {
                EXPECT_EQ(gBattleStruct->stanceSnapshot[0].stats[0][j], fixtures[i].shield[j + 1]);
                EXPECT_EQ(gBattleStruct->stanceSnapshot[0].stats[1][j], fixtures[i].blade[j + 1]);
            }
        }
    }
}

SINGLE_BATTLE_TEST("Stance Change keeps copied Speed Swap through a second exchange")
{
    bool32 again;
    PARAMETRIZE { again = FALSE; }
    PARAMETRIZE { again = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Speed(125); }
        OPPONENT(SPECIES_SHUCKLE) {
            Speed(25); Ability(ABILITY_STANCE_CHANGE); Moves(MOVE_NIGHT_SHADE, MOVE_CELEBRATE, MOVE_SPEED_SWAP);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(90); }
    } WHEN {
        TURN { MOVE(player, MOVE_SPEED_SWAP); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); MOVE(player, MOVE_TRANSFORM); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 1); }
        if (again)
            TURN { MOVE(opponent, MOVE_SPEED_SWAP); MOVE(player, moveSlot: 1); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->speed, again ? 90 : 125);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_BLADE);
    }
}

DOUBLE_BATTLE_TEST("Stance Change carries the donor vectors across Ally Switch")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Moves(MOVE_TRANSFORM); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Level(50); AttackIV(31); Nature(NATURE_HARDY);
            Moves(MOVE_NIGHT_SHADE, MOVE_CELEBRATE);
        }
    } WHEN {
        TURN {
            MOVE(playerRight, MOVE_ALLY_SWITCH);
            MOVE(playerLeft, moveSlot: 0, target: opponentLeft);
            MOVE(opponentRight, MOVE_CELEBRATE);
        }
    } THEN {
        EXPECT_EQ(gBattleMons[2].species, SPECIES_SHUCKLE);
        EXPECT_EQ(gBattleMons[2].attack, 250);
        EXPECT_EQ(gBattleStruct->stance[2], STANCE_BLADE);
        EXPECT(gBattleStruct->stanceSnapshot[2].valid);
        EXPECT(!gBattleStruct->stanceSnapshot[0].valid);
    }
}

SINGLE_BATTLE_TEST("Stance Change retains copied ownership through Dynamax damage and expiration")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); HPIV(28); Level(63); HP(101); DynamaxLevel(10); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); Level(51); MaxHP(3000); HP(3000);
            Moves(MOVE_SCRATCH, MOVE_PROTECT, MOVE_CELEBRATE, MOVE_NIGHT_SHADE);
        }
    } WHEN {
        TURN { MOVE(player, moveSlot: 0, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_NIGHT_SHADE); }
        TURN { MOVE(player, moveSlot: 1); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->attack, 255);
        EXPECT_EQ(player->hp, 76);
        EXPECT_EQ(player->maxHP, 151);
        EXPECT_EQ(player->species, SPECIES_SHUCKLE);
        EXPECT_EQ(gBattleStruct->dynamax.dynamaxTurns[0], 0);
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_NONE);
    }
}

SINGLE_BATTLE_TEST("Stance Change never passes a transformed Blade to the next occupant")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_BATON_PASS; }
    PARAMETRIZE { move = MOVE_SHED_TAIL; }
    PARAMETRIZE { move = MOVE_U_TURN; }
    PARAMETRIZE { move = MOVE_MEMENTO; }
    PARAMETRIZE { move = MOVE_ROAR; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE, MOVE_SPLASH); Level(50); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Moves(MOVE_NIGHT_SHADE, move, MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_CELEBRATE); }
        if (move == MOVE_ROAR)
            TURN { MOVE(player, moveSlot: 2); MOVE(opponent, MOVE_ROAR); }
        else
            TURN { MOVE(player, moveSlot: 1); MOVE(opponent, MOVE_CELEBRATE); SEND_OUT(player, 1); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicStance[0], PUBLIC_STANCE_UNKNOWN);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_STANCE_SHIELD), 0);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_STANCE_BLADE), 0);
        EXPECT_EQ(player->species, SPECIES_MEW);
        EXPECT_EQ(gBattleStruct->stance[0], STANCE_SHIELD);
        EXPECT(!gBattleStruct->stanceSnapshot[0].valid);
        EXPECT(!player->volatiles.transformed);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_DITTO);
        EXPECT_EQ(!!player->volatiles.substituteHP, move == MOVE_SHED_TAIL);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change AI evaluates invested Blade attacks and restores the holder")
{
    enum Species species = SPECIES_NONE;
    static const enum Species cases[] = {SPECIES_SHUCKLE, SPECIES_TOXAPEX, SPECIES_AGGRON, SPECIES_ALAKAZAM, SPECIES_MEW, SPECIES_AEGISLASH_SHIELD};
    for (u32 slot = 0; slot < ARRAY_COUNT(cases); slot++)
        PARAMETRIZE { species = cases[slot]; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_RAICHU) { Level(50); Ability(ABILITY_STATIC); }
        OPPONENT(species) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY);
            AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); Level(50); Moves(MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        struct BattlePokemon before = *opponent;
        struct StanceStats blade;
        EXPECT(ProjectStance(1, STANCE_BLADE, STANCE_CURRENT_HOLDER, &blade));
        EXPECT_EQ(blade.attack, before.defense);
        EXPECT_EQ(blade.defense, before.attack);
        EXPECT_EQ(blade.spAttack, before.spDefense);
        uq4_12_t eff;
        for (u32 pass = 0; pass < 2; pass++)
        {
            enum Move first = pass ? MOVE_BODY_PRESS : MOVE_SCRATCH;
            u32 result = AI_CalcDamageSaveBattlers(first, 1, 0, &eff, GIMMICK_NONE, GIMMICK_NONE).maximum;
            EXPECT_EQ(result, 22 * (pass ? 80 * blade.defense : 40 * blade.attack) / player->defense / 50 + 2);
            EXPECT_EQ(AI_CalcDamageSaveBattlers(MOVE_EMBER, 1, 0, &eff, GIMMICK_NONE, GIMMICK_NONE).maximum, 22 * 40 * blade.spAttack / player->spDefense / 50 + 2);
            EXPECT_EQ(AI_CalcDamageSaveBattlers(MOVE_NIGHT_SHADE, 1, 0, &eff, GIMMICK_NONE, GIMMICK_NONE).maximum, 50);
            EXPECT_EQ(memcmp(&before, opponent, sizeof(before)), 0);
            EXPECT_EQ(gBattleStruct->publicStance[1], PUBLIC_STANCE_UNKNOWN);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change AI evaluates exposure in action order without inspecting hidden investment")
{
    u32 speed = 0;
    bool32 room = FALSE;
    for (u32 mask = 0; mask < 6; mask++)
        PARAMETRIZE { speed = 90 + 10 * (mask % 3); room = mask >= 3; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_MEW) { Speed(speed); Moves(MOVE_TRICK_ROOM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); Speed(100); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, room ? MOVE_TRICK_ROOM : MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        u32 shield = AI_StanceIncomingDamage(1, 0, MOVE_NONE, MOVE_SCRATCH);
        u32 blade = AI_StanceIncomingDamage(1, 0, MOVE_QUICK_ATTACK, MOVE_SCRATCH);
        EXPECT_GT(shield, 0);
        EXPECT_GT(blade, shield);
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_SCRATCH, MOVE_SCRATCH),
                  speed == 100 ? (shield + blade) / 2 : ((speed < 100) != room ? blade : shield));
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_SCRATCH, MOVE_QUICK_ATTACK), shield);
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_CELEBRATE, MOVE_SCRATCH), shield);
        EXPECT_EQ(AI_StanceIncomingDamage(1, 1, MOVE_SCRATCH, MOVE_SCRATCH), 0);
        player->attack += 100;
        player->ability = ABILITY_HUGE_POWER;
        player->item = ITEM_CHOICE_BAND;
        gBattleStruct->stance[0] = STANCE_BLADE;
        gBattleStruct->stanceSnapshot[0].stats[STANCE_BLADE][0] = 500;
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_QUICK_ATTACK, MOVE_SCRATCH), blade);
    }
}

SINGLE_BATTLE_TEST("Stance Change rows distinguish local and announced stances across scene settings")
{
    bool32 native = FALSE, off = FALSE;
    u32 turns = 0;
    for (u32 mask = 0; mask < 12; mask++)
        PARAMETRIZE { native = mask & 1; off = !!(mask & 2); turns = mask / 4; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(native ? SPECIES_AEGISLASH_SHIELD : SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(native ? SPECIES_AEGISLASH_SHIELD : SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); }
    } WHEN {
        TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_PROTECT); }
        if (turns)
            TURN { MOVE(player, MOVE_FALSE_SWIPE); MOVE(opponent, MOVE_FALSE_SWIPE); }
        if (turns == 2)
            TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_PROTECT); }
    } THEN {
        ExpectLocalStance(TRUE, turns == 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_SHIELD), turns == 2);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_BLADE), turns == 1);
    }
}

SINGLE_BATTLE_TEST("Stance Change rows inherit only a public donor stance on Transform")
{
    bool32 native = FALSE, known = FALSE, repeat = FALSE;
    for (u32 mask = 0; mask < 8; mask++)
        PARAMETRIZE { native = mask & 1; known = !!(mask & 2); repeat = !!(mask & 4); }
    GIVEN {
        PLAYER(native ? SPECIES_AEGISLASH_SHIELD : SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); Speed(100); Moves(MOVE_SCRATCH, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, known ? MOVE_SCRATCH : MOVE_CELEBRATE); MOVE(opponent, MOVE_TRANSFORM); }
        if (repeat)
            TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, moveSlot: known ? 0 : 1); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_TRANSFORMED), 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_BLADE), known);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_SHIELD), 0);
    }
}

AI_DOUBLE_BATTLE_TEST("Stance Change AI separates two spread attackers around one action")
{
    bool32 room;
    PARAMETRIZE { room = FALSE; }
    PARAMETRIZE { room = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY);
        PLAYER(SPECIES_MEW) { Speed(120); }
        PLAYER(SPECIES_MEW) { Speed(80); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); Speed(100); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Speed(70); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, room ? MOVE_TRICK_ROOM : MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        u32 fast = AI_StanceIncomingDamage(1, 0, MOVE_SCRATCH, MOVE_ROCK_SLIDE);
        u32 slow = AI_StanceIncomingDamage(1, 2, MOVE_SCRATCH, MOVE_ROCK_SLIDE);
        EXPECT_GT(fast, 0);
        EXPECT_GT(slow, 0);
        EXPECT_GT(room ? fast : slow, room ? slow : fast);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change AI preserves a reactive donor and forecasts defensive recovery even on guard failure")
{
    bool32 native;
    PARAMETRIZE { native = FALSE; }
    PARAMETRIZE { native = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(native ? SPECIES_AEGISLASH_SHIELD : SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); AttackIV(31); DefenseIV(4); Nature(NATURE_ADAMANT); Level(50); Moves(MOVE_BITE);
        }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Level(20); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT(opponent->volatiles.transformed);
        EXPECT_EQ(CurrentStance(1), STANCE_BLADE);
        struct StanceSnapshot copy = gBattleStruct->stanceSnapshot[1];
        struct StanceStats stats;
        EXPECT(ProjectStance(1, STANCE_SHIELD, STANCE_CURRENT_HOLDER, &stats));
        EXPECT_EQ(stats.defense, native ? 147 : 237);
        u32 exposed = AI_StanceIncomingDamage(1, 0, MOVE_ENDURE, MOVE_BITE);
        EXPECT_GT(exposed, AI_StanceIncomingDamage(1, 0, MOVE_PROTECT, MOVE_BITE));
        EXPECT_EQ(memcmp(&copy, &gBattleStruct->stanceSnapshot[1], sizeof(copy)), 0);
        EXPECT_EQ(CurrentStance(1), STANCE_BLADE);
    }
}

static EWRAM_DATA u32 sStanceSwitchDamage = 0;

static void CaptureStanceCandidate(struct SwitchAiContext *ctx)
{
    if (ctx->partyMonIndex == PARTY_SLOT_1)
        sStanceSwitchDamage = gAiLogicData->simulatedDmg[ctx->battler][ctx->opposingBattler][0].maximum;
}

AI_SINGLE_BATTLE_TEST("Stance Change AI forecasts a fresh switch candidate without inheriting Blade")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_SMART_MON_CHOICES | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); Level(50); Moves(MOVE_SCRATCH);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        struct BattlePokemon before = *opponent;
        AiMonChoiceFunc saved = gDynamicAiMonChoiceFunc;
        sStanceSwitchDamage = 0;
        gDynamicAiMonChoiceFunc = CaptureStanceCandidate;
        GetMostSuitableMonToSwitchInto(1, SWITCH_AFTER_KO);
        gDynamicAiMonChoiceFunc = saved;
        EXPECT_EQ(sStanceSwitchDamage, 22 * 40 * 250 / player->defense / 50 + 2);
        EXPECT_EQ(CurrentStance(1), STANCE_BLADE);
        EXPECT_EQ(gBattleStruct->publicStance[1], PUBLIC_STANCE_BLADE);
        EXPECT_EQ(memcmp(&before, opponent, sizeof(before)), 0);
    }
}

SINGLE_BATTLE_TEST("Stance Change rows distinguish a public acquisition from a dormant copy and clear on replacement")
{
    bool32 copy = FALSE, leave = FALSE;
    for (u32 mask = 0; mask < 4; mask++)
        PARAMETRIZE { copy = mask & 1; leave = !!(mask & 2); }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(copy ? ABILITY_SYNCHRONIZE : ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, copy ? MOVE_TRANSFORM : MOVE_ROLE_PLAY); }
        if (leave)
            TURN { MOVE(player, MOVE_CELEBRATE); SWITCH(opponent, 1); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_SHIELD), !copy && !leave);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_BLADE), 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_TRANSFORMED), copy && !leave);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change AI estimates acquisition from dormant investment without activating it")
{
    bool32 defensive;
    PARAMETRIZE { defensive = FALSE; }
    PARAMETRIZE { defensive = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(defensive ? SPECIES_SHUCKLE : SPECIES_ALAKAZAM) {
            Ability(ABILITY_SYNCHRONIZE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(4); Level(50); Moves(MOVE_FALSE_SWIPE);
        }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Level(20); }
    } WHEN {
        TURN { MOVE(player, MOVE_FALSE_SWIPE); }
    } THEN {
        struct StanceStats blade;
        EXPECT(!ProjectStance(1, STANCE_BLADE, STANCE_CURRENT_HOLDER, &blade));
        EXPECT(ProjectStance(1, STANCE_BLADE, STANCE_ACQUISITION, &blade));
        EXPECT_EQ(blade.attack, defensive ? 250 : 65);
        EXPECT_EQ(BattlerBenefitsFromAbilityScore(1, ABILITY_STANCE_CHANGE, gAiLogicData), defensive ? DECENT_EFFECT : BAD_EFFECT);
        EXPECT_EQ(opponent->ability, ABILITY_SYNCHRONIZE);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_BLADE), 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_SHIELD), 0);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change AI resolves Photon Geyser after projecting Blade without committing a category")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_RAICHU);
        OPPONENT(SPECIES_OMASTAR) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); SpAttackIV(31); Level(50); Moves(MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        uq4_12_t eff;
        enum DamageCategory category = gBattleStruct->dynamicMoveCategory;
        EXPECT_EQ(AI_CalcDamageSaveBattlers(MOVE_PHOTON_GEYSER, 1, 0, &eff, GIMMICK_NONE, GIMMICK_NONE).maximum,
                  22 * 100 * 145 / player->defense / 50 + 2);
        EXPECT_EQ((u32)gBattleStruct->dynamicMoveCategory, category);
        EXPECT_EQ(opponent->attack, 80);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change closure chooser compares Blade attacks with Body Press")
{
    enum Species species = SPECIES_NONE;
    bool32 copy = FALSE;
    PARAMETRIZE { species = SPECIES_SHUCKLE; }
    PARAMETRIZE { species = SPECIES_AEGISLASH_SHIELD; }
    PARAMETRIZE { species = SPECIES_SHUCKLE; copy = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_PREFER_HIGHEST_DAMAGE_MOVE);
        PLAYER(copy ? species : SPECIES_RAICHU) {
            Speed(120); Level(50); MaxHP(600); HP(600);
            Ability(copy ? ABILITY_STANCE_CHANGE : ABILITY_STATIC);
            Moves(MOVE_BODY_PRESS, MOVE_STRENGTH, MOVE_CELEBRATE);
        }
        OPPONENT(copy ? SPECIES_DITTO : species) {
            Level(50); Speed(70); Ability(copy ? ABILITY_IMPOSTER : ABILITY_STANCE_CHANGE);
            Moves(MOVE_BODY_PRESS, MOVE_STRENGTH);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_STRENGTH); SCORE_GT(opponent, MOVE_STRENGTH, MOVE_BODY_PRESS); }
    } THEN {
        EXPECT_EQ(CurrentStance(1), STANCE_BLADE);
        EXPECT_EQ((bool32)opponent->volatiles.transformed, copy);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change closure chooser values fixed damage over weakened Blade special offense")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_PREFER_HIGHEST_DAMAGE_MOVE | AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_RAICHU) { Level(50); SpDefense(100); HP(49); }
        OPPONENT(SPECIES_ALAKAZAM) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); SpAttackIV(31); Level(50);
            Moves(MOVE_ENERGY_BALL, MOVE_NIGHT_SHADE);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_NIGHT_SHADE); SCORE_GT(opponent, MOVE_NIGHT_SHADE, MOVE_ENERGY_BALL); }
    } THEN {
        EXPECT_EQ(player->hp, 0);
        EXPECT_EQ(opponent->spAttack, 115);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change closure chooser takes an earlier knockout instead of guarding")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_MEW) { Level(50); HP(20); Speed(70); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Level(50); Speed(100); Moves(MOVE_PROTECT, MOVE_STRENGTH);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); EXPECT_MOVE(opponent, MOVE_STRENGTH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_STRENGTH, opponent);
    } THEN {
        EXPECT_EQ(player->hp, 0);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change closure chooser guards a threatened Blade then avoids repeating protection")
{
    bool32 room;
    PARAMETRIZE { room = FALSE; }
    PARAMETRIZE { room = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_MEW) { Nature(NATURE_HARDY); AttackIV(31); Level(50); MaxHP(600); HP(600); Speed(room ? 60 : 120); Moves(MOVE_SCRATCH, MOVE_TRICK_ROOM); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); DefenseIV(31); Level(50); Speed(80); MaxHP(100); HP(room ? 85 : 40); Moves(MOVE_STRENGTH, MOVE_PROTECT);
        }
    } WHEN {
        TURN { MOVE(player, room ? MOVE_TRICK_ROOM : MOVE_SCRATCH); EXPECT_MOVE(opponent, MOVE_STRENGTH); }
        if (room)
            TURN { MOVE(player, MOVE_SCRATCH); EXPECT_MOVE(opponent, MOVE_STRENGTH); }
        TURN { MOVE(player, MOVE_SCRATCH); EXPECT_MOVE(opponent, MOVE_PROTECT); }
        TURN { MOVE(player, MOVE_SCRATCH); EXPECT_MOVE(opponent, MOVE_STRENGTH); }
    } THEN {
        EXPECT_EQ(CurrentStance(1), STANCE_BLADE);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change closure hidden inputs independently leave public estimates unchanged")
{
    u32 change = 0;
    for (u32 variant = 0; variant < 7; variant++)
        PARAMETRIZE { change = variant; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STANCE_CHANGE); Level(50); Speed(110); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); Level(50); Speed(80); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        // Perturb one private input after observation, before a second forecast.
        u32 hit = AI_StanceIncomingDamage(1, 0, MOVE_CELEBRATE, MOVE_SCRATCH);
        EXPECT_GT(hit, 0);
        switch (change)
        {
        case 0: player->ability = ABILITY_HUGE_POWER; break;
        case 1: player->item = ITEM_CHOICE_BAND; break;
        case 2: gBattleStruct->stance[0] = STANCE_BLADE; break;
        case 3: gBattleStruct->stanceSnapshot[0].stats[STANCE_BLADE][0] = 555; break;
        case 4: gChosenMoveByBattler[0] = MOVE_PROTECT; break;
        case 5: gBattleStruct->moveTarget[0] = 0; break;
        case 6: player->species = SPECIES_ZOROARK; break;
        }
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_CELEBRATE, MOVE_SCRATCH), hit);
        // Same projected attack, but a public announcement now licenses the estimate.
        gBattleStruct->publicStance[0] = PUBLIC_STANCE_BLADE;
        EXPECT_GT(AI_StanceIncomingDamage(1, 0, MOVE_CELEBRATE, MOVE_SCRATCH), hit);
    }
}

AI_DOUBLE_BATTLE_TEST("Stance Change closure separates uncertain targets and committed team guards")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_MEW) { Level(50); Speed(60); }
        PLAYER(SPECIES_MEW) { Level(50); Speed(70); }
        OPPONENT(SPECIES_SHUCKLE) { Level(50); Ability(ABILITY_STANCE_CHANGE); Speed(90); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Speed(110); Moves(MOVE_CELEBRATE, MOVE_WIDE_GUARD, MOVE_QUICK_GUARD, MOVE_MAT_BLOCK); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        // Supply only AI observations and an ally plan. No selected player target.
        struct AiLogicData *ai = gAiLogicData;
        ai->predictingMove = FALSE;
        ai->lastUsedMove[0] = ai->lastUsedMove[2] = MOVE_SCRATCH;
        u32 single = AI_StanceIncomingDamage(1, 0, MOVE_SCRATCH, MOVE_SCRATCH);
        EXPECT_GT(single, 1);
        opponentLeft->hp = single + 1;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), 0);
        ai->lastUsedMove[2] = MOVE_ROCK_SLIDE;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), BAD_EFFECT);
        ai->lastUsedMove[0] = MOVE_CELEBRATE;
        opponentLeft->hp = 30;
        ai->partnerMove = MOVE_WIDE_GUARD;
        gAiBattleData->chosenMoveIndex[3] = 1;
        ai->battlerMovesScored &= ~(1u << 3);
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), BAD_EFFECT);
        ai->battlerMovesScored |= 1u << 3;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), 0);
        ai->lastUsedMove[2] = MOVE_SCRATCH;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), BAD_EFFECT);
        ai->partnerMove = MOVE_QUICK_GUARD;
        gAiBattleData->chosenMoveIndex[3] = 2;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), BAD_EFFECT);
        ai->lastUsedMove[2] = MOVE_QUICK_ATTACK;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_EXTREME_SPEED), 0);
        ai->lastUsedMove[2] = MOVE_FEINT;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_FAKE_OUT), BAD_EFFECT);
        ai->lastUsedMove[2] = MOVE_SCRATCH;
        ai->partnerMove = MOVE_MAT_BLOCK;
        gAiBattleData->chosenMoveIndex[3] = 3;
        gBattleStruct->battlerState[3].isFirstTurn = TRUE;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), 0);
        gBattleStruct->battlerState[3].isFirstTurn = FALSE;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), BAD_EFFECT);
        opponentLeft->moves[1] = MOVE_SCRATCH;
        ai->moveAccuracy[1][2][1] = 100;
        ai->simulatedDmg[1][2][1].minimum = playerRight->hp;
        EXPECT_EQ(AI_StanceExposureScore(1, 2, MOVE_SCRATCH), 0);
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_SCRATCH), BAD_EFFECT);
        ai->moveAccuracy[1][2][1] = 90;
        EXPECT_EQ(AI_StanceExposureScore(1, 2, MOVE_SCRATCH), BAD_EFFECT);
    }
}

AI_DOUBLE_BATTLE_TEST("Stance Change closure prices only a known earlier Instruct on the actual holder")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_MEW) { Level(50); Speed(90); }
        PLAYER(SPECIES_MEW) { Level(50); Speed(70); }
        OPPONENT(SPECIES_SHUCKLE) { Level(50); Ability(ABILITY_STANCE_CHANGE); Speed(80); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_ORANGURU) { Speed(110); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        // Engine-level post-acquisition state. Previous attack predates ownership.
        opponentLeft->moves[1] = gLastPrintedMoves[1] = MOVE_SCRATCH;
        opponentLeft->pp[1] = 5;
        opponentRight->moves[1] = MOVE_INSTRUCT;
        opponentRight->pp[1] = 5;
        gAiLogicData->moveLimitations[3] = 0;
        gAiLogicData->partnerMove = MOVE_INSTRUCT;
        gAiBattleData->chosenMoveIndex[3] = 1;
        gAiBattleData->chosenTarget[3] = 1;
        gAiLogicData->battlerMovesScored |= 1u << 3;
        u32 hit = AI_StanceIncomingDamage(1, 0, MOVE_NONE, MOVE_SCRATCH);
        EXPECT_GT(AI_StanceIncomingDamage(1, 0, MOVE_CELEBRATE, MOVE_SCRATCH), hit);
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_CELEBRATE, MOVE_QUICK_ATTACK), hit);
        gAiBattleData->chosenTarget[3] = 2;
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_CELEBRATE, MOVE_SCRATCH), hit);
        gAiBattleData->chosenTarget[3] = 1;
        opponentLeft->pp[1] = 0;
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_CELEBRATE, MOVE_SCRATCH), hit);
        EXPECT_EQ(CurrentStance(1), STANCE_SHIELD);
    }
}

DOUBLE_BATTLE_TEST("Stance Change closure partner and opponent artwork do not identify hidden abilities")
{
    bool32 hidden = FALSE, announce = FALSE;
    for (u32 variant = 0; variant < 4; variant++)
        PARAMETRIZE { hidden = variant & 1; announce = !!(variant & 2); }
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SHUCKLE) { Ability(hidden ? ABILITY_STANCE_CHANGE : ABILITY_STURDY); }
        OPPONENT(SPECIES_AEGISLASH_SHIELD) { Ability(hidden ? ABILITY_STANCE_CHANGE : ABILITY_STURDY); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        if (announce)
            TURN {
                MOVE(playerRight, MOVE_FALSE_SWIPE, target: opponentRight);
                MOVE(opponentLeft, MOVE_FALSE_SWIPE, target: playerLeft);
            }
        else
            TURN { MOVE(playerRight, MOVE_PROTECT); MOVE(opponentLeft, MOVE_PROTECT); }
    } THEN {
        u8 controller = gBattlerBattleController[2];
        gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER_PARTNER;
        for (u32 battler = 1; battler <= 2; battler++)
        {
            EXPECT_EQ(SampleBattleInfoEffect(battler, INFO_STANCE_SHIELD), 0);
            EXPECT_EQ(SampleBattleInfoEffect(battler, INFO_STANCE_BLADE), hidden && announce);
        }
        gBattlerBattleController[2] = controller;
    }
}

SINGLE_BATTLE_TEST("Stance Change closure Illusion wearing Blade artwork grants no stance row")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_AEGISLASH_BLADE) { Ability(ABILITY_STANCE_CHANGE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_PROTECT); }
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_AEGISLASH_BLADE);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_SHIELD), 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_BLADE), 0);
    }
}

SINGLE_BATTLE_TEST("Stance Change closure dormant Transform publishes Shield only after Role Play")
{
    bool32 acquire;
    PARAMETRIZE { acquire = FALSE; }
    PARAMETRIZE { acquire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_STURDY); Moves(MOVE_ROLE_PLAY, MOVE_CELEBRATE); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_STANCE_CHANGE); }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, moveSlot: 1); }
        TURN { SWITCH(player, 1); MOVE(opponent, moveSlot: acquire ? 0 : 1); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_TRANSFORMED), 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_SHIELD), acquire);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_STANCE_BLADE), 0);
        EXPECT_EQ(GetBattlerAbility(1), acquire ? ABILITY_STANCE_CHANGE : ABILITY_STURDY);
    }
}

AI_DOUBLE_BATTLE_TEST("Stance Change closure chooser attacks between faster and slower hits in both room orders")
{
    bool32 room;
    PARAMETRIZE { room = FALSE; }
    PARAMETRIZE { room = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_PREFER_HIGHEST_DAMAGE_MOVE);
        PLAYER(SPECIES_RAICHU) { Level(50); Speed(120); MaxHP(400); HP(400); Attack(100); Moves(MOVE_FAKE_OUT, MOVE_SCRATCH); }
        PLAYER(SPECIES_GENGAR) { Level(50); Speed(60); Attack(100); Moves(MOVE_TRICK_ROOM, MOVE_CELEBRATE, MOVE_SCRATCH); }
        OPPONENT(SPECIES_SHUCKLE) {
            Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); Level(50); Speed(90); Ability(ABILITY_STANCE_CHANGE);
            Moves(MOVE_BODY_PRESS, MOVE_STRENGTH);
        }
        OPPONENT(SPECIES_MEW) { Speed(50); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_FAKE_OUT, target: opponentLeft);
            MOVE(playerRight, room ? MOVE_TRICK_ROOM : MOVE_CELEBRATE);
        }
        TURN {
            MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft, WITH_RNG(RNG_DAMAGE_MODIFIER, 0));
            MOVE(playerRight, MOVE_SCRATCH, target: opponentLeft, WITH_RNG(RNG_DAMAGE_MODIFIER, 0));
            EXPECT_MOVE(opponentLeft, MOVE_STRENGTH, target: playerLeft);
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, room ? playerRight : playerLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_STRENGTH, opponentLeft);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, room ? playerLeft : playerRight);
    } THEN {
        EXPECT_EQ(CurrentStance(1), STANCE_BLADE);
        u32 fast = AI_StanceIncomingDamage(1, 0, MOVE_PROTECT, MOVE_ROCK_SLIDE);
        EXPECT_GT(AI_StanceIncomingDamage(1, 0, MOVE_ENDURE, MOVE_ROCK_SLIDE), fast);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change closure chooser damage bounds contain actual Blade hits and conversions")
{
    enum Move move = MOVE_NONE;
    enum Gimmick gimmick = GIMMICK_NONE;
    PARAMETRIZE { move = MOVE_BODY_PRESS; }
    PARAMETRIZE { move = MOVE_PHOTON_GEYSER; }
    PARAMETRIZE { move = MOVE_TERA_BLAST; gimmick = GIMMICK_TERA; }
    PARAMETRIZE { move = MOVE_SCRATCH; gimmick = GIMMICK_DYNAMAX; }
    PARAMETRIZE { move = MOVE_SCRATCH; gimmick = GIMMICK_Z_MOVE; }
    PARAMETRIZE { move = MOVE_NIGHT_SHADE; }
    PARAMETRIZE { move = MOVE_SWIFT; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_RAICHU) { Level(50); MaxHP(400); HP(400); Defense(100); SpDefense(120); }
        OPPONENT(SPECIES_OMASTAR) {
            Ability(ABILITY_STANCE_CHANGE); Nature(NATURE_HARDY); AttackIV(31); SpAttackIV(31); DefenseIV(31); Level(50);
            if (gimmick == GIMMICK_TERA)
                TeraType(TYPE_NORMAL);
            if (gimmick == GIMMICK_DYNAMAX)
                DynamaxLevel(10);
            if (gimmick == GIMMICK_Z_MOVE)
                Item(ITEM_NORMALIUM_Z);
            Moves(move);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, move, gimmick: gimmick); }
    } THEN {
        // THEN may see next turn's cache after the one-use crystal was spent.
        // Explicitly ask for the chosen conversion and compare with the hit.
        uq4_12_t eff;
        struct SimulatedDamage preview = AI_CalcDamageSaveBattlers(move, 1, 0, &eff, gimmick, GIMMICK_NONE);
        if (gimmick == GIMMICK_Z_MOVE)
            EXPECT_GT(preview.minimum, AI_CalcDamageSaveBattlers(move, 1, 0, &eff, GIMMICK_NONE, GIMMICK_NONE).maximum);
        else
            EXPECT_EQ(preview.maximum, gAiLogicData->simulatedDmg[1][0][0].maximum);
        u32 hit = player->maxHP - player->hp;
        EXPECT_GT(hit, 0);
        EXPECT_GE(hit, preview.minimum);
        EXPECT_LE(hit, preview.maximum);
        EXPECT_EQ(opponent->attack, 145);
        EXPECT_EQ(opponent->defense, 80);
        EXPECT_EQ(opponent->spAttack, 90);
    }
}

AI_SINGLE_BATTLE_TEST("Stance Change closure prices the cost of restoring a weaker Shield separately from blocking")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_MEW) { Level(50); }
        OPPONENT(SPECIES_SHARPEDO) { Level(50); Ability(ABILITY_STANCE_CHANGE); Moves(MOVE_FALSE_SWIPE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        gAiLogicData->lastUsedMove[0] = MOVE_SCRATCH;
        u32 blade = AI_StanceIncomingDamage(1, 0, MOVE_ENDURE, MOVE_SCRATCH);
        u32 shield = AI_StanceIncomingDamage(1, 0, MOVE_PROTECT, MOVE_SCRATCH);
        EXPECT_GT(shield, blade);
        opponent->hp = shield;
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_PROTECT), BAD_EFFECT);
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_ENDURE), 0);
        EXPECT_EQ(AI_StanceExposureScore(1, 0, MOVE_RECOVER), 0);
        gBattleStruct->gimmick.usableGimmick[1] = GIMMICK_DYNAMAX;
        EXPECT_EQ(AI_StanceIncomingDamage(1, 0, MOVE_ENDURE, MOVE_SCRATCH), shield);
    }
}
