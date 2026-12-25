#include "global.h"
#include "test/battle.h"
#include "battle_util.h"

SINGLE_BATTLE_TEST("Weather form cleanup respects Cherrim's configured ability requirement")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_DAMP; }
    PARAMETRIZE { ability = ABILITY_FLOWER_GIFT; }
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_GASTRO_ACID); }
    } THEN {
        EXPECT_EQ(player->species, ability == ABILITY_FLOWER_GIFT || B_WEATHER_FORMS < GEN_5 ? SPECIES_CHERRIM_SUNSHINE : SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(player->ability, ability);
    }
}

SINGLE_BATTLE_TEST("Weather form Skill Swap reverts Sunshine Cherrim on either side of the exchange")
{
    bool32 initiator;
    PARAMETRIZE { initiator = TRUE; }
    PARAMETRIZE { initiator = FALSE; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(initiator ? player : opponent, MOVE_SKILL_SWAP); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, initiator ? player : opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            MESSAGE("Cherrim transformed!");
        }
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_DAMP);
        EXPECT_EQ(opponent->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(opponent->species, SPECIES_WOBBUFFET);
    }
}

SINGLE_BATTLE_TEST("Weather form cleanup cannot supply Ice Face to Noice Eiscue in snow")
{
    GIVEN {
        PLAYER(SPECIES_EISCUE_NOICE) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { MOVE(player, MOVE_GASTRO_ACID); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EISCUE_NOICE);
        EXPECT_EQ(player->ability, ABILITY_DAMP);
    }
}

SINGLE_BATTLE_TEST("Weather form Skill Swap moves Flower Gift between two Cherrim and back in one sun")
{
    bool32 swapBack;
    PARAMETRIZE { swapBack = FALSE; }
    PARAMETRIZE { swapBack = TRUE; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5 && B_SKILL_SWAP >= GEN_4);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_SKILL_SWAP); }
        if (swapBack)
            TURN { MOVE(player, MOVE_SKILL_SWAP); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        if (swapBack) {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, player);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
        }
        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
        }
    } THEN {
        EXPECT(GetWeather() & B_WEATHER_SUN);
        EXPECT_EQ(player->ability, swapBack ? ABILITY_FLOWER_GIFT : ABILITY_DAMP);
        EXPECT_EQ(opponent->ability, swapBack ? ABILITY_DAMP : ABILITY_FLOWER_GIFT);
        EXPECT_EQ(player->species, swapBack ? SPECIES_CHERRIM_SUNSHINE : SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(opponent->species, swapBack ? SPECIES_CHERRIM_OVERCAST : SPECIES_CHERRIM_SUNSHINE);
    }
}

SINGLE_BATTLE_TEST("Weather form Skill Swap exchanges native Cherrim and Castform ownership for virtual Forecast")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5 && B_SKILL_SWAP >= GEN_4);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(player->ability, ABILITY_FORECAST);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(opponent->species, SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(opponent->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(opponent->types[0], TYPE_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Weather form Skill Swap restores native Forecast in uninterrupted rain")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5 && B_SKILL_SWAP >= GEN_4);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(opponent, MOVE_SKILL_SWAP); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(player->ability, ABILITY_FORECAST);
        EXPECT_EQ(opponent->ability, ABILITY_DAMP);
        EXPECT_EQ(opponent->types[0], TYPE_PSYCHIC);
    }
}

SINGLE_BATTLE_TEST("Weather form cleanup respects Gastro Acid until a fresh entry restores Flower Gift")
{
    bool32 reenter;
    PARAMETRIZE { reenter = FALSE; }
    PARAMETRIZE { reenter = TRUE; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); Item(ITEM_HEAT_ROCK); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
        TURN { MOVE(player, MOVE_GASTRO_ACID); }
        if (reenter) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), reenter ? ABILITY_FLOWER_GIFT : ABILITY_NONE);
        EXPECT_EQ(player->species, reenter ? SPECIES_CHERRIM_SUNSHINE : SPECIES_CHERRIM_OVERCAST);
    }
}

SINGLE_BATTLE_TEST("Weather form Skill Swap cannot change a transformed Overcast snapshot on acquiring Flower Gift")
{
    GIVEN {
        ASSUME(B_TRANSFORM_FORM_CHANGES >= GEN_5);
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_DAMP); Moves(MOVE_SKILL_SWAP, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { SWITCH(opponent, 1); }
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_SKILL_SWAP); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(opponent->ability, ABILITY_DAMP);
    }
}

DOUBLE_BATTLE_TEST("Weather form Skill Swap between allies leaves unrelated active forms alone")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5 && B_SKILL_SWAP >= GEN_4);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); Item(ITEM_UTILITY_UMBRELLA); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { MOVE(playerLeft, MOVE_SKILL_SWAP, target: playerRight); }
    } THEN {
        EXPECT_EQ(playerLeft->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(playerRight->ability, ABILITY_DAMP);
        EXPECT_EQ(playerRight->species, SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(opponentLeft->species, SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_SUNNY);
    }
}

SINGLE_BATTLE_TEST("Weather form Skill Swap respects Umbrella and Shield when Cherrim would gain Flower Gift")
{
    enum Item item;
    PARAMETRIZE { item = ITEM_UTILITY_UMBRELLA; }
    PARAMETRIZE { item = ITEM_ABILITY_SHIELD; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5 && B_SKILL_SWAP >= GEN_4);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_DAMP); Item(item); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_SKILL_SWAP); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(player->ability, item == ITEM_ABILITY_SHIELD ? ABILITY_DAMP : ABILITY_FLOWER_GIFT);
        EXPECT_EQ(opponent->ability, item == ITEM_ABILITY_SHIELD ? ABILITY_FLOWER_GIFT : ABILITY_DAMP);
    }
}

SINGLE_BATTLE_TEST("Weather form activation waits for existing Neutralizing Gas to leave the field")
{
    bool32 leave;
    PARAMETRIZE { leave = FALSE; }
    PARAMETRIZE { leave = TRUE; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        if (leave)
            TURN { SWITCH(opponent, 1); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), leave ? ABILITY_FLOWER_GIFT : ABILITY_NONE);
        EXPECT_EQ(player->species, leave ? SPECIES_CHERRIM_SUNSHINE : SPECIES_CHERRIM_OVERCAST);
    }
}

SINGLE_BATTLE_TEST("Weather form Gas entry suppresses Sunshine Cherrim until the provider switches out")
{
    bool32 leave;
    PARAMETRIZE { leave = FALSE; }
    PARAMETRIZE { leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { SWITCH(opponent, 1); }
        if (leave)
            TURN { SWITCH(opponent, 0); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
        ABILITY_POPUP(opponent, ABILITY_NEUTRALIZING_GAS);
        if (B_WEATHER_FORMS >= GEN_5) {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            MESSAGE("Cherrim transformed!");
            if (leave) {
                ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
                ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
                MESSAGE("Cherrim transformed!");
            }
        }
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            MESSAGE("Cherrim transformed!");
        }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), leave ? ABILITY_FLOWER_GIFT : ABILITY_NONE);
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(player->species, leave || B_WEATHER_FORMS < GEN_5 ? SPECIES_CHERRIM_SUNSHINE : SPECIES_CHERRIM_OVERCAST);
    }
}

SINGLE_BATTLE_TEST("Weather form Gas entry restores Normal typing to native Castform")
{
    u32 move;
    PARAMETRIZE { move = MOVE_SUNNY_DAY; }
    PARAMETRIZE { move = MOVE_RAIN_DANCE; }
    PARAMETRIZE { move = MOVE_SNOWSCAPE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, move); }
        TURN { SWITCH(opponent, 1); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_NONE);
        EXPECT_EQ(player->ability, ABILITY_FORECAST);
        if (B_WEATHER_FORMS >= GEN_5) {
            EXPECT_EQ(player->types[0], TYPE_NORMAL);
            EXPECT_EQ(player->species, SPECIES_CASTFORM_NORMAL);
        } else {
            EXPECT_EQ(player->types[0], move == MOVE_SUNNY_DAY ? TYPE_FIRE : move == MOVE_RAIN_DANCE ? TYPE_WATER : TYPE_ICE);
            EXPECT_EQ(player->species, move == MOVE_SUNNY_DAY ? SPECIES_CASTFORM_SUNNY : move == MOVE_RAIN_DANCE ? SPECIES_CASTFORM_RAINY : SPECIES_CASTFORM_SNOWY);
        }
    }
}

SINGLE_BATTLE_TEST("Weather form Gas checks Fighting effectiveness against Castform with and without Shield")
{
    bool32 shield;
    PARAMETRIZE { shield = FALSE; }
    PARAMETRIZE { shield = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Item(shield ? ITEM_ABILITY_SHIELD : ITEM_NONE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponent, 1); }
        TURN { MOVE(opponent, MOVE_MACH_PUNCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MACH_PUNCH, opponent);
        if (!shield && B_WEATHER_FORMS >= GEN_5)
            MESSAGE("It's super effective!");
        else
            NOT MESSAGE("It's super effective!");
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), shield ? ABILITY_FORECAST : ABILITY_NONE);
        EXPECT_EQ(player->species, shield || B_WEATHER_FORMS < GEN_5 ? SPECIES_CASTFORM_RAINY : SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(player->types[0], shield || B_WEATHER_FORMS < GEN_5 ? TYPE_WATER : TYPE_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Weather form Gas preserves acquired Forecast through suppression and uses current weather on exit")
{
    u32 move;
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_RAIN_DANCE; }
    PARAMETRIZE { move = MOVE_SANDSTORM; }
    PARAMETRIZE { move = MOVE_NONE; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { SWITCH(opponent, 1); }
        if (move != MOVE_NONE) {
            TURN { MOVE(player, move); }
            TURN { SWITCH(opponent, 0); }
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        ABILITY_POPUP(opponent, ABILITY_NEUTRALIZING_GAS);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_FORECAST);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_FORECAST);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), move == MOVE_NONE ? ABILITY_NONE : ABILITY_FORECAST);
        EXPECT_EQ(player->species, move == MOVE_CELEBRATE ? SPECIES_CASTFORM_SUNNY : move == MOVE_RAIN_DANCE ? SPECIES_CASTFORM_RAINY : SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(player->types[0], move == MOVE_CELEBRATE ? TYPE_FIRE : move == MOVE_RAIN_DANCE ? TYPE_WATER : TYPE_NORMAL);
    }
}

DOUBLE_BATTLE_TEST("Weather form Gas waits for the last provider before restoring native and adapted Forecast")
{
    bool32 leave;
    PARAMETRIZE { leave = FALSE; }
    PARAMETRIZE { leave = TRUE; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_KOFFING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(playerRight, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponentRight, 2); SWITCH(opponentLeft, 3); }
        TURN { SWITCH(opponentRight, 1); }
        if (leave)
            TURN { SWITCH(opponentLeft, 0); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_GARCHOMP);
        EXPECT_EQ(playerLeft->types[0], leave ? TYPE_WATER : TYPE_DRAGON);
        EXPECT_EQ(playerLeft->types[1], TYPE_GROUND);
        EXPECT_EQ((bool32)gBattleStruct->forecast[B_BATTLER_0].applied, leave);
        EXPECT(!gBattleStruct->forecast[B_BATTLER_2].applied);
        EXPECT_EQ(playerRight->species, leave ? SPECIES_CASTFORM_RAINY : SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(playerRight->types[0], leave ? TYPE_WATER : TYPE_NORMAL);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_2), leave ? ABILITY_FORECAST : ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("Weather form Gas ends on faint and restores acquired Flower Gift only in remaining sun")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { SWITCH(opponent, 1); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
        TURN { MOVE(opponent, MOVE_MEMENTO); SEND_OUT(opponent, 0); }
    } SCENE {
        MESSAGE("Cherrim transformed!");
        ABILITY_POPUP(opponent, ABILITY_NEUTRALIZING_GAS);
        MESSAGE("Cherrim transformed!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MEMENTO, opponent);
        if (!expire)
            MESSAGE("Cherrim transformed!");
        NOT MESSAGE("Cherrim transformed!");
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_FLOWER_GIFT);
        EXPECT_EQ(player->species, expire ? SPECIES_CHERRIM_OVERCAST : SPECIES_CHERRIM_SUNSHINE);
    }
}

SINGLE_BATTLE_TEST("Weather form Gas does not recharge a broken Ice Face twice in the same snow")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_EISCUE_ICE; }
    PARAMETRIZE { species = SPECIES_GLACEON; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, MOVE_SNOWSCAPE); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { SWITCH(opponent, 1); }
        TURN { SWITCH(opponent, 0); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT(player->hp < player->maxHP);
        EXPECT_EQ(player->species, species == SPECIES_GLACEON ? SPECIES_GLACEON : SPECIES_EISCUE_NOICE);
    }
}

SINGLE_BATTLE_TEST("Weather form Gas leaves transformed and Imposter Sunny Castform snapshots intact")
{
    bool32 imposter;
    PARAMETRIZE { imposter = TRUE; }
    PARAMETRIZE { imposter = FALSE; }
    GIVEN {
        ASSUME(B_TRANSFORM_FORM_CHANGES >= GEN_5);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Moves(MOVE_CELEBRATE, MOVE_TRANSFORM); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Moves(MOVE_CELEBRATE, MOVE_SUNNY_DAY); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { SWITCH(player, 1); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { SWITCH(opponent, 1); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_NONE);
        EXPECT_EQ(player->species, SPECIES_CASTFORM_SUNNY);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

DOUBLE_BATTLE_TEST("Weather form Gas allows shielded Cherrim to use sun until Air Lock or Cloud Nine resumes")
{
    enum Ability ability;
    bool32 leave;
    PARAMETRIZE { ability = ABILITY_AIR_LOCK; leave = FALSE; }
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; leave = FALSE; }
    PARAMETRIZE { ability = ABILITY_AIR_LOCK; leave = TRUE; }
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); Item(ITEM_ABILITY_SHIELD); }
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { SWITCH(opponentRight, 2); }
        if (leave)
            TURN { SWITCH(opponentRight, 1); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_FLOWER_GIFT);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_1), leave ? ability : ABILITY_NONE);
        EXPECT_EQ(playerLeft->species, leave ? SPECIES_CHERRIM_OVERCAST : SPECIES_CHERRIM_SUNSHINE);
    }
}

SINGLE_BATTLE_TEST("Weather form Gas departure allows Ice Face to recharge in fresh snow")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_EISCUE_ICE; }
    PARAMETRIZE { species = SPECIES_GLACEON; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { SWITCH(opponent, 1); MOVE(player, MOVE_SNOWSCAPE); }
        TURN { SWITCH(opponent, 0); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, species == SPECIES_GLACEON ? SPECIES_GLACEON : SPECIES_EISCUE_NOICE);
        EXPECT_EQ((bool32)gBattleStruct->partyState[B_TRAINER_PLAYER][0].iceFaceBroken, species == SPECIES_GLACEON);
    }
}

SINGLE_BATTLE_TEST("Weather form Gas departure activates native Forecast when rain began under suppression")
{
    bool32 leave;
    PARAMETRIZE { leave = FALSE; }
    PARAMETRIZE { leave = TRUE; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        if (leave)
            TURN { SWITCH(opponent, 1); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), leave ? ABILITY_FORECAST : ABILITY_NONE);
        EXPECT_EQ(player->species, leave ? SPECIES_CASTFORM_RAINY : SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(player->types[0], leave ? TYPE_WATER : TYPE_NORMAL);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression restores Sunshine immediately when the ally leaves")
{
    enum Ability ability;
    bool32 sunFirst;
    PARAMETRIZE { ability = ABILITY_AIR_LOCK; sunFirst = TRUE; }
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; sunFirst = TRUE; }
    PARAMETRIZE { ability = ABILITY_AIR_LOCK; sunFirst = FALSE; }
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; sunFirst = FALSE; }
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(ability == ABILITY_AIR_LOCK ? SPECIES_RAYQUAZA : SPECIES_GOLDUCK) { Ability(ability); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_MAGIKARP);
    } WHEN {
        if (sunFirst)
            TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { SWITCH(playerRight, 2); }
        if (!sunFirst)
            TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { SWITCH(playerRight, 1); }
    } THEN {
        EXPECT(GetWeather() & B_WEATHER_SUN);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_FLOWER_GIFT);
        EXPECT_EQ(playerLeft->species, SPECIES_CHERRIM_SUNSHINE);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression restores Rainy Castform and Water typing in the right slot")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_AIR_LOCK; }
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; }
    GIVEN {
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        PLAYER(ability == ABILITY_AIR_LOCK ? SPECIES_RAYQUAZA : SPECIES_GOLDUCK) { Ability(ability); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_MAGIKARP);
    } WHEN {
        TURN { MOVE(playerRight, MOVE_RAIN_DANCE); }
        TURN { SWITCH(playerLeft, 2); }
        TURN { SWITCH(playerLeft, 0); }
    } THEN {
        EXPECT(GetWeather() & B_WEATHER_RAIN);
        EXPECT_EQ(playerRight->types[0], TYPE_WATER);
        EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_RAINY);
        EXPECT(!gBattleStruct->forecast[B_BATTLER_2].applied);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression makes Mach Punch super effective only while Castform is Normal")
{
    bool32 leave;
    PARAMETRIZE { leave = FALSE; }
    PARAMETRIZE { leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_MAGIKARP);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { SWITCH(playerRight, 2); }
        if (leave)
            TURN { SWITCH(playerRight, 1); }
        TURN { MOVE(playerRight, MOVE_MACH_PUNCH, target: playerLeft); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MACH_PUNCH, playerRight);
        if (leave) {
            NONE_OF {
                MESSAGE("It's super effective!");
                MESSAGE("It's not very effective…");
            }
        } else {
            MESSAGE("It's super effective!");
        }
    } THEN {
        EXPECT(playerLeft->hp < playerLeft->maxHP);
        EXPECT_EQ(playerLeft->types[0], leave ? TYPE_WATER : TYPE_NORMAL);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression waits for the last simultaneous or sequential suppressor")
{
    bool32 overlap, leave;
    PARAMETRIZE { overlap = TRUE;  leave = FALSE; }
    PARAMETRIZE { overlap = TRUE;  leave = TRUE; }
    PARAMETRIZE { overlap = FALSE; leave = FALSE; }
    PARAMETRIZE { overlap = FALSE; leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
        PLAYER(SPECIES_GOLDUCK) { Ability(ABILITY_CLOUD_NINE); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_GOLDUCK) { Ability(ABILITY_CLOUD_NINE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        if (overlap) {
            TURN { SWITCH(playerRight, 2); SWITCH(opponentRight, 2); }
            TURN { SWITCH(playerRight, 1); }
            if (leave)
                TURN { SWITCH(opponentRight, 1); }
        } else {
            TURN { SWITCH(playerRight, 2); }
            TURN { SWITCH(playerRight, 3); }
            if (leave)
                TURN { SWITCH(playerRight, 1); }
        }
    } SCENE {
        MESSAGE("Cherrim transformed!");
        MESSAGE("Cherrim transformed!");
        if (leave)
            MESSAGE("Cherrim transformed!");
        NOT MESSAGE("Cherrim transformed!");
    } THEN {
        EXPECT(gBattleWeather & B_WEATHER_SUN);
        EXPECT_EQ(GetWeather(), leave ? B_WEATHER_SUN_NORMAL : B_WEATHER_NONE);
        EXPECT_EQ(playerLeft->species, leave ? SPECIES_CHERRIM_SUNSHINE : SPECIES_CHERRIM_OVERCAST);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression restores Sunshine before a failed Sunny Day, waiting and an unrelated KO")
{
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); Item(ITEM_HEAT_ROCK); }
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
        OPPONENT(SPECIES_MAGIKARP) { HP(1); }
        OPPONENT(SPECIES_MAGIKARP);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { SWITCH(playerRight, 2); }
        TURN { SWITCH(playerRight, 1); MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); }
    } SCENE {
        MESSAGE("Cherrim transformed!");
        MESSAGE("Cherrim transformed!");
        ABILITY_POPUP(playerLeft, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerLeft);
        MESSAGE("Cherrim transformed!");
        MESSAGE("But it failed!");
        NONE_OF {
            ABILITY_POPUP(playerLeft, ABILITY_FLOWER_GIFT);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerLeft);
            MESSAGE("Cherrim transformed!");
        }
    } THEN {
        EXPECT_EQ(opponentLeft->hp, 0);
        EXPECT_EQ(playerLeft->species, SPECIES_CHERRIM_SUNSHINE);
    }
}

SINGLE_BATTLE_TEST("Weather form suppression restores acquired Forecast on suppressor withdrawal, faint or ability loss")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_NONE; }
    PARAMETRIZE { move = MOVE_MEMENTO; }
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_SIMPLE_BEAM; }
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_GOLDUCK) { Ability(ABILITY_CLOUD_NINE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponent, 1); }
        if (move == MOVE_NONE)
            TURN { SWITCH(opponent, 0); }
        else if (move == MOVE_MEMENTO)
            TURN { MOVE(opponent, MOVE_MEMENTO); SEND_OUT(opponent, 0); }
        else
            TURN { MOVE(player, move); }
    } SCENE {
        MESSAGE("Castform transformed!");
        MESSAGE("Castform transformed!");
        MESSAGE("Castform transformed!");
        NOT MESSAGE("Castform transformed!");
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_FORECAST);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_FORECAST);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_FORECAST);
        EXPECT_EQ(player->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(player->types[0], TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Weather form suppression uses replacement weather and respects expiry")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponent, 1); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        } else {
            TURN { MOVE(player, MOVE_SUNNY_DAY); }
        }
        TURN { SWITCH(opponent, 0); }
    } THEN {
        EXPECT_EQ(GetWeather(), expire ? B_WEATHER_NONE : B_WEATHER_SUN_NORMAL);
        EXPECT_EQ(player->species, expire ? SPECIES_CASTFORM_NORMAL : SPECIES_CASTFORM_SUNNY);
        EXPECT_EQ(player->types[0], expire ? TYPE_NORMAL : TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("Weather form suppression respects an Umbrella acquired while sun is blocked")
{
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_GOLDUCK) { Ability(ABILITY_CLOUD_NINE); Item(ITEM_UTILITY_UMBRELLA); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { SWITCH(opponent, 1); }
        TURN { MOVE(player, MOVE_TRICK); }
        TURN { SWITCH(opponent, 0); }
    } SCENE {
        MESSAGE("Cherrim transformed!");
        MESSAGE("Cherrim transformed!");
        NOT MESSAGE("Cherrim transformed!");
    } THEN {
        EXPECT(GetWeather() & B_WEATHER_SUN);
        EXPECT_EQ(player->item, ITEM_UTILITY_UMBRELLA);
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression tracks Air Lock through Gas entry and departure with Ability Shield")
{
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); Item(ITEM_ABILITY_SHIELD); }
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); Item(ITEM_HEAT_ROCK); }
        PLAYER(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(playerRight, MOVE_SUNNY_DAY); }
        TURN { SWITCH(playerRight, 2); }
        TURN { SWITCH(opponentRight, 2); }
        TURN { SWITCH(opponentRight, 1); }
        TURN { SWITCH(playerRight, 1); }
    } SCENE {
        MESSAGE("Cherrim transformed!");
        MESSAGE("Cherrim transformed!");
        ABILITY_POPUP(opponentRight, ABILITY_NEUTRALIZING_GAS);
        MESSAGE("Cherrim transformed!");
        MESSAGE("Cherrim transformed!");
        MESSAGE("Cherrim transformed!");
        NOT MESSAGE("Cherrim transformed!");
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_FLOWER_GIFT);
        EXPECT_EQ(playerLeft->species, SPECIES_CHERRIM_SUNSHINE);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression keeps native and adapted Forecast ownership separate")
{
    bool32 leave;
    PARAMETRIZE { leave = FALSE; }
    PARAMETRIZE { leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        PLAYER(SPECIES_SALAMENCE) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_GOLDUCK) { Ability(ABILITY_CLOUD_NINE); }
    } WHEN {
        TURN { MOVE(playerRight, MOVE_SNOWSCAPE); }
        TURN { SWITCH(opponentLeft, 2); }
        if (leave)
            TURN { SWITCH(opponentLeft, 0); }
    } THEN {
        EXPECT_EQ(playerLeft->species, leave ? SPECIES_CASTFORM_SNOWY : SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(playerLeft->types[0], leave ? TYPE_ICE : TYPE_NORMAL);
        EXPECT(!gBattleStruct->forecast[B_BATTLER_0].applied);
        EXPECT_EQ(playerRight->species, SPECIES_SALAMENCE);
        EXPECT_EQ(playerRight->types[0], leave ? TYPE_ICE : TYPE_DRAGON);
        EXPECT_EQ(playerRight->types[1], TYPE_FLYING);
        EXPECT_EQ((bool32)gBattleStruct->forecast[B_BATTLER_2].applied, leave);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression restores native Forecast without recharging a spent Ice Face")
{
    enum Species species;
    bool32 spent;
    PARAMETRIZE { species = SPECIES_EISCUE_ICE; spent = TRUE; }
    PARAMETRIZE { species = SPECIES_GLACEON; spent = TRUE; }
    PARAMETRIZE { species = SPECIES_EISCUE_ICE; spent = FALSE; }
    PARAMETRIZE { species = SPECIES_GLACEON; spent = FALSE; }
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Item(ITEM_ICY_ROCK); }
        PLAYER(species) { Ability(ABILITY_ICE_FACE); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
    } WHEN {
        if (spent)
            TURN { MOVE(playerLeft, MOVE_SNOWSCAPE); }
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
        TURN { SWITCH(opponentRight, 2); }
        if (!spent)
            TURN { MOVE(playerLeft, MOVE_SNOWSCAPE); }
        TURN { SWITCH(opponentRight, 1); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_SNOWY);
        EXPECT(playerRight->volatiles.weatherAbilityDone);
        if (species == SPECIES_EISCUE_ICE)
            EXPECT_EQ(playerRight->species, spent ? SPECIES_EISCUE_NOICE : SPECIES_EISCUE_ICE);
        else
            EXPECT_EQ((bool32)gBattleStruct->partyState[B_TRAINER_PLAYER][1].iceFaceBroken, spent);
    }
}

DOUBLE_BATTLE_TEST("Weather form suppression leaves a transformed Normal Castform snapshot unchanged when rain returns")
{
    GIVEN {
        ASSUME(B_TRANSFORM_FORM_CHANGES >= GEN_5);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Moves(MOVE_CELEBRATE, MOVE_RAIN_DANCE); }
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Moves(MOVE_CELEBRATE, MOVE_TRANSFORM); }
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_RAYQUAZA) { Ability(ABILITY_AIR_LOCK); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponentRight, 2); MOVE(playerRight, MOVE_TRANSFORM, target: playerLeft); }
        TURN { SWITCH(opponentRight, 1); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_CASTFORM_RAINY);
        EXPECT(playerRight->volatiles.transformed);
        EXPECT_EQ(playerRight->ability, ABILITY_FORECAST);
        EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(playerRight->types[0], TYPE_NORMAL);
    }
}
