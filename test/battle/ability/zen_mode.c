#include "global.h"
#include "test/battle.h"
#include "text.h"

SINGLE_BATTLE_TEST("Zen Mode switches Darmanitan's form when damage settles at half HP or less")
{
    enum Species standardSpecies, zenSpecies;
    enum Ability ability;
    PARAMETRIZE { standardSpecies = SPECIES_DARMANITAN_STANDARD;       zenSpecies = SPECIES_DARMANITAN_ZEN;       ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { standardSpecies = SPECIES_DARMANITAN_GALAR_STANDARD; zenSpecies = SPECIES_DARMANITAN_GALAR_ZEN; ability = ABILITY_RAGE_MODE; }

    GIVEN {
        ASSUME(GetSpeciesBaseHP(standardSpecies) == 105);
        ASSUME(GetSpeciesBaseHP(zenSpecies) == 105);
        PLAYER(standardSpecies)
        {
            Ability(ability);
            HP((GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP) / 2) + 1);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
            TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SCRATCH); }
    } SCENE {
        MESSAGE("Darmanitan used Celebrate!");
        MESSAGE("The opposing Wobbuffet used Scratch!");
        HP_BAR(player);
        ABILITY_POPUP(player, ability);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        if (ability == ABILITY_RAGE_MODE)
            MESSAGE("Rage Mode triggered!");
        else
            MESSAGE("Zen Mode triggered!");
    } THEN {
        EXPECT_LT(player->hp, player->maxHP / 2);
        EXPECT_EQ(player->ability, ability);
        EXPECT_EQ(player->species, zenSpecies);
        EXPECT_EQ(player->types[0], ability == ABILITY_ZEN_MODE ? TYPE_FIRE : TYPE_ICE);
        EXPECT_EQ(player->types[1], ability == ABILITY_ZEN_MODE ? TYPE_PSYCHIC : TYPE_FIRE);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("Zen Mode switches Darmanitan's form to Standard when swapped out")
{
    enum Species standardSpecies, zenSpecies;
    enum Ability ability;
    PARAMETRIZE { standardSpecies = SPECIES_DARMANITAN_STANDARD;       zenSpecies = SPECIES_DARMANITAN_ZEN;       ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { standardSpecies = SPECIES_DARMANITAN_GALAR_STANDARD; zenSpecies = SPECIES_DARMANITAN_GALAR_ZEN; ability = ABILITY_RAGE_MODE; }

    GIVEN {
        ASSUME(GetSpeciesBaseHP(standardSpecies) == 105);
        ASSUME(GetSpeciesBaseHP(zenSpecies) == 105);
        PLAYER(standardSpecies)
        {
            Ability(ability);
            HP(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP) / 2);
        }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 0); MOVE(opponent, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ability);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        if (ability == ABILITY_RAGE_MODE)
            MESSAGE("Rage Mode triggered!");
        else
            MESSAGE("Zen Mode triggered!");
        MESSAGE("Darmanitan used Celebrate!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        MESSAGE("Go! Wobbuffet!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        MESSAGE("Go! Darmanitan!");
        ABILITY_POPUP(player, ability);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        if (ability == ABILITY_RAGE_MODE)
            MESSAGE("Rage Mode triggered!");
        else
            MESSAGE("Zen Mode triggered!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
    } THEN {
        EXPECT_LE(player->hp, player->maxHP / 2);
        EXPECT_EQ(player->ability, ability);
        EXPECT_EQ(player->species, zenSpecies);
    }
}

SINGLE_BATTLE_TEST("Zen Mode switches Darmanitan's form when HP is healed above half")
{
    enum Species standardSpecies, zenSpecies;
    enum Ability ability;
    PARAMETRIZE { standardSpecies = SPECIES_DARMANITAN_STANDARD;       zenSpecies = SPECIES_DARMANITAN_ZEN;       ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { standardSpecies = SPECIES_DARMANITAN_GALAR_STANDARD; zenSpecies = SPECIES_DARMANITAN_GALAR_ZEN; ability = ABILITY_RAGE_MODE; }

    GIVEN {
        ASSUME(GetSpeciesBaseHP(standardSpecies) == 105);
        ASSUME(GetSpeciesBaseHP(zenSpecies) == 105);
        PLAYER(standardSpecies)
        {
            Ability(ability);
            HP(GetMonData(&PLAYER_PARTY[0], MON_DATA_MAX_HP) / 2);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_HEAL_PULSE); }
    } SCENE {
        ABILITY_POPUP(player, ability);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        if (ability == ABILITY_RAGE_MODE)
            MESSAGE("Rage Mode triggered!");
        else
            MESSAGE("Zen Mode triggered!");
        MESSAGE("Darmanitan used Celebrate!");
        MESSAGE("The opposing Wobbuffet used Celebrate!");
        MESSAGE("Darmanitan used Celebrate!");
        MESSAGE("The opposing Wobbuffet used Heal Pulse!");
        HP_BAR(player);
        ABILITY_POPUP(player, ability);
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_FORM_CHANGE, player);
        if (ability == ABILITY_RAGE_MODE)
            MESSAGE("Rage Mode ended!");
        else
            MESSAGE("Zen Mode ended!");
    } THEN {
        EXPECT_GT(player->hp, player->maxHP / 2);
        EXPECT_EQ(player->ability, ability);
        EXPECT_EQ(player->species, standardSpecies);
    }
}

TEST("Zen Mode and Rage Mode preserve the ability ID boundary and manipulation rules")
{
    EXPECT_EQ(ABILITY_ZEN_MODE, 161);
    EXPECT_EQ(ABILITY_AS_ONE_ICE_RIDER, 266);
    EXPECT_EQ(ABILITY_AS_ONE_SHADOW_RIDER, 267);
    EXPECT_EQ(ABILITY_314, 314);
    EXPECT_EQ(ABILITY_317, 317);
    EXPECT_EQ(ABILITY_AURA_GUARD, 319);
    EXPECT_EQ(ABILITIES_COUNT_GEN9, 320);
    EXPECT_EQ(ABILITY_RAGE_MODE, 320);
    EXPECT_EQ(ABILITIES_COUNT, 321);

    const enum Ability abilities[] = {ABILITY_ZEN_MODE, ABILITY_RAGE_MODE};
    for (u32 i = 0; i < ARRAY_COUNT(abilities); i++)
    {
        const struct AbilityInfo *info = &gAbilitiesInfo[abilities[i]];
        const u32 width = 18 * 8;
        u32 font = GetFontIdToFit(info->description, FONT_NORMAL, 0, width);
        EXPECT_LE(GetStringWidth(font, info->description, 0), width);
        EXPECT_EQ(info->aiRating, 5);
        EXPECT(!info->cantBeCopied);
        EXPECT(!info->cantBeTraced);
        EXPECT(info->cantBeSwapped == (B_UPDATED_ABILITY_DATA >= GEN_7));
        EXPECT(info->cantBeSuppressed == (B_UPDATED_ABILITY_DATA >= GEN_7));
        EXPECT(info->cantBeOverwritten == (B_UPDATED_ABILITY_DATA >= GEN_7));
        EXPECT(info->failsOnImposter);
    }
}

TEST("Zen Mode and Rage Mode occupy only their regional Darmanitan hidden slots")
{
    // Include disabled records without passing them through SanitizeSpeciesId.
    for (enum Species species = SPECIES_NONE + 1; species < NUM_SPECIES; species++)
    {
        bool32 unova = species == SPECIES_DARMANITAN_STANDARD || species == SPECIES_DARMANITAN_ZEN;
        bool32 galar = species == SPECIES_DARMANITAN_GALAR_STANDARD || species == SPECIES_DARMANITAN_GALAR_ZEN;
        if (unova || galar)
        {
            EXPECT_EQ(gSpeciesInfo[species].abilities[0], unova ? ABILITY_SHEER_FORCE : ABILITY_GORILLA_TACTICS);
            EXPECT_EQ(gSpeciesInfo[species].abilities[1], ABILITY_NONE);
            EXPECT_EQ(gSpeciesInfo[species].abilities[2], unova ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE);
        }
        else
        {
            for (u32 slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
            {
                enum Ability ability = gSpeciesInfo[species].abilities[slot];
                EXPECT_NE(ability, ABILITY_ZEN_MODE);
                EXPECT_NE(ability, ABILITY_RAGE_MODE);
            }
        }
    }
}

SINGLE_BATTLE_TEST("Zen Mode and Rage Mode never select a native form in the opposite region")
{
    enum Species species;
    enum Ability ability;
    PARAMETRIZE { species = SPECIES_DARMANITAN_STANDARD;       ability = ABILITY_RAGE_MODE; }
    PARAMETRIZE { species = SPECIES_DARMANITAN_GALAR_STANDARD; ability = ABILITY_ZEN_MODE; }

    GIVEN {
        PLAYER(species) { Ability(ability); HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->species, species);
        EXPECT_EQ(player->ability, ability);
    }
}
