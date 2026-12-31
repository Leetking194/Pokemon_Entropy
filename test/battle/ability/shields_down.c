#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_script_commands.h"
#include "battle_gfx_sfx_util.h"
#include "data.h"
#include "decompress.h"
#include "palette.h"
#include "malloc.h"
#include "graphics.h"

SINGLE_BATTLE_TEST("Minior Core doesn't transform into Minior Meteor on switch-in if it has 1/2 or less health")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_MINIOR_CORE) { Ability(ABILITY_SHIELDS_DOWN); HP(50); MaxHP(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
    } SCENE {
        NONE_OF {
            ABILITY_POPUP(opponent, ABILITY_SHIELDS_DOWN);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
        }
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_MINIOR_CORE);
    }
}

SINGLE_BATTLE_TEST("Minior Core transforms into Minior Meteor on switch-in if it has more than 1/2 health")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_MINIOR_CORE) { Ability(ABILITY_SHIELDS_DOWN); HP(51); MaxHP(101); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_SHIELDS_DOWN);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_MINIOR_METEOR);
    }
}

SINGLE_BATTLE_TEST("Minior Core transforms into Minior Meteor on battle start if it has more than 1/2 health")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_MINIOR_CORE) { Ability(ABILITY_SHIELDS_DOWN); HP(51); MaxHP(101); }
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_SHIELDS_DOWN);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_MINIOR_METEOR);
    }
}

SINGLE_BATTLE_TEST("Shields Down protects Minior Meteor from status conditions")
{
    enum Species species;
    u32 hp;
    PARAMETRIZE { species = SPECIES_MINIOR_METEOR; hp = 300; }
    PARAMETRIZE { species = SPECIES_MINIOR_CORE; hp = 100; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_WILL_O_WISP) == EFFECT_NON_VOLATILE_STATUS);
        ASSUME(GetMoveNonVolatileStatus(MOVE_WILL_O_WISP) == MOVE_EFFECT_BURN);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(species) { Ability(ABILITY_SHIELDS_DOWN); HP(hp); MaxHP(300); }
    } WHEN {
        TURN { MOVE(player, MOVE_WILL_O_WISP); }
    } SCENE {
        if (species == SPECIES_MINIOR_METEOR)
            NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_WILL_O_WISP, player);
        else
            ANIMATION(ANIM_TYPE_MOVE, MOVE_WILL_O_WISP, player);
    } THEN {
        if (species == SPECIES_MINIOR_METEOR)
            EXPECT_EQ(opponent->status1, STATUS1_NONE);
        else
            EXPECT(opponent->status1 & STATUS1_BURN);
    }
}

WILD_BATTLE_TEST("Wild Minior appear in Meteor form without transforming")// To be replaced with WILD_DOUBLE_BATTLE_TEST when that is made possible.
{
    GIVEN {
        PLAYER(SPECIES_MINIOR_CORE) { Ability(ABILITY_SHIELDS_DOWN); }
        OPPONENT(SPECIES_MINIOR_CORE) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(player, ABILITY_SHIELDS_DOWN);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        NONE_OF {
            ABILITY_POPUP(opponent, ABILITY_SHIELDS_DOWN);
	    ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
        }
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_MINIOR_METEOR);
        EXPECT_EQ(player->species, SPECIES_MINIOR_METEOR);
    }
}

SINGLE_BATTLE_TEST("Trainers' Minior appear in Core form")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) 
        OPPONENT(SPECIES_MINIOR_METEOR) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_SHIELDS_DOWN);
	ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_MINIOR_METEOR);
    }
}


TEST("Shields Down interpolates positive Speed bonuses before rounding ties")
{
    static const u16 cases[][2] = {
        {0,130}, {199,130}, {200,130}, {205,129}, {225,123}, {250,115},
        {300,100}, {315,96}, {350,85}, {400,70}, {420,65}, {440,60},
        {445,59}, {450,58}, {465,54}, {480,50}, {490,48}, {500,45},
        {505,44}, {525,40}, {550,35}, {600,25}, {650,15}, {675,12},
        {700,8}, {725,7}, {750,5}, {751,5}, {1530,5},
    };
    for (u32 row = 0; row < ARRAY_COUNT(cases); row++)
        EXPECT_EQ(GetShieldsDownSpeedBonus(cases[row][0]), cases[row][1]);
}

TEST("Shields Down preserves destination investment and uses real native forms")
{
    // Independent level 50 Adamant expectations in HP, Atk, Def, SpA, SpD, Spe order.
    static const struct {
        enum Species species;
        u16 meteor[6];
        u16 core[6];
    } cases[] = {
        {SPECIES_SHUCKLE, {95,68,237,32,252,33}, {95,310,17,230,32,77}},
        {SPECIES_TOXAPEX, {125,126,159,71,164,63}, {125,224,70,151,75,109}},
        {SPECIES_AGGRON, {145,178,187,77,82,78}, {145,255,117,77,82,117}},
        {SPECIES_ALAKAZAM, {130,112,52,144,117,148}, {130,106,57,108,157,193}},
        {SPECIES_MEW, {175,167,107,113,122,128}, {175,167,107,113,122,153}},
        {SPECIES_MINIOR_METEOR, {135,123,107,77,122,88}, {135,167,67,113,82,148}},
    };
    static const enum Stat stats[] = {STAT_HP, STAT_ATK, STAT_DEF, STAT_SPATK, STAT_SPDEF, STAT_SPEED};
    static const u8 iv[] = {31,31,4,13,26,21}, ev[] = {0,252,0,120,36,100};
    struct Pokemon mon;
    for (u32 row = 0; row < ARRAY_COUNT(cases); row++)
    {
        enum Species species = cases[row].species;
        CreateMon(&mon, species, 50, 0, OTID_STRUCT_PLAYER_ID);
        u32 nature = NATURE_ADAMANT;
        SetMonData(&mon, MON_DATA_HIDDEN_NATURE, &nature);
        for (u32 j = 0; j < NUM_STATS; j++)
        {
            SetMonData(&mon, MON_DATA_HP_IV + stats[j], &iv[j]);
            SetMonData(&mon, MON_DATA_HP_EV + stats[j], &ev[j]);
        }
        CalculateMonStats(&mon);
        for (u32 j = 0; j < NUM_STATS; j++)
            EXPECT_EQ(GetMonData(&mon, MON_DATA_MAX_HP + stats[j]), cases[row].meteor[j]);
        if (species == SPECIES_MINIOR_METEOR)
        {
            species = SPECIES_MINIOR_CORE;
            SetMonData(&mon, MON_DATA_SPECIES, &species);
            CalculateMonStats(&mon);
            for (u32 j = 0; j < NUM_STATS; j++)
                EXPECT_EQ(GetMonData(&mon, MON_DATA_MAX_HP + stats[j]), cases[row].core[j]);
            continue;
        }
        for (u32 j = 1; j < NUM_STATS; j++)
        {
            EXPECT_EQ(CalculateShieldsDownStat(&mon, species, stats[j], FALSE), cases[row].meteor[j]);
            EXPECT_EQ(CalculateShieldsDownStat(&mon, species, stats[j], TRUE), cases[row].core[j]);
        }
        if (species == SPECIES_SHUCKLE)
        {
            u32 trained = TRUE, odd = 99;
            SetMonData(&mon, MON_DATA_SPEED_EV, &odd);
            EXPECT_EQ(CalculateShieldsDownStat(&mon, species, STAT_SPEED, TRUE), 76);
            SetMonData(&mon, MON_DATA_SPEED_EV, &ev[5]);
            SetMonData(&mon, MON_DATA_HYPER_TRAINED_SPEED, &trained);
            EXPECT_EQ(CalculateShieldsDownStat(&mon, species, STAT_SPEED, TRUE), 82);
        }
    }
}

SINGLE_BATTLE_TEST("Shields Down settles odd and even HP exactly and announces initial Core once")
{
    u32 hp, maximum;
    PARAMETRIZE { hp = 51; maximum = 100; }
    PARAMETRIZE { hp = 50; maximum = 100; }
    PARAMETRIZE { hp = 51; maximum = 101; }
    PARAMETRIZE { hp = 50; maximum = 101; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(hp); MaxHP(maximum); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
        TURN {}
    } SCENE {
        if (hp == 50) {
            ABILITY_POPUP(player, ABILITY_SHIELDS_DOWN);
            MESSAGE("Mew entered Core Mode!");
        }
        NOT ABILITY_POPUP(player, ABILITY_SHIELDS_DOWN);
    } THEN {
        EXPECT_EQ(GetShieldsDownMode(0, player->ability), hp == 50 ? SHIELDS_CORE : SHIELDS_METEOR);
        EXPECT_EQ(player->hp, hp);
        EXPECT_EQ(player->maxHP, maximum);
    }
}

SINGLE_BATTLE_TEST("Shields Down Shuckle cycles invested stats and changes real action order")
{
    bool32 finishCore, off;
    for (u32 scene = 0; scene < 2; scene++) {
        PARAMETRIZE { finishCore = FALSE; off = scene; }
        PARAMETRIZE { finishCore = TRUE; off = scene; }
    }
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_SHUCKLE) {
            Nature(NATURE_HARDY); Ability(ABILITY_SHIELDS_DOWN);
            HPIV(31); AttackIV(31); DefenseIV(31); SpeedIV(31); SpAttackIV(31); SpDefenseIV(31); Level(50); Speed(25);
        }
        OPPONENT(SPECIES_SLOWPOKE) { Level(48); Nature(NATURE_HARDY); SpeedIV(31); Speed(34); }
    } WHEN {
        TURN { MOVE(player, MOVE_IRON_DEFENSE); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(player, MOVE_RECOVER); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (!finishCore)
            TURN { MOVE(player, MOVE_RECOVER); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_SHIELDS_DOWN);
        MESSAGE("The opposing Slowpoke used Seismic Toss!");
        MESSAGE("Shuckle used Iron Defense!");
        MESSAGE("Shuckle entered Core Mode!");
        MESSAGE("Shuckle used Recover!");
        MESSAGE("The opposing Slowpoke used Celebrate!");
        MESSAGE("Shuckle entered Meteor Mode!");
        MESSAGE("Shuckle entered Core Mode!");
        if (!finishCore)
            MESSAGE("Shuckle entered Meteor Mode!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_SHUCKLE);
        EXPECT_EQ(player->maxHP, 95);
        EXPECT_EQ(player->hp, finishCore ? 47 : 95);
        EXPECT_EQ(player->attack, finishCore ? 250 : 30);
        EXPECT_EQ(player->defense, finishCore ? 30 : 250);
        EXPECT_EQ(player->spAttack, finishCore ? 250 : 30);
        EXPECT_EQ(player->spDefense, finishCore ? 30 : 250);
        EXPECT_EQ(player->speed, finishCore ? 69 : 25);
        EXPECT_EQ(player->statStages[STAT_DEF], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPEED), 25);
    }
}

SINGLE_BATTLE_TEST("Shields Down retains native color for either supplied form and both thresholds")
{
    enum Species start = SPECIES_NONE, meteor = SPECIES_NONE, core = SPECIES_NONE;
    bool32 low = FALSE;
    for (u32 color = 0; color < 7; color++) {
        for (u32 shell = 0; shell < 2; shell++) {
            for (u32 half = 0; half < 2; half++) {
                PARAMETRIZE {
                    core = SPECIES_MINIOR_CORE_RED + color;
                    meteor = color ? SPECIES_MINIOR_METEOR_ORANGE + color - 1 : SPECIES_MINIOR_METEOR_RED;
                    start = shell ? meteor : core;
                    low = half;
                }
            }
        }
    }
    GIVEN {
        PLAYER(start) { Ability(ABILITY_SHIELDS_DOWN); HP(low ? 50 : 51); MaxHP(101); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(player->species, low ? core : meteor);
        EXPECT_EQ(IsShieldsDownProtected(0, player->ability), !low);
    }
}

SINGLE_BATTLE_TEST("Shields Down checks the active shell when Yawn expires before the HP check")
{
    u32 turns;
    PARAMETRIZE { turns = 1; }
    PARAMETRIZE { turns = 2; }
    PARAMETRIZE { turns = 3; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(40); MaxHP(100); Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_YAWN); MOVE(player, turns == 3 ? MOVE_CELEBRATE : MOVE_RECOVER); }
        if (turns != 1)
            TURN { MOVE(player, turns == 3 ? MOVE_RECOVER : MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(GetShieldsDownMode(0, player->ability), SHIELDS_METEOR);
        EXPECT_EQ((u32)player->volatiles.yawn, turns == 1);
        EXPECT_EQ(!!(player->status1 & STATUS1_SLEEP), turns == 3);
    }
}

SINGLE_BATTLE_TEST("Shields Down tests Rest against current mode and keeps sleep through Meteor restoration")
{
    bool32 core = FALSE;
    PARAMETRIZE { core = TRUE; }
    PARAMETRIZE { core = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(core ? 40 : 60); MaxHP(100); Status1(STATUS1_BURN); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_REST); }
    } THEN {
        EXPECT_EQ(!!(player->status1 & STATUS1_SLEEP), core);
        EXPECT_EQ(!!(player->status1 & STATUS1_BURN), !core);
        EXPECT_EQ(player->hp == player->maxHP, core);
        EXPECT(IsShieldsDownProtected(0, player->ability));
    }
}

SINGLE_BATTLE_TEST("Shields Down guards status recipients through direct moves, secondary effects and ability bypass")
{
    enum Move move = MOVE_NONE;
    enum Ability attacker = ABILITY_NONE;
    u32 mask = 0;
    bool32 core = FALSE;
    for (u32 low = 0; low < 2; low++) {
        PARAMETRIZE { core = low; move = MOVE_WILL_O_WISP; mask = STATUS1_BURN; attacker = ABILITY_MOLD_BREAKER; }
        PARAMETRIZE { core = low; move = MOVE_TOXIC; mask = STATUS1_TOXIC_POISON; attacker = ABILITY_TERAVOLT; }
        PARAMETRIZE { core = low; move = MOVE_THUNDER_WAVE; mask = STATUS1_PARALYSIS; attacker = ABILITY_TURBOBLAZE; }
        PARAMETRIZE { core = low; move = MOVE_SPORE; mask = STATUS1_SLEEP; attacker = ABILITY_MOLD_BREAKER; }
        PARAMETRIZE { core = low; move = MOVE_POISON_POWDER; mask = STATUS1_POISON; attacker = ABILITY_PRESSURE; }
        PARAMETRIZE { core = low; move = MOVE_ICE_BEAM; mask = B_USE_FROSTBITE ? STATUS1_FROSTBITE : STATUS1_FREEZE; attacker = ABILITY_PRESSURE; }
        PARAMETRIZE { core = low; move = MOVE_YAWN; mask = 0; attacker = ABILITY_PRESSURE; }
    }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); Speed(200); HP(core ? 400 : 900); MaxHP(1000); }
        OPPONENT(SPECIES_WYNAUT) { Ability(attacker); Level(5); Speed(10); }
    } WHEN {
        if (move == MOVE_ICE_BEAM)
            TURN { MOVE(opponent, move, WITH_RNG(RNG_SECONDARY_EFFECT, TRUE)); }
        else
            TURN { MOVE(opponent, move); }
    } THEN {
        if (mask)
            EXPECT_EQ(!!(player->status1 & mask), core);
        else
            EXPECT_EQ((u32)player->volatiles.yawn, core);
    }
}

SINGLE_BATTLE_TEST("Shields Down checks contact, rebound, Synchronize, transfer and orb recipients")
{
    enum Ability foe = ABILITY_NONE;
    enum Item item = ITEM_NONE;
    enum Move move = MOVE_NONE;
    bool32 core = FALSE;
    for (u32 low = 0; low < 2; low++) {
        PARAMETRIZE { core = low; item = ITEM_NONE; foe = ABILITY_FLAME_BODY; move = MOVE_SCRATCH; }
        PARAMETRIZE { core = low; item = ITEM_NONE; foe = ABILITY_MAGIC_BOUNCE; move = MOVE_WILL_O_WISP; }
        PARAMETRIZE { core = low; item = ITEM_NONE; foe = ABILITY_SYNCHRONIZE; move = MOVE_WILL_O_WISP; }
        PARAMETRIZE { core = low; item = ITEM_NONE; foe = ABILITY_PRESSURE; move = MOVE_PSYCHO_SHIFT; }
        PARAMETRIZE { core = low; item = ITEM_NONE; foe = ABILITY_PRESSURE; move = MOVE_BEAK_BLAST; }
        PARAMETRIZE { core = low; item = ITEM_FLAME_ORB; foe = ABILITY_PRESSURE; move = MOVE_NONE; }
        PARAMETRIZE { core = low; item = ITEM_TOXIC_ORB; foe = ABILITY_PRESSURE; move = MOVE_NONE; }
    }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); Item(item); HP(core ? 400 : 900); MaxHP(1000); }
        OPPONENT(SPECIES_WOBBUFFET) {
            Level(10); Ability(foe); MaxHP(1000); HP(1000);
            if (move == MOVE_PSYCHO_SHIFT)
                Status1(STATUS1_BURN);
        }
    } WHEN {
        if (move == MOVE_PSYCHO_SHIFT)
            TURN { MOVE(opponent, move); }
        else if (move == MOVE_BEAK_BLAST)
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, move); }
        else if (move == MOVE_NONE)
            TURN {}
        else if (move == MOVE_SCRATCH)
            TURN { MOVE(player, move, WITH_RNG(RNG_FLAME_BODY, TRUE)); }
        else
            TURN { MOVE(player, move); }
    } THEN {
        EXPECT_EQ(!!(player->status1 & (item == ITEM_TOXIC_ORB ? STATUS1_TOXIC_POISON : STATUS1_BURN)), core);
        if (move == MOVE_PSYCHO_SHIFT)
            EXPECT_EQ(!!(opponent->status1 & STATUS1_BURN), !core);
    }
}

SINGLE_BATTLE_TEST("Shields Down Toxic Spikes precede protection for grounded trainer entrants")
{
    enum Species species;
    enum Item item = ITEM_NONE;
    bool32 toxic;
    for (u32 layers = 1; layers <= 2; layers++) {
        PARAMETRIZE { toxic = layers == 2; species = SPECIES_MEW; item = ITEM_NONE; }
        PARAMETRIZE { toxic = layers == 2; species = SPECIES_MEW; item = ITEM_HEAVY_DUTY_BOOTS; }
        PARAMETRIZE { toxic = layers == 2; species = SPECIES_MINIOR_CORE; item = ITEM_IRON_BALL; }
        PARAMETRIZE { toxic = layers == 2; species = SPECIES_MINIOR_CORE; item = ITEM_NONE; }
    }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(species) { Ability(ABILITY_SHIELDS_DOWN); Item(item); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TOXIC_SPIKES); }
        if (toxic)
            TURN { MOVE(opponent, MOVE_TOXIC_SPIKES); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        if (item == ITEM_IRON_BALL || (species == SPECIES_MEW && item == ITEM_NONE)) {
            if (toxic)
                STATUS_ICON(player, badPoison: TRUE);
            else
                STATUS_ICON(player, poison: TRUE);
        }
    } THEN {
        EXPECT_EQ(!!(player->status1 & (toxic ? STATUS1_TOXIC_POISON : STATUS1_POISON)),
                  item == ITEM_IRON_BALL || (species == SPECIES_MEW && item == ITEM_NONE));
        EXPECT(IsShieldsDownProtected(0, player->ability));
    }
}

SINGLE_BATTLE_TEST("Shields Down settles queued hazards and entry berry before checking HP")
{
    bool32 reverse, berry;
    for (u32 order = 0; order < 2; order++) {
        PARAMETRIZE { reverse = order; berry = FALSE; }
        PARAMETRIZE { reverse = order; berry = TRUE; }
    }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); Item(berry ? ITEM_SITRUS_BERRY : ITEM_NONE); HP(72); MaxHP(100); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, reverse ? MOVE_SPIKES : MOVE_STEALTH_ROCK); }
        TURN { MOVE(opponent, MOVE_STICKY_WEB); }
        TURN { MOVE(opponent, reverse ? MOVE_STEALTH_ROCK : MOVE_SPIKES); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_THUNDER_WAVE); }
    } THEN {
        EXPECT_EQ(player->hp, berry ? 73 : 48);
        EXPECT_EQ(player->statStages[STAT_SPEED], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(!!(player->status1 & STATUS1_PARALYSIS), !berry);
        EXPECT_EQ(IsShieldsDownProtected(0, player->ability), berry);
    }
}

SINGLE_BATTLE_TEST("Shields Down never announces for a lethal hazard entrant")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); HP(1); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SPIKES); }
        TURN { SWITCH(player, 1); SEND_OUT(player, 2); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_SHIELDS_DOWN);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MEW);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_NONE);
    }
}

SINGLE_BATTLE_TEST("Shields Down waits through damage and recovery instead of reacting mid-action")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(100); MaxHP(100); Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(60); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); MOVE(player, MOVE_REST); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); MOVE(player, MOVE_RECOVER); }
    } SCENE {
        MESSAGE("Mew used Rest!");
        MESSAGE("But it failed!");
        MESSAGE("Mew entered Core Mode!");
        MESSAGE("Mew used Recover!");
        MESSAGE("Mew entered Meteor Mode!");
    } THEN {
        EXPECT_EQ(player->hp, 90);
        EXPECT_EQ(player->status1, STATUS1_NONE);
    }
}

SINGLE_BATTLE_TEST("Shields Down preserves Power Trick, both split pairs and exchanged Speed")
{
    bool32 trickFirst, both;
    for (u32 first = 0; first < 2; first++) {
        PARAMETRIZE { trickFirst = first; both = FALSE; }
        PARAMETRIZE { trickFirst = first; both = TRUE; }
    }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY);
            AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); SpeedIV(31); HPIV(31); Level(50); Speed(25);
        }
        OPPONENT(SPECIES_MEW) { AttackIV(19); DefenseIV(19); SpAttackIV(19); SpDefenseIV(19); SpeedIV(0); Speed(101); Nature(NATURE_HARDY); Level(48); }
    } WHEN {
        TURN { MOVE(player, trickFirst ? MOVE_POWER_TRICK : MOVE_POWER_SPLIT); }
        TURN { MOVE(player, trickFirst ? MOVE_POWER_SPLIT : MOVE_POWER_TRICK); }
        if (both)
            TURN { MOVE(opponent, MOVE_GUARD_SPLIT); }
        TURN { MOVE(opponent, MOVE_SPEED_SWAP); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(player, MOVE_RECOVER); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT(player->volatiles.powerTrick);
        EXPECT_EQ(player->speed, 101);
        EXPECT_EQ(player->attack, trickFirst ? 180 : 30);
        EXPECT_EQ(player->defense, both ? (trickFirst ? 70 : 90) : (trickFirst ? 250 : 70));
        EXPECT_EQ(player->spAttack, 70);
        EXPECT_EQ(player->spDefense, both ? 180 : 30);
    }
}

SINGLE_BATTLE_TEST("Shields Down clears ownership on exit and initializes a fresh occupant")
{
    enum Move move = MOVE_NONE;
    PARAMETRIZE { move = MOVE_NONE; }
    PARAMETRIZE { move = MOVE_BATON_PASS; }
    PARAMETRIZE { move = MOVE_SHED_TAIL; }
    PARAMETRIZE { move = MOVE_U_TURN; }
    PARAMETRIZE { move = MOVE_ROAR; }
    PARAMETRIZE { move = MOVE_MEMENTO; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); HP(move == MOVE_SHED_TAIL ? 95 : 40); MaxHP(95); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); Defense(500); }
    } WHEN {
        if (move == MOVE_NONE) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        } else if (move == MOVE_ROAR) {
            TURN { MOVE(opponent, MOVE_ROAR); }
        } else {
            TURN { MOVE(player, move); SEND_OUT(player, 1); }
        }
    } THEN {
        EXPECT_EQ(player->species, move == MOVE_NONE ? SPECIES_SHUCKLE : SPECIES_MEW);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], move == MOVE_NONE ? SHIELDS_CORE : SHIELDS_METEOR);
        if (move == MOVE_SHED_TAIL)
            EXPECT(player->volatiles.substituteHP);
    }
}

DOUBLE_BATTLE_TEST("Shields Down follows the initialized occupant through Ally Switch")
{
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); HP(1); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
    } THEN {
        EXPECT_EQ(gBattleMons[2].species, SPECIES_SHUCKLE);
        EXPECT_EQ(gBattleStruct->shieldsDown[2], SHIELDS_CORE);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_METEOR);
    }
}

WILD_BATTLE_TEST("Shields Down does not grant protection to a wild Minior with another ability")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MINIOR_CORE_BLUE) { Ability(ABILITY_PRESSURE); }
    } WHEN {
        TURN { MOVE(player, MOVE_WILL_O_WISP); }
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_MINIOR_METEOR_BLUE);
        EXPECT_EQ(opponent->ability, ABILITY_PRESSURE);
        EXPECT(opponent->status1 & STATUS1_BURN);
    }
}


SINGLE_BATTLE_TEST("Shields Down respects independent blocks at Yawn expiry")
{
    enum Move block;
    PARAMETRIZE { block = MOVE_ELECTRIC_TERRAIN; }
    PARAMETRIZE { block = MOVE_MISTY_TERRAIN; }
    PARAMETRIZE { block = MOVE_UPROAR; }
    PARAMETRIZE { block = MOVE_WILL_O_WISP; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); MaxHP(1000); HP(450); }
        OPPONENT(SPECIES_WYNAUT) { Level(5); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_YAWN); }
        TURN { MOVE(opponent, block); }
    } THEN {
        EXPECT(!player->volatiles.yawn);
        EXPECT(!(player->status1 & STATUS1_SLEEP));
        EXPECT_EQ(!!(player->status1 & STATUS1_BURN), block == MOVE_WILL_O_WISP);
    }
}

SINGLE_BATTLE_TEST("Shields Down Core still respects Sleep Clause")
{
    GIVEN {
        FLAG_SET(B_FLAG_SLEEP_CLAUSE);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(40); MaxHP(100); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_YAWN); }
        TURN {}
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_YAWN); }
    } SCENE {
        STATUS_ICON(player, sleep: TRUE);
        MESSAGE("Sleep Clause kept Mew awake!");
    } THEN {
        EXPECT(!player->volatiles.yawn);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_CORE);
    }
}

SINGLE_BATTLE_TEST("Shields Down does not clean preexisting conditions on restoration")
{
    u32 status;
    PARAMETRIZE { status = STATUS1_BURN; }
    PARAMETRIZE { status = STATUS1_POISON; }
    PARAMETRIZE { status = STATUS1_TOXIC_POISON; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(40); MaxHP(100); Status1(status); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RECOVER); }
    } THEN {
        EXPECT(player->status1 & status);
        EXPECT_LT(player->hp, 90);
        EXPECT(IsShieldsDownProtected(0, player->ability));
    }
}

SINGLE_BATTLE_TEST("Shields Down prevents intermediate changes through same-turn recovery")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); MaxHP(100); HP(100); Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(60); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); MOVE(player, MOVE_RECOVER); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_SHIELDS_DOWN);
    } THEN {
        EXPECT_EQ(player->hp, 90);
        EXPECT(IsShieldsDownProtected(0, player->ability));
    }
}

SINGLE_BATTLE_TEST("Shields Down settles Healing Wish before Spikes")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(5); MaxHP(100); Status1(STATUS1_BURN); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SPIKES); }
        TURN { MOVE(player, MOVE_HEALING_WISH); SEND_OUT(player, 1); }
    } THEN {
        EXPECT_EQ(player->hp, 88);
        EXPECT_EQ(player->status1, STATUS1_NONE);
        EXPECT(IsShieldsDownProtected(0, player->ability));
    }
}

SINGLE_BATTLE_TEST("Shields Down replacement after simultaneous faint initializes both entrants")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); HP(1); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN { MOVE(player, MOVE_EXPLOSION); SEND_OUT(player, 1); SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_CORE);
        EXPECT_EQ(gBattleStruct->shieldsDown[1], SHIELDS_METEOR);
    }
}

SINGLE_BATTLE_TEST("Shields Down Core boosts real damage without writing party stats")
{
    s16 meteorDamage, coreDamage;
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Nature(NATURE_HARDY); HPIV(31); AttackIV(31); Level(50); Ability(ABILITY_SHIELDS_DOWN); }
        OPPONENT(SPECIES_MEW) { Level(48); MaxHP(1000); HP(1000); Defense(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &meteorDamage);
        HP_BAR(opponent, captureDamage: &coreDamage);
    } THEN {
        EXPECT_GT(coreDamage, meteorDamage * 4);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK), 30);
        EXPECT_EQ(player->attack, 250);
    }
}


SINGLE_BATTLE_TEST("Shields Down leaves ordinary party stats intact on victory and defeat")
{
    bool32 victory;
    PARAMETRIZE { victory = FALSE; }
    PARAMETRIZE { victory = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); Level(50);
            if (victory)
                HP(40);
            else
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
#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "constants/battle_util.h"

WILD_BATTLE_TEST("210B escape preserves the original party distribution")
{
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); Level(50); HP(35); Ability(ABILITY_SHIELDS_DOWN); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_TELEPORT); }
    } SCENE {
        MESSAGE("The wild Mew entered Core Mode!");
    } THEN {
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_PLAYER_TELEPORTED);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK), 30);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF), 250);
    }
}

SINGLE_BATTLE_TEST("210B frostbite recipient and trainer nonholder")
{
    bool32 low = FALSE;
    PARAMETRIZE { low = FALSE; }
    PARAMETRIZE { low = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); HP(low ? 1 : 90); MaxHP(100); }
        OPPONENT(SPECIES_MINIOR_CORE_GREEN) { Ability(ABILITY_PRESSURE); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_MINIOR_CORE_GREEN);
        EXPECT_EQ(CanSetNonVolatileStatus(1, 0, opponent->ability, player->ability, MOVE_EFFECT_FROSTBITE, CHECK_TRIGGER), low);
        EXPECT(CanSetNonVolatileStatus(0, 1, player->ability, opponent->ability, MOVE_EFFECT_FROSTBITE, CHECK_TRIGGER));
    }
}

SINGLE_BATTLE_TEST("210B native color and identity survive withdrawal")
{
    enum Species original = SPECIES_NONE;
    for (u32 color = 0; color < 7; color++)
        PARAMETRIZE { original = SPECIES_MINIOR_CORE_RED + color; }
    GIVEN {
        PLAYER(original) { Ability(ABILITY_SHIELDS_DOWN); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { SWITCH(player, 1); }
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), original);
    }
}

SINGLE_BATTLE_TEST("Shields Down initializes a real acquisition once before the next move")
{
    enum Move move = MOVE_NONE;
    bool32 low = FALSE;
    for (u32 side = 0; side < 2; side++) {
        PARAMETRIZE { low = side; move = MOVE_ROLE_PLAY; }
        PARAMETRIZE { low = side; move = MOVE_ENTRAINMENT; }
        PARAMETRIZE { low = side; move = MOVE_DOODLE; }
        PARAMETRIZE { low = side; move = MOVE_CELEBRATE; }
    }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(move == MOVE_CELEBRATE ? ABILITY_TRACE : ABILITY_STURDY);
            AttackIV(31); DefenseIV(31); SpeedIV(31); Nature(NATURE_HARDY); Level(50); HP(low ? 40 : 90);
        }
        OPPONENT(SPECIES_MINIOR_CORE) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        if (move == MOVE_ENTRAINMENT)
            TURN { MOVE(opponent, move); }
        else
            TURN { MOVE(player, move); }
        TURN { MOVE(opponent, MOVE_THUNDER_WAVE); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(0), ABILITY_SHIELDS_DOWN);
        EXPECT_EQ(gBattleStruct->publicShieldsDown[0], low ? SHIELDS_CORE : SHIELDS_METEOR);
        EXPECT_EQ(GetShieldsDownMode(0, player->ability), low ? SHIELDS_CORE : SHIELDS_METEOR);
        EXPECT_EQ(player->attack, low ? 250 : 30);
        EXPECT_EQ(!!(player->status1 & STATUS1_PARALYSIS), low);
    }
}

DOUBLE_BATTLE_TEST("Shields Down inheritance initializes the surviving partner")
{
    enum Ability ability = ABILITY_NONE;
    PARAMETRIZE { ability = ABILITY_RECEIVER; }
    PARAMETRIZE { ability = ABILITY_POWER_OF_ALCHEMY; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ability); HP(1); }
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); HP(1); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
    } THEN {
        EXPECT_EQ(GetShieldsDownMode(0, playerLeft->ability), SHIELDS_CORE);
        EXPECT_EQ(gBattleStruct->shieldsDown[2], SHIELDS_NONE);
    }
}

SINGLE_BATTLE_TEST("Shields Down Imposter freezes a provisional universal or a real native Core")
{
    bool32 native = FALSE, fast = FALSE, low = FALSE;
    for (u32 mask = 0; mask < 8; mask++)
        PARAMETRIZE { native = mask & 1; fast = !!(mask & 2); low = !!(mask & 4); }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Speed(fast ? 150 : 50); }
        OPPONENT(native ? SPECIES_MINIOR_CORE_BLUE : SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); AttackIV(31); Nature(NATURE_HARDY); Level(50); HP(low ? 35 : 90); Speed(100);
            Moves(MOVE_CELEBRATE, MOVE_THUNDER_WAVE);
        }
    } WHEN {
        TURN { MOVE(opponent, MOVE_THUNDER_WAVE); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->species, native ? SPECIES_MINIOR_CORE_BLUE : SPECIES_SHUCKLE);
        EXPECT_EQ(GetShieldsDownMode(0, player->ability), native ? SHIELDS_FIXED_CORE : SHIELDS_FIXED_PROVISIONAL);
        EXPECT_EQ(player->attack, native ? 120 : 30);
        EXPECT(player->status1 & STATUS1_PARALYSIS);
        EXPECT_EQ(IsShieldsDownProtected(1, opponent->ability), !low);
    }
}

static void ExpectFixedArt(enum Species species, bool32 shiny, bool32 doll)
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

SINGLE_BATTLE_TEST("Shields Down fixed copies ignore both HP and donor withdrawal")
{
    bool32 native = FALSE, low = FALSE, imposter = FALSE, off = FALSE;
    for (u32 mask = 0; mask < 16; mask++)
        PARAMETRIZE { native = mask & 1; low = !!(mask & 2); imposter = !!(mask & 4); off = !!(mask & 8); }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Level(61); MaxHP(150); HP(low ? 140 : 35); }
        OPPONENT(native ? SPECIES_MINIOR_CORE_GREEN : SPECIES_SHUCKLE) {
            Shiny(imposter); Ability(ABILITY_SHIELDS_DOWN); AttackIV(31); DefenseIV(4); Nature(NATURE_HARDY); Level(50); HP(low ? 35 : 90);
            Moves(MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_THUNDER_WAVE); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(GetShieldsDownMode(0, player->ability), low ? SHIELDS_FIXED_CORE : SHIELDS_FIXED_METEOR);
        EXPECT_EQ(player->species, native ? (low ? SPECIES_MINIOR_CORE_GREEN : SPECIES_MINIOR_METEOR_GREEN) : SPECIES_SHUCKLE);
        ExpectFixedArt(player->species, imposter, FALSE);
        EXPECT_EQ(player->level, 61);
        EXPECT_EQ(player->hp, low ? 140 : 35);
        EXPECT_EQ(player->maxHP, 150);
        EXPECT_EQ(player->attack, native ? (low ? 120 : 80) : (low ? 250 : 30));
        EXPECT_EQ(player->defense, native ? (low ? 67 : 107) : (low ? 17 : 237));
        EXPECT_EQ(!!(player->status1 & STATUS1_PARALYSIS), low);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_SPECIES), SPECIES_DITTO);
    }
}

SINGLE_BATTLE_TEST("Shields Down Role Play after donor slot reuse owns independent invested values")
{
    bool32 heal = FALSE;
    PARAMETRIZE { heal = FALSE; }
    PARAMETRIZE { heal = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Level(61); HP(30); MaxHP(150); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STURDY); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(4); SpeedIV(21); Level(50);
            Moves(MOVE_ROLE_PLAY, MOVE_RECOVER, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
        if (heal)
            TURN { MOVE(player, moveSlot: 1); }
    } THEN {
        EXPECT_EQ(GetShieldsDownMode(0, player->ability), heal ? SHIELDS_METEOR : SHIELDS_CORE);
        EXPECT_EQ(player->attack, heal ? 30 : 250);
        EXPECT_EQ(player->defense, heal ? 237 : 17);
        EXPECT_EQ(player->speed, heal ? 20 : 64);
        EXPECT_EQ(player->level, 61);
        EXPECT_EQ(player->hp, heal ? 105 : 30);
    }
}

SINGLE_BATTLE_TEST("Shields Down rebases retained or lost Mega Aggron from both distributions")
{
    bool32 low = FALSE, retain = FALSE;
    for (u32 mask = 0; mask < 4; mask++)
        PARAMETRIZE { low = mask & 1; retain = !!(mask & 2); }
    GIVEN {
        PLAYER(SPECIES_AGGRON) {
            Ability(ABILITY_SHIELDS_DOWN); Item(ITEM_AGGRONITE); Nature(NATURE_HARDY);
            AttackIV(31); DefenseIV(31); SpeedIV(31); Level(50); HP(low ? 40 : 110);
            FormAbility(SPECIES_AGGRON_MEGA, retain ? ABILITY_SHIELDS_DOWN : ABILITY_FILTER);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_AGGRON_MEGA);
        if (!retain || !low)
            EXPECT_EQ(gBattleStruct->publicShieldsDown[0], SHIELDS_NONE);
        EXPECT_EQ(player->ability, retain ? ABILITY_SHIELDS_DOWN : ABILITY_FILTER);
        EXPECT_EQ(player->attack, retain && low ? 250 : 160);
        EXPECT_EQ(player->defense, retain && low ? 160 : 250);
        EXPECT_EQ(player->speed, retain && low ? 89 : 70);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], retain ? (low ? SHIELDS_CORE : SHIELDS_METEOR) : SHIELDS_NONE);
    }
}

SINGLE_BATTLE_TEST("Shields Down Max and G-Max retain current stats through expiration")
{
    bool32 gmax = FALSE, low = FALSE, off = FALSE;
    u32 turns = 0;
    for (u32 mask = 0; mask < 8; mask++)
        for (u32 round = 1; round <= 3; round++)
            PARAMETRIZE { gmax = mask & 1; low = !!(mask & 2); off = !!(mask & 4); turns = round; }
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); HPIV(26); Level(50);
            GigantamaxFactor(gmax); DynamaxLevel(10); HP(low ? 51 : 101);
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(2000); MaxHP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        if (turns >= 2)
            TURN { MOVE(player, MOVE_ENDURE); }
        if (turns == 3)
            TURN { MOVE(player, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->species, gmax && turns < 3 ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        EXPECT_EQ(player->ability, ABILITY_SHIELDS_DOWN);
        EXPECT_EQ(gBattleStruct->publicShieldsDown[0], low ? SHIELDS_CORE : SHIELDS_NONE);
        EXPECT_EQ(player->attack, low ? 98 : 104);
        EXPECT_EQ(player->defense, low ? 104 : 98);
        EXPECT_EQ(player->hp, (low ? 51 : 101) * (turns == 3 ? 1 : 2));
        EXPECT_EQ(player->maxHP, turns == 3 ? 151 : 302);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], low ? SHIELDS_CORE : SHIELDS_METEOR);
    }
}


SINGLE_BATTLE_TEST("Shields Down rejects suppression and exchange without resetting Meteor")
{
    enum Move move = MOVE_NONE;
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_CORE_ENFORCER; }
    PARAMETRIZE { move = MOVE_SKILL_SWAP; }
    PARAMETRIZE { move = MOVE_SIMPLE_BEAM; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    PARAMETRIZE { move = MOVE_ENTRAINMENT; }
    PARAMETRIZE { move = MOVE_ROLE_PLAY; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
        OPPONENT(SPECIES_MEW) { Ability(move == MOVE_ROLE_PLAY ? ABILITY_SHIELDS_DOWN : ABILITY_SYNCHRONIZE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, move); }
    } SCENE {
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
        EXPECT_EQ(GetBattlerAbility(0), ABILITY_SHIELDS_DOWN);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_METEOR);
    }
}

SINGLE_BATTLE_TEST("Shields Down resists Gas and contact replacement with a suppressible control")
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
        PLAYER(SPECIES_MEW) { Ability(control ? ABILITY_SYNCHRONIZE : ABILITY_SHIELDS_DOWN); }
        OPPONENT(SPECIES_MEW) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_POUND); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(0), control ? (ability == ABILITY_NEUTRALIZING_GAS ? ABILITY_NONE : ability) : ABILITY_SHIELDS_DOWN);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], control ? SHIELDS_NONE : SHIELDS_METEOR);
    }
}

SINGLE_BATTLE_TEST("Shields Down preserves copied placement and splits before and after Transform")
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
        OPPONENT(native ? SPECIES_MINIOR_CORE : SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31);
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
        u32 low = native ? 80 : 30, high = native ? 120 : 250;
        EXPECT(player->volatiles.powerTrick);
        EXPECT_EQ(player->attack, both || power == trickFirst ? (high + 120) / 2 : high);
        EXPECT_EQ(player->defense, both || power != trickFirst ? (low + 120) / 2 : low);
        EXPECT_EQ(player->spAttack, power ? (low + 120) / 2 : low);
        EXPECT_EQ(player->spDefense, both || !power ? (high + 120) / 2 : high);
        EXPECT_EQ(opponent->hp, opponent->maxHP - 100);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_FIXED_METEOR);
    }
}

SINGLE_BATTLE_TEST("Shields Down keeps native and universal mode through Tera Blast")
{
    bool32 native = FALSE, stellar = FALSE;
    for (u32 mask = 0; mask < 4; mask++)
        PARAMETRIZE { native = mask & 1; stellar = !!(mask & 2); }
    GIVEN {
        PLAYER(native ? SPECIES_MINIOR_CORE_BLUE : SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); TeraType(stellar ? TYPE_STELLAR : TYPE_FIRE);
            Nature(NATURE_HARDY); AttackIV(31); Level(50); HP(70);
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1000); MaxHP(1000); Level(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_TERA_BLAST, gimmick: GIMMICK_TERA); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_TERA);
        EXPECT_EQ(player->species, native ? SPECIES_MINIOR_CORE_BLUE : SPECIES_SHUCKLE);
        EXPECT_EQ(player->attack, native ? 120 : 250);
        EXPECT_EQ(player->types[0], native ? TYPE_ROCK : TYPE_BUG);
        EXPECT_LT(opponent->hp, 1000);
    }
}

SINGLE_BATTLE_TEST("Shields Down has no move trigger on Normalium Z")
{
    bool32 status = FALSE;
    PARAMETRIZE { status = FALSE; }
    PARAMETRIZE { status = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); Item(ITEM_NORMALIUM_Z); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, status ? MOVE_CELEBRATE : MOVE_SCRATCH, gimmick: GIMMICK_Z_MOVE); }
    } THEN {
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_METEOR);
        if (status)
            EXPECT_GT(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE);
        else
            EXPECT_LT(opponent->hp, opponent->maxHP);
    }
}

SINGLE_BATTLE_TEST("Shields Down copied green Minior retains artwork under Substitute")
{
    bool32 off = FALSE, remove = FALSE;
    for (u32 mask = 0; mask < 4; mask++)
        PARAMETRIZE { off = mask & 1; remove = !!(mask & 2); }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); MaxHP(160); HP(160); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_MINIOR_CORE_GREEN) {
            Ability(ABILITY_SHIELDS_DOWN); Level(50); HP(40); Moves(MOVE_SUBSTITUTE, MOVE_RECOVER, MOVE_CELEBRATE, MOVE_NIGHT_SHADE);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_RECOVER); }
        TURN { MOVE(player, moveSlot: 2); MOVE(opponent, MOVE_CELEBRATE); }
        if (remove)
            TURN { MOVE(player, moveSlot: 2); MOVE(opponent, MOVE_NIGHT_SHADE); }
    } THEN {
        EXPECT_EQ(player->hp, 120);
        EXPECT_EQ(opponent->species, SPECIES_MINIOR_METEOR_GREEN);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_FIXED_CORE);
        ExpectFixedArt(SPECIES_MINIOR_CORE_GREEN, FALSE, !remove);
    }
}

SINGLE_BATTLE_TEST("Shields Down acquires native mode from either side of Transform")
{
    bool32 copied = FALSE;
    PARAMETRIZE { copied = FALSE; }
    PARAMETRIZE { copied = TRUE; }
    GIVEN {
        PLAYER(copied ? SPECIES_DITTO : SPECIES_MINIOR_CORE_BLUE) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_MINIOR_CORE_BLUE) { Ability(ABILITY_STURDY); Moves(MOVE_ROLE_PLAY, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        if (copied)
            TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        if (copied)
            TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
        else
            TURN { SWITCH(opponent, 1); MOVE(player, MOVE_ROLE_PLAY); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MINIOR_METEOR_BLUE);
        EXPECT_EQ(player->ability, ABILITY_SHIELDS_DOWN);
        EXPECT(IsShieldsDownProtected(0, player->ability));
    }
}

SINGLE_BATTLE_TEST("Shields Down late acquisition respects swapped Speed and physical placement")
{
    bool32 before = FALSE;
    PARAMETRIZE { before = FALSE; }
    PARAMETRIZE { before = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Level(61); HP(30); MaxHP(150); Speed(180); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_STURDY); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(4); Level(50); Speed(25);
            Moves(MOVE_ROLE_PLAY, MOVE_POWER_TRICK, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); Speed(111); }
    } WHEN {
        if (before)
            TURN { MOVE(player, MOVE_SPEED_SWAP); MOVE(opponent, MOVE_POWER_TRICK); }
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
        if (!before)
            TURN { MOVE(player, moveSlot: 1); MOVE(opponent, MOVE_SPEED_SWAP); }
    } THEN {
        EXPECT_EQ(player->speed, before ? 180 : 111);
        EXPECT_EQ(player->attack, 17);
        EXPECT_EQ(player->defense, 250);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_CORE);
    }
}

SINGLE_BATTLE_TEST("Shields Down handles both scaled threshold crossings with and without G-Max")
{
    bool32 heal = FALSE, gmax = FALSE;
    for (u32 mask = 0; mask < 4; mask++)
        PARAMETRIZE { heal = mask & 1; gmax = !!(mask & 2); }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); HPIV(26); Level(50);
            GigantamaxFactor(gmax); DynamaxLevel(10); HP(100);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Level(60); MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (heal)
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_HEAL_PULSE); }
    } THEN {
        EXPECT_EQ(gBattleStruct->dynamax.dynamaxTurns[0], heal ? 1 : 2);
        EXPECT_EQ(player->species, gmax ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        EXPECT_EQ(player->attack, heal ? 104 : 98);
        EXPECT_EQ(player->hp, heal ? 216 : 140);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], heal ? SHIELDS_METEOR : SHIELDS_CORE);
    }
}


SINGLE_BATTLE_TEST("Shields Down rebases Relic Song but retains independent Soak")
{
    bool32 soaked = FALSE;
    PARAMETRIZE { soaked = FALSE; }
    PARAMETRIZE { soaked = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MELOETTA_ARIA) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); SpeedIV(31); Level(50); HP(50);
        }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(1000); HP(1000); }
    } WHEN {
        if (soaked)
            TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_RELIC_SONG); }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_SHIELDS_DOWN);
        EXPECT_EQ(player->species, SPECIES_MELOETTA_PIROUETTE);
        EXPECT_EQ(player->attack, 110);
        EXPECT_EQ(player->defense, 148);
        EXPECT_EQ(player->speed, 173);
        EXPECT_EQ(player->types[0], soaked ? TYPE_WATER : TYPE_NORMAL);
        if (!soaked)
            EXPECT_EQ(player->types[1], TYPE_FIGHTING);
    }
}

SINGLE_BATTLE_TEST("Shields Down direct Mega and randomized sword keep ordinary species authority")
{
    bool32 sword;
    PARAMETRIZE { sword = FALSE; }
    PARAMETRIZE { sword = TRUE; }
    GIVEN {
        PLAYER(sword ? SPECIES_AEGISLASH_SHIELD : SPECIES_AGGRON_MEGA) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); SpeedIV(31); Level(50); HP(40);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_NIGHT_SHADE); }
    } THEN {
        EXPECT_EQ(player->species, sword ? SPECIES_AEGISLASH_SHIELD : SPECIES_AGGRON_MEGA);
        EXPECT_EQ(player->attack, sword ? 160 : 250);
        EXPECT_EQ(player->defense, sword ? 70 : 160);
        EXPECT_EQ(player->speed, sword ? 125 : 89);
    }
}

SINGLE_BATTLE_TEST("Shields Down fixed copy clears on exit even with a passing move")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_BATON_PASS; }
    PARAMETRIZE { move = MOVE_SHED_TAIL; }
    PARAMETRIZE { move = MOVE_U_TURN; }
    PARAMETRIZE { move = MOVE_MEMENTO; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_SHIELDS_DOWN); Moves(move, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, moveSlot: 0); SEND_OUT(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MEW);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_NONE);
        EXPECT_EQ(gBattleStruct->shieldsDonor[0].stats[0][0], 0);
        EXPECT_EQ(gBattleStruct->shieldsFlags[0], 0);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_DITTO);
    }
}


SINGLE_BATTLE_TEST("Shields Down copying respects the recipient's Ability Shield")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); Item(ITEM_ABILITY_SHIELD); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY); }
        TURN { MOVE(opponent, MOVE_ENTRAINMENT); }
        TURN { MOVE(player, MOVE_POUND); }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_SYNCHRONIZE);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_NONE);
    }
}

DOUBLE_BATTLE_TEST("Shields Down carries provisional and invested records across Ally Switch once")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Moves(MOVE_TRANSFORM); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); AttackIV(31); Nature(NATURE_HARDY); Level(50);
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
        EXPECT_EQ(gBattleStruct->shieldsDown[2], SHIELDS_FIXED_PROVISIONAL);
        EXPECT_EQ(gBattleStruct->publicShieldsDown[2], SHIELDS_NONE);
        EXPECT_EQ(gBattleStruct->shieldsDonor[2].stats[1][0], 250);
        EXPECT_EQ(gBattleStruct->shieldsDonor[0].stats[1][0], 0);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_NONE);
    }
}

SINGLE_BATTLE_TEST("Shields Down fixed Core survives Max expiration or Stellar with a departed donor")
{
    bool32 stellar;
    PARAMETRIZE { stellar = FALSE; }
    PARAMETRIZE { stellar = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) {
            Level(100); Ability(ABILITY_LIMBER);
            if (stellar)
                TeraType(TYPE_STELLAR);
            else
                DynamaxLevel(10);
        }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); SpeedIV(31); Level(50); HP(10);
            Moves(MOVE_SCRATCH, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(2000); HP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0, gimmick: stellar ? GIMMICK_TERA : GIMMICK_DYNAMAX); }
        TURN { MOVE(player, moveSlot: 1); }
        TURN { MOVE(player, moveSlot: 0); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), stellar ? GIMMICK_TERA : GIMMICK_NONE);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_FIXED_CORE);
        EXPECT_EQ(player->attack, 250);
        EXPECT_EQ(player->speed, 69);
        EXPECT_EQ(player->level, 100);
        EXPECT_EQ(player->hp, player->maxHP);
    }
}

SINGLE_BATTLE_TEST("Shields Down borrowed appearance does not give Illusion protection")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_MINIOR_CORE_RED) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN { MOVE(player, MOVE_WILL_O_WISP); }
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT(opponent->status1 & STATUS1_BURN);
        EXPECT_EQ(GetShieldsDownMode(1, opponent->ability), SHIELDS_NONE);
    }
}

SINGLE_BATTLE_TEST("Shields Down G-Max activation removes Substitute and keeps swapped Speed")
{
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); HPIV(26); Level(50);
            GigantamaxFactor(TRUE); DynamaxLevel(10); HP(100); Speed(120);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(75); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_SPEED_SWAP); }
        TURN { MOVE(player, MOVE_ENDURE, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_GMAX);
        EXPECT_EQ(player->attack, 98);
        EXPECT_EQ(player->speed, 75);
        EXPECT(!player->volatiles.substitute);
        EXPECT_EQ(gBattleStruct->shieldsDown[0], SHIELDS_CORE);
    }
}

#include "battle_controllers.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "constants/battle_info.h"
#include "battle_info.h"

u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label);

static void ExpectShellRow(enum BattlerId b, enum BattleInfoLabels label)
{
    for (u32 i = INFO_SHIELDS_METEOR; i <= INFO_SHIELDS_FIXED_CORE; i++)
        EXPECT_EQ(SampleBattleInfoEffect(b, i), i == label);
}

SINGLE_BATTLE_TEST("Shields Down silent entry and public protection use distinct Battle Info evidence")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_YAWN; }
    PARAMETRIZE { move = MOVE_WILL_O_WISP; }
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN { MOVE(player, move); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        u8 saved = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        ExpectShellRow(0, INFO_SHIELDS_METEOR);
        ExpectShellRow(1, move == MOVE_CELEBRATE ? INFO_NONE : INFO_SHIELDS_METEOR);
        gBattlerBattleController[0] = saved;
    }
}

SINGLE_BATTLE_TEST("Shields Down copied public Core survives donor withdrawal while unknown Meteor stays private")
{
    bool32 core;
    PARAMETRIZE { core = TRUE; }
    PARAMETRIZE { core = FALSE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); MaxHP(100); HP(core ? 50 : 51); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_TRANSFORM); }
        TURN { SWITCH(player, 1); MOVE(opponent, moveSlot: 0); }
    } THEN {
        ExpectShellRow(1, core ? INFO_SHIELDS_FIXED_CORE : INFO_NONE);
        EXPECT_EQ(gBattleStruct->publicShieldsDown[0], SHIELDS_NONE);
        struct BattlePokemon future;
        EXPECT_EQ(ProjectShieldsDown(1, opponent->ability, core ? opponent->maxHP : 1, &future),
                  core ? SHIELDS_FIXED_CORE : SHIELDS_FIXED_METEOR);
        EXPECT_EQ(future.attack, opponent->attack);
        EXPECT_EQ(future.speed, opponent->speed);
    }
}

SINGLE_BATTLE_TEST("Shields Down projection across half HP is reversible without any live writes")
{
    bool32 low;
    PARAMETRIZE { low = TRUE; }
    PARAMETRIZE { low = FALSE; }
    GIVEN {
        PLAYER(SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); HPIV(31);
            AttackIV(31); SpeedIV(31); DefenseIV(31); Level(50); Speed(25); HP(low ? 47 : 48);
        }
        OPPONENT(SPECIES_MEW) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        struct BattleStruct *saved = Alloc(sizeof(*saved));
        *saved = *gBattleStruct;
        struct BattlePokemon before = *player, result;
        struct Pokemon mon = *GetBattlerMon(0);
        const u8 *script = gBattlescriptCurrInstr;
        for (u32 i = 0; i < 12; i++)
        {
            bool32 core = (i ^ (i >> 1)) & 1;
            EXPECT_EQ(ProjectShieldsDown(0, player->ability, core ? 47 : 48, &result), core ? SHIELDS_CORE : SHIELDS_METEOR);
            EXPECT_EQ(result.attack, core ? 250 : 30);
            EXPECT_EQ(result.defense, core ? 30 : 250);
            EXPECT_EQ(result.speed, core ? 69 : 25);
        }
        EXPECT_EQ(ProjectShieldsDown(0, player->ability, 0, &result), SHIELDS_NONE);
        EXPECT_EQ(memcmp(saved, gBattleStruct, sizeof(*saved)), 0);
        EXPECT_EQ(memcmp(&before, player, sizeof(before)), 0);
        EXPECT_EQ(memcmp(&mon, GetBattlerMon(0), sizeof(mon)), 0);
        EXPECT(script == gBattlescriptCurrInstr);
        Free(saved);
    }
}

AI_SINGLE_BATTLE_TEST("Shields Down chooser does not project attacker immunity onto a susceptible recipient")
{
    bool32 low;
    PARAMETRIZE { low = TRUE; }
    PARAMETRIZE { low = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); MaxHP(100); HP(low ? 50 : 51); Moves(MOVE_YAWN, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_YAWN); SCORE_GT(opponent, MOVE_YAWN, MOVE_CELEBRATE); }
    }
}

AI_SINGLE_BATTLE_TEST("Shields Down chooser respects witnessed Meteor and permits Yawn against public Core")
{
    bool32 low;
    PARAMETRIZE { low = TRUE; }
    PARAMETRIZE { low = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); MaxHP(200); HP(100); Speed(200); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); MaxHP(200); HP(low ? 100 : 200); Speed(100); Moves(MOVE_YAWN, MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_RECOVER); SCORE_EQ(opponent, MOVE_YAWN, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_SCRATCH); SCORE_GT(opponent, MOVE_SCRATCH, MOVE_YAWN); }
    } THEN {
        EXPECT_EQ(GetShieldsDownMode(0, player->ability), SHIELDS_METEOR);
    }
}

static EWRAM_DATA u32 sShellHP, sShellSpeed, sShellAttack, sShellStatus;

static void CaptureShellSwitch(struct SwitchAiContext *ctx)
{
    if (ctx->partyMonIndex != PARTY_SLOT_1)
        return;
    enum BattlerId b = ctx->battler;
    sShellHP = gBattleMons[b].hp;
    sShellSpeed = gAiLogicData->speedStats[b];
    sShellAttack = gBattleMons[b].attack;
    sShellStatus = gBattleMons[b].status1;
}

AI_SINGLE_BATTLE_TEST("Shields Down switch chooser settles entry damage, berry and poison before selecting distribution")
{
    enum Move hazard;
    enum Item item;
    u32 hp;
    PARAMETRIZE { hazard = MOVE_STEALTH_ROCK; item = ITEM_NONE; hp = 110; }
    PARAMETRIZE { hazard = MOVE_STEALTH_ROCK; item = ITEM_SITRUS_BERRY; hp = 110; }
    PARAMETRIZE { hazard = MOVE_STEALTH_ROCK; item = ITEM_NONE; hp = 20; }
    PARAMETRIZE { hazard = MOVE_SPIKES; item = ITEM_NONE; hp = 100; }
    PARAMETRIZE { hazard = MOVE_TOXIC_SPIKES; item = ITEM_NONE; hp = 100; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT | AI_FLAG_SMART_MON_CHOICES);
        PLAYER(SPECIES_WOBBUFFET) { Speed(90); Moves(hazard, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_SHIELDS_DOWN); HP(1); Speed(80); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); SpeedIV(31); Level(50);
            MaxHP(160); HP(hp); Speed(25); Item(item); Moves(MOVE_FIRE_PUNCH);
        }
    } WHEN {
        TURN { MOVE(player, hazard); }
    } THEN {
        AiMonChoiceFunc saved = gDynamicAiMonChoiceFunc;
        struct Pokemon mon = gParties[B_TRAINER_OPPONENT_A][1];
        struct BattlePokemon live = *opponent;
        sShellHP = sShellSpeed = sShellAttack = sShellStatus = 0;
        gDynamicAiMonChoiceFunc = CaptureShellSwitch;
        GetMostSuitableMonToSwitchInto(B_BATTLER_1, SWITCH_AFTER_KO);
        gDynamicAiMonChoiceFunc = saved;
        EXPECT_EQ(sShellHP, hp == 20 ? 0 : hazard == MOVE_SPIKES ? 80 : hazard == MOVE_TOXIC_SPIKES ? 100 : item ? 110 : 70);
        if (hp != 20)
        {
            EXPECT_EQ(sShellSpeed, sShellHP <= 80 ? 69 : 25);
            EXPECT_EQ(sShellAttack, sShellHP <= 80 ? 250 : 30);
            EXPECT_EQ(!!sShellStatus, hazard == MOVE_TOXIC_SPIKES);
        }
        EXPECT_EQ(memcmp(&live, opponent, sizeof(live)), 0);
        EXPECT_EQ(memcmp(&mon, &gParties[B_TRAINER_OPPONENT_A][1], sizeof(mon)), 0);
    }
}

AI_SINGLE_BATTLE_TEST("Shields Down silent Meteor and unrelated hidden ability give the same status choice")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_SHIELDS_DOWN; }
    PARAMETRIZE { ability = ABILITY_STURDY; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_SHUCKLE) { Ability(ability); }
        OPPONENT(SPECIES_MEW) { Moves(MOVE_WILL_O_WISP, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_WILL_O_WISP); }
    }
}

AI_SINGLE_BATTLE_TEST("Shields Down chooser retains current defenses and Speed through a threshold hit")
{
    bool32 room;
    PARAMETRIZE { room = FALSE; }
    PARAMETRIZE { room = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_MEW) { Speed(50); Level(20); Moves(MOVE_SEISMIC_TOSS, MOVE_TRICK_ROOM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31);
            SpeedIV(31); Level(50); Speed(25); MaxHP(100); HP(65); Moves(MOVE_SCRATCH, MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, room ? MOVE_TRICK_ROOM : MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SEISMIC_TOSS); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(opponent->speed, 69);
        EXPECT_EQ(opponent->defense, 30);
        EXPECT_EQ(gAiLogicData->speedStats[1], 69);
    }
}

AI_SINGLE_BATTLE_TEST("Shields Down chooser distinguishes an available Core knockout from restoration of special offense")
{
    bool32 special;
    PARAMETRIZE { special = TRUE; }
    PARAMETRIZE { special = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT);
        PLAYER(SPECIES_SNORLAX) { HP(78); MaxHP(200); Defense(100); SpDefense(100); Speed(10); Moves(MOVE_CELEBRATE); }
        OPPONENT(special ? SPECIES_ALAKAZAM : SPECIES_SHUCKLE) {
            Ability(ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY); AttackIV(31); SpAttackIV(31);
            SpeedIV(31); Level(50); Speed(special ? 140 : 25); MaxHP(100); HP(40); Moves(special ? MOVE_PSYCHIC : MOVE_STRENGTH, MOVE_RECOVER);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, special ? MOVE_RECOVER : MOVE_STRENGTH); }
    }
}

SINGLE_BATTLE_TEST("Shields Down local provisional copies have only Transformed while acquired copies use ordinary mode")
{
    bool32 acquire;
    PARAMETRIZE { acquire = FALSE; }
    PARAMETRIZE { acquire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); MaxHP(100); HP(30); }
        OPPONENT(SPECIES_SHUCKLE) {
            Ability(acquire ? ABILITY_STURDY : ABILITY_SHIELDS_DOWN); Nature(NATURE_HARDY);
            SpeedIV(21); AttackIV(31); Level(50); Moves(MOVE_ROLE_PLAY, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_CELEBRATE); MOVE(player, moveSlot: 1); }
        if (acquire)
            TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
    } THEN {
        u8 saved = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_TRANSFORMED), 1);
        ExpectShellRow(0, acquire ? INFO_SHIELDS_CORE : INFO_NONE);
        gBattlerBattleController[0] = saved;
        struct BattlePokemon next;
        EXPECT_EQ(ProjectShieldsDown(0, player->ability, 100, &next), acquire ? SHIELDS_METEOR : SHIELDS_FIXED_PROVISIONAL);
        if (acquire)
        {
            EXPECT_EQ(next.attack, 30);
            EXPECT_EQ(next.speed, 20);
            EXPECT_EQ(player->speed, 64);
        }
    }
}

bool32 ShieldsLabelsFit(void);

SINGLE_BATTLE_TEST("Shields Down all four effect names and descriptions fit the existing windows")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SHUCKLE);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT(ShieldsLabelsFit());
    }
}

DOUBLE_BATTLE_TEST("Shields Down public Core follows Ally Switch and silent partner keeps no row")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_ALAKAZAM) { Ability(ABILITY_SHIELDS_DOWN); HP(1); }
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); MOVE(opponentRight, MOVE_CELEBRATE); }
    } THEN {
        ExpectShellRow(1, INFO_NONE);
        ExpectShellRow(3, INFO_SHIELDS_CORE);
    }
}

AI_SINGLE_BATTLE_TEST("Shields Down chooser avoids protected Rest but keeps ordinary support viable")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SHUCKLE) { Ability(ABILITY_SHIELDS_DOWN); HP(80); MaxHP(100); Moves(MOVE_REST, MOVE_STEALTH_ROCK); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_STEALTH_ROCK); SCORE_GT(opponent, MOVE_STEALTH_ROCK, MOVE_REST); }
    }
}
