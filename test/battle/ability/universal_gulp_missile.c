#include "global.h"
#include "test/battle.h"
#include "battle_message.h"
#include "string_util.h"
#include "constants/battle_string_ids.h"
#include "battle_util.h"
#include "battle_ai_main.h"
#include "battle_ai_util.h"
#include "battle_controllers.h"
#include "constants/battle_info.h"

u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label);

AI_SINGLE_BATTLE_TEST("Universal Gulp Missile samples the exact HP band once in either scene")
{
    bool32 off, special;
    u32 hp, maximum;
    for (u32 i = 0; i < 2; i++)
    {
        PARAMETRIZE { off = i; special = TRUE; hp = 100; maximum = 200; }
        PARAMETRIZE { off = i; special = FALSE; hp = 101; maximum = 201; }
        PARAMETRIZE { off = i; special = TRUE; hp = 100; maximum = 201; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); HP(hp); MaxHP(maximum); Attack(100); SpAttack(special ? 101 : 99); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } SCENE {
        if (special) {
            MESSAGE("Mew caught a Pikachu!");
            NOT MESSAGE("Mew caught a Pikachu!");
        } else {
            MESSAGE("Mew caught an Arrokuda!");
            NOT MESSAGE("Mew caught an Arrokuda!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MEW);
        EXPECT_EQ(player->hp, hp);
        EXPECT_EQ(player->types[0], TYPE_PSYCHIC);
        EXPECT_EQ(player->attack, 100);
        EXPECT_EQ(MissileFor(0, TRUE), special ? MISSILE_PIKACHU : MISSILE_ARROKUDA);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_PIKACHU), special);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_ARROKUDA), !special);
        EXPECT_EQ(gBattleControllerExecFlags, 0);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile requires real impact and ordinary Hunting Strike")
{
    u32 mode = 0;
    for (u32 i = 0; i < 9; i++)
        PARAMETRIZE { mode = i; }
    GIVEN {
        PLAYER(SPECIES_EEVEE) { Ability(mode == 0 ? ABILITY_RUN_AWAY : ABILITY_GULP_MISSILE); Speed(50); Item(mode == 5 ? ITEM_NORMALIUM_Z : ITEM_NONE); }
        OPPONENT(mode == 1 ? SPECIES_GASTLY : SPECIES_WOBBUFFET) { Speed(100); HP(800); MaxHP(800); }
    } WHEN {
        if (mode == 6) {
            TURN { MOVE(player, MOVE_SURF); }
            TURN { MOVE(player, MOVE_DIVE); }
            TURN { SKIP_TURN(player); }
        } else if (mode == 4 || mode == 5) {
            TURN { MOVE(player, MOVE_HUNTING_STRIKE, gimmick: mode == 4 ? GIMMICK_DYNAMAX : GIMMICK_Z_MOVE); }
        } else {
            TURN {
                if (mode == 2) MOVE(opponent, MOVE_PROTECT);
                if (mode == 7) MOVE(opponent, MOVE_SUBSTITUTE);
                MOVE(player, MOVE_HUNTING_STRIKE, hit: mode != 3);
            }
        }
    } THEN {
        EXPECT_EQ(MissileFor(0, TRUE), mode >= 7 ? MISSILE_ARROKUDA : MISSILE_EMPTY);
        if (mode == 7) EXPECT_EQ(opponent->hp, 600);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile fires exactly once and respects damage and effect protection")
{
    enum Ability ability;
    enum Move move;
    bool32 low;
    PARAMETRIZE { ability = ABILITY_MAGIC_GUARD; move = MOVE_SCRATCH; low = FALSE; }
    PARAMETRIZE { ability = ABILITY_CLEAR_BODY; move = MOVE_SWIFT; low = FALSE; }
    PARAMETRIZE { ability = ABILITY_LIMBER; move = MOVE_DOUBLE_KICK; low = TRUE; }
    PARAMETRIZE { ability = ABILITY_MAGIC_GUARD; move = MOVE_SWIFT; low = TRUE; }
    PARAMETRIZE { ability = ABILITY_RUN_AWAY; move = MOVE_DOUBLE_KICK; low = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { HP(low ? 400 : 800); MaxHP(800); Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); HP(803); MaxHP(803); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        TURN { MOVE(opponent, move); }
    } SCENE {
        HP_BAR(opponent);
        if (ability != ABILITY_MAGIC_GUARD) HP_BAR(opponent, damage: 200);
        NOT HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_EMPTY);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - (!low && ability != ABILITY_CLEAR_BODY));
        EXPECT_EQ(!!(opponent->status1 & STATUS1_PARALYSIS), low && ability != ABILITY_LIMBER);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_ARROKUDA), 0);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile ignores indirect and Substitute damage then reloads after discharge")
{
    bool32 reload;
    PARAMETRIZE { reload = FALSE; }
    PARAMETRIZE { reload = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { HP(800); MaxHP(800); Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); MOVE(opponent, MOVE_WILL_O_WISP); }
        if (reload) {
            TURN { MOVE(opponent, MOVE_SCRATCH); }
            TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        } else {
            TURN { MOVE(player, MOVE_SUBSTITUTE); }
            TURN { MOVE(opponent, MOVE_SCRATCH); }
        }
    } THEN {
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_ARROKUDA);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - reload);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile belongs to the original Skill Swap occupant")
{
    bool32 regain;
    PARAMETRIZE { regain = FALSE; }
    PARAMETRIZE { regain = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_RUN_AWAY); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_EEVEE) { Ability(ABILITY_GULP_MISSILE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_HUNTING_STRIKE); }
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        if (regain) TURN { MOVE(player, MOVE_SKILL_SWAP); }
    } THEN {
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_EMPTY);
        EXPECT_EQ(MissileFor(1, FALSE), MISSILE_ARROKUDA);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_ARROKUDA), regain);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_FISH_ASLEEP), !regain);
        gBattleStruct->missile[1] = MISSILE_PIKACHU;
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_PIKACHU), 0);
        EXPECT_EQ(MissileFor(1, FALSE), MISSILE_EMPTY);
        gBattleStruct->missile[1] = MISSILE_MASK | MISSILE_PUBLIC;
        EXPECT_EQ(MissileFor(1, TRUE), MISSILE_EMPTY);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile starts empty on deployment and never follows Baton Pass")
{
    u32 mode = 0;
    for (u32 i = 0; i < 3; i++) PARAMETRIZE { mode = i; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); }
        PLAYER(SPECIES_EEVEE) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        if (!mode) TURN { SWITCH(player, 1); }
        if (mode == 1) TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 1); }
        if (mode == 2) TURN { MOVE(opponent, MOVE_ROAR); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MEW);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_EMPTY);
    }
}

DOUBLE_BATTLE_TEST("Universal Gulp Missile settles both spread victims even after attacker KO")
{
    bool32 lethal;
    PARAMETRIZE { lethal = FALSE; }
    PARAMETRIZE { lethal = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); HP(800); MaxHP(800); }
        PLAYER(SPECIES_EEVEE) { Ability(ABILITY_GULP_MISSILE); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(lethal ? 100 : 800); MaxHP(800); }
        OPPONENT(SPECIES_SNORLAX) { HP(800); MaxHP(800); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_HUNTING_STRIKE, target: opponentRight);
            MOVE(playerRight, MOVE_HUNTING_STRIKE, target: opponentRight);
        }
        TURN { MOVE(opponentLeft, MOVE_SWIFT); }
    } THEN {
        EXPECT_EQ(opponentLeft->hp, lethal ? 0 : 400);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_EMPTY);
        EXPECT_EQ(MissileFor(2, TRUE), MISSILE_EMPTY);
        EXPECT_EQ(gBattleControllerExecFlags, 0);
    }
}

DOUBLE_BATTLE_TEST("Universal Gulp Missile follows Ally Switch with public evidence and fires on allies")
{
    bool32 attack;
    PARAMETRIZE { attack = FALSE; }
    PARAMETRIZE { attack = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SNORLAX);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_EEVEE) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_HUNTING_STRIKE, target: playerLeft); }
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); }
        if (attack) TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: opponentRight); }
    } THEN {
        EXPECT_EQ(MissileFor(1, TRUE), MISSILE_EMPTY);
        EXPECT_EQ(SampleBattleInfoEffect(3, INFO_ARROKUDA), !attack);
        EXPECT_EQ(opponentLeft->hp, attack ? 600 : 800);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile cannot chain when two loaded holders trade blows")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_EEVEE) { Ability(ABILITY_GULP_MISSILE); HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        TURN { MOVE(opponent, MOVE_HUNTING_STRIKE); }
    } THEN {
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_EMPTY);
        EXPECT_EQ(MissileFor(1, FALSE), MISSILE_ARROKUDA);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - 1);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile Trace and Skill Swap can load independently with Metronome")
{
    bool32 trace;
    PARAMETRIZE { trace = FALSE; }
    PARAMETRIZE { trace = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(trace ? ABILITY_TRACE : ABILITY_RUN_AWAY); }
        OPPONENT(SPECIES_EEVEE) { HP(800); MaxHP(800); Ability(ABILITY_GULP_MISSILE); }
    } WHEN {
        if (!trace) TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_METRONOME, WITH_RNG(RNG_METRONOME, MOVE_HUNTING_STRIKE)); }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_GULP_MISSILE);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_ARROKUDA);
        EXPECT_EQ(MissileFor(1, TRUE), MISSILE_EMPTY);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile Transform and Imposter copy appearance only then independently load")
{
    bool32 imposter, load;
    for (u32 i = 0; i < 2; i++)
    {
        PARAMETRIZE { imposter = i; load = TRUE; }
        PARAMETRIZE { imposter = i; load = FALSE; }
    }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Moves(MOVE_HUNTING_STRIKE, MOVE_CELEBRATE, MOVE_TRANSFORM); Ability(imposter ? ABILITY_IMPOSTER : ABILITY_GULP_MISSILE); HP(800); MaxHP(800); }
        OPPONENT(SPECIES_CRAMORANT_GORGING) { HP(800); MaxHP(800); Moves(MOVE_HUNTING_STRIKE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        if (!imposter) {
            TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        }
        TURN { SWITCH(opponent, 1); MOVE(player, MOVE_CELEBRATE); }
        if (load) TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GORGING);
        EXPECT_EQ(MissileFor(0, TRUE), load ? MISSILE_ARROKUDA : MISSILE_EMPTY);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_COPIED_PREY), !load);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile survives Mega retention or goes dormant on loss")
{
    bool32 retain;
    PARAMETRIZE { retain = TRUE; }
    PARAMETRIZE { retain = FALSE; }
    GIVEN {
        PLAYER(SPECIES_AGGRON) {
            Ability(ABILITY_GULP_MISSILE); Item(ITEM_AGGRONITE);
            FormAbility(SPECIES_AGGRON_MEGA, retain ? ABILITY_GULP_MISSILE : ABILITY_FILTER);
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_AGGRON_MEGA);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_ARROKUDA);
        EXPECT_EQ(player->ability, retain ? ABILITY_GULP_MISSILE : ABILITY_FILTER);
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_FISH_ASLEEP), !retain);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile persists through Tera Stellar and both Dynamax forms")
{
    u32 mode = 0;
    for (u32 i = 0; i < 4; i++) PARAMETRIZE { mode = i; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_GULP_MISSILE);
            if (mode < 2) { TeraType(mode == 1 ? TYPE_STELLAR : TYPE_WATER); }
            else { GigantamaxFactor(mode == 3); DynamaxLevel(10); FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_GULP_MISSILE); }
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: mode < 2 ? GIMMICK_TERA : GIMMICK_DYNAMAX); }
        if (mode >= 2) {
            TURN { MOVE(player, MOVE_SCRATCH); }
            TURN { MOVE(player, MOVE_SCRATCH); }
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_ARROKUDA);
    }
}

DOUBLE_BATTLE_TEST("Universal Gulp Missile uses attacker unscaled maximum HP with minimum one")
{
    bool32 maxed;
    PARAMETRIZE { maxed = TRUE; }
    PARAMETRIZE { maxed = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); HP(800); MaxHP(800); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_EEVEE) { HP(maxed ? 200 : 3); MaxHP(maxed ? 200 : 3); DynamaxLevel(10); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_HUNTING_STRIKE, target: opponentRight); }
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft, gimmick: maxed ? GIMMICK_DYNAMAX : GIMMICK_NONE); }
    } THEN {
        EXPECT_EQ(opponentLeft->hp, maxed ? 350 : 2);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_EMPTY);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile lethal hit fires before revival returns empty")
{
    GIVEN {
        PLAYER(SPECIES_EEVEE) { HP(1); Ability(ABILITY_GULP_MISSILE); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        TURN { MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT(opponent->status1 & STATUS1_PARALYSIS);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_EMPTY);
    }
}

bool32 ShieldsLabelsFit(void);

AI_SINGLE_BATTLE_TEST("Universal Gulp Missile AI evaluates witnessed payload only and preserves state")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_EEVEE) { HP(200); MaxHP(200); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT(ShieldsLabelsFit());
        gAiThinkingStruct->movesetIndex = 0;
        gAiLogicData->simulatedDmg[1][0][0].minimum = 100;
        gAiLogicData->abilities[1] = ABILITY_RUN_AWAY;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SCRATCH), 0);
        gBattleStruct->missile[0] = MISSILE_ARROKUDA;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SCRATCH), 0);
        gBattleStruct->missile[0] |= MISSILE_PUBLIC;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SCRATCH), -3);
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_DOUBLE_KICK), -3);
        EXPECT_EQ(gBattleStruct->missile[0], MISSILE_ARROKUDA | MISSILE_PUBLIC);
        EXPECT_EQ(opponent->hp, 200);
        gAiLogicData->abilities[1] = ABILITY_CLEAR_BODY;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SCRATCH), -2);
        gAiLogicData->abilities[1] = ABILITY_MAGIC_GUARD;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SCRATCH), -1);
        gBattleStruct->missile[0] = MISSILE_PIKACHU | MISSILE_PUBLIC;
        gBattlerAbility = 0;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SCRATCH), -2);
        EXPECT_EQ(gBattlerAbility, 0);
        opponent->status1 = STATUS1_BURN;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SCRATCH), 0);
        gAiLogicData->abilities[1] = ABILITY_GULP_MISSILE;
        opponent->hp = 50;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SCRATCH), -6);
        gBattleStruct->missile[0] |= MISSILE_DORMANT;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_HUNTING_STRIKE), 1);
        gAiLogicData->simulatedDmg[1][0][0].minimum = 0;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_HUNTING_STRIKE), 0);
    }
}

AI_DOUBLE_BATTLE_TEST("Universal Gulp Missile AI prices spread once per public victim and stops at KO")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_EEVEE) { HP(200); MaxHP(200); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {}
    } THEN {
        gAiThinkingStruct->movesetIndex = 0;
        gAiLogicData->abilities[1] = ABILITY_RUN_AWAY;
        gAiLogicData->simulatedDmg[1][0][0].minimum = 100;
        gAiLogicData->simulatedDmg[1][2][0].minimum = 100;
        gAiLogicData->simulatedDmg[1][3][0].minimum = 100;
        gBattleStruct->missile[0] = MISSILE_PUBLIC | MISSILE_ARROKUDA;
        gBattleStruct->missile[2] = MISSILE_ARROKUDA;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SWIFT), -3);
        gBattleStruct->missile[2] |= MISSILE_PUBLIC;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SWIFT), -6);
        opponentLeft->hp = 50;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SWIFT), -6);
        opponentLeft->hp = 100;
        EXPECT_EQ(AI_MissileScore(1, 0, MOVE_SWIFT), -9);
        EXPECT_EQ(opponentLeft->hp, 100);
    }
}

DOUBLE_BATTLE_TEST("Universal Gulp Missile Receiver and Power of Alchemy inherit no prey on residual KO")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_RECEIVER; }
    PARAMETRIZE { ability = ABILITY_POWER_OF_ALCHEMY; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_PASSIMIAN) { Ability(ability); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); HP(1); Status1(STATUS1_BURN); }
    } WHEN {
        TURN { MOVE(opponentRight, MOVE_HUNTING_STRIKE, target: playerLeft); }
    } THEN {
        EXPECT_EQ(opponentLeft->ability, ABILITY_GULP_MISSILE);
        EXPECT_EQ(MissileFor(1, TRUE), MISSILE_EMPTY);
        EXPECT_EQ(MissileFor(3, TRUE), MISSILE_EMPTY);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile new Transform discards existing prey and a copied load discharges independently")
{
    bool32 fire;
    PARAMETRIZE { fire = TRUE; }
    PARAMETRIZE { fire = FALSE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_GULP_MISSILE); HP(800); MaxHP(800); Moves(MOVE_HUNTING_STRIKE, MOVE_TRANSFORM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); HP(800); MaxHP(800); Moves(MOVE_HUNTING_STRIKE, MOVE_SCRATCH, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        if (fire) {
            TURN { MOVE(player, MOVE_HUNTING_STRIKE); MOVE(opponent, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SCRATCH); }
        }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_EMPTY);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - fire);
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile catch text respects presented Illusion identity")
{
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_EEVEE);
    } WHEN {
        TURN {}
    } THEN {
        u8 buffer[256];
        enum BattlerId saved = gBattlerAttacker;
        gBattlerAttacker = 0;
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        BattleStringExpandPlaceholders(gBattleStringsTable[STRINGID_CAUGHTPIKACHU], buffer, sizeof(buffer));
        EXPECT_EQ(StringCompare(buffer, COMPOUND_STRING("Mew caught\na Pikachu!")), 0);
        gBattlerAttacker = saved;
    }
}

SINGLE_BATTLE_TEST("Universal Gulp Missile retains original prey across the half HP boundary")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_GULP_MISSILE); HP(500); MaxHP(800); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
        TURN { MOVE(player, MOVE_SUBSTITUTE); }
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } THEN {
        EXPECT_EQ(player->hp, 300);
        EXPECT_EQ(MissileFor(0, TRUE), MISSILE_ARROKUDA);
    }
}
