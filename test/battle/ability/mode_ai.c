#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_ai_switch.h"
#include "battle_ai_util.h"
#include "battle_terastal.h"
#include "constants/battle_info.h"
#include "battle_info.h"

AI_SINGLE_BATTLE_TEST("Mode AI uses live stats once for offense, defense, Speed and Trick Room")
{
    bool32 rage, room;
    PARAMETRIZE { rage = TRUE; room = FALSE; }
    PARAMETRIZE { rage = TRUE; room = TRUE; }
    PARAMETRIZE { rage = FALSE; room = FALSE; }
    PARAMETRIZE { rage = FALSE; room = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Speed(120); Moves(MOVE_TRICK_ROOM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) {
            Ability(rage ? ABILITY_RAGE_MODE : ABILITY_ZEN_MODE); Nature(NATURE_HARDY);
            SpeedIV(31); DefenseIV(31); AttackIV(31); Level(50); Speed(122); HP(1); Moves(MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, room ? MOVE_TRICK_ROOM : MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(gAiLogicData->speedStats[B_BATTLER_1], rage ? 142 : 82);
        EXPECT_EQ(AI_IsFaster(B_BATTLER_1, B_BATTLER_0, MOVE_SCRATCH, MOVE_SCRATCH, CONSIDER_PRIORITY), rage != room);
        uq4_12_t effectiveness;
        u16 attack = opponent->attack, defense = opponent->defense;
        u32 outgoing = AI_CalcDamageSaveBattlers(MOVE_SCRATCH, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE).maximum;
        u32 incoming = AI_CalcDamageSaveBattlers(MOVE_SCRATCH, B_BATTLER_0, B_BATTLER_1, &effectiveness, GIMMICK_NONE, GIMMICK_NONE).maximum;
        EXPECT_EQ(opponent->attack, attack);
        EXPECT_EQ(opponent->defense, defense);
        EXPECT_EQ(outgoing, (22 * 40 * attack / player->defense / 50) + 2);
        EXPECT_EQ(incoming, ((2 * player->level / 5 + 2) * 40 * player->attack / defense / 50) + 2);
    }
}

AI_SINGLE_BATTLE_TEST("Mode AI distinguishes dormant hidden abilities from announced modes")
{
    bool32 low;
    PARAMETRIZE { low = FALSE; }
    PARAMETRIZE { low = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE);
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(200); HP(low ? 100 : 150); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(AI_DecideKnownAbilityForTurn(B_BATTLER_0) == ABILITY_RAGE_MODE, low);
        EXPECT_EQ(BattlerBenefitsFromAbilityScore(B_BATTLER_0, ABILITY_ZEN_MODE, gAiLogicData), low ? DECENT_EFFECT : NO_INCREASE);
        EXPECT_EQ(BattlerBenefitsFromAbilityScore(B_BATTLER_0, ABILITY_RAGE_MODE, gAiLogicData), low ? DECENT_EFFECT : NO_INCREASE);
    }
}

AI_SINGLE_BATTLE_TEST("Mode AI reads displaced typing, ordinary Tera and Stellar without changing boosts")
{
    enum Type tera;
    bool32 displaced;
    PARAMETRIZE { tera = TYPE_NONE; displaced = FALSE; }
    PARAMETRIZE { tera = TYPE_NONE; displaced = TRUE; }
    PARAMETRIZE { tera = TYPE_WATER; displaced = FALSE; }
    PARAMETRIZE { tera = TYPE_STELLAR; displaced = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_GARCHOMP) {
            Ability(ABILITY_RAGE_MODE); HP(1); Moves(MOVE_EMBER, MOVE_CELEBRATE);
            if (tera != TYPE_NONE)
                TeraType(tera);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(displaced ? MOVE_TRICK_OR_TREAT : MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER, gimmick: tera == TYPE_NONE ? GIMMICK_NONE : GIMMICK_TERA); }
    } THEN {
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_ICE_BEAM, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, tera == TYPE_WATER ? UQ_4_12(0.5) : displaced ? UQ_4_12(4.0) : UQ_4_12(2.0));
        AI_CalcDamageSaveBattlers(MOVE_DRAGON_CLAW, B_BATTLER_0, B_BATTLER_1, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ((u32)gBattleStruct->battlerState[B_BATTLER_0].virtualMode, displaced ? VIRTUAL_RAGE : VIRTUAL_RAGE_OWNS_FIRE);
        EXPECT_EQ(GetBattleInfoAddedType(B_BATTLER_0), tera == TYPE_WATER ? INFO_NONE : displaced ? INFO_TRICK_OR_TREAT : INFO_ADDED_FIRE);
        if (tera == TYPE_STELLAR) {
            EXPECT(!IsTypeStellarBoosted(B_BATTLER_0, TYPE_FIRE));
            EXPECT(IsTypeStellarBoosted(B_BATTLER_0, TYPE_DRAGON));
        }
    }
}

SINGLE_BATTLE_TEST("Mode AI fresh projection matches actual native and opposite regional entry")
{
    enum Species species;
    enum Ability ability;
    PARAMETRIZE { species = SPECIES_DARMANITAN; ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { species = SPECIES_DARMANITAN; ability = ABILITY_RAGE_MODE; }
    PARAMETRIZE { species = SPECIES_DARMANITAN_GALAR; ability = ABILITY_RAGE_MODE; }
    PARAMETRIZE { species = SPECIES_DARMANITAN_GALAR; ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { species = SPECIES_GARCHOMP; ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { species = SPECIES_GARCHOMP; ability = ABILITY_RAGE_MODE; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(species) {
            Ability(ability); Nature(NATURE_HARDY); SpeedIV(31); Level(50);
            HP(1);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
    } THEN {
        struct Pokemon mon = gParties[B_TRAINER_PLAYER][1];
        SetMonData(&mon, MON_DATA_SPECIES, &species);
        CalculateMonStats(&mon);
        struct BattlePokemon projected;
        PokemonToBattleMon(&mon, &projected);
        projected.hp = 1;
        EXPECT(ProjectFreshHpMode(&projected, &mon, ability));
        EXPECT_EQ(projected.species, player->species);
        EXPECT_EQ(projected.attack, player->attack);
        EXPECT_EQ(projected.defense, player->defense);
        EXPECT_EQ(projected.spAttack, player->spAttack);
        EXPECT_EQ(projected.spDefense, player->spDefense);
        EXPECT_EQ(projected.speed, player->speed);
        for (u32 i = 0; i < 3; i++)
            EXPECT_EQ(projected.types[i], player->types[i]);
    }
}

SINGLE_BATTLE_TEST("Mode AI battle info avoids false added types and reports successful displacement without a new popup")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_GRASS; }
    PARAMETRIZE { tera = TYPE_GHOST; }
    PARAMETRIZE { tera = TYPE_PSYCHIC; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    PARAMETRIZE { tera = TYPE_NONE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) {
            Ability(ABILITY_ZEN_MODE); HP(1);
            if (tera != TYPE_NONE)
                TeraType(tera);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: tera == TYPE_NONE ? GIMMICK_NONE : GIMMICK_TERA); }
        if (tera == TYPE_NONE)
            TURN { MOVE(opponent, MOVE_FORESTS_CURSE); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_ZEN_MODE);
        MESSAGE("Zen Mode triggered!");
        if (tera == TYPE_NONE)
            ANIMATION(ANIM_TYPE_MOVE, MOVE_FORESTS_CURSE, opponent);
        NONE_OF {
            ABILITY_POPUP(player, ABILITY_ZEN_MODE);
            MESSAGE("Zen Mode ended!");
        }
    } THEN {
        EXPECT_EQ(GetBattleInfoAddedType(B_BATTLER_0), tera == TYPE_NONE ? INFO_FORESTS_CURSE : tera == TYPE_STELLAR ? INFO_ADDED_PSYCHIC : INFO_NONE);
    }
}

// Observe the actual candidate before the switch chooser restores its scratch data.
struct ModePreview
{
    u32 speed, hp, attack, damage;
    enum Type added;
    bool32 wins;
};

static EWRAM_DATA struct ModePreview sPreview = {0};

static void CaptureModePreview(struct SwitchAiContext *ctx)
{
    if (ctx->partyMonIndex != PARTY_SLOT_1)
        return;
    enum BattlerId b = ctx->battler;
    sPreview.speed = gAiLogicData->speedStats[b];
    sPreview.hp = gBattleMons[b].hp;
    sPreview.attack = gBattleMons[b].attack;
    sPreview.added = gBattleMons[b].types[2];
    sPreview.damage = gAiLogicData->simulatedDmg[b][ctx->opposingBattler][0].maximum;
    sPreview.wins |= ctx->canBattlerWin1v1;
}

static void PreviewSwitch(void)
{
    AiMonChoiceFunc saved = gDynamicAiMonChoiceFunc;
    sPreview = (struct ModePreview){0};
    gDynamicAiMonChoiceFunc = CaptureModePreview;
    gBattleTestRunnerState->data.stack[0] = 0xA7;
    GetMostSuitableMonToSwitchInto(B_BATTLER_1, SWITCH_AFTER_KO);
    gDynamicAiMonChoiceFunc = saved;
    EXPECT_EQ(gBattleTestRunnerState->data.stack[0], 0xA7);
}

AI_SINGLE_BATTLE_TEST("Mode AI settles hazard survival and immediate healing before projecting Speed and damage")
{
    u32 hp;
    enum Item item;
    PARAMETRIZE { hp = 100; item = ITEM_NONE; }
    PARAMETRIZE { hp = 100; item = ITEM_SITRUS_BERRY; }
    PARAMETRIZE { hp = 20; item = ITEM_NONE; }
    PARAMETRIZE { hp = 100; item = ITEM_HEAVY_DUTY_BOOTS; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT | AI_FLAG_SMART_MON_CHOICES);
        PLAYER(SPECIES_WOBBUFFET) { Speed(90); Moves(MOVE_STEALTH_ROCK, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); HP(1); Speed(80); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX) {
            Ability(ABILITY_RAGE_MODE); Nature(NATURE_HARDY); AttackIV(31); SpeedIV(31); Level(50);
            MaxHP(160); HP(hp); Speed(50); Item(item); Moves(MOVE_FIRE_PUNCH);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_STEALTH_ROCK); }
    } THEN {
        struct BattlePokemon live = *opponent;
        struct Pokemon party = gParties[B_TRAINER_OPPONENT_A][1];
        u32 speed = gAiLogicData->speedStats[B_BATTLER_1];
        PreviewSwitch();
        EXPECT_EQ(sPreview.hp, hp == 20 ? 0 : item == ITEM_SITRUS_BERRY ? 120 : item == ITEM_HEAVY_DUTY_BOOTS ? 100 : 80);
        if (hp != 20) {
            bool32 active = item == ITEM_NONE;
            EXPECT_EQ(sPreview.added, active ? TYPE_FIRE : TYPE_MYSTERY);
            EXPECT_EQ(sPreview.speed, active ? 80 : 50);
            EXPECT_EQ(sPreview.attack, active ? 145 : 130);
            u32 damage = 22 * 75 * sPreview.attack / player->defense / 50 + 2;
            EXPECT_EQ(sPreview.damage, active ? damage * 3 / 2 : damage);
        }
        EXPECT_EQ(memcmp(&live, opponent, sizeof(live)), 0);
        EXPECT_EQ(memcmp(&party, &gParties[B_TRAINER_OPPONENT_A][1], sizeof(party)), 0);
        EXPECT_EQ((u32)gBattleStruct->battlerState[B_BATTLER_1].virtualMode, VIRTUAL_ZEN_OWNS_PSYCHIC);
        EXPECT_EQ(gAiLogicData->speedStats[B_BATTLER_1], speed);
        EXPECT_EQ(gAiLogicData->abilities[B_BATTLER_1], ABILITY_ZEN_MODE);
        if (hp == 20) {
            gBattleStruct->battlerState[B_BATTLER_1].storedHealingWish = TRUE;
            PreviewSwitch();
            EXPECT_EQ(sPreview.hp, 140);
            EXPECT_EQ(sPreview.added, TYPE_MYSTERY);
            gBattleStruct->battlerState[B_BATTLER_1].storedHealingWish = FALSE;
            gBattleStruct->zmove.healReplacement = TRUE;
            PreviewSwitch();
            EXPECT_EQ(sPreview.hp, 0);
            gBattleStruct->zmove.healReplacement = FALSE;
        }
    }
}

AI_SINGLE_BATTLE_TEST("Mode AI Revival Blessing scores half HP Fire STAB but rejects a fatal Rock entry")
{
    bool32 rocks;
    PARAMETRIZE { rocks = FALSE; }
    PARAMETRIZE { rocks = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT);
        PLAYER(SPECIES_WOBBUFFET) { Moves(MOVE_STEALTH_ROCK, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_PAWMOT) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { MaxHP(200); HP(0); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_FROSMOTH) { MaxHP(200); HP(0); Ability(ABILITY_RAGE_MODE); Moves(MOVE_FLAMETHROWER); }
    } WHEN {
        TURN { MOVE(player, rocks ? MOVE_STEALTH_ROCK : MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(AI_SelectRevivalBlessingMon(B_BATTLER_1), rocks ? PARTY_SLOT_1 : PARTY_SLOT_2);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][2], MON_DATA_HP), 0);
    }
}

AI_SINGLE_BATTLE_TEST("Mode AI uses Zen defenses only on subsequent hits in a repeated Tackle matchup")
{
    bool32 zen;
    PARAMETRIZE { zen = TRUE; }
    PARAMETRIZE { zen = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT | AI_FLAG_SMART_MON_CHOICES);
        PLAYER(SPECIES_WOBBUFFET) { Level(50); HP(150); MaxHP(150); Speed(100); Attack(100); Moves(MOVE_TACKLE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Speed(80); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) {
            Level(50); MaxHP(100); HP(100); Defense(30); Speed(70);
            Ability(zen ? ABILITY_ZEN_MODE : ABILITY_SAND_VEIL); Moves(MOVE_SEISMIC_TOSS);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        PreviewSwitch();
        EXPECT_EQ(sPreview.hp, 100);
        EXPECT_EQ(sPreview.added, TYPE_MYSTERY);
        EXPECT_EQ(sPreview.wins, zen);
    }
}

AI_SINGLE_BATTLE_TEST("Mode AI leaves a copied Rage snapshot intact and restores live ownership after a Protean preview")
{
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT | AI_FLAG_SMART_MON_CHOICES);
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Moves(MOVE_TRANSFORM); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GRENINJA) { Ability(ABILITY_PROTEAN); Moves(MOVE_ICE_BEAM); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ(player->types[2], TYPE_FIRE);
        EXPECT_EQ(BattlerBenefitsFromAbilityScore(B_BATTLER_0, ABILITY_RAGE_MODE, gAiLogicData), NO_INCREASE);
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_ICE_BEAM, B_BATTLER_1, B_BATTLER_0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(effectiveness, UQ_4_12(2.0));
        PreviewSwitch();
        EXPECT(sPreview.damage > 0);
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ((u32)gBattleStruct->battlerState[B_BATTLER_0].virtualMode, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ((u32)gBattleStruct->battlerState[B_BATTLER_1].virtualMode, VIRTUAL_RAGE_OWNS_FIRE);
        EXPECT_EQ(opponent->types[2], TYPE_FIRE);
    }
}

AI_SINGLE_BATTLE_TEST("Mode AI reverts a Zen preview after a due Wish before the next complete attack")
{
    bool32 wish;
    PARAMETRIZE { wish = FALSE; }
    PARAMETRIZE { wish = TRUE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT | AI_FLAG_SMART_MON_CHOICES);
        PLAYER(SPECIES_WOBBUFFET) { Level(50); HP(150); MaxHP(150); Speed(100); Attack(100); Moves(MOVE_TACKLE, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Speed(80); Moves(MOVE_CELEBRATE); }
        // Fixed party Defense makes losing the projected Zen defense decisive.
        OPPONENT(SPECIES_GARCHOMP) {
            Level(50); MaxHP(100); HP(50); Defense(10); Speed(70);
            Ability(ABILITY_ZEN_MODE); Moves(MOVE_SEISMIC_TOSS);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        gBattleStruct->wish[B_BATTLER_1].partyId = PARTY_SLOT_1;
        gBattleStruct->wish[B_BATTLER_1].counter = wish;
        PreviewSwitch();
        EXPECT_EQ(sPreview.hp, 50);
        EXPECT_EQ(sPreview.added, TYPE_PSYCHIC);
        EXPECT_EQ(sPreview.wins, !wish);
        EXPECT_EQ(gBattleStruct->wish[B_BATTLER_1].counter, wish);
    }
}

AI_SINGLE_BATTLE_TEST("Mode AI respects Gas eligibility and Ability Shield when scoring a fresh entrant")
{
    bool32 shield;
    PARAMETRIZE { shield = TRUE; }
    PARAMETRIZE { shield = FALSE; }
    GIVEN {
        AI_FLAGS(AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_OMNISCIENT | AI_FLAG_SMART_MON_CHOICES);
        PLAYER(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WYNAUT) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) {
            Ability(ABILITY_RAGE_MODE); HP(1); Item(shield ? ITEM_ABILITY_SHIELD : ITEM_NONE); Moves(MOVE_FIRE_PUNCH);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        PreviewSwitch();
        EXPECT_EQ(sPreview.hp, 1);
        EXPECT_EQ(sPreview.added, shield || gAbilitiesInfo[ABILITY_RAGE_MODE].cantBeSuppressed ? TYPE_FIRE : TYPE_MYSTERY);
    }
}
