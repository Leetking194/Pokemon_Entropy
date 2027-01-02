#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "battle_terastal.h"
#include "text.h"

#include "battle_main.h"
#include "battle_dynamax.h"
#include "battle_z_move.h"
#include "battle_public_types.h"

TEST("RKS System summary, native item refresh and family boundaries")
{
    static const struct {
        enum Item item;
        enum Type type;
        enum Species form;
    } cases[] = {
        { ITEM_FIRE_MEMORY, TYPE_FIRE, SPECIES_SILVALLY_FIRE },
        { ITEM_WATER_MEMORY, TYPE_WATER, SPECIES_SILVALLY_WATER },
        { ITEM_ELECTRIC_MEMORY, TYPE_ELECTRIC, SPECIES_SILVALLY_ELECTRIC },
        { ITEM_GRASS_MEMORY, TYPE_GRASS, SPECIES_SILVALLY_GRASS },
        { ITEM_ICE_MEMORY, TYPE_ICE, SPECIES_SILVALLY_ICE },
        { ITEM_FIGHTING_MEMORY, TYPE_FIGHTING, SPECIES_SILVALLY_FIGHTING },
        { ITEM_POISON_MEMORY, TYPE_POISON, SPECIES_SILVALLY_POISON },
        { ITEM_GROUND_MEMORY, TYPE_GROUND, SPECIES_SILVALLY_GROUND },
        { ITEM_FLYING_MEMORY, TYPE_FLYING, SPECIES_SILVALLY_FLYING },
        { ITEM_PSYCHIC_MEMORY, TYPE_PSYCHIC, SPECIES_SILVALLY_PSYCHIC },
        { ITEM_BUG_MEMORY, TYPE_BUG, SPECIES_SILVALLY_BUG },
        { ITEM_ROCK_MEMORY, TYPE_ROCK, SPECIES_SILVALLY_ROCK },
        { ITEM_GHOST_MEMORY, TYPE_GHOST, SPECIES_SILVALLY_GHOST },
        { ITEM_DRAGON_MEMORY, TYPE_DRAGON, SPECIES_SILVALLY_DRAGON },
        { ITEM_DARK_MEMORY, TYPE_DARK, SPECIES_SILVALLY_DARK },
        { ITEM_STEEL_MEMORY, TYPE_STEEL, SPECIES_SILVALLY_STEEL },
        { ITEM_FAIRY_MEMORY, TYPE_FAIRY, SPECIES_SILVALLY_FAIRY },
    };
    EXPECT_EQ(ARRAY_COUNT(cases), 17);
    struct FormChangeContext ctx = { .currentSpecies = SPECIES_SILVALLY, .ability = ABILITY_RKS_SYSTEM, .method = FORM_CHANGE_ITEM_HOLD };
    struct BattlePokemon preview = { .species = SPECIES_GARCHOMP, .ability = ABILITY_RKS_SYSTEM };
    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        ctx.heldItem = preview.item = cases[i].item;
        ctx.currentSpecies = GetFormChangeTargetSpecies_Internal(ctx);
        EXPECT_EQ(ctx.currentSpecies, cases[i].form);
        EXPECT_EQ(GetSpeciesType(ctx.currentSpecies, 0), cases[i].type);
        EXPECT_EQ(GetMultitypeType(ctx.currentSpecies, ctx.ability, ctx.heldItem), TYPE_NONE);
        EXPECT_EQ(GetMultitypeType(SPECIES_ARCEUS, ctx.ability, ctx.heldItem), cases[i].type);
        EXPECT_EQ(GetMultitypeType(preview.species, ABILITY_MULTITYPE, ctx.heldItem), TYPE_NONE);
        preview.types[2] = TYPE_GHOST;
        SetInitialMonTypes(&preview);
        EXPECT_EQ(preview.types[0], cases[i].type);
        EXPECT_EQ(preview.types[1], cases[i].type);
        EXPECT_EQ(preview.types[2], TYPE_MYSTERY);
        EXPECT_EQ(preview.species, SPECIES_GARCHOMP);
    }
    EXPECT_EQ(GetMultitypeType(SPECIES_SILVALLY, ABILITY_MULTITYPE, ITEM_FLAME_PLATE), TYPE_FIRE);
    ctx.heldItem = ITEM_NONE;
    ctx.method = FORM_CHANGE_BEGIN_BATTLE;
    EXPECT_EQ(GetFormChangeTargetSpecies_Internal(ctx), SPECIES_SILVALLY_FAIRY);
    ctx.method = FORM_CHANGE_ITEM_HOLD;
    EXPECT_EQ(GetFormChangeTargetSpecies_Internal(ctx), SPECIES_SILVALLY);
    ctx.heldItem = ITEM_FLAME_PLATE;
    EXPECT_EQ(GetFormChangeTargetSpecies_Internal(ctx), SPECIES_SILVALLY);
    ctx.ability = ABILITY_DAMP;
    EXPECT_EQ(GetFormChangeTargetSpecies_Internal(ctx), SPECIES_SILVALLY_FAIRY);
}

TEST("RKS System description fits the summary window")
{
    const u8 *desc = gAbilitiesInfo[ABILITY_RKS_SYSTEM].description;
    u32 font = GetFontIdToFit(desc, FONT_NORMAL, 0, 18 * 8);
    DebugPrintf("A013 font %d width %d battle %d party %d battler %d", font, GetStringWidth(font, desc, 0), sizeof(struct BattleStruct), sizeof(struct PartyState), sizeof(struct BattlerState));
    EXPECT_LE(GetStringWidth(font, desc, 0), 18 * 8);
}

SINGLE_BATTLE_TEST("RKS System excludes empty slots, unrelated items, Normalium and signature crystals")
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_LEFTOVERS; }
    PARAMETRIZE { item = ITEM_NORMALIUM_Z; }
    PARAMETRIZE { item = ITEM_PIKANIUM_Z; }
    PARAMETRIZE { item = ITEM_FLAME_PLATE; }
    PARAMETRIZE { item = ITEM_FIRIUM_Z; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(item); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
    }
}

SINGLE_BATTLE_TEST("RKS System replaces both slots before rocks and Spikes and does not Baton Pass")
{
    bool32 pass;
    PARAMETRIZE { pass = FALSE; }
    PARAMETRIZE { pass = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIGHTING_MEMORY); HP(160); MaxHP(160); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { MOVE(opponent, MOVE_SPIKES); }
        TURN { SWITCH(player, 1); }
        if (pass)
            TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 0); }
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HP), 130);
        EXPECT_EQ(GetPublicDefense(0).core[0], pass ? TYPE_PSYCHIC : TYPE_FIGHTING);
        EXPECT_EQ(player->types[0], pass ? TYPE_PSYCHIC : TYPE_FIGHTING);
        EXPECT_EQ(player->types[1], player->types[0]);
    }
}

SINGLE_BATTLE_TEST("RKS System gives Flying immunity and STAB while Forecast independently adapts")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FLYING_MEMORY); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); MOVE(opponent, MOVE_EARTHQUAKE); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(opponent->types[0], TYPE_WATER);
        EXPECT(!IsBattlerGrounded(B_BATTLER_0, ABILITY_RKS_SYSTEM, HOLD_EFFECT_MEMORY));
        struct DamageContext ctx = { .battlerAtk = B_BATTLER_0, .move = MOVE_GUST, .moveType = TYPE_FLYING };
        EXPECT_EQ(GetSameTypeAttackBonusModifier(&ctx), UQ_4_12(1.5));
        ctx.moveType = TYPE_DRAGON;
        EXPECT_EQ(GetSameTypeAttackBonusModifier(&ctx), UQ_4_12(1.0));
    }
}

SINGLE_BATTLE_TEST("RKS System protects only its own Memory against Knock Off, exchange, theft, destruction and Fling")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_KNOCK_OFF; }
    PARAMETRIZE { move = MOVE_TRICK; }
    PARAMETRIZE { move = MOVE_SWITCHEROO; }
    PARAMETRIZE { move = MOVE_THIEF; }
    PARAMETRIZE { move = MOVE_CORROSIVE_GAS; }
    PARAMETRIZE { move = MOVE_FLING; }
    PARAMETRIZE { move = MOVE_COVET; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); }
        OPPONENT(SPECIES_WYNAUT) { Item((move == MOVE_THIEF || move == MOVE_COVET) ? ITEM_NONE : ITEM_WATER_MEMORY); }
    } WHEN {
        if (move == MOVE_FLING)
            TURN { MOVE(player, MOVE_FLING); }
        else
            TURN { MOVE(opponent, move); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_FIRE_MEMORY);
        EXPECT_EQ(opponent->item, (move == MOVE_THIEF || move == MOVE_COVET) ? ITEM_NONE : ITEM_WATER_MEMORY);
        EXPECT(CanBattlerGetOrLoseItem(B_BATTLER_1, B_BATTLER_0, ITEM_WATER_MEMORY));
        EXPECT(!CanBattlerGetOrLoseItem(B_BATTLER_0, B_BATTLER_1, ITEM_FIRE_MEMORY));
    }
}

SINGLE_BATTLE_TEST("RKS System permits knocking off an unrelated item and the other side's Memory")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_MULTITYPE); Item(ITEM_FIRE_MEMORY); }
    } WHEN {
        TURN { MOVE(player, MOVE_KNOCK_OFF); MOVE(opponent, MOVE_KNOCK_OFF); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_NONE);
        EXPECT_EQ(opponent->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("RKS System preserves raw typing while suppression makes Multi-Attack Normal", s16 damage)
{
    enum Move move;
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_MAGIC_ROOM; }
    PARAMETRIZE { move = MOVE_EMBARGO; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); }
        OPPONENT(SPECIES_VENUSAUR);
    } WHEN {
        TURN { MOVE(opponent, move); }
        TURN { MOVE(player, MOVE_MULTI_ATTACK); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT(!CanBattlerGetOrLoseItem(0, 1, ITEM_FIRE_MEMORY));
        EXPECT_EQ(GetBattlerHoldEffect(B_BATTLER_0), move == MOVE_CELEBRATE ? HOLD_EFFECT_MEMORY : HOLD_EFFECT_NONE);
    } FINALLY {
        EXPECT_GT(results[0].damage, 2 * results[1].damage);
        EXPECT_EQ(results[1].damage, results[2].damage);
    }
}

SINGLE_BATTLE_TEST("RKS System blocks overwrite, copying, suppression and Reflect Type targeting")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SOAK; }
    PARAMETRIZE { move = MOVE_MAGIC_POWDER; }
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_SKILL_SWAP; }
    PARAMETRIZE { move = MOVE_ROLE_PLAY; }
    PARAMETRIZE { move = MOVE_REFLECT_TYPE; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(opponent->types[0], TYPE_PSYCHIC);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_RKS_SYSTEM);
        EXPECT_EQ(opponent->ability, ABILITY_DAMP);
    }
}

SINGLE_BATTLE_TEST("RKS System Burn Up and Double Shock leave typeless or independently added types through unrelated events")
{
    enum Move move, extra;
    PARAMETRIZE { move = MOVE_BURN_UP; extra = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_DOUBLE_SHOCK; extra = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_BURN_UP; extra = MOVE_FORESTS_CURSE; }
    PARAMETRIZE { move = MOVE_DOUBLE_SHOCK; extra = MOVE_TRICK_OR_TREAT; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(move == MOVE_BURN_UP ? ITEM_FIRE_MEMORY : ITEM_ELECTRIC_MEMORY); }
        OPPONENT(SPECIES_WYNAUT) { HP(900); MaxHP(900); }
    } WHEN {
        TURN { MOVE(opponent, extra); }
        TURN { MOVE(player, move); }
        TURN { MOVE(player, move); }
        TURN { MOVE(opponent, MOVE_MAGIC_ROOM); MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(opponent, MOVE_EMBARGO); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, move, player);
        NONE_OF { ANIMATION(ANIM_TYPE_MOVE, move, player); }
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_MYSTERY);
        EXPECT_EQ(player->types[1], TYPE_MYSTERY);
        EXPECT_EQ(player->types[2], extra == MOVE_CELEBRATE ? TYPE_MYSTERY : extra == MOVE_FORESTS_CURSE ? TYPE_GRASS : TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("RKS System restores spent Fire on reentry unless frozen typeless by Stellar")
{
    bool32 tera;
    PARAMETRIZE { tera = TRUE; }
    PARAMETRIZE { tera = FALSE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); TeraType(TYPE_STELLAR); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_BURN_UP); }
        if (tera)
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->types[0], tera ? TYPE_MYSTERY : TYPE_FIRE);
        EXPECT_EQ(player->types[1], player->types[0]);
    }
}

SINGLE_BATTLE_TEST("RKS System allows Reflect Type as user and keeps the result through ordinary Dynamax")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); Moves(MOVE_REFLECT_TYPE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_BULBASAUR);
    } WHEN {
        TURN { MOVE(player, MOVE_REFLECT_TYPE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_GRASS);
        EXPECT_EQ(player->types[1], TYPE_POISON);
    }
}

SINGLE_BATTLE_TEST("RKS System reevaluates a revived slot and leaves permanent party species intact")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { HP(1); Ability(ABILITY_RKS_SYSTEM); Item(ITEM_WATER_MEMORY); }
        PLAYER(SPECIES_PAWMOT) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_RKS_SYSTEM);
        ABILITY_POPUP(player, ABILITY_MULTITYPE);
        MESSAGE("Pawmot is the Fire type!");
        ABILITY_POPUP(player, ABILITY_RKS_SYSTEM);
        MESSAGE("Duskull is the Water type!");
    } THEN {
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_WATER);
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_DUSKULL);
        EXPECT_EQ(GetSpeciesType(SPECIES_DUSKULL, 0), TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("RKS System copied by Transform and Imposter retains the target snapshot despite a different Memory")
{
    bool32 imposter;
    PARAMETRIZE { imposter = TRUE; }
    PARAMETRIZE { imposter = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Item(ITEM_WATER_MEMORY); Moves(MOVE_CELEBRATE, MOVE_TRANSFORM); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); Moves(MOVE_CELEBRATE, MOVE_MULTI_ATTACK); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { SWITCH(player, 1); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, MOVE_CELEBRATE); SWITCH(opponent, 1); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_RKS_SYSTEM);
        NONE_OF { ABILITY_POPUP(player, ABILITY_RKS_SYSTEM); }
    } THEN {
        SetTypeBeforeUsingMove(MOVE_MULTI_ATTACK, 0, player->ability, GetBattlerHoldEffect(0));
        EXPECT_EQ(GetBattleMoveType(MOVE_MULTI_ATTACK), TYPE_WATER);
        EXPECT_EQ(GetMaxMove(0, MOVE_MULTI_ATTACK), MOVE_MAX_GEYSER);
        EXPECT(!CanBattlerGetOrLoseItem(0, 1, ITEM_WATER_MEMORY));
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_FIRE);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->ability, ABILITY_RKS_SYSTEM);
        EXPECT_EQ(player->item, ITEM_WATER_MEMORY);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("RKS System handles Mega Stone gain and loss using the new form's pair")
{
    bool32 gain;
    PARAMETRIZE { gain = TRUE; }
    PARAMETRIZE { gain = FALSE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(gain ? ABILITY_BLAZE : ABILITY_RKS_SYSTEM); Item(ITEM_CHARIZARDITE_X); FormAbility(SPECIES_CHARIZARD_MEGA_X, gain ? ABILITY_RKS_SYSTEM : ABILITY_TOUGH_CLAWS); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
        EXPECT_EQ(player->ability, gain ? ABILITY_RKS_SYSTEM : ABILITY_TOUGH_CLAWS);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_DRAGON);
    }
}

SINGLE_BATTLE_TEST("RKS System handles Gigantamax gain, loss, retention and expiry with added Ghost")
{
    enum Ability before, after;
    bool32 expire = FALSE;
    PARAMETRIZE { before = ABILITY_RKS_SYSTEM; after = ABILITY_RKS_SYSTEM; }
    PARAMETRIZE { before = ABILITY_RKS_SYSTEM; after = ABILITY_BLAZE; }
    PARAMETRIZE { before = ABILITY_BLAZE; after = ABILITY_RKS_SYSTEM; }
    PARAMETRIZE { before = ABILITY_RKS_SYSTEM; after = ABILITY_BLAZE; expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(before); Item(ITEM_WATER_MEMORY); GigantamaxFactor(TRUE); FormAbility(SPECIES_CHARIZARD_GMAX, after); Moves(MOVE_TACKLE); }
        OPPONENT(SPECIES_WYNAUT) { MaxHP(900); HP(900); Defense(500); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_TACKLE); }
            TURN { MOVE(player, MOVE_TACKLE); }
        }
    } THEN {
        EXPECT_EQ(player->species, expire ? SPECIES_CHARIZARD : SPECIES_CHARIZARD_GMAX);
        if (player->ability == ABILITY_RKS_SYSTEM)
        {
            EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_WATER);
            EXPECT_EQ(GetPublicDefense(0).added, TYPE_GHOST);
        }
        EXPECT_EQ(player->ability, expire ? before : after);
        EXPECT_EQ(player->types[0], player->ability == ABILITY_RKS_SYSTEM ? TYPE_WATER : TYPE_FIRE);
        EXPECT_EQ(player->types[1], player->ability == ABILITY_RKS_SYSTEM ? TYPE_WATER : TYPE_FLYING);
        EXPECT_EQ(player->types[2], TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("RKS System Memory holder uses consecutive Burn Up under matching and Stellar Tera only")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_FIRE; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    PARAMETRIZE { tera = TYPE_WATER; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); TeraType(tera); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(900); HP(900); Defense(500); SpDefense(500); }
    } WHEN {
        TURN { MOVE(player, MOVE_BURN_UP, gimmick: GIMMICK_TERA); }
        TURN { MOVE(player, MOVE_BURN_UP); }
    } SCENE {
        if (tera == TYPE_WATER) {
            NONE_OF { ANIMATION(ANIM_TYPE_MOVE, MOVE_BURN_UP, player); }
            MESSAGE("But it failed!");
            MESSAGE("But it failed!");
        } else {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_BURN_UP, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_BURN_UP, player);
        }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("RKS System activates on a newly received Memory and protects it from a second transfer")
{
    enum Move transfer;
    PARAMETRIZE { transfer = MOVE_TRICK; }
    PARAMETRIZE { transfer = MOVE_BESTOW; }
    PARAMETRIZE { transfer = MOVE_THIEF; }
    PARAMETRIZE { transfer = MOVE_COVET; }
    PARAMETRIZE { transfer = MOVE_SWITCHEROO; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_RKS_SYSTEM); }
        OPPONENT(SPECIES_WYNAUT) { Item(ITEM_FIRE_MEMORY); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        if (transfer == MOVE_BESTOW)
            TURN { MOVE(opponent, MOVE_BESTOW); }
        else
            TURN { MOVE(player, transfer); }
        TURN { MOVE(player, MOVE_TRICK); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_FIRE_MEMORY);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_FIRE);
        EXPECT_EQ(player->types[2], TYPE_GHOST);
        EXPECT_EQ(opponent->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("RKS System Conversion and Conversion 2 survive a weather change")
{
    bool32 second;
    PARAMETRIZE { second = FALSE; }
    PARAMETRIZE { second = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); Moves(MOVE_WATER_GUN, MOVE_CONVERSION, MOVE_CONVERSION_2); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(2); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_OMINOUS_WIND); MOVE(player, second ? MOVE_CONVERSION_2 : MOVE_CONVERSION); }
        TURN { MOVE(opponent, MOVE_RAIN_DANCE); }
    } THEN {
        if (second)
            EXPECT(player->types[0] == TYPE_DARK || player->types[0] == TYPE_NORMAL);
        else
            EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[1], player->types[0]);
    }
}

SINGLE_BATTLE_TEST("RKS System Roost grounds Flying Memory only for its own turn")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FLYING_MEMORY); HP(100); MaxHP(200); Speed(2); }
        OPPONENT(SPECIES_WYNAUT) { Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROOST); MOVE(opponent, MOVE_MUD_SLAP); }
        TURN { MOVE(opponent, MOVE_MUD_SLAP); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_ROOST, player);
        HP_BAR(player);
        HP_BAR(player);
        MESSAGE("It doesn't affect Wobbuffet…");
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("RKS System Mega Rayquaza evaluates its retained Memory against the resulting ability")
{
    enum Ability before, after;
    PARAMETRIZE { before = ABILITY_RKS_SYSTEM; after = ABILITY_RKS_SYSTEM; }
    PARAMETRIZE { before = ABILITY_RKS_SYSTEM; after = ABILITY_DELTA_STREAM; }
    PARAMETRIZE { before = ABILITY_AIR_LOCK; after = ABILITY_RKS_SYSTEM; }
    PARAMETRIZE { before = ABILITY_MULTITYPE; after = ABILITY_RKS_SYSTEM; }
    PARAMETRIZE { before = ABILITY_RKS_SYSTEM; after = ABILITY_MULTITYPE; }
    GIVEN {
        PLAYER(SPECIES_RAYQUAZA) { Moves(MOVE_DRAGON_ASCENT, MOVE_CELEBRATE); Item(ITEM_FAIRY_MEMORY); Ability(before); FormAbility(SPECIES_RAYQUAZA_MEGA, after); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_RKS_SYSTEM);
        NONE_OF { ABILITY_POPUP(player, ABILITY_RKS_SYSTEM); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_RAYQUAZA_MEGA);
        if (after == ABILITY_RKS_SYSTEM)
            EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_FAIRY);
        EXPECT_EQ(player->types[0], after == ABILITY_RKS_SYSTEM ? TYPE_FAIRY : TYPE_DRAGON);
        EXPECT_EQ(player->types[1], after == ABILITY_RKS_SYSTEM ? TYPE_FAIRY : TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("RKS System Tera reentry preserves original STAB, defensive precedence and spent Stellar boost")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_WATER; }
    PARAMETRIZE { tera = TYPE_FIRE; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); TeraType(tera); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER, gimmick: GIMMICK_TERA); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_RKS_SYSTEM);
        if (tera == TYPE_STELLAR)
            ABILITY_POPUP(player, ABILITY_RKS_SYSTEM);
        NONE_OF { ABILITY_POPUP(player, ABILITY_RKS_SYSTEM); }
    } THEN {
        enum Type types[3];
        EXPECT_EQ(GetPublicDefense(0).core[0], tera == TYPE_WATER ? TYPE_WATER : TYPE_FIRE);
        GetBattlerTypes(B_BATTLER_0, FALSE, types);
        EXPECT_EQ(types[0], tera == TYPE_WATER ? TYPE_WATER : TYPE_FIRE);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_FIRE);
        struct DamageContext ctx = { .battlerAtk = B_BATTLER_0, .moveType = TYPE_FIRE };
        EXPECT_EQ(GetTeraMultiplier(&ctx), tera == TYPE_FIRE ? UQ_4_12(2.0) : UQ_4_12(1.5));
        ctx.moveType = TYPE_WATER;
        EXPECT_EQ(GetTeraMultiplier(&ctx), tera == TYPE_STELLAR ? UQ_4_12(1.2) : tera == TYPE_WATER ? UQ_4_12(1.5) : UQ_4_12(1.0));
    }
}

AI_SINGLE_BATTLE_TEST("RKS System AI projects a revived Charizard's Memory before lethal rocks without altering active types")
{
    bool32 plate;
    PARAMETRIZE { plate = TRUE; }
    PARAMETRIZE { plate = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_SLUGMA) { Moves(MOVE_STEALTH_ROCK); }
        OPPONENT(SPECIES_PAWMOT) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { HP(0); MaxHP(200); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_CHARIZARD) { HP(0); MaxHP(300); Ability(ABILITY_RKS_SYSTEM); Item(plate ? ITEM_WATER_MEMORY : ITEM_NONE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_STEALTH_ROCK); }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
        EXPECT_EQ(AI_SelectRevivalBlessingMon(B_BATTLER_1), plate ? PARTY_SLOT_2 : PARTY_SLOT_1);
        EXPECT_EQ(opponent->species, SPECIES_PAWMOT);
        EXPECT_EQ(opponent->types[0], TYPE_ELECTRIC);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_1], PARTY_SLOT_0);
    }
}

AI_SINGLE_BATTLE_TEST("RKS System AI recognizes resistance, immunity and Memory protection without changing the target")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FLYING_MEMORY); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_VINE_WHIP, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(0.5));
        AI_CalcDamageSaveBattlers(MOVE_MUD_SLAP, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(0.0));
        EXPECT(!AI_CanBattlerGetOrLoseItem(B_BATTLER_0, B_BATTLER_1, ITEM_FLYING_MEMORY));
        EXPECT_EQ(player->item, ITEM_FLYING_MEMORY);
        EXPECT_EQ(player->types[0], TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("RKS System Gigantamax retention and loss preserve a prior independent type replacement")
{
    enum Ability after;
    PARAMETRIZE { after = ABILITY_BLAZE; }
    PARAMETRIZE { after = ABILITY_RKS_SYSTEM; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_WATER_MEMORY); GigantamaxFactor(TRUE); FormAbility(SPECIES_CHARIZARD_GMAX, after); Moves(MOVE_REFLECT_TYPE, MOVE_TACKLE); }
        OPPONENT(SPECIES_BULBASAUR) { MaxHP(900); HP(900); }
    } WHEN {
        TURN { MOVE(player, MOVE_REFLECT_TYPE); }
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_GMAX);
        EXPECT_EQ(player->ability, after);
        EXPECT_EQ(player->types[0], TYPE_GRASS);
        EXPECT_EQ(player->types[1], TYPE_POISON);
    }
}

SINGLE_BATTLE_TEST("RKS System survives Neutralizing Gas and blocks Trace without an Ability Shield")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_TRACE; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_RKS_SYSTEM);
        EXPECT_EQ(opponent->ability, ability);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

AI_SINGLE_BATTLE_TEST("RKS System AI item checks respect an unrevealed Memory")
{
    enum Item memory;
    PARAMETRIZE { memory = ITEM_FLYING_MEMORY; }
    PARAMETRIZE { memory = ITEM_FIRE_MEMORY; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_ABILITY_OMNISCIENCE);
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_RKS_SYSTEM); Item(memory); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
        enum Type announced = memory == ITEM_FIRE_MEMORY ? TYPE_FIRE : TYPE_FLYING;
        EXPECT_EQ(GetPublicDefense(0).core[0], announced);
        uq4_12_t known;
        AI_CalcDamageSaveBattlers(MOVE_MUD_SLAP, 1, 0, &known, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(known, memory == ITEM_FIRE_MEMORY ? UQ_4_12(2.0) : UQ_4_12(0.0));
        // Recreate the pre-announcement projection for the private control.
        RetireBattlerPresentation(0);
        PublishBattlerIntroduction(0, SPECIES_WYNAUT);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_PSYCHIC);
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_MUD_SLAP, 1, 0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(1.0));
        EXPECT_EQ(player->types[0], memory == ITEM_FIRE_MEMORY ? TYPE_FIRE : TYPE_FLYING);
        EXPECT_EQ(gAiLogicData->abilities[B_BATTLER_0], ABILITY_RKS_SYSTEM);
        EXPECT(AI_CanBattlerGetOrLoseItem(B_BATTLER_0, B_BATTLER_1, memory));
        EXPECT(!CanBattlerGetOrLoseItem(B_BATTLER_0, B_BATTLER_1, memory));
    }
}

SINGLE_BATTLE_TEST("RKS System and independent Multi-Attack, Judgment and Z eligibility")
{
    enum Ability ability = ABILITY_RKS_SYSTEM;
    enum Item item;
    PARAMETRIZE { item = ITEM_FIRE_MEMORY; }
    PARAMETRIZE { item = ITEM_FIRE_MEMORY; ability = ABILITY_DAMP; }
    PARAMETRIZE { item = ITEM_FLAME_PLATE; }
    PARAMETRIZE { item = ITEM_FLAME_PLATE; ability = ABILITY_DAMP; }
    PARAMETRIZE { item = ITEM_NORMALIUM_Z; }
    PARAMETRIZE { item = ITEM_FIRIUM_Z; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ability); Item(item); Moves(MOVE_MULTI_ATTACK, MOVE_JUDGMENT); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->types[0], item == ITEM_FIRE_MEMORY && ability == ABILITY_RKS_SYSTEM ? TYPE_FIRE : TYPE_DRAGON);
        SetTypeBeforeUsingMove(MOVE_MULTI_ATTACK, 0, ability, GetBattlerHoldEffect(0));
        EXPECT_EQ(GetBattleMoveType(MOVE_MULTI_ATTACK), item == ITEM_FIRE_MEMORY ? TYPE_FIRE : TYPE_NORMAL);
        SetTypeBeforeUsingMove(MOVE_JUDGMENT, 0, ability, GetBattlerHoldEffect(0));
        EXPECT_EQ(GetBattleMoveType(MOVE_JUDGMENT), item == ITEM_FLAME_PLATE ? TYPE_FIRE : TYPE_NORMAL);
        EXPECT_EQ(GetMaxMove(0, MOVE_MULTI_ATTACK), item == ITEM_FIRE_MEMORY ? MOVE_MAX_FLARE : MOVE_MAX_STRIKE);
        EXPECT_EQ(GetMaxMove(0, MOVE_JUDGMENT), item == ITEM_FLAME_PLATE ? MOVE_MAX_FLARE : MOVE_MAX_STRIKE);
        EXPECT_EQ(GetUsableZMove(0, MOVE_MULTI_ATTACK), item == ITEM_NORMALIUM_Z ? MOVE_BREAKNECK_BLITZ : MOVE_NONE);
    }
}

SINGLE_BATTLE_TEST("RKS System uses Breakneck Blitz without crystal typing")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_NORMALIUM_Z); Moves(MOVE_MULTI_ATTACK); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(900); MaxHP(900); }
    } WHEN {
        TURN { MOVE(player, MOVE_MULTI_ATTACK, gimmick: GIMMICK_Z_MOVE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_BREAKNECK_BLITZ, player);
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
    }
}

SINGLE_BATTLE_TEST("RKS System denies Knock Off power only for its own Memory", s16 damage)
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_RKS_SYSTEM; }
    PARAMETRIZE { ability = ABILITY_DAMP; }
    GIVEN {
        PLAYER(SPECIES_CHARMANDER) { Ability(ability); Item(ITEM_FIRE_MEMORY); HP(500); MaxHP(500); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_KNOCK_OFF); }
    } SCENE {
        HP_BAR(player, captureDamage: &results[i].damage);
    } THEN {
        EXPECT_EQ(player->item, ability == ABILITY_RKS_SYSTEM ? ITEM_FIRE_MEMORY : ITEM_NONE);
    } FINALLY {
        EXPECT_GT(results[1].damage, results[0].damage);
    }
}

SINGLE_BATTLE_TEST("RKS System prevents Magician and Pickpocket stealing a Memory")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_MAGICIAN; }
    PARAMETRIZE { ability = ABILITY_PICKPOCKET; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_TACKLE); MOVE(opponent, MOVE_TACKLE); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_FIRE_MEMORY);
        EXPECT_EQ(opponent->item, ITEM_NONE);
    }
}

DOUBLE_BATTLE_TEST("RKS System applies a Symbiosis Memory and follows Ally Switch")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_ROOM_SERVICE); }
        PLAYER(SPECIES_ORANGURU) { Ability(ABILITY_SYMBIOSIS); Item(ITEM_FIRE_MEMORY); }
        OPPONENT(SPECIES_KIRLIA);
        OPPONENT(SPECIES_SHUCKLE);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_TRICK_ROOM); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
    } THEN {
        EXPECT_EQ(playerRight->species, SPECIES_WOBBUFFET);
        EXPECT_EQ(playerRight->types[0], TYPE_FIRE);
        EXPECT_EQ(playerRight->item, ITEM_FIRE_MEMORY);
        EXPECT_EQ(playerLeft->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("RKS System keeps a move edit on identical assignment but resets on new receipt")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_REFLECT_TYPE); }
    } THEN {
        GiveBattlerItem(0, ITEM_FIRE_MEMORY);
        EXPECT_EQ(player->types[0], TYPE_PSYCHIC);
        EXPECT(gBattleStruct->battlerState[0].multitypeOverridden);
        GiveBattlerItem(0, ITEM_WATER_MEMORY);
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT(!gBattleStruct->battlerState[0].multitypeOverridden);
    }
}

TEST("RKS System only repairs consistent permanent slots and respects injected forms")
{
    // Synthetic permanent replacement slots, without changing species assignments.
    EXPECT(CanRestoreNormalItemForm(SPECIES_SILVALLY, ABILITY_DAMP, ABILITY_DAMP));
    EXPECT(!CanRestoreNormalItemForm(SPECIES_SILVALLY, ABILITY_DAMP, ABILITY_STATIC));
    EXPECT(!CanRestoreNormalItemForm(SPECIES_SILVALLY, ABILITY_NONE, ABILITY_NONE));
    EXPECT(!CanRestoreNormalItemForm(SPECIES_SILVALLY, ABILITY_RKS_SYSTEM, ABILITY_RKS_SYSTEM));
    EXPECT(!CanRestoreNormalItemForm(SPECIES_ARCEUS, ABILITY_MULTITYPE, ABILITY_MULTITYPE));
    EXPECT(!CanRestoreNormalItemForm(SPECIES_CHARIZARD, ABILITY_DAMP, ABILITY_DAMP));

    struct Pokemon mon;
    CreateMon(&mon, SPECIES_SILVALLY_FIRE, 50, 0, OTID_STRUCT_PLAYER_ID);
    TryFormChange(&mon, FORM_CHANGE_BEGIN_BATTLE, B_TRAINER_PLAYER);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_SPECIES), SPECIES_SILVALLY_FIRE);
    TryFormChange(&mon, FORM_CHANGE_ITEM_HOLD, B_TRAINER_PLAYER);
    EXPECT_EQ(GetMonData(&mon, MON_DATA_SPECIES), SPECIES_SILVALLY);
}

SINGLE_BATTLE_TEST("RKS System native form protection survives an unrelated battle ability")
{
    GIVEN {
        PLAYER(SPECIES_SILVALLY_WATER) { Ability(ABILITY_DAMP); Item(ITEM_WATER_MEMORY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_KNOCK_OFF); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_SILVALLY_WATER);
        EXPECT_EQ(player->item, ITEM_WATER_MEMORY);
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_SILVALLY_WATER);
    }
}

SINGLE_BATTLE_TEST("RKS System copies native Silvally or ordinary targets and restores its own typing on exit")
{
    bool32 native, exit = FALSE;
    PARAMETRIZE { native = TRUE; }
    PARAMETRIZE { native = FALSE; }
    PARAMETRIZE { native = TRUE; exit = TRUE; }
    PARAMETRIZE { native = FALSE; exit = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_WATER_MEMORY); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(native ? SPECIES_SILVALLY_FIRE : SPECIES_MEW) { Ability(native ? ABILITY_RKS_SYSTEM : ABILITY_SYNCHRONIZE); Item(native ? ITEM_FIRE_MEMORY : ITEM_NONE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        if (exit) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        EXPECT_EQ(player->species, exit ? SPECIES_DITTO : native ? SPECIES_SILVALLY_FIRE : SPECIES_MEW);
        EXPECT_EQ(player->ability, exit || native ? ABILITY_RKS_SYSTEM : ABILITY_SYNCHRONIZE);
        EXPECT_EQ(player->types[0], exit ? TYPE_WATER : native ? TYPE_FIRE : TYPE_PSYCHIC);
        EXPECT_EQ(player->item, ITEM_WATER_MEMORY);
        if (!exit && native) {
            GiveBattlerItem(0, ITEM_GRASS_MEMORY);
            EXPECT_EQ(player->types[0], TYPE_FIRE);
        }
    }
}

SINGLE_BATTLE_TEST("RKS System Max Geyser uses Water Memory and keeps typing on expiry")
{
    GIVEN {
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_WATER_MEMORY); Moves(MOVE_MULTI_ATTACK, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(900); MaxHP(900); }
    } WHEN {
        TURN { MOVE(player, MOVE_MULTI_ATTACK, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GEYSER, player);
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[1], TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("RKS System keeps hidden Memories private across visible changes and Tera")
{
    enum Item item;
    bool32 tera = FALSE;
    PARAMETRIZE { item = ITEM_FIRE_MEMORY; }
    PARAMETRIZE { item = ITEM_WATER_MEMORY; }
    PARAMETRIZE { item = ITEM_FIRE_MEMORY; tera = TRUE; }
    PARAMETRIZE { item = ITEM_WATER_MEMORY; tera = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(item); TeraType(TYPE_GRASS); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        if (tera)
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        else
            TURN { MOVE(player, MOVE_REFLECT_TYPE); }
    } THEN {
        EXPECT_EQ(GetPublicDefense(0).core[0], tera ? TYPE_GRASS : TYPE_PSYCHIC);
        if (tera) {
            GiveBattlerItem(0, ITEM_ICE_MEMORY);
            EXPECT_EQ(player->types[0], item == ITEM_FIRE_MEMORY ? TYPE_FIRE : TYPE_WATER);
        }
    }
}

SINGLE_BATTLE_TEST("RKS System accepts a recycled ordinary item without imposing an elemental type")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_ROOM_SERVICE); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_ROOM); }
        TURN { MOVE(opponent, MOVE_TRICK_ROOM); }
        TURN { MOVE(player, MOVE_RECYCLE); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_ROOM_SERVICE);
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
    }
}

SINGLE_BATTLE_TEST("RKS System Camouflage takes ownership until a new Memory arrives")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_GRASSY_TERRAIN); }
        TURN { MOVE(player, MOVE_CAMOUFLAGE); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_GRASS);
        EXPECT(gBattleStruct->battlerState[0].multitypeOverridden);
        GiveBattlerItem(0, ITEM_FIRE_MEMORY);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT(!gBattleStruct->battlerState[0].multitypeOverridden);
    }
}

SINGLE_BATTLE_TEST("RKS System reserve Memory never leaks through an Illusion introduction")
{
    enum Item item;
    PARAMETRIZE { item = ITEM_FIRE_MEMORY; }
    PARAMETRIZE { item = ITEM_WATER_MEMORY; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(item); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        NONE_OF { ABILITY_POPUP(opponent, ABILITY_RKS_SYSTEM); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_GARCHOMP);
        EXPECT_EQ(GetPublicDefense(1).core[0], TYPE_DRAGON);
        EXPECT_EQ(GetPublicDefense(1).core[1], TYPE_GROUND);
        EXPECT_EQ(opponent->types[0], TYPE_DARK);
    }
}

SINGLE_BATTLE_TEST("RKS System and Multitype announce once for native, virtual and naturally matching types in either scene")
{
    enum Species species;
    enum Ability ability = ABILITY_NONE;
    enum Item item = ITEM_NONE;
    bool32 off;
    PARAMETRIZE { off = FALSE; species = SPECIES_SILVALLY_FIRE; ability = ABILITY_RKS_SYSTEM; item = ITEM_FIRE_MEMORY; }
    PARAMETRIZE { off = FALSE; species = SPECIES_ARCEUS_FIRE; ability = ABILITY_MULTITYPE; item = ITEM_FLAME_PLATE; }
    PARAMETRIZE { off = FALSE; species = SPECIES_MEW; ability = ABILITY_MULTITYPE; item = ITEM_FIRIUM_Z; }
    PARAMETRIZE { off = FALSE; species = SPECIES_CHARMANDER; ability = ABILITY_RKS_SYSTEM; item = ITEM_FIRE_MEMORY; }
    PARAMETRIZE { off = TRUE; species = SPECIES_SILVALLY_FIRE; ability = ABILITY_RKS_SYSTEM; item = ITEM_FIRE_MEMORY; }
    PARAMETRIZE { off = TRUE; species = SPECIES_ARCEUS_FIRE; ability = ABILITY_MULTITYPE; item = ITEM_FLAME_PLATE; }
    PARAMETRIZE { off = TRUE; species = SPECIES_MEW; ability = ABILITY_MULTITYPE; item = ITEM_FIRIUM_Z; }
    PARAMETRIZE { off = TRUE; species = SPECIES_CHARMANDER; ability = ABILITY_RKS_SYSTEM; item = ITEM_FIRE_MEMORY; }
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(species) { Ability(ability); Item(item); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } SCENE {
        ABILITY_POPUP(player, ability);
        NONE_OF { ABILITY_POPUP(player, ability); }
    } THEN {
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_FIRE);
        EXPECT(GetPublicDefense(0).certain);
        EXPECT_EQ(gBattleHistory->abilities[0], ability);
        EXPECT_EQ(gBattleHistory->heldItems[0], ITEM_NONE);
        EXPECT_EQ(gBattleControllerExecFlags, 0);
        EXPECT(!gBattleStruct->pendingItemType);
    }
}

SINGLE_BATTLE_TEST("RKS System and Multitype stay silent without a compatible item")
{
    enum Ability ability;
    enum Item item;
    PARAMETRIZE { ability = ABILITY_RKS_SYSTEM; item = ITEM_NONE; }
    PARAMETRIZE { ability = ABILITY_MULTITYPE; item = ITEM_NONE; }
    PARAMETRIZE { ability = ABILITY_RKS_SYSTEM; item = ITEM_FLAME_PLATE; }
    PARAMETRIZE { ability = ABILITY_RKS_SYSTEM; item = ITEM_FIRIUM_Z; }
    PARAMETRIZE { ability = ABILITY_MULTITYPE; item = ITEM_FIRE_MEMORY; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ability); Item(item); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } SCENE {
        NONE_OF { ABILITY_POPUP(player, ability); }
    } THEN {
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_DRAGON);
        EXPECT_EQ(GetPublicDefense(0).core[1], TYPE_GROUND);
        EXPECT(gBattleStruct->publicTypes[0].flags & PUBLIC_TYPE_SPECIES_RELATIVE);
    }
}

DOUBLE_BATTLE_TEST("RKS System and Multitype announce simultaneous entrants independently")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Speed(100); Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); }
        PLAYER(SPECIES_MEW) { Speed(80); Ability(ABILITY_MULTITYPE); Item(ITEM_SPLASH_PLATE); }
        OPPONENT(SPECIES_WYNAUT) { Speed(60); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(40); }
    } WHEN {
        TURN {}
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_RKS_SYSTEM);
        MESSAGE("Garchomp is the Fire type!");
        ABILITY_POPUP(playerRight, ABILITY_MULTITYPE);
        MESSAGE("Mew is the Water type!");
    } THEN {
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_FIRE);
        EXPECT_EQ(GetPublicDefense(2).core[0], TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("RKS System and Multitype reveal a genuine Trick receipt once and preserve the added type")
{
    enum Ability ability;
    enum Item item;
    PARAMETRIZE { ability = ABILITY_RKS_SYSTEM; item = ITEM_FIRE_MEMORY; }
    PARAMETRIZE { ability = ABILITY_MULTITYPE; item = ITEM_FLAME_PLATE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ability); }
        OPPONENT(SPECIES_MEW) { Item(item); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(player, MOVE_TRICK); }
        TURN { MOVE(opponent, MOVE_TRICK); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_TRICK, player);
        ABILITY_POPUP(player, ability);
        MESSAGE("Garchomp is the Fire type!");
        NONE_OF { ABILITY_POPUP(player, ability); }
    } THEN {
        EXPECT_EQ(player->item, item);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_FIRE);
        EXPECT_EQ(GetPublicDefense(0).added, TYPE_GHOST);
        GiveBattlerItem(0, item);
        EXPECT(!gBattleStruct->pendingItemType);
    }
}

AI_SINGLE_BATTLE_TEST("RKS System AI uses announced Multitype but masks an unannounced Plate")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_MEW) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_WATER_GUN, 1, 0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(2.0));
        RetireBattlerPresentation(0);
        PublishBattlerIntroduction(0, SPECIES_MEW);
        AI_CalcDamageSaveBattlers(MOVE_WATER_GUN, 1, 0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(1.0));
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->item, ITEM_FLAME_PLATE);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_PSYCHIC);
    }
}

SINGLE_BATTLE_TEST("RKS System announces on reentry but not ordinary Dynamax or expiration")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_RKS_SYSTEM);
        MESSAGE("Mew is the Fire type!");
        NONE_OF { ABILITY_POPUP(player, ABILITY_RKS_SYSTEM); }
        SEND_IN_MESSAGE("Wynaut");
        ABILITY_POPUP(player, ABILITY_RKS_SYSTEM);
        MESSAGE("Mew is the Fire type!");
        NONE_OF { ABILITY_POPUP(player, ABILITY_RKS_SYSTEM); }
    } THEN {
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("RKS System announces before hazards on a forced entry")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WYNAUT);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RKS_SYSTEM); Item(ITEM_FIRE_MEMORY); HP(160); MaxHP(160); }
    } WHEN {
        TURN { MOVE(player, MOVE_STEALTH_ROCK); }
        TURN { MOVE(player, MOVE_ROAR); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_RKS_SYSTEM);
        MESSAGE("The opposing Garchomp is the Fire type!");
        HP_BAR(opponent, damage: 40);
        NONE_OF { ABILITY_POPUP(opponent, ABILITY_RKS_SYSTEM); }
    } THEN {
        EXPECT_EQ(GetPublicDefense(1).core[0], TYPE_FIRE);
        EXPECT_EQ(opponent->hp, 120);
    }
}
