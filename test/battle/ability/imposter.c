#include "global.h"
#include "test/battle.h"

AI_SINGLE_BATTLE_TEST("Imposter loads the opposing sprite on entry and on a later switch with either Battle Scene setting")
{
    bool32 lead, sceneOff;
    PARAMETRIZE { lead = TRUE;  sceneOff = FALSE; }
    PARAMETRIZE { lead = FALSE; sceneOff = FALSE; }
    PARAMETRIZE { lead = TRUE;  sceneOff = TRUE; }
    PARAMETRIZE { lead = FALSE; sceneOff = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        // Use a non-link recording because link battles ignore Battle Scene.
        gBattleTestRunnerState->data.recordedBattle.battleScene = sceneOff;
        if (!lead)
            PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); Nature(NATURE_MODEST); Shiny(TRUE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        if (!lead)
            TURN { SWITCH(player, 1); }
        else
            TURN { MOVE(player, moveSlot: 0); }
    } THEN {
        FORCE_MOVE_ANIM(FALSE);
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), sceneOff);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->species, SPECIES_WOBBUFFET);
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(player->moves[0], MOVE_CELEBRATE);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_WOBBUFFET);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_0], opponent->personality);
        EXPECT_EQ(gTransformedShininess[B_BATTLER_0], B_TRANSFORM_SHINY >= GEN_4);
    }
}

DOUBLE_BATTLE_TEST("Imposter on the right leaves the unrelated left sprite untouched")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); Nature(NATURE_BRAVE); Shiny(TRUE); }
        OPPONENT(SPECIES_MAGIKARP);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); }
    } THEN {
        FORCE_MOVE_ANIM(FALSE);
        EXPECT_EQ(playerRight->species, SPECIES_WOBBUFFET);
        EXPECT_EQ(playerLeft->species, SPECIES_AUDINO);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_NONE);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_2].transformSpecies, SPECIES_WOBBUFFET);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_2], opponentLeft->personality);
        EXPECT_EQ(gTransformedShininess[B_BATTLER_2], B_TRANSFORM_SHINY >= GEN_4);
    }
}

SINGLE_BATTLE_TEST("Imposter on the opposing side animates the same target it copies")
{
    bool32 lead;
    PARAMETRIZE { lead = TRUE; }
    PARAMETRIZE { lead = FALSE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Nature(NATURE_ADAMANT); Moves(MOVE_CELEBRATE, MOVE_SCRATCH); }
        if (!lead)
            OPPONENT(SPECIES_MAGIKARP);
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
    } WHEN {
        if (!lead)
            TURN { SWITCH(opponent, 1); }
        else
            TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_IMPOSTER);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, opponent, target: player);
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM);
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_GARCHOMP);
        EXPECT_EQ(opponent->attack, player->attack);
        EXPECT_EQ(opponent->types[0], TYPE_DRAGON);
        EXPECT_EQ(opponent->types[1], TYPE_GROUND);
        EXPECT_EQ(opponent->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(opponent->moves[1], MOVE_SCRATCH);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_1].transformSpecies, SPECIES_GARCHOMP);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_1], player->personality);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_NONE);
    }
}

DOUBLE_BATTLE_TEST("Imposter after U-turn targets the diagonal opponent instead of the previous move target")
{
    GIVEN {
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(SPECIES_MAGIKARP);
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_SNORLAX) { Ability(ABILITY_THICK_FAT); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_U_TURN, target: opponentLeft); SEND_OUT(playerLeft, 2); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_U_TURN, playerLeft, target: opponentLeft);
        ABILITY_POPUP(playerLeft, ABILITY_IMPOSTER);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, playerLeft, target: opponentRight);
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
        EXPECT_EQ((u32)gBattleStruct->savedAttackerCount, 0);
        EXPECT_EQ((u32)gBattleStruct->savedTargetCount, 0);
    }
}

DOUBLE_BATTLE_TEST("Imposter preserves a manually transformed ally's sprite and palette inputs")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Moves(MOVE_CELEBRATE, MOVE_TRANSFORM); }
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); }
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); Nature(NATURE_BRAVE); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_ROUGH_SKIN); Nature(NATURE_MODEST); Shiny(TRUE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_TRANSFORM, target: opponentRight); }
        TURN { SWITCH(playerRight, 2); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, playerLeft, target: opponentRight);
        ABILITY_POPUP(playerRight, ABILITY_IMPOSTER);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, playerRight, target: opponentLeft);
    } THEN {
        FORCE_MOVE_ANIM(FALSE);
        EXPECT_NE(opponentLeft->personality, opponentRight->personality);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_2].transformSpecies, SPECIES_WOBBUFFET);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_0], opponentRight->personality);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_2], opponentLeft->personality);
        EXPECT_EQ(gTransformedShininess[B_BATTLER_0], B_TRANSFORM_SHINY >= GEN_4);
        EXPECT(!gTransformedShininess[B_BATTLER_2]);
    }
}

SINGLE_BATTLE_TEST("Imposter cannot initialize graphics against a substitute or transformed target")
{
    bool32 substitute;
    PARAMETRIZE { substitute = TRUE; }
    PARAMETRIZE { substitute = FALSE; }
    GIVEN {
        PLAYER(SPECIES_AUDINO) { Ability(ABILITY_HEALER); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_SMEARGLE) { Ability(ABILITY_OWN_TEMPO); Moves(MOVE_CELEBRATE, MOVE_TRANSFORM, MOVE_SUBSTITUTE); }
    } WHEN {
        TURN { MOVE(opponent, substitute ? MOVE_SUBSTITUTE : MOVE_TRANSFORM); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, substitute ? MOVE_SUBSTITUTE : MOVE_TRANSFORM, opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_IMPOSTER);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, player);
        }
    } THEN {
        EXPECT(!player->volatiles.transformed);
        EXPECT_EQ(player->species, SPECIES_DITTO);
        EXPECT_EQ(player->ability, ABILITY_IMPOSTER);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_NONE);
    }
}

DOUBLE_BATTLE_TEST("Imposter on the opposing right finishes before the next switch-in ability")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); Speed(20); }
        PLAYER(SPECIES_MAGIKARP) { Speed(10); }
        OPPONENT(SPECIES_POLITOED) { Ability(ABILITY_DRIZZLE); Speed(30); }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Speed(40); }
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(opponentRight, ABILITY_IMPOSTER);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, opponentRight, target: playerLeft);
        MESSAGE("The opposing Ditto transformed into Wobbuffet!");
        ABILITY_POPUP(opponentLeft, ABILITY_DRIZZLE);
    } THEN {
        EXPECT(gBattleWeather & B_WEATHER_RAIN);
        EXPECT_EQ(opponentRight->species, SPECIES_WOBBUFFET);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_3].transformSpecies, SPECIES_WOBBUFFET);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_1].transformSpecies, SPECIES_NONE);
    }
}
