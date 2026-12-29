#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_gimmick.h"
#include "battle_ai_util.h"
#include "battle_ai_switch.h"

SINGLE_BATTLE_TEST("Forecast transforms Castform in weather from an opponent's move")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SUNNY_DAY; }
    PARAMETRIZE { move = MOVE_RAIN_DANCE; }
    PARAMETRIZE { move = MOVE_HAIL; }
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        switch (move)
        {
        case MOVE_SUNNY_DAY:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_SUNNY);
            break;
        case MOVE_RAIN_DANCE:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_RAINY);
            break;
        case MOVE_HAIL:
        case MOVE_SNOWSCAPE:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_SNOWY);
            break;
        default:
            break;
        }
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform in weather from its own move")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SUNNY_DAY; }
    PARAMETRIZE { move = MOVE_RAIN_DANCE; }
    PARAMETRIZE { move = MOVE_HAIL; }
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        switch (move)
        {
        case MOVE_SUNNY_DAY:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_SUNNY);
            break;
        case MOVE_RAIN_DANCE:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_RAINY);
            break;
        case MOVE_HAIL:
        case MOVE_SNOWSCAPE:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_SNOWY);
            break;
        default:
            break;
        }
    }
}

DOUBLE_BATTLE_TEST("Forecast transforms Castform in weather from a partner's move")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SUNNY_DAY; }
    PARAMETRIZE { move = MOVE_RAIN_DANCE; }
    PARAMETRIZE { move = MOVE_HAIL; }
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerRight, move); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerLeft);
        MESSAGE("Castform transformed!");
    } THEN {
        switch (move)
        {
        case MOVE_SUNNY_DAY:
            EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_SUNNY);
            break;
        case MOVE_RAIN_DANCE:
            EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_RAINY);
            break;
        case MOVE_HAIL:
        case MOVE_SNOWSCAPE:
            EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_SNOWY);
            break;
        default:
            break;
        }
    }
}

DOUBLE_BATTLE_TEST("Forecast transforms all Castforms present in weather")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SUNNY_DAY; }
    PARAMETRIZE { move = MOVE_RAIN_DANCE; }
    PARAMETRIZE { move = MOVE_HAIL; }
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Speed(10); }
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Speed(5); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Speed(7); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Speed(1); }
    } WHEN {
        TURN { MOVE(playerRight, move); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerLeft);
        MESSAGE("Castform transformed!");
        ABILITY_POPUP(opponentLeft, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponentLeft);
        MESSAGE("The opposing Castform transformed!");
        ABILITY_POPUP(playerRight, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerRight);
        MESSAGE("Castform transformed!");
        ABILITY_POPUP(opponentRight, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponentRight);
        MESSAGE("The opposing Castform transformed!");
    } THEN {
        switch (move)
        {
        case MOVE_SUNNY_DAY:
            EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_SUNNY);
            EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_SUNNY);
            EXPECT_EQ(opponentLeft->species, SPECIES_CASTFORM_SUNNY);
            EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_SUNNY);
            break;
        case MOVE_RAIN_DANCE:
            EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_RAINY);
            EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_RAINY);
            EXPECT_EQ(opponentLeft->species, SPECIES_CASTFORM_RAINY);
            EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_RAINY);
            break;
        case MOVE_HAIL:
        case MOVE_SNOWSCAPE:
            EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_SNOWY);
            EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_SNOWY);
            EXPECT_EQ(opponentLeft->species, SPECIES_CASTFORM_SNOWY);
            EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_SNOWY);
            break;
        default:
            break;
        }
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform in weather from an ability")
{
    enum Species species;
    enum Ability ability;
    PARAMETRIZE { species = SPECIES_KYOGRE; ability = ABILITY_DRIZZLE; }
    PARAMETRIZE { species = SPECIES_GROUDON; ability = ABILITY_DROUGHT; }
    PARAMETRIZE { species = SPECIES_ABOMASNOW; ability = ABILITY_SNOW_WARNING; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(species) { Ability(ability); }
    } WHEN {
        TURN { SWITCH(opponent, 1); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        switch (ability)
        {
        case ABILITY_DROUGHT:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_SUNNY);
            break;
        case ABILITY_DRIZZLE:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_RAINY);
            break;
        case ABILITY_SNOW_WARNING:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_SNOWY);
            break;
        default:
            break;
        }
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform in primal weather")
{
    enum Species species;
    enum Item item;
    enum Ability ability;
    PARAMETRIZE { species = SPECIES_KYOGRE; ability = ABILITY_PRIMORDIAL_SEA; item = ITEM_BLUE_ORB; }
    PARAMETRIZE { species = SPECIES_GROUDON; ability = ABILITY_DESOLATE_LAND; item = ITEM_RED_ORB; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(species) { Item(item); }
    } WHEN {
        TURN { SWITCH(opponent, 1); }
    } SCENE {
        ABILITY_POPUP(opponent, ability);
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        switch (ability)
        {
        case ABILITY_DESOLATE_LAND:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_SUNNY);
            break;
        case ABILITY_PRIMORDIAL_SEA:
            EXPECT_EQ(player->species, SPECIES_CASTFORM_RAINY);
            break;
        default:
            break;
        }
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform back to normal when weather expires")
{
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN {}
        TURN {}
        TURN {}
        TURN {}
        TURN {}
    } SCENE {
        // transforms
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
        // back to normal
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform back to normal when Sandstorm is active")
{
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_SANDSTORM); }
    } SCENE {
        // transforms
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
        // back to normal
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform back to normal under Cloud Nine/Air Lock")
{
    enum Species species = SPECIES_NONE;
    enum Ability ability = ABILITY_NONE;
    PARAMETRIZE { species = SPECIES_PSYDUCK;  ability = ABILITY_CLOUD_NINE; }
    PARAMETRIZE { species = SPECIES_RAYQUAZA; ability = ABILITY_AIR_LOCK; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(species) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponent, 1); }
    } SCENE {
        // transforms
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
        // back to normal
        ABILITY_POPUP(opponent, ability);
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform on switch-in")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        // turn 1
        ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, player);
        // turn 2
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_RAINY);
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform when weather changes")
{
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
    } SCENE {
        // transforms
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
        // transforms again
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_SUNNY);
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform back to normal when its ability is suppressed")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
    } SCENE {
        // transforms in sun
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
        // back to normal
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform back when it switches out")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CASTFORM) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        // transforms in sun
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
        SWITCH_OUT_MESSAGE("Castform");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_CASTFORM);
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform back when it uses a move that forces it to switch out")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CASTFORM) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_U_TURN); SEND_OUT(player, 1); }
    } SCENE {
        // transforms in sun
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Castform transformed!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_U_TURN, player);
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_CASTFORM);
    }
}

SINGLE_BATTLE_TEST("Forecast transforms Castform when Cloud Nine ability user leaves the field")
{
    enum Species species = SPECIES_NONE;
    enum Ability ability = ABILITY_NONE;
    PARAMETRIZE { species = SPECIES_PSYDUCK;  ability = ABILITY_CLOUD_NINE; }
    PARAMETRIZE { species = SPECIES_RAYQUAZA; ability = ABILITY_AIR_LOCK; }

    GIVEN {
        PLAYER(SPECIES_CASTFORM) { Ability(ABILITY_FORECAST); }
        OPPONENT(species) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SUNNY_DAY, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, opponent);
        MESSAGE("2 sent out Wobbuffet!");
        ABILITY_POPUP(player, ABILITY_FORECAST);
        MESSAGE("Castform transformed!");
    }
}

DOUBLE_BATTLE_TEST("Forecast reverts Castform back after Teraform Zero clears weather")
{
    GIVEN {
        PLAYER(SPECIES_TERAPAGOS_TERASTAL);
        PLAYER(SPECIES_CASTFORM) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_KYOGRE) { Ability(ABILITY_DRIZZLE); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } SCENE {
        ABILITY_POPUP(opponentLeft, ABILITY_DRIZZLE);
        ABILITY_POPUP(playerRight, ABILITY_FORECAST);
        ABILITY_POPUP(playerLeft, ABILITY_TERAFORM_ZERO);
        ABILITY_POPUP(playerRight, ABILITY_FORECAST);
    } THEN {
        EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_NORMAL);
    }
}

DOUBLE_BATTLE_TEST("Forecast: All Forecast mons revert on the field if Primal Weather is removed due to fainting")
{
    GIVEN {
        PLAYER(SPECIES_KYOGRE) { Speed(20); HP(1); Item(ITEM_BLUE_ORB); }
        PLAYER(SPECIES_CASTFORM) { Speed(10); Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_CASTFORM) { Speed(40); Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_CASTFORM) { Speed(30); Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_POUND, target: playerLeft); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_PRIMAL_REVERSION, playerLeft);

        ABILITY_POPUP(opponentLeft, ABILITY_FORECAST);
        ABILITY_POPUP(opponentRight, ABILITY_FORECAST);
        ABILITY_POPUP(playerRight, ABILITY_FORECAST);

        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponentLeft);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponentRight);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerRight);
    } THEN {
        EXPECT_EQ(opponentLeft->species, SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Forecast cleanup cannot give a weather form to Castform without Forecast")
{
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WYNAUT) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(player->ability, ABILITY_DAMP);
    }
}

SINGLE_BATTLE_TEST("Forecast maps ordinary weather on a monotype without changing its identity")
{
    enum Move move;
    enum Type type;
    PARAMETRIZE { move = MOVE_SUNNY_DAY; type = TYPE_FIRE; }
    PARAMETRIZE { move = MOVE_RAIN_DANCE; type = TYPE_WATER; }
    PARAMETRIZE { move = MOVE_SANDSTORM; type = TYPE_ROCK; }
    PARAMETRIZE { move = MOVE_HAIL; type = TYPE_ICE; }
    PARAMETRIZE { move = MOVE_SNOWSCAPE; type = TYPE_ICE; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORECAST); Nature(NATURE_HARDY); SpeedIV(31); Level(50); Speed(45); }
        OPPONENT(SPECIES_WYNAUT) { Speed(10); }
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FORECAST);
        NONE_OF { ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->types[0], type);
        EXPECT_EQ(player->types[1], type);
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), SPECIES_DUSKULL);
        EXPECT_EQ(GetMonData(mon, MON_DATA_MAX_HP), player->maxHP);
        EXPECT_EQ(GetMonData(mon, MON_DATA_ATK), player->attack);
        EXPECT_EQ(GetMonData(mon, MON_DATA_DEF), player->defense);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPATK), player->spAttack);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPDEF), player->spDefense);
        EXPECT_EQ(player->speed, 45);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPEED), player->speed);
    }
}

SINGLE_BATTLE_TEST("Forecast preserves Ground immunity during weather replacement and restores Dragon on expiry")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_RAIN_DANCE); MOVE(opponent, MOVE_THUNDER_SHOCK); }
        if (expire) {
            TURN {}
            TURN {}
            TURN {}
            TURN {}
        }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->types[0], expire ? TYPE_DRAGON : TYPE_WATER);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
    }
}

SINGLE_BATTLE_TEST("Forecast handles primal weather and collapses duplicate Flying without losing it")
{
    enum Ability ability;
    enum Type type;
    bool32 replace = FALSE;
    PARAMETRIZE { ability = ABILITY_DESOLATE_LAND; type = TYPE_FIRE; }
    PARAMETRIZE { ability = ABILITY_PRIMORDIAL_SEA; type = TYPE_WATER; }
    PARAMETRIZE { ability = ABILITY_DELTA_STREAM; type = TYPE_FLYING; }
    PARAMETRIZE { ability = ABILITY_DELTA_STREAM; type = TYPE_WATER; replace = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DRIZZLE); }
    } WHEN {
        if (replace)
            TURN { SWITCH(opponent, 1); }
        else
            TURN {}
    } THEN {
        EXPECT_EQ(player->types[0], type);
        EXPECT_EQ(player->types[1], TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("Forecast respects Soak through an unrelated KO and uses Water as the new underlying type")
{
    u32 turns;
    PARAMETRIZE { turns = 0; }
    PARAMETRIZE { turns = 1; }
    PARAMETRIZE { turns = 2; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
        if (turns > 0)
            TURN { MOVE(player, MOVE_SNOWSCAPE); }
        if (turns > 1)
            TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
    } THEN {
        EXPECT_EQ(player->types[0], turns == 1 ? TYPE_ICE : TYPE_WATER);
        EXPECT_EQ(player->types[1], turns == 1 ? TYPE_ICE : TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Forecast preserves independently added types across weather and suppression")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_FORESTS_CURSE; }
    PARAMETRIZE { move = MOVE_TRICK_OR_TREAT; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(opponent, move); }
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
        EXPECT_EQ(player->types[2], move == MOVE_FORESTS_CURSE ? TYPE_GRASS : TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("Forecast ignores Cherrim and Eiscue weather form tables")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_CHERRIM; }
    PARAMETRIZE { species = SPECIES_EISCUE_NOICE; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, species == SPECIES_CHERRIM ? MOVE_SUNNY_DAY : MOVE_SNOWSCAPE); }
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT_EQ(player->species, species);
    }
}

SINGLE_BATTLE_TEST("Forecast responds to weather and ability suppression on entry and departure")
{
    enum Ability ability;
    bool32 leave = FALSE, shield = FALSE;
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; }
    PARAMETRIZE { ability = ABILITY_AIR_LOCK; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; shield = TRUE; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; leave = TRUE; }
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; leave = TRUE; }
    PARAMETRIZE { ability = ABILITY_AIR_LOCK; leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORECAST); Item(shield ? ITEM_ABILITY_SHIELD : ITEM_NONE); }
        OPPONENT(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WEEZING) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponent, 1); }
        if (leave)
            TURN { SWITCH(opponent, 0); }
    } THEN {
        EXPECT_EQ(player->types[0], leave || shield ? TYPE_WATER : TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("Forecast moves with Skill Swap and restores the former holder")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_SKILL_SWAP); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(opponent->ability, ABILITY_FORECAST);
        EXPECT_EQ(opponent->types[0], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("Forecast reevaluates Utility Umbrella transfers only for sun and rain")
{
    enum Move move;
    enum Type type;
    PARAMETRIZE { move = MOVE_RAIN_DANCE; type = TYPE_WATER; }
    PARAMETRIZE { move = MOVE_SUNNY_DAY; type = TYPE_FIRE; }
    PARAMETRIZE { move = MOVE_SNOWSCAPE; type = TYPE_ICE; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_FORECAST); Item(ITEM_UTILITY_UMBRELLA); }
    } WHEN {
        TURN { MOVE(player, move); }
        TURN { MOVE(opponent, MOVE_TRICK); }
    } THEN {
        EXPECT_EQ(player->types[0], type == TYPE_ICE ? TYPE_ICE : TYPE_GHOST);
        EXPECT_EQ(opponent->types[0], type);
    }
}

SINGLE_BATTLE_TEST("Forecast entry adapts after Stealth Rock and Baton Pass does not transfer ownership")
{
    bool32 pass;
    PARAMETRIZE { pass = FALSE; }
    PARAMETRIZE { pass = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_FORECAST); MaxHP(160); HP(160); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { SWITCH(player, 1); }
        if (pass)
            TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 0); }
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HP), 80);
        EXPECT_EQ(player->types[0], pass ? TYPE_PSYCHIC : TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Forecast takes fresh weather after fainting and revival")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { HP(1); Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DRIZZLE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

DOUBLE_BATTLE_TEST("Forecast handles Castform and a virtual holder together without duplicate activations")
{
    GIVEN {
        PLAYER(SPECIES_CASTFORM) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(playerRight, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponentLeft, 2); }
    } SCENE {
        ABILITY_POPUP(playerRight, ABILITY_FORECAST);
        NONE_OF { ABILITY_POPUP(playerRight, ABILITY_FORECAST); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(playerRight->types[0], TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Forecast freezes retained types at Tera activation including reentry")
{
    enum Type type;
    bool32 reenter = FALSE;
    PARAMETRIZE { type = TYPE_FAIRY; }
    PARAMETRIZE { type = TYPE_STELLAR; }
    PARAMETRIZE { type = TYPE_STELLAR; reenter = TRUE; }
    PARAMETRIZE { type = TYPE_FAIRY; reenter = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); TeraType(type); }
        PLAYER(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); MOVE(opponent, MOVE_SUNNY_DAY); }
        if (reenter) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
    }
}

SINGLE_BATTLE_TEST("Forecast uses the Mega form's secondary type and new ability")
{
    enum Ability before, after;
    PARAMETRIZE { before = ABILITY_FORECAST; after = ABILITY_FORECAST; }
    PARAMETRIZE { before = ABILITY_FORECAST; after = ABILITY_TOUGH_CLAWS; }
    PARAMETRIZE { before = ABILITY_BLAZE; after = ABILITY_FORECAST; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(before); Item(ITEM_CHARIZARDITE_X); FormAbility(SPECIES_CHARIZARD_MEGA_X, after); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->types[0], after == ABILITY_FORECAST ? TYPE_WATER : TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_DRAGON);
    }
}

SINGLE_BATTLE_TEST("Forecast survives Dynamax and Gigantamax refresh and reversion")
{
    bool32 gmax, expire = FALSE;
    PARAMETRIZE { gmax = FALSE; }
    PARAMETRIZE { gmax = TRUE; }
    PARAMETRIZE { gmax = FALSE; expire = TRUE; }
    PARAMETRIZE { gmax = TRUE; expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_FORECAST); GigantamaxFactor(gmax); FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_FORECAST); Moves(MOVE_TACKLE); }
        OPPONENT(SPECIES_WYNAUT) { MaxHP(900); HP(900); Defense(500); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_TACKLE); }
            TURN { MOVE(player, MOVE_TACKLE); }
        }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FORECAST);
        NONE_OF { ABILITY_POPUP(player, ABILITY_FORECAST); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[1], TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("Forecast adaptation is copied once by Transform and Imposter")
{
    bool32 imposter;
    PARAMETRIZE { imposter = TRUE; }
    PARAMETRIZE { imposter = FALSE; }
    GIVEN {
        // Slot zero must remain Celebrate after copying the opponent's moves.
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Moves(MOVE_CELEBRATE, MOVE_TRANSFORM); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); Moves(MOVE_CELEBRATE, MOVE_SUNNY_DAY, MOVE_RAIN_DANCE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { SWITCH(player, 1); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_RAIN_DANCE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_RAIN_DANCE, opponent);
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
        EXPECT_EQ(GetWeather(), B_WEATHER_RAIN_NORMAL);
        EXPECT_EQ(opponent->types[0], TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Forecast retains Flying outside the Roost turn")
{
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_FORECAST); HP(100); MaxHP(200); Speed(100); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DRIZZLE); Speed(10); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROOST); MOVE(opponent, MOVE_MUD_SLAP); }
        TURN { MOVE(opponent, MOVE_MUD_SLAP); }
    } SCENE {
        HP_BAR(player, hp: 200);
        HP_BAR(player);
        NONE_OF { HP_BAR(player); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[1], TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("Forecast replacement grants weather STAB and removes the old primary bonus")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
    } THEN {
        struct DamageContext ctx = { .battlerAtk = B_BATTLER_0, .move = MOVE_WATER_GUN, .moveType = TYPE_WATER };
        EXPECT_EQ(GetSameTypeAttackBonusModifier(&ctx), UQ_4_12(1.5));
        ctx.move = MOVE_DRAGON_CLAW;
        ctx.moveType = TYPE_DRAGON;
        EXPECT_EQ(GetSameTypeAttackBonusModifier(&ctx), UQ_4_12(1.0));
        ctx.move = MOVE_MUD_SLAP;
        ctx.moveType = TYPE_GROUND;
        EXPECT_EQ(GetSameTypeAttackBonusModifier(&ctx), UQ_4_12(1.5));
    }
}

AI_SINGLE_BATTLE_TEST("Forecast AI predicts changed weakness and retained immunity without modifying the holder")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); Moves(MOVE_RAIN_DANCE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_VINE_WHIP, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(4.0));
        AI_CalcDamageSaveBattlers(MOVE_THUNDER_SHOCK, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(0.0));
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
        EXPECT(gBattleStruct->forecast[B_BATTLER_0].applied);
        EXPECT_EQ((u32)gBattleStruct->forecast[B_BATTLER_0].primary, TYPE_DRAGON);
    }
}

AI_SINGLE_BATTLE_TEST("Forecast AI scores a revived candidate after entry hazards using the correct slot")
{
    bool32 rocks;
    PARAMETRIZE { rocks = FALSE; }
    PARAMETRIZE { rocks = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_SLUGMA) { Ability(ABILITY_DRIZZLE); Moves(MOVE_CELEBRATE, MOVE_STEALTH_ROCK); }
        OPPONENT(SPECIES_PAWMOT) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { HP(0); MaxHP(200); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_CHARIZARD) { HP(0); MaxHP(300); Ability(ABILITY_FORECAST); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, rocks ? MOVE_STEALTH_ROCK : MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(AI_SelectRevivalBlessingMon(B_BATTLER_1), rocks ? PARTY_SLOT_1 : PARTY_SLOT_2);
        EXPECT_EQ(opponent->species, SPECIES_PAWMOT);
        EXPECT_EQ(opponent->types[0], TYPE_ELECTRIC);
        EXPECT(!gBattleStruct->forecast[B_BATTLER_1].applied);
    }
}

AI_SINGLE_BATTLE_TEST("Forecast AI values new STAB when choosing between otherwise equal candidates")
{
    bool32 umbrella;
    enum Species species;
    PARAMETRIZE { umbrella = FALSE; species = SPECIES_DUSKULL; }
    PARAMETRIZE { umbrella = TRUE; species = SPECIES_DUSKULL; }
    PARAMETRIZE { umbrella = FALSE; species = SPECIES_CASTFORM; }
    PARAMETRIZE { umbrella = TRUE; species = SPECIES_CASTFORM; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DRIZZLE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_PAWMOT) { Moves(MOVE_CELEBRATE); }
        OPPONENT(species) { Ability(ABILITY_DAMP); HP(0); MaxHP(200); Moves(MOVE_WATER_GUN); }
        OPPONENT(species) { Ability(ABILITY_FORECAST); HP(0); MaxHP(200); Moves(MOVE_WATER_GUN); Item(umbrella ? ITEM_UTILITY_UMBRELLA : ITEM_NONE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(AI_SelectRevivalBlessingMon(B_BATTLER_1), umbrella ? PARTY_SLOT_1 : PARTY_SLOT_2);
        EXPECT_EQ(opponent->types[0], TYPE_ELECTRIC);
        EXPECT(!gBattleStruct->forecast[B_BATTLER_1].applied);
    }
}

SINGLE_BATTLE_TEST("Forecast responds when Magic Room expires before rain")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORECAST); Item(ITEM_UTILITY_UMBRELLA); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_MAGIC_ROOM); }
        TURN { MOVE(opponent, MOVE_RAIN_DANCE); }
        TURN {}
        TURN {}
        TURN {}
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FORECAST);
        ABILITY_POPUP(player, ABILITY_FORECAST);
    } THEN {
        EXPECT_EQ(GetWeather(), B_WEATHER_RAIN_NORMAL);
        EXPECT_EQ(player->types[0], TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("Forecast cannot restore a secondary Fire type lost to Burn Up")
{
    GIVEN {
        PLAYER(SPECIES_VOLCARONA) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DRIZZLE); }
    } WHEN {
        TURN { MOVE(player, MOVE_BURN_UP); }
        TURN { MOVE(opponent, MOVE_WORRY_SEED); }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_INSOMNIA);
        EXPECT_EQ(player->types[0], TYPE_BUG);
        EXPECT_EQ(player->types[1], TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("Forecast respects Magic Powder and does not reapply during unchanged weather")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DRIZZLE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_MAGIC_POWDER); }
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FORECAST);
        NONE_OF { ABILITY_POPUP(player, ABILITY_FORECAST); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_PSYCHIC);
        EXPECT_EQ(player->types[1], TYPE_PSYCHIC);
    }
}

SINGLE_BATTLE_TEST("Forecast maintains Castform weather forms under ordinary and Stellar Tera")
{
    enum Type type;
    PARAMETRIZE { type = TYPE_GRASS; }
    PARAMETRIZE { type = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM) { Ability(ABILITY_FORECAST); TeraType(type); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); MOVE(opponent, MOVE_RAIN_DANCE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(player->types[0], TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Forecast continues responding after a Z-Move")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORECAST); Item(ITEM_NORMALIUM_Z); Moves(MOVE_TACKLE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DRIZZLE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_Z_MOVE); }
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("Forecast skips presentation when sun already matches the primary type")
{
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DROUGHT); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
    } SCENE {
        NONE_OF { ABILITY_POPUP(player, ABILITY_FORECAST); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_FLYING);
        EXPECT_EQ(GetForecastType(B_WEATHER_FOG, HOLD_EFFECT_NONE), TYPE_NONE);
    }
}

static void ExpectForecastHistory(enum BattlerId battler, enum Type first, enum Type second, enum BattleWeather weather)
{
    const struct ForecastState *state = &gBattleStruct->forecast[battler];
    EXPECT_EQ((u32)state->primary, first);
    EXPECT_EQ((u32)state->secondary, second);
    EXPECT_EQ((u32)state->weather, weather);
    EXPECT_EQ((u32)state->applied, weather != BATTLE_WEATHER_NONE);
}

static void ExpectNoForecastHistory(enum BattlerId battler)
{
    ExpectForecastHistory(battler, TYPE_NONE, TYPE_NONE, BATTLE_WEATHER_NONE);
}

DOUBLE_BATTLE_TEST("ENG-017 Forecast follows both Ally Switch occupants through sun, reversal and expiration")
{
    enum { RAIN, SUN, REVERSE, EXPIRE } phase;
    PARAMETRIZE { phase = RAIN; }
    PARAMETRIZE { phase = SUN; }
    PARAMETRIZE { phase = REVERSE; }
    PARAMETRIZE { phase = EXPIRE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
        if (phase == SUN)
            TURN { MOVE(opponentLeft, MOVE_SUNNY_DAY); }
        if (phase == REVERSE)
        {
            TURN {}
            TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
        }
        if (phase == EXPIRE)
        {
            TURN {}
            TURN {}
            TURN {}
        }
    } THEN {
        enum BattlerId shark = phase == REVERSE ? 0 : 2;
        enum BattlerId lizard = phase == REVERSE ? 2 : 0;
        EXPECT_EQ(GetWeather(), phase == SUN ? B_WEATHER_SUN_NORMAL : phase == EXPIRE ? B_WEATHER_NONE : B_WEATHER_RAIN_NORMAL);
        EXPECT_EQ(gBattleMons[shark].species, SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleMons[lizard].species, SPECIES_CHARIZARD);
        EXPECT_EQ(gBattleMons[shark].types[1], TYPE_GROUND);
        EXPECT_EQ(gBattleMons[lizard].types[1], TYPE_FLYING);
        EXPECT_EQ(gBattleStruct->publicTypes[shark].foundation[0], TYPE_DRAGON);
        EXPECT_EQ(gBattleStruct->publicTypes[lizard].foundation[1], TYPE_FLYING);
        if (phase == EXPIRE)
        {
            EXPECT_EQ(gBattleMons[shark].types[0], TYPE_DRAGON);
            EXPECT_EQ(gBattleMons[lizard].types[0], TYPE_FIRE);
            ExpectNoForecastHistory(shark);
            ExpectNoForecastHistory(lizard);
        }
        else
        {
            enum BattleWeather weather = phase == SUN ? BATTLE_WEATHER_SUN : BATTLE_WEATHER_RAIN;
            EXPECT_EQ(gBattleMons[shark].types[0], phase == SUN ? TYPE_FIRE : TYPE_WATER);
            EXPECT_EQ(gBattleMons[lizard].types[0], phase == SUN ? TYPE_FIRE : TYPE_WATER);
            ExpectForecastHistory(shark, TYPE_DRAGON, TYPE_GROUND, weather);
            ExpectForecastHistory(lizard, TYPE_FIRE, TYPE_FLYING, weather);
            EXPECT_EQ(gBattleStruct->publicTypes[shark].adaptation[0], phase == SUN ? PUBLIC_TYPE_UNKNOWN : TYPE_WATER);
            EXPECT_EQ(gBattleStruct->publicTypes[shark].adaptation[1], TYPE_GROUND);
        }
    }
}

DOUBLE_BATTLE_TEST("ENG-017 Ally Switch keeps explicit foundations and relinquished Forecast ownership")
{
    bool32 before, change;
    PARAMETRIZE { before = TRUE; change = FALSE; }
    PARAMETRIZE { before = FALSE; change = FALSE; }
    PARAMETRIZE { before = FALSE; change = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        if (before)
            TURN { MOVE(playerLeft, MOVE_MAGIC_POWDER, target: opponentLeft); }
        TURN { MOVE(playerRight, MOVE_RAIN_DANCE); }
        if (!before)
            TURN { MOVE(playerLeft, MOVE_MAGIC_POWDER, target: opponentLeft); }
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); }
        if (change)
            TURN { MOVE(playerRight, MOVE_SUNNY_DAY); }
    } THEN {
        EXPECT_EQ(opponentLeft->species, SPECIES_MEW);
        EXPECT_EQ(opponentLeft->types[0], TYPE_PSYCHIC);
        ExpectNoForecastHistory(1);
        EXPECT_EQ(opponentRight->species, SPECIES_GARCHOMP);
        EXPECT_EQ(opponentRight->types[0], change ? TYPE_FIRE : before ? TYPE_WATER : TYPE_PSYCHIC);
        EXPECT_EQ(opponentRight->types[1], opponentRight->types[0]);
        if (before || change)
            ExpectForecastHistory(3, TYPE_PSYCHIC, TYPE_PSYCHIC, change ? BATTLE_WEATHER_SUN : BATTLE_WEATHER_RAIN);
        else
        {
            EXPECT(!gBattleStruct->forecast[3].applied);
            EXPECT_EQ((u32)gBattleStruct->forecast[3].weather, BATTLE_WEATHER_RAIN);
            EXPECT_EQ((u32)gBattleStruct->forecast[3].primary, TYPE_DRAGON);
            EXPECT_EQ((u32)gBattleStruct->forecast[3].secondary, TYPE_GROUND);
        }
    }
}

DOUBLE_BATTLE_TEST("ENG-017 failed Ally Switch leaves Forecast and its public row intact")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_MEW) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
    } SCENE {
        MESSAGE("Garchomp used Ally Switch!");
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(playerLeft->types[0], TYPE_WATER);
        ExpectForecastHistory(0, TYPE_DRAGON, TYPE_GROUND, BATTLE_WEATHER_RAIN);
        ExpectNoForecastHistory(2);
        EXPECT_EQ(gBattleStruct->publicTypes[0].adaptation[0], TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicTypes[2].flags, 0);
    }
}

DOUBLE_BATTLE_TEST("ENG-017 Forecast carries spent secondary types and independent additions through Ally Switch")
{
    bool32 fire, expire;
    PARAMETRIZE { fire = TRUE; expire = FALSE; }
    PARAMETRIZE { fire = FALSE; expire = FALSE; }
    PARAMETRIZE { fire = TRUE; expire = TRUE; }
    PARAMETRIZE { fire = FALSE; expire = TRUE; }
    GIVEN {
        PLAYER(fire ? SPECIES_VOLCARONA : SPECIES_GALVANTULA) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(playerRight, MOVE_RAIN_DANCE); MOVE(opponentLeft, MOVE_TRICK_OR_TREAT, target: playerLeft); }
        TURN { MOVE(playerLeft, fire ? MOVE_BURN_UP : MOVE_DOUBLE_SHOCK, target: opponentRight); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
        if (expire)
        {
            TURN {}
            TURN {}
        }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_MEW);
        ExpectNoForecastHistory(0);
        EXPECT_EQ(playerRight->types[0], expire ? TYPE_BUG : TYPE_WATER);
        EXPECT_EQ(playerRight->types[1], TYPE_MYSTERY);
        EXPECT_EQ(playerRight->types[2], TYPE_GHOST);
        EXPECT_EQ(gBattleStruct->publicTypes[2].added, TYPE_GHOST);
        if (expire)
            ExpectNoForecastHistory(2);
        else
            ExpectForecastHistory(2, TYPE_BUG, TYPE_MYSTERY, BATTLE_WEATHER_RAIN);
    }
}

DOUBLE_BATTLE_TEST("ENG-017 Ally Switch keeps frozen Forecast with Tera and public weather with the trainer")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_FAIRY; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); TeraType(tera); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
        TURN { MOVE(opponentLeft, MOVE_SUNNY_DAY); }
    } THEN {
        enum Type defense[3];
        GetBattlerTypes(2, FALSE, defense);
        EXPECT_EQ(GetWeather(), B_WEATHER_SUN_NORMAL);
        EXPECT_EQ(playerRight->species, SPECIES_GARCHOMP);
        EXPECT_EQ(playerRight->types[0], TYPE_WATER);
        EXPECT_EQ(playerRight->types[1], TYPE_GROUND);
        EXPECT_EQ(defense[0], tera == TYPE_STELLAR ? TYPE_WATER : TYPE_FAIRY);
        ExpectForecastHistory(2, TYPE_DRAGON, TYPE_GROUND, BATTLE_WEATHER_RAIN);
        ExpectNoForecastHistory(0);
        EXPECT_EQ((u32)GetBattlerPartyState(2)->teraForecastType, TYPE_WATER);
        EXPECT_EQ((u32)GetBattlerPartyState(0)->teraForecastType, TYPE_NONE);
        EXPECT_EQ(gBattleStruct->publicTypes[2].tera, tera);
        EXPECT_EQ(gBattleStruct->publicTypes[0].tera, TYPE_NONE);
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_PLAYER], TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_PARTNER], TYPE_NONE);
    }
}

DOUBLE_BATTLE_TEST("ENG-017 Ally Switch keeps Forecast when Dynamax starts before or after exchange")
{
    bool32 expire, startAfter;
    PARAMETRIZE { startAfter = FALSE; expire = FALSE; }
    PARAMETRIZE { startAfter = TRUE; expire = FALSE; }
    PARAMETRIZE { startAfter = TRUE; expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); DynamaxLevel(0); Moves(MOVE_CELEBRATE, MOVE_RAIN_DANCE); }
        PLAYER(SPECIES_MEW) { Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        // Exercise expiration by activating in the destination slot. A separate
        // timer defect prevents normal expiration after moving an active Max.
        if (startAfter)
        {
            TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
            TURN { MOVE(playerRight, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
            if (expire)
            {
                TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_SUNNY_DAY); }
                TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
            }
        }
        else
        {
            TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
            TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
        }
    } THEN {
        EXPECT_EQ(playerRight->species, SPECIES_GARCHOMP);
        EXPECT_EQ(GetActiveGimmick(2), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ(playerRight->types[0], expire ? TYPE_FIRE : TYPE_WATER);
        EXPECT_EQ(playerRight->types[1], TYPE_GROUND);
        ExpectForecastHistory(2, TYPE_DRAGON, TYPE_GROUND, expire ? BATTLE_WEATHER_SUN : BATTLE_WEATHER_RAIN);
        ExpectNoForecastHistory(0);
    }
}

DOUBLE_BATTLE_TEST("ENG-017 Forecast retires after Ally Switch on withdrawal or fainting and starts fresh on return")
{
    bool32 faint, returnToBattle;
    PARAMETRIZE { faint = TRUE; returnToBattle = FALSE; }
    PARAMETRIZE { faint = FALSE; returnToBattle = FALSE; }
    PARAMETRIZE { faint = FALSE; returnToBattle = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); HP(1); }
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        PLAYER(SPECIES_PIKACHU);
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SOAK, target: playerLeft); }
        TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
        if (faint)
            TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); SEND_OUT(playerRight, 2); }
        else
            TURN {
                SWITCH(playerRight, 2);
                if (returnToBattle)
                    SWITCH(playerLeft, 3);
            }
        if (returnToBattle)
            TURN { SWITCH(playerRight, 0); }
    } THEN {
        ExpectNoForecastHistory(0);
        EXPECT_EQ(playerRight->species, returnToBattle ? SPECIES_GARCHOMP : SPECIES_SNORLAX);
        if (returnToBattle)
        {
            EXPECT_EQ(playerRight->types[0], TYPE_FIRE);
            EXPECT_EQ(playerRight->types[1], TYPE_GROUND);
            ExpectForecastHistory(2, TYPE_DRAGON, TYPE_GROUND, BATTLE_WEATHER_SUN);
        }
        else
        {
            EXPECT_EQ(playerRight->types[0], TYPE_NORMAL);
            ExpectNoForecastHistory(2);
        }
    }
}

DOUBLE_BATTLE_TEST("ENG-017 native Castform changes form alongside universal Forecast after Ally Switch")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_CASTFORM) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
        TURN { MOVE(opponentLeft, MOVE_SUNNY_DAY); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_SUNNY);
        EXPECT_EQ(playerLeft->types[0], TYPE_FIRE);
        ExpectNoForecastHistory(0);
        EXPECT_EQ(playerRight->species, SPECIES_GARCHOMP);
        EXPECT_EQ(playerRight->types[0], TYPE_FIRE);
        EXPECT_EQ(playerRight->types[1], TYPE_GROUND);
        ExpectForecastHistory(2, TYPE_DRAGON, TYPE_GROUND, BATTLE_WEATHER_SUN);
    }
}

AI_DOUBLE_BATTLE_TEST("ENG-017 Forecast and public rows follow Ally Switch in both Battle Scene settings")
{
    bool32 sceneOff;
    PARAMETRIZE { sceneOff = FALSE; }
    PARAMETRIZE { sceneOff = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = sceneOff;
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), sceneOff);
        EXPECT_EQ(playerLeft->species, SPECIES_CHARIZARD);
        EXPECT_EQ(playerRight->species, SPECIES_GARCHOMP);
        EXPECT_EQ(playerLeft->types[1], TYPE_FLYING);
        EXPECT_EQ(playerRight->types[1], TYPE_GROUND);
        ExpectForecastHistory(0, TYPE_FIRE, TYPE_FLYING, BATTLE_WEATHER_RAIN);
        ExpectForecastHistory(2, TYPE_DRAGON, TYPE_GROUND, BATTLE_WEATHER_RAIN);
        EXPECT_EQ(gBattleStruct->publicTypes[0].adaptation[1], TYPE_FLYING);
        EXPECT_EQ(gBattleStruct->publicTypes[2].adaptation[1], TYPE_GROUND);
    }
}
