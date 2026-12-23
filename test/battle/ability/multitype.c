#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "battle_terastal.h"
#include "text.h"

TEST("Multitype summary and native form mappings agree for all 34 qualifying items")
{
    static const struct {
        enum Item plate, crystal;
        enum Type type;
    } cases[] = {
        { ITEM_FIST_PLATE, ITEM_FIGHTINIUM_Z, TYPE_FIGHTING },
        { ITEM_SKY_PLATE, ITEM_FLYINIUM_Z, TYPE_FLYING },
        { ITEM_TOXIC_PLATE, ITEM_POISONIUM_Z, TYPE_POISON },
        { ITEM_STONE_PLATE, ITEM_ROCKIUM_Z, TYPE_ROCK },
        { ITEM_EARTH_PLATE, ITEM_GROUNDIUM_Z, TYPE_GROUND },
        { ITEM_INSECT_PLATE, ITEM_BUGINIUM_Z, TYPE_BUG },
        { ITEM_SPOOKY_PLATE, ITEM_GHOSTIUM_Z, TYPE_GHOST },
        { ITEM_IRON_PLATE, ITEM_STEELIUM_Z, TYPE_STEEL },
        { ITEM_FLAME_PLATE, ITEM_FIRIUM_Z, TYPE_FIRE },
        { ITEM_SPLASH_PLATE, ITEM_WATERIUM_Z, TYPE_WATER },
        { ITEM_MEADOW_PLATE, ITEM_GRASSIUM_Z, TYPE_GRASS },
        { ITEM_ZAP_PLATE, ITEM_ELECTRIUM_Z, TYPE_ELECTRIC },
        { ITEM_MIND_PLATE, ITEM_PSYCHIUM_Z, TYPE_PSYCHIC },
        { ITEM_ICICLE_PLATE, ITEM_ICIUM_Z, TYPE_ICE },
        { ITEM_DRACO_PLATE, ITEM_DRAGONIUM_Z, TYPE_DRAGON },
        { ITEM_DREAD_PLATE, ITEM_DARKINIUM_Z, TYPE_DARK },
        { ITEM_PIXIE_PLATE, ITEM_FAIRIUM_Z, TYPE_FAIRY },
    };
    EXPECT_EQ(ARRAY_COUNT(cases), 17);
    struct FormChangeContext ctx = { .currentSpecies = SPECIES_ARCEUS, .ability = ABILITY_MULTITYPE, .method = FORM_CHANGE_ITEM_HOLD };
    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        for (u32 j = 0; j < 2; j++)
        {
            ctx.heldItem = j ? cases[i].crystal : cases[i].plate;
            ctx.currentSpecies = GetFormChangeTargetSpecies_Internal(ctx);
            EXPECT_EQ(GetSpeciesType(ctx.currentSpecies, 0), cases[i].type);
            EXPECT_EQ(GetMultitypeType(SPECIES_GARCHOMP, ctx.ability, ctx.heldItem), cases[i].type);
            EXPECT_EQ(GetMultitypeType(ctx.currentSpecies, ctx.ability, ctx.heldItem), TYPE_NONE);
        }
    }
    ctx.heldItem = ITEM_NONE;
    EXPECT_EQ(GetFormChangeTargetSpecies_Internal(ctx), SPECIES_ARCEUS);
    ctx.currentSpecies = SPECIES_ARCEUS;
    ctx.ability = ABILITY_DAMP;
    ctx.heldItem = ITEM_FLAME_PLATE;
    EXPECT_EQ(GetFormChangeTargetSpecies_Internal(ctx), SPECIES_ARCEUS);
    EXPECT_EQ(GetMultitypeType(SPECIES_SILVALLY, ABILITY_RKS_SYSTEM, ITEM_FLAME_PLATE), TYPE_NONE);
}

TEST("Multitype description fits the summary window")
{
    const u8 *desc = gAbilitiesInfo[ABILITY_MULTITYPE].description;
    u32 font = GetFontIdToFit(desc, FONT_NORMAL, 0, 18 * 8);
    DebugPrintf("A005 font %d width %d battle %d party %d battler %d", font, GetStringWidth(font, desc, 0), sizeof(struct BattleStruct), sizeof(struct PartyState), sizeof(struct BattlerState));
    EXPECT_LE(GetStringWidth(font, desc, 0), 18 * 8);
}

SINGLE_BATTLE_TEST("Multitype excludes empty slots, unrelated items, Normalium and signature crystals")
{
    enum Item item;
    PARAMETRIZE { item = ITEM_NONE; }
    PARAMETRIZE { item = ITEM_LEFTOVERS; }
    PARAMETRIZE { item = ITEM_NORMALIUM_Z; }
    PARAMETRIZE { item = ITEM_PIKANIUM_Z; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(item); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
    }
}

SINGLE_BATTLE_TEST("Multitype replaces both slots before rocks and Spikes and does not Baton Pass")
{
    bool32 pass;
    PARAMETRIZE { pass = FALSE; }
    PARAMETRIZE { pass = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_MULTITYPE); Item(ITEM_FIST_PLATE); HP(160); MaxHP(160); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_STEALTH_ROCK); }
        TURN { MOVE(opponent, MOVE_SPIKES); }
        TURN { SWITCH(player, 1); }
        if (pass)
            TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 0); }
    } THEN {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HP), 130);
        EXPECT_EQ(player->types[0], pass ? TYPE_PSYCHIC : TYPE_FIGHTING);
        EXPECT_EQ(player->types[1], player->types[0]);
    }
}

SINGLE_BATTLE_TEST("Multitype gives Flying immunity and STAB while Forecast independently adapts")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_SKY_PLATE); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); MOVE(opponent, MOVE_EARTHQUAKE); }
    } THEN {
        EXPECT_EQ(player->hp, player->maxHP);
        EXPECT_EQ(opponent->types[0], TYPE_WATER);
        EXPECT(!IsBattlerGrounded(B_BATTLER_0, ABILITY_MULTITYPE, HOLD_EFFECT_PLATE));
        struct DamageContext ctx = { .battlerAtk = B_BATTLER_0, .move = MOVE_GUST, .moveType = TYPE_FLYING };
        EXPECT_EQ(GetSameTypeAttackBonusModifier(&ctx), UQ_4_12(1.5));
        ctx.moveType = TYPE_DRAGON;
        EXPECT_EQ(GetSameTypeAttackBonusModifier(&ctx), UQ_4_12(1.0));
    }
}

SINGLE_BATTLE_TEST("Multitype protects only its own Plate against Knock Off, exchange, theft, destruction and Fling")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_KNOCK_OFF; }
    PARAMETRIZE { move = MOVE_TRICK; }
    PARAMETRIZE { move = MOVE_SWITCHEROO; }
    PARAMETRIZE { move = MOVE_THIEF; }
    PARAMETRIZE { move = MOVE_CORROSIVE_GAS; }
    PARAMETRIZE { move = MOVE_FLING; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_WYNAUT) { Item(move == MOVE_THIEF ? ITEM_NONE : ITEM_SPLASH_PLATE); }
    } WHEN {
        if (move == MOVE_FLING)
            TURN { MOVE(player, MOVE_FLING); }
        else
            TURN { MOVE(opponent, move); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_FLAME_PLATE);
        EXPECT_EQ(opponent->item, move == MOVE_THIEF ? ITEM_NONE : ITEM_SPLASH_PLATE);
        EXPECT(CanBattlerGetOrLoseItem(B_BATTLER_1, B_BATTLER_0, ITEM_SPLASH_PLATE));
        EXPECT(!CanBattlerGetOrLoseItem(B_BATTLER_0, B_BATTLER_1, ITEM_FLAME_PLATE));
    }
}

SINGLE_BATTLE_TEST("Multitype permits knocking off an unrelated item and the other side's Plate")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_MULTITYPE); Item(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_WYNAUT) { Item(ITEM_FLAME_PLATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_KNOCK_OFF); MOVE(opponent, MOVE_KNOCK_OFF); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_NONE);
        EXPECT_EQ(opponent->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Multitype preserves raw typing while suppression makes Judgment Normal", s16 damage)
{
    enum Move move;
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_MAGIC_ROOM; }
    PARAMETRIZE { move = MOVE_EMBARGO; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_VENUSAUR);
    } WHEN {
        TURN { MOVE(opponent, move); }
        TURN { MOVE(player, MOVE_JUDGMENT); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(GetBattlerHoldEffect(B_BATTLER_0), move == MOVE_CELEBRATE ? HOLD_EFFECT_PLATE : HOLD_EFFECT_NONE);
    } FINALLY {
        EXPECT_GT(results[0].damage, 3 * results[1].damage);
        EXPECT_EQ(results[1].damage, results[2].damage);
    }
}

SINGLE_BATTLE_TEST("Multitype blocks overwrite, copying, suppression and Reflect Type targeting")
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
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(opponent, move); }
    } SCENE {
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(opponent->types[0], TYPE_PSYCHIC);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_MULTITYPE);
        EXPECT_EQ(opponent->ability, ABILITY_DAMP);
    }
}

SINGLE_BATTLE_TEST("Multitype Burn Up and Double Shock leave typeless or independently added types through unrelated events")
{
    enum Move move, extra;
    PARAMETRIZE { move = MOVE_BURN_UP; extra = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_DOUBLE_SHOCK; extra = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_BURN_UP; extra = MOVE_FORESTS_CURSE; }
    PARAMETRIZE { move = MOVE_DOUBLE_SHOCK; extra = MOVE_TRICK_OR_TREAT; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(move == MOVE_BURN_UP ? ITEM_FLAME_PLATE : ITEM_ZAP_PLATE); }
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

SINGLE_BATTLE_TEST("Multitype restores spent Fire on reentry unless frozen typeless by Stellar")
{
    bool32 tera;
    PARAMETRIZE { tera = TRUE; }
    PARAMETRIZE { tera = FALSE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); TeraType(TYPE_STELLAR); }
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

SINGLE_BATTLE_TEST("Multitype allows Reflect Type as user and keeps the result through ordinary Dynamax")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); Moves(MOVE_REFLECT_TYPE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_BULBASAUR);
    } WHEN {
        TURN { MOVE(player, MOVE_REFLECT_TYPE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_GRASS);
        EXPECT_EQ(player->types[1], TYPE_POISON);
    }
}

SINGLE_BATTLE_TEST("Multitype reevaluates a revived slot and leaves permanent party species intact")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { HP(1); Ability(ABILITY_MULTITYPE); Item(ITEM_SPLASH_PLATE); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_DUSKULL);
        EXPECT_EQ(GetSpeciesType(SPECIES_DUSKULL, 0), TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("Multitype copied by Transform and Imposter retains the target snapshot despite a different Plate")
{
    bool32 imposter;
    PARAMETRIZE { imposter = TRUE; }
    PARAMETRIZE { imposter = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Item(ITEM_SPLASH_PLATE); Moves(MOVE_CELEBRATE, MOVE_TRANSFORM); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { SWITCH(player, 1); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->ability, ABILITY_MULTITYPE);
        EXPECT_EQ(player->item, ITEM_SPLASH_PLATE);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("Multitype handles Mega Stone gain and loss using the new form's pair")
{
    bool32 gain;
    PARAMETRIZE { gain = TRUE; }
    PARAMETRIZE { gain = FALSE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(gain ? ABILITY_BLAZE : ABILITY_MULTITYPE); Item(ITEM_CHARIZARDITE_X); FormAbility(SPECIES_CHARIZARD_MEGA_X, gain ? ABILITY_MULTITYPE : ABILITY_TOUGH_CLAWS); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
        EXPECT_EQ(player->ability, gain ? ABILITY_MULTITYPE : ABILITY_TOUGH_CLAWS);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_DRAGON);
    }
}

SINGLE_BATTLE_TEST("Multitype handles Gigantamax gain, loss, retention and expiry with added Ghost")
{
    enum Ability before, after;
    bool32 expire = FALSE;
    PARAMETRIZE { before = ABILITY_MULTITYPE; after = ABILITY_MULTITYPE; }
    PARAMETRIZE { before = ABILITY_MULTITYPE; after = ABILITY_BLAZE; }
    PARAMETRIZE { before = ABILITY_BLAZE; after = ABILITY_MULTITYPE; }
    PARAMETRIZE { before = ABILITY_MULTITYPE; after = ABILITY_BLAZE; expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(before); Item(ITEM_SPLASH_PLATE); GigantamaxFactor(TRUE); FormAbility(SPECIES_CHARIZARD_GMAX, after); Moves(MOVE_TACKLE); }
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
        EXPECT_EQ(player->ability, expire ? before : after);
        EXPECT_EQ(player->types[0], player->ability == ABILITY_MULTITYPE ? TYPE_WATER : TYPE_FIRE);
        EXPECT_EQ(player->types[1], player->ability == ABILITY_MULTITYPE ? TYPE_WATER : TYPE_FLYING);
        EXPECT_EQ(player->types[2], TYPE_GHOST);
    }
}

SINGLE_BATTLE_TEST("Multitype keeps generic crystal typing after a Z-Move")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_MULTITYPE); Item(ITEM_FIRIUM_Z); Moves(MOVE_EMBER); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER, gimmick: GIMMICK_Z_MOVE); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("Multitype Plate holder uses consecutive Burn Up under matching and Stellar Tera only")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_FIRE; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    PARAMETRIZE { tera = TYPE_WATER; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); TeraType(tera); }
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

SINGLE_BATTLE_TEST("Multitype natural control uses consecutive Burn Up under matching and Stellar Tera only")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_FIRE; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    PARAMETRIZE { tera = TYPE_WATER; }
    GIVEN {
        PLAYER(SPECIES_CYNDAQUIL) { Ability(ABILITY_DAMP); Item(ITEM_NONE); TeraType(tera); }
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

SINGLE_BATTLE_TEST("Multitype Plate holder uses consecutive Double Shock under matching and Stellar Tera only")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_ELECTRIC; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    PARAMETRIZE { tera = TYPE_WATER; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_ZAP_PLATE); TeraType(tera); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(900); HP(900); Defense(500); SpDefense(500); }
    } WHEN {
        TURN { MOVE(player, MOVE_DOUBLE_SHOCK, gimmick: GIMMICK_TERA); }
        TURN { MOVE(player, MOVE_DOUBLE_SHOCK); }
    } SCENE {
        if (tera == TYPE_WATER) {
            NONE_OF { ANIMATION(ANIM_TYPE_MOVE, MOVE_DOUBLE_SHOCK, player); }
            MESSAGE("But it failed!");
            MESSAGE("But it failed!");
        } else {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_DOUBLE_SHOCK, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_DOUBLE_SHOCK, player);
        }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_ELECTRIC);
    }
}

SINGLE_BATTLE_TEST("Multitype natural control uses consecutive Double Shock under matching and Stellar Tera only")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_ELECTRIC; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    PARAMETRIZE { tera = TYPE_WATER; }
    GIVEN {
        PLAYER(SPECIES_PIKACHU) { Ability(ABILITY_DAMP); Item(ITEM_NONE); TeraType(tera); }
        OPPONENT(SPECIES_WOBBUFFET) { MaxHP(900); HP(900); Defense(500); SpDefense(500); }
    } WHEN {
        TURN { MOVE(player, MOVE_DOUBLE_SHOCK, gimmick: GIMMICK_TERA); }
        TURN { MOVE(player, MOVE_DOUBLE_SHOCK); }
    } SCENE {
        if (tera == TYPE_WATER) {
            NONE_OF { ANIMATION(ANIM_TYPE_MOVE, MOVE_DOUBLE_SHOCK, player); }
            MESSAGE("But it failed!");
            MESSAGE("But it failed!");
        } else {
            ANIMATION(ANIM_TYPE_MOVE, MOVE_DOUBLE_SHOCK, player);
            ANIMATION(ANIM_TYPE_MOVE, MOVE_DOUBLE_SHOCK, player);
        }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_ELECTRIC);
    }
}

SINGLE_BATTLE_TEST("Multitype activates on a newly received Plate and protects it from a second transfer")
{
    enum Move transfer;
    PARAMETRIZE { transfer = MOVE_TRICK; }
    PARAMETRIZE { transfer = MOVE_BESTOW; }
    PARAMETRIZE { transfer = MOVE_THIEF; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_MULTITYPE); }
        OPPONENT(SPECIES_WYNAUT) { Item(ITEM_FLAME_PLATE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        if (transfer == MOVE_BESTOW)
            TURN { MOVE(opponent, MOVE_BESTOW); }
        else
            TURN { MOVE(player, transfer); }
        TURN { MOVE(player, MOVE_TRICK); }
    } THEN {
        EXPECT_EQ(player->item, ITEM_FLAME_PLATE);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_FIRE);
        EXPECT_EQ(player->types[2], TYPE_GHOST);
        EXPECT_EQ(opponent->item, ITEM_NONE);
    }
}

SINGLE_BATTLE_TEST("Multitype Conversion and Conversion 2 survive a weather change")
{
    bool32 second;
    PARAMETRIZE { second = FALSE; }
    PARAMETRIZE { second = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); Moves(MOVE_WATER_GUN, MOVE_CONVERSION, MOVE_CONVERSION_2); Speed(1); }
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

SINGLE_BATTLE_TEST("Multitype Roost grounds Sky Plate only for its own turn")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_MULTITYPE); Item(ITEM_SKY_PLATE); HP(100); MaxHP(200); Speed(2); }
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

SINGLE_BATTLE_TEST("Multitype Mega Rayquaza evaluates its retained Plate against the resulting ability")
{
    enum Ability before, after;
    PARAMETRIZE { before = ABILITY_MULTITYPE; after = ABILITY_MULTITYPE; }
    PARAMETRIZE { before = ABILITY_MULTITYPE; after = ABILITY_DELTA_STREAM; }
    PARAMETRIZE { before = ABILITY_AIR_LOCK; after = ABILITY_MULTITYPE; }
    GIVEN {
        PLAYER(SPECIES_RAYQUAZA) { Moves(MOVE_DRAGON_ASCENT, MOVE_CELEBRATE); Item(ITEM_PIXIE_PLATE); Ability(before); FormAbility(SPECIES_RAYQUAZA_MEGA, after); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_RAYQUAZA_MEGA);
        EXPECT_EQ(player->types[0], after == ABILITY_MULTITYPE ? TYPE_FAIRY : TYPE_DRAGON);
        EXPECT_EQ(player->types[1], after == ABILITY_MULTITYPE ? TYPE_FAIRY : TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("Multitype Tera reentry preserves original STAB, defensive precedence and spent Stellar boost")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_WATER; }
    PARAMETRIZE { tera = TYPE_FIRE; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); TeraType(tera); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER, gimmick: GIMMICK_TERA); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } THEN {
        enum Type types[3];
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

AI_SINGLE_BATTLE_TEST("Multitype AI projects a revived Charizard's Plate before lethal rocks without altering active types")
{
    bool32 plate;
    PARAMETRIZE { plate = TRUE; }
    PARAMETRIZE { plate = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_SLUGMA) { Moves(MOVE_STEALTH_ROCK); }
        OPPONENT(SPECIES_PAWMOT) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { HP(0); MaxHP(200); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_CHARIZARD) { HP(0); MaxHP(300); Ability(ABILITY_MULTITYPE); Item(plate ? ITEM_SPLASH_PLATE : ITEM_NONE); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_STEALTH_ROCK); }
    } THEN {
        EXPECT_EQ(AI_SelectRevivalBlessingMon(B_BATTLER_1), plate ? PARTY_SLOT_2 : PARTY_SLOT_1);
        EXPECT_EQ(opponent->species, SPECIES_PAWMOT);
        EXPECT_EQ(opponent->types[0], TYPE_ELECTRIC);
        EXPECT_EQ(gBattlerPartyIndexes[B_BATTLER_1], PARTY_SLOT_0);
    }
}

AI_SINGLE_BATTLE_TEST("Multitype AI recognizes resistance, immunity and Plate protection without changing the target")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_SKY_PLATE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_VINE_WHIP, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(0.5));
        AI_CalcDamageSaveBattlers(MOVE_MUD_SLAP, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(0.0));
        EXPECT(!AI_CanBattlerGetOrLoseItem(B_BATTLER_0, B_BATTLER_1, ITEM_SKY_PLATE));
        EXPECT_EQ(player->item, ITEM_SKY_PLATE);
        EXPECT_EQ(player->types[0], TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("Multitype leaves native Arceus and Silvally forms and RKS restrictions intact")
{
    GIVEN {
        PLAYER(SPECIES_ARCEUS_FIRE) { Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_SILVALLY_WATER) { Item(ITEM_WATER_MEMORY); }
    } WHEN {
        TURN { MOVE(player, MOVE_KNOCK_OFF); MOVE(opponent, MOVE_KNOCK_OFF); }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_ARCEUS_FIRE);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->item, ITEM_FLAME_PLATE);
        EXPECT_EQ(opponent->species, SPECIES_SILVALLY_WATER);
        EXPECT_EQ(opponent->types[0], TYPE_WATER);
        EXPECT_EQ(opponent->item, ITEM_WATER_MEMORY);
        EXPECT_EQ(opponent->ability, ABILITY_RKS_SYSTEM);
    }
}

SINGLE_BATTLE_TEST("Multitype Plate power bonus is independent from Fire STAB in Magic Room", s16 damage)
{
    bool32 room;
    PARAMETRIZE { room = TRUE; }
    PARAMETRIZE { room = FALSE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, room ? MOVE_MAGIC_ROOM : MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_FLAMETHROWER); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.2), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Multitype crystal does not convert ordinary Judgment to the holder's type")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_MULTITYPE); Item(ITEM_FIRIUM_Z); }
        OPPONENT(SPECIES_DUSKULL);
    } WHEN {
        TURN { MOVE(player, MOVE_JUDGMENT); }
    } THEN {
        EXPECT_EQ(opponent->hp, opponent->maxHP);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("Multitype Gigantamax retention and loss preserve a prior independent type replacement")
{
    enum Ability after;
    PARAMETRIZE { after = ABILITY_BLAZE; }
    PARAMETRIZE { after = ABILITY_MULTITYPE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_MULTITYPE); Item(ITEM_SPLASH_PLATE); GigantamaxFactor(TRUE); FormAbility(SPECIES_CHARIZARD_GMAX, after); Moves(MOVE_REFLECT_TYPE, MOVE_TACKLE); }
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

SINGLE_BATTLE_TEST("Multitype survives Neutralizing Gas and blocks Trace without an Ability Shield")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_TRACE; }
    PARAMETRIZE { ability = ABILITY_NEUTRALIZING_GAS; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_MULTITYPE);
        EXPECT_EQ(opponent->ability, ability);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
    }
}

AI_SINGLE_BATTLE_TEST("Multitype AI item checks respect an unrevealed Plate")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_ABILITY_OMNISCIENCE);
        PLAYER(SPECIES_WYNAUT) { Ability(ABILITY_MULTITYPE); Item(ITEM_SKY_PLATE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(gAiLogicData->abilities[B_BATTLER_0], ABILITY_MULTITYPE);
        EXPECT(AI_CanBattlerGetOrLoseItem(B_BATTLER_0, B_BATTLER_1, ITEM_SKY_PLATE));
        EXPECT(!CanBattlerGetOrLoseItem(B_BATTLER_0, B_BATTLER_1, ITEM_SKY_PLATE));
    }
}

SINGLE_BATTLE_TEST("Multitype battle victory leaves species, item and moves intact after Stellar activation")
{
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); Moves(MOVE_EMBER); TeraType(TYPE_STELLAR); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER, gimmick: GIMMICK_TERA); }
    } THEN {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
        EXPECT_EQ(gBattleOutcome, B_OUTCOME_WON);
        EXPECT_EQ(GetMonData(mon, MON_DATA_SPECIES), SPECIES_DUSKULL);
        EXPECT_EQ(GetMonData(mon, MON_DATA_HELD_ITEM), ITEM_FLAME_PLATE);
        EXPECT_EQ(GetMonData(mon, MON_DATA_MOVE1), MOVE_EMBER);
        EXPECT_EQ(GetSpeciesType(SPECIES_DUSKULL, 0), TYPE_GHOST);
    }
}

TEST("Multitype preview resets both slots when an item is replaced or removed")
{
    struct BattlePokemon preview = { .species = SPECIES_GARCHOMP, .ability = ABILITY_MULTITYPE, .item = ITEM_SPLASH_PLATE };
    SetInitialMonTypes(&preview);
    EXPECT_EQ(preview.types[0], TYPE_WATER);
    EXPECT_EQ(preview.types[1], TYPE_WATER);
    preview.item = ITEM_FIRIUM_Z;
    SetInitialMonTypes(&preview);
    EXPECT_EQ(preview.types[0], TYPE_FIRE);
    EXPECT_EQ(preview.types[1], TYPE_FIRE);
    preview.item = ITEM_LEFTOVERS;
    SetInitialMonTypes(&preview);
    EXPECT_EQ(preview.types[0], TYPE_DRAGON);
    EXPECT_EQ(preview.types[1], TYPE_GROUND);
    EXPECT_EQ(preview.species, SPECIES_GARCHOMP);
}
