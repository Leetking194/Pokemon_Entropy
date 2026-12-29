#include "global.h"
#include "test/battle.h"
#include "battle_gimmick.h"
#include "battle_util.h"
#include "battle_gfx_sfx_util.h"
#include "palette.h"
#include "constants/battle_anim.h"
#include "constants/rgb.h"

// ============= DYNAMAX AND MAX MOVE INTERACTIONS ===================
SINGLE_BATTLE_TEST("Dynamax: Dynamax increases HP and max HP by 1.5x", u16 hp)
{
    u32 dynamax;
    PARAMETRIZE { dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: dynamax); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        if (dynamax) {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
            MESSAGE("Wobbuffet used Max Strike!");
        }
        MESSAGE("The opposing Wobbuffet used Celebrate!");
    } THEN {
        results[i].hp = player->hp;
    } FINALLY {
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.5), results[1].hp);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamax Level increases HP and max HP multipliers by 0.05 for each level", u16 hp)
{
    u32 dynamax, level;
    PARAMETRIZE { dynamax = GIMMICK_NONE; level = 0; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 0; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 1; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 2; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 3; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 4; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 5; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 6; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 7; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 8; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 9; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; level = 10; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { DynamaxLevel(level); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: dynamax); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        if (dynamax) {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
            MESSAGE("Wobbuffet used Max Strike!");
        }
        MESSAGE("The opposing Wobbuffet used Celebrate!");
    } THEN {
        results[i].hp = player->hp;
    } FINALLY {
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.5), results[1].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.55), results[2].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.6), results[3].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.65), results[4].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.7), results[5].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.75), results[6].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.8), results[7].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.85), results[8].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.9), results[9].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(1.95), results[10].hp);
        EXPECT_MUL_EQ(results[0].hp, Q_4_12(2.0), results[11].hp);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamax expires when fainted")
{
    u32 dynamax;
    PARAMETRIZE { dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: dynamax); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        if (dynamax)
            MESSAGE("Wobbuffet used Max Strike!");
        else
            MESSAGE("Wobbuffet used Scratch!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player);
        if (dynamax) // Expect to have visual reversion when fainting.
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Wobbuffet fainted!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamax expires after three turns", u16 hp)
{
    u32 dynamax;
    PARAMETRIZE { dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: dynamax); }   // 1st max move
        TURN { MOVE(player, MOVE_SCRATCH); }                     // 2nd max move
        TURN { MOVE(player, MOVE_SCRATCH); }                     // 3rd max move
    } SCENE {
        int j;
        for (j = 0; j < DYNAMAX_TURNS_COUNT; ++j) {
            if (dynamax)
                MESSAGE("Wobbuffet used Max Strike!");
            else
                MESSAGE("Wobbuffet used Scratch!");
            MESSAGE("The opposing Wobbuffet used Celebrate!");
        }
        if (dynamax) // Expect to have visual reversion at the end.
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        results[i].hp = player->hp;
    } FINALLY {
        EXPECT_EQ(results[0].hp, results[1].hp);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamax expires after three turns and correctly converts HP according to Dynamax Level")
{
    u32 dynamaxLevel, dynamax;
    u16 capturedHP, finalHP;
    s16 capturedDamage;
    PARAMETRIZE { dynamaxLevel = 0; dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamaxLevel = 0; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 1; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 2; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 3; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 4; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 5; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 6; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 7; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 8; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 9; dynamax = GIMMICK_DYNAMAX; }
    PARAMETRIZE { dynamaxLevel = 10; dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { DynamaxLevel(dynamaxLevel); HP(200); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: dynamax); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH, WITH_RNG(RNG_DAMAGE_MODIFIER, 24)); }
        TURN {}
    } SCENE {
        if (dynamax)
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        if (dynamax)
            HP_BAR(player, captureHP: &capturedHP);
        else
            HP_BAR(player, captureDamage: &capturedDamage);
        if (dynamax)
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        finalHP = player->hp;
        if (dynamax)
            EXPECT_MUL_EQ(finalHP, GetDynamaxLevelHPMultiplier(dynamaxLevel, FALSE), capturedHP);
        EXPECT_LE(finalHP, 200);
        EXPECT_GE(finalHP, 200 - capturedDamage);
    }
}

// Visual test to make sure Zoroark appears as Wobbuffet/Zigzagoon until illusion breaks
SINGLE_BATTLE_TEST("Dynamax: Illusion doesn't break upon Dynamaxing when illusioned")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_WOBBUFFET; }
    PARAMETRIZE { species = SPECIES_ZIGZAGOON; }
    GIVEN {
        PLAYER(SPECIES_ZOROARK);
        PLAYER(species);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ILLUSION_OFF, player);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon cannot be flinched")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_FAKE_OUT) == EFFECT_FIRST_TURN_ONLY);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_FAKE_OUT); MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Fake Out!");
        NONE_OF { MESSAGE("Wobbuffet flinched and couldn't move!"); }
        MESSAGE("Wobbuffet used Max Strike!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon cannot be hit by weight-based moves")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_HEAVY_SLAM) == EFFECT_HEAT_CRASH);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_HEAVY_SLAM); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Heavy Slam!");
        MESSAGE("The move was blocked by the power of Dynamax!");
        NONE_OF { HP_BAR(player); }
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon cannot be hit by OHKO moves")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_FISSURE) == EFFECT_OHKO);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_MACHAMP) { Ability(ABILITY_NO_GUARD); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_FISSURE); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Machamp used Fissure!");
        MESSAGE("It doesn't affect Wobbuffet…");
        NONE_OF { HP_BAR(player); }
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are affected by Grudge")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_GRUDGE); MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Grudge!");
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("Wobbuffet lost all of Scratch's PP due to the grudge!");
        MESSAGE("The opposing Wobbuffet fainted!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are not affected by phazing moves, but still take damage")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_DRAGON_TAIL) == EFFECT_HIT_SWITCH_TARGET);
        ASSUME(GetMoveEffect(MOVE_WHIRLWIND) == EFFECT_ROAR);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_DRAGON_TAIL); MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(opponent, MOVE_WHIRLWIND); MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Dragon Tail!");
        HP_BAR(player);
        MESSAGE("The move was blocked by the power of Dynamax!");
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Whirlwind!");
        MESSAGE("The move was blocked by the power of Dynamax!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are not affected by phazing moves but no block message is printed if they faint")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_DRAGON_TAIL) == EFFECT_HIT_SWITCH_TARGET);
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_DRAGON_TAIL); MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); SEND_OUT(player, 1); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Dragon Tail!");
        HP_BAR(player);
        MESSAGE("Wobbuffet fainted!");
        NOT MESSAGE("The move was blocked by the power of Dynamax!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon can be switched out by Eject Button")
{
    GIVEN {
        ASSUME(gItemsInfo[ITEM_EJECT_BUTTON].holdEffect == HOLD_EFFECT_EJECT_BUTTON);
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_EJECT_BUTTON); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Scratch!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_EFFECT, player);
        MESSAGE("Wobbuffet is switched out with the Eject Button!");
    } THEN {
        EXPECT_EQ(opponent->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon cannot have their ability swapped to another Pokemon's")
{
    GIVEN {
        PLAYER(SPECIES_MILTANK) { Ability(ABILITY_SCRAPPY); }
        OPPONENT(SPECIES_RUNERIGUS) { Ability(ABILITY_WANDERING_SPIRIT); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SKILL_SWAP); }
    } SCENE {
        MESSAGE("Miltank used Max Strike!");
        MESSAGE("The opposing Runerigus used Skill Swap!");
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_SCRAPPY);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon can have their ability changed or suppressed")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_SHADOW_TAG); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SIMPLE_BEAM); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Simple Beam!");
        MESSAGE("Wobbuffet acquired Simple!");
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_SIMPLE);
    }
}

// Max Moves don't make contact, so Cursed Body doesn't need to be tested, but it is coded for.
SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon's Max Moves cannot be disabled")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_DISABLE); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Disable!");
        MESSAGE("But it failed!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon can have base moves disabled on their first turn")
{
    GIVEN {
        ASSUME(B_DISABLE_TURNS >= GEN_5);
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_CELEBRATE); MOVE(player, MOVE_SCRATCH); }
        TURN { MOVE(opponent, MOVE_DISABLE); MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        TURN {}
        TURN {}
        TURN { MOVE(player, MOVE_SCRATCH, allowed: FALSE); MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        MESSAGE("Wobbuffet used Scratch!");
        MESSAGE("The opposing Wobbuffet used Disable!");
        MESSAGE("Wobbuffet's Scratch was disabled!");
        MESSAGE("Wobbuffet used Max Strike!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are immune to Torment")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_TORMENT); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Torment!");
        MESSAGE("But it failed!");
    }
}

// This is true for all item-removing moves.
SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are not immune to Knock Off")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_POTION); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_KNOCK_OFF); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Knock Off!");
        MESSAGE("The opposing Wobbuffet knocked off Wobbuffet's Potion!");
    } THEN {
        EXPECT_EQ(player->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon lose their substitutes")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Wobbuffet used Substitute!");
        MESSAGE("Wobbuffet put in a substitute!");
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet used Scratch!");
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon lose their Minimized status")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_MINIMIZE) == EFFECT_MINIMIZE);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_MINIMIZE); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MINIMIZE, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_STRIKE, player);
    } THEN {
        EXPECT(!player->volatiles.minimize);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon that changes forms does not gain HP")
{
    u16 capturedHP, finalHP;
    GIVEN {
        WITH_CONFIG(B_BATTLE_BOND, GEN_8);
        PLAYER(SPECIES_GRENINJA_BATTLE_BOND) { Ability(ABILITY_BATTLE_BOND); HP(100); Speed(100); }
        OPPONENT(SPECIES_CATERPIE) { HP(1); Speed(1000); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(10); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); SEND_OUT(opponent, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
        HP_BAR(player, captureHP: &capturedHP);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_STRIKE, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        finalHP = player->hp;
        EXPECT_EQ(capturedHP, finalHP);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon that changes forms does not gain HP unless the new form gains Max HP")
{
    u32 hp = 1, maxHP = 200;
    enum Species species;
    PARAMETRIZE { species = SPECIES_ZYGARDE_10_POWER_CONSTRUCT; }
    PARAMETRIZE { species = SPECIES_ZYGARDE_50_POWER_CONSTRUCT; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_POWER_CONSTRUCT); HP(hp); MaxHP(maxHP); DynamaxLevel(0); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_STRIKE, player);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_POWER_CONSTRUCT, player);
    } THEN {
        EXPECT_MUL_EQ(maxHP - hp, GetDynamaxLevelHPMultiplier(0, FALSE), player->maxHP - player->hp);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Moves deal 1/4 damage through protect", s16 damage)
{
    bool32 protected;
    PARAMETRIZE { protected = TRUE; }
    PARAMETRIZE { protected = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (protected)
            TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_PROTECT); }
        else
            TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(4), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Moves don't bypass Max Guard")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_PROTECT, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        NONE_OF { HP_BAR(opponent); }
    }
}

DOUBLE_BATTLE_TEST("Dynamax: Feint bypasses Max Guard but doesn't break it")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_PROTECT, gimmick: GIMMICK_DYNAMAX);
               MOVE(opponentLeft, MOVE_FEINT, target: playerLeft);
               MOVE(opponentRight, MOVE_SCRATCH, target: playerLeft);
        }
    } SCENE {
        MESSAGE("Wobbuffet used Max Guard!");
        MESSAGE("The opposing Wobbuffet used Feint!");
        HP_BAR(playerLeft);
        MESSAGE("The opposing Wynaut used Scratch!");
        NONE_OF { HP_BAR(playerLeft); }
    }
}

DOUBLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are immune to Instruct")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX, target: opponentLeft);
               MOVE(playerRight, MOVE_INSTRUCT, target: playerLeft);
        }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("Wynaut used Instruct!");
        MESSAGE("But it failed!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are immune to Encore")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) {Moves(MOVE_SCRATCH, MOVE_PROTECT);}
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_ENCORE); }
        TURN { MOVE(player, MOVE_PROTECT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_STRIKE, player);
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_ENCORE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GUARD, player);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are not affected by Encore effect started before they Dynamaxed")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) {Moves(MOVE_SCRATCH, MOVE_PROTECT);}
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_ENCORE); }
        TURN { MOVE(player, MOVE_PROTECT, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ENCORE, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GUARD, player);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon are not affected by Choice items", s16 damage)
{
    enum Item item;
    PARAMETRIZE { item = ITEM_CHOICE_BAND; }
    PARAMETRIZE { item = ITEM_NONE; }
    GIVEN {
        ASSUME(gItemsInfo[ITEM_CHOICE_BAND].holdEffect == HOLD_EFFECT_CHOICE_BAND);
        PLAYER(SPECIES_WOBBUFFET) { Item(item); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(player, MOVE_ARM_THRUST); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        HP_BAR(opponent, captureDamage: &results[i].damage);
        MESSAGE("Wobbuffet used Max Knuckle!");
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamaxed Pokemon cannot use Max Guard while holding Assault Vest")
{
    GIVEN {
        ASSUME(gItemsInfo[ITEM_ASSAULT_VEST].holdEffect == HOLD_EFFECT_ASSAULT_VEST);
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_ASSAULT_VEST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(player, MOVE_PROTECT, allowed: FALSE); MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("Wobbuffet used Max Strike!");
    }
}

// Almost anything that calculates damage based on HP has been changed to non-Dynamax HP.
// This includes Leftovers, Life Orb, Heal Pulse, Rocky Helmet, Sandstorm, etc. etc.
// There are some redundant cases (i.e Substitute) that can never be used by a Dynamaxed Pokémon.
// Anything that is conditional based off max HP still uses gBattleMons[battler].maxHP.
// Below are some tests, but very far from all encompassing:

SINGLE_BATTLE_TEST("Dynamax: Endeavor uses a Pokemon's non-Dynamax HP", s16 damage)
{
    u32 dynamax;
    PARAMETRIZE { dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_ENDEAVOR) == EFFECT_ENDEAVOR);
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_ENDEAVOR); MOVE(player, MOVE_SCRATCH, gimmick: dynamax); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Endeavor!");
        HP_BAR(player, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Super Fang uses a Pokemon's non-Dynamax HP", s16 damage)
{
    u32 dynamax;
    PARAMETRIZE { dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_SUPER_FANG) == EFFECT_FIXED_PERCENT_DAMAGE);
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUPER_FANG); MOVE(player, MOVE_SCRATCH, gimmick: dynamax); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Super Fang!");
        HP_BAR(player, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Pain Split uses a Pokemon's non-Dynamax HP", s16 damage)
{
    u32 dynamax;
    PARAMETRIZE { dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_PAIN_SPLIT) == EFFECT_PAIN_SPLIT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_PAIN_SPLIT); MOVE(player, MOVE_SCRATCH, gimmick: dynamax); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Pain Split!");
        HP_BAR(player, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Sitrus Berries heal based on a Pokemon's non-Dynamax HP", s16 damage)
{
    u32 dynamax;
    PARAMETRIZE { dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        ASSUME(I_SITRUS_BERRY_HEAL >= GEN_4);
        ASSUME(gItemsInfo[ITEM_SITRUS_BERRY].holdEffect == HOLD_EFFECT_RESTORE_PCT_HP);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_SITRUS_BERRY); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_FLING); MOVE(player, MOVE_SCRATCH, gimmick: dynamax); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HELD_ITEM_BERRY, player);
        HP_BAR(player, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Heal Pulse heals based on a Pokemon's non-Dynamax HP", s16 damage)
{
    u32 dynamax;
    PARAMETRIZE { dynamax = GIMMICK_NONE; }
    PARAMETRIZE { dynamax = GIMMICK_DYNAMAX; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_HEAL_PULSE) == EFFECT_HEAL_PULSE);
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(100); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_HEAL_PULSE); MOVE(player, MOVE_SCRATCH, gimmick: dynamax); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Heal Pulse!");
        HP_BAR(player, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

// ============= MAX MOVE EFFECTS ==========================================
SINGLE_BATTLE_TEST("Dynamax: Max Strike lowers single opponent's speed")
{
    GIVEN {
        // Fails?: ASSUME(GetMaxMove(B_POSITION_PLAYER_LEFT, MOVE_SCRATCH) == MOVE_MAX_STRIKE);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_STRIKE, onSide: TRUE, speed: -1);
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(80); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        // turn 1
        MESSAGE("The opposing Wobbuffet used Scratch!");
        MESSAGE("Wobbuffet used Max Strike!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponent);
        MESSAGE("The opposing Wobbuffet's Speed fell!");
        // turn 2
        MESSAGE("Wobbuffet used Max Strike!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponent);
        MESSAGE("The opposing Wobbuffet's Speed fell!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, opponent);
    }
}

// This test should apply to all stat-lowering Max Moves, including G-Max Foam Burst and G-Max Tartness.
DOUBLE_BATTLE_TEST("Dynamax: Max Strike lowers both opponents' speed")
{
    GIVEN {
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_STRIKE, onSide: TRUE, speed: -1);
        PLAYER(SPECIES_WOBBUFFET) { Speed(80); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(79); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(99); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); \
               MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft); \
               MOVE(opponentRight, MOVE_SCRATCH, target: playerLeft); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); \
               MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft); \
               MOVE(opponentRight, MOVE_SCRATCH, target: playerLeft); }
    } SCENE {
        // turn 1
        MESSAGE("The opposing Wobbuffet used Scratch!");
        MESSAGE("The opposing Wobbuffet used Scratch!");
        MESSAGE("Wobbuffet used Max Strike!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponentLeft);
        MESSAGE("The opposing Wobbuffet's Speed fell!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponentRight);
        MESSAGE("The opposing Wobbuffet's Speed fell!");
        // turn 2
        MESSAGE("Wobbuffet used Max Strike!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponentLeft);
        MESSAGE("The opposing Wobbuffet's Speed fell!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponentRight);
        MESSAGE("The opposing Wobbuffet's Speed fell!");
        MESSAGE("The opposing Wobbuffet used Scratch!");
        MESSAGE("The opposing Wobbuffet used Scratch!");
    }
}

// This test should apply to all stat-boosting Max Moves, too.
DOUBLE_BATTLE_TEST("Dynamax: Max Knuckle raises both allies' attack")
{
    s16 damage[4];
    GIVEN {
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_KNUCKLE, self: TRUE, onSide: TRUE, attack: 1);
        ASSUME(GetMoveCategory(MOVE_CLOSE_COMBAT) == DAMAGE_CATEGORY_PHYSICAL);
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CLOSE_COMBAT, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); \
               MOVE(playerRight, MOVE_SCRATCH, target: opponentRight); }
        TURN { MOVE(playerLeft, MOVE_CLOSE_COMBAT, target: opponentLeft); \
               MOVE(playerRight, MOVE_SCRATCH, target: opponentRight); }
    } SCENE {
        // turn 1
        MESSAGE("Wobbuffet used Max Knuckle!");
        HP_BAR(opponentLeft, captureDamage: &damage[0]);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, playerLeft);
        MESSAGE("Wobbuffet's Attack rose!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, playerRight);
        MESSAGE("Wynaut's Attack rose!");
        MESSAGE("Wynaut used Scratch!");
        HP_BAR(opponentRight, captureDamage: &damage[1]);
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        MESSAGE("The opposing Wynaut used Celebrate!");
        // turn 2
        MESSAGE("Wobbuffet used Max Knuckle!");
        HP_BAR(opponentLeft, captureDamage: &damage[2]);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, playerLeft);
        MESSAGE("Wobbuffet's Attack rose!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, playerRight);
        MESSAGE("Wynaut's Attack rose!");
        MESSAGE("Wynaut used Scratch!");
        HP_BAR(opponentRight, captureDamage: &damage[3]);
    } THEN {
        EXPECT_GT(damage[2], damage[0]);
        EXPECT_GT(damage[3], damage[1]);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Flare sets up sunlight")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_MAX_FLARE, MOVE_EFFECT_SUN));
        OPPONENT(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Flare!");
        MESSAGE("The sunlight turned harsh!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_SUN_CONTINUES);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Geyser sets up heavy rain")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_MAX_GEYSER, MOVE_EFFECT_RAIN));
        OPPONENT(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Geyser!");
        MESSAGE("It started to rain!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_RAIN_CONTINUES);
    }
}

#if B_PREFERRED_ICE_WEATHER == B_ICE_WEATHER_SNOW
SINGLE_BATTLE_TEST("Dynamax: Max Hailstorm sets up snow")
#else
SINGLE_BATTLE_TEST("Dynamax: Max Hailstorm sets up hail")
#endif
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_MAX_HAILSTORM, MOVE_EFFECT_HAIL));
        OPPONENT(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_POWDER_SNOW, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Hailstorm!");
#if B_PREFERRED_ICE_WEATHER == B_ICE_WEATHER_SNOW
        MESSAGE("It started to snow!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_SNOW_CONTINUES);
#else
        MESSAGE("It started to hail!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_HAIL_CONTINUES);
#endif
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Rockfall sets up a sandstorm")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_MAX_ROCKFALL, MOVE_EFFECT_SANDSTORM));
        OPPONENT(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_ROCK_THROW, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Rockfall!");
        MESSAGE("A sandstorm kicked up!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_SANDSTORM_CONTINUES);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Overgrowth sets up Grassy Terrain")
{
    s32 maxHP = 490; // Because of recalculated stats upon Dynamaxing
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_MAX_OVERGROWTH, MOVE_EFFECT_GRASSY_TERRAIN));
        ASSUME(GetSpeciesBaseHP(SPECIES_WOBBUFFET) == 190);
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(maxHP); HP(maxHP / 2); }
        PLAYER(SPECIES_WOBBUFFET) { MaxHP(maxHP); HP(maxHP / 2); }
    } WHEN {
        TURN { MOVE(player, MOVE_VINE_WHIP, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_VINE_WHIP); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Overgrowth!");
        MESSAGE("Grass grew to cover the battlefield!");
        MESSAGE("Wobbuffet is healed by the grassy terrain!");
        HP_BAR(player, damage: -maxHP/16);
        MESSAGE("The opposing Wobbuffet is healed by the grassy terrain!");
        HP_BAR(opponent, damage: -maxHP/16);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Mindstorm sets up Psychic Terrain")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_MAX_MINDSTORM, MOVE_EFFECT_PSYCHIC_TERRAIN));
        OPPONENT(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_EXTREME_SPEED); MOVE(player, MOVE_PSYCHIC, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(opponent, MOVE_EXTREME_SPEED); MOVE(player, MOVE_PSYCHIC); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Extreme Speed!");
        MESSAGE("Wobbuffet used Max Mindstorm!");
        MESSAGE("Wobbuffet is protected by the Psychic Terrain!");
        MESSAGE("Wobbuffet used Max Mindstorm!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Lightning sets up Electric Terrain")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_MAX_LIGHTNING, MOVE_EFFECT_ELECTRIC_TERRAIN));
        OPPONENT(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_THUNDERBOLT, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SPORE); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Lightning!");
        MESSAGE("The opposing Wobbuffet used Spore!");
        MESSAGE("Wobbuffet surrounds itself with electrified terrain!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Starfall sets up Misty Terrain")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_MAX_STARFALL, MOVE_EFFECT_MISTY_TERRAIN));
        OPPONENT(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_MOONBLAST, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_TOXIC); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Starfall!");
        MESSAGE("The opposing Wobbuffet used Toxic!");
        MESSAGE("Wobbuffet surrounds itself with a protective mist!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: G-Max Stonesurge sets up Stealth Rocks")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_G_MAX_STONESURGE, MOVE_EFFECT_STEALTH_ROCK));
        PLAYER(SPECIES_DREDNAW) { GigantamaxFactor(TRUE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_LIQUIDATION, gimmick: GIMMICK_DYNAMAX); }
        TURN { SWITCH(opponent, 1); }
    } SCENE {
        // turn 1
        MESSAGE("Drednaw used G-Max Stonesurge!");
        MESSAGE("Pointed stones float in the air on the opposing side!");
        // turn 2
        MESSAGE("Pointed stones dug into the opposing Wobbuffet!");
    }
}

// The test below also tests that sharp steel does type-based damage and can be Defogged away.
SINGLE_BATTLE_TEST("Dynamax: G-Max Steelsurge sets up sharp steel")
{
    GIVEN {
        WITH_CONFIG(B_DEFOG_EFFECT_CLEARING, GEN_6);
        ASSUME(MoveHasAdditionalEffect(MOVE_G_MAX_STEELSURGE, MOVE_EFFECT_STEELSURGE));
        PLAYER(SPECIES_COPPERAJAH) { GigantamaxFactor(TRUE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_HATTERENE);
    } WHEN {
        TURN { MOVE(player, MOVE_IRON_HEAD, gimmick: GIMMICK_DYNAMAX); }
        TURN { SWITCH(opponent, 1); }
        TURN {} // wait out Dynamax
        TURN { MOVE(opponent, MOVE_DEFOG); }
    } SCENE {
        // turn 1
        MESSAGE("Copperajah used G-Max Steelsurge!");
        MESSAGE("Sharp-pointed pieces of steel started floating around the opposing Pokémon!");
        // turn 2
        MESSAGE("2 sent out Hatterene!");
        MESSAGE("The sharp steel bit into the opposing Hatterene!");
        // turn 4
        MESSAGE("The opposing Hatterene used Defog!");
        MESSAGE("The pieces of steel surrounding the opposing Pokémon disappeared!");
    } THEN {
        EXPECT_MUL_EQ(opponent->maxHP, Q_4_12(0.75), opponent->hp);
    }
}

// The test below should apply to G-Max Fireball and G-Max Drum Solo, too.
SINGLE_BATTLE_TEST("Dynamax: G-Max Hydrosnipe has fixed power and ignores abilities", s16 damage)
{
    enum Move move;
    PARAMETRIZE { move = MOVE_WATER_GUN; }
    PARAMETRIZE { move = MOVE_HYDRO_CANNON; }
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_G_MAX_HYDROSNIPE, MOVE_EFFECT_FIXED_POWER));
        PLAYER(SPECIES_INTELEON) { GigantamaxFactor(TRUE); }
        OPPONENT(SPECIES_ARCTOVISH) { Ability(ABILITY_WATER_ABSORB); }
    } WHEN {
        TURN { MOVE(player, move, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Inteleon used G-Max Hydrosnipe!");
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Volt Crash paralyzes both opponents")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_VOLT_CRASH, MOVE_EFFECT_PARALYSIS));
        PLAYER(SPECIES_PIKACHU) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_PICHU);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_THUNDERBOLT, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Pikachu used G-Max Volt Crash!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_G_MAX_VOLT_CRASH, playerLeft);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponentLeft);
        MESSAGE("The opposing Wobbuffet is paralyzed, so it may be unable to move!");
        STATUS_ICON(opponentLeft, paralysis: TRUE);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponentRight);
        MESSAGE("The opposing Wynaut is paralyzed, so it may be unable to move!");
        STATUS_ICON(opponentRight, paralysis: TRUE);
    }
}

// G-Max Stun Shock can apply different statuses to each opponent, but this isn't
// compatible with the test RNG set-up.
DOUBLE_BATTLE_TEST("Dynamax: G-Max Stun Shock paralyzes or poisons both opponents")
{
    u8 statusAnim;
    u32 rng;
    PARAMETRIZE { statusAnim = B_ANIM_STATUS_PRZ; rng = 0; }
    PARAMETRIZE { statusAnim = B_ANIM_STATUS_PSN; rng = 1; }
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_STUN_SHOCK, MOVE_EFFECT_RANDOM_FROM_LIST));
        PLAYER(SPECIES_TOXTRICITY) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_TOXEL);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_THUNDERBOLT, target: opponentLeft, gimmick: GIMMICK_DYNAMAX, \
               WITH_RNG(RNG_RANDOM_FROM_LIST, rng)); }
    } SCENE {
        MESSAGE("Toxtricity used G-Max Stun Shock!");
        // opponent left
        ANIMATION(ANIM_TYPE_STATUS, statusAnim, opponentLeft);
        if (statusAnim == B_ANIM_STATUS_PSN) {
            MESSAGE("The opposing Wobbuffet was poisoned!");
            STATUS_ICON(opponentLeft, poison: TRUE);
        }
        else {
            MESSAGE("The opposing Wobbuffet is paralyzed, so it may be unable to move!");
            STATUS_ICON(opponentLeft, paralysis: TRUE);
        }
        // opponent right
        ANIMATION(ANIM_TYPE_STATUS, statusAnim, opponentRight);
        if (statusAnim == B_ANIM_STATUS_PSN) {
            MESSAGE("The opposing Wynaut was poisoned!");
            STATUS_ICON(opponentRight, poison: TRUE);
        }
        else {
            MESSAGE("The opposing Wynaut is paralyzed, so it may be unable to move!");
            STATUS_ICON(opponentRight, paralysis: TRUE);
        }
    }
}

// This test extends to G-Max Befuddle, too.
DOUBLE_BATTLE_TEST("Dynamax: G-Max Stun Shock chooses statuses before considering immunities")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_STUN_SHOCK, MOVE_EFFECT_RANDOM_FROM_LIST));
        PLAYER(SPECIES_TOXTRICITY) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_TOXEL);
        OPPONENT(SPECIES_GARBODOR);
        OPPONENT(SPECIES_TRUBBISH);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_NUZZLE, target: opponentLeft, gimmick: GIMMICK_DYNAMAX, \
               WITH_RNG(RNG_RANDOM_FROM_LIST, 1)); }
    } SCENE {
        MESSAGE("Toxtricity used G-Max Stun Shock!");
        NONE_OF {
            // opponent left
            STATUS_ICON(opponentLeft, poison: TRUE);
            MESSAGE("The opposing Garbodor was poisoned!");
            STATUS_ICON(opponentLeft, paralysis: TRUE);
            MESSAGE("The opposing Garbodor is paralyzed, so it may be unable to move!");
            // opponent right
            STATUS_ICON(opponentRight, poison: TRUE);
            MESSAGE("The opposing Trubbish was poisoned!");
            STATUS_ICON(opponentRight, paralysis: TRUE);
            MESSAGE("The opposing Trubbish is paralyzed, so it may be unable to move!");
        }
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Befuddle paralyzes, poisons, or sleeps both opponents")
{
    u8 statusAnim;
    u32 rng;
    PARAMETRIZE { statusAnim = B_ANIM_STATUS_PRZ; rng = 0; }
    PARAMETRIZE { statusAnim = B_ANIM_STATUS_PSN; rng = 1; }
    PARAMETRIZE { statusAnim = B_ANIM_STATUS_SLP; rng = 2; }
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_BEFUDDLE, MOVE_EFFECT_RANDOM_FROM_LIST));
        PLAYER(SPECIES_BUTTERFREE) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_CATERPIE);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_BUG_BITE, target: opponentLeft, gimmick: GIMMICK_DYNAMAX,
               WITH_RNG(RNG_RANDOM_FROM_LIST, rng)); }
    } SCENE {
        MESSAGE("Butterfree used G-Max Befuddle!");
        // opponent left
        ANIMATION(ANIM_TYPE_STATUS, statusAnim, opponentLeft);
        if (statusAnim == B_ANIM_STATUS_PSN) {
            MESSAGE("The opposing Wobbuffet was poisoned!");
            STATUS_ICON(opponentLeft, poison: TRUE);
        }
        else if (statusAnim == B_ANIM_STATUS_PRZ) {
            MESSAGE("The opposing Wobbuffet is paralyzed, so it may be unable to move!");
            STATUS_ICON(opponentLeft, paralysis: TRUE);
        }
        else {
            MESSAGE("The opposing Wobbuffet fell asleep!");
            STATUS_ICON(opponentLeft, sleep: TRUE);
        }
        // opponent right
        ANIMATION(ANIM_TYPE_STATUS, statusAnim, opponentRight);
        if (statusAnim == B_ANIM_STATUS_PSN) {
            MESSAGE("The opposing Wobbuffet was poisoned!");
            STATUS_ICON(opponentRight, poison: TRUE);
        }
        else if (statusAnim == B_ANIM_STATUS_PRZ) {
            MESSAGE("The opposing Wobbuffet is paralyzed, so it may be unable to move!");
            STATUS_ICON(opponentRight, paralysis: TRUE);
        }
        else {
            MESSAGE("The opposing Wobbuffet fell asleep!");
            STATUS_ICON(opponentRight, sleep: TRUE);
        }
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Gold Rush confuses both opponents and generates money")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_GOLD_RUSH, MOVE_EFFECT_CONFUSION));
        ASSUME(MoveHasAdditionalEffect(MOVE_G_MAX_GOLD_RUSH, MOVE_EFFECT_PAYDAY));
        PLAYER(SPECIES_MEOWTH) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_PERSIAN);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Meowth used G-Max Gold Rush!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_CONFUSION, opponentLeft);
        MESSAGE("The opposing Wobbuffet became confused!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_CONFUSION, opponentRight);
        MESSAGE("The opposing Wobbuffet became confused!");
        MESSAGE("Coins were scattered everywhere!");
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Smite confuses both opponents")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_SMITE, MOVE_EFFECT_CONFUSION));
        PLAYER(SPECIES_HATTERENE) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_HATENNA);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_MOONBLAST, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Hatterene used G-Max Smite!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_CONFUSION, opponentLeft);
        MESSAGE("The opposing Wobbuffet became confused!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_CONFUSION, opponentRight);
        MESSAGE("The opposing Wobbuffet became confused!");
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Cuddle infatuates both opponents, if possible")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_CUDDLE, MOVE_EFFECT_ATTRACT));
        PLAYER(SPECIES_EEVEE) { Gender(MON_MALE); GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_EEVEE);
        OPPONENT(SPECIES_WOBBUFFET) { Gender(MON_FEMALE); }
        OPPONENT(SPECIES_WOBBUFFET) { Gender(MON_MALE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Eevee used G-Max Cuddle!");
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_INFATUATION, opponentLeft);
        MESSAGE("The opposing Wobbuffet fell in love!");
        NONE_OF {
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_INFATUATION, opponentRight);
            MESSAGE("The opposing Wobbuffet fell in love!");
        }
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Terror traps both opponents")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_TERROR, MOVE_EFFECT_PREVENT_ESCAPE));
        PLAYER(SPECIES_GENGAR) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_GASTLY);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_LICK, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Gengar used G-Max Terror!");
        MESSAGE("The opposing Wobbuffet can no longer escape!");
        MESSAGE("The opposing Wobbuffet can no longer escape!");
    } THEN { // Can't find good way to test trapping
        EXPECT(opponentLeft->volatiles.escapePrevention);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Baton Pass passes G-Max Terror's escape prevention effect")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_TERROR, MOVE_EFFECT_PREVENT_ESCAPE));
        PLAYER(SPECIES_GENGAR) { GigantamaxFactor(TRUE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_LICK, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_BATON_PASS); SEND_OUT(opponent, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_G_MAX_TERROR, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BATON_PASS, opponent);
    } THEN {
        EXPECT(opponent->volatiles.escapePrevention);
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Meltdown torments both opponents for 3 turns")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_MELTDOWN, MOVE_EFFECT_TORMENT));
        PLAYER(SPECIES_MELMETAL) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_MELTAN);
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_SPLASH, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Moves(MOVE_SPLASH, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_IRON_HEAD, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); \
               MOVE(opponentLeft, MOVE_SPLASH); MOVE(opponentRight, MOVE_SPLASH); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, target: opponentLeft); \
               MOVE(opponentLeft, MOVE_SPLASH, allowed: FALSE); \
               MOVE(opponentLeft, MOVE_CELEBRATE); \
               MOVE(opponentRight, MOVE_SPLASH, allowed: FALSE); \
               MOVE(opponentRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, target: opponentLeft); \
               MOVE(opponentLeft, MOVE_SPLASH); \
               MOVE(opponentRight, MOVE_SPLASH); }
    } SCENE {
        // turn 1
        MESSAGE("Melmetal used G-Max Meltdown!");
        MESSAGE("The opposing Wobbuffet was subjected to torment!");
        MESSAGE("The opposing Wynaut was subjected to torment!");
        MESSAGE("The opposing Wobbuffet used Splash!");
        MESSAGE("The opposing Wynaut used Splash!");
        // turn 2
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        MESSAGE("The opposing Wynaut used Celebrate!");
        // end of turn 3
        MESSAGE("The opposing Wobbuffet is no longer tormented!");
        MESSAGE("The opposing Wynaut is no longer tormented!");
    }
}

// This test applies to G-Max Cannonade, G-Max Vine Lash, and G-Max Volcalith, too.
DOUBLE_BATTLE_TEST("Dynamax: G-Max Wildfire sets a field effect that damages non-Fire types")
{
    s16 damage;
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_G_MAX_WILDFIRE, MOVE_EFFECT_WILDFIRE));
        PLAYER(SPECIES_CHARIZARD) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_WOBBUFFET) { HP(600); MaxHP(600); }
        OPPONENT(SPECIES_WYNAUT);
        OPPONENT(SPECIES_ARCANINE);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_EMBER, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
        TURN {}
        TURN { SWITCH(opponentLeft, 2); }
        TURN {}
        TURN {}
    } SCENE {
        // turn 1
        MESSAGE("Charizard used G-Max Wildfire!");
        MESSAGE("The opposing Pokémon were surrounded by fire!");
        MESSAGE("The opposing Wobbuffet is burning up within G-Max Wildfire's flames!");
        HP_BAR(opponentLeft, captureDamage: &damage);
        MESSAGE("The opposing Wynaut is burning up within G-Max Wildfire's flames!");
        HP_BAR(opponentRight);
        // turn 2
        MESSAGE("The opposing Wobbuffet is burning up within G-Max Wildfire's flames!");
        HP_BAR(opponentLeft);
        MESSAGE("The opposing Wynaut is burning up within G-Max Wildfire's flames!");
        HP_BAR(opponentRight);
        // turn 3
        NONE_OF { MESSAGE("The opposing Arcanine is burning up within G-Max Wildfire's flames!"); }
        MESSAGE("The opposing Wynaut is burning up within G-Max Wildfire's flames!");
        HP_BAR(opponentRight);
        // turn 4
        MESSAGE("The opposing Wynaut is burning up within G-Max Wildfire's flames!");
        HP_BAR(opponentRight);
        // turn 5
        NONE_OF {
            HP_BAR(opponentRight);
            MESSAGE("The opposing Wynaut is burning up within G-Max Wildfire's flames!");
        }
    } THEN {
        EXPECT_EQ(damage, 100);
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Replenish recycles allies' berries 50% of the time")
{
    PASSES_RANDOMLY(1, 2, RNG_SECONDARY_EFFECT);
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_REPLENISH, MOVE_EFFECT_RECYCLE));
        ASSUME(MoveHasAdditionalEffectSelf(MOVE_G_MAX_REPLENISH, MOVE_EFFECT_RECYCLE));
        ASSUME(GetItemHoldEffect(ITEM_APICOT_BERRY) == HOLD_EFFECT_SP_DEFENSE_UP);
        PLAYER(SPECIES_SNORLAX) { Item(ITEM_APICOT_BERRY); GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_MUNCHLAX) { Item(ITEM_APICOT_BERRY); Ability(ABILITY_THICK_FAT); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_APICOT_BERRY); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_APICOT_BERRY); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_STUFF_CHEEKS); \
               MOVE(playerRight, MOVE_STUFF_CHEEKS); \
               MOVE(opponentLeft, MOVE_STUFF_CHEEKS); \
               MOVE(opponentRight, MOVE_STUFF_CHEEKS); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        // turn 1

        MESSAGE("Snorlax's Sp. Def rose!");
        MESSAGE("Munchlax's Sp. Def rose!");
        MESSAGE("The opposing Wobbuffet's Sp. Def rose!");
        MESSAGE("The opposing Wobbuffet's Sp. Def rose!");
        // turn 2
        MESSAGE("Snorlax used G-Max Replenish!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_G_MAX_REPLENISH, playerLeft);
        MESSAGE("Snorlax found one Apicot Berry!");
        MESSAGE("Munchlax found one Apicot Berry!");
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Snooze makes only the target drowsy")
{
    PASSES_RANDOMLY(1, 2, RNG_SECONDARY_EFFECT);
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_G_MAX_SNOOZE, MOVE_EFFECT_YAWN));
        ASSUME(GetMoveCategory(MOVE_DARK_PULSE) == DAMAGE_CATEGORY_SPECIAL); // Otherwise, Blissey faints.
        PLAYER(SPECIES_GRIMMSNARL) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_IMPIDIMP);
        OPPONENT(SPECIES_BLISSEY);
        OPPONENT(SPECIES_CHANSEY);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_DARK_PULSE, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
        TURN {}
    } SCENE {
        // turn 1
        MESSAGE("Grimmsnarl used G-Max Snooze!");
        MESSAGE("The opposing Blissey grew drowsy!");
        // turn 2
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_SLP, opponentLeft);
        MESSAGE("The opposing Blissey fell asleep!");
        STATUS_ICON(opponentLeft, sleep: TRUE);
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Finale heals allies by 1/6 of their health")
{
    s16 damage1, damage2;
    GIVEN {
        ASSUME(MoveHasAdditionalEffectSelf(MOVE_G_MAX_FINALE, MOVE_EFFECT_RESTORE_HP_DYNAMAX));
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_FINALE, MOVE_EFFECT_RESTORE_HP_DYNAMAX));
        PLAYER(SPECIES_ALCREMIE) { HP(1); GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_MILCERY) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_MOONBLAST, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Alcremie used G-Max Finale!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_G_MAX_FINALE, playerLeft);
        HP_BAR(playerLeft, captureDamage: &damage1);
        HP_BAR(playerRight, captureDamage: &damage2);
    } THEN {
        EXPECT_MUL_EQ(-damage1, Q_4_12(6), playerLeft->maxHP); // heals based on Dynamax HP
        EXPECT_MUL_EQ(-damage2, Q_4_12(6), playerRight->maxHP);
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Sweetness cures allies' status conditions")
{
    u32 j;
    GIVEN {
        ASSUME(MoveHasAdditionalEffectSelf(MOVE_G_MAX_SWEETNESS, MOVE_EFFECT_AROMATHERAPY));
        PLAYER(SPECIES_APPLETUN) { Status1(STATUS1_POISON); GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_APPLIN)  { Status1(STATUS1_POISON); }
        PLAYER(SPECIES_APPLIN)  { Status1(STATUS1_POISON); }
        PLAYER(SPECIES_APPLIN)  { Status1(STATUS1_POISON); }
        PLAYER(SPECIES_APPLIN)  { Status1(STATUS1_POISON); }
        PLAYER(SPECIES_APPLIN)  { Status1(STATUS1_POISON); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_VINE_WHIP, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Appletun used G-Max Sweetness!");
        STATUS_ICON(playerLeft, none: TRUE);
        STATUS_ICON(playerRight, none: TRUE);
    } THEN {
        for (j = 0; j < PARTY_SIZE; j++)
            EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_STATUS), STATUS1_NONE);
    }
}

// This test applies to G-Max Sandblast, too.
DOUBLE_BATTLE_TEST("Dynamax: G-Max Centiferno traps both opponents in Fire Spin")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffect(MOVE_G_MAX_CENTIFERNO, MOVE_EFFECT_FIRE_SPIN_SIDE));
        PLAYER(SPECIES_CENTISKORCH) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_SIZZLIPEDE);
        PLAYER(SPECIES_SIZZLIPEDE);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_FLAME_CHARGE, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
        TURN { SWITCH(playerLeft, 2); }
    } SCENE {
        // turn 1
        MESSAGE("Centiskorch used G-Max Centiferno!");
        MESSAGE("The opposing Wobbuffet is hurt by Fire Spin!");
        HP_BAR(opponentLeft);
        MESSAGE("The opposing Wynaut is hurt by Fire Spin!");
        HP_BAR(opponentRight);
        // turn 2 - Fire Spin continues even after Centiskorch switches out
        MESSAGE("The opposing Wobbuffet is hurt by Fire Spin!");
        HP_BAR(opponentLeft);
        MESSAGE("The opposing Wynaut is hurt by Fire Spin!");
        HP_BAR(opponentRight);
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Chi Strike boosts allies' crit chance by 1 stage")
{
    u32 j;
    GIVEN {
        WITH_CONFIG(B_CRIT_CHANCE, GEN_6);
        ASSUME(MoveHasAdditionalEffectSelf(MOVE_G_MAX_CHI_STRIKE, MOVE_EFFECT_CRIT_PLUS));
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_CHI_STRIKE, MOVE_EFFECT_CRIT_PLUS));
        PLAYER(SPECIES_MACHAMP) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_MACHOP);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_FORCE_PALM, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(playerLeft, MOVE_FORCE_PALM, target: opponentLeft); }
        TURN { MOVE(playerLeft, MOVE_FORCE_PALM, target: opponentLeft); \
               MOVE(playerRight, MOVE_FOCUS_ENERGY); }
        TURN { MOVE(playerRight, MOVE_SCRATCH, target: opponentLeft); }
    } SCENE {
        // turn 1 - 3
        for (j = 0; j < 3; ++j) {
            MESSAGE("Machamp used G-Max Chi Strike!");
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, playerLeft);
            MESSAGE("Machamp is getting pumped!");
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, playerRight);
            MESSAGE("Machop is getting pumped!");
        }
        // turn 4
        MESSAGE("Machop used Scratch!"); // Machop is at +5 crit stages
        MESSAGE("A critical hit!");
    }
}

TO_DO_BATTLE_TEST("Dynamax: Baton Pass doesn't pass G-Max Chi Strike's effect");

DOUBLE_BATTLE_TEST("Dynamax: G-Max Depletion takes away 2 PP from the target's last move")
{
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_DRAGON_CLAW) == DAMAGE_CATEGORY_PHYSICAL); // Otherwise Sableye faints.
        ASSUME(MoveHasAdditionalEffect(MOVE_G_MAX_DEPLETION, MOVE_EFFECT_SPITE));
        ASSUME(GetMovePP(MOVE_CELEBRATE) >= 3);
        PLAYER(SPECIES_DURALUDON) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_WYNAUT);
        // Dynamax behaves weird with test turn order because stats are recalculated.
        OPPONENT(SPECIES_SABLEYE) { Ability(ABILITY_PRANKSTER); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_DRAGON_CLAW, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("The opposing Sableye used Celebrate!");
        MESSAGE("Duraludon used G-Max Depletion!");
        MESSAGE("The opposing Sableye lost 2 PP from Celebrate!");
    } THEN {
        EXPECT_EQ(opponentLeft->pp[0], GetMovePP(MOVE_CELEBRATE) - 3); // 1 from regular use + 2 from G-Max Depletion
    }
}

// This test applies to G-Max Rapid Flow, too.
DOUBLE_BATTLE_TEST("Dynamax: G-Max One Blow bypasses Max Guard for full damage", s16 damage)
{
    bool32 protect;
    PARAMETRIZE { protect = TRUE; }
    PARAMETRIZE { protect = FALSE; }
    GIVEN {
        ASSUME(MoveIgnoresProtect(MOVE_G_MAX_RAPID_FLOW));
        PLAYER(SPECIES_URSHIFU) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_KUBFU);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        if (protect)
            TURN { MOVE(playerLeft, MOVE_WICKED_BLOW, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); \
                   MOVE(opponentLeft, MOVE_PROTECT, gimmick: GIMMICK_DYNAMAX); }
        else
            TURN { MOVE(playerLeft, MOVE_WICKED_BLOW, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); \
                   MOVE(opponentLeft, MOVE_PSYCHIC, target: playerLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        if (protect)
            MESSAGE("The opposing Wobbuffet used Max Guard!");
        MESSAGE("Urshifu used G-Max One Blow!");
        HP_BAR(opponentLeft, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

// Bug Testing
//  This test will fail if it's the first test a thread runs
DOUBLE_BATTLE_TEST("Dynamax: Max Flare doesn't softlock the game when fainting player partner")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_WOBBUFFET) { HP(1); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_PROTECT, gimmick: GIMMICK_DYNAMAX);
               MOVE(opponentLeft, MOVE_V_CREATE, target: playerRight, gimmick: GIMMICK_DYNAMAX);
               SEND_OUT(playerRight, 2); }
        TURN {}
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Moves don't execute effects on fainted battlers")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet fainted!");
        NOT MESSAGE("The opposing Wobbuffet's Speed fell!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Moxie clones can be triggered by Max Moves fainting opponents")
{
    GIVEN {
        ASSUME(GetMovePower(MOVE_WATERFALL) > 0);
        PLAYER(SPECIES_GYARADOS) { Ability(ABILITY_MOXIE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_CELEBRATE); MOVE(player, MOVE_WATERFALL, gimmick: GIMMICK_DYNAMAX); SEND_OUT(opponent, 1); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet fainted!");
        ABILITY_POPUP(player, ABILITY_MOXIE);
        MESSAGE("Gyarados's Attack rose!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Attacks prints a message when hitting into Max Guard")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_GROWL, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("Wobbuffet used Max Guard!");
        MESSAGE("The opposing Wobbuffet used Max Strike!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Moves don't bypass absorbing abilities")
{
    enum Move move;
    enum Species species;
    enum Ability ability;
    PARAMETRIZE { move = MOVE_SPARK;     ability = ABILITY_VOLT_ABSORB;     species = SPECIES_LANTURN; }
    PARAMETRIZE { move = MOVE_WATER_GUN; ability = ABILITY_WATER_ABSORB;    species = SPECIES_LANTURN; }
    PARAMETRIZE { move = MOVE_EMBER;     ability = ABILITY_FLASH_FIRE;      species = SPECIES_HEATRAN; }
    PARAMETRIZE { move = MOVE_SPARK;     ability = ABILITY_LIGHTNING_ROD;   species = SPECIES_PIKACHU; }
    PARAMETRIZE { move = MOVE_WATER_GUN; ability = ABILITY_STORM_DRAIN;     species = SPECIES_GASTRODON; }
    PARAMETRIZE { move = MOVE_EMBER;     ability = ABILITY_WELL_BAKED_BODY; species = SPECIES_DACHSBUN; }
    PARAMETRIZE { move = MOVE_SPARK;     ability = ABILITY_MOTOR_DRIVE;     species = SPECIES_ELECTIVIRE; }
    PARAMETRIZE { move = MOVE_WATER_GUN; ability = ABILITY_DRY_SKIN;        species = SPECIES_PARASECT; }
    PARAMETRIZE { move = MOVE_MUD_BOMB;  ability = ABILITY_EARTH_EATER;     species = SPECIES_ORTHWORM; }
    PARAMETRIZE { move = MOVE_VINE_WHIP; ability = ABILITY_SAP_SIPPER;      species = SPECIES_MILTANK; }

    GIVEN {
        ASSUME(GetMoveType(MOVE_WATER_GUN) == TYPE_WATER);
        ASSUME(GetMoveType(MOVE_SPARK) == TYPE_ELECTRIC);
        ASSUME(GetMoveType(MOVE_EMBER) == TYPE_FIRE);
        ASSUME(GetMoveType(MOVE_MUD_BOMB) == TYPE_GROUND);
        ASSUME(GetMoveType(MOVE_VINE_WHIP) == TYPE_GRASS);
        WITH_CONFIG(B_REDIRECT_ABILITY_IMMUNITY, GEN_5);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(species) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, move, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        NONE_OF {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_LIGHTNING, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_FLARE, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GEYSER, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_QUAKE, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_OVERGROWTH, player);
            HP_BAR(opponent);
        }
        ABILITY_POPUP(opponent, ability);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Dynamax is reverted before switch out")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Item(ITEM_EJECT_BUTTON); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Wobbuffet used Scratch!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: max move against semi-invulnerable target prints the correct message")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(2); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_FLY); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
        MESSAGE("Wobbuffet used Max Strike!");
        MESSAGE("The opposing Wobbuffet avoided the attack!");
    }
}

DOUBLE_BATTLE_TEST("Dynamax stat lowering moves don't make stat-changing abilities apply to partner")
{
    enum Move move = MOVE_NONE;
    u32 stat = 0;
    enum Ability ability = ABILITY_NONE;
    enum Ability abilityList[] = {ABILITY_COMPETITIVE, ABILITY_DEFIANT, ABILITY_CONTRARY, ABILITY_SIMPLE};
    for (u32 j = 0; j < 4; j++)
    {
        PARAMETRIZE { move = MOVE_SCRATCH; stat = STAT_SPEED; ability = abilityList[j]; }
        PARAMETRIZE { move = MOVE_FURY_CUTTER; stat = STAT_SPATK; ability = abilityList[j]; }
        PARAMETRIZE { move = MOVE_LICK; stat = STAT_DEF; ability = abilityList[j]; }
        PARAMETRIZE { move = MOVE_DRAGON_CLAW; stat = STAT_ATK; ability = abilityList[j]; }
        PARAMETRIZE { move = MOVE_CRUNCH; stat = STAT_SPDEF; ability = abilityList[j]; }
    }
    GIVEN {
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_WYRMWIND, onSide: TRUE, attack: -1);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_PHANTASM, onSide: TRUE, defense: -1);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_FLUTTERBY, onSide: TRUE, spAtk: -1);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_DARKNESS, onSide: TRUE, spDef: -1);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_STRIKE, onSide: TRUE, speed: -1);

        PLAYER(SPECIES_WOBBUFFET) { }
        PLAYER(SPECIES_WOBBUFFET) { }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_SHADOW_TAG); }
    } WHEN {
        TURN { MOVE(playerLeft, move, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponentLeft);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, opponentRight);
    } THEN {
        EXPECT_EQ(opponentRight->statStages[stat], DEFAULT_STAT_STAGE - 1);
    }
}

DOUBLE_BATTLE_TEST("Dynamax stat raising moves don't make stat-changing abilities apply to partner")
{
    enum Move move = MOVE_NONE;
    u32 stat = 0;
    enum Ability ability = ABILITY_NONE;
    enum Ability abilityList[] = {ABILITY_CONTRARY, ABILITY_SIMPLE};
    for (u32 j = 0; j < 2; j++)
    {
        PARAMETRIZE { move = MOVE_PECK; stat = STAT_SPEED; ability = abilityList[j]; }
        PARAMETRIZE { move = MOVE_POISON_JAB; stat = STAT_SPATK; ability = abilityList[j]; }
        PARAMETRIZE { move = MOVE_BULLET_PUNCH; stat = STAT_DEF; ability = abilityList[j]; }
        PARAMETRIZE { move = MOVE_DOUBLE_KICK; stat = STAT_ATK; ability = abilityList[j]; }
        PARAMETRIZE { move = MOVE_MUD_SLAP; stat = STAT_SPDEF; ability = abilityList[j]; }
    }
    GIVEN {
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_WYRMWIND, onSide: TRUE, attack: -1);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_PHANTASM, onSide: TRUE, defense: -1);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_FLUTTERBY, onSide: TRUE, spAtk: -1);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_DARKNESS, onSide: TRUE, spDef: -1);
        ASSUME_MOVE_EFFECT_STAT_CHANGE(MOVE_MAX_STRIKE, onSide: TRUE, speed: -1);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ability); }
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_SHADOW_TAG); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, move, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, playerLeft);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_STATS_CHANGE, playerRight);
    } THEN {
        EXPECT_EQ(playerRight->statStages[stat], DEFAULT_STAT_STAGE + 1);
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Finale heals allies by 1/6 of their health, even if it faints the foe")
{
    s16 damage1, damage2;
    GIVEN {
        ASSUME(MoveHasAdditionalEffectSelf(MOVE_G_MAX_FINALE, MOVE_EFFECT_RESTORE_HP_DYNAMAX));
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_FINALE, MOVE_EFFECT_RESTORE_HP_DYNAMAX));
        PLAYER(SPECIES_ALCREMIE) { HP(1); GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_MILCERY) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET)  { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET)  { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_MOONBLAST, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); SEND_OUT(opponentLeft, 2); }
    } SCENE {
        MESSAGE("Alcremie used G-Max Finale!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_G_MAX_FINALE, playerLeft);
        HP_BAR(playerLeft, captureDamage: &damage1);
        HP_BAR(playerRight, captureDamage: &damage2);
    } THEN {
        EXPECT_MUL_EQ(-damage1, Q_4_12(6), playerLeft->maxHP);
        EXPECT_MUL_EQ(-damage2, Q_4_12(6), playerRight->maxHP);
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Replenish recycles allies' berries 50\% of the time, even if it faints the foe")
{
    PASSES_RANDOMLY(1, 2, RNG_SECONDARY_EFFECT);
    GIVEN {
        ASSUME(MoveHasAdditionalEffectSelf(MOVE_G_MAX_REPLENISH, MOVE_EFFECT_RECYCLE));
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_REPLENISH, MOVE_EFFECT_RECYCLE));
        ASSUME(GetItemHoldEffect(ITEM_APICOT_BERRY) == HOLD_EFFECT_SP_DEFENSE_UP);
        PLAYER(SPECIES_SNORLAX) { Item(ITEM_APICOT_BERRY); GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_MUNCHLAX) { Item(ITEM_APICOT_BERRY); Ability(ABILITY_THICK_FAT); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_STUFF_CHEEKS); \
               MOVE(playerRight, MOVE_STUFF_CHEEKS); \
               MOVE(opponentLeft, MOVE_CELEBRATE); \
               MOVE(opponentRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); SEND_OUT(opponentLeft, 2);}
    } SCENE {
        // turn 1
        MESSAGE("Snorlax's Sp. Def rose!");
        MESSAGE("Munchlax's Sp. Def rose!");
        // turn 2
        MESSAGE("Snorlax used G-Max Replenish!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_G_MAX_REPLENISH, playerLeft);
        MESSAGE("Snorlax found one Apicot Berry!");
        MESSAGE("Munchlax found one Apicot Berry!");
    }
}

DOUBLE_BATTLE_TEST("Dynamax: G-Max Volt Crash paralyzes other opponent even if its target faints")
{
    GIVEN {
        ASSUME(MoveHasAdditionalEffectOnSide(MOVE_G_MAX_VOLT_CRASH, MOVE_EFFECT_PARALYSIS));
        PLAYER(SPECIES_PIKACHU) { GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_PICHU);
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
        OPPONENT(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_THUNDERBOLT, target: opponentLeft, gimmick: GIMMICK_DYNAMAX); SEND_OUT(opponentLeft, 2); }
    } SCENE {
        MESSAGE("Pikachu used G-Max Volt Crash!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_G_MAX_VOLT_CRASH, playerLeft);
        NONE_OF {
            ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponentLeft);
            STATUS_ICON(opponentLeft, paralysis: TRUE);
        }
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_PRZ, opponentRight);
        MESSAGE("The opposing Wynaut is paralyzed, so it may be unable to move!");
        STATUS_ICON(opponentRight, paralysis: TRUE);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Max Move power is based on the base move", s16 damage)
{
    u32 move;

    PARAMETRIZE { move = MOVE_SCRATCH; }
    PARAMETRIZE { move = MOVE_MEGA_KICK; }

    GIVEN {
        ASSUME(GetMovePower(MOVE_SCRATCH) == 40);
        ASSUME(GetMovePower(MOVE_MEGA_KICK) == 120);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, move, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_GT(results[1].damage, results[0].damage);
    }
}

SINGLE_BATTLE_TEST("Dynamax: Gravity does not prevent Max Guard derived from a Gravity-banned status move")
{
    enum Move move;

    PARAMETRIZE { move = MOVE_SPLASH; }
    PARAMETRIZE { move = MOVE_MAGNET_RISE; }
    PARAMETRIZE { move = MOVE_TELEKINESIS; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_GRAVITY) == EFFECT_GRAVITY);
        ASSUME(IsMoveGravityBanned(move));
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); Moves(move, MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(2); Moves(MOVE_GRAVITY, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_GRAVITY); MOVE(player, MOVE_SCRATCH); }
        TURN { MOVE(player, move, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_GRAVITY, opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
        MESSAGE("Wobbuffet used Max Guard!");
    }
}

SINGLE_BATTLE_TEST("Dynamax: Gravity does not prevent a Max Move derived from a Gravity-banned damaging move")
{
    enum Move move;

    PARAMETRIZE { move = MOVE_FLY; }
    PARAMETRIZE { move = MOVE_BOUNCE; }
    PARAMETRIZE { move = MOVE_HIGH_JUMP_KICK; }

    GIVEN {
        ASSUME(GetMoveEffect(MOVE_GRAVITY) == EFFECT_GRAVITY);
        ASSUME(IsMoveGravityBanned(move));
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); Moves(move, MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(2); Moves(MOVE_GRAVITY, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_GRAVITY); MOVE(player, MOVE_SCRATCH); }
        TURN { MOVE(player, move, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_GRAVITY, opponent);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_DYNAMAX_GROWTH, player);
        HP_BAR(opponent);
    }
}

TO_DO_BATTLE_TEST("Dynamax: Contrary inverts stat-lowering Max Moves, without showing a message")
TO_DO_BATTLE_TEST("Dynamax: Contrary inverts stat-increasing Max Moves, without showing a message")

SINGLE_BATTLE_TEST("Dynamax ability retention: Skill Swap keeps Flower Gift through ordinary Max and expiry")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_DAMP); Moves(MOVE_SKILL_SWAP, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_FLOWER_GIFT);
        EXPECT_EQ(opponent->ability, ABILITY_DAMP);
    }
}

SINGLE_BATTLE_TEST("Dynamax ability retention: Simple Beam during Max replaces Flower Gift through expiry")
{
    bool32 expire;
    PARAMETRIZE { expire = TRUE; }
    PARAMETRIZE { expire = FALSE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SIMPLE_BEAM); }
        if (expire) {
            TURN { MOVE(player, MOVE_SCRATCH); }
            TURN { MOVE(player, MOVE_SCRATCH); }
        }
    } SCENE {
        MESSAGE("Garchomp acquired Simple!");
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_SIMPLE);
        EXPECT_EQ(player->ability, ABILITY_SIMPLE);
    }
}

SINGLE_BATTLE_TEST("Dynamax ability retention: Transform and Imposter keep the copied battle snapshot")
{
    bool32 imposter, expire;
    PARAMETRIZE { imposter = FALSE; expire = FALSE; }
    PARAMETRIZE { imposter = FALSE; expire = TRUE; }
    PARAMETRIZE { imposter = TRUE;  expire = FALSE; }
    PARAMETRIZE { imposter = TRUE;  expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Level(100); HPIV(0); DynamaxLevel(10); Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Moves(MOVE_SCRATCH, MOVE_CELEBRATE); }
    } WHEN {
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 1, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, moveSlot: 1); }
            TURN { MOVE(player, moveSlot: 1); }
        }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->species, SPECIES_GARCHOMP);
        EXPECT_EQ(player->maxHP, expire ? 206 : 412);
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_FLOWER_GIFT);
    }
}

SINGLE_BATTLE_TEST("Dynamax ability retention: suppression never replaces the raw Skill Swap ability with NONE")
{
    bool32 gas, expire, leave = FALSE;
    PARAMETRIZE { gas = FALSE; expire = FALSE; }
    PARAMETRIZE { gas = FALSE; expire = TRUE; }
    PARAMETRIZE { gas = TRUE;  expire = FALSE; }
    PARAMETRIZE { gas = TRUE;  expire = TRUE; }
    PARAMETRIZE { gas = TRUE;  expire = TRUE; leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        if (gas)
            TURN { SWITCH(opponent, 1); }
        else
            TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
        if (leave)
            TURN { SWITCH(opponent, 0); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), leave ? ABILITY_FLOWER_GIFT : ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("Dynamax ability retention: genuine Mega and G-Max forms replace acquired abilities")
{
    bool32 mega, expire = FALSE;
    PARAMETRIZE { mega = TRUE; }
    PARAMETRIZE { mega = FALSE; }
    PARAMETRIZE { mega = FALSE; expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_BLAZE);
            if (mega) {
                Item(ITEM_CHARIZARDITE_X);
                FormAbility(SPECIES_CHARIZARD_MEGA_X, ABILITY_TOUGH_CLAWS);
            } else {
                GigantamaxFactor(TRUE);
                FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_SOLAR_POWER);
            }
            Moves(MOVE_SKILL_SWAP, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: mega ? GIMMICK_MEGA : GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(opponent->ability, ABILITY_BLAZE);
        EXPECT_EQ(player->species, mega ? SPECIES_CHARIZARD_MEGA_X : expire ? SPECIES_CHARIZARD : SPECIES_CHARIZARD_GMAX);
        EXPECT_EQ(player->ability, mega ? ABILITY_TOUGH_CLAWS : expire ? ABILITY_BLAZE : ABILITY_SOLAR_POWER);
    }
}

SINGLE_BATTLE_TEST("Dynamax ability retention: switching or fainting clears temporary ownership on reentry")
{
    bool32 faint;
    PARAMETRIZE { faint = FALSE; }
    PARAMETRIZE { faint = TRUE; }
    GIVEN {
        PLAYER(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); HP(1); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (faint) {
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
            TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        } else {
            TURN { SWITCH(player, 1); }
        }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), GIMMICK_NONE);
        EXPECT_EQ(player->species, SPECIES_PSYDUCK);
        EXPECT_EQ(player->ability, ABILITY_DAMP);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_NONE);
        EXPECT_EQ(GetMonAbility(&gParties[B_TRAINER_PLAYER][0]), ABILITY_DAMP);
    }
}

SINGLE_BATTLE_TEST("Dynamax ability retention: a winning Max hit leaves the party ability unchanged")
{
    GIVEN {
        PLAYER(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet fainted!");
    } THEN {
        EXPECT_EQ(GetMonAbility(&gParties[B_TRAINER_PLAYER][0]), ABILITY_DAMP);
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_WON);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_PSYDUCK);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ABILITY_NUM), 0);
    }
}

SINGLE_BATTLE_TEST("Dynamax ability retention: losing Flower Gift to Forecast preserves rain adaptation through expiry")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FLOWER_GIFT); Item(ITEM_DAMP_ROCK); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ(player->ability, ABILITY_FORECAST);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_FORECAST);
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(opponent->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(opponent->types[0], TYPE_PSYCHIC);
    }
}

SINGLE_BATTLE_TEST("Dynamax ability retention: ordinary and Stellar Tera keep a swapped ability independently of Max")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_FIRE; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_DAMP); TeraType(tera); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
    } WHEN {
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), GIMMICK_TERA);
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ((enum Ability)player->volatiles.overwrittenAbility, ABILITY_FLOWER_GIFT);
        enum Type types[3];
        GetBattlerTypes(B_BATTLER_0, FALSE, types);
        EXPECT_EQ(types[0], tera == TYPE_STELLAR ? TYPE_DRAGON : TYPE_FIRE);
    }
}

// Compare the Transform white blend followed by the active Max tint.
static bool32 MatchesTransformPalette(enum BattlerId battler, const u16 *palette)
{
    for (u32 i = 0; i < 16; i++)
    {
        u16 expected = 0;
        for (u32 shift = 0; shift <= 10; shift += 5)
        {
            s32 channel = (palette[i] >> shift) & 31;
            channel += (31 - channel) * 6 / 16;
            if (GetActiveGimmick(battler) == GIMMICK_DYNAMAX)
            {
                s32 tint = (RGB(31, 0, 12) >> shift) & 31;
                channel += ((tint - channel) * 4) >> 4;
            }
            expected |= channel << shift;
        }
        if (gPlttBufferUnfaded[OBJ_PLTT_ID(battler) + i] != expected)
            return FALSE;
    }
    return TRUE;
}

static bool32 HasTransformPalette(enum BattlerId battler, enum Species species, u32 personality, bool32 shiny)
{
    return MatchesTransformPalette(battler, GetMonSpritePalFromSpeciesAndPersonality(species, shiny, personality));
}

DOUBLE_BATTLE_TEST("Dynamax graphics: Transform keeps the departed ally's sprite through expiration and Scratch")
{
    u32 turns;
    PARAMETRIZE { turns = 0; }
    PARAMETRIZE { turns = 1; }
    PARAMETRIZE { turns = 3; }
    PARAMETRIZE { turns = 4; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Level(100); HPIV(0); DynamaxLevel(10); Ability(ABILITY_LIMBER); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE, MOVE_SCRATCH); }
        PLAYER(SPECIES_GARCHOMP) { Nature(NATURE_MODEST); Shiny(TRUE); Ability(ABILITY_FLOWER_GIFT); Moves(MOVE_SWIFT, MOVE_CELEBRATE, MOVE_SCRATCH); }
        PLAYER(SPECIES_AUDINO);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_TRANSFORM, target: playerRight); }
        if (turns > 0)
            TURN { SWITCH(playerRight, 2); MOVE(playerLeft, moveSlot: 1, gimmick: GIMMICK_DYNAMAX); }
        if (turns >= 3) {
            TURN { MOVE(playerLeft, moveSlot: 1); }
            TURN { MOVE(playerLeft, moveSlot: 1); }
        }
        if (turns == 4)
            TURN { MOVE(playerLeft, moveSlot: 2, target: opponentLeft); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, playerLeft, playerRight);
        if (turns >= 3)
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerLeft);
    } THEN {
        EXPECT(playerLeft->volatiles.transformed);
        EXPECT_EQ(playerLeft->species, SPECIES_GARCHOMP);
        EXPECT_EQ(playerLeft->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(playerLeft->moves[2], MOVE_SCRATCH);
        EXPECT_EQ(playerLeft->types[0], TYPE_DRAGON);
        EXPECT_EQ(playerLeft->types[1], TYPE_GROUND);
        EXPECT_EQ(playerLeft->maxHP, turns == 1 ? 412 : 206);
        EXPECT_EQ(playerLeft->hp, playerLeft->maxHP);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
        EXPECT_NE((u32)playerLeft->volatiles.transformedMonPID, 0);
        EXPECT(HasTransformPalette(B_BATTLER_0, SPECIES_GARCHOMP, playerLeft->volatiles.transformedMonPID, B_TRANSFORM_SHINY >= GEN_4));
        EXPECT_EQ((u32)playerLeft->volatiles.isTransformedMonShiny, B_TRANSFORM_SHINY >= GEN_4);
    }
}

SINGLE_BATTLE_TEST("Dynamax graphics: opposing Imposter keeps its copy after Max")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Nature(NATURE_MODEST); Shiny(TRUE); Ability(ABILITY_FLOWER_GIFT); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(opponent, moveSlot: 0, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(opponent, moveSlot: 0); }
            TURN { MOVE(opponent, moveSlot: 0); }
        }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, opponent, player);
        if (expire)
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, opponent);
    } THEN {
        EXPECT(opponent->volatiles.transformed);
        EXPECT_EQ(opponent->attack, player->attack);
        EXPECT_EQ(opponent->species, SPECIES_GARCHOMP);
        EXPECT_EQ(opponent->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_1].transformSpecies, SPECIES_GARCHOMP);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_1], player->personality);
        EXPECT(HasTransformPalette(B_BATTLER_1, SPECIES_GARCHOMP, player->personality, B_TRANSFORM_SHINY >= GEN_4));
        EXPECT_EQ(gTransformedShininess[B_BATTLER_1], B_TRANSFORM_SHINY >= GEN_4);
    }
}

SINGLE_BATTLE_TEST("Dynamax graphics: an empty copy cache recovers from live species and the Transform snapshot")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_GARCHOMP) { Nature(NATURE_MODEST); Shiny(TRUE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
        // A present visual override takes precedence over the live battle species.
        gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies = SPECIES_AUDINO;
        HandleSpeciesGfxDataChange(B_BATTLER_0, B_BATTLER_0, SPECIES_GFX_CHANGE_FORM_CHANGE);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_AUDINO);
        gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies = SPECIES_NONE;
        HandleSpeciesGfxDataChange(B_BATTLER_0, B_BATTLER_0, SPECIES_GFX_CHANGE_FORM_CHANGE);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
        EXPECT(HasTransformPalette(B_BATTLER_0, SPECIES_GARCHOMP, opponent->personality, B_TRANSFORM_SHINY >= GEN_4));
    }
}

SINGLE_BATTLE_TEST("Dynamax graphics: switching before or after expiry resets the copy on reentry")
{
    bool32 early;
    PARAMETRIZE { early = TRUE; }
    PARAMETRIZE { early = FALSE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Level(100); HPIV(0); Ability(ABILITY_LIMBER); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE); }
        PLAYER(SPECIES_AUDINO);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Moves(MOVE_SCRATCH, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 1, gimmick: GIMMICK_DYNAMAX); }
        if (!early) {
            TURN { MOVE(player, moveSlot: 1); }
            TURN { MOVE(player, moveSlot: 1); }
        }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } THEN {
        const u16 *palette = GetMonSpritePalFromSpeciesAndPersonality(SPECIES_DITTO, player->isShiny, player->personality);
        for (u32 i = 0; i < 16; i++)
            EXPECT_EQ(gPlttBufferUnfaded[OBJ_PLTT_ID(B_BATTLER_0) + i], palette[i]);
        EXPECT(!player->volatiles.transformed);
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), GIMMICK_NONE);
        EXPECT_EQ(player->species, SPECIES_DITTO);
        EXPECT_EQ(player->ability, ABILITY_LIMBER);
        EXPECT_EQ(player->moves[0], MOVE_TRANSFORM);
        EXPECT_EQ(player->types[0], TYPE_NORMAL);
        EXPECT_EQ(player->maxHP, 206);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_NONE);
    }
}

SINGLE_BATTLE_TEST("Dynamax graphics: ordinary and Gigantamax Charizard return to the party form")
{
    bool32 gmax;
    PARAMETRIZE { gmax = FALSE; }
    PARAMETRIZE { gmax = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { GigantamaxFactor(gmax); Ability(ABILITY_BLAZE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
    } THEN {
        EXPECT(!player->volatiles.transformed);
        EXPECT_EQ(player->species, SPECIES_CHARIZARD);
        EXPECT_EQ(player->ability, ABILITY_BLAZE);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_CHARIZARD);
    }
}

SINGLE_BATTLE_TEST("Dynamax graphics: Illusion breaking and Mega Evolution use the actual new species")
{
    bool32 mega;
    PARAMETRIZE { mega = TRUE; }
    PARAMETRIZE { mega = FALSE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        if (mega)
            PLAYER(SPECIES_CHARIZARD) { Item(ITEM_CHARIZARDITE_X); }
        else
            PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_AUDINO);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: mega ? GIMMICK_MEGA : GIMMICK_NONE); MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(player->species, mega ? SPECIES_CHARIZARD_MEGA_X : SPECIES_ZOROARK);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, player->species);
    }
}

SINGLE_BATTLE_TEST("Dynamax graphics: a transformed user's Substitute and Tera preserve its copy")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); TeraType(TYPE_GRASS); Moves(MOVE_TRANSFORM, MOVE_SUBSTITUTE); }
        OPPONENT(SPECIES_GARCHOMP) { Moves(MOVE_SCRATCH, MOVE_SUBSTITUTE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 1, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), GIMMICK_TERA);
        EXPECT(player->volatiles.substituteHP > 0);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
    }
}

SINGLE_BATTLE_TEST("Transform palette: the initial sprite uses the copied shiny palette")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Shiny(FALSE); Moves(MOVE_TRANSFORM); }
        OPPONENT(SPECIES_GARCHOMP) { Nature(NATURE_MODEST); Shiny(TRUE); Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_GARCHOMP);
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ(player->moves[0], MOVE_SCRATCH);
        EXPECT_EQ(player->pp[0], 5);
        EXPECT_EQ((u32)player->volatiles.transformedMonPID, opponent->personality);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
        EXPECT(HasTransformPalette(B_BATTLER_0, SPECIES_GARCHOMP, opponent->personality, B_TRANSFORM_SHINY >= GEN_4));
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_0], opponent->personality);
        EXPECT_EQ(gTransformedShininess[B_BATTLER_0], B_TRANSFORM_SHINY >= GEN_4);
    }
}

SINGLE_BATTLE_TEST("Transform palette: immediate and delayed Max entry use the copied palette")
{
    bool32 attack;
    PARAMETRIZE { attack = FALSE; }
    PARAMETRIZE { attack = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Shiny(FALSE); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE, MOVE_SCRATCH); }
        OPPONENT(SPECIES_GARCHOMP) { Nature(NATURE_MODEST); Shiny(TRUE); Moves(MOVE_SWIFT, MOVE_CELEBRATE, MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        if (attack)
            TURN { MOVE(player, moveSlot: 2); }
        TURN { MOVE(player, moveSlot: 1, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), GIMMICK_DYNAMAX);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
        EXPECT(HasTransformPalette(B_BATTLER_0, SPECIES_GARCHOMP, opponent->personality, B_TRANSFORM_SHINY >= GEN_4));
    }
}

AI_SINGLE_BATTLE_TEST("Transform palette: generation, gender and Battle Scene select the initial colors")
{
    bool32 userShiny, targetShiny, female, sceneOff;
    u32 gen;
    PARAMETRIZE { gen = GEN_3; userShiny = TRUE;  targetShiny = FALSE; female = TRUE;  sceneOff = FALSE; }
    PARAMETRIZE { gen = GEN_3; userShiny = FALSE; targetShiny = TRUE;  female = FALSE; sceneOff = TRUE; }
    PARAMETRIZE { gen = GEN_4; userShiny = TRUE;  targetShiny = FALSE; female = FALSE; sceneOff = FALSE; }
    PARAMETRIZE { gen = GEN_4; userShiny = FALSE; targetShiny = TRUE;  female = TRUE;  sceneOff = TRUE; }
    PARAMETRIZE { gen = GEN_9; userShiny = TRUE;  targetShiny = TRUE;  female = FALSE; sceneOff = TRUE; }
    PARAMETRIZE { gen = GEN_9; userShiny = FALSE; targetShiny = FALSE; female = TRUE;  sceneOff = FALSE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        WITH_CONFIG(B_TRANSFORM_SHINY, gen);
        gBattleTestRunnerState->data.recordedBattle.battleScene = sceneOff;
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Shiny(userShiny); Moves(MOVE_TRANSFORM); }
        OPPONENT(SPECIES_HIPPOWDON) { Ability(ABILITY_SAND_FORCE); Gender(female ? MON_FEMALE : MON_MALE); Shiny(targetShiny); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        bool32 shiny = gen >= GEN_4 ? targetShiny : userShiny;
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), sceneOff);
        EXPECT_EQ(player->ability, ABILITY_SAND_FORCE);
        EXPECT_EQ(player->types[0], TYPE_GROUND);
        EXPECT_EQ((u32)player->volatiles.isTransformedMonShiny, shiny);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_0], opponent->personality);
        EXPECT_EQ(gTransformedShininess[B_BATTLER_0], shiny);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_HIPPOWDON);
        EXPECT(MatchesTransformPalette(B_BATTLER_0, GetMonSpritePalFromSpecies(SPECIES_HIPPOWDON, shiny, female)));
    }
}

DOUBLE_BATTLE_TEST("Transform palette: both right battlers copy distinct allies without changing the left sprites")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Nature(NATURE_MODEST); Shiny(TRUE); }
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Shiny(FALSE); }
        OPPONENT(SPECIES_AUDINO) { Nature(NATURE_HARDY); Shiny(FALSE); }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Shiny(TRUE); }
    } WHEN {
        TURN { MOVE(playerRight, MOVE_TRANSFORM, target: playerLeft); MOVE(opponentRight, MOVE_TRANSFORM, target: opponentLeft); }
    } THEN {
        EXPECT_NE(playerLeft->personality, opponentLeft->personality);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_2], playerLeft->personality);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_3], opponentLeft->personality);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_2].transformSpecies, SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_3].transformSpecies, SPECIES_AUDINO);
        EXPECT(HasTransformPalette(B_BATTLER_2, SPECIES_GARCHOMP, playerLeft->personality, B_TRANSFORM_SHINY >= GEN_4));
        EXPECT(HasTransformPalette(B_BATTLER_3, SPECIES_AUDINO, opponentLeft->personality, B_TRANSFORM_SHINY < GEN_4));
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_NONE);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_1].transformSpecies, SPECIES_NONE);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_0], 0);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_1], 0);
    }
}

SINGLE_BATTLE_TEST("Transform palette: Substitute, Illusion and flinching never initialize a copy")
{
    bool32 illusion, flinch;
    PARAMETRIZE { illusion = FALSE; flinch = FALSE; }
    PARAMETRIZE { illusion = TRUE;  flinch = FALSE; }
    PARAMETRIZE { illusion = FALSE; flinch = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Speed(10); }
        if (illusion)
            OPPONENT(SPECIES_ZOROARK) { Speed(90); Ability(ABILITY_ILLUSION); Shiny(TRUE); }
        else
            OPPONENT(SPECIES_GARCHOMP) { Speed(100); Shiny(TRUE); }
        OPPONENT(SPECIES_AUDINO) { Speed(50); }
    } WHEN {
        TURN {
            if (!illusion)
                MOVE(opponent, flinch ? MOVE_FAKE_OUT : MOVE_SUBSTITUTE);
            MOVE(player, MOVE_TRANSFORM);
        }
    } SCENE {
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM);
    } THEN {
        const u16 *palette = GetMonSpritePalFromSpeciesAndPersonality(SPECIES_DITTO, player->isShiny, player->personality);
        for (u32 i = 0; i < 16; i++)
            EXPECT_EQ(gPlttBufferUnfaded[OBJ_PLTT_ID(B_BATTLER_0) + i], palette[i]);
        EXPECT(!player->volatiles.transformed);
        EXPECT_EQ(player->species, SPECIES_DITTO);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_NONE);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_0], 0);
        EXPECT(!gTransformedShininess[B_BATTLER_0]);
    }
}

DOUBLE_BATTLE_TEST("Transform palette: a rejected second copy leaves the first target's colors intact")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        WITH_CONFIG(B_TRANSFORM_USER_FAIL, GEN_5);
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Shiny(FALSE); Moves(MOVE_TRANSFORM); }
        PLAYER(SPECIES_AUDINO);
        OPPONENT(SPECIES_GARCHOMP) { Nature(NATURE_MODEST); Shiny(TRUE); Moves(MOVE_TRANSFORM); }
        OPPONENT(SPECIES_WOBBUFFET) { Nature(NATURE_HARDY); Shiny(FALSE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_TRANSFORM, target: opponentLeft); }
        TURN { MOVE(playerLeft, moveSlot: 0, target: opponentRight); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, playerLeft, opponentLeft);
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_TRANSFORM, playerLeft, opponentRight);
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[B_BATTLER_0].transformSpecies, SPECIES_GARCHOMP);
        EXPECT_EQ(gTransformedPersonalities[B_BATTLER_0], opponentLeft->personality);
        EXPECT(HasTransformPalette(B_BATTLER_0, SPECIES_GARCHOMP, opponentLeft->personality, B_TRANSFORM_SHINY >= GEN_4));
    }
}

// Compare the live slots independently of the public projection. In particular,
// a preserved display alone did not catch the original same-form reset.
static void ExpectMaxTypes(enum BattlerId battler, enum Type first, enum Type second, enum Type extra)
{
    EXPECT_EQ(gBattleMons[battler].types[0], first);
    EXPECT_EQ(gBattleMons[battler].types[1], second);
    EXPECT_EQ(gBattleMons[battler].types[2], extra);
}

AI_SINGLE_BATTLE_TEST("ENG-016 Dynamax preserves Soak on entry and expiration in both scenes")
{
    bool32 sceneOff, expire;
    for (u32 scene = 0; scene < 2; scene++)
    {
        PARAMETRIZE { sceneOff = scene; expire = FALSE; }
        PARAMETRIZE { sceneOff = scene; expire = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = sceneOff;
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MAGIC_BOUNCE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        // Bounce it once so the AI cannot reapply Soak after a bad reset.
        TURN { MOVE(player, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire)
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), sceneOff);
        EXPECT_EQ(GetActiveGimmick(0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ(player->species, SPECIES_MEW);
        ExpectMaxTypes(0, TYPE_WATER, TYPE_WATER, TYPE_MYSTERY);
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_WATER);
        EXPECT(GetPublicDefense(0).certain);
    }
}

SINGLE_BATTLE_TEST("ENG-016 Dynamax keeps only the latest replacement and additional type")
{
    u32 phase;
    PARAMETRIZE { phase = 0; }
    PARAMETRIZE { phase = 1; }
    PARAMETRIZE { phase = 2; }
    PARAMETRIZE { phase = 3; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        if (phase != 3)
            TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        if (phase >= 1)
        {
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, phase >= 2 ? MOVE_MAGIC_POWDER : MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, phase == 3 ? MOVE_FORESTS_CURSE : MOVE_CELEBRATE); }
        }
    } THEN {
        enum Type core = phase < 2 ? TYPE_WATER : TYPE_PSYCHIC;
        enum Type extra = phase < 2 ? TYPE_GHOST : phase == 2 ? TYPE_MYSTERY : TYPE_GRASS;
        EXPECT_EQ(GetActiveGimmick(0), phase ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        ExpectMaxTypes(0, core, core, extra);
        EXPECT_EQ(GetPublicDefense(0).core[0], core);
        EXPECT_EQ(GetPublicDefense(0).added, extra == TYPE_MYSTERY ? PUBLIC_TYPE_ABSENT : extra);
    }
}

SINGLE_BATTLE_TEST("ENG-016 Soak first applied during opposing Dynamax survives the third turn")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { MaxHP(1000); HP(1000); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(player, MOVE_SOAK); }
        if (expire)
        {
            TURN { MOVE(opponent, MOVE_SCRATCH); }
            TURN { MOVE(opponent, MOVE_SCRATCH); }
        }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(1), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        ExpectMaxTypes(1, TYPE_WATER, TYPE_WATER, TYPE_MYSTERY);
        EXPECT_EQ(GetPublicDefense(1).core[0], TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("ENG-016 Dynamax never refunds Burn Up or Double Shock")
{
    bool32 fire, expire;
    for (u32 phase = 0; phase < 2; phase++)
    {
        PARAMETRIZE { fire = TRUE; expire = phase; }
        PARAMETRIZE { fire = FALSE; expire = phase; }
    }
    GIVEN {
        PLAYER(fire ? SPECIES_CHARIZARD : SPECIES_PIKACHU) { Level(20); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); }
    } WHEN {
        TURN { MOVE(player, fire ? MOVE_BURN_UP : MOVE_DOUBLE_SHOCK); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire)
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        ExpectMaxTypes(0, TYPE_MYSTERY, fire ? TYPE_FLYING : TYPE_MYSTERY, TYPE_MYSTERY);
        EXPECT_EQ(GetPublicDefense(0).core[0], fire ? TYPE_FLYING : PUBLIC_TYPE_ABSENT);
        EXPECT(GetPublicDefense(0).certain);
    }
}

SINGLE_BATTLE_TEST("ENG-016 Forecast keeps its foundation while weather changes during Dynamax")
{
    u32 phase;
    PARAMETRIZE { phase = 0; }
    PARAMETRIZE { phase = 1; }
    PARAMETRIZE { phase = 2; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (phase)
        {
            TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SUNNY_DAY); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
        if (phase == 2)
        {
            TURN {}
            TURN {}
            TURN {}
        }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), phase ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        ExpectMaxTypes(0, phase == 0 ? TYPE_WATER : phase == 1 ? TYPE_FIRE : TYPE_DRAGON, TYPE_GROUND, TYPE_MYSTERY);
        EXPECT_EQ(!!gBattleStruct->forecast[0].applied, phase != 2);
        EXPECT_EQ(gBattleStruct->publicTypes[0].foundation[0], TYPE_DRAGON);
        EXPECT_EQ(GetPublicDefense(0).core[0], phase == 0 ? TYPE_WATER : phase == 1 ? PUBLIC_TYPE_UNKNOWN : TYPE_DRAGON);
        EXPECT_EQ(GetPublicDefense(0).core[1], TYPE_GROUND);
    }
}

SINGLE_BATTLE_TEST("ENG-016 Reflect Type survives ordinary Dynamax after its source leaves")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_FORESTS_CURSE); }
        TURN { MOVE(player, MOVE_REFLECT_TYPE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); SWITCH(opponent, 1); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MEW);
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_NONE);
        ExpectMaxTypes(0, TYPE_DRAGON, TYPE_GROUND, TYPE_GRASS);
        EXPECT_EQ(GetPublicDefense(0).added, TYPE_GRASS);
    }
}

SINGLE_BATTLE_TEST("ENG-016 Dynamax keeps universal Zen Mode and Rage Mode stats and grants")
{
    bool32 zen, expire;
    for (u32 phase = 0; phase < 2; phase++)
    {
        PARAMETRIZE { zen = TRUE; expire = phase; }
        PARAMETRIZE { zen = FALSE; expire = phase; }
    }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) {
            Ability(zen ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE); Nature(NATURE_HARDY);
            HPIV(31); DefenseIV(31); AttackIV(31); Level(50); HP(91); DynamaxLevel(10);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire)
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ(player->hp, expire ? 91 : 182);
        EXPECT_EQ(player->maxHP, expire ? 183 : 366);
        EXPECT_EQ(GetVirtualModeAbility(0), zen ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE);
        EXPECT_EQ(player->attack, zen ? 150 : 160);
        EXPECT_EQ(player->defense, zen ? 150 : 115);
        ExpectMaxTypes(0, TYPE_DRAGON, TYPE_GROUND, zen ? TYPE_PSYCHIC : TYPE_FIRE);
        EXPECT_EQ(GetPublicDefense(0).added, zen ? TYPE_PSYCHIC : TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("ENG-016 Gigantamax still resets Soak on genuine form entry and return")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { GigantamaxFactor(TRUE); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        if (expire)
        {
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SOAK); }
            TURN { MOVE(player, MOVE_SCRATCH); }
        }
    } SCENE {
        MESSAGE("Charizard transformed into the Water type!");
        if (expire)
            MESSAGE("Charizard transformed into the Water type!");
    } THEN {
        EXPECT_EQ(player->species, expire ? SPECIES_CHARIZARD : SPECIES_CHARIZARD_GMAX);
        ExpectMaxTypes(0, TYPE_FIRE, TYPE_FLYING, TYPE_MYSTERY);
        EXPECT(!GetPublicDefense(0).certain);
    }
}

SINGLE_BATTLE_TEST("ENG-016 native Forecast changes form and resets Soak during Dynamax")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CASTFORM_SUNNY);
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_NONE);
        ExpectMaxTypes(0, TYPE_FIRE, TYPE_FIRE, TYPE_MYSTERY);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("ENG-016 early Dynamax exit never transfers or revives temporary typing")
{
    bool32 eject, faint;
    PARAMETRIZE { eject = FALSE; faint = FALSE; }
    PARAMETRIZE { eject = TRUE; faint = FALSE; }
    PARAMETRIZE { eject = FALSE; faint = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Item(eject ? ITEM_EJECT_BUTTON : ITEM_NONE); HP(faint ? 1 : 100); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        if (eject || faint)
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        else
            TURN { SWITCH(player, 1); }
        if (faint)
            TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MEW);
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_NONE);
        EXPECT(HasTrainerUsedGimmick(0, GIMMICK_DYNAMAX));
        ExpectMaxTypes(0, TYPE_PSYCHIC, TYPE_PSYCHIC, TYPE_MYSTERY);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_PSYCHIC);
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE);
    }
}

SINGLE_BATTLE_TEST("ENG-016 Mimicry follows terrain changes and expiration during Dynamax")
{
    bool32 ends;
    PARAMETRIZE { ends = TRUE; }
    PARAMETRIZE { ends = FALSE; }
    GIVEN {
        PLAYER(SPECIES_STUNFISK_GALAR) { Ability(ABILITY_MIMICRY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_ELECTRIC_TERRAIN); }
        TURN {}
        TURN {}
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, ends ? MOVE_CELEBRATE : MOVE_MISTY_TERRAIN); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_NONE);
        ExpectMaxTypes(0, ends ? TYPE_GROUND : TYPE_FAIRY, ends ? TYPE_STEEL : TYPE_FAIRY, TYPE_MYSTERY);
        EXPECT_EQ(GetPublicDefense(0).certain, !ends);
        EXPECT_EQ(GetPublicDefense(0).core[0], ends ? PUBLIC_TYPE_UNKNOWN : TYPE_FAIRY);
    }
}

// Exercise recorded end-of-turn boundaries independently. A zero counter
// alone cannot distinguish a reverted occupant from a stranded active Max.
static void ExpectMaxClock(enum BattlerId holder, u32 remaining)
{
    enum BattlerId partner = GetPartnerBattler(holder);
    EXPECT_EQ(gBattleStruct->dynamax.dynamaxTurns[holder], remaining);
    EXPECT_EQ(gBattleStruct->dynamax.dynamaxTurns[partner], 0);
    EXPECT_EQ(GetActiveGimmick(holder), remaining ? GIMMICK_DYNAMAX : GIMMICK_NONE);
    EXPECT_EQ(GetActiveGimmick(partner), GIMMICK_NONE);
    EXPECT(HasTrainerUsedGimmick(holder, GIMMICK_DYNAMAX));
}

DOUBLE_BATTLE_TEST("ENG-018 Dynamax expires on turn three with or without a turn two Ally Switch")
{
    u32 turns = 1;
    bool32 exchange = FALSE;
    for (u32 n = 1; n <= 4; n++)
    {
        PARAMETRIZE { turns = n; exchange = FALSE; }
        if (n > 1)
            PARAMETRIZE { turns = n; exchange = TRUE; }
    }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); HPIV(0); Level(50); DynamaxLevel(10); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (turns >= 2)
        {
            if (exchange)
                TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
            else
                TURN {}
        }
        if (turns >= 3)
            TURN {}
        if (turns >= 4)
            TURN {}
    } THEN {
        enum BattlerId mew = exchange ? 2 : 0;
        enum BattlerId lax = GetPartnerBattler(mew);
        EXPECT_EQ(gBattleMons[mew].species, SPECIES_MEW);
        EXPECT_EQ(gBattleMons[lax].species, SPECIES_SNORLAX);
        EXPECT_EQ(gBattlerPartyIndexes[mew], 0);
        EXPECT_EQ(gBattlerPartyIndexes[lax], 1);
        ExpectMaxClock(mew, turns < 3 ? 3 - turns : 0);
        EXPECT_EQ(gBattleMons[mew].hp, turns < 3 ? 320 : 160);
        EXPECT_EQ(gBattleMons[mew].maxHP, turns < 3 ? 320 : 160);
    }
}

DOUBLE_BATTLE_TEST("ENG-018 opposing Dynamax moves right to left even on its final turn")
{
    bool32 last;
    PARAMETRIZE { last = FALSE; }
    PARAMETRIZE { last = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_PSYDUCK);
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); HPIV(0); Level(50); DynamaxLevel(10); }
    } WHEN {
        TURN { MOVE(opponentRight, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (last)
            TURN {}
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); }
    } THEN {
        EXPECT_EQ(opponentLeft->species, SPECIES_MEW);
        EXPECT_EQ(opponentRight->species, SPECIES_PSYDUCK);
        EXPECT_EQ(gBattlerPartyIndexes[1], 1);
        EXPECT_EQ(gBattlerPartyIndexes[3], 0);
        ExpectMaxClock(1, last ? 0 : 1);
        EXPECT_EQ(opponentLeft->hp, last ? 160 : 320);
        EXPECT_EQ(opponentLeft->maxHP, last ? 160 : 320);
    }
}

DOUBLE_BATTLE_TEST("ENG-018 Ally Switch on Dynamax turns one and three never restarts the countdown")
{
    u32 turns;
    PARAMETRIZE { turns = 1; }
    PARAMETRIZE { turns = 2; }
    PARAMETRIZE { turns = 3; }
    GIVEN {
        // Match slots so the recorded actions still select the intended
        // moves after the two occupants exchange positions.
        PLAYER(SPECIES_MEW) { Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH); }
        PLAYER(SPECIES_SNORLAX) { Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); MOVE(playerRight, MOVE_ALLY_SWITCH); }
        if (turns >= 2)
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
        if (turns == 3)
            TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        enum BattlerId mew = turns == 3 ? 0 : 2;
        EXPECT_EQ(gBattleMons[mew].species, SPECIES_MEW);
        EXPECT_EQ(gBattlerPartyIndexes[mew], 0);
        ExpectMaxClock(mew, 3 - turns);
    }
}

MULTI_BATTLE_TEST("ENG-018 separate trainers cannot transfer a Dynamax countdown by Ally Switch")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PARTNER(SPECIES_SNORLAX);
        OPPONENT_A(SPECIES_WOBBUFFET);
        OPPONENT_B(SPECIES_PSYDUCK);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
    } SCENE {
        MESSAGE("Snorlax used Ally Switch!");
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_MEW);
        EXPECT_EQ(playerRight->species, SPECIES_SNORLAX);
        ExpectMaxClock(0, 1);
    }
}

DOUBLE_BATTLE_TEST("ENG-018 Dynamax initializes at the destination of an earlier Ally Switch")
{
    u32 turns;
    PARAMETRIZE { turns = 1; }
    PARAMETRIZE { turns = 2; }
    PARAMETRIZE { turns = 3; }
    GIVEN {
        PLAYER(SPECIES_MEW) { DynamaxLevel(0); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_SNORLAX) { Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        for (u32 turn = 1; turn < turns; turn++)
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(playerRight->species, SPECIES_MEW);
        EXPECT_EQ(gBattlerPartyIndexes[2], 0);
        ExpectMaxClock(2, 3 - turns);
    }
}

DOUBLE_BATTLE_TEST("ENG-018 Gigantamax Charizard reverts form and HP on schedule after Ally Switch")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { HPIV(0); Level(50); DynamaxLevel(10); GigantamaxFactor(TRUE); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SOAK, target: playerLeft); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
        if (expire)
            TURN {}
    } THEN {
        EXPECT_EQ(playerRight->species, expire ? SPECIES_CHARIZARD : SPECIES_CHARIZARD_GMAX);
        EXPECT_EQ(playerRight->types[0], TYPE_FIRE);
        EXPECT_EQ(playerRight->types[1], TYPE_FLYING);
        EXPECT_EQ(playerRight->hp, expire ? 138 : 276);
        EXPECT_EQ(playerRight->maxHP, expire ? 138 : 276);
        ExpectMaxClock(2, expire ? 0 : 1);
    }
}

DOUBLE_BATTLE_TEST("ENG-018 Forecast and the Dynamax clock follow Ally Switch through weather change and expiry")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); Moves(MOVE_CELEBRATE, MOVE_RAIN_DANCE); }
        PLAYER(SPECIES_MEW) { Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
        if (expire)
        {
            TURN {
                MOVE(playerLeft, MOVE_CELEBRATE);
                MOVE(playerRight, MOVE_CELEBRATE);
                MOVE(opponentLeft, MOVE_SUNNY_DAY);
            }
        }
    } THEN {
        EXPECT_EQ(playerRight->species, SPECIES_GARCHOMP);
        EXPECT_EQ(GetWeather(), expire ? B_WEATHER_SUN_NORMAL : B_WEATHER_RAIN_NORMAL);
        ExpectMaxClock(2, expire ? 0 : 1);
        ExpectMaxTypes(2, expire ? TYPE_FIRE : TYPE_WATER, TYPE_GROUND, TYPE_MYSTERY);
        EXPECT(!gBattleStruct->forecast[0].applied);
        EXPECT(gBattleStruct->forecast[2].applied);
        EXPECT_EQ((u32)gBattleStruct->forecast[2].primary, TYPE_DRAGON);
        EXPECT_EQ((u32)gBattleStruct->forecast[2].secondary, TYPE_GROUND);
        EXPECT_EQ((u32)gBattleStruct->forecast[2].weather, expire ? BATTLE_WEATHER_SUN : BATTLE_WEATHER_RAIN);
        EXPECT_EQ(gBattleStruct->publicSpecies[2], SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleStruct->publicTypes[2].adaptation[0], expire ? PUBLIC_TYPE_UNKNOWN : TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicTypes[2].adaptation[1], TYPE_GROUND);
    }
}

AI_DOUBLE_BATTLE_TEST("ENG-018 Ally Switch and normal Dynamax expiry preserve Soak in both Battle Scene settings")
{
    bool32 sceneOff, expire;
    PARAMETRIZE { sceneOff = FALSE; expire = FALSE; }
    PARAMETRIZE { sceneOff = FALSE; expire = TRUE; }
    PARAMETRIZE { sceneOff = TRUE; expire = FALSE; }
    PARAMETRIZE { sceneOff = TRUE; expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = sceneOff;
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); Moves(MOVE_CELEBRATE, MOVE_SOAK); }
        PLAYER(SPECIES_SNORLAX) { Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MAGIC_BOUNCE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SOAK, target: opponentLeft); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_ALLY_SWITCH); }
        if (expire)
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), sceneOff);
        EXPECT_EQ(playerRight->species, SPECIES_MEW);
        ExpectMaxClock(2, expire ? 0 : 1);
        ExpectMaxTypes(2, TYPE_WATER, TYPE_WATER, TYPE_MYSTERY);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_SNORLAX);
        EXPECT_EQ(gBattleStruct->publicSpecies[2], SPECIES_MEW);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_NORMAL);
        EXPECT_EQ(GetPublicDefense(2).core[0], TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_PLAYER], TYPE_NONE);
    }
}

DOUBLE_BATTLE_TEST("ENG-018 early Dynamax exit after Ally Switch leaves no active Max on replacements or revival")
{
    enum { WITHDRAW, EJECT, FAINT, REVIVE } path;
    PARAMETRIZE { path = WITHDRAW; }
    PARAMETRIZE { path = EJECT; }
    PARAMETRIZE { path = FAINT; }
    PARAMETRIZE { path = REVIVE; }
    GIVEN {
        PLAYER(SPECIES_MEW) {
            HP(path >= FAINT ? 1 : 100);
            Item(path == EJECT ? ITEM_EJECT_BUTTON : ITEM_NONE);
            Moves(MOVE_SCRATCH, MOVE_ALLY_SWITCH);
        }
        PLAYER(SPECIES_SNORLAX) { Moves(MOVE_SCRATCH, MOVE_ALLY_SWITCH); }
        PLAYER(SPECIES_PAWMOT);
        PLAYER(SPECIES_PIKACHU);
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_SNORLAX) { MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentRight, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); MOVE(playerLeft, MOVE_SCRATCH, target: opponentRight); }
        if (path == WITHDRAW)
            TURN { SWITCH(playerRight, 2); }
        else
        {
            TURN {
                if (path == REVIVE)
                    SWITCH(playerLeft, 3);
                MOVE(playerRight, MOVE_SCRATCH, target: opponentRight);
                MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight);
                SEND_OUT(playerRight, 2);
            }
        }
        if (path == REVIVE)
        {
            TURN { MOVE(playerRight, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
            TURN { SWITCH(playerRight, 0); }
        }
    } THEN {
        EXPECT_EQ(playerRight->species, path == REVIVE ? SPECIES_MEW : SPECIES_PAWMOT);
        EXPECT_EQ(gBattlerPartyIndexes[2], path == REVIVE ? 0 : 2);
        EXPECT_GT(playerRight->hp, 0);
        ExpectMaxClock(2, 0);
    }
}
