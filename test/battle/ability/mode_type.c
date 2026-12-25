#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "battle_terastal.h"

#define PLAYER_MODE ((u32)gBattleStruct->battlerState[B_BATTLER_0].virtualMode)

SINGLE_BATTLE_TEST("Mode types replace earlier additions unless the grant is already present")
{
    enum Species species;
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { species = SPECIES_SNORLAX; ability = ABILITY_ZEN_MODE; move = MOVE_TRICK_OR_TREAT; }
    PARAMETRIZE { species = SPECIES_GARCHOMP; ability = ABILITY_RAGE_MODE; move = MOVE_FORESTS_CURSE; }
    PARAMETRIZE { species = SPECIES_CHARIZARD; ability = ABILITY_RAGE_MODE; move = MOVE_TRICK_OR_TREAT; }
    PARAMETRIZE { species = SPECIES_STARMIE; ability = ABILITY_ZEN_MODE; move = MOVE_FORESTS_CURSE; }
    GIVEN {
        PLAYER(species) { Ability(ability); MaxHP(160); HP(120); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); }
    } WHEN {
        TURN { MOVE(opponent, move); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, opponent);
        ABILITY_POPUP(player, ability);
    } THEN {
        EXPECT_EQ(player->types[0], GetSpeciesType(species, 0));
        EXPECT_EQ(player->types[1], GetSpeciesType(species, 1));
        if (species == SPECIES_CHARIZARD || species == SPECIES_STARMIE) {
            EXPECT_EQ(PLAYER_MODE, species == SPECIES_CHARIZARD ? VIRTUAL_RAGE : VIRTUAL_ZEN);
            EXPECT_EQ(player->types[2], move == MOVE_FORESTS_CURSE ? TYPE_GRASS : TYPE_GHOST);
        } else {
            EXPECT_EQ(PLAYER_MODE, ability == ABILITY_ZEN_MODE ? VIRTUAL_ZEN_OWNS_PSYCHIC : VIRTUAL_RAGE_OWNS_FIRE);
            EXPECT_EQ(player->types[2], ability == ABILITY_ZEN_MODE ? TYPE_PSYCHIC : TYPE_FIRE);
        }
    }
}

SINGLE_BATTLE_TEST("Mode types relinquish displaced typing until a fresh crossing without losing stats")
{
    enum Move move = MOVE_NONE;
    u32 phase = 0;
    for (u32 j = 0; j < 3; j++) {
        PARAMETRIZE { phase = j; move = MOVE_TRICK_OR_TREAT; }
        PARAMETRIZE { phase = j; move = MOVE_FORESTS_CURSE; }
    }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(160); HP(80); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); }
    } WHEN {
        TURN { MOVE(opponent, move); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        if (phase >= 1)
            TURN { MOVE(player, MOVE_RECOVER); }
        if (phase == 2)
            TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
    } THEN {
        EXPECT_EQ(PLAYER_MODE, phase == 0 ? VIRTUAL_RAGE : phase == 1 ? VIRTUAL_MODE_INACTIVE : VIRTUAL_RAGE_OWNS_FIRE);
        EXPECT_EQ(player->types[2], phase == 2 ? TYPE_FIRE : move == MOVE_TRICK_OR_TREAT ? TYPE_GHOST : TYPE_GRASS);
        EXPECT_EQ(player->speed > GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPEED), phase != 1);
    }
}

SINGLE_BATTLE_TEST("Mode types treat identical Reflect Type writes and preexisting copied slots as independent")
{
    bool32 active, heal;
    PARAMETRIZE { active = TRUE; heal = FALSE; }
    PARAMETRIZE { active = FALSE; heal = FALSE; }
    PARAMETRIZE { active = TRUE; heal = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(200); HP(active ? 100 : 150); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_RAGE_MODE); Level(50); HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_REFLECT_TYPE); }
        if (!active)
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (heal)
            TURN { MOVE(player, MOVE_RECOVER); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_PSYCHIC);
        EXPECT_EQ(player->types[2], TYPE_FIRE);
        EXPECT_EQ(PLAYER_MODE, heal ? VIRTUAL_MODE_INACTIVE : VIRTUAL_RAGE);
        EXPECT_EQ((u32)gBattleStruct->battlerState[B_BATTLER_1].virtualMode, VIRTUAL_RAGE_OWNS_FIRE);
    }
}

SINGLE_BATTLE_TEST("Mode types keep Zen stats after Soak or Magic Powder replaces all types")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SOAK; }
    PARAMETRIZE { move = MOVE_MAGIC_POWDER; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } THEN {
        EXPECT_EQ(player->types[0], move == MOVE_SOAK ? TYPE_WATER : TYPE_PSYCHIC);
        EXPECT_EQ(player->types[1], player->types[0]);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_ZEN);
        EXPECT_GT(player->defense, GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_DEF));
    }
}

SINGLE_BATTLE_TEST("Mode types distinguish Burn Up from independent Electric removal and Conversion")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_BURN_UP; }
    PARAMETRIZE { move = MOVE_DOUBLE_SHOCK; }
    PARAMETRIZE { move = MOVE_CONVERSION; }
    GIVEN {
        PLAYER(SPECIES_RAICHU) { Ability(ABILITY_RAGE_MODE); HP(1); Moves(MOVE_SURF, move); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(2000); HP(2000); }
    } WHEN {
        TURN { MOVE(player, move); }
        TURN {}
    } THEN {
        EXPECT_EQ(player->types[0], move == MOVE_BURN_UP ? TYPE_ELECTRIC : move == MOVE_DOUBLE_SHOCK ? TYPE_MYSTERY : TYPE_WATER);
        EXPECT_EQ(player->types[2], move == MOVE_DOUBLE_SHOCK ? TYPE_FIRE : TYPE_MYSTERY);
        EXPECT_EQ(PLAYER_MODE, move == MOVE_DOUBLE_SHOCK ? VIRTUAL_RAGE_OWNS_FIRE : VIRTUAL_RAGE);
    }
}

// Exercise the damage pipeline on a fixed post-roll input, isolating STAB
// from the stat transformation, random roll and opponent's weaknesses.
static s32 ModeDamage(enum Type type, enum Ability ability)
{
    struct DamageContext ctx = {
        .battlerAtk = B_BATTLER_0,
        .battlerDef = B_BATTLER_1,
        .move = MOVE_SWIFT,
        .moveType = type,
        .typeEffectivenessModifier = UQ_4_12(1.0),
    };
    ctx.abilities[B_BATTLER_0] = ability;
    return ApplyModifiersAfterDmgRoll(&ctx, 100);
}

static uq4_12_t ModeEffectiveness(enum Type type)
{
    struct DamageContext ctx = {
        .battlerAtk = B_BATTLER_1,
        .battlerDef = B_BATTLER_0,
        .move = MOVE_SWIFT,
        .moveType = type,
    };
    return CalcTypeEffectivenessMultiplier(&ctx);
}

SINGLE_BATTLE_TEST("Mode types dynamically change four STABs and matching Tera power across both edges")
{
    enum Type tera = TYPE_NONE;
    u32 phase = 0;
    for (u32 j = 0; j <= 3; j++) {
        PARAMETRIZE { tera = TYPE_WATER; phase = j; }
        PARAMETRIZE { tera = TYPE_FIRE; phase = j; }
    }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(200); HP(150); TeraType(tera); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        if (phase >= 1)
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (phase >= 2)
            TURN { MOVE(player, MOVE_RECOVER); }
        if (phase == 3) {
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        }
    } THEN {
        bool32 active = phase % 2;
        EXPECT_EQ(PLAYER_MODE, active ? VIRTUAL_RAGE_OWNS_FIRE : VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(ModeDamage(TYPE_DRAGON, player->ability), 150);
        EXPECT_EQ(ModeDamage(TYPE_GROUND, player->ability), 150);
        EXPECT_EQ(ModeDamage(TYPE_WATER, player->ability), tera == TYPE_WATER ? 150 : 100);
        EXPECT_EQ(ModeDamage(TYPE_FIRE, player->ability), (tera == TYPE_FIRE ? 150 : 100) + 50 * active);
        // Synthetic modifier control. No second ability is assigned to the holder.
        EXPECT_EQ(ModeDamage(tera, ABILITY_ADAPTABILITY), tera == TYPE_FIRE && active ? 225 : 200);
        EXPECT_EQ(ModeDamage(TYPE_DRAGON, ABILITY_ADAPTABILITY), 150);
        enum Type types[3];
        GetBattlerTypes(B_BATTLER_0, FALSE, types);
        for (u32 i = 0; i < 3; i++)
            EXPECT_EQ(types[i], tera);
        EXPECT_EQ(ModeEffectiveness(TYPE_ELECTRIC), tera == TYPE_WATER ? UQ_4_12(2.0) : UQ_4_12(1.0));
    }
}

SINGLE_BATTLE_TEST("Mode types retain Stellar expenditure across removal and fresh activation")
{
    u32 phase = 0;
    for (u32 j = 0; j <= 4; j++)
        PARAMETRIZE { phase = j; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(200); HP(150); TeraType(TYPE_STELLAR); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); MaxHP(2000); HP(2000); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        if (phase >= 1)
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (phase >= 2)
            TURN { MOVE(player, MOVE_EMBER); }
        if (phase >= 3)
            TURN { MOVE(player, MOVE_RECOVER); }
        if (phase == 4) {
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        }
    } THEN {
        bool32 active = phase == 1 || phase == 2 || phase == 4;
        EXPECT_EQ(IsTypeStellarBoosted(B_BATTLER_0, TYPE_FIRE), phase < 2);
        EXPECT_EQ(ModeDamage(TYPE_FIRE, player->ability), phase == 0 ? 120 : phase == 1 ? 200 : active ? 150 : 100);
        EXPECT_EQ(ModeEffectiveness(TYPE_ICE), active ? UQ_4_12(2.0) : UQ_4_12(4.0));
        EXPECT_EQ(ModeEffectiveness(TYPE_ELECTRIC), UQ_4_12(0.0));
    }
}

SINGLE_BATTLE_TEST("Mode types survive blocked changes and Tera after activation")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SOAK; }
    PARAMETRIZE { move = MOVE_TRICK_OR_TREAT; }
    PARAMETRIZE { move = MOVE_FORESTS_CURSE; }
    PARAMETRIZE { move = MOVE_MAGIC_POWDER; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); HP(1); TeraType(TYPE_WATER); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        TURN { MOVE(opponent, move); }
    } SCENE {
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_ZEN_OWNS_PSYCHIC);
        EXPECT_EQ(player->types[2], TYPE_PSYCHIC);
        EXPECT_EQ(ModeDamage(TYPE_PSYCHIC, player->ability), 150);
    }
}

SINGLE_BATTLE_TEST("Mode types use each distinct type once for extreme effectiveness and immunity")
{
    enum Species species;
    enum Type type;
    uq4_12_t expected;
    PARAMETRIZE { species = SPECIES_FROSMOTH; type = TYPE_ROCK; expected = UQ_4_12(8.0); }
    PARAMETRIZE { species = SPECIES_FLAPPLE; type = TYPE_GRASS; expected = UQ_4_12(0.125); }
    PARAMETRIZE { species = SPECIES_GARCHOMP; type = TYPE_ELECTRIC; expected = UQ_4_12(0.0); }
    PARAMETRIZE { species = SPECIES_FLAREON; type = TYPE_WATER; expected = UQ_4_12(2.0); }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_RAGE_MODE); HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(ModeEffectiveness(type), expected);
    }
}

AI_SINGLE_BATTLE_TEST("Mode types retain live ownership during AI damage previews")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_ICE_BEAM, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(2.0));
        EXPECT_EQ(player->types[2], TYPE_FIRE);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_RAGE_OWNS_FIRE);
    }
}

SINGLE_BATTLE_TEST("Mode types preserve an owned addition when a duplicate move fails")
{
    enum Species species;
    enum Move move;
    PARAMETRIZE { species = SPECIES_GENGAR; move = MOVE_TRICK_OR_TREAT; }
    PARAMETRIZE { species = SPECIES_LEAFEON; move = MOVE_FORESTS_CURSE; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ZEN_MODE); HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_ZEN_OWNS_PSYCHIC);
        EXPECT_EQ(player->types[2], TYPE_PSYCHIC);
    }
}

SINGLE_BATTLE_TEST("Mode types add Fire after Stealth Rock applies neutral entry damage")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_SNORLAX) { Ability(ABILITY_RAGE_MODE); MaxHP(160); HP(80); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { SWITCH(player, 1); }
    } SCENE {
        HP_BAR(player, damage: 20);
        ABILITY_POPUP(player, ABILITY_RAGE_MODE);
    } THEN {
        EXPECT_EQ(player->hp, 60);
        EXPECT_EQ(ModeEffectiveness(TYPE_ROCK), UQ_4_12(2.0));
    }
}

SINGLE_BATTLE_TEST("Mode types keep a move-owned addition on legal ability loss")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(opponent, MOVE_SIMPLE_BEAM); }
    } THEN {
        bool32 retained = gAbilitiesInfo[ABILITY_ZEN_MODE].cantBeOverwritten;
        EXPECT_EQ(player->ability, retained ? ABILITY_ZEN_MODE : ABILITY_SIMPLE);
        EXPECT_EQ(PLAYER_MODE, retained ? VIRTUAL_ZEN : VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->types[2], TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("Mode types release only owned Psychic on healing without restoring an overwritten slot")
{
    GIVEN {
        PLAYER(SPECIES_SNORLAX) { Ability(ABILITY_ZEN_MODE); MaxHP(160); HP(120); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_FORESTS_CURSE); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        TURN { MOVE(player, MOVE_RECOVER); }
    } SCENE {
        MESSAGE("Zen Mode triggered!");
        MESSAGE("Zen Mode ended!");
    } THEN {
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->types[0], TYPE_NORMAL);
        EXPECT_EQ(player->types[1], TYPE_NORMAL);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
    }
}
