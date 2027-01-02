#include "global.h"
#include "test/battle.h"
#include "battle_controllers.h"
#include "battle_gfx_sfx_util.h"
#include "data.h"
#include "decompress.h"
#include "palette.h"
#include "reshow_battle_screen.h"
#include "battle_gimmick.h"
#include "battle_terastal.h"
#include "item.h"
#include "battle_info.h"
#include "battle_public_types.h"
#include "battle_set_effect.h"
#include "battle_script_commands.h"
#include "battle_end_turn.h"
#include "battle_ai_util.h"
#include "constants/battle_ai.h"
#include "battle_interface.h"
#include "config/battle_info.h"
#include "pokemon_icon.h"
#include "battle_main.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "random.h"
#include "string_util.h"
#include "text.h"
#include "constants/characters.h"
#include "constants/battle_info.h"
#include "constants/rgb.h"
#include "graphics.h"
#include "malloc.h"
#include "main.h"
#include "menu.h"
#include "window.h"

static void ExpectConcealed(enum BattlerId battler)
{
    u8 text[BATTLE_INFO_HP_TEXT_SIZE];
    for (u32 row = 0; row < 7; row++)
    {
        text[0] = CHAR_1;
        EXPECT_EQ(FormatBattleInfoStat(text, battler, row), -1);
        EXPECT_EQ(text[0], EOS);
    }
    text[0] = CHAR_1;
    EXPECT_EQ(FormatBattleInfoHP(text, battler), -1);
    EXPECT_EQ(text[0], EOS);
}

DOUBLE_BATTLE_TEST("Battle Info numbers require a living occupied local player slot")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Attack(11); }
        PLAYER(SPECIES_GARCHOMP) { Attack(22); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        static const u8 hidden[] = {
            BATTLE_CONTROLLER_NONE, BATTLE_CONTROLLER_PLAYER_PARTNER,
            BATTLE_CONTROLLER_LINK_PARTNER, BATTLE_CONTROLLER_RECORDED_PLAYER,
            BATTLE_CONTROLLER_RECORDED_PARTNER, BATTLE_CONTROLLER_OPPONENT,
            BATTLE_CONTROLLER_LINK_OPPONENT, BATTLE_CONTROLLER_RECORDED_OPPONENT,
            BATTLE_CONTROLLER_SAFARI, BATTLE_CONTROLLER_WALLY, BATTLE_CONTROLLER_OAK_OLD_MAN,
        };
        u8 saved[MAX_BATTLERS_COUNT];
        u8 text[BATTLE_INFO_HP_TEXT_SIZE];
        memcpy(saved, gBattlerBattleController, sizeof(saved));
        memset(gBattlerBattleController, BATTLE_CONTROLLER_PLAYER, sizeof(saved));
        EXPECT_EQ(FormatBattleInfoStat(text, B_BATTLER_0, 0), 36);
        EXPECT_EQ(StringCompare(text, COMPOUND_STRING("11")), 0);
        EXPECT_EQ(FormatBattleInfoStat(text, B_BATTLER_2, 0), 36);
        EXPECT_EQ(StringCompare(text, COMPOUND_STRING("22")), 0);
        EXPECT(FormatBattleInfoHP(text, B_BATTLER_2) >= 49);
        ExpectConcealed(B_BATTLER_1);
        ExpectConcealed(B_BATTLER_3);
        ExpectConcealed(MAX_BATTLERS_COUNT);
        u8 absent = gAbsentBattlerFlags;
        gAbsentBattlerFlags |= 1 << B_BATTLER_2;
        ExpectConcealed(B_BATTLER_2);
        gAbsentBattlerFlags = absent;
        u8 position = gBattlerPositions[2];
        gBattlerPositions[2] = B_POSITION_ABSENT;
        ExpectConcealed(B_BATTLER_2);
        gBattlerPositions[2] = position;
        for (u32 i = 0; i < ARRAY_COUNT(hidden); i++)
        {
            gBattlerBattleController[B_BATTLER_2] = hidden[i];
            ExpectConcealed(B_BATTLER_2);
        }
        memcpy(gBattlerBattleController, saved, sizeof(saved));
    }
}

SINGLE_BATTLE_TEST("Battle Info numbers fit guarded fields and refresh across visibility and digit changes")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        static const struct { u16 value; const u8 *digits; } cases[] = {
            {65535, COMPOUND_STRING("65535")}, {1, COMPOUND_STRING("1")},
            {0, COMPOUND_STRING("0")}, {9, COMPOUND_STRING("9")},
            {10, COMPOUND_STRING("10")}, {99, COMPOUND_STRING("99")},
            {100, COMPOUND_STRING("100")}, {999, COMPOUND_STRING("999")},
            {1000, COMPOUND_STRING("1000")}, {1428, COMPOUND_STRING("1428")},
        };
        u8 stat[BATTLE_INFO_STAT_TEXT_SIZE + 2], hp[BATTLE_INFO_HP_TEXT_SIZE + 2];
        memset(stat, 0x55, sizeof(stat));
        memset(hp, 0x55, sizeof(hp));
        struct BattlePokemon saved = *player;
        u8 controller = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        ExpectConcealed(B_BATTLER_2);
        for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
        {
            u32 n = StringLength(cases[i].digits);
            player->attack = cases[i].value;
            player->hp = player->maxHP = max(1, cases[i].value);
            EXPECT_EQ(FormatBattleInfoStat(stat + 1, B_BATTLER_0, 0), 46 - 5 * n);
            EXPECT_EQ(stat[n + 1], EOS);
            EXPECT_EQ(StringCompare(stat + 1, cases[i].digits), 0);
            EXPECT_EQ(GetStringWidth(FONT_SMALL_NARROW, stat + 1, 0), 5 * n);
            if (cases[i].value != 0)
            {
                u32 width = 4 * (2 * n + 1);
                EXPECT_EQ(FormatBattleInfoHP(hp + 1, B_BATTLER_0), 49 + (44 - width) / 2);
                EXPECT_EQ(hp[2 * n + 2], EOS);
                EXPECT_EQ(hp[n + 1], CHAR_SLASH);
                EXPECT_EQ(memcmp(hp + 1, cases[i].digits, n), 0);
                EXPECT_EQ(StringCompare(hp + n + 2, cases[i].digits), 0);
                EXPECT_EQ(GetStringWidth(FONT_SMALL_NARROWER, hp + 1, 0), width);
            }
            EXPECT_EQ(FormatBattleInfoStat(stat + 1, B_BATTLER_1, 0), -1);
            EXPECT_EQ(FormatBattleInfoHP(hp + 1, B_BATTLER_1), -1);
            EXPECT_EQ(stat[1], EOS);
            EXPECT_EQ(hp[1], EOS);
            EXPECT_EQ(stat[0], 0x55);
            EXPECT_EQ(stat[sizeof(stat) - 1], 0x55);
            EXPECT_EQ(hp[0], 0x55);
            EXPECT_EQ(hp[sizeof(hp) - 1], 0x55);
        }
        player->hp = 0;
        ExpectConcealed(B_BATTLER_0);
        *player = saved;
        gBattlerBattleController[0] = controller;
    }
}

// The headless runner replaces the normal command controllers. Supply only the local tag.
static void ExpectLocalStat(u32 row, const u8 *expected)
{
    u8 controller = gBattlerBattleController[0];
    u8 text[BATTLE_INFO_STAT_TEXT_SIZE];
    gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
    s32 x = FormatBattleInfoStat(text, B_BATTLER_0, row);
    gBattlerBattleController[0] = controller;
    EXPECT(x >= 21);
    EXPECT_EQ(StringCompare(text, expected), 0);
}

SINGLE_BATTLE_TEST("Battle Info numbers read local live rows under Illusion without stages or situational boosts")
{
    GIVEN {
        PLAYER(SPECIES_ZOROARK) {
            Ability(ABILITY_ILLUSION); Item(ITEM_CHOICE_BAND);
            Attack(111); Defense(82); SpAttack(143); SpDefense(74); Speed(105);
        }
        PLAYER(SPECIES_SLOWPOKE) { Speed(30); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_SWORDS_DANCE); }
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        struct BattlePokemon mon = *player;
        struct Pokemon party = gParties[B_TRAINER_PLAYER][0];
        struct BattlerState state = gBattleStruct->battlerState[0];
        ExpectLocalStat(0, COMPOUND_STRING("111"));
        ExpectLocalStat(1, COMPOUND_STRING("82"));
        ExpectLocalStat(2, COMPOUND_STRING("143"));
        ExpectLocalStat(3, COMPOUND_STRING("74"));
        ExpectLocalStat(4, COMPOUND_STRING("105"));
        u8 controller = gBattlerBattleController[0];
        u8 text[BATTLE_INFO_HP_TEXT_SIZE];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(FormatBattleInfoStat(text, B_BATTLER_0, 5), -1);
        EXPECT_EQ(FormatBattleInfoStat(text, B_BATTLER_0, 6), -1);
        EXPECT(FormatBattleInfoHP(text, B_BATTLER_0) >= 49);
        gBattlerBattleController[0] = controller;
        EXPECT_EQ(memcmp(&mon, player, sizeof(mon)), 0);
        EXPECT_EQ(memcmp(&party, &gParties[B_TRAINER_PLAYER][0], sizeof(party)), 0);
        EXPECT_EQ(memcmp(&state, &gBattleStruct->battlerState[0], sizeof(state)), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info numbers reflect settled Zen Mode defenses and Speed")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) {
            Ability(ABILITY_ZEN_MODE); Level(50); Nature(NATURE_HARDY);
            DefenseIV(0); SpDefenseIV(0); SpeedIV(0); HP(1);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_0), ABILITY_ZEN_MODE);
        ExpectLocalStat(1, COMPOUND_STRING("135"));
        ExpectLocalStat(3, COMPOUND_STRING("125"));
        ExpectLocalStat(4, COMPOUND_STRING("67"));
    }
}

SINGLE_BATTLE_TEST("Battle Info numbers keep a Transform snapshot after source departure until true switching")
{
    bool32 reset;
    PARAMETRIZE { reset = FALSE; }
    PARAMETRIZE { reset = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Attack(57); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP) { Attack(191); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
        if (reset) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        ExpectLocalStat(0, reset ? COMPOUND_STRING("57") : COMPOUND_STRING("191"));
        ExpectConcealed(B_BATTLER_1);
    }
}

SINGLE_BATTLE_TEST("Battle Info numbers follow Power Trick, Power Split, Guard Split and Speed Swap")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_POWER_TRICK; }
    PARAMETRIZE { move = MOVE_POWER_SPLIT; }
    PARAMETRIZE { move = MOVE_GUARD_SPLIT; }
    PARAMETRIZE { move = MOVE_SPEED_SWAP; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Attack(80); Defense(90); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(40); Defense(50); Speed(60); }
    } WHEN {
        TURN { MOVE(player, move); }
    } THEN {
        if (move == MOVE_POWER_TRICK) {
            ExpectLocalStat(0, COMPOUND_STRING("90"));
            ExpectLocalStat(1, COMPOUND_STRING("80"));
        } else if (move == MOVE_POWER_SPLIT)
            ExpectLocalStat(0, COMPOUND_STRING("60"));
        else if (move == MOVE_GUARD_SPLIT)
            ExpectLocalStat(1, COMPOUND_STRING("70"));
        else
            ExpectLocalStat(4, COMPOUND_STRING("60"));
    }
}

SINGLE_BATTLE_TEST("Battle Info numbers center scaled current and maximum Dynamax HP")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Level(100); HPIV(0); HP(91); DynamaxLevel(10); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), GIMMICK_DYNAMAX);
        u8 controller = gBattlerBattleController[0];
        u8 text[BATTLE_INFO_HP_TEXT_SIZE];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(FormatBattleInfoHP(text, B_BATTLER_0), 57);
        gBattlerBattleController[0] = controller;
        EXPECT_EQ(StringCompare(text, COMPOUND_STRING("182/620")), 0);
    }
}

WILD_BATTLE_TEST("Battle Info numbers stay concealed for a wild Imposter copying the local player")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT(opponent->volatiles.transformed);
        u8 controller = gBattlerBattleController[1];
        gBattlerBattleController[1] = BATTLE_CONTROLLER_OPPONENT;
        ExpectConcealed(B_BATTLER_1);
        gBattlerBattleController[1] = controller;
    }
}

SINGLE_BATTLE_TEST("Battle Info queries preserve gameplay item attribution including nested Shield checks")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { Ability(ABILITY_KLUTZ); Item(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        const enum BattlerId b = B_BATTLER_0;
        enum BattlerId saved = gPotentialItemEffectBattler;
        struct BattlePokemon mon = *player;
        gPotentialItemEffectBattler = B_BATTLER_1;
        EXPECT_EQ(GetBattlerAbilityNoAbilityShield(b), ABILITY_KLUTZ);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_1);
        EXPECT_EQ(GetBattlerHoldEffectInternal(b, ABILITY_KLUTZ), HOLD_EFFECT_NONE);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_1);
        // The inner Shield lookup attributes even though the outer Klutz check fails.
        EXPECT_EQ(GetBattlerHoldEffect(b), HOLD_EFFECT_NONE);
        EXPECT_EQ(gPotentialItemEffectBattler, b);
        gPotentialItemEffectBattler = B_BATTLER_1;
        player->volatiles.embargoTimer = 1;
        EXPECT_EQ(GetBattlerAbilityIgnoreMoldBreaker(b), ABILITY_KLUTZ);
        EXPECT_EQ(GetBattlerHoldEffect(b), HOLD_EFFECT_NONE);
        EXPECT_EQ(GetBattlerHoldEffectIgnoreAbility(b), HOLD_EFFECT_NONE);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_1);
        EXPECT_EQ(GetBattlerHoldEffectIgnoreNegation(b), HOLD_EFFECT_LEFTOVERS);
        EXPECT_EQ(gPotentialItemEffectBattler, b);
        gPotentialItemEffectBattler = B_BATTLER_1;
        player->item = ITEM_AMULET_COIN;
        EXPECT_EQ(GetBattlerHoldEffectInternal(b, ABILITY_KLUTZ), HOLD_EFFECT_DOUBLE_PRIZE);
        EXPECT_EQ(gPotentialItemEffectBattler, b);
        player->volatiles.embargoTimer = 0;
        player->item = ITEM_NONE;
        gPotentialItemEffectBattler = B_BATTLER_1;
        EXPECT_EQ(GetBattlerHoldEffectIgnoreAbility(b), HOLD_EFFECT_NONE);
        EXPECT_EQ(gPotentialItemEffectBattler, b);
        *player = mon;
        gPotentialItemEffectBattler = B_BATTLER_1;
        for (u32 i = 0; i < 2; i++)
        {
            gBattleStruct->battlerState[b].notOnField = i == 0;
            gSpecialStatuses[b].attackerInParty = i == 1;
            EXPECT_EQ(GetBattlerAbility(b), ABILITY_NONE);
            EXPECT_EQ(GetBattlerHoldEffect(b), HOLD_EFFECT_NONE);
            EXPECT_EQ(GetBattlerHoldEffectIgnoreAbility(b), HOLD_EFFECT_NONE);
            EXPECT_EQ(GetBattlerHoldEffectIgnoreNegation(b), HOLD_EFFECT_NONE);
            EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_1);
        }
        gSpecialStatuses[b].attackerInParty = FALSE;
        gPotentialItemEffectBattler = saved;
    }
}

// Compare only lasting contexts here. Active move bypass has a separate test.
static void ExpectEffects(enum BattlerId b, enum Ability ability, enum HoldEffect raw, enum HoldEffect effective)
{
    enum BattlerId saved = gPotentialItemEffectBattler;
    gPotentialItemEffectBattler = b == B_BATTLER_0 ? B_BATTLER_1 : B_BATTLER_0;
    enum BattlerId sentinel = gPotentialItemEffectBattler;
    struct BattlerEffects effects = InspectBattlerEffects(b);
    EXPECT_EQ(gPotentialItemEffectBattler, sentinel);
    EXPECT(effects.valid);
    EXPECT_EQ(effects.rawAbility, gBattleMons[b].ability);
    EXPECT_EQ(effects.item, gBattleMons[b].item);
    EXPECT_EQ(effects.ability, ability);
    EXPECT_EQ(effects.rawHoldEffect, raw);
    EXPECT_EQ(effects.holdEffect, effective);
    EXPECT_EQ(GetBattlerAbilityIgnoreMoldBreaker(b), ability);
    EXPECT_EQ(GetBattlerHoldEffectIgnoreNegation(b), raw);
    EXPECT_EQ(GetBattlerHoldEffect(b), effective);
    gPotentialItemEffectBattler = saved;
}

DOUBLE_BATTLE_TEST("Battle Info queries distinguish lasting Gas, provider suppression and Shield availability")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_HUGE_POWER); }
        PLAYER(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        struct BattlePokemon mon = *playerLeft;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        ExpectEffects(B_BATTLER_2, ABILITY_NEUTRALIZING_GAS, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        playerRight->volatiles.gastroAcid = TRUE;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        opponentLeft->volatiles.gastroAcid = TRUE;
        ExpectEffects(B_BATTLER_0, ABILITY_HUGE_POWER, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        playerRight->volatiles.gastroAcid = FALSE;
        opponentLeft->volatiles.gastroAcid = FALSE;
        playerLeft->item = ITEM_ABILITY_SHIELD;
        ExpectEffects(B_BATTLER_0, ABILITY_HUGE_POWER, HOLD_EFFECT_ABILITY_SHIELD, HOLD_EFFECT_ABILITY_SHIELD);
        playerLeft->volatiles.embargoTimer = 1;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_ABILITY_SHIELD, HOLD_EFFECT_NONE);
        playerLeft->volatiles.embargoTimer = 0;
        gFieldStatuses |= STATUS_FIELD_MAGIC_ROOM;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_ABILITY_SHIELD, HOLD_EFFECT_NONE);
        gFieldStatuses &= ~STATUS_FIELD_MAGIC_ROOM;
        // Shield protects Klutz from Gas, then Klutz blocks the ordinary effect.
        playerLeft->ability = ABILITY_KLUTZ;
        ExpectEffects(B_BATTLER_0, ABILITY_KLUTZ, HOLD_EFFECT_ABILITY_SHIELD, HOLD_EFFECT_NONE);
        playerLeft->item = ITEM_LEFTOVERS;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_LEFTOVERS, HOLD_EFFECT_LEFTOVERS);
        for (u32 i = 0; i < 2; i++)
        {
            enum Ability mode = i ? ABILITY_RAGE_MODE : ABILITY_ZEN_MODE;
            playerLeft->ability = mode;
            EXPECT_EQ((u32)gAbilitiesInfo[mode].cantBeSuppressed, B_UPDATED_ABILITY_DATA >= GEN_7);
            EXPECT_EQ((u32)gAbilitiesInfo[mode].cantBeOverwritten, B_UPDATED_ABILITY_DATA >= GEN_7);
            EXPECT_EQ((u32)gAbilitiesInfo[mode].cantBeSwapped, B_UPDATED_ABILITY_DATA >= GEN_7);
            ExpectEffects(B_BATTLER_0, B_UPDATED_ABILITY_DATA >= GEN_7 ? mode : ABILITY_NONE,
                          HOLD_EFFECT_LEFTOVERS, HOLD_EFFECT_LEFTOVERS);
        }
        *playerLeft = mon;
    }
}

SINGLE_BATTLE_TEST("Battle Info queries distinguish held effects, Klutz, Gastro Acid and per-battler Enigma data")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_KLUTZ); Item(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        struct BattlePokemon mon = *player;
        ExpectEffects(B_BATTLER_0, ABILITY_KLUTZ, HOLD_EFFECT_LEFTOVERS, HOLD_EFFECT_NONE);
        player->volatiles.gastroAcid = TRUE;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_LEFTOVERS, HOLD_EFFECT_LEFTOVERS);
        player->item = ITEM_ABILITY_SHIELD;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_ABILITY_SHIELD, HOLD_EFFECT_ABILITY_SHIELD);
        player->volatiles.gastroAcid = FALSE;
        player->item = ITEM_AMULET_COIN;
        gFieldStatuses |= STATUS_FIELD_MAGIC_ROOM;
        ExpectEffects(B_BATTLER_0, ABILITY_KLUTZ, HOLD_EFFECT_DOUBLE_PRIZE, HOLD_EFFECT_DOUBLE_PRIZE);
        player->item = ITEM_POTION;
        ExpectEffects(B_BATTLER_0, ABILITY_KLUTZ, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        player->item = ITEM_NONE;
        ExpectEffects(B_BATTLER_0, ABILITY_KLUTZ, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        u8 saved = gEnigmaBerries[0].holdEffect;
        player->item = ITEM_ENIGMA_BERRY_E_READER;
        gEnigmaBerries[0].holdEffect = HOLD_EFFECT_CHOICE_BAND;
        ExpectEffects(B_BATTLER_0, ABILITY_KLUTZ, HOLD_EFFECT_CHOICE_BAND, HOLD_EFFECT_NONE);
        gFieldStatuses &= ~STATUS_FIELD_MAGIC_ROOM;
        player->ability = ABILITY_NONE;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_CHOICE_BAND, HOLD_EFFECT_CHOICE_BAND);
        gEnigmaBerries[0].holdEffect = saved;
        *player = mon;
    }
}

SINGLE_BATTLE_TEST("Battle Info queries ignore move bypass without changing subsequent gameplay or observation state")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_LEVITATE); Item(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_MOLD_BREAKER); }
    } WHEN {
        TURN {}
    } THEN {
        enum BattlerId attacker = gBattlerAttacker;
        enum BattlerId saved = gPotentialItemEffectBattler;
        bool32 active = gBattleStruct->moldBreakerActive;
        gBattlerAttacker = B_BATTLER_1;
        gBattleStruct->moldBreakerActive = TRUE;
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_NONE);
        struct BattleHistory history = *gBattleHistory;
        struct BattlePokemon mon = *player;
        struct BattlerState state = gBattleStruct->battlerState[0];
        struct PartyState partyState = gBattleStruct->partyState[B_TRAINER_PLAYER][0];
        struct Pokemon party = gParties[B_TRAINER_PLAYER][0];
        rng_value_t rng = gRngValue;
        for (u32 i = 0; i < 2; i++)
        {
            gPotentialItemEffectBattler = B_BATTLER_2;
            struct BattlerEffects a = InspectBattlerEffects(i);
            struct BattlerEffects b = InspectBattlerEffects(1 - i);
            EXPECT_EQ(a.ability, i ? ABILITY_MOLD_BREAKER : ABILITY_LEVITATE);
            EXPECT_EQ(b.ability, i ? ABILITY_LEVITATE : ABILITY_MOLD_BREAKER);
            EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_2);
        }
        EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(memcmp(&mon, player, sizeof(mon)), 0);
        EXPECT_EQ(memcmp(&state, &gBattleStruct->battlerState[0], sizeof(state)), 0);
        EXPECT_EQ(memcmp(&partyState, &gBattleStruct->partyState[B_TRAINER_PLAYER][0], sizeof(partyState)), 0);
        EXPECT_EQ(memcmp(&party, &gParties[B_TRAINER_PLAYER][0], sizeof(party)), 0);
        EXPECT_EQ((u32)gBattleStruct->moldBreakerActive, TRUE);
        EXPECT_EQ(GetBattlerAbility(B_BATTLER_0), ABILITY_NONE);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_0);
        EXPECT_EQ(GetBattlerAbilityIgnoreMoldBreaker(B_BATTLER_0), ABILITY_LEVITATE);
        gBattleStruct->moldBreakerActive = active;
        gBattlerAttacker = attacker;
        gPotentialItemEffectBattler = saved;
    }
}

SINGLE_BATTLE_TEST("Battle Info queries reject invalid, absent, fainted and party contexts without attribution")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        enum BattlerId saved = gPotentialItemEffectBattler;
        gPotentialItemEffectBattler = B_BATTLER_1;
        EXPECT(!InspectBattlerEffects(MAX_BATTLERS_COUNT).valid);
        EXPECT(!InspectBattlerEffects(B_BATTLER_2).valid);
        gBattleStruct->battlerState[0].notOnField = TRUE;
        EXPECT(!InspectBattlerEffects(B_BATTLER_0).valid);
        gBattleStruct->battlerState[0].notOnField = FALSE;
        gSpecialStatuses[0].attackerInParty = TRUE;
        EXPECT(!InspectBattlerEffects(B_BATTLER_0).valid);
        gSpecialStatuses[0].attackerInParty = FALSE;
        u8 absent = gAbsentBattlerFlags;
        gAbsentBattlerFlags |= 1;
        EXPECT(!InspectBattlerEffects(B_BATTLER_0).valid);
        gAbsentBattlerFlags = absent;
        u16 hp = player->hp;
        player->hp = 0;
        EXPECT(!InspectBattlerEffects(B_BATTLER_0).valid);
        player->hp = hp;
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_1);
        gPotentialItemEffectBattler = saved;
    }
}

SINGLE_BATTLE_TEST("Battle Info queries use live Skill Swap, Transform and Imposter assignments")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SKILL_SWAP; }
    PARAMETRIZE { move = MOVE_TRANSFORM; }
    PARAMETRIZE { move = MOVE_NONE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(move == MOVE_NONE ? ABILITY_IMPOSTER : ABILITY_LIMBER); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FLOWER_GIFT); Moves(MOVE_CELEBRATE); }
    } WHEN {
        if (move == MOVE_NONE)
            TURN {}
        else
            TURN { MOVE(player, move); }
    } THEN {
        ExpectEffects(B_BATTLER_0, ABILITY_FLOWER_GIFT, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        if (move != MOVE_SKILL_SWAP)
            EXPECT(player->volatiles.transformed);
        else
            EXPECT_EQ(opponent->ability, ABILITY_LIMBER);
    }
}

SINGLE_BATTLE_TEST("Battle Info queries separate exhausted abilities from transformed Comatose suppression")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
        ExpectEffects(B_BATTLER_0, ABILITY_DISGUISE, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        struct BattlePokemon mon = *player;
        player->ability = ABILITY_COMATOSE;
        player->volatiles.gastroAcid = TRUE;
        ExpectEffects(B_BATTLER_0, ABILITY_COMATOSE, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        player->volatiles.transformed = TRUE;
        ExpectEffects(B_BATTLER_0, ABILITY_NONE, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        *player = mon;
    }
}

SINGLE_BATTLE_TEST("Battle Info queries track item exchange, removal, consumption and restoration")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_TRICK; }
    PARAMETRIZE { move = MOVE_KNOCK_OFF; }
    PARAMETRIZE { move = MOVE_NONE; }
    PARAMETRIZE { move = MOVE_RECYCLE; }
    GIVEN {
        PLAYER(SPECIES_MEW) {
            Ability(ABILITY_SYNCHRONIZE);
            if (move == MOVE_NONE || move == MOVE_RECYCLE) {
                Item(ITEM_ORAN_BERRY); HP(55); MaxHP(100);
            } else {
                Item(ITEM_LEFTOVERS);
            }
        }
        OPPONENT(SPECIES_MEW) {
            Level(10);
            if (move == MOVE_TRICK)
                Item(ITEM_CHOICE_BAND);
        }
    } WHEN {
        if (move == MOVE_TRICK || move == MOVE_KNOCK_OFF)
            TURN { MOVE(opponent, move); }
        else {
            TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
            if (move == MOVE_RECYCLE)
                TURN { MOVE(player, MOVE_RECYCLE); }
        }
    } THEN {
        if (move == MOVE_TRICK) {
            EXPECT_EQ(player->item, ITEM_CHOICE_BAND);
            ExpectEffects(B_BATTLER_0, ABILITY_SYNCHRONIZE, HOLD_EFFECT_CHOICE_BAND, HOLD_EFFECT_CHOICE_BAND);
        } else if (move == MOVE_RECYCLE) {
            EXPECT_EQ(player->item, ITEM_ORAN_BERRY);
            ExpectEffects(B_BATTLER_0, ABILITY_SYNCHRONIZE, HOLD_EFFECT_RESTORE_HP, HOLD_EFFECT_RESTORE_HP);
        } else {
            EXPECT_EQ(player->item, ITEM_NONE);
            ExpectEffects(B_BATTLER_0, ABILITY_SYNCHRONIZE, HOLD_EFFECT_NONE, HOLD_EFFECT_NONE);
        }
    }
}

enum ExpectedMark { BLANK_MARK, CHECK_MARK, CROSS_MARK };

static u8 ExpectedMarkPixel(enum ExpectedMark mark, u32 x, u32 y)
{
    static const char check[8][9] = {
        "......o.", ".....o#o", "....o##o", ".o.o##o.",
        "o#o##o..", "o###o...", ".o#o....", "..o.....",
    };
    static const char cross[8][9] = {
        ".o....o.", "o#o..o#o", "o##oo##o", ".o####o.",
        ".o####o.", "o##oo##o", "o#o..o#o", ".o....o.",
    };
    const char (*shape)[9] = mark == CHECK_MARK ? check : cross;
    if (mark != BLANK_MARK)
    {
        if (shape[y][x] == '#')
            return mark == CHECK_MARK ? 9 : 11;
        if (shape[y][x] == 'o')
            return 4;
    }
    return 5; // Existing nontransparent pixel must survive.
}

// Exercise the real 4bpp window writer without opening the interactive menu.
static void ExpectHeaderMarks(enum BattlerId battler, enum ExpectedMark item, enum ExpectedMark ability)
{
    const u32 size = 15 * 12 * 32;
    u8 *guarded = Alloc(size + 64);
    EXPECT(guarded != NULL);
    memset(guarded, 0x55, size + 64);
    struct Window saved = gWindows[0];
    gWindows[0] = (struct Window){
        .window = { .width = 15, .height = 12 },
        .tileData = guarded + 32,
    };
    enum BattlerId attribution = gPotentialItemEffectBattler;
    gPotentialItemEffectBattler = B_BATTLER_3;
    DrawBattleInfoAvailability(0, B_BATTLER_0);
    FillWindowPixelBuffer(0, 0x55);
    DrawBattleInfoAvailability(0, battler);
    gWindows[0] = saved;
    EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_3);
    gPotentialItemEffectBattler = attribution;

    for (u32 i = 0; i < 2; i++)
    {
        for (u32 y = 0; y < 8; y++)
        {
            for (u32 x = 0; x < 8; x++)
            {
                u32 px = 100 + x, py = (i ? 60 : 37) + y;
                u32 tile = (py / 8) * 15 + px / 8;
                u8 *byte = guarded + 32 + tile * 32 + (py % 8) * 4 + (px % 8) / 2;
                u32 shift = (px % 2) * 4;
                EXPECT_EQ((*byte >> shift) & 15, ExpectedMarkPixel(i ? ability : item, x, y));
                *byte = (*byte & ~(15 << shift)) | (5 << shift);
            }
        }
    }
    for (u32 i = 0; i < size + 64; i++)
        EXPECT_EQ(guarded[i], 0x55);
    Free(guarded);
}

DOUBLE_BATTLE_TEST("Battle Info marks use local control and preserve concealed and transparent pixels")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_FLOWER_GIFT); Item(ITEM_CHOICE_BAND); }
        PLAYER(SPECIES_MEW) { Ability(ABILITY_ZEN_MODE); Item(ITEM_ORAN_BERRY); }
        OPPONENT(SPECIES_MEW) { Item(ITEM_LEFTOVERS); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleInfoTextPalette[9], RGB(15, 25, 14));
        EXPECT_EQ(gBattleInfoTextPalette[11], RGB(31, 0, 0));
        EXPECT_EQ(gBattleInfoTextPalette[4], RGB(0, 0, 0));
        u8 controllers[MAX_BATTLERS_COUNT];
        memcpy(controllers, gBattlerBattleController, sizeof(controllers));
        memset(gBattlerBattleController, BATTLE_CONTROLLER_PLAYER, sizeof(controllers));
        ExpectHeaderMarks(B_BATTLER_0, CHECK_MARK, CHECK_MARK);
        playerLeft->volatiles.gastroAcid = TRUE;
        playerLeft->volatiles.embargoTimer = 1;
        ExpectHeaderMarks(B_BATTLER_0, CROSS_MARK, CROSS_MARK);
        ExpectHeaderMarks(B_BATTLER_2, CHECK_MARK, CHECK_MARK); // Both fields change red to green.
        playerLeft->volatiles.gastroAcid = FALSE;
        playerLeft->volatiles.embargoTimer = 0;
        ExpectHeaderMarks(B_BATTLER_1, BLANK_MARK, BLANK_MARK);
        ExpectHeaderMarks(MAX_BATTLERS_COUNT, BLANK_MARK, BLANK_MARK);
        static const u8 hidden[] = {
            BATTLE_CONTROLLER_PLAYER_PARTNER, BATTLE_CONTROLLER_LINK_PARTNER,
            BATTLE_CONTROLLER_RECORDED_PLAYER, BATTLE_CONTROLLER_RECORDED_PARTNER, BATTLE_CONTROLLER_NONE,
        };
        for (u32 i = 0; i < ARRAY_COUNT(hidden); i++)
        {
            gBattlerBattleController[2] = hidden[i];
            ExpectHeaderMarks(B_BATTLER_2, BLANK_MARK, BLANK_MARK);
        }
        gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER;
        gSpecialStatuses[2].attackerInParty = TRUE;
        ExpectHeaderMarks(B_BATTLER_2, BLANK_MARK, BLANK_MARK);
        gSpecialStatuses[2].attackerInParty = FALSE;
        u16 hp = playerRight->hp;
        playerRight->hp = 0;
        ExpectHeaderMarks(B_BATTLER_2, BLANK_MARK, BLANK_MARK);
        playerRight->hp = hp;
        ExpectHeaderMarks(B_BATTLER_2, CHECK_MARK, CHECK_MARK);
        memcpy(gBattlerBattleController, controllers, sizeof(controllers));
    }
}

SINGLE_BATTLE_TEST("Battle Info marks independently follow suppression, Shield, Klutz and current assignments")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_HUGE_POWER); Item(ITEM_CHOICE_BAND); }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN {}
    } THEN {
        u8 controller = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        struct BattlePokemon mon = *player;
        struct BattleHistory history = *gBattleHistory;
        struct BattlerState state = gBattleStruct->battlerState[0];
        struct Pokemon party = gParties[B_TRAINER_PLAYER][0];
        rng_value_t rng = gRngValue;
        ExpectHeaderMarks(B_BATTLER_0, CHECK_MARK, CROSS_MARK);
        EXPECT_EQ(memcmp(&mon, player, sizeof(mon)), 0);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(memcmp(&state, &gBattleStruct->battlerState[0], sizeof(state)), 0);
        EXPECT_EQ(memcmp(&party, &gParties[B_TRAINER_PLAYER][0], sizeof(party)), 0);
        EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
        player->item = ITEM_ABILITY_SHIELD;
        ExpectHeaderMarks(B_BATTLER_0, CHECK_MARK, CHECK_MARK);
        gFieldStatuses |= STATUS_FIELD_MAGIC_ROOM;
        ExpectHeaderMarks(B_BATTLER_0, CROSS_MARK, CROSS_MARK);
        gFieldStatuses &= ~STATUS_FIELD_MAGIC_ROOM;
        player->ability = ABILITY_KLUTZ;
        ExpectHeaderMarks(B_BATTLER_0, CROSS_MARK, CHECK_MARK);
        player->item = ITEM_CHOICE_BAND;
        ExpectHeaderMarks(B_BATTLER_0, CHECK_MARK, CROSS_MARK);
        opponent->volatiles.gastroAcid = TRUE;
        ExpectHeaderMarks(B_BATTLER_0, CROSS_MARK, CHECK_MARK);
        player->item = ITEM_AMULET_COIN;
        ExpectHeaderMarks(B_BATTLER_0, CHECK_MARK, CHECK_MARK);
        player->ability = ABILITY_NONE;
        player->item = ITEM_POTION;
        ExpectHeaderMarks(B_BATTLER_0, BLANK_MARK, BLANK_MARK);
        player->item = ITEM_CHOICE_BAND;
        player->volatiles.embargoTimer = 1;
        ExpectHeaderMarks(B_BATTLER_0, CROSS_MARK, BLANK_MARK);
        player->volatiles.embargoTimer = 0;
        ExpectHeaderMarks(B_BATTLER_0, CHECK_MARK, BLANK_MARK);
        opponent->volatiles.gastroAcid = FALSE;
        *player = mon;
        gBattlerBattleController[0] = controller;
    }
}

SINGLE_BATTLE_TEST("Battle Info marks keep broken abilities available and reflect consumption and Recycle")
{
    bool32 restore;
    PARAMETRIZE { restore = FALSE; }
    PARAMETRIZE { restore = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_DISGUISE); Item(ITEM_ORAN_BERRY); MaxHP(100); HP(68); }
        OPPONENT(SPECIES_MEW) { Level(10); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); }
        TURN { MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (restore)
            TURN { MOVE(player, MOVE_RECYCLE); }
    } THEN {
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
        EXPECT_EQ(player->item, restore ? ITEM_ORAN_BERRY : ITEM_NONE);
        u8 controller = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        ExpectHeaderMarks(B_BATTLER_0, restore ? CHECK_MARK : BLANK_MARK, CHECK_MARK);
        gBattlerBattleController[0] = controller;
    }
}

TEST("Battle Info marks leave heading clearance and the complete name fitting budget")
{
    const u8 *names[] = {
        gAbilitiesInfo[ABILITY_ELECTROMORPHOSIS].name,
        gAbilitiesInfo[ABILITY_SUPERSWEET_SYRUP].name,
        GetItemName(ITEM_PEWTER_CRUNCHIES),
        GetItemName(ITEM_ABILITY_CAPSULE),
    };
    u32 budget = B_INFO_DETAIL_ITEM_WIN_W * 8 - 6;
    EXPECT_EQ(budget, 66);
    EXPECT_LT(50 + GetStringWidth(FONT_SHORT_NARROW, COMPOUND_STRING("Held Item"), 0), 100);
    EXPECT_LT(50 + GetStringWidth(FONT_SHORT_NARROW, COMPOUND_STRING("Ability"), 0), 100);
    for (u32 i = 0; i < ARRAY_COUNT(names); i++)
    {
        u32 font = GetFontIdToFit(names[i], FONT_SMALL, 0, budget);
        EXPECT_LE(GetStringWidth(font, names[i], 0), budget);
    }
}

SINGLE_BATTLE_TEST("Battle Info Speed baseline preserves gameplay rounding, weather attribution and lazy Paradox selection")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        struct BattlePokemon mon = *player;
        u16 weather = gBattleWeather;
        u32 side = gSideStatuses[B_SIDE_PLAYER];
        enum BattlerId saved = gPotentialItemEffectBattler;
        enum Ability other = opponent->ability;
        player->speed = 101;
        player->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE + 1;
        gBattleWeather = B_WEATHER_NONE;
        gPotentialItemEffectBattler = B_BATTLER_2;
        EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_SWIFT_SWIM, HOLD_EFFECT_CHOICE_SCARF), 226);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_2);
        gBattleWeather = B_WEATHER_RAIN_NORMAL;
        gSideStatuses[B_SIDE_PLAYER] = SIDE_STATUS_TAILWIND | SIDE_STATUS_SWAMP;
        player->status1 = STATUS1_PARALYSIS;
        EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_SWIFT_SWIM, HOLD_EFFECT_CHOICE_SCARF), 113);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_1);
        EXPECT_EQ((u32)player->volatiles.paradoxBoostedStat, 0);
        opponent->ability = ABILITY_CLOUD_NINE;
        EXPECT_EQ(GetWeather(), B_WEATHER_NONE);
        opponent->ability = other;
        gSideStatuses[B_SIDE_PLAYER] = side;
        player->status1 = STATUS1_NONE;
        player->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE;
        player->speed = 501;
        gBattleWeather = B_WEATHER_SUN_NORMAL;
        EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_PROTOSYNTHESIS, HOLD_EFFECT_NONE), 751);
        EXPECT_EQ((u32)player->volatiles.paradoxBoostedStat, STAT_SPEED);
        player->attack = 600;
        EXPECT_EQ(GetBattlerTotalSpeedStat(B_BATTLER_0, ABILITY_PROTOSYNTHESIS, HOLD_EFFECT_NONE), 751);
        *player = mon;
        gBattleWeather = weather;
        gPotentialItemEffectBattler = saved;
    }
}

static void ExpectSettledSpeed(u32 expected)
{
    const enum BattlerId b = B_BATTLER_0;
    enum BattlerId saved = gPotentialItemEffectBattler;
    gPotentialItemEffectBattler = B_BATTLER_2;
    u32 speed;
    EXPECT(InspectBattlerSpeed(b, &speed));
    EXPECT_EQ(speed, expected);
    EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_2);
    enum Ability ability = GetBattlerAbility(b);
    enum HoldEffect item = GetBattlerHoldEffect(b);
    EXPECT_EQ(GetBattlerTotalSpeedStat(b, ability, item), speed);
    gPotentialItemEffectBattler = saved;
}

SINGLE_BATTLE_TEST("Battle Info Speed shares staged, weather, item and field arithmetic with gameplay")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        static const struct {
            enum Ability ability;
            enum Item item;
            u16 weather;
            u32 expected;
        } cases[] = {
            {ABILITY_NONE, ITEM_NONE, 0, 101},
            {ABILITY_SWIFT_SWIM, ITEM_CHOICE_SCARF, B_WEATHER_RAIN_NORMAL, 303},
            {ABILITY_SWIFT_SWIM, ITEM_UTILITY_UMBRELLA, B_WEATHER_RAIN_NORMAL, 101},
            {ABILITY_CHLOROPHYLL, ITEM_NONE, B_WEATHER_SUN_NORMAL, 202},
            {ABILITY_CHLOROPHYLL, ITEM_UTILITY_UMBRELLA, B_WEATHER_SUN_NORMAL, 101},
            {ABILITY_SAND_RUSH, ITEM_NONE, B_WEATHER_SANDSTORM, 202},
            {ABILITY_SLUSH_RUSH, ITEM_NONE, B_WEATHER_SNOW, 202},
            {ABILITY_NONE, ITEM_IRON_BALL, 0, 50},
            {ABILITY_NONE, ITEM_MACHO_BRACE, 0, 50},
            {ABILITY_NONE, ITEM_POWER_ANKLET, 0, 50},
            {ABILITY_NONE, ITEM_QUICK_POWDER, 0, 202},
            {ABILITY_KLUTZ, ITEM_CHOICE_SCARF, 0, 101},
            {ABILITY_STALL, ITEM_QUICK_CLAW, 0, 101},
            {ABILITY_QUICK_DRAW, ITEM_LAGGING_TAIL, 0, 101},
            {ABILITY_MYCELIUM_MIGHT, ITEM_CUSTAP_BERRY, 0, 101},
            {ABILITY_NONE, ITEM_FULL_INCENSE, 0, 101},
        };
        struct BattlePokemon mon = *player;
        u16 weather = gBattleWeather;
        u32 side = gSideStatuses[B_SIDE_PLAYER];
        struct FieldTimer timers = gFieldTimers;
        player->speed = 101;
        for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
        {
            player->ability = cases[i].ability;
            player->item = cases[i].item;
            gBattleWeather = cases[i].weather;
            ExpectSettledSpeed(cases[i].expected);
        }
        player->item = ITEM_CHOICE_SCARF;
        player->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE - 1;
        ExpectSettledSpeed(100); // 101 * 2/3 -> 67 -> 100
        player->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE + 1;
        ExpectSettledSpeed(226);
        gFieldStatuses |= STATUS_FIELD_MAGIC_ROOM;
        ExpectSettledSpeed(151);
        gFieldStatuses &= ~STATUS_FIELD_MAGIC_ROOM;
        player->ability = ABILITY_SWIFT_SWIM;
        gBattleWeather = B_WEATHER_RAIN_NORMAL;
        gSideStatuses[B_SIDE_PLAYER] = SIDE_STATUS_TAILWIND | SIDE_STATUS_SWAMP;
        player->status1 = STATUS1_PARALYSIS;
        ExpectSettledSpeed(113);
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
        ExpectSettledSpeed(113);
        gFieldStatuses &= ~STATUS_FIELD_TRICK_ROOM;
        gSideStatuses[B_SIDE_PLAYER] = side;
        gBattleWeather = weather;
        player->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE;
        player->item = ITEM_NONE;
        player->ability = ABILITY_QUICK_FEET;
        ExpectSettledSpeed(151);
        player->status1 = STATUS1_NONE;
        player->ability = ABILITY_SLOW_START;
        player->volatiles.slowStartTimer = 1;
        ExpectSettledSpeed(50);
        player->ability = ABILITY_SURGE_SURFER;
        gFieldTimers.terrain = B_TERRAIN_ELECTRIC;
        ExpectSettledSpeed(202);
        gFieldTimers = timers;
        player->ability = ABILITY_UNBURDEN;
        player->volatiles.unburdenActive = TRUE;
        ExpectSettledSpeed(202);
        player->speed = 65535;
        player->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE + 6;
        gSideStatuses[B_SIDE_PLAYER] = SIDE_STATUS_TAILWIND;
        ExpectSettledSpeed(1048560);
        gSideStatuses[B_SIDE_PLAYER] = side;
        *player = mon;
    }
}

DOUBLE_BATTLE_TEST("Battle Info Speed reads lasting weather suppression without attribution or bypass")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SWIFT_SWIM); }
        PLAYER(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_AIR_LOCK); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        struct BattlePokemon mon = *playerLeft, other = *opponentLeft;
        u16 weather = gBattleWeather;
        EXPECT(playerRight->volatiles.neutralizingGas);
        playerRight->volatiles.gastroAcid = TRUE;
        playerLeft->speed = 101;
        gBattleWeather = B_WEATHER_RAIN_NORMAL;
        ExpectSettledSpeed(101);
        opponentLeft->ability = ABILITY_CLOUD_NINE;
        ExpectSettledSpeed(101);
        opponentLeft->volatiles.gastroAcid = TRUE;
        ExpectSettledSpeed(202);
        opponentLeft->volatiles.gastroAcid = FALSE;
        playerRight->volatiles.gastroAcid = FALSE;
        EXPECT_EQ(InspectWeather(), B_WEATHER_RAIN_NORMAL);
        ExpectSettledSpeed(101); // Both abilities suppressed.
        playerLeft->item = ITEM_ABILITY_SHIELD;
        ExpectSettledSpeed(202);
        opponentLeft->item = ITEM_ABILITY_SHIELD;
        EXPECT_EQ(InspectWeather(), B_WEATHER_NONE);
        ExpectSettledSpeed(101);
        gFieldStatuses |= STATUS_FIELD_MAGIC_ROOM;
        ExpectSettledSpeed(101);
        gFieldStatuses &= ~STATUS_FIELD_MAGIC_ROOM;
        *playerLeft = mon;
        *opponentLeft = other;
        gBattleWeather = weather;
    }
}

SINGLE_BATTLE_TEST("Battle Info Speed never commits a Paradox choice before gameplay")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        struct BattlePokemon mon = *player;
        u16 weather = gBattleWeather;
        struct FieldTimer timers = gFieldTimers;
        enum BattlerId saved = gPotentialItemEffectBattler;
        player->ability = ABILITY_PROTOSYNTHESIS;
        player->attack = 400;
        player->speed = 501;
        gBattleWeather = B_WEATHER_SUN_NORMAL;
        gPotentialItemEffectBattler = B_BATTLER_2;
        struct BattlePokemon before = *player;
        struct BattleHistory history = *gBattleHistory;
        struct BattlerState state = gBattleStruct->battlerState[0];
        struct Pokemon party = gParties[B_TRAINER_PLAYER][0];
        rng_value_t rng = gRngValue;
        u32 speed;
        EXPECT(InspectBattlerSpeed(B_BATTLER_0, &speed));
        EXPECT_EQ(speed, 751);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_2);
        EXPECT_EQ(memcmp(&before, player, sizeof(before)), 0);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(memcmp(&state, &gBattleStruct->battlerState[0], sizeof(state)), 0);
        EXPECT_EQ(memcmp(&party, &gParties[B_TRAINER_PLAYER][0], sizeof(party)), 0);
        EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
        EXPECT_EQ(gBattleWeather, B_WEATHER_SUN_NORMAL);
        player->statStages[STAT_ATK] = DEFAULT_STAT_STAGE + 1;
        ExpectSettledSpeed(501);
        EXPECT_EQ((u32)player->volatiles.paradoxBoostedStat, STAT_ATK);
        player->statStages[STAT_ATK] = DEFAULT_STAT_STAGE;
        ExpectSettledSpeed(501); // Cached Attack still wins.
        player->volatiles.paradoxBoostedStat = 0;
        player->ability = ABILITY_QUARK_DRIVE;
        gBattleWeather = B_WEATHER_NONE;
        gFieldTimers.terrain = B_TERRAIN_ELECTRIC;
        player->attack = 501;
        ExpectSettledSpeed(501); // Speed loses ties.
        player->attack = 400;
        player->volatiles.paradoxBoostedStat = 0;
        player->volatiles.transformed = TRUE;
        ExpectSettledSpeed(501);
        EXPECT_EQ((u32)player->volatiles.paradoxBoostedStat, 0);
        player->volatiles.transformed = FALSE;
        ExpectSettledSpeed(751);
        player->volatiles.paradoxBoostedStat = 0;
        gFieldTimers.terrain = B_TERRAIN_NONE;
        player->volatiles.boosterEnergyActivated = TRUE;
        ExpectSettledSpeed(751);
        player->volatiles.paradoxBoostedStat = 0;
        player->spDefense = 400;
        player->statStages[STAT_DEF] = DEFAULT_STAT_STAGE + 1;
        gFieldStatuses |= STATUS_FIELD_WONDER_ROOM;
        ExpectSettledSpeed(501);
        EXPECT_EQ((u32)player->volatiles.paradoxBoostedStat, STAT_DEF);
        gFieldStatuses &= ~STATUS_FIELD_WONDER_ROOM;
        *player = mon;
        gBattleWeather = weather;
        gFieldTimers = timers;
        gPotentialItemEffectBattler = saved;
    }
}

SINGLE_BATTLE_TEST("Battle Info Speed reads settled Zen Mode, Transform, Imposter and Speed Swap values")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_TRANSFORM; }
    PARAMETRIZE { move = MOVE_NONE; }
    PARAMETRIZE { move = MOVE_SPEED_SWAP; }
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    GIVEN {
        if (move == MOVE_CELEBRATE) {
            PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); Level(50); Nature(NATURE_HARDY); SpeedIV(0); HP(1); }
        } else {
            PLAYER(SPECIES_DITTO) { Ability(move == MOVE_NONE ? ABILITY_IMPOSTER : ABILITY_LIMBER); Speed(50); }
        }
        OPPONENT(SPECIES_MEW) {
            Ability(ABILITY_SYNCHRONIZE); Moves(MOVE_CELEBRATE);
            if (move != MOVE_CELEBRATE)
                Speed(141);
        }
    } WHEN {
        if (move == MOVE_NONE)
            TURN {}
        else
            TURN { MOVE(player, move); }
    } THEN {
        ExpectSettledSpeed(move == MOVE_CELEBRATE ? 67 : 141);
    }
}

SINGLE_BATTLE_TEST("Battle Info Speed omits Choice Scarf during ordinary Dynamax")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Item(ITEM_CHOICE_SCARF); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), GIMMICK_DYNAMAX);
        ExpectSettledSpeed(player->speed);
    }
}

TEST("Battle Info Speed formats wide unsigned values with guarded overflow handling")
{
    static const struct { u32 value; const u8 *text; } cases[] = {
        {0, COMPOUND_STRING("0")}, {1, COMPOUND_STRING("1")},
        {999, COMPOUND_STRING("999")}, {1000, COMPOUND_STRING("1000")},
        {65535, COMPOUND_STRING("65535")}, {65536, COMPOUND_STRING("65536")},
        {4194240, COMPOUND_STRING("4194240")}, {999999999, COMPOUND_STRING("999999999")},
        {1000000000, COMPOUND_STRING("OVER")}, {0xFFFFFFFFu, COMPOUND_STRING("OVER")},
    };
    for (u32 i = 0; i < ARRAY_COUNT(cases); i++)
    {
        u8 buf[BATTLE_INFO_SPEED_TEXT_SIZE + 2];
        memset(buf, 0x55, sizeof(buf));
        FormatBattleInfoSpeed(buf + 1, cases[i].value);
        EXPECT_EQ(buf[0], 0x55);
        EXPECT_EQ(buf[sizeof(buf) - 1], 0x55);
        EXPECT_EQ(buf[1 + StringLength(cases[i].text)], EOS);
        EXPECT_EQ(StringCompare(buf + 1, cases[i].text), 0);
        EXPECT_LE(GetStringWidth(FONT_SMALL_NARROWER, buf + 1, 0), 38);
    }
    EXPECT_EQ(GetStringWidth(FONT_SMALL_NARROW, COMPOUND_STRING("TRICK ROOM"), 0), 46);
}

static void ExpectOverviewInk(enum BattlerId battler, s32 cardX, s32 left, bool32 banner, bool32 visible)
{
    const u32 size = 32 * (banner ? 3 : 7) * 32;
    u32 id = banner ? WIN_LABEL_TOP : WIN_ROW_PLAYER;
    struct Window saved = gWindows[id];
    const struct FontInfo *fonts = gFonts;
    bool8 disabled = gDisableTextPrinters;
    u8 *data = Alloc(size + 64);
    EXPECT(data != NULL);
    memset(data, 0x55, size + 64);
    gWindows[id] = (struct Window){ .window = { .width = 32, .height = banner ? 3 : 7 }, .tileData = data + 32 };
    SetDefaultFontsPointer();
    FillWindowPixelBuffer(id, 0);
    if (banner)
        DrawBattleInfoTrickRoom();
    else
        DrawBattleInfoSpeed(battler, cardX);
    gWindows[id] = saved;
    gFonts = fonts;
    gDisableTextPrinters = disabled;
    u32 heading = 0, value = 0;
    u32 minX = 256;
    u32 maxX = 0;
    for (u32 y = 0; y < (banner ? 24 : 56); y++)
    {
        for (u32 x = 0; x < 256; x++)
        {
            u32 tile = y / 8 * 32 + x / 8;
            u8 pixel = data[32 + tile * 32 + y % 8 * 4 + x % 8 / 2] >> (4 * (x % 2));
            if ((pixel & 15) == 0)
                continue;
            EXPECT(visible);
            EXPECT_GE(x, left);
            EXPECT_LT(x, left + (banner ? 54 : 38));
            EXPECT_GE(y, banner ? 10 : 22);
            EXPECT_LT(y, banner ? 18 : 42);
            if (banner || y < 31)
            {
                minX = min(minX, x);
                maxX = max(maxX, x);
                heading++;
            }
            else
            {
                EXPECT_GE(y, 34);
                value++;
            }
        }
    }
    if (visible)
    {
        EXPECT_EQ(minX, banner ? 186 : left + 6);
        EXPECT_LT(maxX, banner ? 232 : left + 31);
    }
    EXPECT_EQ(heading != 0, visible);
    EXPECT_EQ(value != 0, visible && !banner);
    for (u32 i = 0; i < 32; i++)
    {
        EXPECT_EQ(data[i], 0x55);
        EXPECT_EQ(data[size + 32 + i], 0x55);
    }
    Free(data);
}

DOUBLE_BATTLE_TEST("Battle Info Speed paints only living local cards and a flag-only Trick Room banner")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_GARCHOMP);
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        u8 controllers[MAX_BATTLERS_COUNT];
        memcpy(controllers, gBattlerBattleController, sizeof(controllers));
        memset(gBattlerBattleController, BATTLE_CONTROLLER_PLAYER, sizeof(controllers));
        ExpectOverviewInk(B_BATTLER_0, 48, 2, FALSE, TRUE);
        ExpectOverviewInk(B_BATTLER_2, 112, 182, FALSE, TRUE);
        ExpectOverviewInk(B_BATTLER_2, 48, 2, FALSE, TRUE);
        ExpectOverviewInk(B_BATTLER_1, 48, 2, FALSE, FALSE);
        ExpectOverviewInk(MAX_BATTLERS_COUNT, 48, 2, FALSE, FALSE);
        static const u8 hidden[] = { BATTLE_CONTROLLER_PLAYER_PARTNER, BATTLE_CONTROLLER_LINK_PARTNER,
                                     BATTLE_CONTROLLER_RECORDED_PLAYER, BATTLE_CONTROLLER_NONE };
        for (u32 i = 0; i < ARRAY_COUNT(hidden); i++)
        {
            gBattlerBattleController[2] = hidden[i];
            ExpectOverviewInk(B_BATTLER_2, 112, 182, FALSE, FALSE);
        }
        u16 hp = playerLeft->hp;
        playerLeft->hp = 0;
        ExpectOverviewInk(B_BATTLER_0, 48, 2, FALSE, FALSE);
        playerLeft->hp = hp;
        u8 absent = gAbsentBattlerFlags;
        gAbsentBattlerFlags |= 15;
        ExpectOverviewInk(B_BATTLER_0, 48, 2, FALSE, FALSE);
        EXPECT_EQ(gFieldTimers.trickRoomTimer, 0);
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
        ExpectOverviewInk(B_BATTLER_1, 0, 182, TRUE, TRUE);
        gFieldStatuses &= ~STATUS_FIELD_TRICK_ROOM;
        ExpectOverviewInk(B_BATTLER_1, 0, 182, TRUE, FALSE);
        gAbsentBattlerFlags = absent;
        memcpy(gBattlerBattleController, controllers, sizeof(controllers));
    }
}

WILD_BATTLE_TEST("Battle Info Speed centers the singles overlay and conceals wild opponents")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        u8 controller = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        struct BattlePokemon mon = *player;
        player->speed = 65535;
        player->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE + 6;
        player->ability = ABILITY_UNBURDEN;
        player->volatiles.unburdenActive = TRUE;
        gSideStatuses[B_SIDE_PLAYER] |= SIDE_STATUS_TAILWIND;
        ExpectOverviewInk(B_BATTLER_0, 88, 42, FALSE, TRUE);
        gSideStatuses[B_SIDE_PLAYER] &= ~SIDE_STATUS_TAILWIND;
        *player = mon;
        ExpectOverviewInk(B_BATTLER_0, 88, 42, FALSE, TRUE);
        ExpectOverviewInk(B_BATTLER_1, 88, 42, FALSE, FALSE);
        gBattlerBattleController[0] = controller;
    }
}

SINGLE_BATTLE_TEST("Battle Info Speed follows the configured paralysis divisor including zero")
{
    u32 gen, speed;
    PARAMETRIZE { gen = GEN_6; speed = 103; }
    PARAMETRIZE { gen = GEN_7; speed = 103; }
    PARAMETRIZE { gen = GEN_7; speed = 1; }
    GIVEN {
        WITH_CONFIG(B_PARALYSIS_SPEED, gen);
        PLAYER(SPECIES_MEW) { Speed(speed); Status1(STATUS1_PARALYSIS); }
        OPPONENT(SPECIES_MEW) { Speed(200); }
    } WHEN {
        TURN {}
    } THEN {
        ExpectSettledSpeed(speed == 1 ? 0 : gen == GEN_6 ? 25 : 51);
    }
}

static void ExpectRange(struct BattleInfoEstimateInput input, const u8 *expected)
{
    u8 data[BATTLE_INFO_RANGE_SIZE + 2];
    memset(data, 0x55, sizeof(data));
    EXPECT_EQ(FormatBattleInfoEstimate(&input, data + 1), expected != NULL);
    if (expected != NULL)
    {
        EXPECT_EQ(data[StringLength(expected) + 1], EOS);
        EXPECT_EQ(StringCompare(data + 1, expected), 0);
    }
    else
        EXPECT_EQ(data[1], EOS);
    EXPECT_EQ(data[0], 0x55);
    EXPECT_EQ(data[sizeof(data) - 1], 0x55);
}

SINGLE_BATTLE_TEST("Battle Info estimates ordinary builds from public species and level only")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        struct BattleInfoEstimateInput input = { .stage = DEFAULT_STAT_STAGE };
        input.appearance = (struct BattleInfoAppearance){ SPECIES_SHUCKLE, 1 };
        ExpectRange(input, COMPOUND_STRING("4-6"));
        input.appearance = (struct BattleInfoAppearance){ SPECIES_NINJASK, 33 };
        ExpectRange(input, COMPOUND_STRING("99-155"));
        input.appearance = (struct BattleInfoAppearance){ SPECIES_SNORLAX, 50 };
        ExpectRange(input, COMPOUND_STRING("31-90"));
        input.appearance = (struct BattleInfoAppearance){ SPECIES_REGIELEKI, 100 };
        ExpectRange(input, COMPOUND_STRING("364-548"));
        input.stage = MAX_STAT_STAGE;
        input.tailwind = TRUE;
        ExpectRange(input, COMPOUND_STRING("2912-4384"));
        input.stage++;
        ExpectRange(input, NULL);
        input.stage = DEFAULT_STAT_STAGE;
        input.appearance.level = 0;
        ExpectRange(input, NULL);
        input.appearance.level = 101;
        ExpectRange(input, NULL);
        input.appearance = (struct BattleInfoAppearance){ SPECIES_NONE, 50 };
        ExpectRange(input, NULL);
        input.appearance.species = SPECIES_EGG;
        ExpectRange(input, NULL);
    }
}

SINGLE_BATTLE_TEST("Battle Info estimates truncate at each visible modifier in generation order")
{
    u32 gen;
    PARAMETRIZE { gen = GEN_6; }
    PARAMETRIZE { gen = GEN_7; }
    GIVEN {
        WITH_CONFIG(B_PARALYSIS_SPEED, gen);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        struct BattleInfoEstimateInput input = { .appearance = { SPECIES_GARCHOMP, 50 }, .stage = DEFAULT_STAT_STAGE };
        ExpectRange(input, COMPOUND_STRING("96-169"));
        input.stage++;
        ExpectRange(input, COMPOUND_STRING("144-253"));
        input.tailwind = TRUE;
        ExpectRange(input, COMPOUND_STRING("288-506"));
        input.paralyzed = TRUE;
        ExpectRange(input, gen == GEN_7 ? COMPOUND_STRING("144-253") : COMPOUND_STRING("72-126"));
        input.swamp = TRUE;
        ExpectRange(input, gen == GEN_7 ? COMPOUND_STRING("36-63") : COMPOUND_STRING("18-31"));
        input.stage = DEFAULT_STAT_STAGE - 1;
        ExpectRange(input, gen == GEN_7 ? COMPOUND_STRING("16-28") : COMPOUND_STRING("8-14"));
        input.stage = MIN_STAT_STAGE;
        input.appearance = (struct BattleInfoAppearance){ SPECIES_SHUCKLE, 1 };
        ExpectRange(input, COMPOUND_STRING("0-0"));
    }
}

#define ESTIMATE_ROW_BYTES (32 * 7 * 32)

static u8 *EstimateRow(void)
{
    u8 *data = Alloc(ESTIMATE_ROW_BYTES + 64);
    EXPECT(data != NULL);
    memset(data, 0x55, ESTIMATE_ROW_BYTES + 64);
    return data;
}

static void RenderEstimate(u8 *data, enum BattlerId battler, s32 cardX, const struct BattleInfoAppearance *appearance, bool32 visible)
{
    struct Window saved = gWindows[WIN_ROW_ENEMY];
    const struct FontInfo *fonts = gFonts;
    bool8 disabled = gDisableTextPrinters;
    gWindows[WIN_ROW_ENEMY] = (struct Window){ .window = { .width = 32, .height = 7 }, .tileData = data + 32 };
    SetDefaultFontsPointer();
    FillWindowPixelBuffer(WIN_ROW_ENEMY, 0);
    DrawBattleInfoEstimate(battler, cardX, appearance);
    gWindows[WIN_ROW_ENEMY] = saved;
    gFonts = fonts;
    gDisableTextPrinters = disabled;

    u32 left = cardX == 48 ? 2 : cardX == 88 ? 42 : 182;
    u32 lines = 0;
    for (u32 y = 0; y < 56; y++)
    {
        for (u32 x = 0; x < 256; x++)
        {
            u32 tile = y / 8 * 32 + x / 8;
            u8 pixel = data[32 + tile * 32 + y % 8 * 4 + x % 8 / 2] >> (4 * (x % 2));
            if (!(pixel & 15))
                continue;
            EXPECT_GE(y, 3);
            EXPECT_LT(y, 39);
            EXPECT_GE(x, left);
            EXPECT_LT(x, left + 38);
            lines |= 1 << ((y - 3) / 12);
        }
    }
    EXPECT_EQ(lines, visible ? 7 : 0);
    ExpectOverviewInk(battler, 0, 182, TRUE, !!(gFieldStatuses & STATUS_FIELD_TRICK_ROOM));
    for (u32 i = 0; i < 32; i++)
    {
        EXPECT_EQ(data[i], 0x55);
        EXPECT_EQ(data[32 + ESTIMATE_ROW_BYTES + i], 0x55);
    }
}

DOUBLE_BATTLE_TEST("Battle Info estimate panels require public input and clear between card draws")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        struct BattleInfoAppearance appearance = { SPECIES_REGIELEKI, 100 };
        u8 *data = EstimateRow();
        u32 flags = gBattleTypeFlags;
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE;
        gSideStatuses[B_SIDE_OPPONENT] |= SIDE_STATUS_TAILWIND;
        opponentRight->statStages[STAT_SPEED] = MAX_STAT_STAGE;
        RenderEstimate(data, B_BATTLER_3, 112, &appearance, TRUE);
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
        RenderEstimate(data, B_BATTLER_3, 112, &appearance, TRUE);
        appearance = (struct BattleInfoAppearance){ SPECIES_SHUCKLE, 1 };
        RenderEstimate(data, B_BATTLER_3, 112, &appearance, TRUE);
        gFieldStatuses &= ~STATUS_FIELD_TRICK_ROOM;
        RenderEstimate(data, B_BATTLER_1, 48, &appearance, TRUE);
        RenderEstimate(data, B_BATTLER_1, 48, NULL, FALSE);
        RenderEstimate(data, B_BATTLER_0, 48, &appearance, FALSE);
        RenderEstimate(data, B_BATTLER_2, 112, &appearance, FALSE);
        RenderEstimate(data, MAX_BATTLERS_COUNT, 112, &appearance, FALSE);
        gAbsentBattlerFlags |= 1 << B_BATTLER_3;
        RenderEstimate(data, B_BATTLER_3, 112, &appearance, FALSE);
        opponentLeft->hp = 0;
        RenderEstimate(data, B_BATTLER_1, 48, &appearance, FALSE);
        gBattleTypeFlags = flags;
        Free(data);
    }
}

SINGLE_BATTLE_TEST("Battle Info estimate pixels depend on public appearance even across hidden builds and Illusion")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Level(50); Nature(NATURE_BRAVE); SpeedIV(0); }
        OPPONENT(SPECIES_GARCHOMP) { Level(77); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        u32 flags = gBattleTypeFlags;
        gBattleTypeFlags = BATTLE_TYPE_TRAINER;
        struct BattleInfoAppearance appearance = { SPECIES_GARCHOMP, 50 };
        u8 *first = EstimateRow();
        u8 *next = EstimateRow();
        opponent->speed = 1;
        RenderEstimate(first, B_BATTLER_1, 88, &appearance, TRUE);
        RenderEstimate(next, B_BATTLER_1, 88, NULL, FALSE);

        struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];
        u32 iv = 31, ev = 252, trained = TRUE;
        SetMonData(mon, MON_DATA_SPEED_IV, &iv);
        SetMonData(mon, MON_DATA_SPEED_EV, &ev);
        SetMonData(mon, MON_DATA_HYPER_TRAINED_SPEED, &trained);
        opponent->speedIV = 31;
        u32 nature = NATURE_TIMID;
        SetMonData(mon, MON_DATA_HIDDEN_NATURE, &nature);
        opponent->speed = 65535;
        opponent->item = ITEM_CHOICE_SCARF;
        opponent->ability = ABILITY_QUICK_FEET;
        opponent->species = SPECIES_GARCHOMP;
        opponent->volatiles.paradoxBoostedStat = STAT_SPEED;
        gBattleStruct->battlerState[1].virtualMode = VIRTUAL_ZEN;
        gBattleStruct->itemLost[B_TRAINER_OPPONENT_A][0].originalItem = ITEM_IRON_BALL;
        gBattleHistory->abilities[1] = ABILITY_SWIFT_SWIM;
        gBattleHistory->heldItems[1] = ITEM_IRON_BALL;
        gBattleStruct->illusion[1].state = ILLUSION_OFF;
        RenderEstimate(next, B_BATTLER_1, 88, &appearance, TRUE);
        EXPECT_EQ(memcmp(first, next, ESTIMATE_ROW_BYTES + 64), 0);
        RenderEstimate(next, B_BATTLER_1, 88, NULL, FALSE);

        gBattleStruct->illusion[1].state = ILLUSION_NOT_SET;
        opponent->volatiles.transformed = TRUE;
        opponent->volatiles.speedSwapped = TRUE;
        struct BattlePokemon before = *opponent;
        struct Pokemon party = *mon;
        struct BattleHistory history = *gBattleHistory;
        struct BattleStruct *state = Alloc(sizeof(*state));
        EXPECT(state != NULL);
        *state = *gBattleStruct;
        // The battle VBlank advances RNG independently during long pixel scans.
        IntrCallback callback = gMain.vblankCallback;
        SetVBlankCallback(NULL);
        rng_value_t rng = gRngValue;
        enum BattlerId sentinel = gPotentialItemEffectBattler;
        RenderEstimate(next, B_BATTLER_1, 88, &appearance, TRUE);
        EXPECT_EQ(memcmp(first, next, ESTIMATE_ROW_BYTES + 64), 0);
        EXPECT_EQ(memcmp(&before, opponent, sizeof(before)), 0);
        EXPECT_EQ(memcmp(&party, mon, sizeof(party)), 0);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(memcmp(state, gBattleStruct, sizeof(*state)), 0);
        SetVBlankCallback(callback);
        EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
        EXPECT_EQ(sentinel, gPotentialItemEffectBattler);
        Free(state);

        // A later public reveal or new occupant must be supplied explicitly.
        appearance.species = SPECIES_ZOROARK;
        RenderEstimate(next, B_BATTLER_1, 88, &appearance, TRUE);
        EXPECT_NE(memcmp(first, next, ESTIMATE_ROW_BYTES + 64), 0);
        appearance.species = SPECIES_DARMANITAN_STANDARD;
        RenderEstimate(first, B_BATTLER_1, 88, &appearance, TRUE);
        appearance.species = SPECIES_DARMANITAN_ZEN;
        RenderEstimate(next, B_BATTLER_1, 88, &appearance, TRUE);
        EXPECT_NE(memcmp(first, next, ESTIMATE_ROW_BYTES + 64), 0);
        Free(first);
        Free(next);
        gBattleTypeFlags = flags;
    }
}

SINGLE_BATTLE_TEST("Battle Info estimate adapter restricts battle categories and uses visible modifiers")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        struct BattleInfoAppearance appearance = { SPECIES_GARCHOMP, 50 };
        u8 *first = EstimateRow();
        u8 *next = EstimateRow();
        u32 flags = gBattleTypeFlags;
        gBattleTypeFlags = 0;
        RenderEstimate(first, B_BATTLER_1, 88, &appearance, TRUE);
        opponent->statStages[STAT_SPEED]++;
        RenderEstimate(next, B_BATTLER_1, 88, &appearance, TRUE);
        EXPECT_NE(memcmp(first, next, ESTIMATE_ROW_BYTES + 64), 0);
        gSideStatuses[B_SIDE_OPPONENT] |= SIDE_STATUS_TAILWIND;
        RenderEstimate(first, B_BATTLER_1, 88, &appearance, TRUE);
        EXPECT_NE(memcmp(first, next, ESTIMATE_ROW_BYTES + 64), 0);
        opponent->status1 = STATUS1_PARALYSIS;
        RenderEstimate(next, B_BATTLER_1, 88, &appearance, TRUE);
        EXPECT_NE(memcmp(first, next, ESTIMATE_ROW_BYTES + 64), 0);
        gSideStatuses[B_SIDE_OPPONENT] |= SIDE_STATUS_SWAMP;
        RenderEstimate(first, B_BATTLER_1, 88, &appearance, TRUE);
        EXPECT_NE(memcmp(first, next, ESTIMATE_ROW_BYTES + 64), 0);
        const u32 excluded[] = { BATTLE_TYPE_GHOST, BATTLE_TYPE_RECORDED, BATTLE_TYPE_MULTI, BATTLE_TYPE_LINK, BATTLE_TYPE_INGAME_PARTNER };
        for (u32 i = 0; i < ARRAY_COUNT(excluded); i++)
        {
            gBattleTypeFlags = excluded[i];
            RenderEstimate(next, B_BATTLER_1, 88, &appearance, FALSE);
        }
        gBattleTypeFlags = flags;
        Free(first);
        Free(next);
    }
}

TEST("Battle Info estimate text fits all three lines at maximum width")
{
    const struct FontInfo *fonts = gFonts;
    SetDefaultFontsPointer();
    u8 level[BATTLE_INFO_LEVEL_TEXT_SIZE];
    FormatBattleInfoLevel(level, 100);
    EXPECT_EQ(level[0], CHAR_EXTRA_SYMBOL);
    EXPECT_EQ(level[1], CHAR_LV_2);
    EXPECT_EQ(StringCompare(level + 2, COMPOUND_STRING("100")), 0);
    EXPECT_LE(GetStringWidth(FONT_SMALL_NARROWER, level, 0), 38);
    EXPECT_LE(GetStringWidth(FONT_SMALL_NARROW, COMPOUND_STRING("Est Spe"), 0), 38);
    EXPECT_EQ(GetStringWidth(FONT_SMALL_NARROWER, COMPOUND_STRING("2912-4384"), 0), 36);
    gFonts = fonts;
}

// Exercise the same art loader and object constructor used by normal reshow.
static void ExpectBattleArt(enum BattlerId battler, enum Species species, u32 personality)
{
    u8 *image = AllocZeroed(MON_PIC_SIZE * MAX_MON_PIC_FRAMES);
    EXPECT(image != NULL);
    HandleLoadSpecialPokePic(!IsOnPlayerSide(battler), image, species, personality);
    EXPECT_EQ(memcmp(image, gMonSpritesGfxPtr->spritesGfx[GetBattlerPosition(battler)], MON_PIC_SIZE), 0);
    Free(image);
}

// Headless battles run as recordings. Remove only runner flags in settled
// fixtures to exercise the same category as local command selection.
static void UseLocalEstimateFlags(void)
{
    gBattleTypeFlags &= ~(BATTLE_TYPE_RECORDED | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_RECORDED_IS_MASTER);
}

static void ExpectProjection(const struct BattleInfoIdentity *ids, enum BattlerId battler, enum Species species, u32 level)
{
    struct BattleInfoAppearance face;
    EXPECT_EQ(GetBattleInfoEstimateAppearance(battler, ids, &face), species != SPECIES_NONE);
    EXPECT_EQ(face.species, species);
    EXPECT_EQ(face.level, level);
}

static void ExpectPublicIdentity(enum BattlerId battler, enum Species species)
{
    struct BattleInfoIdentity id;
    EXPECT_EQ(GetBattleInfoIdentity(battler, &id), species != SPECIES_NONE);
    EXPECT_EQ(id.species, species);
    EXPECT_EQ(id.level, species == SPECIES_NONE ? 0 : GetBattlerMon(battler)->level);
    if (!IsOnPlayerSide(battler) && species != SPECIES_NONE)
    {
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, battler, species, id.level);
        gBattleTypeFlags = flags;
    }
}

static void ExpectIntroductionWithTera(enum BattlerId battler, enum Species species, u8 tera)
{
    struct PublicTypeRecord record = {0};
    if (species != SPECIES_NONE)
    {
        record.foundation[0] = gSpeciesInfo[species].types[0];
        record.foundation[1] = gSpeciesInfo[species].types[1];
        record.added = PUBLIC_TYPE_ABSENT;
        record.tera = tera;
        record.flags = PUBLIC_TYPE_SPECIES_RELATIVE | PUBLIC_TYPE_VALID;
    }
    EXPECT_EQ(memcmp(&record, &gBattleStruct->publicTypes[battler], sizeof(record)), 0);
    EXPECT_EQ(GetPublicDefense(battler).available, species != SPECIES_NONE);
}

static void ExpectIntroduction(enum BattlerId battler, enum Species species)
{
    ExpectIntroductionWithTera(battler, species, TYPE_NONE);
}

static void ExpectRebuiltSprite(enum BattlerId battler, enum Species species)
{
    ExpectPublicIdentity(battler, species);
    struct PublicTypeRecord typing = gBattleStruct->publicTypes[battler];
    const union AnimCmd *const *anims = gSpeciesInfo[species].frontAnimFrames;
    if (IsOnPlayerSide(battler))
        anims = gAnims_MonPic;
    else if (anims == NULL)
        anims = gSpeciesInfo[SPECIES_NONE].frontAnimFrames;

    struct BattlePokemon before = gBattleMons[battler];
    struct Pokemon party = *GetBattlerMon(battler);
    struct Illusion illusion = gBattleStruct->illusion[battler];
    u16 palette[16];
    memcpy(palette, &gPlttBufferUnfaded[OBJ_PLTT_ID(battler)], sizeof(palette));
    for (u32 i = 0; i < 2; i++)
    {
        struct Sprite *sprite = &gSprites[gBattlerSpriteIds[battler]];
        FreeSpriteOamMatrix(sprite);
        DestroySprite(sprite);
        CreateBattlerSprite(battler);
        EXPECT_LT(gBattlerSpriteIds[battler], MAX_SPRITES);
        sprite = &gSprites[gBattlerSpriteIds[battler]];
        EXPECT_EQ(sprite->data[0], battler);
        EXPECT_EQ((u32)sprite->oam.paletteNum, battler);
        EXPECT_EQ(memcmp(palette, &gPlttBufferUnfaded[OBJ_PLTT_ID(battler)], sizeof(palette)), 0);
        if (gMultiuseSpriteTemplate.paletteTag != species || sprite->data[2] != species)
            Test_ExitWithResult(TEST_RESULT_FAIL, __LINE__, "Battler %d expected species %d, template %d, hint %d",
                                battler, species, gMultiuseSpriteTemplate.paletteTag, sprite->data[2]);
        EXPECT(sprite->anims == anims);
    }
    EXPECT_EQ(memcmp(&before, &gBattleMons[battler], sizeof(before)), 0);
    EXPECT_EQ(memcmp(&typing, &gBattleStruct->publicTypes[battler], sizeof(typing)), 0);
    EXPECT_EQ(memcmp(&party, GetBattlerMon(battler), sizeof(party)), 0);
    EXPECT_EQ(gBattleStruct->illusion[battler].state, illusion.state);
    EXPECT(gBattleStruct->illusion[battler].mon == illusion.mon);
}

static void ExpectSendOutAndReshow(enum BattlerId battler, enum Species species)
{
    EXPECT_EQ(gBattleStruct->publicSpecies[battler], species);
    EXPECT_EQ(gSprites[gBattlerSpriteIds[battler]].data[2], species);
    ExpectBattleArt(battler, species, 0);
    RestoreBattlerSpriteGfx(battler);
    ExpectBattleArt(battler, species, 0);
    const u16 *palette = GetMonSpritePalFromSpeciesAndPersonality(species, FALSE, 0);
    EXPECT_EQ(memcmp(palette, &gPlttBufferUnfaded[OBJ_PLTT_ID(battler)], 16 * sizeof(u16)), 0);
    ExpectRebuiltSprite(battler, species);
}

SINGLE_BATTLE_TEST("Battle Info reshow keeps ordinary front and back send-out identities")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        ExpectSendOutAndReshow(B_BATTLER_0, SPECIES_DITTO);
        ExpectSendOutAndReshow(B_BATTLER_1, SPECIES_MEW);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow uses the established opposing Illusion for art, template and hint")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Level(50); }
        OPPONENT(SPECIES_MEW) { Level(77); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT_EQ(opponent->species, SPECIES_ZOROARK);
        EXPECT_EQ(opponent->level, 50);
        ExpectSendOutAndReshow(B_BATTLER_1, SPECIES_MEW);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow uses the established player Illusion for the back sprite")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        EXPECT_EQ(player->species, SPECIES_ZOROARK);
        ExpectSendOutAndReshow(B_BATTLER_0, SPECIES_DITTO);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow retains Transform and Imposter after source withdrawal and Max expiration")
{
    bool32 imposter;
    u32 turns;
    PARAMETRIZE { imposter = FALSE; turns = 1; }
    PARAMETRIZE { imposter = FALSE; turns = 3; }
    PARAMETRIZE { imposter = TRUE; turns = 3; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Moves(MOVE_TRANSFORM); }
        OPPONENT(SPECIES_MEW) { Shiny(TRUE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0, gimmick: GIMMICK_DYNAMAX); }
        if (turns == 3) {
            TURN { MOVE(player, moveSlot: 0); }
            TURN { MOVE(player, moveSlot: 0); }
        }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_PSYCHIC);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_MEW);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_SNORLAX);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->species, SPECIES_MEW);
        EXPECT_EQ(opponent->species, SPECIES_SNORLAX);
        EXPECT_EQ(GetActiveGimmick(0) == GIMMICK_DYNAMAX, turns == 1);
        EXPECT(gTransformedShininess[0]);
        u16 palette[16];
        memcpy(palette, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], sizeof(palette));
        RestoreBattlerSpriteGfx(0);
        EXPECT_EQ(memcmp(palette, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], sizeof(palette)), 0);
        ExpectBattleArt(0, SPECIES_MEW, gTransformedPersonalities[0]);
        ExpectRebuiltSprite(0, SPECIES_MEW);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow preserves a failed copy and rebuilds a returning Ditto")
{
    bool32 withdraw;
    PARAMETRIZE { withdraw = TRUE; }
    PARAMETRIZE { withdraw = FALSE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW) { Moves(MOVE_TRANSFORM, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_CELEBRATE); }
        if (withdraw) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        EXPECT_EQ(!!player->volatiles.transformed, !withdraw);
        enum Species species = withdraw ? SPECIES_DITTO : SPECIES_MEW;
        if (withdraw)
            ExpectIntroduction(0, SPECIES_DITTO);
        else
        {
            EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
            EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_PSYCHIC);
        }
        EXPECT_EQ(gBattleStruct->publicSpecies[0], species);
        RestoreBattlerSpriteGfx(0);
        ExpectBattleArt(0, species, 0);
        ExpectRebuiltSprite(0, species);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow distinguishes both native regional modes from a virtual mode")
{
    enum Species species, expected;
    PARAMETRIZE { species = SPECIES_DARMANITAN; expected = SPECIES_DARMANITAN_ZEN; }
    PARAMETRIZE { species = SPECIES_DARMANITAN_GALAR; expected = SPECIES_DARMANITAN_GALAR_ZEN; }
    PARAMETRIZE { species = expected = SPECIES_GARCHOMP; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(species) { Ability(species == SPECIES_DARMANITAN_GALAR ? ABILITY_RAGE_MODE : ABILITY_ZEN_MODE); MaxHP(200); HP(90); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        if (species == SPECIES_GARCHOMP)
        {
            struct PublicTypeRecord row = {
                .foundation = {GetSpeciesType(expected, 0), GetSpeciesType(expected, 1)},
                .added = TYPE_PSYCHIC, .flags = PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE | PUBLIC_TYPE_ZEN,
            };
            EXPECT_EQ(memcmp(&row, &gBattleStruct->publicTypes[0], sizeof(row)), 0);
            EXPECT(GetPublicDefense(0).available);
        }
        else
            ExpectIntroduction(0, expected);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], expected);
        EXPECT_EQ(player->species, expected);
        EXPECT_EQ(GetVirtualModeAbility(0), species == SPECIES_GARCHOMP ? ABILITY_ZEN_MODE : ABILITY_NONE);
        // Use the actual form animation output. Delta image decompression
        // needs more than the remaining test callback stack on some builds.
        // The runner reverts player party forms before THEN, so use the live form.
        const u16 *palette = GetMonSpritePalFromSpeciesAndPersonality(expected, player->isShiny, player->personality);
        EXPECT_EQ(memcmp(palette, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], 32), 0);
        ExpectRebuiltSprite(0, expected);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow retains the disguised occupant behind Substitute until reveal")
{
    bool32 reveal;
    PARAMETRIZE { reveal = FALSE; }
    PARAMETRIZE { reveal = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Speed(100); }
        PLAYER(SPECIES_SNORLAX) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_INFILTRATOR); Speed(60); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); if (reveal) MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[0].state, reveal ? ILLUSION_OFF : ILLUSION_ON);
        EXPECT(player->volatiles.substitute);
        EXPECT(gBattleSpritesDataPtr->battlerData[0].behindSubstitute);
        enum Species species = reveal ? SPECIES_ZOROARK : SPECIES_SNORLAX;
        ExpectIntroduction(0, species);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], species);
        EXPECT_EQ(memcmp(gBattleAnimSpritePal_Substitute, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], 32), 0);
        ExpectRebuiltSprite(0, species);
        EXPECT(player->volatiles.substitute);
    }
}

DOUBLE_BATTLE_TEST("Battle Info reshow follows the disguised occupant through Ally Switch")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_SNORLAX);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
    } THEN {
        EXPECT_EQ(playerRight->species, SPECIES_ZOROARK);
        EXPECT_EQ(gBattleStruct->illusion[2].state, ILLUSION_ON);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_SNORLAX);
        EXPECT_EQ(gBattleStruct->publicSpecies[2], SPECIES_MEW);
        EXPECT_EQ(gBattlerPartyIndexes[2], 0);
        EXPECT_EQ(gSprites[gBattlerSpriteIds[2]].data[2], SPECIES_MEW);
        EXPECT_EQ(gSprites[gBattlerSpriteIds[0]].data[2], SPECIES_SNORLAX);
        ExpectBattleArt(2, SPECIES_MEW, 0);
        ExpectRebuiltSprite(2, SPECIES_MEW);
        ExpectRebuiltSprite(0, SPECIES_SNORLAX);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow follows a new disguised occupant under a passed Substitute")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_SHED_TAIL); SEND_OUT(opponent, 1); }
    } THEN {
        ExpectIntroduction(1, SPECIES_SNORLAX);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_SNORLAX);
        EXPECT_EQ(opponent->species, SPECIES_ZOROARK);
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT(opponent->volatiles.substitute);
        EXPECT(gBattleSpritesDataPtr->battlerData[1].behindSubstitute);
        EXPECT_EQ(memcmp(gBattleAnimSpritePal_Substitute, &gPlttBufferUnfaded[OBJ_PLTT_ID(1)], 32), 0);
        ExpectRebuiltSprite(1, SPECIES_SNORLAX);
        EXPECT(opponent->volatiles.substitute);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow respects an established disguise independently of the holder species")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        // Ability() can force the battle field but not the party slot queried
        // by SetIllusionMon. Supply an already resolved nonnative disguise.
        gBattleStruct->illusion[0] = (struct Illusion){ ILLUSION_ON, &gParties[B_TRAINER_PLAYER][1] };
        BattleLoadMonSpriteGfx(GetBattlerMon(0), 0);
        ExpectBattleArt(0, SPECIES_MEW, 0);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_GARCHOMP);
        PublishBattlerSpecies(0, SPECIES_MEW);
        RestoreBattlerSpriteGfx(0);
        ExpectBattleArt(0, SPECIES_MEW, 0);
        ExpectRebuiltSprite(0, SPECIES_MEW);
        EXPECT_EQ(player->species, SPECIES_GARCHOMP);
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow selects loaded native forms and preserves special template exclusions")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        const enum Species forms[] = {
            SPECIES_PALAFIN_HERO, SPECIES_MIMIKYU_BUSTED, SPECIES_EISCUE_NOICE,
            SPECIES_CASTFORM_RAINY, SPECIES_ARCEUS_FIRE, SPECIES_CHERRIM_SUNSHINE,
            SPECIES_CHERRIM_OVERCAST, SPECIES_CHARIZARD_MEGA_X, SPECIES_CHARIZARD_GMAX,
            SPECIES_TERAPAGOS_STELLAR, SPECIES_DARMANITAN_ZEN, SPECIES_DARMANITAN_GALAR_ZEN,
        };
        struct Pokemon *mon = GetBattlerMon(1);
        struct Pokemon original = *mon;
        struct BattleSpriteInfo *info = &gBattleSpritesDataPtr->battlerData[1];
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_OFF);
        // Exercise both normal party forms and the animation override path.
        for (u32 i = 0; i < ARRAY_COUNT(forms); i++)
        {
            u32 species = forms[i];
            SetMonData(mon, MON_DATA_SPECIES, &species);
            PublishBattlerSpecies(1, forms[i]);
            EXPECT_EQ(GetBattlerReshowSpecies(1, mon), forms[i]);
            *mon = original;
            info->transformSpecies = forms[i];
            ExpectRebuiltSprite(1, forms[i]);
            info->transformSpecies = SPECIES_NONE;
        }
        u32 flags = gBattleTypeFlags;
        const u32 special[] = { BATTLE_TYPE_GHOST, BATTLE_TYPE_SAFARI, BATTLE_TYPE_CATCH_TUTORIAL };
        info->transformSpecies = SPECIES_MEW;
        for (u32 i = 0; i < ARRAY_COUNT(special); i++)
        {
            gBattleTypeFlags = special[i];
            EXPECT_EQ(GetBattlerReshowSpecies(1, mon), SPECIES_WOBBUFFET);
        }
        gBattleTypeFlags = flags;
        info->transformSpecies = SPECIES_NONE;
        u8 id = gBattlerSpriteIds[1];
        gBattleScripting.monCaught = TRUE;
        CreateBattlerSprite(1);
        EXPECT_EQ(gBattlerSpriteIds[1], id);
        gBattleScripting.monCaught = FALSE;
    }
}

SINGLE_BATTLE_TEST("Battle Info reshow never initializes an unresolved disguise behind a doll")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        gBattleStruct->illusion[1] = (struct Illusion){0};
        gBattleSpritesDataPtr->battlerData[1].behindSubstitute = TRUE;
        ExpectRebuiltSprite(1, SPECIES_NONE);
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_NOT_SET);
        EXPECT(gBattleStruct->illusion[1].mon == NULL);
    }
}

DOUBLE_BATTLE_TEST("Battle Info reshow keeps a copied appearance with the Ally Switch occupant")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Moves(MOVE_TRANSFORM); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_MEW) { Shiny(TRUE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_TRANSFORM, target: opponentLeft); MOVE(opponentLeft, MOVE_CELEBRATE); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); MOVE(playerLeft, moveSlot: 0, target: opponentLeft); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_SNORLAX);
        ExpectIntroduction(0, SPECIES_SNORLAX);
        EXPECT_EQ(gBattleStruct->publicTypes[2].flags, PUBLIC_TYPE_VALID);
        EXPECT_EQ(GetPublicDefense(2).core[0], TYPE_PSYCHIC);
        EXPECT(playerRight->volatiles.transformed);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_SNORLAX);
        EXPECT_EQ(gBattleStruct->publicSpecies[2], SPECIES_MEW);
        EXPECT_EQ(gBattlerPartyIndexes[2], 0);
        EXPECT_EQ(gBattleSpritesDataPtr->battlerData[2].transformSpecies, SPECIES_MEW);
        EXPECT_EQ(gTransformedPersonalities[2], opponentLeft->personality);
        EXPECT(gTransformedShininess[2]);
        EXPECT_EQ(gSprites[gBattlerSpriteIds[2]].data[2], SPECIES_MEW);
        EXPECT_EQ(gSprites[gBattlerSpriteIds[0]].data[2], SPECIES_SNORLAX);
        ExpectBattleArt(2, SPECIES_MEW, gTransformedPersonalities[2]);
        ExpectRebuiltSprite(2, SPECIES_MEW);
    }
}

DOUBLE_BATTLE_TEST("Battle Info public species retains the presented Castform when its donor changes form")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Level(50); }
        OPPONENT(SPECIES_SNORLAX);
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Level(77); }
    } WHEN {
        TURN { SWITCH(opponentRight, 2); MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN {}
    } THEN {
        ExpectIntroduction(3, SPECIES_CASTFORM_RAINY);
        ExpectIntroduction(1, SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(opponentLeft->species, SPECIES_ZOROARK);
        EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT(gBattleStruct->illusion[1].mon == GetBattlerMon(3));
        EXPECT_EQ(GetMonData(gBattleStruct->illusion[1].mon, MON_DATA_SPECIES), SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_MEW);
        EXPECT_EQ(gBattleStruct->publicSpecies[2], SPECIES_WOBBUFFET);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(gBattleStruct->publicSpecies[3], SPECIES_CASTFORM_RAINY);
        const u16 *normal = GetMonSpritePalFromSpeciesAndPersonality(SPECIES_CASTFORM_NORMAL, FALSE, 0);
        const u16 *rain = GetMonSpritePalFromSpeciesAndPersonality(SPECIES_CASTFORM_RAINY, FALSE, 0);
        EXPECT(memcmp(normal, rain, 32) != 0);
        struct BattleInfoIdentity initial[MAX_BATTLERS_COUNT], again[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(initial));
        EXPECT_EQ(initial[1].species, SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(initial[1].level, 50);
        EXPECT_EQ(initial[3].species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(initial[3].level, 77);
        EXPECT_EQ(StringCompare(initial[1].nickname, initial[3].nickname), 0);
        for (u32 i = 0; i < 2; i++)
        {
            RestoreBattlerSpriteGfx(1);
            EXPECT_EQ(GetBattlerReshowSpecies(1, GetBattlerMon(1)), SPECIES_CASTFORM_NORMAL);
            ExpectBattleArt(1, SPECIES_CASTFORM_NORMAL, 0);
            EXPECT_EQ(memcmp(normal, &gPlttBufferUnfaded[OBJ_PLTT_ID(1)], 32), 0);
            EXPECT_EQ(memcmp(normal, &gPlttBufferUnfaded[BG_PLTT_ID(9)], 32), 0);
            ExpectRebuiltSprite(1, SPECIES_CASTFORM_NORMAL);
            RestoreBattlerSpriteGfx(3);
            ExpectBattleArt(3, SPECIES_CASTFORM_RAINY, 0);
            EXPECT_EQ(memcmp(rain, &gPlttBufferUnfaded[OBJ_PLTT_ID(3)], 32), 0);
            ExpectRebuiltSprite(3, SPECIES_CASTFORM_RAINY);
            EXPECT(CaptureBattleInfoIdentities(again));
            EXPECT_EQ(memcmp(initial, again, sizeof(initial)), 0);
            EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_CASTFORM_NORMAL);
            EXPECT_EQ(gBattleStruct->publicSpecies[3], SPECIES_CASTFORM_RAINY);
            EXPECT(gBattleStruct->illusion[1].mon == GetBattlerMon(3));
            EXPECT_EQ(GetMonData(GetBattlerMon(3), MON_DATA_SPECIES), SPECIES_CASTFORM_RAINY);
        }
    }
}

WILD_BATTLE_TEST("Battle Info public species records wild slide-in and leaves unused slots empty")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        ExpectIntroduction(0, SPECIES_MEW);
        ExpectIntroduction(1, SPECIES_GARCHOMP);
        ExpectIntroduction(2, SPECIES_NONE);
        EXPECT_EQ(CanOpenBattleInfo(), B_INFO_ENABLED);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_MEW);
        ExpectPublicIdentity(1, SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleStruct->publicSpecies[2], SPECIES_NONE);
        EXPECT_EQ(gBattleStruct->publicSpecies[3], SPECIES_NONE);
    }
}

GHOST_BATTLE_TEST("Battle Info public species excludes a concealed ghost introduction")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_MAROWAK);
    } WHEN {
        TURN {}
    } THEN {
        ExpectIntroduction(1, SPECIES_NONE);
        struct BattleInfoIdentity id;
        EXPECT(!GetBattleInfoIdentity(1, &id));
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_NONE);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info public species follows Imposter with either Battle Scene setting")
{
    bool32 sceneOff;
    PARAMETRIZE { sceneOff = FALSE; }
    PARAMETRIZE { sceneOff = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = sceneOff;
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, moveSlot: 0); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_PSYCHIC);
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), sceneOff);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_WOBBUFFET);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species keeps the copied form when the original changes")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Speed(100); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_RAIN_DANCE); }
    } THEN {
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_NORMAL);
        EXPECT_EQ(GetPublicDefense(1).core[0], TYPE_WATER);
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_CASTFORM_RAINY);
        RestoreBattlerSpriteGfx(0);
        ExpectRebuiltSprite(0, SPECIES_CASTFORM_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species follows Mega, genuine Gigantamax and expiry")
{
    bool32 mega, expire;
    PARAMETRIZE { mega = TRUE; expire = FALSE; }
    PARAMETRIZE { mega = FALSE; expire = FALSE; }
    PARAMETRIZE { mega = FALSE; expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            if (mega)
                Item(ITEM_CHARIZARDITE_X);
            else
                GigantamaxFactor(TRUE);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: mega ? GIMMICK_MEGA : GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        ExpectIntroduction(0, player->species);
        EXPECT_EQ(GetPublicDefense(0).core[1], mega ? TYPE_DRAGON : TYPE_FLYING);
        EXPECT_EQ(player->species, mega ? SPECIES_CHARIZARD_MEGA_X : expire ? SPECIES_CHARIZARD : SPECIES_CHARIZARD_GMAX);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], player->species);
        ExpectPublicIdentity(0, player->species);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species follows replacement, Revival Blessing and reentry")
{
    bool32 reenter;
    PARAMETRIZE { reenter = FALSE; }
    PARAMETRIZE { reenter = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { HP(1); }
        PLAYER(SPECIES_PAWMOT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        if (reenter)
            TURN { SWITCH(player, 0); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        ExpectIntroduction(0, reenter ? SPECIES_GARCHOMP : SPECIES_PAWMOT);
        ExpectPublicIdentity(0, reenter ? SPECIES_GARCHOMP : SPECIES_PAWMOT);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], reenter ? SPECIES_GARCHOMP : SPECIES_PAWMOT);
    }
}

DOUBLE_BATTLE_TEST("Battle Info public species exchanges ordinary occupants and clears a fainted slot")
{
    bool32 faint;
    PARAMETRIZE { faint = FALSE; }
    PARAMETRIZE { faint = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW) { HP(1); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
        if (faint)
            TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
    } THEN {
        ExpectIntroduction(0, SPECIES_SNORLAX);
        ExpectIntroduction(2, faint ? SPECIES_NONE : SPECIES_MEW);
        ExpectPublicIdentity(0, SPECIES_SNORLAX);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_SNORLAX);
        EXPECT_EQ(gBattleStruct->publicSpecies[2], faint ? SPECIES_NONE : SPECIES_MEW);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info public species follows the announced native Disguise break with scenes on or off")
{
    bool32 sceneOff;
    PARAMETRIZE { sceneOff = FALSE; }
    PARAMETRIZE { sceneOff = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = sceneOff;
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); }
        OPPONENT(SPECIES_MEW) { Moves(MOVE_AERIAL_ACE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        ExpectIntroduction(0, SPECIES_MIMIKYU_BUSTED);
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), sceneOff);
        EXPECT_EQ(player->species, SPECIES_MIMIKYU_BUSTED);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_MIMIKYU_BUSTED);
        ExpectRebuiltSprite(0, SPECIES_MIMIKYU_BUSTED);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species follows Illusion removal by suppression or replacement")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } THEN {
        ExpectIntroduction(0, SPECIES_ZOROARK);
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_OFF);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_ZOROARK);
        ExpectPublicIdentity(0, SPECIES_ZOROARK);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species distinguishes native and same-sprite changes")
{
    enum Species species, expected;
    enum Ability ability;
    enum Move move;
    PARAMETRIZE { species = SPECIES_EISCUE; ability = ABILITY_ICE_FACE; move = MOVE_SCRATCH; expected = SPECIES_EISCUE_NOICE; }
    PARAMETRIZE { species = SPECIES_CHERRIM_OVERCAST; ability = ABILITY_FLOWER_GIFT; move = MOVE_SUNNY_DAY; expected = SPECIES_CHERRIM_SUNSHINE; }
    PARAMETRIZE { species = expected = SPECIES_MEW; ability = ABILITY_ICE_FACE; move = MOVE_SCRATCH; }
    PARAMETRIZE { species = expected = SPECIES_MEW; ability = ABILITY_DISGUISE; move = MOVE_SCRATCH; }
    PARAMETRIZE { species = expected = SPECIES_MEW; ability = ABILITY_FORECAST; move = MOVE_SUNNY_DAY; }
    PARAMETRIZE { species = expected = SPECIES_MEW; ability = ABILITY_FLOWER_GIFT; move = MOVE_SUNNY_DAY; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(species) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, move); }
    } THEN {
        if (ability == ABILITY_FORECAST)
        {
            struct PublicTypeRecord row = {
                .foundation = {GetSpeciesType(expected, 0), GetSpeciesType(expected, 1)},
                .added = PUBLIC_TYPE_ABSENT, .adaptation = {TYPE_FIRE, TYPE_FIRE},
                .flags = PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE,
            };
            EXPECT_EQ(memcmp(&row, &gBattleStruct->publicTypes[0], sizeof(row)), 0);
            EXPECT(GetPublicDefense(0).available);
        }
        else
            ExpectIntroduction(0, expected);
        EXPECT_EQ(player->species, expected);
        ExpectPublicIdentity(0, expected);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], expected);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species follows Hero on reentry without changing universal holders")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_PALAFIN_ZERO; }
    PARAMETRIZE { species = SPECIES_MEW; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_ZERO_TO_HERO); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicSpecies[0], species == SPECIES_MEW ? SPECIES_MEW : SPECIES_PALAFIN_HERO);
        ExpectPublicIdentity(0, species == SPECIES_MEW ? SPECIES_MEW : SPECIES_PALAFIN_HERO);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species follows native Tera but ignores ordinary tint")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_TERAPAGOS_TERASTAL; }
    PARAMETRIZE { species = SPECIES_MEW; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(species);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicSpecies[0], species == SPECIES_MEW ? SPECIES_MEW : SPECIES_TERAPAGOS_STELLAR);
        ExpectPublicIdentity(0, species == SPECIES_MEW ? SPECIES_MEW : SPECIES_TERAPAGOS_STELLAR);
        EXPECT_EQ(GetPublicDefense(0).tera, species == SPECIES_MEW ? TYPE_PSYCHIC : TYPE_STELLAR);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species waits for visible ball release of an arbitrary disguised holder")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        gBattleStruct->illusion[0] = (struct Illusion){ ILLUSION_ON, &gParties[B_TRAINER_PLAYER][1] };
        struct Sprite controller = {0};
        struct Sprite *mon = &gSprites[gBattlerSpriteIds[0]];
        controller.data[1] = gBattlerSpriteIds[0];
        controller.data[2] = 0;
        controller.data[3] = GetBattlerVisualSpecies(0);
        RetireBattlerPresentation(0);
        mon->affineAnimEnded = TRUE;
        mon->invisible = TRUE;
        SpriteCB_WaitForBattlerBallReleaseAnim(&controller);
        ExpectIntroduction(0, SPECIES_NONE);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_NONE);
        mon->invisible = FALSE;
        SpriteCB_WaitForBattlerBallReleaseAnim(&controller);
        ExpectIntroduction(0, SPECIES_MEW);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_MEW);
        ExpectPublicIdentity(0, SPECIES_MEW);
        EXPECT_EQ(player->species, SPECIES_GARCHOMP);
    }
}

WILD_BATTLE_TEST("Battle Info public species retires a successfully caught opponent")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CATERPIE) { HP(1); }
    } WHEN {
        TURN { USE_ITEM(player, ITEM_ULTRA_BALL, WITH_RNG(RNG_BALLTHROW_SHAKE, 0)); }
    } THEN {
        ExpectIntroduction(1, SPECIES_NONE);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_NONE);
    }
}

SINGLE_BATTLE_TEST("Battle Info public species preserves Plate forms and same-sprite Multitype")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_ARCEUS_FIRE; }
    PARAMETRIZE { species = SPECIES_MEW; }
    GIVEN {
        PLAYER(species) { Ability(ABILITY_MULTITYPE); Item(ITEM_FLAME_PLATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleStruct->publicSpecies[0], species);
        ExpectPublicIdentity(0, species);
    }
}

DOUBLE_BATTLE_TEST("Battle Info restoration keeps a changed donor independent across Ally Switch and reveal")
{
    bool32 swap, reveal;
    PARAMETRIZE { swap = TRUE; reveal = FALSE; }
    PARAMETRIZE { swap = FALSE; reveal = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_SNORLAX);
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Shiny(TRUE); }
    } WHEN {
        TURN { SWITCH(opponentRight, 2); MOVE(playerLeft, MOVE_RAIN_DANCE); }
        if (swap)
            TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); }
        if (reveal)
            TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); }
    } THEN {
        enum BattlerId holder = swap ? B_BATTLER_3 : B_BATTLER_1;
        enum BattlerId donor = swap ? B_BATTLER_1 : B_BATTLER_3;
        enum Species expected = reveal ? SPECIES_ZOROARK : SPECIES_CASTFORM_NORMAL;
        ExpectIntroduction(holder, expected);
        ExpectIntroduction(donor, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(gBattleMons[holder].species, SPECIES_ZOROARK);
        EXPECT_EQ(gBattleMons[donor].species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(gBattleStruct->illusion[holder].state, reveal ? ILLUSION_OFF : ILLUSION_ON);
        EXPECT_EQ(gBattleStruct->publicSpecies[holder], expected);
        EXPECT_EQ(gBattleStruct->publicSpecies[donor], SPECIES_CASTFORM_RAINY);
        const u16 *colors = GetMonSpritePalFromSpeciesAndPersonality(expected, !reveal, 0);
        EXPECT_EQ(memcmp(colors, &gPlttBufferUnfaded[OBJ_PLTT_ID(holder)], 32), 0);
        ExpectRebuiltSprite(holder, expected);
        ExpectRebuiltSprite(donor, SPECIES_CASTFORM_RAINY);
    }
}

DOUBLE_BATTLE_TEST("Battle Info restoration shows the original disguise again when a doll leaves")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_SNORLAX);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Shiny(TRUE); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUBSTITUTE); SWITCH(playerRight, 2); MOVE(opponentLeft, MOVE_RAIN_DANCE); }
    } THEN {
        EXPECT(playerLeft->volatiles.substitute);
        EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_CASTFORM_NORMAL);
        BattleLoadSubstituteOrMonSpriteGfx(0, FALSE);
        EXPECT_EQ(memcmp(gBattleAnimSpritePal_Substitute, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], 32), 0);
        ExpectRebuiltSprite(0, SPECIES_CASTFORM_NORMAL);
        BattleLoadSubstituteOrMonSpriteGfx(0, TRUE);
        const u16 *colors = GetMonSpritePalFromSpeciesAndPersonality(SPECIES_CASTFORM_NORMAL, TRUE, 0);
        EXPECT_EQ(memcmp(colors, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], 32), 0);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(gBattleStruct->publicSpecies[2], SPECIES_CASTFORM_RAINY);
        EXPECT(playerLeft->volatiles.substitute);
    }
}

SINGLE_BATTLE_TEST("Battle Info restoration never loads an unpublished or unresolved ordinary face")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_DITTO);
    } WHEN {
        TURN {}
    } THEN {
        u8 *art = gMonSpritesGfxPtr->spritesGfx[GetBattlerPosition(1)];
        u16 *colors = &gPlttBufferUnfaded[OBJ_PLTT_ID(1)];
        *art = 0xA7;
        *colors = 0x1234;
        gBattleStruct->publicSpecies[1] = SPECIES_NONE;
        EXPECT_EQ(GetBattlerReshowSpecies(1, GetBattlerMon(1)), SPECIES_NONE);
        RestoreBattlerSpriteGfx(1);
        EXPECT_EQ(*art, 0xA7);
        EXPECT_EQ(*colors, 0x1234);
        gBattleStruct->publicSpecies[1] = SPECIES_DITTO;
        gBattleStruct->illusion[1] = (struct Illusion){0};
        RestoreBattlerSpriteGfx(1);
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_NOT_SET);
        EXPECT_EQ(*art, 0xA7);
        EXPECT_EQ(*colors, 0x1234);
        EXPECT_EQ(GetBattlerReshowSpecies(MAX_BATTLERS_COUNT, NULL), SPECIES_NONE);
    }
}

SINGLE_BATTLE_TEST("Battle Info restoration preserves a gender-dependent copied palette and frame")
{
    bool32 female;
    PARAMETRIZE { female = FALSE; }
    PARAMETRIZE { female = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Moves(MOVE_TRANSFORM); }
        OPPONENT(SPECIES_HIPPOWDON) { Ability(ABILITY_SAND_FORCE); Gender(female ? MON_FEMALE : MON_MALE); Shiny(TRUE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_HIPPOWDON);
        EXPECT_EQ(GetGenderFromSpeciesAndPersonality(SPECIES_HIPPOWDON, gTransformedPersonalities[0]), female ? MON_FEMALE : MON_MALE);
        struct BattleInfoIdentity id;
        EXPECT(GetBattleInfoIdentity(0, &id));
        EXPECT(GetMonIconPtr(id.iconSpecies, id.iconVariant) == GetMonIconPtr(SPECIES_HIPPOWDON, gTransformedPersonalities[0]));
        EXPECT_EQ(id.gender, MON_GENDERLESS);
        // Preserve the original Transform frame before overwriting the buffer.
        u8 *art = gMonSpritesGfxPtr->spritesGfx[GetBattlerPosition(0)];
        u8 *original = Alloc(MON_PIC_SIZE + 32);
        EXPECT(original != NULL);
        memcpy(original, art, MON_PIC_SIZE);
        memcpy(original + MON_PIC_SIZE, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], 32);
        memset(art, 0, MON_PIC_SIZE);
        RestoreBattlerSpriteGfx(0);
        EXPECT_EQ(memcmp(original + MON_PIC_SIZE, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], 32), 0);
        EXPECT_EQ(memcmp(original, art, MON_PIC_SIZE), 0);
        EXPECT_EQ(memcmp(GetMonSpritePalFromSpecies(SPECIES_HIPPOWDON, TRUE, female), &gPlttBufferUnfaded[BG_PLTT_ID(8)], 32), 0);
        Free(original);
        ExpectRebuiltSprite(0, SPECIES_HIPPOWDON);
    }
}

DOUBLE_BATTLE_TEST("Battle Info restoration preserves a changed disguise through ordinary Max and expiry")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_SNORLAX);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(playerRight, 2); MOVE(opponentLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); }
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); }
        }
    } THEN {
        ExpectIntroduction(0, SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(playerLeft->species, SPECIES_ZOROARK);
        EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(GetActiveGimmick(0) == GIMMICK_DYNAMAX, !expire);
        ExpectBattleArt(0, SPECIES_CASTFORM_NORMAL, 0);
        u16 colors[16];
        memcpy(colors, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], sizeof(colors));
        RestoreBattlerSpriteGfx(0);
        EXPECT_EQ(memcmp(colors, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], sizeof(colors)), 0);
        ExpectRebuiltSprite(0, SPECIES_CASTFORM_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Battle Info restoration uses copied Unown personality after source withdrawal")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_UNOWN) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_UNOWN);
        // Supply a known variant in the retained copy metadata.
        gTransformedPersonalities[0] = 1;
        struct BattleInfoIdentity id;
        EXPECT(GetBattleInfoIdentity(0, &id));
        EXPECT_EQ(id.iconSpecies, SPECIES_UNOWN_B);
        EXPECT(GetMonIconPtr(id.iconSpecies, id.iconVariant) == GetMonIconPtr(SPECIES_UNOWN, 1));
        RestoreBattlerSpriteGfx(0);
        ExpectBattleArt(0, SPECIES_UNOWN_B, 0);
        ExpectRebuiltSprite(0, SPECIES_UNOWN);
        EXPECT_EQ(gTransformedPersonalities[0], 1);
    }
}

SINGLE_BATTLE_TEST("Battle Info identity matches the visible label and occupant level on either side")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Level(50); Gender(MON_MALE); }
        PLAYER(SPECIES_WOBBUFFET) { Level(77); Gender(MON_FEMALE); }
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Level(50); Gender(MON_MALE); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(77); Gender(MON_FEMALE); }
    } WHEN {
        TURN {}
    } THEN {
        struct BattleInfoIdentity first[MAX_BATTLERS_COUNT], next[MAX_BATTLERS_COUNT];
        struct BattleStruct *before = Alloc(sizeof(*before));
        EXPECT(before != NULL);
        memcpy(before, gBattleStruct, sizeof(*before));
        struct BattlePokemon live = *player;
        struct Pokemon holder = *GetBattlerMon(0);
        struct Pokemon donor = *gBattleStruct->illusion[0].mon;
        struct BattleHistory history = *gBattleHistory;
        gPotentialItemEffectBattler = B_BATTLER_3;
        EXPECT(CaptureBattleInfoIdentities(first));
        EXPECT(CaptureBattleInfoIdentities(next));
        EXPECT_EQ(memcmp(first, next, sizeof(first)), 0);
        EXPECT_EQ(memcmp(before, gBattleStruct, sizeof(*before)), 0);
        Free(before);
        EXPECT_EQ(memcmp(&live, player, sizeof(live)), 0);
        EXPECT_EQ(memcmp(&holder, GetBattlerMon(0), sizeof(holder)), 0);
        EXPECT_EQ(memcmp(&donor, gBattleStruct->illusion[0].mon, sizeof(donor)), 0);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_3);
        for (u32 i = 0; i < 2; i++)
        {
            EXPECT_EQ(first[i].species, SPECIES_WOBBUFFET);
            EXPECT_EQ(first[i].level, 50);
            EXPECT_EQ(first[i].gender, MON_FEMALE);
            EXPECT_EQ(StringCompare(first[i].nickname, GetSpeciesName(SPECIES_WOBBUFFET)), 0);
            EXPECT(GetMonIconPtr(first[i].iconSpecies, first[i].iconVariant) == gSpeciesInfo[SPECIES_WOBBUFFET].iconSpriteFemale);
        }
        u8 value[BATTLE_INFO_STAT_TEXT_SIZE];
        u8 controller = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_GE(FormatBattleInfoStat(value, 0, 4), 0);
        gBattlerBattleController[0] = controller;
        EXPECT_EQ(FormatBattleInfoStat(value, 1, 4), -1);
        EXPECT_EQ(first[2].species, SPECIES_NONE);
        EXPECT_EQ(first[3].species, SPECIES_NONE);
        SetMonData(gBattleStruct->illusion[0].mon, MON_DATA_NICKNAME, COMPOUND_STRING("New"));
        EXPECT(CaptureBattleInfoIdentities(next));
        EXPECT_EQ(StringCompare(next[0].nickname, COMPOUND_STRING("New")), 0);
        EXPECT_EQ(StringCompare(first[0].nickname, GetSpeciesName(SPECIES_WOBBUFFET)), 0);
    }
}

static void RenderIdentityLabels(const struct BattleInfoIdentity *id, u8 *data, bool32 detail)
{
    struct Window saved = gWindows[WIN_ROW_ENEMY];
    const struct FontInfo *fonts = gFonts;
    bool8 disabled = gDisableTextPrinters;
    u32 width = detail ? B_INFO_DETAIL_HEADER_WIN_W : 32;
    u32 height = detail ? B_INFO_DETAIL_HEADER_WIN_H : 7;
    gWindows[WIN_ROW_ENEMY] = (struct Window){ .window = { .width = width, .height = height }, .tileData = data + 32 };
    SetDefaultFontsPointer();
    FillWindowPixelBuffer(WIN_ROW_ENEMY, 0);
    if (detail)
        DrawBattleInfoDetailLabel(WIN_ROW_ENEMY, id);
    else
        DrawBattleInfoCardLabel(88, B_INFO_ROW_Y_ENEMY, -2, id);
    gWindows[WIN_ROW_ENEMY] = saved;
    gFonts = fonts;
    gDisableTextPrinters = disabled;
    bool32 ink = FALSE;
    for (u32 i = 0; i < width * height * 32; i++)
        ink |= data[32 + i] != 0;
    EXPECT(ink);
    for (u32 i = 0; i < 32; i++)
    {
        EXPECT_EQ(data[i], 0x55);
        EXPECT_EQ(data[32 + width * height * 32 + i], 0x55);
    }
}

DOUBLE_BATTLE_TEST("Battle Info identity is identical for matched genuine and disguised occupants despite hidden differences")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_DITTO);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Level(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); Gender(MON_FEMALE); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(77); Gender(MON_FEMALE); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(CanOpenBattleInfo(), B_INFO_ENABLED);
        struct BattleInfoIdentity left, right;
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT(GetBattleInfoIdentity(1, &left));
        EXPECT(GetBattleInfoIdentity(3, &right));
        EXPECT_EQ(memcmp(&left, &right, sizeof(left)), 0);
        struct Pokemon *mon = GetBattlerMon(1);
        u32 iv = 31, ev = 252, trained = TRUE, nature = NATURE_TIMID;
        SetMonData(mon, MON_DATA_SPEED_IV, &iv);
        SetMonData(mon, MON_DATA_SPEED_EV, &ev);
        SetMonData(mon, MON_DATA_HYPER_TRAINED_SPEED, &trained);
        SetMonData(mon, MON_DATA_HIDDEN_NATURE, &nature);
        opponentLeft->speed = 65535;
        opponentLeft->item = ITEM_CHOICE_SCARF;
        opponentLeft->ability = ABILITY_QUICK_FEET;
        opponentLeft->species = SPECIES_GARCHOMP;
        gBattleStruct->battlerState[1].virtualMode = VIRTUAL_ZEN;
        gBattleHistory->abilities[1] = ABILITY_SWIFT_SWIM;
        gBattleHistory->heldItems[1] = ITEM_IRON_BALL;
        gBattleStruct->illusion[1].mon->level = 12;
        EXPECT(GetBattleInfoIdentity(1, &left));
        EXPECT_EQ(memcmp(&left, &right, sizeof(left)), 0);
        EXPECT_EQ(GetStringWidth(FONT_NORMAL, left.nickname, 0), GetStringWidth(FONT_NORMAL, right.nickname, 0));
        for (u32 detail = 0; detail < 2; detail++)
        {
            u8 *a = EstimateRow();
            u8 *b = EstimateRow();
            RenderIdentityLabels(&left, a, detail);
            RenderIdentityLabels(&right, b, detail);
            EXPECT_EQ(memcmp(a, b, ESTIMATE_ROW_BYTES + 64), 0);
            Free(b);
            Free(a);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Info identity follows default Nidoran gender suppression and preserves custom nickname bytes")
{
    GIVEN {
        PLAYER(SPECIES_NIDORAN_F);
        OPPONENT(SPECIES_NIDORAN_M);
    } WHEN {
        TURN {}
    } THEN {
        struct BattleInfoIdentity id;
        for (u32 i = 0; i < 2; i++)
        {
            EXPECT(GetBattleInfoIdentity(i, &id));
            EXPECT_EQ(id.gender, MON_GENDERLESS);
            SetMonData(GetBattlerMon(i), MON_DATA_NICKNAME, COMPOUND_STRING("ABCDEFGHIJKL"));
            EXPECT(GetBattleInfoIdentity(i, &id));
            EXPECT_EQ(id.gender, i ? MON_MALE : MON_FEMALE);
            EXPECT_EQ(StringCompare(id.nickname, COMPOUND_STRING("ABCDEFGHIJKL")), 0);
            EXPECT_EQ(id.nickname[POKEMON_NAME_LENGTH], EOS);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Info identity uses a copied icon with the copier label and level")
{
    bool32 imposter;
    PARAMETRIZE { imposter = FALSE; }
    PARAMETRIZE { imposter = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Level(50); Moves(MOVE_TRANSFORM); }
        OPPONENT(SPECIES_MEW) { Level(77); Moves(MOVE_CELEBRATE); }
    } WHEN {
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(CanOpenBattleInfo(), B_INFO_ENABLED);
        struct BattleInfoIdentity copy, source;
        EXPECT(GetBattleInfoIdentity(0, &copy));
        EXPECT(GetBattleInfoIdentity(1, &source));
        EXPECT_EQ(copy.iconSpecies, SPECIES_MEW);
        EXPECT_EQ(source.iconSpecies, SPECIES_MEW);
        EXPECT_EQ(copy.gender, MON_GENDERLESS);
        EXPECT_EQ(copy.level, 50);
        EXPECT_EQ(source.level, 77);
        EXPECT_EQ(StringCompare(copy.nickname, GetSpeciesName(SPECIES_DITTO)), 0);
        EXPECT_EQ(StringCompare(source.nickname, GetSpeciesName(SPECIES_MEW)), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info identity rejects missing and invalid sources without initializing Illusion")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_DITTO);
    } WHEN {
        TURN {}
    } THEN {
        struct BattleInfoIdentity id, empty = {0};
        EXPECT(GetBattleInfoIdentity(1, &id));
        EXPECT(!GetBattleInfoIdentity(MAX_BATTLERS_COUNT, &id));
        EXPECT_EQ(memcmp(&id, &empty, sizeof(id)), 0);
        gBattleStruct->illusion[1] = (struct Illusion){0};
        EXPECT(!GetBattleInfoIdentity(1, &id));
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_NOT_SET);
        struct BattleInfoIdentity cards[MAX_BATTLERS_COUNT];
        EXPECT(!CaptureBattleInfoIdentities(cards));
        for (u32 i = 0; i < MAX_BATTLERS_COUNT; i++)
            EXPECT_EQ(memcmp(&cards[i], &empty, sizeof(empty)), 0);
        gBattleStruct->illusion[1].state = ILLUSION_ON;
        EXPECT(!GetBattleInfoIdentity(1, &id));
        gBattleStruct->illusion[1].mon = GetBattlerMon(0);
        EXPECT(!GetBattleInfoIdentity(1, &id));
        gBattleStruct->illusion[1].state = ILLUSION_OFF;
        gBattleStruct->publicSpecies[1] = SPECIES_NONE;
        EXPECT(!GetBattleInfoIdentity(1, &id));
        EXPECT_EQ(memcmp(&id, &empty, sizeof(id)), 0);
        gBattleStruct->publicSpecies[1] = SPECIES_DITTO;
        gAbsentBattlerFlags |= 2;
        EXPECT(!GetBattleInfoIdentity(1, &id));
        gAbsentBattlerFlags &= ~2;
        opponent->hp = 0;
        EXPECT(!GetBattleInfoIdentity(1, &id));
    }
}

DOUBLE_BATTLE_TEST("Battle Info identity follows a copied ally after it leaves and the copier changes position")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Level(50); Moves(MOVE_TRANSFORM); }
        PLAYER(SPECIES_WOBBUFFET) { Gender(MON_FEMALE); Level(77); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_TRANSFORM, target: playerRight); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { SWITCH(playerRight, 2); MOVE(playerLeft, moveSlot: 0, target: opponentLeft); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); MOVE(playerLeft, moveSlot: 0, target: opponentLeft); }
    } THEN {
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(playerRight->volatiles.transformed);
        EXPECT(CaptureBattleInfoIdentities(ids));
        EXPECT_EQ(ids[0].species, SPECIES_SNORLAX);
        EXPECT_EQ(ids[2].species, SPECIES_WOBBUFFET);
        EXPECT_EQ(ids[2].level, 50);
        EXPECT_EQ(ids[2].gender, MON_GENDERLESS);
        EXPECT_EQ(StringCompare(ids[2].nickname, GetSpeciesName(SPECIES_DITTO)), 0);
        EXPECT(GetMonIconPtr(ids[2].iconSpecies, ids[2].iconVariant) == gSpeciesInfo[SPECIES_WOBBUFFET].iconSpriteFemale);
    }
}

GHOST_BATTLE_TEST("Battle Info denies Ghost commands and hints regardless of species, reveal or additional flags")
{
    enum Species species;
    bool32 scope;
    PARAMETRIZE { species = SPECIES_MAROWAK; scope = FALSE; }
    PARAMETRIZE { species = SPECIES_MAROWAK; scope = TRUE; }
    PARAMETRIZE { species = SPECIES_GASTLY; scope = FALSE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(species);
        if (scope)
            GIVE_PLAYER_ITEM(ITEM_SILPH_SCOPE, 1);
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        EXPECT(HasAnyBattleFlags(BATTLE_TYPE_GHOST));
        EXPECT_EQ(IsGhostBattleWithoutScope(), !scope);
        EXPECT(!CanOpenBattleInfo());
        EXPECT_EQ(gBattleStruct->battleStatusHintSpriteId, MAX_SPRITES);
        TryToAddBattleStatusHint();
        EXPECT_EQ(gBattleStruct->battleStatusHintSpriteId, MAX_SPRITES);
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER;
        EXPECT(!CanOpenBattleInfo());
        TryToAddBattleStatusHint();
        EXPECT_EQ(gBattleStruct->battleStatusHintSpriteId, MAX_SPRITES);
        gBattleTypeFlags = flags;
    }
}

SINGLE_BATTLE_TEST("Battle Info command and hint retain the configured button and L=A policy")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        u8 mode = gSaveBlock2Ptr->optionsButtonMode;
        gSaveBlock2Ptr->optionsButtonMode = OPTIONS_BUTTON_MODE_L_EQUALS_A;
        EXPECT_EQ(CanOpenBattleInfo(), B_INFO_ENABLED && B_BATTLE_INFO_BUTTON != L_BUTTON);
        TryToAddBattleStatusHint();
        EXPECT_EQ(gBattleStruct->battleStatusHintSpriteId < MAX_SPRITES, CanOpenBattleInfo());
        gSaveBlock2Ptr->optionsButtonMode = OPTIONS_BUTTON_MODE_NORMAL;
        EXPECT_EQ(CanOpenBattleInfo(), B_INFO_ENABLED);
        TryToAddBattleStatusHint();
        EXPECT_EQ(gBattleStruct->battleStatusHintSpriteId < MAX_SPRITES, CanOpenBattleInfo());
        gSaveBlock2Ptr->optionsButtonMode = mode;
    }
}

static void PrintExpectedEstimateLine(s32 left, s32 width, u32 y, u32 font, const u8 *text)
{
    static const u8 colors[] = { B_INFO_TEXT_COLOR_TRANSPARENT, B_INFO_TEXT_COLOR_WHITE, B_INFO_TEXT_COLOR_DARK_GRAY };
    s32 pixels = GetStringWidth(font, text, 0);
    EXPECT_LE(pixels, width);
    AddTextPrinterParameterized4(WIN_ROW_ENEMY, font, left + (width - pixels) / 2, y, 0, 0, colors, TEXT_SKIP_DRAW, text);
}

// Check every byte of the row, including blank panels and guard tiles.
// The expected strings are independent of the production endpoint math.
static void ExpectEstimateRowOnBuffer(u8 *actual, const struct BattleInfoIdentity *ids, const u8 *first, const u8 *second)
{
    struct Window saved = gWindows[WIN_ROW_ENEMY];
    const struct FontInfo *fonts = gFonts;
    bool8 disabled = gDisableTextPrinters;
    u8 *expected = EstimateRow();
    SetDefaultFontsPointer();
    gWindows[WIN_ROW_ENEMY] = (struct Window){ .window = { .width = 32, .height = 7 }, .tileData = actual + 32 };
    FillWindowPixelBuffer(WIN_ROW_ENEMY, 0);
    bool32 doubles = gBattlersCount == 4;
    for (u32 i = 0; i < (doubles ? 2 : 1); i++)
    {
        enum BattlerId battler = doubles && i == 0 ? B_BATTLER_3 : B_BATTLER_1;
        struct BattleInfoAppearance face;
        bool32 visible = GetBattleInfoEstimateAppearance(battler, ids, &face);
        EXPECT_EQ(visible, (i == 0 ? first : second) != NULL);
        if (visible)
            DrawBattleInfoEstimate(battler, doubles ? (i ? 112 : 48) : 88, &face);
    }
    gWindows[WIN_ROW_ENEMY].tileData = expected + 32;
    FillWindowPixelBuffer(WIN_ROW_ENEMY, 0);
    for (u32 i = 0; i < (doubles ? 2 : 1); i++)
    {
        const u8 *range = i ? second : first;
        if (range == NULL)
            continue;
        s32 left = doubles ? (i ? 182 : 2) : 42;
        u8 level[BATTLE_INFO_LEVEL_TEXT_SIZE];
        FormatBattleInfoLevel(level, ids[doubles && !i ? 3 : 1].level);
        PrintExpectedEstimateLine(left, 38, 3, FONT_SMALL_NARROW, COMPOUND_STRING("Est Spe"));
        PrintExpectedEstimateLine(left, 38, 15, FONT_SMALL_NARROWER, range);
        PrintExpectedEstimateLine(left, 38, 27, FONT_SMALL_NARROWER, level);
    }
    ExpectOverviewInk(B_BATTLER_1, 0, 182, TRUE, !!(gFieldStatuses & STATUS_FIELD_TRICK_ROOM));
    gWindows[WIN_ROW_ENEMY] = saved;
    gFonts = fonts;
    gDisableTextPrinters = disabled;
    EXPECT_EQ(memcmp(actual, expected, ESTIMATE_ROW_BYTES + 64), 0);
    Free(expected);
}

static void ExpectEstimateRow(const struct BattleInfoIdentity *ids, const u8 *first, const u8 *second)
{
    u8 *actual = EstimateRow();
    ExpectEstimateRowOnBuffer(actual, ids, first, second);
    Free(actual);
}

SINGLE_BATTLE_TEST("Battle Info live estimates match genuine, disguised, transformed and Imposter presentations")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_ROUGH_SKIN; }
    PARAMETRIZE { ability = ABILITY_ILLUSION; }
    PARAMETRIZE { ability = ABILITY_LIMBER; }
    PARAMETRIZE { ability = ABILITY_IMPOSTER; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Level(77); Moves(MOVE_CELEBRATE); }
        OPPONENT(ability == ABILITY_ROUGH_SKIN ? SPECIES_GARCHOMP : ability == ABILITY_ILLUSION ? SPECIES_ZOROARK : SPECIES_DITTO) {
            Level(50); Ability(ability); Moves(MOVE_CELEBRATE, MOVE_TRANSFORM);
        }
        OPPONENT(SPECIES_GARCHOMP) { Level(77); }
    } WHEN {
        if (ability == ABILITY_LIMBER)
            TURN { MOVE(opponent, MOVE_TRANSFORM); MOVE(player, MOVE_CELEBRATE); }
        else
            TURN { MOVE(opponent, moveSlot: 0); MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        EXPECT(IsTrainerBattle());
        EXPECT_EQ(gBattleStruct->illusion[1].state == ILLUSION_ON, ability == ABILITY_ILLUSION);
        EXPECT_EQ((bool32)opponent->volatiles.transformed, ability == ABILITY_LIMBER || ability == ABILITY_IMPOSTER);
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, 0, SPECIES_NONE, 0);
        ExpectProjection(ids, 1, SPECIES_GARCHOMP, 50);
        ExpectEstimateRow(ids, COMPOUND_STRING("96-169"), NULL);
        struct BattleInfoEstimateInput input = { .stage = DEFAULT_STAT_STAGE };
        EXPECT(GetBattleInfoEstimateAppearance(1, ids, &input.appearance));
        ExpectRange(input, COMPOUND_STRING("96-169"));
        struct Pokemon *mon = GetBattlerMon(1);
        u32 iv = 31, ev = 252, nature = NATURE_TIMID, trained = TRUE;
        SetMonData(mon, MON_DATA_SPEED_IV, &iv);
        SetMonData(mon, MON_DATA_SPEED_EV, &ev);
        SetMonData(mon, MON_DATA_HIDDEN_NATURE, &nature);
        SetMonData(mon, MON_DATA_HYPER_TRAINED_SPEED, &trained);
        if (ability == ABILITY_ILLUSION)
            gBattleStruct->illusion[1].mon->level = 9;
        opponent->types[0] = TYPE_NORMAL;
        gBattleHistory->abilities[1] = ABILITY_SWIFT_SWIM;
        gBattleHistory->heldItems[1] = ITEM_IRON_BALL;
        gBattleStruct->itemLost[B_TRAINER_OPPONENT_A][0].originalItem = ITEM_CHOICE_SCARF;
        const enum Ability hidden[] = { ABILITY_SWIFT_SWIM, ABILITY_QUICK_FEET, ABILITY_PROTOSYNTHESIS, ABILITY_QUARK_DRIVE,
                                        ABILITY_ZERO_TO_HERO, ABILITY_ICE_FACE, ABILITY_ZEN_MODE, ABILITY_RAGE_MODE };
        for (u32 i = 0; i < ARRAY_COUNT(hidden); i++)
        {
            opponent->speed = i & 1 ? 65535 : 1;
            opponent->item = i & 1 ? ITEM_IRON_BALL : ITEM_CHOICE_SCARF;
            opponent->ability = hidden[i];
            gBattleStruct->battlerState[1].virtualMode = i & 1 ? VIRTUAL_ZEN : VIRTUAL_RAGE;
            EXPECT(CaptureBattleInfoIdentities(ids));
            ExpectProjection(ids, 1, SPECIES_GARCHOMP, 50);
            ExpectEstimateRow(ids, COMPOUND_STRING("96-169"), NULL);
        }
        gBattleTypeFlags = flags;
    }
}

SINGLE_BATTLE_TEST("Battle Info live estimates apply visible modifiers in order and ignore Speed Swap and Trick Room")
{
    u32 gen;
    PARAMETRIZE { gen = GEN_6; }
    PARAMETRIZE { gen = GEN_7; }
    GIVEN {
        WITH_CONFIG(B_PARALYSIS_SPEED, gen);
        PLAYER(SPECIES_SHUCKLE) { Speed(10); }
        OPPONENT(SPECIES_GARCHOMP) { Level(50); Speed(120); }
    } WHEN {
        TURN { MOVE(player, MOVE_SPEED_SWAP); }
    } THEN {
        EXPECT_EQ(opponent->speed, 10);
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, 1, SPECIES_GARCHOMP, 50);
        ExpectEstimateRow(ids, COMPOUND_STRING("96-169"), NULL);
        opponent->statStages[STAT_SPEED]++;
        ExpectEstimateRow(ids, COMPOUND_STRING("144-253"), NULL);
        gSideStatuses[B_SIDE_OPPONENT] |= SIDE_STATUS_TAILWIND;
        ExpectEstimateRow(ids, COMPOUND_STRING("288-506"), NULL);
        opponent->status1 = STATUS1_PARALYSIS;
        ExpectEstimateRow(ids, gen == GEN_7 ? COMPOUND_STRING("144-253") : COMPOUND_STRING("72-126"), NULL);
        gSideStatuses[B_SIDE_OPPONENT] |= SIDE_STATUS_SWAMP;
        ExpectEstimateRow(ids, gen == GEN_7 ? COMPOUND_STRING("36-63") : COMPOUND_STRING("18-31"), NULL);
        opponent->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE - 1;
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
        ExpectEstimateRow(ids, gen == GEN_7 ? COMPOUND_STRING("16-28") : COMPOUND_STRING("8-14"), NULL);
        gBattleTypeFlags = flags;
    }
}

DOUBLE_BATTLE_TEST("Battle Info live estimates retain the disguise and separate donor across reshow, exchange and reveal")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_CELEBRATE; }
    PARAMETRIZE { move = MOVE_ALLY_SWITCH; }
    PARAMETRIZE { move = MOVE_SCRATCH; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Level(50); Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_SNORLAX);
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Level(77); Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { SWITCH(opponentRight, 2); MOVE(playerLeft, MOVE_RAIN_DANCE); }
        if (move == MOVE_SCRATCH)
            TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentLeft); }
        else
            TURN { MOVE(opponentLeft, move); }
    } THEN {
        u32 flags = gBattleTypeFlags;
        enum BattlerId holder = move == MOVE_ALLY_SWITCH ? B_BATTLER_3 : B_BATTLER_1;
        enum BattlerId donor = holder ^ BIT_FLANK;
        EXPECT_EQ(gBattleMons[holder].species, SPECIES_ZOROARK);
        EXPECT_EQ(gBattleMons[donor].species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(gBattleStruct->illusion[holder].state, move == MOVE_SCRATCH ? ILLUSION_OFF : ILLUSION_ON);
        for (u32 i = 0; i < 2; i++)
        {
            UseLocalEstimateFlags();
            struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
            EXPECT(CaptureBattleInfoIdentities(ids));
            ExpectProjection(ids, holder, move == MOVE_SCRATCH ? SPECIES_ZOROARK : SPECIES_CASTFORM_NORMAL, 50);
            ExpectProjection(ids, donor, SPECIES_CASTFORM_RAINY, 77);
            const u8 *normal = move == MOVE_SCRATCH ? COMPOUND_STRING("99-172") : COMPOUND_STRING("67-134");
            const u8 *rain = COMPOUND_STRING("100-203");
            ExpectEstimateRow(ids, holder == 3 ? normal : rain, holder == 3 ? rain : normal);
            gBattleTypeFlags = flags;
            if (i == 0)
            {
                RestoreBattlerSpriteGfx(holder);
                RestoreBattlerSpriteGfx(donor);
            }
        }
    }
}

WILD_BATTLE_TEST("Battle Info live wild single estimates reject special categories and preserve battle state")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_INFILTRATOR; }
    PARAMETRIZE { ability = ABILITY_SPEED_BOOST; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_NINJASK) { Level(33); Ability(ability); }
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        EXPECT(!IsTrainerBattle());
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        struct Pokemon party = *GetBattlerMon(1);
        struct BattlePokemon live = *opponent;
        struct BattleSpriteInfo sprite = gBattleSpritesDataPtr->battlerData[1];
        struct BattleHistory history = *gBattleHistory;
        struct BattleStruct *before = Alloc(sizeof(*before));
        EXPECT(before != NULL);
        memcpy(before, gBattleStruct, sizeof(*before));
        gPotentialItemEffectBattler = B_BATTLER_3;
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, 1, SPECIES_NINJASK, 33);
        EXPECT_EQ(opponent->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + (ability == ABILITY_SPEED_BOOST));
        ExpectEstimateRow(ids, ability == ABILITY_SPEED_BOOST ? COMPOUND_STRING("148-232") : COMPOUND_STRING("99-155"), NULL);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_3);
        EXPECT_EQ(memcmp(before, gBattleStruct, sizeof(*before)), 0);
        EXPECT_EQ(memcmp(&party, GetBattlerMon(1), sizeof(party)), 0);
        EXPECT_EQ(memcmp(&live, opponent, sizeof(live)), 0);
        EXPECT_EQ(memcmp(&sprite, &gBattleSpritesDataPtr->battlerData[1], sizeof(sprite)), 0);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        Free(before);
        for (u32 bit = 0; bit < 32; bit++)
        {
            u32 special = 1u << bit;
            if (special & (BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER | BATTLE_TYPE_IS_MASTER))
                continue;
            gBattleTypeFlags = BATTLE_TYPE_TRAINER | special;
            opponent->speed = bit & 1 ? 1 : 65535;
            ExpectProjection(ids, 1, SPECIES_NONE, 0);
            ExpectEstimateRow(ids, NULL, NULL);
        }
        gBattleTypeFlags = 0;
        gBattleScripting.monCaught = TRUE;
        ExpectEstimateRow(ids, NULL, NULL);
        gBattleScripting.monCaught = FALSE;
        gBattleTypeFlags = flags;
    }
}

AI_DOUBLE_BATTLE_TEST("Battle Info live double estimates use both opposing panels in trainer and wild introductions")
{
    bool32 wild;
    PARAMETRIZE { wild = FALSE; }
    PARAMETRIZE { wild = TRUE; }
    GIVEN {
        // The runner has no wild doubles macro. Select wild before the intro.
        if (wild)
            gBattleTestRunnerState->data.recordedBattle.battleFlags &= ~BATTLE_TYPE_TRAINER;
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_REGIELEKI) { Level(100); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SHUCKLE) { Level(1); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        EXPECT_EQ(IsWildDoubleBattle(), wild);
        UseLocalEstimateFlags();
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, 1, SPECIES_REGIELEKI, 100);
        ExpectProjection(ids, 3, SPECIES_SHUCKLE, 1);
        u8 *row = EstimateRow();
        ExpectEstimateRowOnBuffer(row, ids, COMPOUND_STRING("4-6"), COMPOUND_STRING("364-548"));
        opponentLeft->statStages[STAT_SPEED] = MAX_STAT_STAGE;
        gSideStatuses[B_SIDE_OPPONENT] |= SIDE_STATUS_TAILWIND;
        ExpectEstimateRowOnBuffer(row, ids, COMPOUND_STRING("8-12"), COMPOUND_STRING("2912-4384"));
        opponentLeft->statStages[STAT_SPEED] = DEFAULT_STAT_STAGE;
        gSideStatuses[B_SIDE_OPPONENT] &= ~SIDE_STATUS_TAILWIND;
        gAbsentBattlerFlags |= 1 << 3;
        ExpectEstimateRowOnBuffer(row, ids, NULL, COMPOUND_STRING("364-548"));
        gAbsentBattlerFlags &= ~(1 << 3);
        opponentLeft->hp = 0;
        ExpectEstimateRowOnBuffer(row, ids, COMPOUND_STRING("4-6"), NULL);
        opponentRight->hp = 0;
        ExpectEstimateRowOnBuffer(row, ids, NULL, NULL);
        Free(row);
        gBattleTypeFlags = flags;
    }
}

SINGLE_BATTLE_TEST("Battle Info live estimates keep the copier level through source departure, Max and expiration")
{
    bool32 imposter, expire;
    PARAMETRIZE { imposter = FALSE; expire = FALSE; }
    PARAMETRIZE { imposter = FALSE; expire = TRUE; }
    PARAMETRIZE { imposter = TRUE; expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW) { Level(77); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Level(50); Moves(MOVE_TRANSFORM); }
    } WHEN {
        if (!imposter)
            TURN { MOVE(opponent, MOVE_TRANSFORM); MOVE(player, MOVE_CELEBRATE); }
        TURN { SWITCH(player, 1); MOVE(opponent, moveSlot: 0, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(opponent, moveSlot: 0); }
            TURN { MOVE(opponent, moveSlot: 0); }
        }
    } THEN {
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        EXPECT_EQ(player->species, SPECIES_SNORLAX);
        EXPECT(opponent->volatiles.transformed);
        EXPECT_EQ(GetActiveGimmick(1) == GIMMICK_DYNAMAX, !expire);
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, 1, SPECIES_MEW, 50);
        ExpectEstimateRow(ids, COMPOUND_STRING("94-167"), NULL);
        gBattleTypeFlags = flags;
    }
}

SINGLE_BATTLE_TEST("Battle Info live estimates follow failed repeat Transform, replacement and true reentry")
{
    u32 switches;
    PARAMETRIZE { switches = 0; }
    PARAMETRIZE { switches = 1; }
    PARAMETRIZE { switches = 2; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Level(77); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Level(50); }
        OPPONENT(SPECIES_SNORLAX) { Level(50); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRANSFORM); MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(opponent, moveSlot: 0); MOVE(player, MOVE_CELEBRATE); }
        if (switches >= 1)
            TURN { SWITCH(opponent, 1); MOVE(player, MOVE_CELEBRATE); }
        if (switches == 2)
            TURN { SWITCH(opponent, 0); MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        EXPECT_EQ(!!opponent->volatiles.transformed, switches == 0);
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, 1, switches == 0 ? SPECIES_GARCHOMP : switches == 1 ? SPECIES_SNORLAX : SPECIES_DITTO, 50);
        ExpectEstimateRow(ids, switches == 0 ? COMPOUND_STRING("96-169") : switches == 1 ? COMPOUND_STRING("31-90") : COMPOUND_STRING("47-110"), NULL);
        gBattleTypeFlags = flags;
    }
}

DOUBLE_BATTLE_TEST("Battle Info live estimates keep an ally's copied native form after its weather changes")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_LIMBER); Level(50); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); Level(77); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(opponentLeft, MOVE_TRANSFORM, target: opponentRight); }
        TURN { MOVE(playerLeft, MOVE_SUNNY_DAY); MOVE(opponentLeft, moveSlot: 0, target: playerLeft); }
    } THEN {
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        EXPECT(opponentLeft->volatiles.transformed);
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, 1, SPECIES_CASTFORM_RAINY, 50);
        ExpectProjection(ids, 3, SPECIES_CASTFORM_SUNNY, 77);
        ExpectEstimateRow(ids, COMPOUND_STRING("100-203"), COMPOUND_STRING("67-134"));
        gBattleTypeFlags = flags;
    }
}

SINGLE_BATTLE_TEST("Battle Info live estimates follow a native Ice Face break but ignore universal stat changes")
{
    enum Species species;
    PARAMETRIZE { species = SPECIES_EISCUE_ICE; }
    PARAMETRIZE { species = SPECIES_GARCHOMP; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(species) { Level(50); Ability(ABILITY_ICE_FACE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); }
    } THEN {
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        bool32 native = species == SPECIES_EISCUE_ICE;
        ExpectProjection(ids, 1, native ? SPECIES_EISCUE_NOICE : SPECIES_GARCHOMP, 50);
        ExpectEstimateRow(ids, native ? COMPOUND_STRING("121-200") : COMPOUND_STRING("96-169"), NULL);
        gBattleTypeFlags = flags;
    }
}

SINGLE_BATTLE_TEST("Battle Info live estimates follow the replacement and revived opponent on reentry")
{
    bool32 reenter;
    PARAMETRIZE { reenter = FALSE; }
    PARAMETRIZE { reenter = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP) { HP(1); Level(50); }
        OPPONENT(SPECIES_PAWMOT) { Level(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH); SEND_OUT(opponent, 1); }
        TURN { MOVE(opponent, MOVE_REVIVAL_BLESSING, partyIndex: 0); }
        if (reenter)
            TURN { SWITCH(opponent, 0); MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        u32 flags = gBattleTypeFlags;
        UseLocalEstimateFlags();
        struct BattleInfoIdentity ids[MAX_BATTLERS_COUNT];
        EXPECT(CaptureBattleInfoIdentities(ids));
        ExpectProjection(ids, 1, reenter ? SPECIES_GARCHOMP : SPECIES_PAWMOT, 50);
        ExpectEstimateRow(ids, reenter ? COMPOUND_STRING("96-169") : COMPOUND_STRING("99-172"), NULL);
        gBattleTypeFlags = flags;
    }
}

// Reference the four cells independently of production slot selection.
// '-' locked, '+' unspent, 'x' spent. NULL expects a completely blank row.
static void ExpectResourceRow(u8 *actual, const char *states)
{
    static const u8 colors[] = { B_INFO_TEXT_COLOR_TRANSPARENT, B_INFO_TEXT_COLOR_WHITE, B_INFO_TEXT_COLOR_DARK_GRAY };
    static const u8 check[] = {0, 2, 6, 12, 88, 112, 32, 0};
    static const u8 cross[] = {0, 66, 102, 60, 60, 102, 66, 0};
    const u8 *labels[] = { COMPOUND_STRING("Mega"), COMPOUND_STRING("Z"), COMPOUND_STRING("Max"), COMPOUND_STRING("Tera") };
    struct Window saved = gWindows[WIN_LABEL_BOTTOM];
    const struct FontInfo *fonts = gFonts;
    bool8 disabled = gDisableTextPrinters;
    u8 *expected = EstimateRow();
    SetDefaultFontsPointer();
    gWindows[WIN_LABEL_BOTTOM] = (struct Window){ .window = { .width = 32, .height = 3 }, .tileData = actual + 32 };
    DrawBattleInfoLabelStrip(WIN_LABEL_BOTTOM, NULL, NULL);
    bool32 compact = !!(gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER);
    u32 offset = gBattlersCount == 4 ? 8 : 0;
    const u8 starts[] = {29 - offset, 65 - offset, 160 - offset, 191 - offset};
    const u8 marks[] = {51 - offset, 72 - offset, 177 - offset, 212 - offset};
    const u8 splitStarts[] = {0, 34, 0, 22};
    const u8 splitMarks[] = {17, 39, 13, 39};
    const u8 *start = compact ? splitStarts : starts;
    const u8 *mark = compact ? splitMarks : marks;
    u32 font = compact ? FONT_SMALL_NARROWER : FONT_SMALL_NARROW;
    u32 ink = 0;
    for (u32 y = 0; y < 24; y++)
    {
        for (u32 x = 0; x < 256; x++)
        {
            u32 tile = y / 8 * 32 + x / 8;
            u8 pair = actual[32 + tile * 32 + y % 8 * 4 + x % 8 / 2];
            if (((pair >> (4 * (x % 2))) & 15) == 0)
                continue;
            u32 cell = compact ? (y >= 14 ? 2 + (x >= 22) : (x >= 34))
                               : (x >= start[3] ? 3 : x >= start[2] ? 2 : x >= start[1] ? 1 : 0);
            u32 origin = compact ? (cell < 2 ? 4 : 14) : 8;
            EXPECT_GE(y, origin);
            EXPECT_LT(y, origin + (cell == 0 && x < mark[cell] ? 9 : 8));
            EXPECT(x >= start[cell] && x < mark[cell] + 8);
            if (compact)
                EXPECT_LT(x, 47);
            ink |= 1u << (cell * 2 + (x >= mark[cell]));
        }
    }
    EXPECT_EQ(ink, states ? 0xFF : 0);
    gWindows[WIN_LABEL_BOTTOM].tileData = expected + 32;
    FillWindowPixelBuffer(WIN_LABEL_BOTTOM, 0);
    for (u32 i = 0; states && i < 4; i++)
    {
        u32 left = mark[i];
        u32 top = compact ? (i < 2 ? 4 : 14) : 8;
        EXPECT_LT(start[i] + GetStringWidth(font, labels[i], 0), left);
        AddTextPrinterParameterized4(WIN_LABEL_BOTTOM, font, start[i], top - 4,
                                     0, 0, colors, TEXT_SKIP_DRAW, labels[i]);
        if (states[i] == '-')
        {
            FillWindowPixelRect(WIN_LABEL_BOTTOM, 3, left + 1, top + 3, 6, 2);
            continue;
        }
        const u8 *mask = states[i] == '+' ? check : cross;
        for (u32 pass = 0; pass < 2; pass++)
        {
            for (u32 y = 1; y < 7; y++)
            {
                for (u32 x = 1; x < 7; x++)
                {
                    if (!(mask[y] & (128 >> x)))
                        continue;
                    if (pass)
                        FillWindowPixelRect(WIN_LABEL_BOTTOM, states[i] == '+' ? 9 : 11, left + x, top + y, 1, 1);
                    else
                    {
                        FillWindowPixelRect(WIN_LABEL_BOTTOM, 4, left + x - 1, top + y, 3, 1);
                        FillWindowPixelRect(WIN_LABEL_BOTTOM, 4, left + x, top + y - 1, 1, 3);
                    }
                }
            }
        }
    }
    gWindows[WIN_LABEL_BOTTOM] = saved;
    gFonts = fonts;
    gDisableTextPrinters = disabled;
    EXPECT_EQ(memcmp(actual, expected, ESTIMATE_ROW_BYTES + 64), 0);
    Free(expected);
}

// Substitute a local pocket descriptor only. No save inventory is populated.
static void UseResourcePocket(struct ItemSlot *slots, u32 count)
{
    static const enum Item keys[] = { ITEM_MEGA_RING, ITEM_Z_POWER_RING, ITEM_DYNAMAX_BAND, ITEM_TERA_ORB };
    struct BagPocket *pocket = &gBagPockets[POCKET_KEY_ITEMS];
    *pocket = (struct BagPocket){ .itemSlots = slots, .capacity = count, .id = POCKET_KEY_ITEMS };
    for (u32 i = 0; i < count; i++)
        BagPocket_SetSlotItemIdAndCount(pocket, i, keys[i], 1);
}

WILD_BATTLE_TEST("Battle Info resources reflect key unlocks independently of activation gates and reject uncertain ownership")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        u8 controller = gBattlerBattleController[0];
        struct BagPocket saved = gBagPockets[POCKET_KEY_ITEMS];
        struct ItemSlot slots[4];
        u8 *row = EstimateRow();
        UseLocalEstimateFlags();
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        const char *states[] = { "----", "+---", "++--", "+++-", "++++" };
        for (u32 i = 0; i <= 4; i++)
        {
            UseResourcePocket(slots, i);
            ExpectResourceRow(row, states[i]);
        }
        if (!B_FLAG_TERA_ORB_CHARGED && !B_FLAG_TERA_ORB_NO_COST && !B_TERA_ORB_ALWAYS_CHARGED)
            EXPECT(!IsTeraOrbCharged());
        SetGimmickAsActivated(1, GIMMICK_TERA);
        ExpectResourceRow(row, "++++");
        u32 local = gBattleTypeFlags;
        const u32 special[] = { BATTLE_TYPE_LINK, BATTLE_TYPE_MULTI, BATTLE_TYPE_RECORDED, BATTLE_TYPE_GHOST,
                                BATTLE_TYPE_BATTLE_TOWER, BATTLE_TYPE_SAFARI, BATTLE_TYPE_RAID };
        for (u32 i = 0; i < ARRAY_COUNT(special); i++)
        {
            gBattleTypeFlags = local | special[i];
            ExpectResourceRow(row, NULL);
        }
        gBattleTypeFlags = local;
        gBattlerBattleController[0] = BATTLE_CONTROLLER_RECORDED_PLAYER;
        ExpectResourceRow(row, NULL);
        gBattlerBattleController[0] = controller;
        gBattleTypeFlags = flags;
        gBagPockets[POCKET_KEY_ITEMS] = saved;
        Free(row);
    }
}

DOUBLE_BATTLE_TEST("Battle Info resources ignore pending and cancelled choices and survive empty allied slots")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        u8 first = gBattlerBattleController[0], second = gBattlerBattleController[2];
        struct BagPocket saved = gBagPockets[POCKET_KEY_ITEMS];
        struct ItemSlot slots[4], inventory[4];
        UseResourcePocket(slots, 4);
        memcpy(inventory, slots, sizeof(slots));
        UseLocalEstimateFlags();
        gBattlerBattleController[0] = gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER;
        u8 *row = EstimateRow();
        struct BattleGimmickData *g = &gBattleStruct->gimmick;
        g->usableGimmick[0] = GIMMICK_DYNAMAX;
        g->playerSelect = TRUE;
        g->toActivate = 1;
        EXPECT(HasTrainerUsedGimmick(2, GIMMICK_DYNAMAX));
        struct BattleStruct *before = Alloc(sizeof(*before));
        EXPECT(before != NULL);
        memcpy(before, gBattleStruct, sizeof(*before));
        struct BattlePokemon live = *playerLeft;
        struct Pokemon party = *GetBattlerMon(0);
        struct BattleHistory history = *gBattleHistory;
        u32 attribution = gPotentialItemEffectBattler;
        ExpectResourceRow(row, "++++");
        EXPECT_EQ(memcmp(inventory, slots, sizeof(slots)), 0);
        EXPECT_EQ(memcmp(before, gBattleStruct, sizeof(*before)), 0);
        EXPECT_EQ(memcmp(&live, playerLeft, sizeof(live)), 0);
        EXPECT_EQ(memcmp(&party, GetBattlerMon(0), sizeof(party)), 0);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(gPotentialItemEffectBattler, attribution);
        Free(before);
        g->playerSelect = FALSE;
        g->toActivate = 0;
        EXPECT(!HasTrainerUsedGimmick(2, GIMMICK_DYNAMAX));
        g->activeGimmick[B_TRAINER_PLAYER][0] = GIMMICK_TERA;
        ExpectResourceRow(row, "++++");
        SetGimmickAsActivated(2, GIMMICK_Z_MOVE);
        ExpectResourceRow(row, "+x++");
        // A single surviving local commitment still counts for the trainer.
        g->activated[2][GIMMICK_Z_MOVE] = FALSE;
        ExpectResourceRow(row, "+x++");
        u8 absent = gAbsentBattlerFlags;
        gAbsentBattlerFlags |= 1;
        u16 hp = playerRight->hp;
        playerRight->hp = 0;
        ExpectResourceRow(row, "+x++");
        playerRight->hp = hp;
        gAbsentBattlerFlags = absent;
        gBattleTypeFlags = flags;
        gBattlerBattleController[0] = first;
        gBattlerBattleController[2] = second;
        gBagPockets[POCKET_KEY_ITEMS] = saved;
        Free(row);
    }
}

DOUBLE_BATTLE_TEST("Battle Info resources share only committed Max with an in-game partner")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        u8 first = gBattlerBattleController[0], second = gBattlerBattleController[2];
        struct BagPocket saved = gBagPockets[POCKET_KEY_ITEMS];
        struct ItemSlot slots[4];
        UseResourcePocket(slots, 4);
        u8 *row = EstimateRow();
        UseLocalEstimateFlags();
        gBattleTypeFlags |= BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER_PARTNER;
        SetGimmickAsActivated(2, GIMMICK_MEGA);
        SetGimmickAsActivated(2, GIMMICK_Z_MOVE);
        SetGimmickAsActivated(2, GIMMICK_TERA);
        gBattleStruct->gimmick.usableGimmick[2] = GIMMICK_DYNAMAX;
        gBattleStruct->gimmick.toActivate = 1 << 2;
        EXPECT(HasTrainerUsedGimmick(0, GIMMICK_DYNAMAX));
        ExpectResourceRow(row, "++++");
        SetGimmickAsActivated(2, GIMMICK_DYNAMAX);
        EXPECT(gBattleStruct->gimmick.activated[0][GIMMICK_DYNAMAX]);
        ExpectResourceRow(row, "++x+");
        gBattlerBattleController[2] = BATTLE_CONTROLLER_LINK_PARTNER;
        ExpectResourceRow(row, NULL);
        gBattleTypeFlags = flags;
        gBattlerBattleController[0] = first;
        gBattlerBattleController[2] = second;
        gBagPockets[POCKET_KEY_ITEMS] = saved;
        Free(row);
    }
}

SINGLE_BATTLE_TEST("Battle Info resources retain independent commitments after switching, fainting or Max expiration")
{
    enum Gimmick use;
    PARAMETRIZE { use = GIMMICK_MEGA; }
    PARAMETRIZE { use = GIMMICK_Z_MOVE; }
    PARAMETRIZE { use = GIMMICK_DYNAMAX; }
    PARAMETRIZE { use = GIMMICK_TERA; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            if (use == GIMMICK_MEGA)
                Item(ITEM_CHARIZARDITE_X);
            if (use == GIMMICK_Z_MOVE)
                Item(ITEM_NORMALIUM_Z);
            if (use == GIMMICK_TERA)
                HP(1);
        }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (use == GIMMICK_Z_MOVE) {
            TURN { MOVE(player, MOVE_QUICK_ATTACK, gimmick: GIMMICK_Z_MOVE); }
        } else {
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: use); }
        }
        if (use == GIMMICK_MEGA) {
            TURN { SWITCH(player, 1); }
        } else if (use == GIMMICK_DYNAMAX) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        } else if (use == GIMMICK_TERA) {
            TURN { MOVE(opponent, MOVE_SCRATCH); SEND_OUT(player, 1); }
        }
    } THEN {
        EXPECT(gBattleStruct->gimmick.activated[0][use]);
        if (use == GIMMICK_DYNAMAX)
            EXPECT_NE(GetActiveGimmick(0), GIMMICK_DYNAMAX);
        if (use == GIMMICK_MEGA || use == GIMMICK_TERA)
            EXPECT_EQ(player->species, SPECIES_SNORLAX);
        u32 flags = gBattleTypeFlags;
        u8 controller = gBattlerBattleController[0];
        struct BagPocket saved = gBagPockets[POCKET_KEY_ITEMS];
        struct ItemSlot slots[4];
        UseResourcePocket(slots, 4);
        u8 *row = EstimateRow();
        UseLocalEstimateFlags();
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        ExpectResourceRow(row, use == GIMMICK_MEGA ? "x+++" : use == GIMMICK_Z_MOVE ? "+x++"
                             : use == GIMMICK_DYNAMAX ? "++x+" : "+++x");
        gBattlerBattleController[0] = controller;
        gBattleTypeFlags = flags;
        gBagPockets[POCKET_KEY_ITEMS] = saved;
        Free(row);
    }
}

static void ExpectStripText(u32 window, const u8 *text, u32 center, u32 font, u32 y)
{
    static const u8 colors[] = { B_INFO_TEXT_COLOR_TRANSPARENT, B_INFO_TEXT_COLOR_WHITE, B_INFO_TEXT_COLOR_DARK_GRAY };
    u32 width = GetStringWidth(font, text, 0);
    AddTextPrinterParameterized4(window, font, center - (width + 1) / 2, y, 0, 0, colors, TEXT_SKIP_DRAW, text);
}

// Reuse dirty buffers across the same composition boundary as fresh entry and detail return.
static void ExpectStrip(u8 *actual, u32 window, const u8 *left, const u8 *right)
{
    struct Window saved = gWindows[window];
    const struct FontInfo *fonts = gFonts;
    bool8 disabled = gDisableTextPrinters;
    u8 *expected = EstimateRow();
    SetDefaultFontsPointer();
    gWindows[window] = (struct Window){ .window = { .width = 32, .height = 3 }, .tileData = actual + 32 };
    DrawBattleInfoLabelStrip(window, left, right);
    gWindows[window].tileData = expected + 32;
    FillWindowPixelBuffer(window, 0);
    if (left)
        ExpectStripText(window, left, right ? 80 : (gBattlersCount == 4 ? 112 : 120), FONT_SMALL, 4);
    if (right)
        ExpectStripText(window, right, 144, FONT_SMALL, 4);
    if (window == WIN_LABEL_TOP && (gFieldStatuses & STATUS_FIELD_TRICK_ROOM))
        ExpectStripText(window, COMPOUND_STRING("TRICK ROOM"), 209, FONT_SMALL_NARROW, 6);
    if (window == WIN_LABEL_BOTTOM)
        DrawBattleInfoResources(); // Independently checked against literal masks in ExpectResourceRow.
    EXPECT_EQ(memcmp(actual, expected, ESTIMATE_ROW_BYTES + 64), 0);
    gWindows[window] = saved;
    gFonts = fonts;
    gDisableTextPrinters = disabled;
    Free(expected);
}

SINGLE_BATTLE_TEST("Battle Info single strips retain maximum names and clear Trick Room even without a wild label")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        u8 controller = gBattlerBattleController[0];
        u8 *row = EstimateRow();
        gBattleTypeFlags = BATTLE_TYPE_TRAINER;
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
        ExpectStrip(row, WIN_LABEL_TOP, COMPOUND_STRING("WWWWWWWWWW"), NULL);
        ExpectStrip(row, WIN_LABEL_BOTTOM, COMPOUND_STRING("WWWWWWW"), NULL);
        gBattleTypeFlags = 0;
        ExpectStrip(row, WIN_LABEL_TOP, NULL, NULL);
        gFieldStatuses &= ~STATUS_FIELD_TRICK_ROOM;
        ExpectStrip(row, WIN_LABEL_TOP, NULL, NULL);
        ExpectStrip(row, WIN_LABEL_BOTTOM, COMPOUND_STRING("WWWWWWW"), NULL);
        gBattlerBattleController[0] = controller;
        gBattleTypeFlags = flags;
        Free(row);
    }
}

DOUBLE_BATTLE_TEST("Battle Info split strips keep the partner gutter clear across repeated overview compositions")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        u8 first = gBattlerBattleController[0], second = gBattlerBattleController[2];
        u8 *row = EstimateRow();
        const u8 *name = COMPOUND_STRING("WWWWWWW");
        const u8 *other = COMPOUND_STRING("MMMMMMMMMM");
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE;
        gBattlerBattleController[0] = gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER;
        gFieldStatuses |= STATUS_FIELD_TRICK_ROOM;
        ExpectStrip(row, WIN_LABEL_TOP, other, NULL);
        ExpectStrip(row, WIN_LABEL_BOTTOM, name, NULL);
        gBattleTypeFlags |= BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_TWO_OPPONENTS;
        gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER_PARTNER;
        for (u32 i = 0; i < 2; i++)
        {
            ExpectStrip(row, WIN_LABEL_TOP, COMPOUND_STRING("WWWWWWWWWW"), other);
            ExpectStrip(row, WIN_LABEL_BOTTOM, name, other);
            gFieldStatuses &= ~STATUS_FIELD_TRICK_ROOM;
        }
        gBattlerBattleController[0] = first;
        gBattlerBattleController[2] = second;
        gBattleTypeFlags = flags;
        Free(row);
    }
}

TEST("Battle Info centered Speed raster replaces nine digits with OVER and clears legacy row positions")
{
    struct Window saved = gWindows[WIN_ROW_PLAYER];
    const struct FontInfo *fonts = gFonts;
    bool8 disabled = gDisableTextPrinters;
    u8 *actual = EstimateRow(), *expected = EstimateRow();
    SetDefaultFontsPointer();
    gWindows[WIN_ROW_PLAYER] = (struct Window){ .window = { .width = 32, .height = 7 } };
    for (u32 i = 0; i < 3; i++)
    {
        gWindows[WIN_ROW_PLAYER].tileData = actual + 32;
        FillWindowPixelBuffer(WIN_ROW_PLAYER, 0);
        if (i < 2)
            DrawBattleInfoSpeedValue(88, 999999999 + i);
        gWindows[WIN_ROW_PLAYER].tileData = expected + 32;
        FillWindowPixelBuffer(WIN_ROW_PLAYER, 0);
        if (i < 2)
        {
            ExpectStripText(WIN_ROW_PLAYER, COMPOUND_STRING("Speed"), 61, FONT_SMALL_NARROW, 18);
            ExpectStripText(WIN_ROW_PLAYER, i ? COMPOUND_STRING("OVER") : COMPOUND_STRING("999999999"), 61, FONT_SMALL_NARROWER, 30);
        }
        EXPECT_EQ(memcmp(actual, expected, ESTIMATE_ROW_BYTES + 64), 0);
    }
    gWindows[WIN_ROW_PLAYER] = saved;
    gFonts = fonts;
    gDisableTextPrinters = disabled;
    Free(actual);
    Free(expected);
}

static void ExpectTypeProjection(struct PublicTypeRecord record, u8 first, u8 second, u8 added)
{
    struct PublicTypeRecord before = record;
    struct PublicDefense result = ProjectPublicDefense(record);
    EXPECT_EQ(memcmp(&record, &before, sizeof(before)), 0);
    EXPECT(result.available);
    EXPECT_EQ(result.core[0], first);
    EXPECT_EQ(result.core[1], second);
    EXPECT_EQ(result.added, added);
    EXPECT_EQ(result.tera, record.tera);
    EXPECT_EQ(result.certain, first != PUBLIC_TYPE_UNKNOWN && second != PUBLIC_TYPE_UNKNOWN && added != PUBLIC_TYPE_UNKNOWN);
}

SINGLE_BATTLE_TEST("Battle Info public typing projects holes, duplicates, extra-only and uncertain membership")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        const u8 absent = PUBLIC_TYPE_ABSENT, unknown = PUBLIC_TYPE_UNKNOWN;
        struct PublicTypeRecord row = {0};
        EXPECT(!ProjectPublicDefense(row).available);
        row.flags = PUBLIC_TYPE_VALID;
        EXPECT(!ProjectPublicDefense(row).available);
        row.foundation[0] = row.foundation[1] = TYPE_FIRE;
        row.added = absent;
        ExpectTypeProjection(row, TYPE_FIRE, absent, absent);
        row.foundation[1] = TYPE_WATER;
        row.added = TYPE_GRASS;
        ExpectTypeProjection(row, TYPE_FIRE, TYPE_WATER, TYPE_GRASS);
        row.added = TYPE_WATER;
        ExpectTypeProjection(row, TYPE_FIRE, TYPE_WATER, absent);
        row.foundation[0] = absent;
        ExpectTypeProjection(row, TYPE_WATER, absent, absent);
        row.foundation[1] = absent;
        ExpectTypeProjection(row, absent, absent, TYPE_WATER);
        row.added = absent;
        ExpectTypeProjection(row, absent, absent, absent);
        row.foundation[0] = unknown;
        row.foundation[1] = TYPE_ICE;
        ExpectTypeProjection(row, unknown, TYPE_ICE, absent);
        row.foundation[0] = TYPE_FIRE;
        row.foundation[1] = unknown;
        ExpectTypeProjection(row, TYPE_FIRE, unknown, absent);
        row.added = unknown;
        ExpectTypeProjection(row, TYPE_FIRE, unknown, unknown);
        row.foundation[1] = absent;
        ExpectTypeProjection(row, TYPE_FIRE, absent, unknown);
        row.added = 253;
        EXPECT(!ProjectPublicDefense(row).available);
        row.added = TYPE_MYSTERY;
        EXPECT(!ProjectPublicDefense(row).available);
        row.added = TYPE_STELLAR;
        EXPECT(!ProjectPublicDefense(row).available);
        row.added = absent;
        row.tera = absent;
        EXPECT(!ProjectPublicDefense(row).available);
        row.tera = TYPE_FIRE;
        row.adaptation[1] = unknown;
        EXPECT(!ProjectPublicDefense(row).available);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing selects adaptation before Roost and distinguishes ordinary and Stellar masks")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        const u8 absent = PUBLIC_TYPE_ABSENT;
        struct PublicTypeRecord row = {
            .foundation = {TYPE_GRASS, TYPE_FLYING}, .added = TYPE_FIRE,
            .adaptation = {TYPE_FLYING, TYPE_WATER}, .flags = PUBLIC_TYPE_VALID,
        };
        ExpectTypeProjection(row, TYPE_FLYING, TYPE_WATER, TYPE_FIRE);
        row.flags |= PUBLIC_TYPE_ROOST;
        ExpectTypeProjection(row, TYPE_WATER, absent, TYPE_FIRE);
        row.tera = TYPE_STELLAR;
        ExpectTypeProjection(row, TYPE_FLYING, TYPE_WATER, TYPE_FIRE);
        row.tera = TYPE_FLYING;
        ExpectTypeProjection(row, TYPE_FLYING, absent, absent);
        row.added = PUBLIC_TYPE_UNKNOWN;
        ExpectTypeProjection(row, TYPE_FLYING, absent, absent);
        row.tera = PUBLIC_TYPE_UNKNOWN;
        ExpectTypeProjection(row, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN);
        row.tera = TYPE_NONE;
        row.added = TYPE_FIRE;
        row.adaptation[1] = TYPE_FLYING;
        ExpectTypeProjection(row, B_ROOST_PURE_FLYING >= GEN_5 ? TYPE_NORMAL : absent, absent, TYPE_FIRE);
        row.adaptation[0] = row.adaptation[1] = TYPE_NONE;
        ExpectTypeProjection(row, TYPE_GRASS, absent, TYPE_FIRE);
    }
}

static void ExpectAbsoluteType(enum BattlerId battler, enum Type type);

AI_SINGLE_BATTLE_TEST("Battle Info public typing seeds both trainers in either scene and survives AI battler substitution")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_GARCHOMP);
        OPPONENT(SPECIES_GRENINJA) { Ability(ABILITY_PROTEAN); Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        ExpectIntroduction(0, SPECIES_GARCHOMP);
        ExpectAbsoluteType(1, TYPE_NORMAL);
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_THUNDERBOLT, 1, 0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        ExpectIntroduction(0, SPECIES_GARCHOMP);
        ExpectAbsoluteType(1, TYPE_NORMAL);
    }
}

DOUBLE_BATTLE_TEST("Battle Info public typing matches genuine and disguised opponents across hidden inputs")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Item(ITEM_CHOICE_SCARF); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_SAND_VEIL); TeraType(TYPE_ICE); }
        OPPONENT(SPECIES_GARCHOMP) { Level(77); }
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        ExpectIntroduction(1, SPECIES_GARCHOMP);
        ExpectIntroduction(3, SPECIES_GARCHOMP);
        struct PublicDefense expected = GetPublicDefense(3);
        EXPECT_EQ(expected.core[0], TYPE_DRAGON);
        EXPECT_EQ(expected.core[1], TYPE_GROUND);
        for (u32 i = 0; i < 8; i++)
        {
            struct PublicDefense actual = GetPublicDefense(1);
            EXPECT_EQ(memcmp(&actual, &expected, sizeof(actual)), 0);
            EXPECT_EQ(memcmp(&gBattleStruct->publicTypes[1], &gBattleStruct->publicTypes[3], sizeof(struct PublicTypeRecord)), 0);
            switch (i)
            {
            case 0: opponentLeft->types[0] = TYPE_POISON; break;
            case 1: opponentLeft->types[1] = TYPE_FIRE; break;
            case 2: opponentLeft->types[2] = TYPE_GRASS; break;
            case 3: opponentLeft->ability = ABILITY_KLUTZ; break;
            case 4: opponentLeft->item = ITEM_IRON_BALL; break;
            case 5: gAiThinkingStruct->aiFlags[1] ^= AI_FLAG_OMNISCIENT; break;
            case 6: gBattleHistory->abilities[1] = ABILITY_ILLUSION; break;
            }
        }
    }
}

DOUBLE_BATTLE_TEST("Battle Info public typing exchanges all seven bytes both ways and leaves trainer carry alone")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_GARCHOMP);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
        TURN {}
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
    } THEN {
        ExpectIntroduction(0, SPECIES_MEW);
        ExpectIntroduction(2, SPECIES_SNORLAX);
        struct PublicTypeRecord a = {
            .foundation = {TYPE_FIRE, TYPE_WATER}, .added = TYPE_PSYCHIC,
            .adaptation = {TYPE_ROCK, TYPE_GRASS}, .tera = TYPE_STELLAR,
            .flags = PUBLIC_TYPE_VALID | PUBLIC_TYPE_ZEN | PUBLIC_TYPE_ROOST,
        };
        struct PublicTypeRecord b = gBattleStruct->publicTypes[2];
        gBattleStruct->publicTypes[0] = a;
        ExchangeBattlerPresentations(0, 2);
        EXPECT_EQ(memcmp(&gBattleStruct->publicTypes[2], &a, sizeof(a)), 0);
        EXPECT_EQ(memcmp(&gBattleStruct->publicTypes[0], &b, sizeof(b)), 0);
        ExchangeBattlerPresentations(2, 0);
        EXPECT_EQ(memcmp(&gBattleStruct->publicTypes[0], &a, sizeof(a)), 0);
        EXPECT_EQ(memcmp(&gBattleStruct->publicTypes[2], &b, sizeof(b)), 0);
        RetireBattlerPresentation(0);
        ExpectIntroduction(0, SPECIES_NONE);
        for (u32 i = 0; i < MAX_BATTLE_TRAINERS; i++)
            EXPECT_EQ(gBattleStruct->publicTeraWeather[i], 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing survives failed Ally Switch and temporary Substitute exposure")
{
    bool32 remove;
    PARAMETRIZE { remove = FALSE; }
    PARAMETRIZE { remove = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_ALLY_SWITCH); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_CELEBRATE); }
        if (remove)
            TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_NIGHT_SHADE); }
    } THEN {
        ExpectIntroduction(0, SPECIES_MEW);
        ExpectIntroduction(2, SPECIES_NONE);
        EXPECT_EQ(!!player->volatiles.substitute, !remove);
        ExpectRebuiltSprite(0, SPECIES_MEW);
        ExpectRebuiltSprite(0, SPECIES_MEW);
        ExpectIntroduction(0, SPECIES_MEW);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing reads both disguises without attribution, RNG or state writes")
{
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        ExpectIntroduction(0, SPECIES_MEW);
        ExpectIntroduction(1, SPECIES_MEW);
        struct BattleStruct *before = Alloc(sizeof(*before));
        EXPECT(before != NULL);
        memcpy(before, gBattleStruct, sizeof(*before));
        struct BattleHistory history = *gBattleHistory;
        struct BattlePokemon live = *opponent;
        struct Pokemon holder = *GetBattlerMon(1);
        struct Pokemon donor = *gBattleStruct->illusion[1].mon;
        const u8 *script = gBattlescriptCurrInstr;
        typeof(gBattlerControllerFuncs[1]) controller = gBattlerControllerFuncs[1];
        u32 attribution = gPotentialItemEffectBattler;
        u32 frame = gMain.vblankCounter1;
        rng_value_t rng = gRngValue;
        struct PublicDefense local = GetPublicDefense(0);
        struct PublicDefense other = GetPublicDefense(1);
        if (frame == gMain.vblankCounter1)
            EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
        EXPECT_EQ(local.core[0], TYPE_PSYCHIC);
        EXPECT_EQ(memcmp(&local, &other, sizeof(local)), 0);
        EXPECT_EQ(memcmp(before, gBattleStruct, sizeof(*before)), 0);
        Free(before);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(memcmp(&live, opponent, sizeof(live)), 0);
        EXPECT_EQ(memcmp(&holder, GetBattlerMon(1), sizeof(holder)), 0);
        EXPECT_EQ(memcmp(&donor, gBattleStruct->illusion[1].mon, sizeof(donor)), 0);
        EXPECT_EQ(gPotentialItemEffectBattler, attribution);
        EXPECT(script == gBattlescriptCurrInstr);
        EXPECT(controller == gBattlerControllerFuncs[1]);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing rejects unavailable occupants and never repairs invalid records")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT(!GetPublicDefense(MAX_BATTLERS_COUNT).available);
        ExpectIntroduction(1, SPECIES_SNORLAX);
        gBattleMons[1].hp = 0;
        EXPECT(!GetPublicDefense(1).available);
        gBattleMons[1].hp = 1;
        gAbsentBattlerFlags |= 1 << 1;
        EXPECT(!GetPublicDefense(1).available);
        gAbsentBattlerFlags &= ~(1 << 1);
        u8 position = gBattlerPositions[1];
        gBattlerPositions[1] = MAX_POSITION_COUNT;
        EXPECT(!GetPublicDefense(1).available);
        gBattlerPositions[1] = position;
        gBattleStruct->publicSpecies[1] = SPECIES_NONE;
        EXPECT(!GetPublicDefense(1).available);
        gBattleStruct->publicSpecies[1] = SPECIES_SNORLAX;
        EXPECT(GetPublicDefense(1).available);
        gBattleStruct->publicTypes[1] = (struct PublicTypeRecord){0};
        struct PublicDefense value = GetPublicDefense(1);
        struct PublicDefense empty = {0};
        EXPECT_EQ(memcmp(&value, &empty, sizeof(value)), 0);
        EXPECT_EQ(gBattleStruct->publicTypes[1].flags, 0);
    }
}

static void ExpectAbsoluteType(enum BattlerId battler, enum Type type)
{
    struct PublicTypeRecord expected = {
        .foundation = {type, type},
        .added = PUBLIC_TYPE_ABSENT,
        .flags = PUBLIC_TYPE_VALID,
    };
    EXPECT_EQ(memcmp(&gBattleStruct->publicTypes[battler], &expected, sizeof(expected)), 0);
    EXPECT_EQ(gBattleMons[battler].types[0], type);
    EXPECT_EQ(gBattleMons[battler].types[1], type);
    EXPECT_EQ(gBattleMons[battler].types[2], TYPE_MYSTERY);
    EXPECT_EQ(GetPublicDefense(battler).core[0], type);
}

AI_SINGLE_BATTLE_TEST("Battle Info public typing commits Soak and Magic Powder after clearing an addition in either scene")
{
    bool32 off;
    enum Move move;
    for (u32 variant = 0; variant < 2; variant++)
    {
        PARAMETRIZE { off = variant; move = MOVE_SOAK; }
        PARAMETRIZE { off = variant; move = MOVE_MAGIC_POWDER; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GOLEM) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(player, move); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        ExpectAbsoluteType(1, move == MOVE_SOAK ? TYPE_WATER : TYPE_PSYCHIC);
        ExpectIntroduction(0, SPECIES_MEW);
    }
}

DOUBLE_BATTLE_TEST("Battle Info public typing applies identical Soak to genuine and disguised Castform without following the donor")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Item(ITEM_CHOICE_SCARF); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); TeraType(TYPE_ICE); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Level(77); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SOAK, target: opponentLeft); MOVE(playerRight, MOVE_SOAK, target: opponentRight); }
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT_EQ(opponentLeft->species, SPECIES_ZOROARK);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_CASTFORM_NORMAL);
        ExpectAbsoluteType(1, TYPE_WATER);
        ExpectAbsoluteType(3, TYPE_WATER);
        ExpectRebuiltSprite(1, SPECIES_CASTFORM_NORMAL);
        ExpectRebuiltSprite(1, SPECIES_CASTFORM_NORMAL);
        ExpectAbsoluteType(1, TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing uses the reflected recipient and leaves blocked replacements alone")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_MAGIC_BOUNCE; }
    PARAMETRIZE { ability = ABILITY_WATER_ABSORB; }
    PARAMETRIZE { ability = ABILITY_MULTITYPE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ability); }
    } WHEN {
        TURN { MOVE(player, MOVE_SOAK); }
    } THEN {
        if (ability == ABILITY_MAGIC_BOUNCE)
            ExpectAbsoluteType(0, TYPE_WATER);
        else
            ExpectIntroduction(0, SPECIES_MEW);
        ExpectIntroduction(1, SPECIES_WOBBUFFET);
        EXPECT_EQ(opponent->types[0], TYPE_PSYCHIC);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing reuses the announced Conversion, Conversion 2 and Camouflage results")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_CONVERSION; }
    PARAMETRIZE { move = MOVE_CONVERSION_2; }
    PARAMETRIZE { move = MOVE_CAMOUFLAGE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Moves(MOVE_FLAMETHROWER, move); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (move == MOVE_CAMOUFLAGE)
            TURN { MOVE(opponent, MOVE_GRASSY_TERRAIN); MOVE(player, move); }
        else
            TURN { MOVE(opponent, MOVE_OMINOUS_WIND); MOVE(player, move); }
    } THEN {
        if (move == MOVE_CONVERSION_2)
            EXPECT(player->types[0] == TYPE_NORMAL || player->types[0] == TYPE_DARK);
        else
            EXPECT_EQ(player->types[0], move == MOVE_CONVERSION ? TYPE_FIRE : TYPE_GRASS);
        ExpectAbsoluteType(0, player->types[0]);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing leaves failed Conversion, Conversion 2, Camouflage and Magic Powder unpublished")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_CONVERSION; }
    PARAMETRIZE { move = MOVE_CONVERSION_2; }
    PARAMETRIZE { move = MOVE_CAMOUFLAGE; }
    PARAMETRIZE { move = MOVE_MAGIC_POWDER; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Moves(MOVE_PSYCHIC, move); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (move == MOVE_CAMOUFLAGE)
            TURN { MOVE(opponent, MOVE_PSYCHIC_TERRAIN); MOVE(player, move); }
        else
            TURN { MOVE(player, move); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        ExpectIntroduction(0, SPECIES_MEW);
        ExpectIntroduction(1, SPECIES_WOBBUFFET);
        EXPECT_EQ(player->types[0], TYPE_PSYCHIC);
        EXPECT_EQ(opponent->types[0], TYPE_PSYCHIC);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing replaces rather than stacks Forest's Curse and Trick-or-Treat on a disguise")
{
    bool32 ghost;
    PARAMETRIZE { ghost = FALSE; }
    PARAMETRIZE { ghost = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_BULBASAUR);
    } WHEN {
        TURN { MOVE(player, MOVE_FORESTS_CURSE); }
        if (ghost)
            TURN { MOVE(player, MOVE_TRICK_OR_TREAT); }
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT_EQ(opponent->types[0], TYPE_DARK);
        EXPECT_EQ(opponent->types[2], ghost ? TYPE_GHOST : TYPE_GRASS);
        struct PublicTypeRecord row = gBattleStruct->publicTypes[1];
        EXPECT_EQ(row.added, ghost ? TYPE_GHOST : TYPE_GRASS);
        EXPECT_EQ(row.flags, PUBLIC_TYPE_SPECIES_RELATIVE | PUBLIC_TYPE_VALID);
        ExpectTypeProjection(row, TYPE_GRASS, TYPE_POISON, ghost ? TYPE_GHOST : PUBLIC_TYPE_ABSENT);
    }
}

DOUBLE_BATTLE_TEST("Battle Info public typing follows Ally Switch then resets on withdrawal and fresh release")
{
    bool32 reenter;
    PARAMETRIZE { reenter = FALSE; }
    PARAMETRIZE { reenter = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        PLAYER(SPECIES_PIKACHU);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SOAK, target: playerLeft); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
        if (reenter)
        {
            TURN {}
            TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
            TURN { SWITCH(playerLeft, 2); }
            TURN { SWITCH(playerLeft, 0); }
        }
    } THEN {
        ExpectIntroduction(reenter ? 2 : 0, SPECIES_SNORLAX);
        if (reenter)
        {
            EXPECT_EQ(playerLeft->species, SPECIES_MEW);
            ExpectIntroduction(0, SPECIES_MEW);
            EXPECT_EQ(playerLeft->types[0], TYPE_PSYCHIC);
        }
        else
        {
            EXPECT_EQ(playerRight->species, SPECIES_MEW);
            ExpectAbsoluteType(2, TYPE_WATER);
        }
    }
}

// Exercise the status dispatcher before its queued script resumes. Ordinary
// turn tests can only inspect the field after the Roost mask has expired.
static bool32 DispatchPublicTypeStatus(enum Move move, enum BattlerId recipient, bool32 checking)
{
    const struct AdditionalEffect *effect = GetMoveAdditionalEffectById(move, 0);
    struct BattleCalcValues cv = {
        .battlerAtk = B_BATTLER_0,
        .battlerDef = recipient,
        .move = move,
        .isStatusMove = TRUE,
        .onlyChecking = checking,
    };
    struct SetEffect se = {
        .script = gBattlescriptCurrInstr,
        .moveEffect = effect->moveEffect,
        .additionalEffect = effect,
        .effectBattler = recipient,
        .primary = TRUE,
        .certain = TRUE,
    };
    SetMoveEffect(&cv, &se);
    return !se.effectFailed;
}

SINGLE_BATTLE_TEST("Battle Info public typing masks Roost only on successful healing and expires at the turn cursor")
{
    enum Species species;
    bool32 full;
    PARAMETRIZE { species = SPECIES_TORNADUS; full = FALSE; }
    PARAMETRIZE { species = SPECIES_CHARIZARD; full = FALSE; }
    PARAMETRIZE { species = SPECIES_MEW; full = FALSE; }
    PARAMETRIZE { species = SPECIES_TORNADUS; full = TRUE; }
    GIVEN {
        PLAYER(species) { MaxHP(100); HP(full ? 100 : 40); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
    } THEN {
        struct PublicTypeRecord before = gBattleStruct->publicTypes[0];
        EXPECT_EQ(before.added, TYPE_GHOST);
        EXPECT_EQ(DispatchPublicTypeStatus(MOVE_ROOST, 0, TRUE), !full);
        EXPECT_EQ(memcmp(&before, &gBattleStruct->publicTypes[0], sizeof(before)), 0);
        EXPECT_EQ(DispatchPublicTypeStatus(MOVE_ROOST, 0, FALSE), !full);
        EXPECT_EQ(!!player->volatiles.roostActive, !full);
        EXPECT_EQ(!!(gBattleStruct->publicTypes[0].flags & PUBLIC_TYPE_ROOST), !full);
        if (!full)
        {
            u8 type = species == SPECIES_CHARIZARD ? TYPE_FIRE : TYPE_PSYCHIC;
            if (species == SPECIES_TORNADUS)
                type = B_ROOST_PURE_FLYING >= GEN_5 ? TYPE_NORMAL : PUBLIC_TYPE_ABSENT;
            ExpectTypeProjection(gBattleStruct->publicTypes[0], type, PUBLIC_TYPE_ABSENT, TYPE_GHOST);
            // THEN runs after the runner has ended the recorded battle.
            gBattleOutcome = 0;
            gBattlerByTurnOrder[0] = 0;
            gBattlerByTurnOrder[1] = 1;
            gBattleStruct->eventState.endTurn = ENDTURN_ROOST;
            gBattleStruct->eventState.endTurnBattler = 0;
            gBattleStruct->eventState.battlerSide = 0;
            DoEndTurnEffects();
            EXPECT(!player->volatiles.roostActive);
        }
        EXPECT_EQ(memcmp(&before, &gBattleStruct->publicTypes[0], sizeof(before)), 0);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info public typing expires Roost without restoring an obsolete pair in either scene")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CHARIZARD) { Speed(200); HP(40); MaxHP(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(10); Moves(MOVE_SOAK); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROOST); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->hp, 90);
        EXPECT(!player->volatiles.roostActive);
        ExpectAbsoluteType(0, TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing spends named membership on Burn Up or Double Shock even into Substitute")
{
    enum Move move;
    bool32 doll;
    for (u32 variant = 0; variant < 2; variant++)
    {
        PARAMETRIZE { move = MOVE_BURN_UP; doll = variant; }
        PARAMETRIZE { move = MOVE_DOUBLE_SHOCK; doll = variant; }
    }
    GIVEN {
        PLAYER(move == MOVE_BURN_UP ? SPECIES_CHARIZARD : SPECIES_PIKACHU) { Level(20); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); }
    } WHEN {
        if (doll)
            TURN { MOVE(opponent, MOVE_SUBSTITUTE); }
        TURN { MOVE(player, move); }
    } THEN {
        struct PublicTypeRecord row = gBattleStruct->publicTypes[0];
        bool32 fire = move == MOVE_BURN_UP;
        EXPECT_EQ(row.flags, PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE | (fire ? PUBLIC_TYPE_SPENT_FIRE : PUBLIC_TYPE_SPENT_ELECTRIC));
        EXPECT_EQ(row.foundation[0], PUBLIC_TYPE_ABSENT);
        EXPECT_EQ(row.foundation[1], fire ? TYPE_FLYING : PUBLIC_TYPE_ABSENT);
        EXPECT_EQ(player->types[0], TYPE_MYSTERY);
        EXPECT_EQ(player->types[1], fire ? TYPE_FLYING : TYPE_MYSTERY);
        ExpectTypeProjection(row, fire ? TYPE_FLYING : PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT);
        EXPECT_EQ(!!opponent->volatiles.substitute, doll);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing never spends a failed, missed, absorbed or immune strike")
{
    u32 mode = 0;
    for (u32 variant = 0; variant < 5; variant++)
        PARAMETRIZE { mode = variant; }
    GIVEN {
        PLAYER(mode == 0 ? SPECIES_MEW : mode == 1 ? SPECIES_CHARIZARD : SPECIES_PIKACHU);
        OPPONENT(mode == 2 ? SPECIES_GARCHOMP : SPECIES_WOBBUFFET) { Ability(mode == 3 ? ABILITY_VOLT_ABSORB : ABILITY_NONE); }
    } WHEN {
        if (mode == 0)
            TURN { MOVE(player, MOVE_BURN_UP); }
        else if (mode == 1)
        {
            // A 100-accuracy move must actually reach the accuracy roll.
            TURN { MOVE(opponent, MOVE_SAND_ATTACK); }
            TURN { MOVE(player, MOVE_BURN_UP, hit: FALSE); }
        }
        else if (mode == 4)
            TURN { MOVE(opponent, MOVE_PROTECT); MOVE(player, MOVE_DOUBLE_SHOCK); }
        else
            TURN { MOVE(player, MOVE_DOUBLE_SHOCK); }
    } THEN {
        ExpectIntroduction(0, player->species);
        EXPECT_EQ(player->types[0], GetSpeciesType(player->species, 0));
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing leaves the substrate alone during ordinary and Stellar Tera expenditure")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_FIRE; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { TeraType(tera); Level(20); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_BURN_UP, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_TERA);
        EXPECT_LT(opponent->hp, opponent->maxHP);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        ExpectIntroductionWithTera(0, SPECIES_CHARIZARD, tera);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing retains relative expenditure and an addition until an absolute overwrite")
{
    bool32 overwrite;
    PARAMETRIZE { overwrite = FALSE; }
    PARAMETRIZE { overwrite = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Level(20); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_FORESTS_CURSE); MOVE(player, MOVE_BURN_UP); }
        if (overwrite)
            TURN { MOVE(opponent, MOVE_SOAK); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_CHARIZARD);
        if (overwrite)
            ExpectAbsoluteType(0, TYPE_WATER);
        else
        {
            EXPECT_EQ(player->types[0], TYPE_MYSTERY);
            EXPECT_EQ(player->types[2], TYPE_GRASS);
            EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE | PUBLIC_TYPE_SPENT_FIRE);
            ExpectTypeProjection(gBattleStruct->publicTypes[0], TYPE_FLYING, PUBLIC_TYPE_ABSENT, TYPE_GRASS);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing changes the source of a matching addition only on public success")
{
    bool32 duplicate;
    PARAMETRIZE { duplicate = FALSE; }
    PARAMETRIZE { duplicate = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(duplicate ? SPECIES_BULBASAUR : SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        struct PublicTypeRecord *row = &gBattleStruct->publicTypes[1];
        row->added = TYPE_GRASS;
        row->flags |= PUBLIC_TYPE_UNRESOLVED | PUBLIC_TYPE_ROOST;
        row->adaptation[0] = TYPE_WATER;
        row->adaptation[1] = TYPE_GRASS;
        struct PublicTypeRecord expected = *row;
        EXPECT_EQ(DispatchPublicTypeStatus(MOVE_FORESTS_CURSE, 1, TRUE), !duplicate);
        EXPECT_EQ(memcmp(row, &expected, sizeof(expected)), 0);
        EXPECT_EQ(DispatchPublicTypeStatus(MOVE_FORESTS_CURSE, 1, FALSE), !duplicate);
        if (!duplicate)
            expected.flags &= ~PUBLIC_TYPE_DEPENDENCY_MASK;
        EXPECT_EQ(memcmp(row, &expected, sizeof(expected)), 0);
        EXPECT_EQ(opponent->types[2], duplicate ? TYPE_MYSTERY : TYPE_GRASS);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing removes only named contributions and clears history on explicit replacement")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        struct PublicTypeRecord *row = &gBattleStruct->publicTypes[1];
        *row = (struct PublicTypeRecord){
            .foundation = {TYPE_ELECTRIC, TYPE_FIRE},
            .adaptation = {TYPE_FIRE, PUBLIC_TYPE_UNKNOWN},
            .added = TYPE_FIRE,
            .flags = PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE | PUBLIC_TYPE_LINKED_TERRAIN | PUBLIC_TYPE_RAGE,
        };
        PublishRoost(1);
        PublishTypeExpenditure(1, TYPE_FIRE);
        EXPECT_EQ(row->foundation[0], TYPE_ELECTRIC);
        EXPECT_EQ(row->foundation[1], PUBLIC_TYPE_ABSENT);
        EXPECT_EQ(row->adaptation[0], PUBLIC_TYPE_ABSENT);
        EXPECT_EQ(row->adaptation[1], PUBLIC_TYPE_UNKNOWN);
        EXPECT_EQ(row->added, PUBLIC_TYPE_ABSENT);
        EXPECT_EQ(row->flags & PUBLIC_TYPE_DEPENDENCY_MASK, PUBLIC_TYPE_INDEPENDENT);
        ExpectTypeProjection(*row, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT);
        PublishTypeExpenditure(1, TYPE_ELECTRIC);
        EXPECT_EQ(row->foundation[0], PUBLIC_TYPE_ABSENT);
        EXPECT(row->flags & PUBLIC_TYPE_SPENT_FIRE);
        EXPECT(row->flags & PUBLIC_TYPE_SPENT_ELECTRIC);
        row->added = TYPE_PSYCHIC;
        row->flags |= PUBLIC_TYPE_ZEN;
        EXPECT(DispatchPublicTypeStatus(MOVE_SOAK, 1, FALSE));
        EXPECT_EQ(row->flags, PUBLIC_TYPE_VALID | PUBLIC_TYPE_ROOST);
        ExpirePublicRoost(1);
        ExpectAbsoluteType(1, TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing events ignore hidden state, AI checks, RNG and attribution")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Level(77); }
    } WHEN {
        TURN {}
    } THEN {
        struct PublicTypeRecord initial = gBattleStruct->publicTypes[1];
        EXPECT(DispatchPublicTypeStatus(MOVE_SOAK, 1, TRUE));
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_BURN_UP, 0, 1, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(memcmp(&initial, &gBattleStruct->publicTypes[1], sizeof(initial)), 0);
        opponent->types[0] = TYPE_BUG;
        opponent->types[1] = TYPE_NORMAL;
        opponent->types[2] = TYPE_FIRE;
        opponent->ability = ABILITY_KLUTZ;
        opponent->item = ITEM_CHOICE_SCARF;
        gBattleStruct->battlerState[1].virtualMode = VIRTUAL_ZEN;
        gBattleHistory->abilities[1] = ABILITY_ILLUSION;
        gAiThinkingStruct->aiFlags[1] ^= AI_FLAG_OMNISCIENT;
        gBattleStruct->illusion[1].mon->level = 10;
        struct BattlePokemon live = *opponent;
        struct BattleHistory history = *gBattleHistory;
        u32 item = gPotentialItemEffectBattler;
        u32 ability = gBattlerAbility;
        u32 frame = gMain.vblankCounter1;
        rng_value_t rng = gRngValue;
        PublishAdditionalType(1, TYPE_GHOST);
        PublishTypeExpenditure(1, TYPE_FIRE);
        PublishRoost(1);
        ExpirePublicRoost(1);
        PublishTypeReplacement(1, TYPE_WATER);
        if (frame == gMain.vblankCounter1)
            EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
        EXPECT_EQ(item, gPotentialItemEffectBattler);
        EXPECT_EQ(ability, gBattlerAbility);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(memcmp(&live, opponent, sizeof(live)), 0);
        struct PublicTypeRecord expected = {
            .foundation = {TYPE_WATER, TYPE_WATER}, .added = PUBLIC_TYPE_ABSENT, .flags = PUBLIC_TYPE_VALID,
        };
        EXPECT_EQ(memcmp(&expected, &gBattleStruct->publicTypes[1], sizeof(expected)), 0);
        PublishTypeReplacement(2, TYPE_WATER);
        PublishAdditionalType(2, TYPE_GRASS);
        PublishRoost(2);
        PublishTypeExpenditure(2, TYPE_FIRE);
        ExpectIntroduction(2, SPECIES_NONE);
        for (u32 i = 0; i < MAX_BATTLE_TRAINERS; i++)
            EXPECT_EQ(gBattleStruct->publicTeraWeather[i], 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info public typing records expenditure without adding a hidden Fire type to a disguise")
{
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        ExpectIntroduction(0, SPECIES_MEW);
        // Synthetic combat contribution, real final-strike effect dispatcher.
        player->types[2] = TYPE_FIRE;
        struct BattleCalcValues cv = { .move = MOVE_BURN_UP, .battlerAtk = 0, .battlerDef = 1 };
        struct SetEffect se = {
            .effectBattler = 0, .primary = TRUE, .moveEffect = MOVE_EFFECT_REMOVE_ARG_TYPE,
            .script = gBattlescriptCurrInstr, .additionalEffect = GetMoveAdditionalEffectById(MOVE_BURN_UP, 0),
        };
        SetMoveEffect(&cv, &se);
        EXPECT_EQ(player->types[0], TYPE_DARK);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE | PUBLIC_TYPE_SPENT_FIRE);
        ExpectTypeProjection(gBattleStruct->publicTypes[0], TYPE_PSYCHIC, PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT);
    }
}

DOUBLE_BATTLE_TEST("Battle Info typing separates the changed Castform donor, relative reveal and absolute Soak")
{
    bool32 soak, reveal;
    PARAMETRIZE { soak = FALSE; reveal = FALSE; }
    PARAMETRIZE { soak = FALSE; reveal = TRUE; }
    PARAMETRIZE { soak = TRUE; reveal = FALSE; }
    PARAMETRIZE { soak = TRUE; reveal = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Level(50); Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_SNORLAX);
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Level(77); Gender(MON_FEMALE); Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { SWITCH(opponentRight, 2); MOVE(playerLeft, MOVE_RAIN_DANCE); }
        if (soak)
            TURN { MOVE(playerLeft, MOVE_SOAK, target: opponentLeft); }
        if (reveal)
            TURN { MOVE(playerLeft, MOVE_FALSE_SWIPE, target: opponentLeft); }
    } THEN {
        enum Species face = reveal ? SPECIES_ZOROARK : SPECIES_CASTFORM_NORMAL;
        EXPECT_EQ(opponentLeft->species, SPECIES_ZOROARK);
        EXPECT_EQ(opponentLeft->types[0], soak ? TYPE_WATER : TYPE_DARK);
        EXPECT_EQ(gBattleStruct->illusion[1].state, reveal ? ILLUSION_OFF : ILLUSION_ON);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], face);
        EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(opponentRight->types[0], TYPE_WATER);
        ExpectIntroduction(3, SPECIES_CASTFORM_RAINY);
        if (soak)
            ExpectAbsoluteType(1, TYPE_WATER);
        else
            ExpectIntroduction(1, face);
        ExpectRebuiltSprite(1, face);
        ExpectRebuiltSprite(1, face);
        EXPECT_EQ(GetPublicDefense(1).core[0], soak ? TYPE_WATER : reveal ? TYPE_DARK : TYPE_NORMAL);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info typing retains public additions through damage reveal with either scene")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(player, MOVE_FORESTS_CURSE); }
        TURN { MOVE(player, MOVE_FALSE_SWIPE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_OFF);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_ZOROARK);
        EXPECT_EQ(opponent->types[2], TYPE_GRASS);
        ExpectTypeProjection(gBattleStruct->publicTypes[1], TYPE_DARK, PUBLIC_TYPE_ABSENT, TYPE_GRASS);
    }
}

SINGLE_BATTLE_TEST("Battle Info typing retires a revealed replacement on withdrawal and reseeds a fresh disguise")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_CASTFORM_NORMAL);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_DARK);
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        ExpectIntroduction(0, SPECIES_CASTFORM_NORMAL);
    }
}

DOUBLE_BATTLE_TEST("Battle Info typing never revives a fainted disguise during reveal cleanup")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); HP(1); }
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SCRATCH, target: playerLeft); SEND_OUT(playerLeft, 2); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_SNORLAX);
        ExpectIntroduction(0, SPECIES_SNORLAX);
    }
}

SINGLE_BATTLE_TEST("Battle Info typing follows presented Primal Reversion and Ultra Burst")
{
    bool32 primal;
    PARAMETRIZE { primal = TRUE; }
    PARAMETRIZE { primal = FALSE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(primal ? SPECIES_GROUDON : SPECIES_NECROZMA_DUSK_MANE) { Item(primal ? ITEM_RED_ORB : ITEM_ULTRANECROZIUM_Z); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (primal)
            TURN {}
        else
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ULTRA_BURST); }
    } THEN {
        EXPECT_EQ(player->species, primal ? SPECIES_GROUDON_PRIMAL : SPECIES_NECROZMA_ULTRA);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], player->species);
        ExpectIntroduction(0, player->species);
        EXPECT_EQ(player->types[1], primal ? TYPE_FIRE : TYPE_DRAGON);
    }
}

SINGLE_BATTLE_TEST("Battle Info typing distinguishes a native weather reset from ordinary Max and its expiration")
{
    bool32 weather, expire;
    PARAMETRIZE { weather = TRUE; expire = FALSE; }
    PARAMETRIZE { weather = FALSE; expire = FALSE; }
    PARAMETRIZE { weather = FALSE; expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(weather ? SPECIES_CASTFORM_NORMAL : SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        if (weather)
            TURN { MOVE(opponent, MOVE_SUNNY_DAY); }
        else
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire)
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        if (weather)
        {
            EXPECT_EQ(player->types[0], TYPE_FIRE);
            ExpectIntroduction(0, SPECIES_CASTFORM_SUNNY);
        }
        else
        {
            EXPECT_EQ(GetActiveGimmick(0) == GIMMICK_DYNAMAX, !expire);
            EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_WATER);
            EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Info typing snapshots Water and Grass across source departure for Transform, Imposter and Reflect Type")
{
    enum Move move;
    bool32 imposter;
    PARAMETRIZE { imposter = FALSE; move = MOVE_TRANSFORM; }
    PARAMETRIZE { imposter = TRUE; move = MOVE_TRANSFORM; }
    PARAMETRIZE { imposter = FALSE; move = MOVE_REFLECT_TYPE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        OPPONENT(SPECIES_GARCHOMP) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(player, MOVE_SOAK); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_FORESTS_CURSE); MOVE(opponent, MOVE_CELEBRATE); }
        if (imposter)
            TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        else
            TURN { MOVE(player, move); MOVE(opponent, MOVE_CELEBRATE); }
        if (move == MOVE_TRANSFORM)
            TURN { SWITCH(opponent, 1); MOVE(player, moveSlot: 0); }
        else
            TURN { SWITCH(opponent, 1); MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!player->volatiles.transformed, move == MOVE_TRANSFORM);
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[2], TYPE_GRASS);
        ExpectIntroduction(1, SPECIES_SNORLAX);
        struct PublicTypeRecord expected = {
            .foundation = {TYPE_WATER, TYPE_WATER}, .added = TYPE_GRASS, .flags = PUBLIC_TYPE_VALID,
        };
        EXPECT_EQ(memcmp(&expected, &gBattleStruct->publicTypes[0], sizeof(expected)), 0);
        ExpectRebuiltSprite(0, move == MOVE_TRANSFORM ? SPECIES_GARCHOMP : SPECIES_MEW);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info typing copies underlying Flying with Transform but Roost defense with Reflect Type")
{
    bool32 off;
    enum Move move;
    for (u32 variant = 0; variant < 2; variant++)
    {
        PARAMETRIZE { off = variant; move = MOVE_TRANSFORM; }
        PARAMETRIZE { off = variant; move = MOVE_REFLECT_TYPE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Speed(20); }
        OPPONENT(SPECIES_CHARIZARD) { Speed(100); MaxHP(100); HP(40); Moves(MOVE_ROOST); }
    } WHEN {
        TURN { MOVE(player, move); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponent->hp, 90);
        EXPECT_EQ(GetPublicDefense(1).core[1], TYPE_FLYING);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], move == MOVE_TRANSFORM ? TYPE_FLYING : TYPE_FIRE);
        EXPECT_EQ(gBattleStruct->publicTypes[0].foundation[1], player->types[1]);
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
        EXPECT_EQ(GetPublicDefense(0).core[1], move == MOVE_TRANSFORM ? TYPE_FLYING : PUBLIC_TYPE_ABSENT);
    }
}

SINGLE_BATTLE_TEST("Battle Info typing distinguishes typeless failure from extra-only Reflect Type")
{
    bool32 added;
    PARAMETRIZE { added = FALSE; }
    PARAMETRIZE { added = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Level(100); }
        OPPONENT(SPECIES_CHARMANDER) { Level(20); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_BURN_UP); }
        if (added)
            TURN { MOVE(player, MOVE_FORESTS_CURSE); }
        TURN { MOVE(player, MOVE_REFLECT_TYPE); }
    } THEN {
        EXPECT_EQ(opponent->types[0], TYPE_MYSTERY);
        EXPECT_EQ(GetPublicDefense(1).core[0], PUBLIC_TYPE_ABSENT);
        if (added)
        {
            EXPECT_EQ(player->types[0], TYPE_NORMAL);
            EXPECT_EQ(player->types[1], TYPE_NORMAL);
            EXPECT_EQ(player->types[2], TYPE_GRASS);
            EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
            ExpectTypeProjection(gBattleStruct->publicTypes[0], TYPE_NORMAL, PUBLIC_TYPE_ABSENT, TYPE_GRASS);
        }
        else
        {
            EXPECT_EQ(player->types[0], TYPE_PSYCHIC);
            ExpectIntroduction(0, SPECIES_MEW);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Info typing leaves blocked Reflect Type and failed Transform or Imposter untouched")
{
    enum Move move;
    bool32 imposter;
    PARAMETRIZE { move = MOVE_TRANSFORM; imposter = TRUE; }
    PARAMETRIZE { move = MOVE_TRANSFORM; imposter = FALSE; }
    PARAMETRIZE { move = MOVE_REFLECT_TYPE; imposter = FALSE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); }
        OPPONENT(move == MOVE_TRANSFORM ? SPECIES_ZOROARK : SPECIES_ARCEUS);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        if (imposter)
            TURN {}
        else
            TURN { MOVE(player, move); }
    } THEN {
        EXPECT(!player->volatiles.transformed);
        EXPECT_EQ(player->types[0], TYPE_NORMAL);
        ExpectIntroduction(0, SPECIES_DITTO);
    }
}

SINGLE_BATTLE_TEST("Battle Info typing snapshots adapted slots and uncertainty without transferring source ownership")
{
    enum Type mask;
    bool32 reflect;
    for (u32 variant = 0; variant < 2; variant++)
    {
        PARAMETRIZE { reflect = variant; mask = TYPE_STELLAR; }
        PARAMETRIZE { reflect = variant; mask = TYPE_FAIRY; }
        PARAMETRIZE { reflect = variant; mask = TYPE_NONE; }
    }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        struct PublicTypeRecord source = {
            .foundation = {TYPE_DRAGON, TYPE_GROUND}, .added = TYPE_FIRE,
            .adaptation = {TYPE_WATER, PUBLIC_TYPE_UNKNOWN}, .tera = mask,
            .flags = PUBLIC_TYPE_VALID | PUBLIC_TYPE_ROOST | PUBLIC_TYPE_RAGE | PUBLIC_TYPE_SPECIES_RELATIVE,
        };
        gBattleStruct->publicTypes[1] = source;
        gBattleStruct->publicTypes[0].flags |= PUBLIC_TYPE_ROOST | PUBLIC_TYPE_LINKED_TERRAIN | PUBLIC_TYPE_SPENT_FIRE;
        enum Move move = reflect ? MOVE_REFLECT_TYPE : MOVE_TRANSFORM;
        EXPECT(DispatchPublicTypeStatus(move, 1, TRUE));
        EXPECT_EQ(gBattleStruct->publicTypes[0].foundation[0], TYPE_PSYCHIC);
        EXPECT(DispatchPublicTypeStatus(move, 1, FALSE));
        EXPECT_EQ(memcmp(&source, &gBattleStruct->publicTypes[1], sizeof(source)), 0);
        bool32 fairy = reflect && mask == TYPE_FAIRY;
        struct PublicTypeRecord expected = {
            .foundation = {fairy ? TYPE_FAIRY : TYPE_WATER, fairy ? TYPE_FAIRY : PUBLIC_TYPE_UNKNOWN},
            .added = fairy ? PUBLIC_TYPE_ABSENT : TYPE_FIRE, .flags = PUBLIC_TYPE_VALID | PUBLIC_TYPE_ROOST,
        };
        EXPECT_EQ(memcmp(&expected, &gBattleStruct->publicTypes[0], sizeof(expected)), 0);
        EXPECT_EQ(player->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
        EXPECT_EQ(GetPublicDefense(0).certain, fairy);
    }
}

DOUBLE_BATTLE_TEST("Battle Info typing Reflect Type cannot distinguish a disguise from its public equivalent")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Item(ITEM_CHOICE_SCARF); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET) { Level(77); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_REFLECT_TYPE, target: opponentLeft); MOVE(playerRight, MOVE_REFLECT_TYPE, target: opponentRight); }
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[1].state, ILLUSION_ON);
        EXPECT_EQ(playerLeft->types[0], TYPE_DARK);
        EXPECT_EQ(playerRight->types[0], TYPE_PSYCHIC);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_PSYCHIC);
        ExpectAbsoluteType(2, TYPE_PSYCHIC);
        EXPECT_EQ(memcmp(&gBattleStruct->publicTypes[0], &gBattleStruct->publicTypes[2], sizeof(struct PublicTypeRecord)), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info typing rebases relative expenditures and joins only disputed form slots without private inputs")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        struct PublicTypeRecord initial = gBattleStruct->publicTypes[1];
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_TRANSFORM, 1, 0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        AI_CalcDamageSaveBattlers(MOVE_REFLECT_TYPE, 1, 0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(memcmp(&initial, &gBattleStruct->publicTypes[1], sizeof(initial)), 0);
        for (u32 i = 0; i < 2; i++)
        {
            if (i)
            {
                opponent->ability = ABILITY_MULTITYPE;
                opponent->item = ITEM_FLAME_PLATE;
                opponent->types[2] = TYPE_GHOST;
                gBattleStruct->battlerState[1].multitypeOverridden = TRUE;
                gBattleStruct->battlerState[1].virtualMode = VIRTUAL_ZEN;
                gBattleHistory->abilities[1] = ABILITY_FORECAST;
                gAiThinkingStruct->aiFlags[1] ^= AI_FLAG_OMNISCIENT;
            }
            struct BattlePokemon before = *opponent;
            u32 frame = gMain.vblankCounter1;
            rng_value_t rng = gRngValue;
            u32 item = gPotentialItemEffectBattler;
            u32 ability = gBattlerAbility;
            gBattleStruct->publicTypes[1] = initial;
            PublishTypeExpenditure(1, TYPE_FIRE);
            PublishTypeExpenditure(1, TYPE_ELECTRIC);
            PublishAdditionalType(1, TYPE_GRASS);
            PublishRoost(1);
            PublishIllusionReveal(1, SPECIES_ROTOM_HEAT);
            ExpectTypeProjection(gBattleStruct->publicTypes[1], PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT, TYPE_GRASS);
            gBattleStruct->publicTypes[1] = (struct PublicTypeRecord){
                .foundation = {TYPE_FIRE, TYPE_WATER}, .added = TYPE_GRASS, .flags = PUBLIC_TYPE_VALID,
            };
            PublishNativeForm(1, SPECIES_CHARIZARD_MEGA_X);
            PublishTransformTypes(0, 1);
            PublishReflectTypes(0, 1);
            struct PublicDefense result = GetPublicDefense(0);
            EXPECT_EQ(result.core[0], TYPE_FIRE);
            EXPECT_EQ(result.core[1], PUBLIC_TYPE_UNKNOWN);
            EXPECT_EQ(result.added, PUBLIC_TYPE_UNKNOWN);
            EXPECT_EQ(result.certain, FALSE);
            EXPECT_EQ(memcmp(&before, opponent, sizeof(before)), 0);
            EXPECT_EQ(item, gPotentialItemEffectBattler);
            EXPECT_EQ(ability, gBattlerAbility);
            if (frame == gMain.vblankCounter1)
                EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Info typing distinguishes Gigantamax release and reversion after a public replacement")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { GigantamaxFactor(TRUE); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(player->species, expire ? SPECIES_CHARIZARD : SPECIES_CHARIZARD_GMAX);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], player->species);
        EXPECT_EQ(GetPublicDefense(0).core[0], expire ? TYPE_FIRE : PUBLIC_TYPE_UNKNOWN);
        EXPECT_EQ(GetPublicDefense(0).core[1], expire ? TYPE_FLYING : PUBLIC_TYPE_UNKNOWN);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info typing resets a conversion on a native Disguise break with either scene")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); Speed(200); Moves(MOVE_EMBER, MOVE_CONVERSION); }
        OPPONENT(SPECIES_MEW) { Speed(100); Moves(MOVE_AERIAL_ACE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CONVERSION); }
    } SCENE {
        MESSAGE("Mimikyu transformed into the Fire type!");
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->species, SPECIES_MIMIKYU_BUSTED);
        EXPECT_EQ(player->types[0], TYPE_GHOST);
        ExpectIntroduction(0, SPECIES_MIMIKYU_BUSTED);
    }
}

SINGLE_BATTLE_TEST("Battle Info typing keeps the disguise through a protected hit and reveals only on direct damage")
{
    bool32 reveal;
    PARAMETRIZE { reveal = FALSE; }
    PARAMETRIZE { reveal = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Speed(200); }
        PLAYER(SPECIES_GARCHOMP) { Speed(50); }
        OPPONENT(SPECIES_MEW) { Speed(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); MOVE(opponent, MOVE_FALSE_SWIPE); }
        if (reveal)
            TURN { MOVE(opponent, MOVE_DISARMING_VOICE); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_DARK);
        EXPECT_EQ(gBattleStruct->illusion[0].state, reveal ? ILLUSION_OFF : ILLUSION_ON);
        ExpectIntroduction(0, reveal ? SPECIES_ZOROARK : SPECIES_GARCHOMP);
    }
}

SINGLE_BATTLE_TEST("Battle Info Protean and Libero publish a named replacement even when the move fails")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_PROTEAN; }
    PARAMETRIZE { ability = ABILITY_LIBERO; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ability); Speed(200); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_FORESTS_CURSE); MOVE(player, MOVE_CALM_MIND); }
        TURN { MOVE(player, MOVE_RECOVER); }
        TURN { MOVE(player, MOVE_WATER_GUN); }
    } THEN {
        EXPECT(player->volatiles.usedProteanLibero);
        ExpectAbsoluteType(0, TYPE_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Battle Info Protean ignores same type, suppression, Tera and speculative changes")
{
    u32 phase;
    PARAMETRIZE { phase = 0; }
    PARAMETRIZE { phase = 1; }
    PARAMETRIZE { phase = 2; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_PROTEAN); TeraType(TYPE_FAIRY); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (phase == 1)
            TURN { MOVE(opponent, MOVE_GASTRO_ACID); MOVE(player, MOVE_CALM_MIND); }
        if (phase == 2)
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        else
            TURN { MOVE(player, phase ? MOVE_CELEBRATE : MOVE_CALM_MIND); }
    } THEN {
        EXPECT(!player->volatiles.usedProteanLibero);
        EXPECT_EQ(player->types[0], TYPE_PSYCHIC);
        ExpectIntroductionWithTera(0, SPECIES_MEW, phase == 2 ? TYPE_FAIRY : TYPE_NONE);
        if (!phase)
        {
            EXPECT(ProteanTryChangeType(0, ABILITY_PROTEAN, MOVE_SCRATCH, TYPE_NORMAL));
            ExpectIntroduction(0, SPECIES_MEW);
        }
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info Color Change requires a damaging hit past Substitute in either scene")
{
    bool32 off, doll;
    for (u32 variant = 0; variant < 2; variant++)
    {
        PARAMETRIZE { off = variant; doll = FALSE; }
        PARAMETRIZE { off = variant; doll = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Level(10); }
        OPPONENT(SPECIES_KECLEON) { Ability(ABILITY_COLOR_CHANGE); Level(80); Moves(doll ? MOVE_SUBSTITUTE : MOVE_CELEBRATE); }
    } WHEN {
        if (doll)
            TURN { MOVE(player, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_WATER_GUN); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(!!opponent->volatiles.substitute, doll);
        EXPECT_EQ(opponent->types[0], doll ? TYPE_NORMAL : TYPE_WATER);
        if (doll)
            ExpectIntroduction(1, SPECIES_KECLEON);
        else
            ExpectAbsoluteType(1, TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Battle Info Mimicry tracks terrain replacement and joins silent expiration outcomes")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_NONE; }
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    PARAMETRIZE { move = MOVE_FORESTS_CURSE; }
    PARAMETRIZE { move = MOVE_SOAK; }
    GIVEN {
        PLAYER(SPECIES_STUNFISK_GALAR) { Ability(ABILITY_MIMICRY); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_ELECTRIC_TERRAIN); }
        TURN { MOVE(opponent, MOVE_MISTY_TERRAIN); }
        if (move != MOVE_NONE)
        {
            TURN { MOVE(opponent, move); }
            TURN {}
            TURN {}
            TURN {}
        }
    } THEN {
        struct PublicTypeRecord row = gBattleStruct->publicTypes[0];
        EXPECT_EQ(!!(row.flags & PUBLIC_TYPE_LINKED_TERRAIN), move == MOVE_NONE);
        if (move == MOVE_NONE)
        {
            EXPECT_EQ(player->types[0], TYPE_FAIRY);
            EXPECT_EQ(row.foundation[0], TYPE_FAIRY);
        }
        else if (move == MOVE_SOAK)
        {
            EXPECT_EQ(player->types[0], TYPE_GROUND);
            ExpectTypeProjection(row, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_ABSENT);
        }
        else
        {
            EXPECT_EQ(player->types[0], move == MOVE_FORESTS_CURSE ? TYPE_GROUND : TYPE_FAIRY);
            ExpectTypeProjection(row, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN,
                                 move == MOVE_FORESTS_CURSE ? PUBLIC_TYPE_UNKNOWN : PUBLIC_TYPE_ABSENT);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Info Forecast maps first weather over both slots without claiming a native form")
{
    enum Move move;
    enum Type type;
    PARAMETRIZE { move = MOVE_SUNNY_DAY; type = TYPE_FIRE; }
    PARAMETRIZE { move = MOVE_RAIN_DANCE; type = TYPE_WATER; }
    PARAMETRIZE { move = MOVE_HAIL; type = TYPE_ICE; }
    PARAMETRIZE { move = MOVE_SNOWSCAPE; type = TYPE_ICE; }
    PARAMETRIZE { move = MOVE_SANDSTORM; type = TYPE_ROCK; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_FORESTS_CURSE); }
        TURN { MOVE(opponent, move); }
    } THEN {
        struct PublicTypeRecord row = gBattleStruct->publicTypes[0];
        EXPECT_EQ(player->types[0], type);
        EXPECT_EQ(player->types[1], type);
        EXPECT_EQ(row.foundation[0], TYPE_GHOST);
        EXPECT_EQ(row.adaptation[1], type);
        ExpectTypeProjection(row, type, PUBLIC_TYPE_ABSENT, TYPE_GRASS);
    }
}

SINGLE_BATTLE_TEST("Battle Info Forecast keeps the public secondary across restoration, weather replacement and ability loss")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_SUNNY_DAY; }
    PARAMETRIZE { move = MOVE_WORRY_SEED; }
    PARAMETRIZE { move = MOVE_GASTRO_ACID; }
    PARAMETRIZE { move = MOVE_SOAK; }
    PARAMETRIZE { move = MOVE_NONE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SANDSTORM); }
        if (move != MOVE_NONE)
            TURN { MOVE(opponent, move); }
        else
        {
            TURN {}
            TURN {}
            TURN {}
            TURN {}
        }
    } THEN {
        if (move == MOVE_SOAK)
            ExpectAbsoluteType(0, TYPE_WATER);
        else if (move == MOVE_NONE)
        {
            EXPECT_EQ(player->types[0], TYPE_DRAGON);
            ExpectIntroduction(0, SPECIES_GARCHOMP);
        }
        else
        {
            EXPECT_EQ(player->types[1], TYPE_GROUND);
            ExpectTypeProjection(gBattleStruct->publicTypes[0], PUBLIC_TYPE_UNKNOWN, TYPE_GROUND, PUBLIC_TYPE_ABSENT);
        }
    }
}

SINGLE_BATTLE_TEST("Battle Info Zen Mode and Rage Mode release only their own additional type")
{
    enum Ability ability;
    enum Move move;
    for (u32 variant = 0; variant < 2; variant++)
    {
        PARAMETRIZE { ability = variant ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE; move = MOVE_NONE; }
        PARAMETRIZE { ability = variant ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE; move = MOVE_GASTRO_ACID; }
        PARAMETRIZE { ability = variant ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE; move = MOVE_WORRY_SEED; }
        PARAMETRIZE { ability = variant ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE; move = MOVE_TRICK_OR_TREAT; }
        PARAMETRIZE { ability = variant ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE; move = MOVE_CELEBRATE; }
    }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ability); MaxHP(160); HP(120); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_FORESTS_CURSE); }
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        if (move != MOVE_NONE)
            TURN { MOVE(opponent, move); }
        if (move == MOVE_TRICK_OR_TREAT || move == MOVE_CELEBRATE)
            TURN { MOVE(player, MOVE_RECOVER); }
    } THEN {
        u8 type = ability == ABILITY_ZEN_MODE ? TYPE_PSYCHIC : TYPE_FIRE;
        bool32 retained = move == MOVE_NONE || (move == MOVE_GASTRO_ACID && gAbilitiesInfo[ability].cantBeSuppressed)
                       || (move == MOVE_WORRY_SEED && gAbilitiesInfo[ability].cantBeOverwritten);
        EXPECT_EQ(GetVirtualModeAbility(0), retained ? ability : ABILITY_NONE);
        u8 added = retained ? type : move == MOVE_TRICK_OR_TREAT ? TYPE_GHOST : PUBLIC_TYPE_ABSENT;
        EXPECT_EQ(player->types[2], added == PUBLIC_TYPE_ABSENT ? TYPE_MYSTERY : added);
        ExpectTypeProjection(gBattleStruct->publicTypes[0], TYPE_DRAGON, TYPE_GROUND, added);
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags & PUBLIC_TYPE_DEPENDENCY_MASK,
                  !retained ? PUBLIC_TYPE_INDEPENDENT : type == TYPE_FIRE ? PUBLIC_TYPE_RAGE : PUBLIC_TYPE_ZEN);
    }
}

SINGLE_BATTLE_TEST("Battle Info Terastallization freezes Forecast across departure, changed weather and reentry")
{
    enum Type type;
    bool32 reenter;
    PARAMETRIZE { type = TYPE_FAIRY; reenter = FALSE; }
    PARAMETRIZE { type = TYPE_STELLAR; reenter = FALSE; }
    PARAMETRIZE { type = TYPE_FAIRY; reenter = TRUE; }
    PARAMETRIZE { type = TYPE_STELLAR; reenter = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); TeraType(type); }
        PLAYER(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); }
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        if (reenter)
        {
            TURN { SWITCH(player, 1); MOVE(opponent, MOVE_SUNNY_DAY); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(player->types[1], TYPE_GROUND);
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_PLAYER], TYPE_WATER);
        ExpectRebuiltSprite(0, SPECIES_GARCHOMP);
        struct PublicTypeRecord row = gBattleStruct->publicTypes[0];
        EXPECT_EQ(row.tera, type);
        EXPECT_EQ(row.foundation[0], TYPE_DRAGON);
        EXPECT_EQ(row.adaptation[0], TYPE_WATER);
        if (type == TYPE_STELLAR)
            ExpectTypeProjection(row, TYPE_WATER, TYPE_GROUND, PUBLIC_TYPE_ABSENT);
        else
            ExpectTypeProjection(row, TYPE_FAIRY, PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT);
    }
}

DOUBLE_BATTLE_TEST("Battle Info Commander cancellation never publishes a pending Terastallization")
{
    GIVEN {
        PLAYER(SPECIES_TATSUGIRI) { Ability(ABILITY_COMMANDER); TeraType(TYPE_FIRE); }
        PLAYER(SPECIES_WOBBUFFET);
        PLAYER(SPECIES_DONDOZO);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); SWITCH(playerRight, 2); }
    } SCENE {
        ABILITY_POPUP(playerLeft, ABILITY_COMMANDER);
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_NONE);
        EXPECT_EQ(gBattleStruct->publicTypes[0].tera, TYPE_NONE);
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_PLAYER], TYPE_NONE);
    }
}

SINGLE_BATTLE_TEST("Battle Info Forecast suppression never distinguishes an undisclosed Ability Shield")
{
    bool32 shield, leave;
    PARAMETRIZE { shield = FALSE; leave = FALSE; }
    PARAMETRIZE { shield = TRUE; leave = FALSE; }
    PARAMETRIZE { shield = FALSE; leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DUSKULL) { Ability(ABILITY_FORECAST); Item(shield ? ITEM_ABILITY_SHIELD : ITEM_NONE); }
        OPPONENT(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { SWITCH(opponent, 1); }
        if (leave)
            TURN { SWITCH(opponent, 0); }
    } THEN {
        EXPECT_EQ(player->types[0], leave || shield ? TYPE_WATER : TYPE_GHOST);
        struct PublicTypeRecord row = gBattleStruct->publicTypes[0];
        EXPECT_EQ(row.foundation[0], TYPE_GHOST);
        ExpectTypeProjection(row, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_ABSENT);
    }
}

SINGLE_BATTLE_TEST("Battle Info Forecast preserves secondary expenditure after Burn Up and Double Shock")
{
    bool32 fire;
    PARAMETRIZE { fire = TRUE; }
    PARAMETRIZE { fire = FALSE; }
    GIVEN {
        PLAYER(fire ? SPECIES_VOLCARONA : SPECIES_GALVANTULA) { Ability(ABILITY_FORECAST); Level(20); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_DRIZZLE); Level(100); }
    } WHEN {
        TURN { MOVE(player, fire ? MOVE_BURN_UP : MOVE_DOUBLE_SHOCK); }
        TURN { MOVE(opponent, MOVE_WORRY_SEED); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_BUG);
        EXPECT_EQ(player->types[1], TYPE_MYSTERY);
        struct PublicTypeRecord row = gBattleStruct->publicTypes[0];
        EXPECT_EQ(row.foundation[1], PUBLIC_TYPE_ABSENT);
        ExpectTypeProjection(row, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT);
    }
}

SINGLE_BATTLE_TEST("Battle Info Forecast distinguishes ordinary Dynamax from genuine Gigantamax")
{
    bool32 gmax;
    PARAMETRIZE { gmax = FALSE; }
    PARAMETRIZE { gmax = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) { Ability(ABILITY_FORECAST); GigantamaxFactor(gmax); FormAbility(SPECIES_CHARIZARD_GMAX, ABILITY_FORECAST); Moves(MOVE_TACKLE); }
        OPPONENT(SPECIES_WYNAUT) { MaxHP(900); HP(900); Defense(500); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_TACKLE, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], gmax ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        ExpectTypeProjection(gBattleStruct->publicTypes[0], gmax ? PUBLIC_TYPE_UNKNOWN : TYPE_WATER, TYPE_FLYING, PUBLIC_TYPE_ABSENT);
    }
}

DOUBLE_BATTLE_TEST("Battle Info Ally Switch exchanges frozen Forecast and Stellar without exchanging trainer keys")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); TeraType(TYPE_STELLAR); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
    } THEN {
        EXPECT_EQ(playerRight->species, SPECIES_GARCHOMP);
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_PLAYER], TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicTypes[2].tera, TYPE_STELLAR);
        ExpectTypeProjection(gBattleStruct->publicTypes[2], TYPE_WATER, TYPE_GROUND, PUBLIC_TYPE_ABSENT);
        ExpectIntroduction(0, SPECIES_MEW);
    }
}

SINGLE_BATTLE_TEST("Battle Info Transform and Reflect Type separate Tera defense from independent mode snapshots")
{
    bool32 transform;
    PARAMETRIZE { transform = TRUE; }
    PARAMETRIZE { transform = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); TeraType(TYPE_ICE); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        TURN { MOVE(player, transform ? MOVE_TRANSFORM : MOVE_REFLECT_TYPE); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicTypes[1].tera, TYPE_ICE);
        EXPECT_EQ(gBattleStruct->publicTypes[1].added, TYPE_FIRE);
        EXPECT_EQ(player->types[0], transform ? TYPE_DRAGON : TYPE_ICE);
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
        ExpectTypeProjection(gBattleStruct->publicTypes[0], transform ? TYPE_DRAGON : TYPE_ICE,
                             transform ? TYPE_GROUND : PUBLIC_TYPE_ABSENT, transform ? TYPE_FIRE : PUBLIC_TYPE_ABSENT);
    }
}

SINGLE_BATTLE_TEST("Battle Info public adaptation events and queries are identical across private exceptions")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); TeraType(TYPE_WATER); }
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        struct PublicTypeRecord initial = gBattleStruct->publicTypes[1];
        struct PublicTypeRecord expected[5];
        for (u32 i = 0; i < 12; i++)
        {
            struct BattlePokemon saved = *opponent;
            struct ForecastState forecast = gBattleStruct->forecast[1];
            u32 mode = gBattleStruct->battlerState[1].virtualMode;
            enum Type type = TYPE_FIRE;
            switch (i)
            {
            case 1: opponent->species = SPECIES_DITTO; break;
            case 2: opponent->types[0] = TYPE_PSYCHIC; opponent->types[2] = TYPE_FIRE; break;
            case 3: opponent->ability = ABILITY_FORECAST; break;
            case 4: opponent->item = ITEM_UTILITY_UMBRELLA; break;
            case 5: opponent->item = ITEM_ABILITY_SHIELD; break;
            case 6: opponent->volatiles.gastroAcid = TRUE; break;
            case 7: gBattleStruct->forecast[1] = (struct ForecastState){ .primary = TYPE_DARK, .secondary = TYPE_FIRE, .applied = TRUE }; break;
            case 8: gBattleStruct->battlerState[1].virtualMode = VIRTUAL_RAGE_OWNS_FIRE; break;
            case 9: gAiThinkingStruct->aiFlags[1] ^= AI_FLAG_OMNISCIENT; gBattleHistory->abilities[1] = ABILITY_ZEN_MODE; break;
            case 10: SetMonData(GetBattlerMon(1), MON_DATA_TERA_TYPE, &type); break;
            case 11: gBattleStruct->illusion[1].mon->level = 17; gBattlerPartyIndexes[1] = 1; break;
            }

            gBattleStruct->publicTypes[1] = initial;
            struct PublicTypeRecord events[5];
            rng_value_t rng = gRngValue;
            u32 frame = gMain.vblankCounter1;
            PublishWeatherAdaptation(1, B_WEATHER_STRONG_WINDS);
            events[0] = gBattleStruct->publicTypes[1];
            PublishPossibleWeatherLoss(1);
            events[1] = gBattleStruct->publicTypes[1];
            PublishModeType(1, TYPE_FIRE, TRUE);
            events[2] = gBattleStruct->publicTypes[1];
            PublishTerrainType(1, TYPE_ELECTRIC);
            ExpirePublicTerrain();
            events[3] = gBattleStruct->publicTypes[1];
            PublishTeraType(1, TYPE_STELLAR, FALSE);
            events[4] = gBattleStruct->publicTypes[1];
            EXPECT(!GetPublicDefense(1).certain);
            EXPECT(!GetPublicDefense(1).certain);
            EXPECT_EQ(memcmp(&events[4], &gBattleStruct->publicTypes[1], sizeof(initial)), 0);
            if (frame == gMain.vblankCounter1)
                EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
            if (i == 0)
                memcpy(expected, events, sizeof(events));
            else
                EXPECT_EQ(memcmp(expected, events, sizeof(events)), 0);
            *opponent = saved;
            gBattleStruct->forecast[1] = forecast;
            gBattleStruct->battlerState[1].virtualMode = mode;
        }
        EXPECT_EQ(expected[0].adaptation[0], TYPE_FLYING);
        EXPECT_EQ(expected[1].adaptation[0], PUBLIC_TYPE_UNKNOWN);
        EXPECT_EQ(expected[2].added, PUBLIC_TYPE_UNKNOWN);
        EXPECT_EQ(expected[3].foundation[0], PUBLIC_TYPE_UNKNOWN);
        EXPECT_EQ(expected[4].tera, TYPE_STELLAR);
    }
}

SINGLE_BATTLE_TEST("Battle Info uncertain grants and duplicate mode membership never recover hidden ownership")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        PublishAdditionalType(0, TYPE_GHOST);
        PublishModeType(0, TYPE_PSYCHIC, TRUE);
        PublishModeType(0, TYPE_PSYCHIC, FALSE);
        EXPECT_EQ(gBattleStruct->publicTypes[0].added, TYPE_GHOST);
        gBattleStruct->publicTypes[0].added = PUBLIC_TYPE_UNKNOWN;
        PublishModeType(0, TYPE_FIRE, TRUE);
        EXPECT_EQ(gBattleStruct->publicTypes[0].added, TYPE_FIRE);
        PublishModeType(0, TYPE_FIRE, FALSE);
        EXPECT_EQ(gBattleStruct->publicTypes[0].added, PUBLIC_TYPE_UNKNOWN);
        PublishTeraType(0, TYPE_DRAGON, FALSE);
        ExpectTypeProjection(gBattleStruct->publicTypes[0], TYPE_DRAGON, PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT);
        PublishTeraType(1, PUBLIC_TYPE_UNKNOWN, FALSE);
        EXPECT(!GetPublicDefense(1).certain);
    }
}

SINGLE_BATTLE_TEST("Battle Info returning Tera never borrows weather across unverified trainer mappings")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        const u32 variants[] = { BATTLE_TYPE_TWO_OPPONENTS, BATTLE_TYPE_MULTI, BATTLE_TYPE_INGAME_PARTNER, BATTLE_TYPE_LINK };
        for (u32 i = 0; i < ARRAY_COUNT(variants); i++)
        {
            gBattleTypeFlags = flags | variants[i];
            PublishWeatherAdaptation(1, B_WEATHER_RAIN_NORMAL);
            PublishTeraType(1, TYPE_STELLAR, FALSE);
            for (u32 j = 0; j < MAX_BATTLE_TRAINERS; j++)
                EXPECT_EQ(gBattleStruct->publicTeraWeather[j], TYPE_NONE);
            RetireBattlerPresentation(1);
            PublishBattlerIntroduction(1, SPECIES_GARCHOMP);
            PublishTeraType(1, TYPE_STELLAR, TRUE);
            ExpectTypeProjection(gBattleStruct->publicTypes[1], PUBLIC_TYPE_UNKNOWN, TYPE_GROUND, PUBLIC_TYPE_ABSENT);
            RetireBattlerPresentation(1);
            PublishBattlerIntroduction(1, SPECIES_GARCHOMP);
        }
        gBattleTypeFlags = flags;
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info Mimicry and Forecast keep distinct dependencies through copying in either scene")
{
    bool32 off, terrain;
    for (u32 variant = 0; variant < 2; variant++)
    {
        PARAMETRIZE { off = variant; terrain = TRUE; }
        PARAMETRIZE { off = variant; terrain = FALSE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP) { Ability(terrain ? ABILITY_MIMICRY : ABILITY_FORECAST); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, terrain ? MOVE_ELECTRIC_TERRAIN : MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_REFLECT_TYPE); }
        TURN {}
        TURN {}
        TURN {}
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponent->types[0], TYPE_DRAGON);
        EXPECT_EQ(player->types[0], terrain ? TYPE_ELECTRIC : TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID);
        ExpectTypeProjection(gBattleStruct->publicTypes[0], terrain ? TYPE_ELECTRIC : TYPE_WATER,
                             terrain ? PUBLIC_TYPE_ABSENT : TYPE_GROUND, PUBLIC_TYPE_ABSENT);
        EXPECT_EQ(GetPublicDefense(1).certain, !terrain);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info Stellar protects underlying Rage Mode through reentry and recovery in either scene")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(200); HP(80); TeraType(TYPE_STELLAR); }
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_MEW) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_RECOVER); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
        ExpectIntroductionWithTera(0, SPECIES_GARCHOMP, TYPE_STELLAR);
    }
}

SINGLE_BATTLE_TEST("Battle Info Mimicry resets the entrant independently of a prior addition or terrain link")
{
    GIVEN {
        PLAYER(SPECIES_STUNFISK_GALAR) { Ability(ABILITY_MIMICRY); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_GRASSY_TERRAIN); }
        TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_GRASS);
        EXPECT_EQ(gBattleStruct->publicTypes[0].flags, PUBLIC_TYPE_VALID | PUBLIC_TYPE_LINKED_TERRAIN);
        ExpectTypeProjection(gBattleStruct->publicTypes[0], TYPE_GRASS, PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT);
    }
}

SINGLE_BATTLE_TEST("Battle Info opposing Tera retires on faint without transferring weather to a replacement")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); TeraType(TYPE_FAIRY); HP(1); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); MOVE(player, MOVE_SWIFT); SEND_OUT(opponent, 1); }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_OPPONENT_A], TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_PLAYER], TYPE_NONE);
        ExpectIntroduction(1, SPECIES_SNORLAX);
    }
}

MULTI_BATTLE_TEST("Battle Info partner Tera announces its type without assigning a shared weather key")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PARTNER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); TeraType(TYPE_STELLAR); }
        OPPONENT_A(SPECIES_WOBBUFFET);
        OPPONENT_B(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(playerRight, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(playerRight->types[0], TYPE_WATER);
        EXPECT_EQ(GetPublicDefense(2).tera, TYPE_STELLAR);
        ExpectTypeProjection(gBattleStruct->publicTypes[2], TYPE_WATER, TYPE_GROUND, PUBLIC_TYPE_ABSENT);
        for (u32 i = 0; i < MAX_BATTLE_TRAINERS; i++)
            EXPECT_EQ(gBattleStruct->publicTeraWeather[i], TYPE_NONE);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info Illusion can break before a Tera mask or remain intact in either scene")
{
    bool32 off, reveal;
    for (u32 variant = 0; variant < 2; variant++)
    {
        PARAMETRIZE { off = variant; reveal = TRUE; }
        PARAMETRIZE { off = variant; reveal = FALSE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); TeraType(TYPE_BUG); }
        PLAYER(reveal ? SPECIES_OGERPON : SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_MEW) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(gBattleStruct->illusion[0].state, reveal ? ILLUSION_OFF : ILLUSION_ON);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], reveal ? SPECIES_ZOROARK : SPECIES_WOBBUFFET);
        ExpectIntroductionWithTera(0, reveal ? SPECIES_ZOROARK : SPECIES_WOBBUFFET, TYPE_BUG);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_BUG);
    }
}

SINGLE_BATTLE_TEST("Battle Info Forecast respects an explicit foundation and an independent copied weather pair")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_SUNNY_DAY); }
        TURN { MOVE(opponent, MOVE_TRANSFORM); }
        TURN {}
        TURN {}
        TURN {}
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
        ExpectAbsoluteType(0, TYPE_WATER);
        ExpectAbsoluteType(1, TYPE_FIRE);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info neutralized Protean preserves both introductions through AI substitution")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_GRENINJA) { Ability(ABILITY_PROTEAN); Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        ExpectIntroduction(0, SPECIES_GARCHOMP);
        ExpectIntroduction(1, SPECIES_GRENINJA);
        uq4_12_t effectiveness;
        AI_CalcDamageSaveBattlers(MOVE_THUNDERBOLT, 1, 0, &effectiveness, GIMMICK_NONE, GIMMICK_NONE);
        ExpectIntroduction(0, SPECIES_GARCHOMP);
        ExpectIntroduction(1, SPECIES_GRENINJA);
    }
}

// Sample the current image before any reshow or menu can repair the buffers.
static void ExpectSettledMaxArt(enum BattlerId battler, enum Species species, u32 personality)
{
    struct Sprite *sprite = &gSprites[gBattlerSpriteIds[battler]];
    const u8 *obj = (const u8 *)(OBJ_VRAM0 + TILE_SIZE_4BPP * sprite->oam.tileNum);
    const u8 *art = gMonSpritesGfxPtr->spritesGfx[GetBattlerPosition(battler)];
    EXPECT_EQ(gBattleStruct->publicSpecies[battler], species);
    ExpectBattleArt(battler, species, personality);
    EXPECT_EQ(memcmp(art, obj, MON_PIC_SIZE), 0);
    EXPECT(!sprite->invisible);
    EXPECT_EQ(sprite->animNum, 0);
    EXPECT_EQ((u32)sprite->oam.shape, ST_OAM_SQUARE);
    EXPECT_EQ((u32)sprite->oam.size, 3);
    EXPECT_EQ(sprite->x, GetBattlerSpriteCoord(battler, BATTLER_COORD_X));
    EXPECT_EQ(sprite->y, GetBattlerSpriteFinal_Y(battler, species, FALSE));
}

static void ExpectExpiredDisguise(enum BattlerId battler, enum Species species, bool32 shiny)
{
    struct Illusion *illusion = &gBattleStruct->illusion[battler];
    EXPECT_EQ(gBattleMons[battler].species, SPECIES_ZOROARK);
    EXPECT_EQ(illusion->state, ILLUSION_ON);
    EXPECT(illusion->mon != NULL);
    EXPECT_EQ(GetActiveGimmick(battler), GIMMICK_NONE);
    EXPECT_EQ(gBattleStruct->dynamax.dynamaxTurns[battler], 0);
    EXPECT(HasTrainerUsedGimmick(battler, GIMMICK_DYNAMAX));
    u32 pid = GetMonData(illusion->mon, MON_DATA_PERSONALITY);
    ExpectSettledMaxArt(battler, species, pid);
    const u16 *palette = GetMonSpritePalFromSpeciesAndPersonality(species, shiny, pid);
    EXPECT_EQ(memcmp(palette, &gPlttBufferUnfaded[OBJ_PLTT_ID(battler)], PLTT_SIZE_4BPP), 0);
    RestoreBattlerSpriteGfx(battler);
    ExpectBattleArt(battler, species, pid);
    ExpectRebuiltSprite(battler, species);
}

AI_DOUBLE_BATTLE_TEST("ENG-020 Max expiry keeps the original back image when the donor changes in rain")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_SNORLAX);
        PLAYER(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_MEW) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { SWITCH(playerRight, 2); MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(playerRight->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_NORMAL);
        EXPECT_EQ(playerLeft->types[0], TYPE_DARK);
        ExpectBattleArt(2, SPECIES_CASTFORM_RAINY, playerRight->personality);
        ExpectExpiredDisguise(0, SPECIES_CASTFORM_NORMAL, FALSE);
    }
}

DOUBLE_BATTLE_TEST("ENG-020 Max expiry keeps the original front image after the opposing donor changes")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_SNORLAX);
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { SWITCH(opponentRight, 2); MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(opponentLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(opponentLeft, MOVE_CELEBRATE); }
        TURN { MOVE(opponentLeft, MOVE_CELEBRATE); }
    } THEN {
        EXPECT(!(gHitMarker & HITMARKER_NO_ANIMATIONS));
        EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(GetPublicDefense(1).core[0], TYPE_NORMAL);
        ExpectExpiredDisguise(1, SPECIES_CASTFORM_NORMAL, FALSE);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-020 Max expiry restores the opposing shiny gender variant in both scenes")
{
    bool32 off, female;
    PARAMETRIZE { off = FALSE; female = TRUE; }
    PARAMETRIZE { off = TRUE; female = FALSE; }
    PARAMETRIZE { off = TRUE; female = TRUE; }
    PARAMETRIZE { off = FALSE; female = FALSE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Shiny(FALSE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_HIPPOWDON) { Ability(ABILITY_SAND_FORCE); Gender(female ? MON_FEMALE : MON_MALE); Shiny(TRUE); }
    } WHEN {
        TURN { EXPECT_MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN {}
        TURN {}
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT(gBattleStruct->illusion[1].mon != NULL);
        EXPECT_EQ(GetMonGender(gBattleStruct->illusion[1].mon), female ? MON_FEMALE : MON_MALE);
        ExpectExpiredDisguise(1, SPECIES_HIPPOWDON, TRUE);
    }
}

DOUBLE_BATTLE_TEST("ENG-020 Soaked Illusion keeps its artwork and public Water type through Ally Switch and Max expiry")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_SNORLAX);
        PLAYER(SPECIES_CASTFORM_NORMAL);
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_SOAK, target: playerLeft); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); MOVE(playerLeft, MOVE_CELEBRATE); }
        TURN { MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_SNORLAX);
        EXPECT_EQ(playerRight->types[0], TYPE_WATER);
        EXPECT_EQ(GetPublicDefense(2).core[0], TYPE_WATER);
        EXPECT_EQ(gBattleStruct->publicTeraWeather[B_TRAINER_PLAYER], TYPE_NONE);
        ExpectExpiredDisguise(2, SPECIES_CASTFORM_NORMAL, FALSE);
    }
}

SINGLE_BATTLE_TEST("ENG-020 damage during or after Max reveals the true image")
{
    bool32 during, expire;
    PARAMETRIZE { during = TRUE; expire = FALSE; }
    PARAMETRIZE { during = TRUE; expire = TRUE; }
    PARAMETRIZE { during = FALSE; expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Speed(100); }
        PLAYER(SPECIES_SNORLAX) { Speed(30); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(50); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { if (during) MOVE(opponent, MOVE_SCRATCH); }
        if (expire)
            TURN {}
        if (!during)
            TURN { MOVE(opponent, MOVE_SCRATCH); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_OFF);
        EXPECT_EQ(GetPublicDefense(0).core[0], TYPE_DARK);
        ExpectSettledMaxArt(0, SPECIES_ZOROARK, player->personality);
    }
}

SINGLE_BATTLE_TEST("ENG-020 early withdrawal during Max leaves the replacement image intact")
{
    bool32 withdraw;
    PARAMETRIZE { withdraw = FALSE; }
    PARAMETRIZE { withdraw = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (withdraw)
            TURN { SWITCH(player, 1); }
    } THEN {
        EXPECT_EQ(player->species, withdraw ? SPECIES_MEW : SPECIES_ZOROARK);
        EXPECT_EQ(GetActiveGimmick(0), withdraw ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ(gBattleStruct->illusion[0].state, withdraw ? ILLUSION_OFF : ILLUSION_ON);
        EXPECT(HasTrainerUsedGimmick(0, GIMMICK_DYNAMAX));
        ExpectSettledMaxArt(0, withdraw ? SPECIES_MEW : SPECIES_SNORLAX, 0);
    }
}

SINGLE_BATTLE_TEST("ENG-020 a new Substitute after Max expiry still conceals the disguise")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN {}
        TURN {}
        TURN { MOVE(player, MOVE_SUBSTITUTE); }
    } THEN {
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_SNORLAX);
        EXPECT(player->volatiles.substitute);
        EXPECT(gBattleSpritesDataPtr->battlerData[0].behindSubstitute);
        EXPECT_EQ(memcmp(gBattleAnimSpritePal_Substitute, &gPlttBufferUnfaded[OBJ_PLTT_ID(0)], 32), 0);
    }
}

SINGLE_BATTLE_TEST("ENG-020 genuine Gigantamax reverts to native artwork while a transformed copy stays copied")
{
    bool32 copy, expire;
    PARAMETRIZE { copy = FALSE; expire = FALSE; }
    PARAMETRIZE { copy = FALSE; expire = TRUE; }
    PARAMETRIZE { copy = TRUE; expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        if (copy)
            PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
        else
            PLAYER(SPECIES_CHARIZARD) { GigantamaxFactor(TRUE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, moveSlot: 0, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN {}
            TURN {}
        }
    } THEN {
        enum Species expected = copy ? SPECIES_GARCHOMP : expire ? SPECIES_CHARIZARD : SPECIES_CHARIZARD_GMAX;
        EXPECT_EQ(GetActiveGimmick(0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
        EXPECT_EQ((u32)player->volatiles.transformed, copy);
        EXPECT_EQ(player->species, expected);
        ExpectSettledMaxArt(0, expected, copy ? gTransformedPersonalities[0] : player->personality);
    }
}

AI_SINGLE_BATTLE_TEST("Battle Info R05 opposing Castform disguise hides Dark until legitimate reveal in both scenes")
{
    bool32 off, reveal;
    PARAMETRIZE { off = FALSE; reveal = FALSE; }
    PARAMETRIZE { off = TRUE; reveal = FALSE; }
    PARAMETRIZE { off = FALSE; reveal = TRUE; }
    PARAMETRIZE { off = TRUE; reveal = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_CASTFORM_NORMAL);
    } WHEN {
        TURN { MOVE(player, reveal ? MOVE_SCRATCH : MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponent->species, SPECIES_ZOROARK);
        EXPECT_EQ(opponent->types[0], TYPE_DARK);
        EXPECT_EQ(GetActiveGimmick(1), GIMMICK_NONE);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], reveal ? SPECIES_ZOROARK : SPECIES_CASTFORM_NORMAL);
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0], reveal ? TYPE_DARK : TYPE_NORMAL);
        EXPECT_EQ(view.icons[1], TYPE_NONE);
        EXPECT_EQ(view.indicator, TYPE_NONE);
        RestoreBattlerSpriteGfx(1);
        ExpectBattleArt(1, gBattleStruct->publicSpecies[1], 0);
        struct BattleInfoTypeSample again = SampleBattleInfoTypes(1);
        EXPECT_EQ(memcmp(&view, &again, sizeof(view)), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R05 opposing private inputs do not select icons, added membership or Tera")
{
    u32 variant = 0;
    for (u32 n = 0; n < 14; n++)
        PARAMETRIZE { variant = n; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CASTFORM_NORMAL);
    } WHEN {
        TURN { MOVE(player, MOVE_SOAK); }
        TURN { MOVE(player, MOVE_FORESTS_CURSE); }
    } THEN {
        struct BattleInfoTypeSample before = SampleBattleInfoTypes(1);
        EXPECT_EQ(before.icons[0], TYPE_WATER);
        EXPECT_EQ(before.added, INFO_FORESTS_CURSE);
        u8 assigned = TYPE_FAIRY;
        switch (variant)
        {
        case 0: opponent->species = SPECIES_GARCHOMP; break;
        case 1: opponent->types[0] = TYPE_DARK; opponent->types[2] = TYPE_GHOST; break;
        case 2: SetMonData(GetBattlerMon(1), MON_DATA_TERA_TYPE, &assigned); break;
        case 3: opponent->ability = ABILITY_FORECAST; break;
        case 4: opponent->item = ITEM_UTILITY_UMBRELLA; break;
        case 5: gBattleStruct->illusion[1].mon = &GetBattlerParty(1)[1]; break;
        case 6: gBattlerPartyIndexes[1] = 1; break;
        case 7: gBattleStruct->forecast[1] = (struct ForecastState){ .primary = TYPE_GHOST, .applied = TRUE }; break;
        case 8: gBattleStruct->battlerState[1].virtualMode = VIRTUAL_RAGE_OWNS_FIRE; break;
        case 9: opponent->volatiles.gastroAcid = TRUE; break;
        case 10: opponent->item = ITEM_ABILITY_SHIELD; break;
        case 11: gAiThinkingStruct->aiFlags[1] ^= AI_FLAG_OMNISCIENT; break;
        case 12: gBattleHistory->abilities[1] = ABILITY_ZEN_MODE; break;
        case 13: gBattleStruct->battlerState[1].virtualMode = VIRTUAL_ZEN_OWNS_PSYCHIC; break;
        }
        struct PublicTypeRecord row = gBattleStruct->publicTypes[1];
        rng_value_t rng = gRngValue;
        u32 frame = gMain.vblankCounter1;
        struct BattleInfoTypeSample after = SampleBattleInfoTypes(1);
        if (frame == gMain.vblankCounter1)
            EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
        EXPECT_EQ(memcmp(&before, &after, sizeof(before)), 0);
        EXPECT_EQ(memcmp(&row, &gBattleStruct->publicTypes[1], sizeof(row)), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R05 normalizes unknown, absent, duplicate and extra-only defensive slots")
{
    GIVEN {
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_CASTFORM_NORMAL);
        OPPONENT(SPECIES_GARCHOMP) { TeraType(TYPE_FAIRY); }
    } WHEN {
        TURN {}
    } THEN {
        // Battle scripts use the recorded controller. Exercise the actual local gate.
        u8 controller = gBattlerBattleController[0];
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(SampleBattleInfoTypes(0).icons[0], TYPE_DARK);
        gBattlerBattleController[0] = controller;
        EXPECT_EQ(gBattleStruct->publicSpecies[0], SPECIES_CASTFORM_NORMAL);
        struct PublicTypeRecord *row = &gBattleStruct->publicTypes[1];
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0], TYPE_DRAGON);
        EXPECT_EQ(view.icons[1], TYPE_GROUND);
        row->foundation[0] = PUBLIC_TYPE_UNKNOWN;
        row->added = PUBLIC_TYPE_UNKNOWN;
        view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0], TYPE_NONE);
        EXPECT_EQ(view.icons[1], TYPE_GROUND);
        EXPECT_EQ(view.text, 2);
        EXPECT_EQ(view.added, INFO_ADDED_UNKNOWN);
        row->foundation[0] = row->added = TYPE_GROUND;
        view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0], TYPE_GROUND);
        EXPECT_EQ(view.icons[1], TYPE_NONE);
        EXPECT_EQ(view.added, INFO_NONE);
        row->foundation[0] = row->foundation[1] = PUBLIC_TYPE_ABSENT;
        row->added = TYPE_GHOST;
        view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0] | view.icons[1] | view.text, 0);
        EXPECT_EQ(view.added, INFO_TRICK_OR_TREAT);
        row->added = PUBLIC_TYPE_ABSENT;
        view = SampleBattleInfoTypes(1);
        EXPECT(view.text != 0);
        EXPECT_EQ(view.added, INFO_NONE);
        row->flags = 0;
        view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0] | view.icons[1] | view.text | view.indicator | view.added, 0);
        row->flags = PUBLIC_TYPE_VALID;
        row->foundation[0] = TYPE_FIRE;
        gBattleTypeFlags |= BATTLE_TYPE_GHOST;
        EXPECT(!CanOpenBattleInfo());
        view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0] | view.icons[1] | view.text | view.indicator | view.added, 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R05 public Tera masks additions while Stellar preserves them and unknown stays neutral")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_FAIRY; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP) { TeraType(tera); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(player, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } THEN {
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.indicator, tera);
        EXPECT_EQ(view.icons[0], tera == TYPE_STELLAR ? TYPE_DRAGON : TYPE_FAIRY);
        EXPECT_EQ(view.icons[1], tera == TYPE_STELLAR ? TYPE_GROUND : TYPE_NONE);
        EXPECT_EQ(view.added, tera == TYPE_STELLAR ? INFO_TRICK_OR_TREAT : INFO_NONE);
        // Missing and ambiguous returning indicators must not recover a private assignment.
        gBattleStruct->publicTypes[1].tera = PUBLIC_TYPE_UNKNOWN;
        view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.indicator | view.icons[0] | view.icons[1], 0);
        EXPECT_EQ(view.text, 3);
        EXPECT_EQ(view.added, INFO_ADDED_UNKNOWN);
        gBattleStruct->publicTypes[1].tera = TYPE_NONE;
        EXPECT_EQ(SampleBattleInfoTypes(1).indicator, TYPE_NONE);
    }
}

MULTI_BATTLE_TEST("Battle Info R05 a nonlocal partner uses public typing even on the player side")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PARTNER(SPECIES_GARCHOMP) { TeraType(TYPE_FIRE); }
        OPPONENT_A(SPECIES_WOBBUFFET);
        OPPONENT_B(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        playerRight->types[0] = TYPE_GHOST;
        playerRight->types[2] = TYPE_PSYCHIC;
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(2);
        EXPECT_EQ(view.icons[0], TYPE_DRAGON);
        EXPECT_EQ(view.icons[1], TYPE_GROUND);
        EXPECT_EQ(view.added | view.indicator, 0);
    }
}

DOUBLE_BATTLE_TEST("Battle Info R05 Ally Switch carries the public replacement until withdrawal")
{
    bool32 leave;
    PARAMETRIZE { leave = FALSE; }
    PARAMETRIZE { leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_GARCHOMP);
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_PIKACHU);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SOAK, target: opponentLeft); }
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); }
        if (leave)
            TURN { SWITCH(opponentRight, 2); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoTypes(1).icons[0], TYPE_PSYCHIC);
        EXPECT_EQ(SampleBattleInfoTypes(3).icons[0], leave ? TYPE_ELECTRIC : TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Battle Info R05 Transform, Imposter and Reflect Type retain copied added membership")
{
    enum Move move;
    bool32 imposter;
    PARAMETRIZE { imposter = FALSE; move = MOVE_TRANSFORM; }
    PARAMETRIZE { imposter = TRUE; move = MOVE_TRANSFORM; }
    PARAMETRIZE { imposter = FALSE; move = MOVE_REFLECT_TYPE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); }
        TURN { MOVE(opponent, MOVE_FORESTS_CURSE); }
        if (imposter)
            TURN { SWITCH(opponent, 1); }
        else
            TURN { MOVE(opponent, move); }
    } THEN {
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0], TYPE_WATER);
        EXPECT_EQ(view.icons[1], TYPE_NONE);
        EXPECT_EQ(view.added, INFO_FORESTS_CURSE);
    }
}

SINGLE_BATTLE_TEST("Battle Info R05 Forecast, Mimicry and mode adaptations follow the announced changes")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_FORECAST; }
    PARAMETRIZE { ability = ABILITY_MIMICRY; }
    PARAMETRIZE { ability = ABILITY_ZEN_MODE; }
    PARAMETRIZE { ability = ABILITY_RAGE_MODE; }
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ability); MaxHP(160); HP(120); }
    } WHEN {
        TURN { MOVE(player, ability == ABILITY_FORECAST ? MOVE_RAIN_DANCE : ability == ABILITY_MIMICRY ? MOVE_ELECTRIC_TERRAIN : MOVE_DRAGON_RAGE); }
    } THEN {
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0], ability == ABILITY_FORECAST ? TYPE_WATER : ability == ABILITY_MIMICRY ? TYPE_ELECTRIC : TYPE_DRAGON);
        EXPECT_EQ(view.icons[1], ability == ABILITY_MIMICRY ? TYPE_NONE : TYPE_GROUND);
        EXPECT_EQ(view.added, ability == ABILITY_ZEN_MODE ? INFO_ADDED_PSYCHIC : ability == ABILITY_RAGE_MODE ? INFO_ADDED_FIRE : INFO_NONE);
    }
}

SINGLE_BATTLE_TEST("Battle Info R05 ordinary Max preserves Soak while genuine Gigantamax rebases its form")
{
    bool32 gmax, expire;
    PARAMETRIZE { gmax = FALSE; expire = FALSE; }
    PARAMETRIZE { gmax = FALSE; expire = TRUE; }
    PARAMETRIZE { gmax = TRUE; expire = FALSE; }
    PARAMETRIZE { gmax = TRUE; expire = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CHARIZARD) { GigantamaxFactor(gmax); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SOAK); }
        TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire)
        {
            TURN { MOVE(opponent, MOVE_CELEBRATE); }
            TURN { MOVE(opponent, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(gBattleStruct->publicSpecies[1], gmax && !expire ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.text, gmax && !expire ? 2 : 0);
        EXPECT_EQ(view.icons[0], gmax ? (expire ? TYPE_FIRE : TYPE_NONE) : TYPE_WATER);
        EXPECT_EQ(view.icons[1], gmax && expire ? TYPE_FLYING : TYPE_NONE);
    }
}
DOUBLE_BATTLE_TEST("Battle Info R05 keeps Normal at Max expiry after an opposing donor form change")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_SNORLAX);
        OPPONENT(SPECIES_CASTFORM_NORMAL) { Ability(ABILITY_FORECAST); }
    } WHEN {
        TURN { SWITCH(opponentRight, 2); MOVE(playerLeft, MOVE_RAIN_DANCE); }
        TURN { MOVE(opponentLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        TURN { MOVE(opponentLeft, MOVE_CELEBRATE); }
        TURN { MOVE(opponentLeft, MOVE_CELEBRATE); }
    } THEN {
        EXPECT(!(gHitMarker & HITMARKER_NO_ANIMATIONS));
        EXPECT_EQ(opponentRight->species, SPECIES_CASTFORM_RAINY);
        EXPECT_EQ(GetPublicDefense(1).core[0], TYPE_NORMAL);
        EXPECT_EQ(SampleBattleInfoTypes(1).icons[0], TYPE_NORMAL);
        ExpectExpiredDisguise(1, SPECIES_CASTFORM_NORMAL, FALSE);
        EXPECT_EQ(SampleBattleInfoTypes(1).icons[0], TYPE_NORMAL);
    }
}

SINGLE_BATTLE_TEST("Battle Info R05 spent Fire leaves only the remaining Flying icon")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
        OPPONENT(SPECIES_CHARIZARD);
    } WHEN {
        TURN { MOVE(opponent, MOVE_BURN_UP); }
    } THEN {
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.icons[0], TYPE_FLYING);
        EXPECT_EQ(view.icons[1] | view.added | view.text, 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R05 returning Stellar shows frozen Forecast instead of the changed private assignment")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_FORECAST); TeraType(TYPE_STELLAR); }
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        TURN { SWITCH(opponent, 1); MOVE(player, MOVE_SUNNY_DAY); }
        TURN { SWITCH(opponent, 0); }
    } THEN {
        u8 assigned = TYPE_BUG;
        SetMonData(GetBattlerMon(1), MON_DATA_TERA_TYPE, &assigned);
        struct BattleInfoTypeSample view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.indicator, TYPE_STELLAR);
        EXPECT_EQ(view.icons[0], TYPE_WATER);
        EXPECT_EQ(view.icons[1], TYPE_GROUND);
        gBattleStruct->publicTypes[1].tera = PUBLIC_TYPE_UNKNOWN;
        view = SampleBattleInfoTypes(1);
        EXPECT_EQ(view.text, 3);
        EXPECT_EQ(view.icons[0] | view.icons[1] | view.indicator, 0);
    }
}

#include "battle_message.h"
#include "pokedex.h"

void TestEffectivenessPreview(enum BattlerId attacker, enum BattlerId target);

static void PreviewSeen(enum Species species, bool32 seen)
{
    u32 bit = SpeciesToNationalPokedexNum(species) - 1;
    if (seen)
        gSaveBlock1Ptr->dexSeen[bit / 8] |= 1 << (bit % 8);
    else
        gSaveBlock1Ptr->dexSeen[bit / 8] &= ~(1 << (bit % 8));
}

static struct ChooseMoveStruct *PreviewInput(enum Move move)
{
    struct ChooseMoveStruct *info = (void *)&gBattleResources->bufferA[0][4];
    gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
    gMoveSelectionCursor[0] = 0;
    info->moves[0] = move;
    info->currentPP[0] = 10;
    for (u32 b = 1; b < gBattlersCount; b++)
        if (gBattleStruct->publicSpecies[b] != SPECIES_NONE)
            PreviewSeen(gBattleStruct->publicSpecies[b], TRUE);
    return info;
}

static void ExpectPreview(enum BattlerId target, const u8 *symbol)
{
    TestEffectivenessPreview(0, target);
    const u8 *icon = gDisplayedStringBattle + StringLength(gText_MoveInterfacePP);
    if (StringCompare(icon, symbol))
        Test_MgbaPrintf("Preview glyph %d/%d expected %d/%d", icon[0], icon[0] == EOS ? 0 : icon[1], symbol[0], symbol[0] == EOS ? 0 : symbol[1]);
    EXPECT_EQ(StringCompare(icon, symbol), 0);
}

AI_SINGLE_BATTLE_TEST("Battle Info R06 U-turn uses apparent Castform until Zoroark is revealed")
{
    bool32 reveal;
    PARAMETRIZE { reveal = FALSE; }
    PARAMETRIZE { reveal = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW) { Moves(MOVE_U_TURN, MOVE_SCRATCH, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_CASTFORM_NORMAL);
    } WHEN {
        TURN { MOVE(player, reveal ? MOVE_SCRATCH : MOVE_CELEBRATE); }
    } THEN {
        PreviewInput(MOVE_U_TURN);
        PreviewSeen(SPECIES_ZOROARK, TRUE);
        EXPECT_EQ(opponent->species, SPECIES_ZOROARK);
        EXPECT_EQ(opponent->types[0], TYPE_DARK);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], reveal ? SPECIES_ZOROARK : SPECIES_CASTFORM_NORMAL);
        EXPECT_EQ(GetPublicDefense(1).core[0], reveal ? TYPE_DARK : TYPE_NORMAL);
        ExpectPreview(MAX_BATTLERS_COUNT, reveal ? COMPOUND_STRING("{CIRCLE_DOT}") : COMPOUND_STRING("{CIRCLE_HOLLOW}"));
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 seen gate follows only the displayed disguise")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        OPPONENT(SPECIES_CASTFORM_NORMAL);
    } WHEN {
        TURN {}
    } THEN {
        PreviewInput(MOVE_U_TURN);
        PreviewSeen(SPECIES_ZOROARK, FALSE);
        ExpectPreview(1, COMPOUND_STRING("{CIRCLE_HOLLOW}"));
        PreviewSeen(SPECIES_ZOROARK, TRUE);
        PreviewSeen(SPECIES_CASTFORM_NORMAL, FALSE);
        ExpectPreview(1, COMPOUND_STRING(""));
    }
}

#define PREVIEW_CLEAR   COMPOUND_STRING("")
#define PREVIEW_NEUTRAL COMPOUND_STRING("{CIRCLE_HOLLOW}")
#define PREVIEW_SUPER   COMPOUND_STRING("{CIRCLE_DOT}")
#define PREVIEW_EXTREME COMPOUND_STRING("{STAR}")
#define PREVIEW_RESIST  COMPOUND_STRING("{TRIANGLE}")
#define PREVIEW_IMMUNE  COMPOUND_STRING("{BIG_MULT_X}")

SINGLE_BATTLE_TEST("Battle Info R06 Soak and independent Grass membership change the Electric chart")
{
    bool32 add;
    PARAMETRIZE { add = FALSE; }
    PARAMETRIZE { add = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(player, MOVE_SOAK); }
        TURN { MOVE(player, add ? MOVE_FORESTS_CURSE : MOVE_CELEBRATE); }
    } THEN {
        PreviewInput(MOVE_THUNDERBOLT);
        ExpectPreview(1, add ? PREVIEW_NEUTRAL : PREVIEW_SUPER);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 ordinary Tera masks extra Ghost while Stellar preserves it")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_FAIRY; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GARCHOMP) { TeraType(tera); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(player, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } THEN {
        PreviewInput(MOVE_SCRATCH);
        ExpectPreview(1, tera == TYPE_STELLAR ? PREVIEW_IMMUNE : PREVIEW_NEUTRAL);
        gBattleStruct->publicTypes[1].tera = PUBLIC_TYPE_UNKNOWN;
        ExpectPreview(1, PREVIEW_CLEAR);
    }
}

static void PreviewRow(u8 first, u8 second, u8 added)
{
    gBattleStruct->publicTypes[1] = (struct PublicTypeRecord){
        .foundation = {first, second}, .added = added, .flags = PUBLIC_TYPE_VALID,
    };
}

SINGLE_BATTLE_TEST("Battle Info R06 distinguishes duplicates, uncertain, extra-only, typeless and unavailable")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN {}
    } THEN {
        PreviewInput(MOVE_EMBER);
        PreviewRow(TYPE_GRASS, TYPE_GRASS, TYPE_GRASS);
        ExpectPreview(1, PREVIEW_SUPER);
        PreviewRow(TYPE_GRASS, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_ABSENT);
        ExpectPreview(1, PREVIEW_CLEAR);
        PreviewRow(TYPE_GRASS, TYPE_GRASS, PUBLIC_TYPE_UNKNOWN);
        ExpectPreview(1, PREVIEW_CLEAR);
        PreviewRow(PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT, TYPE_GRASS);
        ExpectPreview(1, PREVIEW_SUPER);
        PreviewRow(PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT, PUBLIC_TYPE_ABSENT);
        ExpectPreview(1, PREVIEW_NEUTRAL);
        gBattleStruct->publicTypes[1].flags = 0;
        ExpectPreview(1, PREVIEW_CLEAR);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 Freeze-Dry and Flying Press apply distinct chart components")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GYARADOS);
    } WHEN {
        TURN {}
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_FREEZE_DRY);
        ExpectPreview(1, PREVIEW_EXTREME);
        info->moves[0] = MOVE_FLYING_PRESS;
        PreviewRow(TYPE_FIGHTING, TYPE_FIGHTING, TYPE_FIGHTING);
        ExpectPreview(1, PREVIEW_SUPER);
        PreviewRow(TYPE_BUG, TYPE_GRASS, TYPE_BUG);
        ExpectPreview(1, PREVIEW_SUPER);
        info->moves[0] = MOVE_ABSORB;
        PreviewRow(TYPE_BUG, TYPE_GRASS, TYPE_FIRE);
        ExpectPreview(1, COMPOUND_STRING("{TRIANGLE_UPSIDE_DOWN}"));
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 inverse chart reverses immunity before move-specific overrides")
{
    GIVEN {
        FLAG_SET(B_FLAG_INVERSE_BATTLE);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GENGAR);
    } WHEN {
        TURN {}
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_SCRATCH);
        ExpectPreview(1, PREVIEW_SUPER);
        info->moves[0] = MOVE_FREEZE_DRY;
        PreviewRow(TYPE_WATER, TYPE_WATER, PUBLIC_TYPE_ABSENT);
        ExpectPreview(1, PREVIEW_SUPER);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 Gravity, Ingrain, Smack Down, airborne effects and Thousand Arrows")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_CHARIZARD);
    } WHEN {
        TURN {}
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_THOUSAND_ARROWS);
        ExpectPreview(1, PREVIEW_NEUTRAL);
        info->moves[0] = MOVE_EARTHQUAKE;
        ExpectPreview(1, PREVIEW_IMMUNE);
        gFieldStatuses |= STATUS_FIELD_GRAVITY;
        ExpectPreview(1, PREVIEW_SUPER);
        gFieldStatuses &= ~STATUS_FIELD_GRAVITY;
        opponent->volatiles.root = TRUE;
        ExpectPreview(1, PREVIEW_SUPER);
        opponent->volatiles.root = FALSE;
        opponent->volatiles.smackDown = TRUE;
        ExpectPreview(1, PREVIEW_SUPER);
        opponent->volatiles.smackDown = FALSE;
        PreviewRow(TYPE_FIRE, TYPE_FIRE, PUBLIC_TYPE_ABSENT);
        opponent->volatiles.magnetRiseTimer = 1;
        ExpectPreview(1, PREVIEW_IMMUNE);
        opponent->volatiles.magnetRiseTimer = 0;
        opponent->volatiles.telekinesis = TRUE;
        ExpectPreview(1, PREVIEW_IMMUNE);
        opponent->volatiles.telekinesis = FALSE;
        ExpectPreview(1, PREVIEW_SUPER);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 Strong Winds, Tar Shot, Foresight and Miracle Eye are component specific")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_GYARADOS);
    } WHEN {
        TURN {}
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_THUNDERBOLT);
        ExpectPreview(1, PREVIEW_EXTREME);
        gBattleWeather = B_WEATHER_STRONG_WINDS;
        ExpectPreview(1, PREVIEW_SUPER);
        info->moves[0] = MOVE_EMBER;
        opponent->volatiles.tarShot = TRUE;
        ExpectPreview(1, PREVIEW_NEUTRAL);
        PreviewRow(TYPE_GHOST, TYPE_GHOST, PUBLIC_TYPE_ABSENT);
        info->moves[0] = MOVE_SCRATCH;
        ExpectPreview(1, PREVIEW_IMMUNE);
        opponent->volatiles.foresight = TRUE;
        ExpectPreview(1, PREVIEW_NEUTRAL);
        PreviewRow(TYPE_DARK, TYPE_DARK, PUBLIC_TYPE_ABSENT);
        info->moves[0] = MOVE_PSYCHIC;
        ExpectPreview(1, PREVIEW_IMMUNE);
        opponent->volatiles.miracleEye = TRUE;
        ExpectPreview(1, PREVIEW_NEUTRAL);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 Weather Ball, Terrain Pulse, Judgment and Revelation Dance use local inputs")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); Item(ITEM_SPLASH_PLATE); }
        OPPONENT(SPECIES_RHYHORN);
    } WHEN {
        TURN {}
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_WEATHER_BALL);
        ExpectPreview(1, PREVIEW_RESIST);
        gBattleWeather = B_WEATHER_RAIN_NORMAL;
        ExpectPreview(1, PREVIEW_EXTREME);
        info->moves[0] = MOVE_TERRAIN_PULSE;
        gFieldTimers.terrain = B_TERRAIN_ELECTRIC;
        ExpectPreview(1, PREVIEW_IMMUNE);
        info->moves[0] = MOVE_JUDGMENT;
        ExpectPreview(1, PREVIEW_EXTREME);
        info->moves[0] = MOVE_REVELATION_DANCE;
        ExpectPreview(1, PREVIEW_NEUTRAL);
        info->moves[0] = MOVE_HYPER_VOICE;
        player->ability = ABILITY_LIQUID_VOICE;
        ExpectPreview(1, PREVIEW_EXTREME);
        player->ability = ABILITY_REFRIGERATE;
        ExpectPreview(1, PREVIEW_SUPER);
        EXPECT_EQ(!!gBattleStruct->battlerState[0].ateBoost, FALSE);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 Max Moves and Z-Moves discard Freeze-Dry chart rules")
{
    bool32 max;
    PARAMETRIZE { max = FALSE; }
    PARAMETRIZE { max = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Item(max ? ITEM_NONE : ITEM_ICIUM_Z); Moves(MOVE_FREEZE_DRY, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SQUIRTLE);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_FREEZE_DRY);
        ExpectPreview(1, PREVIEW_SUPER);
        gBattleStruct->gimmick.usableGimmick[0] = max ? GIMMICK_DYNAMAX : GIMMICK_Z_MOVE;
        gBattleStruct->gimmick.toActivate = 1;
        ExpectPreview(1, PREVIEW_RESIST);
        info->moves[0] = MOVE_CELEBRATE;
        ExpectPreview(1, PREVIEW_CLEAR);
        gBattleStruct->gimmick.toActivate = 0;
        info->moves[0] = MOVE_FREEZE_DRY;
        ExpectPreview(1, PREVIEW_SUPER);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 selected and active Tera Blast use local type and public Stellar membership")
{
    bool32 active, stellar;
    PARAMETRIZE { active = FALSE; stellar = FALSE; }
    PARAMETRIZE { active = TRUE; stellar = FALSE; }
    PARAMETRIZE { active = FALSE; stellar = TRUE; }
    PARAMETRIZE { active = TRUE; stellar = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { TeraType(stellar ? TYPE_STELLAR : TYPE_ICE); }
        OPPONENT(SPECIES_GARCHOMP) { TeraType(TYPE_STELLAR); }
    } WHEN {
        if (active)
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        else
            TURN {}
    } THEN {
        PreviewInput(MOVE_TERA_BLAST);
        if (!active)
        {
            ExpectPreview(1, PREVIEW_NEUTRAL);
            gBattleStruct->gimmick.usableGimmick[0] = GIMMICK_TERA;
            gBattleStruct->gimmick.toActivate = 1;
        }
        ExpectPreview(1, stellar ? PREVIEW_NEUTRAL : PREVIEW_EXTREME);
        gBattleStruct->publicTypes[1].tera = TYPE_STELLAR;
        ExpectPreview(1, PREVIEW_EXTREME);
        gBattleStruct->publicTypes[1].tera = TYPE_WATER;
        ExpectPreview(1, stellar ? PREVIEW_SUPER : PREVIEW_RESIST);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 selected Mega Evolution does not simulate Pixilate")
{
    GIVEN {
        PLAYER(SPECIES_GARDEVOIR) { Ability(ABILITY_SYNCHRONIZE); Item(ITEM_GARDEVOIRITE); }
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        PreviewInput(MOVE_HYPER_VOICE);
        gBattleStruct->gimmick.usableGimmick[0] = GIMMICK_MEGA;
        gBattleStruct->gimmick.toActivate = 1;
        ExpectPreview(1, PREVIEW_NEUTRAL);
    }
}

DOUBLE_BATTLE_TEST("Battle Info R06 target selection, aggregate, absent and fainted foes and public partner")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_BULBASAUR);
        OPPONENT(SPECIES_SQUIRTLE);
        OPPONENT(SPECIES_CHARMANDER);
    } WHEN {
        TURN {}
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_WATER_GUN);
        ExpectPreview(MAX_BATTLERS_COUNT, PREVIEW_SUPER);
        ExpectPreview(1, PREVIEW_RESIST);
        ExpectPreview(3, PREVIEW_SUPER);
        gBattleStruct->publicTypes[3].added = PUBLIC_TYPE_UNKNOWN;
        ExpectPreview(MAX_BATTLERS_COUNT, PREVIEW_CLEAR);
        ExpectPreview(1, PREVIEW_RESIST);
        ExpectPreview(3, PREVIEW_CLEAR);
        gAbsentBattlerFlags |= 1 << 3;
        ExpectPreview(MAX_BATTLERS_COUNT, PREVIEW_RESIST);
        gAbsentBattlerFlags &= ~(1 << 3);
        opponentRight->hp = 0;
        ExpectPreview(MAX_BATTLERS_COUNT, PREVIEW_RESIST);
        ExpectPreview(3, PREVIEW_CLEAR);
        gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER_PARTNER;
        playerRight->types[0] = TYPE_FIRE;
        ExpectPreview(2, PREVIEW_RESIST);
        info->moves[0] = MOVE_POLLEN_PUFF;
        ExpectPreview(2, PREVIEW_CLEAR);
        ExpectPreview(0, PREVIEW_CLEAR);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 move cursor, invalid slots, zero PP, Ghost and unsupported formats clear the glyph")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_SQUIRTLE);
    } WHEN {
        TURN {}
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_THUNDERBOLT);
        info->moves[1] = MOVE_NONE;
        info->currentPP[1] = 10;
        ExpectPreview(1, PREVIEW_SUPER);
        gMoveSelectionCursor[0] = 1;
        ExpectPreview(1, PREVIEW_CLEAR);
        info->moves[1] = MOVE_CELEBRATE;
        ExpectPreview(1, PREVIEW_CLEAR);
        gMoveSelectionCursor[0] = 0;
        ExpectPreview(1, PREVIEW_SUPER);
        info->currentPP[0] = 0;
        ExpectPreview(1, PREVIEW_CLEAR);
        info->currentPP[0] = 1;
        u32 flags = gBattleTypeFlags;
        gBattleTypeFlags = flags | BATTLE_TYPE_GHOST;
        ExpectPreview(1, PREVIEW_CLEAR);
        gBattleTypeFlags = flags | BATTLE_TYPE_SAFARI;
        ExpectPreview(1, PREVIEW_CLEAR);
        gBattleTypeFlags = flags | BATTLE_TYPE_CATCH_TUTORIAL;
        ExpectPreview(1, PREVIEW_CLEAR);
        gBattleTypeFlags = flags;
        ExpectPreview(1, PREVIEW_SUPER);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 private defender changes cannot affect glyph or clearing")
{
    u32 variant = 0;
    for (u32 n = 0; n < 18; n++)
        PARAMETRIZE { variant = n; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); TeraType(TYPE_FIRE); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CASTFORM_NORMAL);
    } WHEN {
        TURN { MOVE(player, MOVE_SOAK); }
    } THEN {
        struct ChooseMoveStruct *info = PreviewInput(MOVE_THUNDERBOLT);
        ExpectPreview(1, PREVIEW_SUPER);
        u8 assigned = TYPE_GROUND;
        switch (variant)
        {
        case 0: opponent->species = SPECIES_GARCHOMP; break;
        case 1: opponent->types[0] = TYPE_GROUND; break;
        case 2: SetMonData(GetBattlerMon(1), MON_DATA_TERA_TYPE, &assigned); break;
        case 3: opponent->ability = ABILITY_VOLT_ABSORB; break;
        case 4: opponent->item = ITEM_WACAN_BERRY; break;
        case 5: gBattleStruct->illusion[1].mon = &GetBattlerParty(1)[1]; break;
        case 6: gBattlerPartyIndexes[1] = 1; break;
        case 7: gBattleStruct->forecast[1] = (struct ForecastState){ .primary = TYPE_GROUND, .applied = TRUE }; break;
        case 8: gBattleStruct->battlerState[1].virtualMode = VIRTUAL_RAGE_OWNS_FIRE; break;
        case 9: opponent->volatiles.gastroAcid = TRUE; break;
        case 10: opponent->item = ITEM_ABILITY_SHIELD; break;
        case 11: gAiThinkingStruct->aiFlags[1] ^= AI_FLAG_OMNISCIENT; break;
        case 12: gBattleHistory->abilities[1] = ABILITY_VOLT_ABSORB; break;
        case 13: opponent->hp = 1; break;
        case 14: opponent->ability = ABILITY_TERA_SHELL; break;
        case 15: opponent->ability = ABILITY_LEVITATE; break;
        case 16: opponent->item = ITEM_AIR_BALLOON; break;
        case 17: opponent->ability = ABILITY_WONDER_GUARD; break;
        }
        ExpectPreview(1, PREVIEW_SUPER);
        info->moves[0] = MOVE_EARTHQUAKE;
        ExpectPreview(1, PREVIEW_NEUTRAL);
        gBattleStruct->publicTypes[1].added = PUBLIC_TYPE_UNKNOWN;
        ExpectPreview(1, PREVIEW_CLEAR);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 repeated local conversion previews preserve state, attribution, dex and RNG")
{
    GIVEN {
        PLAYER(SPECIES_SYLVEON) { Ability(ABILITY_PIXILATE); }
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN {}
    } THEN {
        PreviewInput(MOVE_HYPER_VOICE);
        struct BattleStruct *before = Alloc(sizeof(*before));
        *before = *gBattleStruct;
        struct BattleHistory history = *gBattleHistory;
        enum Ability ability = gLastUsedAbility;
        enum Item item = gLastUsedItem;
        gPotentialItemEffectBattler = B_BATTLER_1;
        u8 *dex = Alloc(2 * NUM_DEX_FLAG_BYTES);
        memcpy(dex, gSaveBlock1Ptr->dexSeen, NUM_DEX_FLAG_BYTES);
        memcpy(dex + NUM_DEX_FLAG_BYTES, gSaveBlock1Ptr->dexCaught, NUM_DEX_FLAG_BYTES);
        bool32 sameFrame = FALSE;
        for (u32 repeat = 0; repeat < 4; repeat++)
        {
            u32 frame = gMain.vblankCounter1;
            rng_value_t rng = gRngValue;
            ExpectPreview(MAX_BATTLERS_COUNT, PREVIEW_SUPER);
            if (frame == gMain.vblankCounter1)
            {
                sameFrame = TRUE;
                EXPECT_EQ(memcmp(&rng, &gRngValue, sizeof(rng)), 0);
            }
        }
        EXPECT(sameFrame);
        EXPECT_EQ(memcmp(dex, gSaveBlock1Ptr->dexSeen, NUM_DEX_FLAG_BYTES), 0);
        EXPECT_EQ(memcmp(dex + NUM_DEX_FLAG_BYTES, gSaveBlock1Ptr->dexCaught, NUM_DEX_FLAG_BYTES), 0);
        EXPECT_EQ(memcmp(&history, gBattleHistory, sizeof(history)), 0);
        EXPECT_EQ(memcmp(before, gBattleStruct, sizeof(*before)), 0);
        EXPECT_EQ(gPotentialItemEffectBattler, B_BATTLER_1);
        EXPECT_EQ(gLastUsedAbility, ability);
        EXPECT_EQ(gLastUsedItem, item);
        Free(dex);
        Free(before);
    }
}

DOUBLE_BATTLE_TEST("Battle Info R06 Ally Switch and subsequent replacement refresh both target rows")
{
    bool32 replace;
    PARAMETRIZE { replace = FALSE; }
    PARAMETRIZE { replace = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_SQUIRTLE);
        OPPONENT(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_SANDSHREW);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_ALLY_SWITCH); }
        if (replace)
            TURN { SWITCH(opponentRight, 2); }
    } THEN {
        PreviewInput(MOVE_THUNDERBOLT);
        EXPECT_EQ(gBattleStruct->publicSpecies[1], SPECIES_CHARMANDER);
        EXPECT_EQ(gBattleStruct->publicSpecies[3], replace ? SPECIES_SANDSHREW : SPECIES_SQUIRTLE);
        ExpectPreview(1, PREVIEW_NEUTRAL);
        ExpectPreview(3, replace ? PREVIEW_IMMUNE : PREVIEW_SUPER);
        ExpectPreview(MAX_BATTLERS_COUNT, replace ? PREVIEW_NEUTRAL : PREVIEW_SUPER);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 active Dynamax keeps the offered Ice chart after Max Guard")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Moves(MOVE_FREEZE_DRY, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SQUIRTLE);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
    } THEN {
        EXPECT_EQ(GetActiveGimmick(0), GIMMICK_DYNAMAX);
        PreviewInput(MOVE_FREEZE_DRY);
        ExpectPreview(1, PREVIEW_RESIST);
    }
}

// Exercise the production composer at settled battle boundaries.
u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label);
bool32 SampleBattleInfoCapacity(void);

SINGLE_BATTLE_TEST("Battle Info R04 live native and universal modes distinguish form and owned typing")
{
    bool32 rage, native;
    PARAMETRIZE { rage = FALSE; native = FALSE; }
    PARAMETRIZE { rage = TRUE; native = FALSE; }
    PARAMETRIZE { rage = FALSE; native = TRUE; }
    PARAMETRIZE { rage = TRUE; native = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(!native ? SPECIES_GARCHOMP : rage ? SPECIES_DARMANITAN_GALAR_STANDARD : SPECIES_DARMANITAN_STANDARD) {
            Ability(rage ? ABILITY_RAGE_MODE : ABILITY_ZEN_MODE);
            HP(1);
        }
    } WHEN {
        TURN {}
    } THEN {
        if (native)
            EXPECT_EQ(gBattleStruct->publicSpecies[1], rage ? SPECIES_DARMANITAN_GALAR_ZEN : SPECIES_DARMANITAN_ZEN);
        EXPECT_EQ(SampleBattleInfoEffect(1, rage ? INFO_NATIVE_RAGE : INFO_NATIVE_ZEN), native);
        EXPECT_EQ(SampleBattleInfoEffect(1, rage ? INFO_RAGE : INFO_ZEN), !native);
        EXPECT_EQ(SampleBattleInfoEffect(1, rage ? INFO_ADDED_FIRE : INFO_ADDED_PSYCHIC), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R04 live copies have independent Psychic membership without mode attribution")
{
    u32 copy = 0;
    for (u32 n = 0; n < 3; n++)
        PARAMETRIZE { copy = n; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); MaxHP(160); HP(120); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX);
        OPPONENT(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        if (copy == 2)
            TURN { SWITCH(opponent, 1); }
        else
            TURN { MOVE(opponent, copy ? MOVE_TRANSFORM : MOVE_REFLECT_TYPE); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_TRANSFORMED), copy != 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_ADDED_PSYCHIC), 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_ZEN), 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_ZEN_STATS), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R04 live local mode distinguishes displacement, Tera masking and suppression")
{
    u32 path = 0;
    for (u32 n = 0; n < 4; n++)
        PARAMETRIZE { path = n; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(160); HP(120); TeraType(TYPE_WATER); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(opponent, MOVE_DRAGON_RAGE); }
        if (path == 1)
            TURN { MOVE(opponent, MOVE_FORESTS_CURSE); }
        if (path == 2)
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        if (path == 3)
            TURN { MOVE(opponent, MOVE_GASTRO_ACID); }
    } THEN {
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_RAGE), path == 0 || path == 3);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_RAGE_STATS), path == 1 || path == 2);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_ADDED_FIRE), 0);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_FORESTS_CURSE), path == 1);
        EXPECT(!player->volatiles.gastroAcid);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_NO_ABILITY), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R04 live Gastro Acid displays Ability Suppressed until replacement")
{
    bool32 replace;
    PARAMETRIZE { replace = FALSE; }
    PARAMETRIZE { replace = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SNORLAX);
        OPPONENT(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); }
        OPPONENT(SPECIES_GARCHOMP);
    } WHEN {
        TURN { MOVE(player, MOVE_GASTRO_ACID); }
        if (replace)
            TURN { SWITCH(opponent, 1); }
    } THEN {
        EXPECT_EQ(!!opponent->volatiles.gastroAcid, !replace);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_NO_ABILITY), !replace);
    }
}

SINGLE_BATTLE_TEST("Battle Info R04 live Neutralizing Gas and Substitute have no individual suppression or HP timer")
{
    GIVEN {
        PLAYER(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUBSTITUTE); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_GAS), 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_GAS), 1);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_NO_ABILITY), 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SUBSTITUTE), 1);
        opponent->volatiles.substituteHP = 1;
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SUBSTITUTE), 1);
    }
}

SINGLE_BATTLE_TEST("Battle Info R04 live Slow Start counts down locally and expires without a remote timer")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_REGIGIGAS) { Ability(ABILITY_SLOW_START); }
        OPPONENT(SPECIES_REGIGIGAS) { Ability(ABILITY_SLOW_START); }
    } WHEN {
        TURN {}
        if (expire)
        {
            TURN {}
            TURN {}
            TURN {}
            TURN {}
        }
    } THEN {
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_SLOW_START), expire ? 0 : 45);
        EXPECT_EQ(SampleBattleInfoEffect(1, INFO_SLOW_START), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R04 live Dynamax and Gigantamax count down through expiry or withdrawal")
{
    u32 path = 0;
    bool32 gmax = FALSE;
    for (u32 n = 0; n < 4; n++)
    {
        PARAMETRIZE { path = n; gmax = FALSE; }
        PARAMETRIZE { path = n; gmax = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_CHARIZARD) { GigantamaxFactor(gmax); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (path == 3)
            TURN { SWITCH(opponent, 1); }
        else if (path)
            TURN { MOVE(opponent, MOVE_CELEBRATE); }
        if (path == 2)
            TURN { MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(SampleBattleInfoEffect(1, gmax ? INFO_GIGANTAMAX : INFO_DYNAMAX), path == 0 ? 23 : path == 1 ? 13 : 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, gmax ? INFO_DYNAMAX : INFO_GIGANTAMAX), 0);
    }
}

AI_DOUBLE_BATTLE_TEST("Battle Info R04 live Ally Switch moves the Dynamax effect in both scenes")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); Moves(MOVE_CELEBRATE); }
        PLAYER(SPECIES_SNORLAX) { Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_MAGIC_BOUNCE); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); MOVE(playerRight, MOVE_CELEBRATE); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_ALLY_SWITCH); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_DYNAMAX), 0);
        EXPECT_EQ(SampleBattleInfoEffect(2, INFO_DYNAMAX), 13);
    }
}

MULTI_BATTLE_TEST("Battle Info R04 nonlocal partner names do not authorize mode or timer access")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PARTNER(SPECIES_GARCHOMP) { Ability(ABILITY_SLOW_START); Item(ITEM_LEFTOVERS); }
        OPPONENT_A(SPECIES_WOBBUFFET);
        OPPONENT_B(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        gBattlerBattleController[2] = BATTLE_CONTROLLER_PLAYER_PARTNER;
        EXPECT(playerRight->volatiles.slowStartTimer);
        EXPECT_EQ(SampleBattleInfoEffect(2, INFO_SLOW_START), 0);
        // Synthetic uncertainty and private ownership perturbation.
        gBattleStruct->publicTypes[2].added = PUBLIC_TYPE_UNKNOWN;
        gBattleStruct->publicTypes[2].flags |= PUBLIC_TYPE_UNRESOLVED;
        gBattleStruct->battlerState[2].virtualMode = VIRTUAL_RAGE_OWNS_FIRE;
        EXPECT_EQ(SampleBattleInfoEffect(2, INFO_ADDED_UNKNOWN), 1);
        EXPECT_EQ(SampleBattleInfoEffect(2, INFO_RAGE), 0);
        EXPECT_EQ(SampleBattleInfoEffect(2, INFO_RAGE_STATS), 0);
    }
}

SINGLE_BATTLE_TEST("Battle Info R04 capacity and six-row cursor limits survive repeated composition")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN {}
    } THEN {
        EXPECT(SampleBattleInfoCapacity());
    }
}

#include "battle_anim.h"

// Compare both graphics destinations with an independent decode before reshow.
static void ExpectSwitchArt(enum BattlerId battler, enum Species apparent, u32 dollHP)
{
    u32 id = gBattlerSpriteIds[battler];
    EXPECT(id < MAX_SPRITES);
    const struct Sprite *sprite = &gSprites[id];
    const struct BattleSpriteInfo *info = &gBattleSpritesDataPtr->battlerData[battler];
    EXPECT_EQ(gBattleStruct->publicSpecies[battler], apparent);
    EXPECT_EQ(GetPublicDefense(battler).core[0], GetSpeciesType(apparent, 0));
    EXPECT_EQ(!!gBattleMons[battler].volatiles.substitute, dollHP != 0);
    EXPECT_EQ((u32)gBattleMons[battler].volatiles.substituteHP, dollHP);
    EXPECT_EQ(!!info->behindSubstitute, dollHP != 0);
    EXPECT(sprite->inUse && !sprite->invisible);
    EXPECT_EQ((u32)sprite->oam.shape, ST_OAM_SQUARE);
    EXPECT_EQ((u32)sprite->oam.size, 3);
    EXPECT_EQ((u32)sprite->oam.paletteNum, battler);
    EXPECT_EQ(sprite->animNum, 0);
    EXPECT_EQ(sprite->x + sprite->x2, GetBattlerSpriteCoord(battler, BATTLER_COORD_X));
    EXPECT_EQ(sprite->y + sprite->y2, dollHP ? GetSubstituteSpriteDefault_Y(battler) : GetBattlerSpriteFinal_Y(battler, apparent, FALSE));

    u8 *expected = AllocZeroed(MON_PIC_SIZE * MAX_MON_PIC_FRAMES);
    EXPECT(expected != NULL);
    const u16 *palette;
    if (dollHP)
    {
        DecompressDataWithHeaderWram(IsOnPlayerSide(battler) ? gBattleAnimSpriteGfx_SubstituteBack : gBattleAnimSpriteGfx_Substitute, expected);
        palette = gBattleAnimSpritePal_Substitute;
    }
    else
    {
        HandleLoadSpecialPokePic(!IsOnPlayerSide(battler), expected, apparent, 0);
        palette = GetMonSpritePalFromSpeciesAndPersonality(apparent, FALSE, 0);
    }
    const u8 *obj = (const u8 *)(OBJ_VRAM0 + TILE_SIZE_4BPP * sprite->oam.tileNum);
    bool32 ramMatches = !memcmp(expected, gMonSpritesGfxPtr->spritesGfx[GetBattlerPosition(battler)], MON_PIC_SIZE);
    bool32 objMatches = !memcmp(expected, obj, MON_PIC_SIZE);
    Free(expected);
    EXPECT(ramMatches);
    EXPECT(objMatches);
    for (u32 color = 0; color < 16; color++)
    {
        u16 value = palette[color];
        if (!dollHP && gBattleMons[battler].volatiles.transformed)
        {
            // Transform blends each five-bit channel 6/16 toward white.
            for (u32 shift = 0; shift < 15; shift += 5)
                value += ((31 - ((value >> shift) & 31)) * 6 / 16) << shift;
        }
        EXPECT_EQ(gPlttBufferUnfaded[OBJ_PLTT_ID(battler) + color], value);
    }
    EXPECT(!info->flag_x8);
    EXPECT(!gBattleSpritesDataPtr->healthBoxesData[battler].specialAnimActive);
    EXPECT(!gAnimScriptActive && !gAnimVisualTaskCount);
    EXPECT_EQ(SampleBattleInfoEffect(battler, INFO_SUBSTITUTE), dollHP != 0);
}

AI_DOUBLE_BATTLE_TEST("ENG-014 Shed Tail Blissey and Mew keep both dolls through Ally Switch in both scenes")
{
    bool32 off, reverse;
    PARAMETRIZE { off = FALSE; reverse = FALSE; }
    PARAMETRIZE { off = TRUE; reverse = FALSE; }
    PARAMETRIZE { off = FALSE; reverse = TRUE; }
    PARAMETRIZE { off = TRUE; reverse = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); Speed(200); MaxHP(160); HP(160); Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH, MOVE_SUBSTITUTE); }
        PLAYER(SPECIES_CYCLIZAR) { Ability(ABILITY_SHED_SKIN); Speed(300); MaxHP(200); HP(200); Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH, MOVE_SHED_TAIL); }
        PLAYER(SPECIES_BLISSEY) { Ability(ABILITY_NATURAL_CURE); Speed(100); Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); Speed(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX) { Ability(ABILITY_THICK_FAT); Speed(40); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerRight, MOVE_SHED_TAIL); SEND_OUT(playerRight, 2); MOVE(playerLeft, MOVE_SUBSTITUTE); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); MOVE(playerRight, MOVE_CELEBRATE); }
        if (reverse)
        {
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
            TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); MOVE(playerLeft, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        enum BattlerId mew = reverse ? 0 : 2;
        enum BattlerId blissey = reverse ? 2 : 0;
        EXPECT_EQ(gBattleMons[mew].species, SPECIES_MEW);
        EXPECT_EQ(gBattleMons[blissey].species, SPECIES_BLISSEY);
        EXPECT_EQ(gBattleMons[mew].types[0], TYPE_PSYCHIC);
        EXPECT_EQ(gBattleMons[blissey].types[0], TYPE_NORMAL);
        EXPECT_EQ(gBattlerPartyIndexes[mew], 0);
        EXPECT_EQ(gBattlerPartyIndexes[blissey], 2);
        EXPECT_EQ(gBattleMons[mew].hp, 120);
        EXPECT_EQ(gBattleMons[blissey].hp, gBattleMons[blissey].maxHP);
        ExpectSwitchArt(mew, SPECIES_MEW, 40);
        ExpectSwitchArt(blissey, SPECIES_BLISSEY, 50);
    }
}

DOUBLE_BATTLE_TEST("ENG-014 Ally Switch preserves each Substitute combination on both sides")
{
    bool32 foe = FALSE;
    u32 mask = 0;
    for (u32 n = 0; n < 4; n++)
    {
        PARAMETRIZE { foe = FALSE; mask = n; }
        PARAMETRIZE { foe = TRUE; mask = n; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW) { MaxHP(160); HP(160); Speed(150); }
        PLAYER(SPECIES_SNORLAX) { MaxHP(200); HP(200); Speed(100); }
        OPPONENT(SPECIES_SNORLAX) { MaxHP(200); HP(200); Speed(50); }
        OPPONENT(SPECIES_MEW) { MaxHP(160); HP(160); Speed(200); }
    } WHEN {
        if (foe)
        {
            TURN { MOVE(opponentRight, mask & 1 ? MOVE_SUBSTITUTE : MOVE_CELEBRATE); MOVE(opponentLeft, mask & 2 ? MOVE_SUBSTITUTE : MOVE_CELEBRATE); }
            TURN { MOVE(opponentRight, MOVE_ALLY_SWITCH); MOVE(opponentLeft, MOVE_CELEBRATE); }
        }
        else
        {
            TURN { MOVE(playerLeft, mask & 1 ? MOVE_SUBSTITUTE : MOVE_CELEBRATE); MOVE(playerRight, mask & 2 ? MOVE_SUBSTITUTE : MOVE_CELEBRATE); }
            TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); MOVE(playerRight, MOVE_CELEBRATE); }
        }
    } THEN {
        enum BattlerId user = foe ? 1 : 2;
        enum BattlerId partner = foe ? 3 : 0;
        EXPECT_EQ(gBattleMons[user].species, SPECIES_MEW);
        EXPECT_EQ(gBattleMons[partner].species, SPECIES_SNORLAX);
        EXPECT_EQ(gBattleMons[user].types[0], TYPE_PSYCHIC);
        EXPECT_EQ(gBattleMons[partner].types[0], TYPE_NORMAL);
        ExpectSwitchArt(user, SPECIES_MEW, mask & 1 ? 40 : 0);
        ExpectSwitchArt(partner, SPECIES_SNORLAX, mask & 2 ? 50 : 0);
    }
}

DOUBLE_BATTLE_TEST("ENG-014 breaking a moved Substitute or replacing its owner restores the right back sprite")
{
    u32 path = 0;
    for (u32 n = 0; n < 3; n++)
        PARAMETRIZE { path = n; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW) { MaxHP(160); HP(160); Speed(200); Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH, MOVE_SUBSTITUTE, MOVE_MEMENTO); }
        PLAYER(SPECIES_SNORLAX) { Speed(150); Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH, MOVE_SUBSTITUTE, MOVE_MEMENTO); }
        PLAYER(SPECIES_PSYDUCK) { Ability(ABILITY_CLOUD_NINE); Speed(125); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_RUN_AWAY); Speed(100); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_RUN_AWAY); Speed(50); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUBSTITUTE); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); MOVE(playerRight, MOVE_CELEBRATE); }
        if (path == 0)
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); MOVE(opponentLeft, MOVE_DRAGON_RAGE, target: playerRight); }
        if (path == 1)
            TURN { SWITCH(playerRight, 2); MOVE(playerLeft, MOVE_CELEBRATE); }
        if (path == 2)
            TURN { MOVE(playerRight, MOVE_MEMENTO, target: opponentLeft); MOVE(playerLeft, MOVE_CELEBRATE); SEND_OUT(playerRight, 2); }
    } THEN {
        EXPECT_EQ(playerRight->species, path ? SPECIES_PSYDUCK : SPECIES_MEW);
        if (!path)
            EXPECT_EQ(playerRight->hp, 120);
        ExpectSwitchArt(2, path ? SPECIES_PSYDUCK : SPECIES_MEW, 0);
        ExpectSwitchArt(0, SPECIES_SNORLAX, 0);
    }
}

DOUBLE_BATTLE_TEST("ENG-014 failed Ally Switch leaves the surviving user's doll in place")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW) { MaxHP(160); HP(160); }
        PLAYER(SPECIES_SNORLAX) { HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_WYNAUT);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUBSTITUTE); MOVE(opponentLeft, MOVE_SCRATCH, target: playerRight); }
        TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); }
    } SCENE {
        NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_ALLY_SWITCH, playerLeft);
        MESSAGE("But it failed!");
    } THEN {
        EXPECT_EQ(playerRight->hp, 0);
        ExpectSwitchArt(0, SPECIES_MEW, 40);
    }
}

DOUBLE_BATTLE_TEST("ENG-014 a moved doll leaves its partner's Illusion, Transform or native form intact")
{
    u32 path = 0;
    for (u32 n = 0; n < 3; n++)
        PARAMETRIZE { path = n; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MEW) { MaxHP(160); HP(160); Speed(200); }
        PLAYER(path == 0 ? SPECIES_ZOROARK : path == 1 ? SPECIES_DITTO : SPECIES_DARMANITAN) {
            Ability(path == 0 ? ABILITY_ILLUSION : path == 1 ? ABILITY_LIMBER : ABILITY_ZEN_MODE);
            HP(80); MaxHP(200); Speed(150);
        }
        PLAYER(SPECIES_CASTFORM_NORMAL) { Speed(125); }
        OPPONENT(SPECIES_SNORLAX) { Speed(100); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_PSYDUCK) { Speed(50); }
    } WHEN {
        TURN {
            MOVE(playerLeft, MOVE_SUBSTITUTE);
            if (path == 1)
                MOVE(playerRight, MOVE_TRANSFORM, target: opponentLeft);
            else
                MOVE(playerRight, MOVE_CELEBRATE);
        }
        TURN {
            MOVE(playerLeft, MOVE_ALLY_SWITCH);
            if (path == 1)
                MOVE(playerRight, moveSlot: 0, target: opponentLeft);
            else
                MOVE(playerRight, MOVE_CELEBRATE);
        }
    } THEN {
        if (path == 0)
            EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        if (path == 1)
            EXPECT(playerLeft->volatiles.transformed);
        if (path == 2)
            EXPECT_EQ(playerLeft->species, SPECIES_DARMANITAN_ZEN);
        ExpectSwitchArt(0, path == 0 ? SPECIES_CASTFORM_NORMAL : path == 1 ? SPECIES_SNORLAX : SPECIES_DARMANITAN_ZEN, 0);
        ExpectSwitchArt(2, SPECIES_MEW, 40);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-021 Shed Tail shows the inherited doll on either side before any restoration")
{
    bool32 off, foe;
    for (u32 scene = 0; scene < 2; scene++)
    {
        PARAMETRIZE { off = scene; foe = FALSE; }
        PARAMETRIZE { off = scene; foe = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(foe ? SPECIES_PSYDUCK : SPECIES_CYCLIZAR) { MaxHP(200); HP(200); Speed(200); }
        PLAYER(SPECIES_BLISSEY) { Speed(150); }
        OPPONENT(foe ? SPECIES_CYCLIZAR : SPECIES_PSYDUCK) { MaxHP(200); HP(200); Speed(100); Moves(foe ? MOVE_SHED_TAIL : MOVE_CELEBRATE); }
        if (foe)
            OPPONENT(SPECIES_BLISSEY) { Speed(50); Moves(MOVE_CELEBRATE); }
    } WHEN {
        if (foe)
            TURN { MOVE(player, MOVE_CELEBRATE); EXPECT_MOVE(opponent, MOVE_SHED_TAIL); }
        else
            TURN { MOVE(player, MOVE_SHED_TAIL); SEND_OUT(player, 1); }
    } THEN {
        enum BattlerId recipient = foe ? 1 : 0;
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(GetMonData(&gParties[foe ? B_TRAINER_OPPONENT_A : B_TRAINER_PLAYER][0], MON_DATA_HP), 100);
        EXPECT_EQ(gBattlerPartyIndexes[recipient], 1);
        EXPECT_EQ(gBattleMons[recipient].species, SPECIES_BLISSEY);
        EXPECT_EQ(gBattleMons[recipient].hp, gBattleMons[recipient].maxHP);
        ExpectSwitchArt(recipient, SPECIES_BLISSEY, 50);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-021 failed Shed Tail leaves the original presentation unchanged")
{
    u32 path;
    for (u32 n = 0; n < 3; n++)
        PARAMETRIZE { path = n; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = TRUE;
        PLAYER(SPECIES_CYCLIZAR) { MaxHP(200); HP(path == 0 ? 100 : 200); }
        if (path != 1)
            PLAYER(SPECIES_BLISSEY);
        OPPONENT(SPECIES_PSYDUCK) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        if (path == 2)
            TURN { MOVE(player, MOVE_SUBSTITUTE); }
        TURN { MOVE(player, MOVE_SHED_TAIL); }
    } THEN {
        EXPECT(gHitMarker & HITMARKER_NO_ANIMATIONS);
        EXPECT_EQ(gBattlerPartyIndexes[0], 0);
        EXPECT_EQ(player->hp, path == 0 ? 100 : path == 1 ? 200 : 150);
        ExpectSwitchArt(0, SPECIES_CYCLIZAR, path == 2 ? 50 : 0);
    }
}

AI_DOUBLE_BATTLE_TEST("ENG-021 Shed Tail and Substitute settle before Ally Switch and break independently on return")
{
    bool32 off = FALSE;
    u32 stage = 0;
    for (u32 n = 0; n < 6; n++)
    {
        PARAMETRIZE { off = FALSE; stage = n; }
        PARAMETRIZE { off = TRUE; stage = n; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Ability(ABILITY_SYNCHRONIZE); Speed(200); MaxHP(160); HP(160); Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH, MOVE_SUBSTITUTE, MOVE_DRAGON_RAGE); }
        PLAYER(SPECIES_CYCLIZAR) { Ability(ABILITY_SHED_SKIN); Speed(300); MaxHP(200); HP(200); Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH, MOVE_SHED_TAIL, MOVE_DRAGON_RAGE); }
        PLAYER(SPECIES_BLISSEY) { Ability(ABILITY_NATURAL_CURE); Speed(100); Moves(MOVE_CELEBRATE, MOVE_ALLY_SWITCH, MOVE_DRAGON_RAGE); }
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); Speed(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX) { Ability(ABILITY_THICK_FAT); Speed(40); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerRight, MOVE_SHED_TAIL); SEND_OUT(playerRight, 2); MOVE(playerLeft, MOVE_SUBSTITUTE); }
        if (stage >= 1)
            TURN { MOVE(playerLeft, MOVE_ALLY_SWITCH); MOVE(playerRight, MOVE_CELEBRATE); }
        if (stage >= 2)
        {
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_CELEBRATE); }
            TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); MOVE(playerLeft, MOVE_CELEBRATE); }
        }
        if (stage >= 3)
            TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_DRAGON_RAGE, target: playerLeft); }
        if (stage >= 4)
            TURN { MOVE(playerLeft, MOVE_DRAGON_RAGE, target: playerRight); MOVE(playerRight, MOVE_CELEBRATE); }
        if (stage >= 5)
            TURN { MOVE(playerLeft, MOVE_DRAGON_RAGE, target: playerRight); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        enum BattlerId mew = stage == 1 ? 2 : 0;
        enum BattlerId blissey = stage == 1 ? 0 : 2;
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(gBattlerPartyIndexes[mew], 0);
        EXPECT_EQ(gBattlerPartyIndexes[blissey], 2);
        EXPECT_EQ(gBattleMons[mew].hp, 120);
        EXPECT_EQ(gBattleMons[blissey].hp, gBattleMons[blissey].maxHP);
        ExpectSwitchArt(mew, SPECIES_MEW, stage < 3 ? 40 : 0);
        ExpectSwitchArt(blissey, SPECIES_BLISSEY, stage < 4 ? 50 : stage == 4 ? 10 : 0);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-021 Shed Tail retires on withdrawal or faint and a second pass creates its own doll")
{
    u32 path;
    for (u32 n = 0; n < 3; n++)
        PARAMETRIZE { path = n; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = TRUE;
        PLAYER(SPECIES_CYCLIZAR) { MaxHP(200); HP(200); }
        PLAYER(SPECIES_BLISSEY);
        PLAYER(SPECIES_ORTHWORM) { MaxHP(240); HP(240); }
        OPPONENT(SPECIES_PSYDUCK) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SHED_TAIL); SEND_OUT(player, 1); }
        if (path == 1)
            TURN { MOVE(player, MOVE_MEMENTO); SEND_OUT(player, 2); }
        else
            TURN { SWITCH(player, 2); }
        if (path == 2)
            TURN { MOVE(player, MOVE_SHED_TAIL); SEND_OUT(player, 1); }
    } THEN {
        EXPECT(gHitMarker & HITMARKER_NO_ANIMATIONS);
        EXPECT_EQ(gBattlerPartyIndexes[0], path == 2 ? 1 : 2);
        if (path == 1)
            EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_HP), 0);
        ExpectSwitchArt(0, path == 2 ? SPECIES_BLISSEY : SPECIES_ORTHWORM, path == 2 ? 60 : 0);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-021 Substitute and Baton Pass preserve the doll without Shed Tail")
{
    bool32 off, pass;
    for (u32 scene = 0; scene < 2; scene++)
    {
        PARAMETRIZE { off = scene; pass = FALSE; }
        PARAMETRIZE { off = scene; pass = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { MaxHP(160); HP(160); }
        PLAYER(SPECIES_BLISSEY);
        OPPONENT(SPECIES_PSYDUCK) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); }
        if (pass)
            TURN { MOVE(player, MOVE_BATON_PASS); SEND_OUT(player, 1); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(gBattlerPartyIndexes[0], pass);
        ExpectSwitchArt(0, pass ? SPECIES_BLISSEY : SPECIES_MEW, 40);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-021 an Illusion recipient keeps its public identity under the doll")
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CYCLIZAR) { MaxHP(200); HP(200); }
        PLAYER(SPECIES_ZOROARK) { Ability(ABILITY_ILLUSION); }
        PLAYER(SPECIES_CASTFORM_NORMAL);
        OPPONENT(SPECIES_PSYDUCK) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SHED_TAIL); SEND_OUT(player, 1); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->species, SPECIES_ZOROARK);
        EXPECT_EQ(gBattleStruct->illusion[0].state, ILLUSION_ON);
        ExpectSwitchArt(0, SPECIES_CASTFORM_NORMAL, 50);
    }
}

// Check the settled sprite before any menu or reshow can replace its tiles.
static void ExpectDisguiseArt(enum BattlerId battler, enum Species species, bool32 shiny, enum Type tera)
{
    struct PublicDefense defense = GetPublicDefense(battler);
    EXPECT_EQ(gBattleMons[battler].species, species);
    EXPECT(GetBattlerPartyState(battler)->disguiseSpent);
    EXPECT(!gSpecialStatuses[battler].disguiseBroke);
    EXPECT(!gBattleSpritesDataPtr->battlerData[battler].behindSubstitute);
    EXPECT(!gBattleSpritesDataPtr->battlerData[battler].flag_x8);
    EXPECT(!gBattleSpritesDataPtr->healthBoxesData[battler].animFromTableActive);
    EXPECT(!gAnimScriptActive && !gAnimVisualTaskCount);
    EXPECT(defense.available && defense.certain);
    EXPECT_EQ(defense.tera, tera);
    EXPECT_EQ(defense.core[0], tera == TYPE_WATER ? TYPE_WATER : TYPE_GHOST);
    EXPECT_EQ(defense.core[1], tera == TYPE_WATER ? PUBLIC_TYPE_ABSENT : TYPE_FAIRY);
    EXPECT_EQ(defense.added, PUBLIC_TYPE_ABSENT);
    EXPECT_EQ(gBattleStruct->publicTypes[battler].foundation[0], TYPE_GHOST);
    EXPECT_EQ(gBattleStruct->publicTypes[battler].foundation[1], TYPE_FAIRY);
    EXPECT_EQ(GetActiveGimmick(battler), tera == TYPE_NONE ? GIMMICK_NONE : GIMMICK_TERA);
    EXPECT(gBattlerSpriteIds[battler] < MAX_SPRITES);
    const struct Sprite *sprite = &gSprites[gBattlerSpriteIds[battler]];
    EXPECT(sprite->inUse);
    EXPECT_EQ((u32)sprite->oam.paletteNum, battler);
    EXPECT_EQ(sprite->x2, 0);
    EXPECT_EQ(sprite->y2, 0);
    u32 pid = gBattleMons[battler].personality;
    ExpectSettledMaxArt(battler, species, pid);

    const u16 *palette = GetMonSpritePalFromSpeciesAndPersonality(species, shiny, pid);
    for (u32 n = 0; n < 16; n++)
    {
        u16 color = palette[n];
        if (tera != TYPE_NONE)
        {
            // Blend each channel halfway, without using the live palette as input.
            u16 tint = GetTeraTypeRGB(tera);
            u16 mixed = 0;
            for (u32 shift = 0; shift < 15; shift += 5)
                mixed |= ((((color >> shift) & 31) + ((tint >> shift) & 31)) / 2) << shift;
            color = mixed;
        }
        EXPECT_EQ(gPlttBufferUnfaded[OBJ_PLTT_ID(battler) + n], color);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-015 native Disguise settles on Busted artwork before reshow in both scenes")
{
    bool32 off;
    enum Type tera;
    for (u32 scene = 0; scene < 2; scene++)
    {
        PARAMETRIZE { off = scene; tera = TYPE_NONE; }
        PARAMETRIZE { off = scene; tera = TYPE_WATER; }
        PARAMETRIZE { off = scene; tera = TYPE_STELLAR; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); MaxHP(115); HP(115); Speed(200); TeraType(tera == TYPE_NONE ? TYPE_WATER : tera); }
        OPPONENT(SPECIES_MEW) { Speed(100); Moves(tera == TYPE_WATER ? MOVE_SCRATCH : MOVE_AERIAL_ACE); }
    } WHEN {
        if (tera == TYPE_NONE)
            TURN { MOVE(player, MOVE_CELEBRATE); }
        else
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->hp, 101);
        ExpectDisguiseArt(0, SPECIES_MIMIKYU_BUSTED, FALSE, tera);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-015 opposing normal and shiny Totem Disguise use their Busted front pictures")
{
    bool32 off, totem;
    for (u32 scene = 0; scene < 2; scene++)
    {
        PARAMETRIZE { off = scene; totem = FALSE; }
        PARAMETRIZE { off = scene; totem = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW);
        OPPONENT(totem ? SPECIES_MIMIKYU_TOTEM_DISGUISED : SPECIES_MIMIKYU) {
            Ability(ABILITY_DISGUISE); Gender(totem ? MON_FEMALE : MON_MALE); Shiny(totem); Moves(MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_AERIAL_ACE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponent->hp, opponent->maxHP - opponent->maxHP / 8);
        ExpectDisguiseArt(1, totem ? SPECIES_MIMIKYU_BUSTED_TOTEM : SPECIES_MIMIKYU_BUSTED, totem, TYPE_NONE);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-015 immunity keeps Disguise intact and a universal break keeps the holder picture")
{
    bool32 off, native;
    for (u32 scene = 0; scene < 2; scene++)
    {
        PARAMETRIZE { off = scene; native = TRUE; }
        PARAMETRIZE { off = scene; native = FALSE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(native ? SPECIES_MIMIKYU : SPECIES_MEW) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); }
        OPPONENT(SPECIES_PSYDUCK) { Moves(MOVE_SCRATCH); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(!!GetBattlerPartyState(0)->disguiseSpent, !native);
        EXPECT_EQ(player->hp, native ? 160 : 140);
        EXPECT_EQ(player->species, native ? SPECIES_MIMIKYU : SPECIES_MEW);
        ExpectSwitchArt(0, native ? SPECIES_MIMIKYU : SPECIES_MEW, 0);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-015 Substitute intercepts Night Shade before the next strike breaks Disguise")
{
    bool32 off = FALSE;
    u32 hits = 0;
    for (u32 n = 0; n < 3; n++)
    {
        PARAMETRIZE { off = FALSE; hits = n + 1; }
        PARAMETRIZE { off = TRUE; hits = n + 1; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); Speed(200); MaxHP(160); HP(160); }
        OPPONENT(SPECIES_MEW) { Speed(100); Level(20); Moves(MOVE_NIGHT_SHADE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); }
        if (hits >= 2)
            TURN { MOVE(player, MOVE_CELEBRATE); }
        if (hits >= 3)
            TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(!!GetBattlerPartyState(0)->disguiseSpent, hits == 3);
        EXPECT_EQ(player->hp, hits == 3 ? 100 : 120);
        if (hits == 3)
            ExpectDisguiseArt(0, SPECIES_MIMIKYU_BUSTED, FALSE, TYPE_NONE);
        else
            ExpectSwitchArt(0, SPECIES_MIMIKYU, hits == 1 ? 20 : 0);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-015 a spent Disguise returns Busted and a fainted one leaves a clean replacement")
{
    bool32 off, faint;
    for (u32 scene = 0; scene < 2; scene++)
    {
        PARAMETRIZE { off = scene; faint = FALSE; }
        PARAMETRIZE { off = scene; faint = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(faint ? 1 : 160); Speed(200); }
        PLAYER(SPECIES_BLISSEY) { Speed(150); }
        OPPONENT(SPECIES_MEW) { Level(5); Speed(100); Moves(MOVE_AERIAL_ACE); }
    } WHEN {
        if (faint)
            TURN { MOVE(player, MOVE_CELEBRATE); SEND_OUT(player, 1); }
        else
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT(gBattleStruct->partyState[B_TRAINER_PLAYER][0].disguiseSpent);
        EXPECT(!gBattleStruct->partyState[B_TRAINER_PLAYER][1].disguiseSpent);
        EXPECT_EQ(gBattlerPartyIndexes[0], faint);
        if (faint)
            ExpectSwitchArt(0, SPECIES_BLISSEY, 0);
        else
            ExpectDisguiseArt(0, SPECIES_MIMIKYU_BUSTED, FALSE, TYPE_NONE);
    }
}

DOUBLE_BATTLE_TEST("ENG-015 Ally Switch moves the Busted picture and spent state with Mimikyu")
{
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); }
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_PSYDUCK);
        OPPONENT(SPECIES_SNORLAX);
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_AERIAL_ACE, target: playerLeft); }
        TURN { MOVE(playerRight, MOVE_ALLY_SWITCH); }
    } THEN {
        EXPECT_EQ(gBattlerPartyIndexes[2], 0);
        EXPECT(!GetBattlerPartyState(0)->disguiseSpent);
        ExpectDisguiseArt(2, SPECIES_MIMIKYU_BUSTED, FALSE, TYPE_NONE);
        ExpectSwitchArt(0, SPECIES_MEW, 0);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-022 Bug Buzz spends native Disguise behind the doll before Night Shade removes it")
{
    bool32 off = FALSE;
    u32 stage = 0;
    for (u32 n = 0; n < 4; n++)
    {
        PARAMETRIZE { off = FALSE; stage = n; }
        PARAMETRIZE { off = TRUE; stage = n; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Speed(100); Level(60); }
        OPPONENT(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); Speed(200); MaxHP(160); HP(160); Moves(MOVE_SUBSTITUTE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
        if (stage >= 1)
            TURN { MOVE(player, MOVE_BUG_BUZZ); }
        if (stage >= 2)
        {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
        if (stage >= 3)
            TURN { MOVE(player, MOVE_NIGHT_SHADE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponent->hp, stage ? 100 : 120);
        EXPECT_EQ(opponent->species, stage ? SPECIES_MIMIKYU_BUSTED : SPECIES_MIMIKYU);
        EXPECT_EQ(!!GetBattlerPartyState(1)->disguiseSpent, stage != 0);
        EXPECT_EQ(GetPublicDefense(1).core[1], TYPE_FAIRY);
        if (stage == 3)
            ExpectDisguiseArt(1, SPECIES_MIMIKYU_BUSTED, FALSE, TYPE_NONE);
        else
            ExpectSwitchArt(1, stage ? SPECIES_MIMIKYU_BUSTED : SPECIES_MIMIKYU, 40);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-022 a bypass exposes the Busted front picture only after the doll breaks")
{
    bool32 off, totem;
    PARAMETRIZE { off = FALSE; totem = FALSE; }
    PARAMETRIZE { off = TRUE; totem = FALSE; }
    PARAMETRIZE { off = FALSE; totem = TRUE; }
    PARAMETRIZE { off = TRUE; totem = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { Speed(100); Level(60); }
        OPPONENT(totem ? SPECIES_MIMIKYU_TOTEM_DISGUISED : SPECIES_MIMIKYU) {
            Ability(ABILITY_DISGUISE); Speed(200); MaxHP(160); HP(160); Moves(MOVE_SUBSTITUTE);
            Gender(totem ? MON_FEMALE : MON_MALE); Shiny(totem);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_BUG_BUZZ); }
        TURN { MOVE(player, MOVE_NIGHT_SHADE); }
    } THEN {
        enum Species busted = totem ? SPECIES_MIMIKYU_BUSTED_TOTEM : SPECIES_MIMIKYU_BUSTED;
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(opponent->hp, 100);
        EXPECT_EQ((u32)opponent->volatiles.substituteHP, 0);
        ExpectBattleArt(1, busted, opponent->personality);
        ExpectDisguiseArt(1, busted, totem, TYPE_NONE);
    }
}

AI_SINGLE_BATTLE_TEST("ENG-022 only bypass hits spend Disguise and universal holders keep their own identity")
{
    bool32 off = FALSE;
    u32 path = 0;
    for (u32 n = 0; n < 3; n++)
    {
        PARAMETRIZE { off = FALSE; path = n; }
        PARAMETRIZE { off = TRUE; path = n; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(path == 2 ? SPECIES_MEW : SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); Speed(200); }
        OPPONENT(SPECIES_NOIVERN) { Ability(path == 1 ? ABILITY_INFILTRATOR : ABILITY_FRISK); Level(20); Speed(100); Moves(path == 2 ? MOVE_BUG_BUZZ : MOVE_NIGHT_SHADE); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->hp, path ? 100 : 120);
        EXPECT_EQ(!!GetBattlerPartyState(0)->disguiseSpent, path != 0);
        EXPECT_EQ(player->species, path == 2 ? SPECIES_MEW : path ? SPECIES_MIMIKYU_BUSTED : SPECIES_MIMIKYU);
        ExpectSwitchArt(0, player->species, path ? 40 : 20);
    }
}

AI_DOUBLE_BATTLE_TEST("ENG-022 Water and Stellar preserve the public defense and Busted tint after a sound bypass")
{
    bool32 off;
    enum Type tera;
    PARAMETRIZE { off = FALSE; tera = TYPE_WATER; }
    PARAMETRIZE { off = TRUE; tera = TYPE_WATER; }
    PARAMETRIZE { off = FALSE; tera = TYPE_STELLAR; }
    PARAMETRIZE { off = TRUE; tera = TYPE_STELLAR; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); Speed(200); TeraType(tera); }
        PLAYER(SPECIES_MEW) { Speed(100); Level(60); }
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); Speed(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX) { Speed(40); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUBSTITUTE, gimmick: GIMMICK_TERA); MOVE(playerRight, MOVE_BUG_BUZZ, target: playerLeft); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_NIGHT_SHADE, target: playerLeft); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(playerLeft->hp, 100);
        EXPECT_EQ((u32)playerLeft->volatiles.substituteHP, 0);
        ExpectDisguiseArt(0, SPECIES_MIMIKYU_BUSTED, FALSE, tera);
    }
}

AI_DOUBLE_BATTLE_TEST("ENG-022 Ally Switch carries the doll and Busted identity to the new position")
{
    bool32 off, removeDoll;
    PARAMETRIZE { off = FALSE; removeDoll = FALSE; }
    PARAMETRIZE { off = TRUE; removeDoll = FALSE; }
    PARAMETRIZE { off = FALSE; removeDoll = TRUE; }
    PARAMETRIZE { off = TRUE; removeDoll = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MIMIKYU) { Ability(ABILITY_DISGUISE); MaxHP(160); HP(160); Speed(200); Moves(MOVE_SUBSTITUTE, MOVE_CELEBRATE, MOVE_NIGHT_SHADE); }
        PLAYER(SPECIES_MEW) { Speed(100); Level(60); Moves(MOVE_BUG_BUZZ, MOVE_CELEBRATE, MOVE_NIGHT_SHADE, MOVE_ALLY_SWITCH); }
        OPPONENT(SPECIES_PSYDUCK) { Ability(ABILITY_DAMP); Speed(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SNORLAX) { Speed(40); Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SUBSTITUTE); MOVE(playerRight, MOVE_BUG_BUZZ, target: playerLeft); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE); MOVE(playerRight, MOVE_ALLY_SWITCH); }
        if (removeDoll)
            TURN { MOVE(playerLeft, MOVE_NIGHT_SHADE, target: playerRight); MOVE(playerRight, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(gBattlerPartyIndexes[2], 0);
        EXPECT(GetBattlerPartyState(2)->disguiseSpent);
        EXPECT_EQ(gBattleMons[2].hp, 100);
        ExpectSwitchArt(2, SPECIES_MIMIKYU_BUSTED, removeDoll ? 0 : 40);
        ExpectSwitchArt(0, SPECIES_MEW, 0);
    }
}

DOUBLE_BATTLE_TEST("QA2 ENG-026 preset partner labels use the same trainer identity as battle")
{
    GIVEN {
        PLAYER(SPECIES_MEW);
        PLAYER(SPECIES_FLYGON);
        OPPONENT(SPECIES_MEW);
        OPPONENT(SPECIES_MEW);
    } WHEN {
        TURN {}
    } THEN {
        u32 flags = gBattleTypeFlags;
        u16 partner = gPartnerTrainerId;
        gPartnerTrainerId = TRAINER_PARTNER(PARTNER_STEVEN);
        gBattleTypeFlags |= BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
        EXPECT_EQ(StringCompare(SampleBattleInfoTrainerName(2), GetTrainerNameFromId(gPartnerTrainerId)), 0);
        EXPECT_EQ(StringCompare(SampleBattleInfoTrainerName(0), gSaveBlock2Ptr->playerName), 0);
        gPartnerTrainerId = partner;
        gBattleTypeFlags = flags;
    }
}

SINGLE_BATTLE_TEST("QA2 ENG-024 Substitute reports damage before a single fade")
{
    u32 path = 0;
    bool32 off = FALSE;
    for (u32 n = 0; n < 5; n++)
    {
        PARAMETRIZE { path = n; off = FALSE; }
        PARAMETRIZE { path = n; off = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_MEW) { MaxHP(160); HP(160); Speed(200); Defense(30); }
        OPPONENT(SPECIES_MEW) { Level(path == 3 ? 20 : 60); Speed(100); Attack(300); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE); }
        TURN {
            MOVE(opponent, path == 0 ? MOVE_NIGHT_SHADE : path == 1 ? MOVE_DRAGON_RAGE
                           : path == 2 ? MOVE_AERIAL_ACE : path == 3 ? MOVE_NIGHT_SHADE : MOVE_SEISMIC_TOSS);
        }
    } SCENE {
        NOT MESSAGE("Mew's substitute faded!");
        MESSAGE("The substitute took damage for Mew!");
        if (path != 3)
            MESSAGE("Mew's substitute faded!");
        NOT MESSAGE("Mew's substitute faded!");
    } THEN {
        EXPECT_EQ(player->hp, 120);
        EXPECT_EQ((u32)player->volatiles.substituteHP, path == 3 ? 20 : 0);
        EXPECT_EQ(!!player->volatiles.substitute, path == 3);
    }
}

SINGLE_BATTLE_TEST("QA2 R07 Transform and Imposter preserve a local mode snapshot without activation")
{
    bool32 rage = FALSE, active = FALSE, imposter = FALSE;
    for (u32 n = 0; n < 8; n++)
        PARAMETRIZE { rage = n & 1; active = !!(n & 2); imposter = !!(n & 4); }
    GIVEN {
        PLAYER(SPECIES_MEW) { Speed(200); }
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_IMPOSTER); Speed(150); }
        OPPONENT(SPECIES_FLYGON) {
            Ability(rage ? ABILITY_RAGE_MODE : ABILITY_ZEN_MODE);
            Speed(120); Level(50); Nature(NATURE_HARDY); HP(active ? 1 : 140);
            AttackIV(0); DefenseIV(0); SpeedIV(0); SpAttackIV(0); SpDefenseIV(0);
            Moves(MOVE_SWORDS_DANCE, MOVE_CELEBRATE);
        }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SWORDS_DANCE); }
        if (imposter)
            TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
        else
            TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER_PARTNER;
        EXPECT_EQ(SampleBattleInfoEffect(0, rage ? INFO_COPIED_RAGE : INFO_COPIED_ZEN), 0);
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(player->attack, active && rage ? 122 : 105);
        EXPECT_EQ(player->defense, active && !rage ? 130 : 85);
        EXPECT_EQ(player->spAttack, 85);
        EXPECT_EQ(player->spDefense, active && !rage ? 130 : 85);
        EXPECT_EQ(player->speed, !active ? 120 : rage ? 153 : 80);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(GetVirtualModeAbility(0), ABILITY_NONE);
        EXPECT_EQ(player->types[2], !active ? TYPE_MYSTERY : rage ? TYPE_FIRE : TYPE_PSYCHIC);
        EXPECT_EQ(SampleBattleInfoEffect(0, rage ? INFO_ADDED_FIRE : INFO_ADDED_PSYCHIC), active);
        EXPECT_EQ(SampleBattleInfoEffect(0, rage ? INFO_COPIED_RAGE : INFO_COPIED_ZEN), active);
        EXPECT_EQ(SampleBattleInfoEffect(0, rage ? INFO_RAGE : INFO_ZEN), 0);
        EXPECT_EQ(SampleBattleInfoEffect(1, rage ? INFO_COPIED_RAGE : INFO_COPIED_ZEN), 0);
    }
}

SINGLE_BATTLE_TEST("QA2 ENG-024 Night Shade removes one doll with intact or spent Disguise")
{
    u32 path = 0;
    bool32 off = FALSE;
    for (u32 n = 0; n < 4; n++)
    {
        PARAMETRIZE { path = n; off = FALSE; }
        PARAMETRIZE { path = n; off = TRUE; }
    }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(path == 2 ? SPECIES_MEW : SPECIES_MIMIKYU) {
            Ability(ABILITY_DISGUISE); Speed(200); MaxHP(160); HP(160); TeraType(TYPE_WATER);
        }
        OPPONENT(SPECIES_MEW) { Level(60); Speed(100); }
    } WHEN {
        TURN { MOVE(player, MOVE_SUBSTITUTE, gimmick: path == 3 ? GIMMICK_TERA : GIMMICK_NONE); }
        if (path)
            TURN { MOVE(opponent, MOVE_BUG_BUZZ); }
        TURN { MOVE(opponent, MOVE_NIGHT_SHADE); }
    } SCENE {
        if (path == 2)
        {
            NOT MESSAGE("Mew's substitute faded!");
            MESSAGE("The substitute took damage for Mew!");
            MESSAGE("Mew's substitute faded!");
            NOT MESSAGE("Mew's substitute faded!");
        }
        else
        {
            NOT MESSAGE("Mimikyu's substitute faded!");
            MESSAGE("The substitute took damage for Mimikyu!");
            MESSAGE("Mimikyu's substitute faded!");
            NOT MESSAGE("Mimikyu's substitute faded!");
        }
    } THEN {
        EXPECT_EQ(player->hp, path ? 100 : 120);
        EXPECT_EQ(!!GetBattlerPartyState(0)->disguiseSpent, path != 0);
        EXPECT_EQ(player->species, path == 2 ? SPECIES_MEW : path ? SPECIES_MIMIKYU_BUSTED : SPECIES_MIMIKYU);
        EXPECT(!player->volatiles.substitute);
    }
}

SINGLE_BATTLE_TEST("QA2 R07 copied stats persist through blocked Gastro Acid and typing changes but clear on exit")
{
    u32 path = 0;
    for (u32 n = B_UPDATED_ABILITY_DATA >= GEN_7 ? 0 : 1; n < 5; n++)
        PARAMETRIZE { path = n; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Speed(200); TeraType(TYPE_WATER); }
        PLAYER(SPECIES_PSYDUCK) { Speed(150); }
        OPPONENT(SPECIES_FLYGON) {
            Ability(ABILITY_RAGE_MODE); Level(50); Nature(NATURE_HARDY); HP(1);
            AttackIV(0); SpeedIV(0); Speed(120); Moves(MOVE_CELEBRATE, MOVE_GASTRO_ACID, MOVE_SOAK, MOVE_DRAGON_RAGE);
        }
    } WHEN {
        TURN { MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN {
            MOVE(player, MOVE_CELEBRATE, gimmick: path == 2 ? GIMMICK_TERA : GIMMICK_NONE);
            MOVE(opponent, path == 0 ? MOVE_GASTRO_ACID : path == 1 ? MOVE_SOAK : MOVE_DRAGON_RAGE);
        }
        if (path == 4)
        {
            TURN { SWITCH(player, 1); MOVE(opponent, MOVE_CELEBRATE); }
            TURN { SWITCH(player, 0); MOVE(opponent, MOVE_CELEBRATE); }
        }
    } SCENE {
        if (path == 0)
        {
            MESSAGE("The opposing Flygon used Gastro Acid!");
            NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_GASTRO_ACID, opponent);
            MESSAGE("But it failed!");
        }
    } THEN {
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        if (path == 0)
        {
            EXPECT(!player->volatiles.gastroAcid);
            EXPECT_EQ(GetBattlerAbility(0), ABILITY_RAGE_MODE);
            EXPECT_EQ(SampleBattleInfoEffect(0, INFO_NO_ABILITY), 0);
        }
        EXPECT_EQ((u32)gBattleStruct->battlerState[0].virtualMode, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ((u32)player->copiedMode, path == 4 ? COPIED_MODE_NONE : COPIED_MODE_RAGE);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_COPIED_RAGE), path != 4);
        EXPECT_EQ(GetVirtualModeAbility(0), ABILITY_NONE);
        if (path != 4)
        {
            EXPECT_EQ(player->attack, 122);
            EXPECT_EQ(player->speed, 153);
            EXPECT_EQ(SampleBattleInfoEffect(0, INFO_ADDED_FIRE), path != 1 && path != 2);
        }
        else
            EXPECT(!player->volatiles.transformed);
    }
}

SINGLE_BATTLE_TEST("QA2 R07 replacing copied stats removes the corresponding presentation")
{
    bool32 zen = FALSE, speed = FALSE;
    for (u32 n = 0; n < 4; n++)
        PARAMETRIZE { zen = n & 1; speed = !!(n & 2); }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_FLYGON) { Ability(zen ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE); HP(1); }
    } WHEN {
        TURN {}
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(opponent, speed ? MOVE_SPEED_SWAP : zen ? MOVE_GUARD_SPLIT : MOVE_POWER_SPLIT); }
    } THEN {
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(SampleBattleInfoEffect(0, zen ? INFO_COPIED_ZEN : INFO_COPIED_RAGE), 0);
        EXPECT_EQ(SampleBattleInfoEffect(0, zen ? INFO_ADDED_PSYCHIC : INFO_ADDED_FIRE), 1);
    }
}

SINGLE_BATTLE_TEST("QA2 R07 Gastro Acid follows the copied ability even without active mode benefits")
{
    // The active Rage case is covered by the lifecycle test above.
    bool32 control = FALSE, active = FALSE;
    enum Ability ability = ABILITY_NONE;
    if (B_UPDATED_ABILITY_DATA >= GEN_7)
    {
        PARAMETRIZE { ability = ABILITY_ZEN_MODE; active = TRUE; }
        PARAMETRIZE { ability = ABILITY_ZEN_MODE; }
        PARAMETRIZE { ability = ABILITY_RAGE_MODE; }
    }
    PARAMETRIZE { ability = ABILITY_SYNCHRONIZE; control = TRUE; }
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(control ? SPECIES_MEW : SPECIES_FLYGON) {
            Ability(ability); Level(50); HP(active ? 1 : 130);
            Moves(MOVE_CELEBRATE, MOVE_GASTRO_ACID);
        }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_GASTRO_ACID); }
    } SCENE {
        if (control)
        {
            MESSAGE("The opposing Mew used Gastro Acid!");
            ANIMATION(ANIM_TYPE_MOVE, MOVE_GASTRO_ACID, opponent);
            MESSAGE("Mew's Ability was suppressed!");
        }
        else
        {
            MESSAGE("The opposing Flygon used Gastro Acid!");
            NOT ANIMATION(ANIM_TYPE_MOVE, MOVE_GASTRO_ACID, opponent);
            MESSAGE("But it failed!");
        }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(player->ability, ability);
        EXPECT_EQ(!!player->volatiles.gastroAcid, control);
        EXPECT_EQ(GetBattlerAbility(0), control ? ABILITY_NONE : ability);
        EXPECT_EQ(GetVirtualModeAbility(0), ABILITY_NONE);
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_NO_ABILITY), control);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_COPIED_ZEN), active);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_COPIED_RAGE), 0);
    }
}

SINGLE_BATTLE_TEST("QA2 R07 Neutralizing Gas respects copied mode protection without setting Gastro Acid")
{
    enum Ability ability = ABILITY_NONE;
    if (B_UPDATED_ABILITY_DATA >= GEN_7)
    {
        PARAMETRIZE { ability = ABILITY_ZEN_MODE; }
        PARAMETRIZE { ability = ABILITY_RAGE_MODE; }
    }
    PARAMETRIZE { ability = ABILITY_SYNCHRONIZE; }
    bool32 control = ability == ABILITY_SYNCHRONIZE;
    GIVEN {
        PLAYER(SPECIES_MEW);
        OPPONENT(control ? SPECIES_MEW : SPECIES_FLYGON) {
            Ability(ability); HP(1); Moves(MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_WEEZING) { Ability(ABILITY_NEUTRALIZING_GAS); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE); SWITCH(opponent, 1); }
    } SCENE {
        ABILITY_POPUP(opponent, ABILITY_NEUTRALIZING_GAS);
        MESSAGE("Neutralizing gas filled the area!");
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT(!player->volatiles.gastroAcid);
        EXPECT_EQ(player->ability, ability);
        EXPECT_EQ(GetBattlerAbility(0), control ? ABILITY_NONE : ability);
        EXPECT_EQ(GetVirtualModeAbility(0), ABILITY_NONE);
        gBattlerBattleController[0] = BATTLE_CONTROLLER_PLAYER;
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_NO_ABILITY), 0);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_COPIED_ZEN), ability == ABILITY_ZEN_MODE);
        EXPECT_EQ(SampleBattleInfoEffect(0, INFO_COPIED_RAGE), ability == ABILITY_RAGE_MODE);
    }
}

SINGLE_BATTLE_TEST("Battle Info R06 explicit defensive typing bypasses the seen gate without writing the Dex")
{
    enum Ability ability = ABILITY_SYNCHRONIZE;
    enum Item item = ITEM_NONE;
    enum Move move = MOVE_CELEBRATE;
    bool32 tera = FALSE;
    PARAMETRIZE { ability = ABILITY_RKS_SYSTEM; item = ITEM_FIRE_MEMORY; }
    PARAMETRIZE { ability = ABILITY_MULTITYPE; item = ITEM_FLAME_PLATE; }
    PARAMETRIZE { move = MOVE_SOAK; }
    PARAMETRIZE { move = MOVE_MAGIC_POWDER; }
    PARAMETRIZE { tera = TRUE; }
    PARAMETRIZE {}
    GIVEN {
        PLAYER(SPECIES_ALAKAZAM);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ability); Item(item); TeraType(TYPE_FIRE); }
    } WHEN {
        if (tera)
            TURN { MOVE(opponent, MOVE_CELEBRATE, gimmick: GIMMICK_TERA); }
        else
            TURN { MOVE(player, move); }
    } THEN {
        bool32 plain = !tera && item == ITEM_NONE && move == MOVE_CELEBRATE;
        PreviewInput(move == MOVE_SOAK ? MOVE_THUNDER_SHOCK : move == MOVE_MAGIC_POWDER ? MOVE_BITE : MOVE_WATER_GUN);
        PreviewSeen(SPECIES_GARCHOMP, FALSE);
        u8 *dex = Alloc(2 * NUM_DEX_FLAG_BYTES);
        memcpy(dex, gSaveBlock1Ptr->dexSeen, NUM_DEX_FLAG_BYTES);
        memcpy(dex + NUM_DEX_FLAG_BYTES, gSaveBlock1Ptr->dexCaught, NUM_DEX_FLAG_BYTES);
        ExpectPreview(1, plain ? PREVIEW_CLEAR : PREVIEW_SUPER);
        EXPECT_EQ(memcmp(dex, gSaveBlock1Ptr->dexSeen, NUM_DEX_FLAG_BYTES), 0);
        EXPECT_EQ(memcmp(dex + NUM_DEX_FLAG_BYTES, gSaveBlock1Ptr->dexCaught, NUM_DEX_FLAG_BYTES), 0);
        Free(dex);
        PreviewSeen(SPECIES_GARCHOMP, TRUE);
        ExpectPreview(1, plain ? PREVIEW_NEUTRAL : PREVIEW_SUPER);
        if (!tera)
        {
            gBattleStruct->publicTypes[1].added = PUBLIC_TYPE_UNKNOWN;
            ExpectPreview(1, PREVIEW_CLEAR);
        }
        if (item != ITEM_NONE)
        {
            EXPECT_EQ(gBattleHistory->heldItems[1], ITEM_NONE);
            EXPECT_EQ(gBattleHistory->abilities[1], ability);
            EXPECT_EQ(GetPublicDefense(1).core[0], TYPE_FIRE);
        }
    }
}
