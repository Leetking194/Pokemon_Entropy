#include "global.h"
#include "test/battle.h"
#include "battle_ai_util.h"

ASSUMPTIONS
{
    ASSUME(GetMoveCategory(MOVE_AERIAL_ACE) == DAMAGE_CATEGORY_PHYSICAL);
}

SINGLE_BATTLE_TEST("Disguised Mimikyu doesn't lose 1/8 of its max HP upon changing to its busted form (Gen7)")
{
    enum Species species, newSpecies;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED;       newSpecies = SPECIES_MIMIKYU_BUSTED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; newSpecies = SPECIES_MIMIKYU_BUSTED_TOTEM; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AERIAL_ACE, opponent);
        NOT HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->species, newSpecies);
        EXPECT_EQ(player->hp, player->maxHP);
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu will lose 1/8 of its max HP upon changing to its busted form (Gen8+)")
{
    s16 disguiseDamage;
    enum Species species, newSpecies;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED;       newSpecies = SPECIES_MIMIKYU_BUSTED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; newSpecies = SPECIES_MIMIKYU_BUSTED_TOTEM; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AERIAL_ACE, opponent);
        ABILITY_POPUP(player, ABILITY_DISGUISE);
        HP_BAR(player, captureDamage: &disguiseDamage);
    } THEN {
        EXPECT_EQ(player->species, newSpecies);
        EXPECT_EQ(disguiseDamage, player->maxHP / 8);
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu takes no damage from a confusion hit and changes to its busted form")
{
    enum Species species, newSpecies;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED;       newSpecies = SPECIES_MIMIKYU_BUSTED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; newSpecies = SPECIES_MIMIKYU_BUSTED_TOTEM; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_CONFUSE_RAY) == EFFECT_CONFUSE);
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_CONFUSE_RAY); }
        TURN {}
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CONFUSE_RAY, opponent);
        ANIMATION(ANIM_TYPE_STATUS, B_ANIM_STATUS_CONFUSION, player);
        MESSAGE("Mimikyu became confused!");
        MESSAGE("Mimikyu is confused!");
        MESSAGE("It hurt itself in its confusion!");
        NOT HP_BAR(player);
        ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->species, newSpecies);
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu takes damage from secondary damage without breaking the disguise - Stealth Rock")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_STEALTH_ROCK) == EFFECT_STEALTH_ROCK);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_STEALTH_ROCK, opponent);
        HP_BAR(player);
        MESSAGE("Pointed stones dug into Mimikyu!");
    } THEN {
        EXPECT_EQ(player->species, species);
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu takes damage from secondary damage without breaking the disguise - Weather")
{
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_SANDSTORM) == EFFECT_WEATHER);
        ASSUME(GetMoveWeatherType(MOVE_SANDSTORM) == BATTLE_WEATHER_SANDSTORM);
        ASSUME(GetSpeciesType(SPECIES_GEODUDE, 0) == TYPE_ROCK || GetSpeciesType(SPECIES_GEODUDE, 1) == TYPE_ROCK);
        PLAYER(SPECIES_GEODUDE);
        PLAYER(SPECIES_MIMIKYU_DISGUISED) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_GEODUDE);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SANDSTORM); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SANDSTORM, opponent);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MIMIKYU_DISGUISED);
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu takes damage from Rocky Helmet without breaking the disguise")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; }
    GIVEN {
        ASSUME(gItemsInfo[ITEM_ROCKY_HELMET].holdEffect == HOLD_EFFECT_ROCKY_HELMET);
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_ROCKY_HELMET); }
    } WHEN {
        TURN { MOVE(player, MOVE_AERIAL_ACE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AERIAL_ACE, player);
        HP_BAR(opponent);
        ITEM_POPUP(opponent, ITEM_ROCKY_HELMET);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(player->species, species);
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu takes damage from Rough Skin without breaking the disguise")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_CARVANHA) { Ability(ABILITY_ROUGH_SKIN); }
    } WHEN {
        TURN { MOVE(player, MOVE_AERIAL_ACE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AERIAL_ACE, player);
        HP_BAR(opponent);
        ABILITY_POPUP(opponent, ABILITY_ROUGH_SKIN);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(player->species, species);
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu is ignored by Mold Breaker")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_PINSIR) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AERIAL_ACE, opponent);
        NOT ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->species, species);
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu's types revert back to Ghost/Fairy when Disguise is broken")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; }
    GIVEN {
        ASSUME(GetMoveType(MOVE_SHADOW_CLAW) == TYPE_GHOST);
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(opponent, MOVE_SHADOW_CLAW); }
    } SCENE {
        MESSAGE("The opposing Wobbuffet used Soak!");
        MESSAGE("Mimikyu transformed into the Water type!");
        MESSAGE("The opposing Wobbuffet used Scratch!");
        ABILITY_POPUP(player, ABILITY_DISGUISE);
        MESSAGE("The opposing Wobbuffet used Shadow Claw!");
        MESSAGE("It's super effective!");
    }
}

SINGLE_BATTLE_TEST("Disguised Mimikyu blocks a move after getting Gastro Acid Batton Passed")
{
    enum Species species, newSpecies;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED;       newSpecies = SPECIES_MIMIKYU_BUSTED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; newSpecies = SPECIES_MIMIKYU_BUSTED_TOTEM; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_BATON_PASS) == EFFECT_BATON_PASS);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(species) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_GASTRO_ACID); MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 1); }
        TURN { MOVE(opponent, MOVE_SHADOW_CLAW); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_GASTRO_ACID, opponent);
        MESSAGE("Wobbuffet's Ability was suppressed!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BATON_PASS, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SHADOW_CLAW, opponent);
        ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->species, newSpecies);
    }
}

SINGLE_BATTLE_TEST("Disguise does not break from a teammate's Wish")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_MIMIKYU_DISGUISED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM_DISGUISED; }
    GIVEN {
        ASSUME(GetMoveEffect(MOVE_WISH) == EFFECT_WISH);
        PLAYER(SPECIES_JIRACHI);
        PLAYER(species) { Ability(ABILITY_DISGUISE); HP(219); MaxHP(220); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_WISH); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WISH, player);
        NOT ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->species, species);
    }
}

SINGLE_BATTLE_TEST("Disguise retains native critical hit presentation and blocks the strike")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE, criticalHit: TRUE); }
    } SCENE {
        MESSAGE("A critical hit!");
        ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(player->species, SPECIES_MIMIKYU_BUSTED);
    }
}

SINGLE_BATTLE_TEST("Disguise blocks a delayed attack at impact after its user switches out")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_FUTURE_SIGHT; }
    PARAMETRIZE { move = MOVE_DOOM_DESIRE; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_MOLD_BREAKER); }
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); }
    } WHEN {
        TURN { MOVE(player, move); }
        TURN { SWITCH(player, 1); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_MIMIKYU_BUSTED);
        EXPECT_EQ(opponent->hp, opponent->maxHP);
    }
}

SINGLE_BATTLE_TEST("Disguise blocks exactly once without changing a non-native holder")
{
    u32 gen;
    enum Move move;
    PARAMETRIZE { gen = GEN_7; move = MOVE_SHADOW_CLAW; }
    PARAMETRIZE { gen = GEN_8; move = MOVE_BUG_BUZZ; }
    PARAMETRIZE { gen = GEN_9; move = MOVE_FISSURE; }
    PARAMETRIZE { gen = GEN_8; move = MOVE_DRAGON_RAGE; }

    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, gen);
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_DISGUISE); MaxHP(101); HP(101); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_DISGUISE);
        NOT ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE_DISGUISE, player);
        MESSAGE("Duskull's disguise was busted!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_DRAGON_RAGE, opponent);
        NOT ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_DUSKULL);
        EXPECT_EQ(player->hp, gen == GEN_7 ? 61 : 49);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP), player->hp);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_DUSKULL);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK), player->attack);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF), player->defense);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
        EXPECT_EQ((u32)gBattleStruct->partyState[B_TRAINER_PLAYER][0].timesGotHit, 2);
    }
}

SINGLE_BATTLE_TEST("Disguise preserves temporary typing and stages while contact and secondary effects resolve")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_DISGUISE); Item(ITEM_ROCKY_HELMET); MaxHP(96); HP(96); }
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
        EXPECT_EQ(player->hp, 84);
    }
}

SINGLE_BATTLE_TEST("Disguise requires the ability even on native forms")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_MIMIKYU; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); }
    } THEN {
        EXPECT_EQ(player->species, species);
        EXPECT(player->hp < player->maxHP);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise does not spend on immunity, miss, full protection or a fading Substitute")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_DISGUISE); MaxHP(120); HP(120); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(50); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(opponent, MOVE_HYDRO_PUMP, hit: FALSE); }
        TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
    } SCENE {
        MESSAGE("Duskull's substitute faded!");
        ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->hp, 75);
    }
}

SINGLE_BATTLE_TEST("Disguise stops only the first strike of a multihit or Parental Bond attack")
{
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { ability = ABILITY_DAMP; move = MOVE_DOUBLE_KICK; }
    PARAMETRIZE { ability = ABILITY_PARENTAL_BOND; move = MOVE_AERIAL_ACE; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_KANGASKHAN) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); }
    } WHEN {
        TURN { MOVE(player, move); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_DISGUISE);
        HP_BAR(opponent);
        NOT HP_BAR(opponent);
    } THEN {
        EXPECT(gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].disguiseSpent);
        EXPECT_EQ((u32)gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].timesGotHit, 2);
    }
}

SINGLE_BATTLE_TEST("Disguise distinguishes bypass, Ability Shield and suppression")
{
    enum Ability ability;
    enum Item item;
    enum Move move;
    bool32 bypass;
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; item = ITEM_NONE; move = MOVE_DRAGON_RAGE; bypass = TRUE; }
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; item = ITEM_ABILITY_SHIELD; move = MOVE_DRAGON_RAGE; bypass = FALSE; }
    PARAMETRIZE { ability = ABILITY_DAMP; item = ITEM_NONE; move = MOVE_SUNSTEEL_STRIKE; bypass = TRUE; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; item = ITEM_NONE; move = MOVE_DRAGON_RAGE; bypass = FALSE; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); Item(item); }
        OPPONENT(SPECIES_PINSIR) { Ability(ability); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(opponent, move); }
        TURN { SWITCH(opponent, 1); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
    } SCENE {
        if (bypass) {
            HP_BAR(player);
            ABILITY_POPUP(player, ABILITY_DISGUISE);
        } else {
            ABILITY_POPUP(player, ABILITY_DISGUISE);
            HP_BAR(player);
        }
    } THEN {
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise intercepts actual confusion self-damage on a status move")
{
    u32 gen;
    PARAMETRIZE { gen = GEN_7; }
    PARAMETRIZE { gen = GEN_8; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, gen);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); Speed(100); }
        OPPONENT(SPECIES_WYNAUT) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CONFUSE_RAY); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        MESSAGE("It hurt itself in its confusion!");
        ABILITY_POPUP(player, ABILITY_DISGUISE);
    } THEN {
        EXPECT_EQ(player->hp, gen == GEN_7 ? 160 : 140);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise breaking cost can KO through Endure and survival items")
{
    enum Species species;
    enum Item item;
    PARAMETRIZE { species = SPECIES_SHEDINJA; item = ITEM_FOCUS_SASH; }
    PARAMETRIZE { species = SPECIES_WOBBUFFET; item = ITEM_FOCUS_BAND; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(species) { Ability(ABILITY_DISGUISE); Item(item); HP(1); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_ENDURE); MOVE(opponent, MOVE_AERIAL_ACE); SEND_OUT(player, 1); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_DISGUISE);
        HP_BAR(player, damage: 1);
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP), 0);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise retains spent or unspent protection across fainting and revival")
{
    bool32 bypass, item;
    PARAMETRIZE { bypass = FALSE; item = FALSE; }
    PARAMETRIZE { bypass = FALSE; item = TRUE; }
    PARAMETRIZE { bypass = TRUE; item = FALSE; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(20); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_PINSIR) { Ability(bypass ? ABILITY_MOLD_BREAKER : ABILITY_DAMP); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); SEND_OUT(player, 1); }
        if (item) {
            TURN { USE_ITEM(player, ITEM_REVIVE, partyIndex: 0); SWITCH(opponent, 1); }
        } else {
            TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); SWITCH(opponent, 1); }
        }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_DRAGON_RAGE); }
    } THEN {
        EXPECT_EQ(player->hp, bypass ? 60 : 40);
    }
}

DOUBLE_BATTLE_TEST("Disguise resolves independently for both foes and an ally hit by Surf")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); }
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_DISGUISE); MaxHP(120); HP(120); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DISGUISE); MaxHP(80); HP(80); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SURF); }
    } THEN {
        EXPECT_EQ(playerLeft->hp, 140);
        EXPECT_EQ(playerRight->hp, 105);
        EXPECT_EQ(opponentRight->hp, 70);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][1].disguiseSpent);
        EXPECT(gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise remains spent after recovery and switching without transferring to another holder")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_U_TURN; }
    PARAMETRIZE { move = MOVE_BATON_PASS; }
    PARAMETRIZE { move = MOVE_ROAR; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); }
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_DISGUISE); MaxHP(80); Moves(MOVE_CELEBRATE); HP(80); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { MOVE(player, MOVE_RECOVER); }
        if (move == MOVE_ROAR) {
            TURN { MOVE(opponent, MOVE_ROAR); }
        } else {
            TURN { MOVE(player, move); SEND_OUT(player, 1); }
        }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_DRAGON_RAGE); }
    } THEN {
        EXPECT_EQ(player->hp, 120);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HP), 70);
    }
}

SINGLE_BATTLE_TEST("Disguise uses the current Mega ability and keeps prior consumption")
{
    enum Ability before, after;
    bool32 spent;
    PARAMETRIZE { before = ABILITY_BLAZE; after = ABILITY_DISGUISE; spent = FALSE; }
    PARAMETRIZE { before = ABILITY_DISGUISE; after = ABILITY_TOUGH_CLAWS; spent = FALSE; }
    PARAMETRIZE { before = ABILITY_DISGUISE; after = ABILITY_DISGUISE; spent = FALSE; }
    PARAMETRIZE { before = ABILITY_DISGUISE; after = ABILITY_DISGUISE; spent = TRUE; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_CHARIZARD) { Ability(before); FormAbility(SPECIES_CHARIZARD_MEGA_X, after); Item(ITEM_CHARIZARDITE_X); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (spent) {
            TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); MOVE(opponent, MOVE_DRAGON_RAGE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
        EXPECT_EQ(player->ability, after);
        EXPECT_EQ(player->maxHP - player->hp, spent || after != ABILITY_DISGUISE ? 40 : 0);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent == (after == ABILITY_DISGUISE));
    }
}

SINGLE_BATTLE_TEST("Disguise does not recharge on Gigantamax reversion after temporary ability loss")
{
    bool32 spent;
    PARAMETRIZE { spent = TRUE; }
    PARAMETRIZE { spent = FALSE; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_DISGUISE);
            FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_BLAZE);
            GigantamaxFactor(TRUE);
            DynamaxLevel(10);
            Moves(MOVE_TACKLE);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (spent) {
            TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        }
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { MOVE(player, MOVE_TACKLE); }
        TURN { MOVE(player, MOVE_TACKLE); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD);
        EXPECT_EQ(player->ability, ABILITY_DISGUISE);
        EXPECT_EQ(player->maxHP - player->hp, spent ? 60 : 20);
    }
}

SINGLE_BATTLE_TEST("Disguise uses non-Dynamax maximum HP during Dynamax")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); DynamaxLevel(10); Moves(MOVE_TACKLE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_DRAGON_RAGE); }
    } THEN {
        EXPECT_EQ(player->maxHP, 320);
        EXPECT_EQ(player->hp, 300);
    }
}

SINGLE_BATTLE_TEST("Disguise uses Tera immunity and leaves the Tera type intact")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); TeraType(TYPE_GROUND); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); MOVE(opponent, MOVE_THUNDERBOLT); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { MOVE(opponent, MOVE_THUNDERBOLT); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise catches partial Z and Max damage through Protect")
{
    enum Gimmick gimmick;
    PARAMETRIZE { gimmick = GIMMICK_Z_MOVE; }
    PARAMETRIZE { gimmick = GIMMICK_DYNAMAX; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); }
        OPPONENT(SPECIES_PINSIR) { Ability(ABILITY_DAMP); Moves(MOVE_TACKLE); Item(gimmick == GIMMICK_Z_MOVE ? ITEM_NORMALIUM_Z : ITEM_NONE); }
    } WHEN {
        TURN { MOVE(player, MOVE_PROTECT); MOVE(opponent, MOVE_TACKLE, gimmick: gimmick); }
    } THEN {
        EXPECT_EQ(player->hp, 140);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise cannot protect Transform or Imposter copies")
{
    bool32 imposter;
    PARAMETRIZE { imposter = TRUE; }
    PARAMETRIZE { imposter = FALSE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); Speed(50); Moves(MOVE_DRAGON_RAGE, MOVE_CELEBRATE); }
    } WHEN {
        if (!imposter) {
            TURN { MOVE(player, MOVE_TRANSFORM); }
        }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_DRAGON_RAGE); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->maxHP - player->hp, 40);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise history survives the holder's own Transform")
{
    bool32 spent;
    PARAMETRIZE { spent = TRUE; }
    PARAMETRIZE { spent = FALSE; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); Speed(100); }
        PLAYER(SPECIES_WYNAUT) { Speed(25); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); Speed(50); }
    } WHEN {
        if (spent) {
            TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        }
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_DRAGON_RAGE); }
    } THEN {
        EXPECT_EQ(player->hp, spent ? 80 : 120);
    }
}

AI_SINGLE_BATTLE_TEST("Disguise AI accounts for chipped HP, lethal cost, bypass, Ability Shield and multiple strikes without spending")
{
    enum Ability ability;
    enum Item item;
    u32 hp;
    bool32 safe;
    PARAMETRIZE { ability = ABILITY_DAMP; item = ITEM_NONE; hp = 21; safe = TRUE; }
    PARAMETRIZE { ability = ABILITY_DAMP; item = ITEM_NONE; hp = 20; safe = FALSE; }
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; item = ITEM_NONE; hp = 60; safe = FALSE; }
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; item = ITEM_ABILITY_SHIELD; hp = 60; safe = TRUE; }
    PARAMETRIZE { ability = ABILITY_PARENTAL_BOND; item = ITEM_NONE; hp = 60; safe = FALSE; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_PINSIR) { Ability(ability); Moves(MOVE_AERIAL_ACE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); Item(item); MaxHP(160); HP(hp); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(CanEndureHit(B_BATTLER_0, B_BATTLER_1, MOVE_AERIAL_ACE), safe);
        EXPECT_EQ(HasHPForDamagingSetup(B_BATTLER_1, B_BATTLER_0, 1), safe);
        EXPECT(!CanEndureHit(B_BATTLER_0, B_BATTLER_1, MOVE_DOUBLE_KICK));
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].disguiseSpent);
        EXPECT_EQ(opponent->hp, hp);
    }
}

SINGLE_BATTLE_TEST("Disguise checks delayed attacks at impact regardless of the last acting battler")
{
    enum Ability ability;
    u32 speed;
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; speed = 100; }
    PARAMETRIZE { ability = ABILITY_MOLD_BREAKER; speed = 25; }
    PARAMETRIZE { ability = ABILITY_DAMP; speed = 100; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ability); Speed(speed); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DISGUISE); Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_DOOM_DESIRE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT((opponent->hp == opponent->maxHP) == (ability != ABILITY_MOLD_BREAKER));
        EXPECT(gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].disguiseSpent == (ability != ABILITY_MOLD_BREAKER));
    }
}

AI_SINGLE_BATTLE_TEST("Disguise AI checks the candidate slot independently of the active spent holder")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_PINSIR) { Ability(ABILITY_DAMP); Moves(MOVE_AERIAL_ACE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DISGUISE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_AERIAL_ACE); }
    } THEN {
        EXPECT(!AI_DisguiseBlocksMove(B_BATTLER_0, B_BATTLER_1, PARTY_SLOT_0, MOVE_AERIAL_ACE));
        EXPECT(AI_DisguiseBlocksMove(B_BATTLER_0, B_BATTLER_1, PARTY_SLOT_1, MOVE_AERIAL_ACE));
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise breaking from confusion can cause a faint")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); HP(1); Speed(100); }
        PLAYER(SPECIES_WYNAUT) { Speed(20); }
        OPPONENT(SPECIES_WYNAUT) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CONFUSE_RAY); }
        TURN { MOVE(player, MOVE_CELEBRATE); SEND_OUT(player, 1); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_DISGUISE);
        MESSAGE("Wobbuffet fainted!");
    } THEN {
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

AI_SINGLE_BATTLE_TEST("Disguise AI saves a Z-Move for the second hit and ignores Mimikyu without Disguise")
{
    bool32 disguise;
    PARAMETRIZE { disguise = TRUE; }
    PARAMETRIZE { disguise = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_MIMIKYU) { Ability(disguise ? ABILITY_DISGUISE : ABILITY_DAMP); }
        OPPONENT(SPECIES_WOBBUFFET) { Item(ITEM_ELECTRIUM_Z); Moves(MOVE_THUNDERBOLT); }
    } WHEN {
        if (disguise) {
            TURN { EXPECT_MOVE(opponent, MOVE_THUNDERBOLT, gimmick: GIMMICK_NONE); }
        }
        TURN { EXPECT_MOVE(opponent, MOVE_THUNDERBOLT, gimmick: GIMMICK_Z_MOVE); }
    }
}

SINGLE_BATTLE_TEST("Disguise intercepts sound through Substitute without using the decoy")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); Speed(100); }
        OPPONENT(SPECIES_WYNAUT) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_BUG_BUZZ); }
    } THEN {
        EXPECT_EQ(player->hp, 120);
        EXPECT_EQ((u32)player->volatiles.substituteHP, 40);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise only blocks the first confusion hit")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); Speed(100); }
        OPPONENT(SPECIES_WYNAUT) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CONFUSE_RAY, WITH_RNG(RNG_CONFUSION_TURNS, 4)); }
        TURN { MOVE(player, MOVE_CELEBRATE, WITH_RNG(RNG_CONFUSION, TRUE)); }
        TURN { MOVE(player, MOVE_CELEBRATE, WITH_RNG(RNG_CONFUSION, TRUE)); }
    } SCENE {
        MESSAGE("It hurt itself in its confusion!");
        ABILITY_POPUP(player, ABILITY_DISGUISE);
        MESSAGE("It hurt itself in its confusion!");
        HP_BAR(player);
    } THEN {
        EXPECT(player->hp < player->maxHP);
    }
}

DOUBLE_BATTLE_TEST("Disguise distinguishes spent and intact allies during the same spread move")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); }
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_DRAGON_RAGE, target: playerRight); }
        TURN { MOVE(opponentLeft, MOVE_SWIFT); }
    } THEN {
        EXPECT_EQ(playerLeft->hp, playerLeft->maxHP);
        EXPECT(playerRight->hp < playerRight->maxHP);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][1].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise blocks Future Sight on the new target after both sides switch")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_PINSIR) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_FUTURE_SIGHT); }
        TURN { SWITCH(player, 1); SWITCH(opponent, 1); }
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][1].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise survives residual poison and consumes on a level-based hit")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_7);
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); }
        OPPONENT(SPECIES_WYNAUT) { Level(40); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_POISON_POWDER); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } SCENE {
        HP_BAR(player, damage: 20);
        ABILITY_POPUP(player, ABILITY_DISGUISE);
        HP_BAR(player, damage: 20);
    } THEN {
        EXPECT_EQ(player->hp, 120);
    }
}

SINGLE_BATTLE_TEST("Disguise does not charge breaking HP during an unrelated Relic Song form change")
{
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(SPECIES_MELOETTA_ARIA) {
            Ability(ABILITY_DISGUISE);
            FormAbility(SPECIES_MELOETTA_PIROUETTE, ABILITY_DISGUISE);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_RELIC_SONG); }
    } SCENE {
        MESSAGE("Meloetta transformed!");
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_DISGUISE);
            HP_BAR(player);
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_MELOETTA_PIROUETTE);
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise respects a signature Z-Move that bypasses abilities")
{
    GIVEN {
        PLAYER(SPECIES_SOLGALEO) { Item(ITEM_SOLGANIUM_Z); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DISGUISE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUNSTEEL_STRIKE, gimmick: GIMMICK_Z_MOVE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SEARING_SUNRAZE_SMASH, player);
        HP_BAR(opponent);
    } THEN {
        EXPECT(!gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].disguiseSpent);
    }
}

SINGLE_BATTLE_TEST("Disguise remains broken on revived native holders")
{
    enum Species species, busted;
    PARAMETRIZE { species = SPECIES_MIMIKYU; busted = SPECIES_MIMIKYU_BUSTED; }
    PARAMETRIZE { species = SPECIES_MIMIKYU_TOTEM; busted = SPECIES_MIMIKYU_BUSTED_TOTEM; }
    GIVEN {
        WITH_CONFIG(B_DISGUISE_HP_LOSS, GEN_8);
        PLAYER(species) { Ability(ABILITY_DISGUISE); HP(1); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_AERIAL_ACE); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_AERIAL_ACE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_DISGUISE);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_REVIVAL_BLESSING, player);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_AERIAL_ACE, opponent);
        NOT ABILITY_POPUP(player, ABILITY_DISGUISE);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(player->species, busted);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
    }
}
