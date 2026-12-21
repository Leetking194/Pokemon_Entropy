#include "global.h"
#include "test/battle.h"
#include "battle_ai_util.h"
#include "battle_util.h"

SINGLE_BATTLE_TEST("Ice Face blocks physical moves, changing Eiscue into its Noice Face form")
{
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        PLAYER(SPECIES_EISCUE);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Eiscue transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_NOICE);
    }
}

SINGLE_BATTLE_TEST("Ice Face does not block special moves, Eiscue stays in Ice Face form")
{
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        ASSUME(GetMoveCategory(MOVE_EMBER) == DAMAGE_CATEGORY_SPECIAL);
        PLAYER(SPECIES_EISCUE);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_EMBER); }
    } SCENE {
        NOT ABILITY_POPUP(player, ABILITY_ICE_FACE);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_ICE);
    }
}

SINGLE_BATTLE_TEST("Ice Face is restored if hail or snow begins while Noice Face Eiscue is out")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    PARAMETRIZE { move = MOVE_HAIL; }
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        ASSUME(GetMoveEffect(MOVE_SNOWSCAPE) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_SNOWSCAPE) == BATTLE_WEATHER_SNOW);
        ASSUME(GetMoveEffect(MOVE_HAIL) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_HAIL) == BATTLE_WEATHER_HAIL);
        PLAYER(SPECIES_EISCUE);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(opponent, move); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Eiscue transformed!");
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Eiscue transformed!");
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Eiscue transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_NOICE);
    }
}

SINGLE_BATTLE_TEST("Ice Face is restored if Noice Face Eiscue is sent in while hail or snow is active")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    PARAMETRIZE { move = MOVE_HAIL; }
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        ASSUME(GetMoveEffect(MOVE_SNOWSCAPE) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_SNOWSCAPE) == BATTLE_WEATHER_SNOW);
        ASSUME(GetMoveEffect(MOVE_HAIL) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_HAIL) == BATTLE_WEATHER_HAIL);
        PLAYER(SPECIES_EISCUE);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SCRATCH); }
        TURN { SWITCH(player, 1); MOVE(opponent, move); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
    }
}

SINGLE_BATTLE_TEST("Ice Face is not restored if Eiscue changes into Noice Face form while there's already hail or snow")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    PARAMETRIZE { move = MOVE_HAIL; }
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        ASSUME(GetMoveEffect(MOVE_SNOWSCAPE) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_SNOWSCAPE) == BATTLE_WEATHER_SNOW);
        ASSUME(GetMoveEffect(MOVE_HAIL) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_HAIL) == BATTLE_WEATHER_HAIL);
        PLAYER(SPECIES_EISCUE) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
        MESSAGE("Eiscue used Celebrate!");
        MESSAGE("Eiscue fainted!");
    }
}

SINGLE_BATTLE_TEST("Ice Face form change persists after switching out")
{
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        PLAYER(SPECIES_EISCUE) { HP(1); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
        MESSAGE("Eiscue fainted!");
    }
}

SINGLE_BATTLE_TEST("Ice Face doesn't transform Eiscue if Cloud Nine/Air Lock is on the field")
{
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        PLAYER(SPECIES_EISCUE) { HP(1); }
        OPPONENT(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
        MESSAGE("Eiscue fainted!");
    }
}

SINGLE_BATTLE_TEST("Ice Face is not restored if hail or snow and Eiscue are already out")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    PARAMETRIZE { move = MOVE_HAIL; }
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        ASSUME(GetMoveEffect(MOVE_SNOWSCAPE) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_SNOWSCAPE) == BATTLE_WEATHER_SNOW);
        ASSUME(GetMoveEffect(MOVE_HAIL) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_HAIL) == BATTLE_WEATHER_HAIL);
        PLAYER(SPECIES_EISCUE);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); MOVE(player, move); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { SWITCH(opponent, 1); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("Eiscue transformed!");
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ICE_FACE);
            MESSAGE("Eiscue transformed!");
        }
    }
}

SINGLE_BATTLE_TEST("Ice Face tracks effective weather after Air Lock leaves")
{
    GIVEN {
        PLAYER(SPECIES_EISCUE);
        OPPONENT(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { SWITCH(opponent, 1); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_ICE);
    }
}

SINGLE_BATTLE_TEST("Ice Face distinguishes a hail to snow attempt from a fresh storm")
{
    GIVEN {
        PLAYER(SPECIES_EISCUE);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_HAIL); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_ICE);
    }
}

SINGLE_BATTLE_TEST("Ice Face resolves weather from physical Max Hailstorm")
{
    GIVEN {
        PLAYER(SPECIES_EISCUE);
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_ICE_PUNCH); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_ICE_PUNCH, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_NOICE);
        EXPECT_EQ(player->hp, player->maxHP);
    }
}

SINGLE_BATTLE_TEST("Ice Face native form refresh recomputes defenses and Speed")
{
    GIVEN {
        PLAYER(SPECIES_EISCUE) {
            Nature(NATURE_HARDY);
            DefenseIV(31); SpDefenseIV(31); SpeedIV(31); Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Level(10); }
    } WHEN {
        TURN { MOVE(player, MOVE_GUARD_SPLIT); }
        TURN { MOVE(player, MOVE_SPEED_SWAP); }
        TURN { MOVE(player, MOVE_POWER_TRICK); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_NOICE);
        EXPECT_EQ(player->defense, 90);
        EXPECT_EQ(player->spDefense, 70);
        EXPECT_EQ(player->speed, 150);
    }
}

SINGLE_BATTLE_TEST("Ice Face applies capped proportional current-form bases without changing permanent data")
{
    enum Species species;
    u32 def, spDef, speed;
    PARAMETRIZE { species = SPECIES_DUSKULL; def = 57; spDef = 50; speed = 98; }
    PARAMETRIZE { species = SPECIES_CHANSEY; def = 3; spDef = 65; speed = 92; }
    PARAMETRIZE { species = SPECIES_SHUCKLE; def = 190; spDef = 190; speed = 85; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; def = 37; spDef = 32; speed = 80; }
    PARAMETRIZE { species = SPECIES_DEOXYS_SPEED; def = 57; spDef = 50; speed = 253; }
    PARAMETRIZE { species = SPECIES_REGIELEKI; def = 32; spDef = 28; speed = 240; }
    GIVEN {
        PLAYER(species) {
            Ability(ABILITY_ICE_FACE);
            Nature(NATURE_HARDY);
            HPIV(31); AttackIV(31); DefenseIV(31); SpAttackIV(31); SpDefenseIV(31); SpeedIV(31);
            Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE, criticalHit: TRUE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->defense, def + 20);
        EXPECT_EQ(player->spDefense, spDef + 20);
        EXPECT_EQ(player->speed, speed + 20);
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), species);
        EXPECT_EQ(GetMonData(mon, MON_DATA_MAX_HP), player->maxHP);
        EXPECT_EQ(GetMonData(mon, MON_DATA_ATK), player->attack);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPATK), player->spAttack);
        EXPECT_EQ(GetMonData(mon, MON_DATA_DEF), GetSpeciesBaseStat(species, STAT_DEF) + 20);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPDEF), GetSpeciesBaseStat(species, STAT_SPDEF) + 20);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPEED), GetSpeciesBaseStat(species, STAT_SPEED) + 20);
    }
}

SINGLE_BATTLE_TEST("Ice Face restores clean values on new snow but not an unchanged storm")
{
    bool32 repair;
    PARAMETRIZE { repair = FALSE; }
    PARAMETRIZE { repair = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ICE_FACE); Nature(NATURE_HARDY);
            DefenseIV(31); SpDefenseIV(31); SpeedIV(31); Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { SWITCH(opponent, 1); }
        if (repair) {
            TURN { MOVE(player, MOVE_RAIN_DANCE); }
            TURN { MOVE(player, MOVE_SNOWSCAPE); }
        }
    } SCENE {
        MESSAGE("Duskull's ice face broke!");
        MESSAGE("Duskull's ice face returned!");
        MESSAGE("Duskull's ice face broke!");
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->defense, repair ? 110 : 77);
        EXPECT_EQ(player->spDefense, repair ? 110 : 70);
        EXPECT_EQ(player->speed, repair ? 45 : 118);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken != repair);
    }
}

SINGLE_BATTLE_TEST("Ice Face keeps ordinary hail susceptibility and restores after hail changes to snow")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); MaxHP(160); HP(160); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_HAIL); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
    } THEN {
        EXPECT_EQ(player->hp, 140);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face matches native Max Hailstorm timing")
{
    GIVEN {
        PLAYER(SPECIES_GLACEON) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_ICE_PUNCH); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_ICE_PUNCH, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT(gBattleWeather & B_WEATHER_ICY_ANY);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face cannot protect Eiscue without the ability")
{
    GIVEN {
        PLAYER(SPECIES_EISCUE) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_ICE);
        EXPECT(player->hp < player->maxHP);
    }
}

SINGLE_BATTLE_TEST("Ice Face preserves temporary typing and stages while contact and secondary effects resolve")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ICE_FACE); Item(ITEM_ROCKY_HELMET); MaxHP(96); HP(96); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); MOVE(player, MOVE_SWORDS_DANCE); }
        TURN { MOVE(opponent, MOVE_NUZZLE); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[1], TYPE_WATER);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        EXPECT(player->status1 & STATUS1_PARALYSIS);
        EXPECT(opponent->hp < opponent->maxHP);
        EXPECT_EQ(player->hp, 96);
    }
}

SINGLE_BATTLE_TEST("Ice Face does not spend on immunity, miss, full protection or a fading Substitute")
{
    GIVEN {
        PLAYER(SPECIES_SWABLU) { Ability(ABILITY_ICE_FACE); MaxHP(120); HP(120); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(50); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_EARTHQUAKE); }
        TURN { MOVE(opponent, MOVE_ROCK_SLIDE, hit: FALSE); }
        TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } SCENE {
        MESSAGE("Swablu's substitute faded!");
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
    } THEN {
        EXPECT_EQ(player->hp, 90);
    }
}

SINGLE_BATTLE_TEST("Ice Face stops only the first strike of a multihit or Parental Bond attack")
{
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { ability = ABILITY_DAMP; move = MOVE_DOUBLE_KICK; }
    PARAMETRIZE { ability = ABILITY_PARENTAL_BOND; move = MOVE_AERIAL_ACE; }
    GIVEN {
        PLAYER(SPECIES_KANGASKHAN) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); }
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_ICE_FACE);
        HP_BAR(opponent);
        NOT HP_BAR(opponent);
    } THEN {
        EXPECT(gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].iceFaceBroken);
        EXPECT_EQ((u32)gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].timesGotHit, 2);
    }
}

SINGLE_BATTLE_TEST("Ice Face distinguishes bypass, Ability Shield and suppression")
{
    enum Ability ability;
    enum Item item;
    enum Move move;
    bool32 bypass;
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; item = ITEM_NONE; move = MOVE_SEISMIC_TOSS; bypass = TRUE; }
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; item = ITEM_ABILITY_SHIELD; move = MOVE_SEISMIC_TOSS; bypass = FALSE; }
    PARAMETRIZE { ability = ABILITY_DAMP; item = ITEM_NONE; move = MOVE_SUNSTEEL_STRIKE; bypass = TRUE; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; item = ITEM_NONE; move = MOVE_SEISMIC_TOSS; bypass = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Item(item); }
        OPPONENT(SPECIES_PINSIR) { Ability(ability); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(opponent, move); }
        TURN { SWITCH(opponent, 1); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } SCENE {
        if (bypass) {
            HP_BAR(player);
            ABILITY_POPUP(player, ABILITY_ICE_FACE);
        } else {
            ABILITY_POPUP(player, ABILITY_ICE_FACE);
            HP_BAR(player);
        }
    } THEN {
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face retains spent or unspent protection across fainting and revival")
{
    bool32 bypass, item;
    PARAMETRIZE { bypass = FALSE; item = FALSE; }
    PARAMETRIZE { bypass = FALSE; item = TRUE; }
    PARAMETRIZE { bypass = TRUE; item = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); MaxHP(160); HP(20); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_PINSIR) { Ability(bypass ? ABILITY_MOLD_BREAKER : ABILITY_DAMP); }
        OPPONENT(SPECIES_WYNAUT) { Level(40); Ability(ABILITY_DAMP); }
    } WHEN {
        if (!bypass) {
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); SEND_OUT(player, 1); }
        if (item) {
            TURN { USE_ITEM(player, ITEM_REVIVE, partyIndex: 0); SWITCH(opponent, 1); }
        } else {
            TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); SWITCH(opponent, 1); }
        }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->hp, bypass ? 80 : 40);
    }
}

SINGLE_BATTLE_TEST("Ice Face remains spent after recovery and switching without transferring to another holder")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_U_TURN; }
    PARAMETRIZE { move = MOVE_BATON_PASS; }
    PARAMETRIZE { move = MOVE_ROAR; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); MaxHP(160); HP(100); }
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_ICE_FACE); MaxHP(80); Moves(MOVE_CELEBRATE); HP(80); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(40); Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(player, MOVE_RECOVER); }
        if (move == MOVE_ROAR) {
            TURN { MOVE(opponent, MOVE_ROAR); }
        } else {
            TURN { MOVE(player, move); SEND_OUT(player, 1); }
        }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->hp, 120);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HP), 80);
    }
}

SINGLE_BATTLE_TEST("Ice Face uses the current Mega ability and keeps prior consumption")
{
    enum Ability before, after;
    bool32 spent;
    PARAMETRIZE { before = ABILITY_BLAZE; after = ABILITY_ICE_FACE; spent = FALSE; }
    PARAMETRIZE { before = ABILITY_ICE_FACE; after = ABILITY_TOUGH_CLAWS; spent = FALSE; }
    PARAMETRIZE { before = ABILITY_ICE_FACE; after = ABILITY_TOUGH_CLAWS; spent = TRUE; }
    PARAMETRIZE { before = ABILITY_ICE_FACE; after = ABILITY_ICE_FACE; spent = FALSE; }
    PARAMETRIZE { before = ABILITY_ICE_FACE; after = ABILITY_ICE_FACE; spent = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(before); Nature(NATURE_HARDY); DefenseIV(31); SpeedIV(31); Level(50); FormAbility(SPECIES_CHARIZARD_MEGA_X, after); Item(ITEM_CHARIZARDITE_X); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(40); }
    } WHEN {
        if (spent) {
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
        EXPECT_EQ(player->ability, after);
        EXPECT_EQ(player->defense, after == ABILITY_ICE_FACE ? 91 : 131);
        EXPECT_EQ(player->speed, after == ABILITY_ICE_FACE ? 198 : 120);
        EXPECT_EQ(player->maxHP - player->hp, spent || after != ABILITY_ICE_FACE ? 40 : 0);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken == (spent || after == ABILITY_ICE_FACE));
    }
}

SINGLE_BATTLE_TEST("Ice Face does not recharge on Gigantamax reversion after temporary ability loss")
{
    bool32 spent;
    PARAMETRIZE { spent = TRUE; }
    PARAMETRIZE { spent = FALSE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_ICE_FACE);
            FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_BLAZE);
            GigantamaxFactor(TRUE);
            DynamaxLevel(10);
            Moves(MOVE_TACKLE);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Level(40); MaxHP(900); HP(900); Defense(500); }
    } WHEN {
        if (spent) {
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        }
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(player, MOVE_TACKLE); MOVE(opponent, MOVE_SNOWSCAPE); }
        TURN { MOVE(player, MOVE_TACKLE); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD);
        EXPECT_EQ(player->ability, ABILITY_ICE_FACE);
        EXPECT_EQ(player->maxHP - player->hp, spent ? 60 : 20);
    }
}

SINGLE_BATTLE_TEST("Ice Face uses Tera immunity and leaves the Tera type intact")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); TeraType(TYPE_GROUND); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); MOVE(opponent, MOVE_THUNDER_PUNCH); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(opponent, MOVE_THUNDER_PUNCH); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face catches partial Z and Max damage through Protect")
{
    enum Gimmick gimmick;
    PARAMETRIZE { gimmick = GIMMICK_Z_MOVE; }
    PARAMETRIZE { gimmick = GIMMICK_DYNAMAX; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); MaxHP(160); HP(160); }
        OPPONENT(SPECIES_PINSIR) { Ability(ABILITY_DAMP); Moves(MOVE_TACKLE); Item(gimmick == GIMMICK_Z_MOVE ? ITEM_NORMALIUM_Z : ITEM_NONE); }
    } WHEN {
        TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_TACKLE, gimmick: gimmick); }
    } THEN {
        EXPECT_EQ(player->hp, 160);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face cannot protect Transform or Imposter copies")
{
    bool32 imposter;
    PARAMETRIZE { imposter = TRUE; }
    PARAMETRIZE { imposter = FALSE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Level(40); Speed(50); Moves(MOVE_SEISMIC_TOSS, MOVE_CELEBRATE); }
    } WHEN {
        if (!imposter) {
            TURN { MOVE(player, MOVE_TRANSFORM); }
        }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->maxHP - player->hp, 40);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face history survives the holder's own Transform")
{
    bool32 spent;
    PARAMETRIZE { spent = TRUE; }
    PARAMETRIZE { spent = FALSE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_ICE_FACE); MaxHP(160); HP(160); Speed(100); }
        PLAYER(SPECIES_WYNAUT) { Speed(25); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Level(40); Speed(50); }
    } WHEN {
        if (spent) {
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        }
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->hp, spent ? 80 : 120);
    }
}

AI_SINGLE_BATTLE_TEST("Ice Face AI checks the candidate slot independently of the active spent holder")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_PINSIR) { Ability(ABILITY_DAMP); Moves(MOVE_AERIAL_ACE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_ICE_FACE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_AERIAL_ACE); }
    } THEN {
        EXPECT(!AI_IceFaceBlocksMove(B_BATTLER_0, B_BATTLER_1, PARTY_SLOT_0, MOVE_AERIAL_ACE, MOVE_AERIAL_ACE, FALSE));
        EXPECT(AI_IceFaceBlocksMove(B_BATTLER_0, B_BATTLER_1, PARTY_SLOT_1, MOVE_AERIAL_ACE, MOVE_AERIAL_ACE, FALSE));
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face only blocks the first confusion hit")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Speed(100); }
        OPPONENT(SPECIES_WYNAUT) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CONFUSE_RAY, WITH_RNG(RNG_CONFUSION_TURNS, 4)); }
        TURN { MOVE(player, MOVE_CELEBRATE, WITH_RNG(RNG_CONFUSION, TRUE)); }
        TURN { MOVE(player, MOVE_CELEBRATE, WITH_RNG(RNG_CONFUSION, TRUE)); }
    } SCENE {
        MESSAGE("It hurt itself in its confusion!");
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        MESSAGE("It hurt itself in its confusion!");
        HP_BAR(player);
    } THEN {
        EXPECT(player->hp < player->maxHP);
    }
}

SINGLE_BATTLE_TEST("Ice Face respects a signature Z-Move that bypasses abilities")
{
    GIVEN {
        PLAYER(SPECIES_SOLGALEO) { Item(ITEM_SOLGANIUM_Z); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNSTEEL_STRIKE, gimmick: GIMMICK_Z_MOVE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SEARING_SUNRAZE_SMASH, player);
        HP_BAR(opponent);
    } THEN {
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face only renews on the broken holder's own icy re-entry")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { SWITCH(opponent, 1); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } SCENE {
        MESSAGE("Wobbuffet's ice face broke!");
        MESSAGE("Go! Wobbuffet!");
        MESSAGE("Wobbuffet's ice face returned!");
        MESSAGE("Wobbuffet's ice face broke!");
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
    }
}

SINGLE_BATTLE_TEST("Ice Face restores after suppression ends and keeps protection when snow expires")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { SWITCH(opponent, 1); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Wobbuffet's ice face broke!");
        MESSAGE("Wobbuffet's ice face returned!");
        MESSAGE("Wobbuffet's ice face broke!");
    } THEN {
        EXPECT_EQ(gBattleWeather, B_WEATHER_NONE);
        EXPECT_EQ(player->hp, player->maxHP);
    }
}

SINGLE_BATTLE_TEST("Ice Face leaves Guard Split and Speed Swap values in place across break and repair")
{
    bool32 repair;
    PARAMETRIZE { repair = FALSE; }
    PARAMETRIZE { repair = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Speed(100); }
        OPPONENT(SPECIES_WYNAUT) { Speed(37); }
    } WHEN {
        TURN { MOVE(player, MOVE_GUARD_SPLIT); }
        TURN { MOVE(player, MOVE_SPEED_SWAP); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        if (repair) {
            TURN { MOVE(player, MOVE_SNOWSCAPE); }
        }
    } THEN {
        EXPECT_EQ(player->defense, opponent->defense);
        EXPECT_EQ(player->spDefense, opponent->spDefense);
        EXPECT_EQ(player->speed, 37);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken != repair);
    }
}

SINGLE_BATTLE_TEST("Ice Face follows Defense through Power Trick")
{
    bool32 repair;
    PARAMETRIZE { repair = FALSE; }
    PARAMETRIZE { repair = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_ICE_FACE); Nature(NATURE_HARDY); AttackIV(31); DefenseIV(31); Level(50); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_POWER_TRICK); }
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
        if (repair) {
            TURN { MOVE(player, MOVE_SNOWSCAPE); }
        }
    } THEN {
        EXPECT_EQ(player->attack, repair ? 110 : 77);
        EXPECT_EQ(player->defense, 60);
        EXPECT(player->volatiles.powerTrick);
    }
}

DOUBLE_BATTLE_TEST("Ice Face tracks mixed intact and broken spread targets on both sides")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); }
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_ICE_FACE); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
        TURN { MOVE(opponentLeft, MOVE_EARTHQUAKE); }
    } THEN {
        EXPECT_EQ(playerLeft->hp, playerLeft->maxHP);
        EXPECT(playerRight->hp < playerRight->maxHP);
        EXPECT_EQ(opponentRight->hp, opponentRight->maxHP);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][1].iceFaceBroken);
        EXPECT(gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].iceFaceBroken);
    }
}

AI_SINGLE_BATTLE_TEST("Ice Face AI accounts for chipped HP, bypass, Ability Shield and multiple strikes without spending")
{
    enum Ability ability;
    enum Item item;
    u32 hp;
    bool32 safe;
    PARAMETRIZE { ability = ABILITY_DAMP; item = ITEM_NONE; hp = 21; safe = TRUE; }
    PARAMETRIZE { ability = ABILITY_DAMP; item = ITEM_NONE; hp = 1; safe = TRUE; }
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; item = ITEM_NONE; hp = 60; safe = FALSE; }
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; item = ITEM_ABILITY_SHIELD; hp = 60; safe = TRUE; }
    PARAMETRIZE { ability = ABILITY_PARENTAL_BOND; item = ITEM_NONE; hp = 60; safe = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_PINSIR) { Ability(ability); Moves(MOVE_AERIAL_ACE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Item(item); MaxHP(160); HP(hp); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(CanEndureHit(B_BATTLER_0, B_BATTLER_1, MOVE_AERIAL_ACE), safe);
        EXPECT_EQ(HasHPForDamagingSetup(B_BATTLER_1, B_BATTLER_0, 1), safe);
        EXPECT(!CanEndureHit(B_BATTLER_0, B_BATTLER_1, MOVE_PSYSHOCK));
        EXPECT(!CanEndureHit(B_BATTLER_0, B_BATTLER_1, MOVE_DOUBLE_KICK));
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].iceFaceBroken);
        EXPECT_EQ(opponent->hp, hp);
    }
}

AI_SINGLE_BATTLE_TEST("Ice Face AI saves a Z-Move for the second hit and ignores Eiscue without Ice Face")
{
    bool32 intact;
    PARAMETRIZE { intact = TRUE; }
    PARAMETRIZE { intact = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_EISCUE) { Ability(intact ? ABILITY_ICE_FACE : ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_NORMALIUM_Z); Moves(MOVE_QUICK_ATTACK); }
    } WHEN {
        if (intact) {
            TURN { EXPECT_MOVE(opponent, MOVE_QUICK_ATTACK, gimmick: GIMMICK_NONE); }
        }
        TURN { EXPECT_MOVE(opponent, MOVE_QUICK_ATTACK, gimmick: GIMMICK_Z_MOVE); }
    }
}

AI_SINGLE_BATTLE_TEST("Ice Face AI considers a snowy switch without refreshing the active holder")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_PINSIR) { Ability(ABILITY_DAMP); Moves(MOVE_SNOWSCAPE, MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { MOVE(player, MOVE_SCRATCH); }
    } THEN {
        EXPECT(!CanEndureHit(B_BATTLER_0, B_BATTLER_1, MOVE_SCRATCH));
        EXPECT(AI_IceFaceBlocksMove(B_BATTLER_0, B_BATTLER_1, PARTY_SLOT_0, MOVE_SCRATCH, MOVE_SCRATCH, TRUE));
        EXPECT(gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].iceFaceBroken);
    }
}

AI_SINGLE_BATTLE_TEST("Ice Face refreshes the broken form's battle stats on level-up")
{
    GIVEN {
        AI_FLAGS(0);
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ICE_FACE); Nature(NATURE_HARDY);
            DefenseIV(31); SpDefenseIV(31); SpeedIV(31); Level(50);
            Moves(MOVE_BRICK_BREAK, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_BLISSEY) { Level(100); HP(1); Moves(MOVE_AERIAL_ACE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_SPLASH); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_AERIAL_ACE); }
        TURN { MOVE(player, MOVE_BRICK_BREAK); EXPECT_SEND_OUT(opponent, 1); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
        EXPERIENCE_BAR(player);
    } THEN {
        u32 level = player->level;
        EXPECT_GT(level, 50);
        EXPECT_EQ(player->defense, (145 * level) / 100 + 5);
        EXPECT_EQ(player->spDefense, (131 * level) / 100 + 5);
        EXPECT_EQ(player->speed, (227 * level) / 100 + 5);
    }
}

SINGLE_BATTLE_TEST("Ice Face ignores delayed special damage and Psyshock despite defense targeting")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_FUTURE_SIGHT; }
    PARAMETRIZE { move = MOVE_DOOM_DESIRE; }
    PARAMETRIZE { move = MOVE_PSYSHOCK; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, move); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, MOVE_FISSURE); }
    } SCENE {
        HP_BAR(player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_FISSURE, opponent);
        ABILITY_POPUP(player, ABILITY_ICE_FACE);
    } THEN {
        EXPECT(player->hp < player->maxHP);
        EXPECT(player->hp > 0);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face handles a physical hit through Substitute with Infiltrator")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); MaxHP(160); HP(160); Speed(100); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_INFILTRATOR); Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->hp, 120);
        EXPECT_EQ((u32)player->volatiles.substituteHP, 40);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face preserves native resist berry handling on non-native Ice types")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_EISCUE; }
    PARAMETRIZE { species = SPECIES_GLACEON; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ICE_FACE); Item(ITEM_BABIRI_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_METAL_CLAW); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Ice Face keeps its broken stats after Dynamax ends")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) {
            Ability(ABILITY_ICE_FACE); Nature(NATURE_HARDY);
            DefenseIV(31); SpeedIV(31); Level(50);
            DynamaxLevel(10); Moves(MOVE_TACKLE, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->defense, 57);
        EXPECT_EQ(player->speed, 100);
    }
}

SINGLE_BATTLE_TEST("Ice Face changes next-turn order and reverses with snow without accumulating rounding")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ICE_FACE); Nature(NATURE_HARDY);
            DefenseIV(17); SpDefenseIV(9); SpeedIV(31); Level(50); Speed(50);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(80); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_AERIAL_ACE); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); MOVE(opponent, MOVE_SPLASH); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_AERIAL_ACE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AERIAL_ACE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SNOWSCAPE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SPLASH, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AERIAL_ACE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HIDDEN_NATURE), NATURE_HARDY);
        EXPECT_EQ(player->speed, 118);
        EXPECT_EQ(player->defense, 70);
        EXPECT_EQ(player->spDefense, 59);
    }
}

SINGLE_BATTLE_TEST("Ice Face absorbs a physical hit at one HP and never charges break damage")
{
    GIVEN {
        PLAYER(SPECIES_SHEDINJA) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
    } THEN {
        EXPECT_EQ(player->hp, 1);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face uses the resolved Tera Blast category")
{
    bool32 physical;
    PARAMETRIZE { physical = TRUE; }
    PARAMETRIZE { physical = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_WYNAUT) { TeraType(TYPE_WATER); Attack(physical ? 120 : 40); SpAttack(80); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TERA_BLAST, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT((player->hp == player->maxHP) == physical);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken == physical);
    }
}

SINGLE_BATTLE_TEST("Ice Face preserves a retained reversible form and its ability on both transitions")
{
    bool32 pirouette;
    PARAMETRIZE { pirouette = TRUE; }
    PARAMETRIZE { pirouette = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MELOETTA_ARIA) {
            Ability(ABILITY_ICE_FACE);
            FormAbility(SPECIES_MELOETTA_PIROUETTE, ABILITY_ICE_FACE);
            Nature(NATURE_HARDY); DefenseIV(31); SpDefenseIV(31); SpeedIV(31); Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_RELIC_SONG); }
        if (!pirouette) {
            TURN { MOVE(player, MOVE_RELIC_SONG); }
        }
    } THEN {
        EXPECT_EQ(player->species, pirouette ? SPECIES_MELOETTA_PIROUETTE : SPECIES_MELOETTA_ARIA);
        EXPECT_EQ(player->defense, pirouette ? 77 : 69);
        EXPECT_EQ(player->spDefense, pirouette ? 63 : 108);
        EXPECT_EQ(player->speed, pirouette ? 215 : 178);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

SINGLE_BATTLE_TEST("Ice Face does not recover on weather suppression ending after this storm was used")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_EISCUE; }
    PARAMETRIZE { species = SPECIES_GLACEON; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
    } WHEN {
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { SWITCH(opponent, 1); }
        TURN { SWITCH(opponent, 0); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT(player->hp < player->maxHP);
    }
}

SINGLE_BATTLE_TEST("Ice Face restores on revival into effective snow")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); HP(1); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); MOVE(opponent, MOVE_SNOWSCAPE); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Wobbuffet's ice face broke!");
        MESSAGE("Wobbuffet fainted!");
        MESSAGE("Wobbuffet's ice face returned!");
        MESSAGE("Wobbuffet's ice face broke!");
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP / 2);
    }
}

SINGLE_BATTLE_TEST("Ice Face recalculation uses effective nature, EVs and hyper training")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) {
            Ability(ABILITY_ICE_FACE);
            DefenseIV(0); SpDefenseIV(17); SpeedIV(31); Level(50);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
    } THEN {
        // Nature() sets personality, while UpdateMonPersonality preserves the
        // previous effective nature. Supply the exact stat inputs on a copy.
        struct Pokemon mon = gParties[B_TRAINER_PLAYER][0];
        u32 nature = NATURE_TIMID, trained = TRUE, ev = 252;
        SetMonData(&mon, MON_DATA_HIDDEN_NATURE, &nature);
        SetMonData(&mon, MON_DATA_HYPER_TRAINED_DEF, &trained);
        SetMonData(&mon, MON_DATA_SPEED_EV, &ev);
        ApplyIceFaceStats(B_BATTLER_0, &mon, TRUE);
        EXPECT_EQ(player->defense, 77);
        EXPECT_EQ(player->spDefense, 63);
        EXPECT_EQ(player->speed, 165);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPEED_EV), 0);
    }
}

AI_SINGLE_BATTLE_TEST("Ice Face AI refuses setup against tied physical and special damage")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WYNAUT) { Level(40); Moves(MOVE_SEISMIC_TOSS, MOVE_NIGHT_SHADE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT(CanEndureHit(B_BATTLER_0, B_BATTLER_1, MOVE_SEISMIC_TOSS));
        EXPECT(!CanEndureHit(B_BATTLER_0, B_BATTLER_1, MOVE_NIGHT_SHADE));
        EXPECT(!HasHPForDamagingSetup(B_BATTLER_1, B_BATTLER_0, 1));
    }
}

SINGLE_BATTLE_TEST("Ice Face stays broken after a knockout and replacement during spent snow")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_EISCUE_ICE; }
    PARAMETRIZE { species = SPECIES_DUSKULL; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_GEODUDE) { Ability(ABILITY_ROCK_HEAD); HP(1); }
        OPPONENT(SPECIES_NOSEPASS);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
        TURN { MOVE(player, MOVE_WATER_GUN); SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT(player->volatiles.weatherAbilityDone);
        if (species == SPECIES_EISCUE_ICE)
            EXPECT_EQ(player->species, SPECIES_EISCUE_NOICE);
        else
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}

DOUBLE_BATTLE_TEST("Ice Face stays broken for both allies after two knockouts during spent snow")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_EISCUE_ICE; }
    PARAMETRIZE { species = SPECIES_DUSKULL; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ICE_FACE); }
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_ICE_FACE); DefenseIV(31); Nature(NATURE_HARDY); Level(50); }
        OPPONENT(SPECIES_GEODUDE) { Ability(ABILITY_ROCK_HEAD); HP(1); }
        OPPONENT(SPECIES_GEODUDE) { Ability(ABILITY_ROCK_HEAD); HP(1); }
        OPPONENT(SPECIES_NOSEPASS);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_AERIAL_ACE, target: playerLeft); MOVE(opponentRight, MOVE_AERIAL_ACE, target: playerRight); }
        TURN { MOVE(playerLeft, MOVE_SNOWSCAPE); }
        TURN { MOVE(opponentLeft, MOVE_AERIAL_ACE, target: playerLeft); MOVE(opponentRight, MOVE_AERIAL_ACE, target: playerRight); }
        TURN {
            MOVE(playerLeft, MOVE_WATER_GUN, target: opponentLeft);
            MOVE(playerRight, MOVE_WATER_GUN, target: opponentRight);
            SEND_OUT(opponentLeft, 2);
        }
    } THEN {
        EXPECT_EQ(playerLeft->hp, playerLeft->maxHP);
        EXPECT_EQ(playerRight->hp, playerRight->maxHP);
        EXPECT_EQ(playerRight->defense, 57);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][1].iceFaceBroken);
        if (species == SPECIES_EISCUE_ICE)
            EXPECT_EQ(playerLeft->species, SPECIES_EISCUE_NOICE);
        else
            EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken);
    }
}
