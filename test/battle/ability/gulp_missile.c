#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Gulp Missile: Cramorant cannot change between Gorging and Gulping Forms")
{
    enum Species species;
    u32 hp;
    enum Move move;
    PARAMETRIZE { species = SPECIES_CRAMORANT_GULPING; hp = 240; move = MOVE_BELLY_DRUM; }
    PARAMETRIZE { species = SPECIES_CRAMORANT_GORGING; hp = 120; move = MOVE_RECOVER; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_BELLY_DRUM) == EFFECT_BELLY_DRUM);
        PLAYER(SPECIES_CRAMORANT) { HP(hp); MaxHP(250); Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); }
        TURN { MOVE(player, move); }
        TURN { MOVE(player, MOVE_SURF); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        HP_BAR(player);
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
    } THEN {
        EXPECT_EQ(player->species, species);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: If base Cramorant hits target with Surf it transforms into Gulping form if max HP is over 1/2")
{
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GULPING);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: If base Cramorant hits target with Surf it transforms into Gorging form if max HP is under 1/2")
{
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { HP(120); MaxHP(250); Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GORGING);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: If base Cramorant is under water it transforms into one of its forms")
{
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_DIVE); }
        TURN { SKIP_TURN(player); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DIVE, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DIVE, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GULPING);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: Power Herb does not prevent Cramaront from transforming")
{
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); Item(ITEM_POWER_HERB); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_DIVE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DIVE, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        MESSAGE("Cramorant became fully charged due to its Power Herb!");
        HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GULPING);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: Transformed Cramorant deal 1/4 of damage opposing mon if hit by a damaging move, Gulping also lowers defense")
{
    s16 gulpMissileDamage;

    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_GULP_MISSILE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent, captureDamage: &gulpMissileDamage);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponent);
        MESSAGE("The opposing Wobbuffet's Defense fell!");
    } THEN {
        EXPECT_EQ(gulpMissileDamage, opponent->maxHP / 4);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - 1);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: Cramorant in Gorging paralyzes the target if hit by a damaging move")
{
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { HP(120); MaxHP(250); Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_GULP_MISSILE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponent);
        STATUS_ICON(opponent, paralysis: TRUE);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: triggers even if the user is fainted by opposing mon")
{
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { HP(1); MaxHP(250); Ability(ABILITY_GULP_MISSILE); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_GULP_MISSILE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponent);
        STATUS_ICON(opponent, paralysis: TRUE);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: Transformed Cramorant Gulping lowers defense but is prevented by stat reduction preventing abilities")
{
    enum Species species;
    enum Ability ability;
    PARAMETRIZE { species = SPECIES_METAGROSS; ability = ABILITY_CLEAR_BODY; }
    PARAMETRIZE { species = SPECIES_CORVIKNIGHT; ability = ABILITY_MIRROR_ARMOR; }
    PARAMETRIZE { species = SPECIES_CHATOT; ability = ABILITY_BIG_PECKS; }
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(species) { Ability(ability); HP(9999); MaxHP(9999); } // In Gen 5 data, Surf would be enough to knock out Chatot
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_GULP_MISSILE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        ABILITY_POPUP(opponent, ability);
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponent);
    } THEN {
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: Transformed Cramorant Gulping lowers defense and still triggers other effects after")
{
    // Make sure attacker and target are correct after triggering the ability
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_INFILTRATOR; }
    PARAMETRIZE { ability = ABILITY_CLEAR_BODY; }
    GIVEN {
        ASSUME(MoveMakesContact(MOVE_SCRATCH));
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); Item(ITEM_ROCKY_HELMET); }
        OPPONENT(SPECIES_DRAGAPULT) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        HP_BAR(opponent); // Rocky Helmet
        ABILITY_POPUP(player, ABILITY_GULP_MISSILE);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        if (ability == ABILITY_INFILTRATOR) {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponent);
            MESSAGE("The opposing Dragapult's Defense fell!");
        } else {
            ABILITY_POPUP(opponent, ABILITY_CLEAR_BODY);
        }
    }
}

SINGLE_BATTLE_TEST("Gulp Missile triggered by explosion doesn't freeze the game")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CRAMORANT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SURF); MOVE(player, MOVE_EXPLOSION); }
    }
}

SINGLE_BATTLE_TEST("(Gulp Missile) Cramorant in Gorging damages an electric type without paralysing")
{
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { HP(120); MaxHP(250); Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_EELEKTROSS);
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_GULP_MISSILE);
        HP_BAR(opponent);
        NONE_OF {
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponent);
            STATUS_ICON(opponent, paralysis: TRUE);
        }
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile only changes forms for Cramorant")
{
    GIVEN {
        ASSUME(!gAbilitiesInfo[ABILITY_GULP_MISSILE].cantBeSwapped);
        ASSUME(!gAbilitiesInfo[ABILITY_LIGHTNING_ROD].cantBeSwapped);
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_PIKACHU) { Ability(ABILITY_LIGHTNING_ROD); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SKILL_SWAP); }
        TURN { MOVE(opponent, MOVE_SURF); MOVE(player, MOVE_SURF); }
    } SCENE {
        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, opponent);
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CRAMORANT);
        EXPECT_EQ(opponent->species, SPECIES_PIKACHU);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: If Cramorant loses Gulp Missile, it cannot spit out its prey")
{
    GIVEN {
        ASSUME(!gAbilitiesInfo[ABILITY_GULP_MISSILE].cantBeSwapped);
        ASSUME(!gAbilitiesInfo[ABILITY_LIGHTNING_ROD].cantBeSwapped);
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); }
        OPPONENT(SPECIES_PIKACHU) { Ability(ABILITY_LIGHTNING_ROD); }
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); MOVE(opponent, MOVE_SKILL_SWAP); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SURF, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SKILL_SWAP, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            HP_BAR(opponent);
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GULPING);
        EXPECT_EQ(opponent->species, SPECIES_PIKACHU);
    }
}

// Recorded link battles ignore the scene option. Trainer battles exercise both paths.
AI_SINGLE_BATTLE_TEST("Gulp Missile: Surf loads at impact in either scene, including odd HP boundaries")
{
    bool32 off;
    u32 hp, maximum;
    enum Species expected;
    for (u32 i = 0; i < 2; i++)
    {
        PARAMETRIZE { off = i; hp = 101; maximum = 200; expected = SPECIES_CRAMORANT_GULPING; }
        PARAMETRIZE { off = i; hp = 100; maximum = 200; expected = SPECIES_CRAMORANT_GORGING; }
        PARAMETRIZE { off = i; hp = 100; maximum = 201; expected = SPECIES_CRAMORANT_GORGING; }
        PARAMETRIZE { off = i; hp = 101; maximum = 201; expected = SPECIES_CRAMORANT_GULPING; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CRAMORANT) { HP(hp); MaxHP(maximum); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_LT(opponent->hp, 800);
        EXPECT_EQ(player->species, expected);
    }
}

AI_SINGLE_BATTLE_TEST("Gulp Missile: failed Surf cannot load through Protect or incidental waits in either scene")
{
    bool32 off, miss;
    enum Species foe;
    enum Ability ability;
    enum Move action;
    for (u32 i = 0; i < 2; i++)
    {
        PARAMETRIZE { off = i; miss = FALSE; foe = SPECIES_WOBBUFFET; ability = ABILITY_SHADOW_TAG; action = MOVE_PROTECT; }
        PARAMETRIZE { off = i; miss = TRUE; foe = SPECIES_WOBBUFFET; ability = ABILITY_SHADOW_TAG; action = MOVE_CELEBRATE; }
        PARAMETRIZE { off = i; miss = FALSE; foe = SPECIES_VAPOREON; ability = ABILITY_WATER_ABSORB; action = MOVE_CELEBRATE; }
        PARAMETRIZE { off = i; miss = FALSE; foe = SPECIES_GASTRODON; ability = ABILITY_STORM_DRAIN; action = MOVE_CELEBRATE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CRAMORANT);
        OPPONENT(foe) { Ability(ability); Moves(action); HP(800); MaxHP(800); if (miss) Item(ITEM_BRIGHT_POWDER); }
    } WHEN {
        TURN { MOVE(player, MOVE_SURF, hit: !miss); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponent->hp, 800);
        EXPECT_EQ(player->species, SPECIES_CRAMORANT);
    }
}

AI_SINGLE_BATTLE_TEST("Gulp Missile: Surf hitting Substitute loads without damaging the holder in either scene")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CRAMORANT) { HP(101); MaxHP(200); Speed(250); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Speed(100); Moves(MOVE_SUBSTITUTE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_SURF); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponent->hp, 600);
        EXPECT_EQ((u32)opponent->volatiles.substituteHP, 59);
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GULPING);
    }
}

AI_DOUBLE_BATTLE_TEST("Gulp Missile: spread Surf loads once even if the only successful impact is allied")
{
    bool32 off, absorb;
    for (u32 i = 0; i < 2; i++)
    {
        PARAMETRIZE { off = i; absorb = TRUE; }
        PARAMETRIZE { off = i; absorb = FALSE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CRAMORANT) { HP(100); MaxHP(200); Speed(250); }
        PLAYER(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Speed(200); }
        OPPONENT(SPECIES_VAPOREON) { HP(800); MaxHP(800); Speed(100); Ability(ABILITY_WATER_ABSORB); Moves(MOVE_CELEBRATE); }
        OPPONENT(absorb ? SPECIES_VAPOREON : SPECIES_WOBBUFFET) {
            HP(800); MaxHP(800); Speed(80); Ability(absorb ? ABILITY_WATER_ABSORB : ABILITY_SHADOW_TAG); Moves(MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SURF); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, playerLeft);
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, playerLeft);
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponentLeft->hp, 800);
        EXPECT_EQ(opponentRight->hp, absorb ? 800 : 695);
        EXPECT_EQ(playerRight->hp, 695);
        EXPECT_EQ(playerLeft->species, SPECIES_CRAMORANT_GORGING);
    }
}

AI_SINGLE_BATTLE_TEST("Gulp Missile: Dive loads on charge even against immunity or protected Power Herb in either scene")
{
    bool32 off, herb, immune;
    for (u32 i = 0; i < 2; i++)
    {
        PARAMETRIZE { off = i; herb = FALSE; immune = TRUE; }
        PARAMETRIZE { off = i; herb = TRUE; immune = FALSE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CRAMORANT) { HP(100); MaxHP(200); if (herb) Item(ITEM_POWER_HERB); }
        OPPONENT(immune ? SPECIES_VAPOREON : SPECIES_WOBBUFFET) {
            HP(800); MaxHP(800); Ability(immune ? ABILITY_WATER_ABSORB : ABILITY_SHADOW_TAG);
            Moves(immune ? MOVE_CELEBRATE : MOVE_PROTECT);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_DIVE); }
        if (!herb) TURN { SKIP_TURN(player); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->item, ITEM_NONE);
        EXPECT_EQ(opponent->hp, 800);
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GORGING);
    }
}

AI_SINGLE_BATTLE_TEST("Gulp Missile: Surf discharges a diving Cramorant before its strike and Dive cannot reload")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CRAMORANT) { HP(800); MaxHP(800); Speed(250); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Speed(100); Moves(MOVE_SURF); }
    } WHEN {
        TURN { MOVE(player, MOVE_DIVE); }
        TURN { SKIP_TURN(player); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_GULP_MISSILE);
        NOT ABILITY_POPUP(player, ABILITY_GULP_MISSILE);
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_LT(player->hp, 800);
        EXPECT_LT(opponent->hp, 600);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - 1);
        EXPECT_EQ(player->species, SPECIES_CRAMORANT);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: converted Surf and Dive never load a payload")
{
    enum Move move;
    bool32 max;
    PARAMETRIZE { move = MOVE_SURF; max = TRUE; }
    PARAMETRIZE { move = MOVE_DIVE; max = TRUE; }
    PARAMETRIZE { move = MOVE_SURF; max = FALSE; }
    PARAMETRIZE { move = MOVE_DIVE; max = FALSE; }
    GIVEN {
        PLAYER(SPECIES_CRAMORANT) { Item(max ? ITEM_NONE : ITEM_WATERIUM_Z); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, move, gimmick: max ? GIMMICK_DYNAMAX : GIMMICK_Z_MOVE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, max ? MOVE_MAX_GEYSER : MOVE_HYDRO_VORTEX, player);
    } THEN {
        EXPECT_LT(opponent->hp, 800);
        EXPECT_EQ(player->species, SPECIES_CRAMORANT);
    }
}

AI_SINGLE_BATTLE_TEST("Gulp Missile: lethal Scratch fires Pikachu and Explosion safely clears both battlers")
{
    bool32 off, explode;
    for (u32 i = 0; i < 2; i++)
    {
        PARAMETRIZE { off = i; explode = FALSE; }
        PARAMETRIZE { off = i; explode = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CRAMORANT) { HP(1); MaxHP(200); Speed(250); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Speed(100); Moves(explode ? MOVE_EXPLOSION : MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->hp, 0);
        EXPECT_EQ(player->species, SPECIES_CRAMORANT);
        EXPECT_EQ(opponent->hp, explode ? 0 : 459);
        EXPECT_EQ(opponent->status1, explode ? 0 : STATUS1_PARALYSIS);
    }
}

AI_SINGLE_BATTLE_TEST("Gulp Missile: ability loss keeps prey dormant and regain enables discharge")
{
    bool32 regain;
    PARAMETRIZE { regain = FALSE; }
    PARAMETRIZE { regain = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CRAMORANT_GULPING) { HP(101); MaxHP(200); Speed(250); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Speed(100); Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        if (regain) TURN { MOVE(player, MOVE_SKILL_SWAP); }
    } THEN {
        EXPECT_EQ(player->ability, regain ? ABILITY_GULP_MISSILE : ABILITY_SHADOW_TAG);
        EXPECT_EQ(player->species, regain ? SPECIES_CRAMORANT : SPECIES_CRAMORANT_GULPING);
        EXPECT_EQ(opponent->hp, regain ? 600 : 800);
        EXPECT_EQ(opponent->statStages[STAT_DEF], DEFAULT_STAT_STAGE - regain);
    }
}

SINGLE_BATTLE_TEST("Gulp Missile: loaded Cramorant retains prey through Surf but returns empty after withdrawal")
{
    GIVEN {
        PLAYER(SPECIES_CRAMORANT_GULPING) { HP(50); MaxHP(200); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_TELEPATHY); HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_INSTANT, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CRAMORANT);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_CRAMORANT);
    }
}

AI_SINGLE_BATTLE_TEST("Gulp Missile: Transform and Imposter cannot load through copied Surf")
{
    bool32 imposter;
    PARAMETRIZE { imposter = FALSE; }
    PARAMETRIZE { imposter = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { HP(200); MaxHP(200); Moves(MOVE_SURF, MOVE_TRANSFORM); Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); }
        OPPONENT(SPECIES_CRAMORANT) { Level(5); HP(800); MaxHP(800); Moves(MOVE_SURF); }
    } WHEN {
        if (!imposter) TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, MOVE_SURF); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->ability, ABILITY_GULP_MISSILE);
        EXPECT_EQ(player->species, SPECIES_CRAMORANT);
        EXPECT_LT(opponent->hp, 800);
    }
}
