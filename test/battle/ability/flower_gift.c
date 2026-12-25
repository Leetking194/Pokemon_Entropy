#include "global.h"
#include "battle_gimmick.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_util.h"
#include "text.h"

SINGLE_BATTLE_TEST("Flower Gift transforms Cherrim in harsh sunlight")
{
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHERRIM_SUNSHINE);
    }
}

SINGLE_BATTLE_TEST("Flower Gift doesn't transform Cherrim if Cloud Nine/Air Lock is on the field")
{
    enum Species species = SPECIES_NONE;
    enum Ability ability = ABILITY_NONE;
    PARAMETRIZE { species = SPECIES_GOLDUCK; ability = ABILITY_CLOUD_NINE; }
    PARAMETRIZE { species = SPECIES_RAYQUAZA; ability = ABILITY_AIR_LOCK; }
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(species) { Ability(ability); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SUNNY_DAY, opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
            MESSAGE("Cherrim transformed!");
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
    }
}

SINGLE_BATTLE_TEST("Flower Gift transforms Cherrim back to normal when weather changes")
{
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_RAIN_DANCE); }
    } SCENE {
        // transforms in sun
        ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
        // back to normal
        ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
    }
}

SINGLE_BATTLE_TEST("Flower Gift transforms Cherrim back to normal when its ability is suppressed")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
    } SCENE {
        // transforms in sun
        ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
        // back to normal
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
    }
}

SINGLE_BATTLE_TEST("Flower Gift transforms Cherrim back to normal under Cloud Nine/Air Lock")
{
    enum Species species = SPECIES_NONE;
    enum Ability ability = ABILITY_NONE;
    PARAMETRIZE { species = SPECIES_PSYDUCK;  ability = ABILITY_CLOUD_NINE; }
    PARAMETRIZE { species = SPECIES_RAYQUAZA; ability = ABILITY_AIR_LOCK; }
    GIVEN {
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(species) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { SWITCH(opponent, 1); }
    } SCENE {
        // transforms
        ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
        // back to normal
        ABILITY_POPUP(opponent, ability);
        ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
    }
}

DOUBLE_BATTLE_TEST("Flower Gift increases the attack of Cherrim and its allies by 1.5x", s16 damageL, s16 damageR)
{
    bool32 sunny;
    PARAMETRIZE { sunny = FALSE; }
    PARAMETRIZE { sunny = TRUE; }
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_SCRATCH) == DAMAGE_CATEGORY_PHYSICAL);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (sunny)
            TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft);
               MOVE(playerRight, MOVE_SCRATCH, target: opponentLeft); }
    } SCENE {
        // sun activates
        if (sunny) {
            ABILITY_POPUP(playerLeft, ABILITY_FLOWER_GIFT);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerLeft);
            MESSAGE("Cherrim transformed!");
        }
        // player uses Scratch
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, playerLeft);
        HP_BAR(opponentLeft, captureDamage: &results[i].damageL);
        // partner uses Scratch
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, playerRight);
        HP_BAR(opponentLeft, captureDamage: &results[i].damageR);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damageL, UQ_4_12(1.5), results[1].damageL);
        EXPECT_MUL_EQ(results[0].damageR, UQ_4_12(1.5), results[1].damageR);
    }
}

DOUBLE_BATTLE_TEST("Flower Gift increases the Sp. Def of Cherrim and its allies by 1.5x", s16 damageL, s16 damageR)
{
    bool32 sunny;
    PARAMETRIZE { sunny = FALSE; }
    PARAMETRIZE { sunny = TRUE; }
    GIVEN {
        ASSUME(GetMoveCategory(MOVE_HYPER_VOICE) == DAMAGE_CATEGORY_SPECIAL);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (sunny)
            TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponentLeft, MOVE_HYPER_VOICE, target: playerLeft); }
    } SCENE {
        // sun activates
        if (sunny) {
            ABILITY_POPUP(playerLeft, ABILITY_FLOWER_GIFT);
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, playerLeft);
            MESSAGE("Cherrim transformed!");
        }
        // opponentLeft uses Hyper Voice
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HYPER_VOICE, opponentLeft);
        HP_BAR(playerLeft, captureDamage: &results[i].damageL);
        HP_BAR(playerRight, captureDamage: &results[i].damageR);
    } FINALLY {
        EXPECT_MUL_EQ(results[1].damageL, UQ_4_12(1.5), results[0].damageL);
        EXPECT_MUL_EQ(results[1].damageR, UQ_4_12(1.5), results[0].damageR);
    }
}

SINGLE_BATTLE_TEST("Flower Gift transforms Cherrim back when it switches out")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CHERRIM) { Ability(ABILITY_FLOWER_GIFT); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        // transforms in sun
        ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
        SWITCH_OUT_MESSAGE("Cherrim");
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_CHERRIM);
    }
}

SINGLE_BATTLE_TEST("Flower Gift transforms Cherrim back when it uses a move that forces it to switch out")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        PLAYER(SPECIES_CHERRIM) { Ability(ABILITY_FLOWER_GIFT); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_U_TURN); SEND_OUT(player, 1); }
    } SCENE {
        // transforms in sun
        ABILITY_POPUP(player, ABILITY_FLOWER_GIFT);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        MESSAGE("Cherrim transformed!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_U_TURN, player);
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_CHERRIM);
    }
}

DOUBLE_BATTLE_TEST("Flower Gift reverts Cherrim back after Teraform Zero clears weather")
{
    GIVEN {
        PLAYER(SPECIES_TERAPAGOS_TERASTAL);
        PLAYER(SPECIES_CHERRIM) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_GROUDON) { Ability(ABILITY_DROUGHT); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } SCENE {
        ABILITY_POPUP(opponentLeft, ABILITY_DROUGHT);
        ABILITY_POPUP(playerRight, ABILITY_FLOWER_GIFT);
        ABILITY_POPUP(playerLeft, ABILITY_TERAFORM_ZERO);
        ABILITY_POPUP(playerRight, ABILITY_FLOWER_GIFT);
    } THEN {
        EXPECT_EQ(playerRight->species, SPECIES_CHERRIM);
    }
}

SINGLE_BATTLE_TEST("Flower Gift does not transform Cherrim back to normal when suppressed if Cherrim is Dynamaxed")
{
    GIVEN {
        ASSUME(B_WEATHER_FORMS >= GEN_5);
        ASSUME(GetMoveEffect(MOVE_GASTRO_ACID) == EFFECT_GASTRO_ACID);
        PLAYER(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
    } SCENE {
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHERRIM_SUNSHINE);
    }
}

SINGLE_BATTLE_TEST("Flower Gift boosts nonnative physical output and special bulk only in sun", s16 attack, s16 special, s16 defense, s16 physical)
{
    bool32 sun;
    PARAMETRIZE { sun = FALSE; }
    PARAMETRIZE { sun = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (sun)
            TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SWIFT); }
        TURN { MOVE(player, MOVE_SWIFT); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].attack);
        HP_BAR(player, captureDamage: &results[i].defense);
        HP_BAR(opponent, captureDamage: &results[i].special);
        HP_BAR(player, captureDamage: &results[i].physical);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_GARCHOMP);
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].attack, UQ_4_12(1.5), results[1].attack);
        EXPECT_MUL_EQ(results[1].defense, UQ_4_12(1.5), results[0].defense);
        EXPECT_EQ(results[0].special, results[1].special);
        EXPECT_EQ(results[0].physical, results[1].physical);
    }
}

DOUBLE_BATTLE_TEST("Flower Gift lets a nonnative partner supply both modifiers", s16 attack, s16 defense)
{
    bool32 sun;
    PARAMETRIZE { sun = FALSE; }
    PARAMETRIZE { sun = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (sun)
            TURN { MOVE(playerRight, MOVE_SUNNY_DAY); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft);
               MOVE(opponentRight, MOVE_DRAGON_PULSE, target: playerLeft); }
    } SCENE {
        HP_BAR(opponentLeft, captureDamage: &results[i].attack);
        HP_BAR(playerLeft, captureDamage: &results[i].defense);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].attack, UQ_4_12(1.5), results[1].attack);
        EXPECT_MUL_EQ(results[1].defense, UQ_4_12(1.5), results[0].defense);
    }
}

SINGLE_BATTLE_TEST("Flower Gift tracks primal sun, weather replacement and natural expiration", s16 damage)
{
    enum Ability weather;
    bool32 replace = FALSE;
    PARAMETRIZE { weather = ABILITY_DAMP; }
    PARAMETRIZE { weather = ABILITY_DESOLATE_LAND; }
    PARAMETRIZE { weather = ABILITY_DROUGHT; replace = TRUE; }
    PARAMETRIZE { weather = ABILITY_DROUGHT; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(weather); }
    } WHEN {
        if (replace)
            TURN { MOVE(player, MOVE_RAIN_DANCE); }
        if (weather == ABILITY_DROUGHT && !replace) {
            for (u32 turn = 0; turn < 5; turn++)
                TURN {}
        }
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, UQ_4_12(1.5), results[1].damage);
        EXPECT_EQ(results[0].damage, results[2].damage);
        EXPECT_EQ(results[0].damage, results[3].damage);
    }
}

DOUBLE_BATTLE_TEST("Flower Gift stacks both modifiers independently for native, mixed and nonnative pairs", s16 attack, s16 defense)
{
    enum Species left, right;
    bool32 sunny;
    for (u32 pair = 0; pair < 4; pair++) {
        for (u32 sun = 0; sun < 2; sun++) {
            PARAMETRIZE {
                left = pair & 1 ? SPECIES_CHERRIM_OVERCAST : SPECIES_WOBBUFFET;
                right = pair & 2 ? SPECIES_CHERRIM_OVERCAST : SPECIES_WOBBUFFET;
                sunny = sun;
            }
        }
    }
    GIVEN {
        PLAYER(left) { Ability(ABILITY_FLOWER_GIFT); }
        PLAYER(right) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (sunny)
            TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); }
        TURN { MOVE(opponentLeft, MOVE_DRAGON_PULSE, target: playerRight); }
    } SCENE {
        HP_BAR(opponentLeft, captureDamage: &results[i].attack);
        HP_BAR(playerRight, captureDamage: &results[i].defense);
    } FINALLY {
        for (u32 j = 0; j < 8; j += 2) {
            EXPECT_MUL_EQ(results[j].attack, UQ_4_12(2.25), results[j + 1].attack);
            EXPECT_MUL_EQ(results[j + 1].defense, UQ_4_12(2.25), results[j].defense);
        }
    }
}

DOUBLE_BATTLE_TEST("Flower Gift checks the provider's Utility Umbrella and its suppression", s16 attack, s16 defense)
{
    enum Item provider, recipient;
    bool32 magicRoom = FALSE;
    PARAMETRIZE { provider = ITEM_UTILITY_UMBRELLA; recipient = ITEM_NONE; }
    PARAMETRIZE { provider = ITEM_NONE; recipient = ITEM_UTILITY_UMBRELLA; }
    PARAMETRIZE { provider = ITEM_UTILITY_UMBRELLA; recipient = ITEM_NONE; magicRoom = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Item(provider); }
        PLAYER(SPECIES_WOBBUFFET) { Item(recipient); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        if (magicRoom)
            TURN { MOVE(playerRight, MOVE_MAGIC_ROOM); }
        TURN { MOVE(playerRight, MOVE_SCRATCH, target: opponentLeft); }
        TURN { MOVE(opponentLeft, MOVE_DRAGON_PULSE, target: playerRight); }
    } SCENE {
        HP_BAR(opponentLeft, captureDamage: &results[i].attack);
        HP_BAR(playerRight, captureDamage: &results[i].defense);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].attack, UQ_4_12(1.5), results[1].attack);
        EXPECT_MUL_EQ(results[1].defense, UQ_4_12(1.5), results[0].defense);
        EXPECT_EQ(results[1].attack, results[2].attack);
        EXPECT_EQ(results[1].defense, results[2].defense);
    }
}

AI_SINGLE_BATTLE_TEST("Flower Gift uses projected sun for known Attack and Sp Def without changing live weather")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        struct AiCalcValues calc = { .move = MOVE_SCRATCH, .weather = B_WEATHER_NONE };
        u32 normal = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0).maximum;
        calc.weather = B_WEATHER_SUN_NORMAL;
        u32 sunny = AI_CalcDamage(&calc, B_BATTLER_1, B_BATTLER_0).maximum;
        EXPECT_GT(normal, 0);
        EXPECT_MUL_EQ(normal, UQ_4_12(1.5), sunny);
        calc.move = MOVE_SWIFT;
        sunny = AI_CalcDamage(&calc, B_BATTLER_0, B_BATTLER_1).maximum;
        calc.weather = B_WEATHER_RAIN_NORMAL;
        normal = AI_CalcDamage(&calc, B_BATTLER_0, B_BATTLER_1).maximum;
        EXPECT_GT(sunny, 0);
        EXPECT_MUL_EQ(sunny, UQ_4_12(1.5), normal);
        EXPECT_EQ(gBattleWeather, B_WEATHER_NONE);
    }
}
TEST("Flower Gift description fits the summary ability window")
{
    const u8 *description = gAbilitiesInfo[ABILITY_FLOWER_GIFT].description;
    const u32 width = 18 * 8;
    u32 font = GetFontIdToFit(description, FONT_NORMAL, 0, width);
    EXPECT_LE(GetStringWidth(font, description, 0), width);
}

DOUBLE_BATTLE_TEST("Flower Gift stops supporting an ally on switching or fainting and never boosts foes", s16 attack, s16 foe)
{
    enum Move action;
    PARAMETRIZE { action = MOVE_CELEBRATE; }
    PARAMETRIZE { action = MOVE_NONE; }
    PARAMETRIZE { action = MOVE_MEMENTO; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); }
        if (action == MOVE_NONE)
            PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); }
        if (action == MOVE_NONE)
            TURN { SWITCH(playerRight, 2); }
        else if (action == MOVE_MEMENTO)
            TURN { MOVE(playerRight, MOVE_MEMENTO, target: opponentRight); }
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); }
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft); }
    } SCENE {
        HP_BAR(opponentLeft, captureDamage: &results[i].attack);
        HP_BAR(playerLeft, captureDamage: &results[i].foe);
    } THEN {
        if (action == MOVE_MEMENTO)
            EXPECT(!IsBattlerAlive(B_BATTLER_2));
    } FINALLY {
        EXPECT_MUL_EQ(results[1].attack, UQ_4_12(1.5), results[0].attack);
        EXPECT_EQ(results[1].attack, results[2].attack);
        EXPECT_EQ(results[0].foe, results[1].foe);
        EXPECT_EQ(results[0].foe, results[2].foe);
    }
}

SINGLE_BATTLE_TEST("Flower Gift requires effective sun and an unsuppressed ability even with Ability Shield", s16 damage)
{
    enum Ability ability;
    bool32 shield = FALSE, acid = FALSE;
    PARAMETRIZE { ability = ABILITY_DAMP; }
    PARAMETRIZE { ability = ABILITY_AIR_LOCK; }
    PARAMETRIZE { ability = ABILITY_CLOUD_NINE; shield = TRUE; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; shield = TRUE; }
    PARAMETRIZE { ability = ABILITY_DAMP; acid = TRUE; }
    PARAMETRIZE { ability = ABILITY_DAMP; acid = TRUE; shield = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Item(shield ? ITEM_ABILITY_SHIELD : ITEM_NONE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        if (acid)
            TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[1].damage, UQ_4_12(1.5), results[0].damage);
        EXPECT_EQ(results[1].damage, results[2].damage);
        EXPECT_EQ(results[1].damage, results[3].damage);
        EXPECT_EQ(results[0].damage, results[4].damage);
        EXPECT_EQ(results[1].damage, results[5].damage);
        EXPECT_EQ(results[0].damage, results[6].damage);
    }
}

SINGLE_BATTLE_TEST("Flower Gift special bulk is breakable unless Ability Shield protects the holder", s16 damage)
{
    bool32 breaker, shield;
    PARAMETRIZE { breaker = FALSE; shield = FALSE; }
    PARAMETRIZE { breaker = TRUE;  shield = FALSE; }
    PARAMETRIZE { breaker = TRUE;  shield = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Item(shield ? ITEM_ABILITY_SHIELD : ITEM_NONE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(breaker ? ABILITY_MOLD_BREAKER : ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_SWIFT); }
    } SCENE {
        HP_BAR(player, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, UQ_4_12(1.5), results[1].damage);
        EXPECT_EQ(results[0].damage, results[2].damage);
    }
}

SINGLE_BATTLE_TEST("Flower Gift follows Skill Swap between opposing nonnative holders mid-sun")
{
    s16 before, after, foeBefore, foeAfter;
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SKILL_SWAP); }
        TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &before);
        HP_BAR(player, captureDamage: &foeBefore);
        HP_BAR(opponent, captureDamage: &after);
        HP_BAR(player, captureDamage: &foeAfter);
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_DAMP);
        EXPECT_EQ(opponent->ability, ABILITY_FLOWER_GIFT);
        EXPECT_MUL_EQ(after, UQ_4_12(1.5), before);
        EXPECT_MUL_EQ(foeBefore, UQ_4_12(1.5), foeAfter);
    }
}

SINGLE_BATTLE_TEST("Flower Gift benefits Overcast snapshots from Transform and Imposter as the original changes form", s16 attack, s16 defense)
{
    bool32 imposter, sun;
    PARAMETRIZE { imposter = FALSE; sun = FALSE; }
    PARAMETRIZE { imposter = FALSE; sun = TRUE; }
    PARAMETRIZE { imposter = TRUE;  sun = FALSE; }
    PARAMETRIZE { imposter = TRUE;  sun = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_CHERRIM_OVERCAST) { Ability(ABILITY_FLOWER_GIFT); Moves(MOVE_SUNNY_DAY, MOVE_CELEBRATE, MOVE_SCRATCH, MOVE_SWIFT); }
    } WHEN {
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        if (sun)
            TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, moveSlot: 2); }
        TURN { MOVE(opponent, MOVE_SWIFT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SCRATCH, player);
        HP_BAR(opponent, captureDamage: &results[i].attack);
        HP_BAR(player, captureDamage: &results[i].defense);
    } THEN {
        EXPECT_EQ(opponent->maxHP - opponent->hp, results[i].attack);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->ability, ABILITY_FLOWER_GIFT);
        EXPECT_EQ(player->species, SPECIES_CHERRIM_OVERCAST);
        EXPECT_EQ(opponent->species, sun ? SPECIES_CHERRIM_SUNSHINE : SPECIES_CHERRIM_OVERCAST);
    } FINALLY {
        for (u32 j = 0; j < 4; j += 2) {
            EXPECT_MUL_EQ(results[j].attack, UQ_4_12(1.5), results[j + 1].attack);
            EXPECT_MUL_EQ(results[j + 1].defense, UQ_4_12(1.5), results[j].defense);
        }
    }
}

DOUBLE_BATTLE_TEST("Flower Gift ally bonuses follow the actual Mega, Max or Tera provider ability", s16 attack, s16 defense)
{
    enum Gimmick gimmick;
    bool32 gmax = FALSE;
    u32 tera = TYPE_FIRE;
    PARAMETRIZE { gimmick = GIMMICK_MEGA; }
    PARAMETRIZE { gimmick = GIMMICK_DYNAMAX; gmax = TRUE; }
    PARAMETRIZE { gimmick = GIMMICK_DYNAMAX; }
    PARAMETRIZE { gimmick = GIMMICK_TERA; }
    PARAMETRIZE { gimmick = GIMMICK_TERA; tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_FLOWER_GIFT);
            if (gimmick == GIMMICK_MEGA) {
                Item(ITEM_CHARIZARDITE_X);
                FormAbility(SPECIES_CHARIZARD_MEGA_X, ABILITY_TOUGH_CLAWS);
            } else if (gmax) {
                GigantamaxFactor(TRUE);
                FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_BLAZE);
            } else if (gimmick == GIMMICK_TERA) {
                TeraType(tera);
            }
            Moves(MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerRight, MOVE_SUNNY_DAY); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: gimmick); }
        TURN { MOVE(playerRight, MOVE_SCRATCH, target: opponentLeft);
               MOVE(opponentRight, MOVE_DRAGON_PULSE, target: playerRight); }
    } SCENE {
        HP_BAR(opponentLeft, captureDamage: &results[i].attack);
        HP_BAR(playerRight, captureDamage: &results[i].defense);
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), gimmick);
        EXPECT_EQ(playerLeft->species, gimmick == GIMMICK_MEGA ? SPECIES_CHARIZARD_MEGA_X : gmax ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        EXPECT_EQ(playerLeft->ability, gimmick == GIMMICK_MEGA ? ABILITY_TOUGH_CLAWS : gmax ? ABILITY_BLAZE : ABILITY_FLOWER_GIFT);
    } FINALLY {
        EXPECT_EQ(results[0].attack, results[1].attack);
        EXPECT_EQ(results[0].defense, results[1].defense);
        for (u32 j = 2; j < 5; j++) {
            EXPECT_MUL_EQ(results[0].attack, UQ_4_12(1.5), results[j].attack);
            EXPECT_MUL_EQ(results[j].defense, UQ_4_12(1.5), results[0].defense);
        }
    }
}

SINGLE_BATTLE_TEST("Flower Gift follows the defensive stat selected for Psyshock and Swift in Wonder Room", s16 psy, s16 swift, s16 roomPsy, s16 roomSwift)
{
    bool32 sun;
    PARAMETRIZE { sun = FALSE; }
    PARAMETRIZE { sun = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Item(ITEM_HEAT_ROCK); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (sun)
            TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_PSYSHOCK); }
        TURN { MOVE(opponent, MOVE_SWIFT); }
        TURN { MOVE(player, MOVE_WONDER_ROOM); }
        TURN { MOVE(opponent, MOVE_PSYSHOCK); }
        TURN { MOVE(opponent, MOVE_SWIFT); }
    } SCENE {
        HP_BAR(player, captureDamage: &results[i].psy);
        HP_BAR(player, captureDamage: &results[i].swift);
        HP_BAR(player, captureDamage: &results[i].roomPsy);
        HP_BAR(player, captureDamage: &results[i].roomSwift);
    } FINALLY {
        EXPECT_EQ(results[0].psy, results[1].psy);
        EXPECT_MUL_EQ(results[1].swift, UQ_4_12(1.5), results[0].swift);
        EXPECT_MUL_EQ(results[1].roomPsy, UQ_4_12(1.5), results[0].roomPsy);
        EXPECT_EQ(results[0].roomSwift, results[1].roomSwift);
    }
}

AI_SINGLE_BATTLE_TEST("Flower Gift known sunny damage ranges include actual physical and special hits")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DROUGHT); Moves(MOVE_SWIFT); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWIFT); }
    } THEN {
        u32 physical = player->maxHP - player->hp;
        u32 special = opponent->maxHP - opponent->hp;
        EXPECT_GT(physical, 0);
        EXPECT_GT(special, 0);
        uq4_12_t effectiveness;
        struct SimulatedDamage attack = AI_CalcDamageSaveBattlers(MOVE_SCRATCH, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        struct SimulatedDamage defense = AI_CalcDamageSaveBattlers(MOVE_SWIFT, B_BATTLER_0, B_BATTLER_1, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_LE(attack.minimum, physical);
        EXPECT_LE(physical, attack.maximum);
        EXPECT_LE(defense.minimum, special);
        EXPECT_LE(special, defense.maximum);
    }
}

SINGLE_BATTLE_TEST("Flower Gift retains the physical category modifier for Body Press and Foul Play", s16 press, s16 foul)
{
    bool32 sun;
    PARAMETRIZE { sun = FALSE; }
    PARAMETRIZE { sun = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (sun)
            TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(player, MOVE_BODY_PRESS); }
        TURN { MOVE(player, MOVE_FOUL_PLAY); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].press);
        HP_BAR(opponent, captureDamage: &results[i].foul);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].press, UQ_4_12(1.5), results[1].press);
        EXPECT_MUL_EQ(results[0].foul, UQ_4_12(1.5), results[1].foul);
    }
}
