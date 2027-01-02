#include "global.h"
#include "test/battle.h"
#include "battle_util.h"
#include "battle_dynamax.h"
#include "battle_z_move.h"
#include "battle_gimmick.h"
#include "battle_ai_util.h"
#include "battle_public_types.h"
#include "text.h"

TEST("Hunting Strike preserves move boundaries and boxed move storage")
{
    EXPECT_EQ(MOVE_MALIGNANT_CHAIN, 847);
    EXPECT_EQ(MOVES_COUNT_GEN9, 848);
    EXPECT_EQ(MOVE_HUNTING_STRIKE, 848);
    EXPECT_EQ(MOVES_COUNT, 849);
    EXPECT_EQ(FIRST_Z_MOVE, 849);
    EXPECT_EQ(LAST_Z_MOVE, 883);
    EXPECT_EQ(FIRST_MAX_MOVE, 884);
    EXPECT_EQ(MOVE_G_MAX_VINE_LASH, 903);
    EXPECT_EQ(LAST_MAX_MOVE, 935);
    EXPECT_EQ(MOVES_COUNT_ALL, 936);
    EXPECT_EQ(MOVE_RANDOM_TEACHABLE, 937);
    EXPECT_EQ(GetMovePower(MOVE_HUNTING_STRIKE), 65);
    EXPECT_EQ(GetMoveAccuracy(MOVE_HUNTING_STRIKE), 100);
    EXPECT_EQ(GetMovePriority(MOVE_HUNTING_STRIKE), 0);
    EXPECT_EQ(GetMoveTarget(MOVE_HUNTING_STRIKE), TARGET_OPPONENT);
    EXPECT_EQ(GetMovePP(MOVE_HUNTING_STRIKE), 20);
    EXPECT_EQ(MoveMakesContact(MOVE_HUNTING_STRIKE), FALSE);
    EXPECT_EQ(GetMoveEffect(MOVE_HUNTING_STRIKE), EFFECT_HIT);
    EXPECT_LE(GetStringWidth(FONT_NARROWER, GetMoveName(MOVE_HUNTING_STRIKE), 0), 59);
    EXPECT_LE(GetStringWidth(FONT_NARROWER, gMovesInfo[MOVE_HUNTING_STRIKE].description, 0), 144);
    EXPECT_EQ(GetMaxMovePower(MOVE_HUNTING_STRIKE, MOVE_MAX_KNUCKLE), 85);
    EXPECT_EQ(GetMaxMovePower(MOVE_HUNTING_STRIKE, MOVE_MAX_OOZE), 85);
    EXPECT_EQ(GetMaxMovePower(MOVE_HUNTING_STRIKE, MOVE_MAX_FLARE), 120);
    EXPECT_EQ(GetZMovePower(MOVE_HUNTING_STRIKE), 120);
    struct Pokemon mon;
    CreateMon(&mon, SPECIES_MEW, 50, 0, OTID_STRUCT_PLAYER_ID);
    SetMonMoveSlot(&mon, MOVE_HUNTING_STRIKE, 0);
    SetMonMoveSlot(&mon, MOVE_MALIGNANT_CHAIN, 1);
    struct BoxPokemon stored = mon.box;
    struct Pokemon restored;
    BoxMonToMon(&stored, &restored);
    EXPECT_EQ(GetMonData(&restored, MON_DATA_MOVE1), MOVE_HUNTING_STRIKE);
    EXPECT_EQ(GetMonData(&restored, MON_DATA_PP1), 20);
    EXPECT_EQ(GetMonData(&restored, MON_DATA_MOVE2), MOVE_MALIGNANT_CHAIN);
}

SINGLE_BATTLE_TEST("Hunting Strike chooses raw stats including ties for damage history and never makes contact")
{
    u32 atk, spa;
    enum Move reply;
    enum Item item;
    enum Ability ability;
    PARAMETRIZE { atk = 100; spa = 100; item = ITEM_CHOICE_SPECS; ability = ABILITY_SYNCHRONIZE; reply = MOVE_COUNTER; }
    PARAMETRIZE { atk = 101; spa = 100; item = ITEM_NONE; ability = ABILITY_SYNCHRONIZE; reply = MOVE_COUNTER; }
    PARAMETRIZE { atk = 100; spa = 101; item = ITEM_CHOICE_BAND; ability = ABILITY_HUGE_POWER; reply = MOVE_MIRROR_COAT; }
    GIVEN {
        PLAYER(SPECIES_MEW) { HP(800); MaxHP(800); Attack(atk); SpAttack(spa); Ability(ability); Item(item); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Item(ITEM_ROCKY_HELMET); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); MOVE(opponent, reply); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HUNTING_STRIKE, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, reply, opponent);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(800 - player->hp, 2 * (800 - opponent->hp));
    }
}

SINGLE_BATTLE_TEST("Hunting Strike ignores stages but follows Power Trick and Power Split")
{
    enum Move setup;
    PARAMETRIZE { setup = MOVE_SWORDS_DANCE; }
    PARAMETRIZE { setup = MOVE_POWER_TRICK; }
    PARAMETRIZE { setup = MOVE_POWER_SPLIT; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Attack(setup == MOVE_SWORDS_DANCE ? 90 : 150); Defense(50); SpAttack(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Attack(10); SpAttack(200); }
    } WHEN {
        TURN { MOVE(player, setup); }
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); MOVE(opponent, MOVE_MIRROR_COAT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MIRROR_COAT, opponent);
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike uses current primary and excludes intrinsic converters")
{
    enum Species species;
    enum Ability ability;
    enum Item item = ITEM_NONE;
    enum Type type;
    PARAMETRIZE { species = SPECIES_GARCHOMP; ability = ABILITY_ROUGH_SKIN; type = TYPE_DRAGON; }
    PARAMETRIZE { species = SPECIES_MEW; ability = ABILITY_RKS_SYSTEM; item = ITEM_FIRE_MEMORY; type = TYPE_FIRE; }
    PARAMETRIZE { species = SPECIES_MEW; ability = ABILITY_MULTITYPE; item = ITEM_SPLASH_PLATE; type = TYPE_WATER; }
    PARAMETRIZE { species = SPECIES_MEW; ability = ABILITY_NORMALIZE; type = TYPE_NORMAL; }
    PARAMETRIZE { species = SPECIES_EEVEE; ability = ABILITY_AERILATE; type = TYPE_NORMAL; }
    PARAMETRIZE { species = SPECIES_EEVEE; ability = ABILITY_REFRIGERATE; type = TYPE_NORMAL; }
    PARAMETRIZE { species = SPECIES_EEVEE; ability = ABILITY_GALVANIZE; type = TYPE_NORMAL; }
    PARAMETRIZE { species = SPECIES_EEVEE; ability = ABILITY_PIXILATE; type = TYPE_NORMAL; }
    GIVEN {
        PLAYER(species) { Ability(ability); Item(item); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } THEN {
        EXPECT_EQ(HuntingStrikeType(0, ability), type);
        EXPECT_LT(opponent->hp, opponent->maxHP);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike preserves empty primary slots and pure Flying Roost")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Item(ITEM_NORMALIUM_Z); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        player->types[0] = TYPE_NONE;
        player->types[1] = TYPE_WATER;
        player->types[2] = TYPE_GHOST;
        EXPECT_EQ(HuntingStrikeType(0, ABILITY_NONE), TYPE_MYSTERY);
        EXPECT_EQ(GetUsableZMove(0, MOVE_HUNTING_STRIKE), MOVE_NONE);
        EXPECT_EQ(GetMaxMove(0, MOVE_HUNTING_STRIKE), MOVE_MAX_STRIKE);
        player->types[0] = TYPE_FLYING;
        player->volatiles.roostActive = TRUE;
        EXPECT_EQ(HuntingStrikeType(0, ABILITY_NONE), TYPE_MYSTERY);
        player->types[1] = TYPE_FLYING;
        EXPECT_EQ(HuntingStrikeType(0, ABILITY_NONE), TYPE_NORMAL);
        player->attack = 1;
        player->spAttack = 2;
        SetDynamicMoveCategory(0, 1, MOVE_HUNTING_STRIKE);
        player->attack = 3;
        EXPECT_EQ(GetBattleMoveCategory(MOVE_HUNTING_STRIKE), DAMAGE_CATEGORY_SPECIAL);
        EXPECT_EQ(GetBattleMoveCategory(MOVE_TACKLE), DAMAGE_CATEGORY_PHYSICAL);
        SetDynamicMoveCategory(0, 1, MOVE_HUNTING_STRIKE);
        EXPECT_EQ(GetBattleMoveCategory(MOVE_HUNTING_STRIKE), DAMAGE_CATEGORY_PHYSICAL);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike converts Water with its special category")
{
    bool32 max;
    PARAMETRIZE { max = FALSE; }
    PARAMETRIZE { max = TRUE; }
    GIVEN {
        PLAYER(SPECIES_SQUIRTLE) { Item(max ? ITEM_NONE : ITEM_WATERIUM_Z); Attack(50); SpAttack(100); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE, gimmick: max ? GIMMICK_DYNAMAX : GIMMICK_Z_MOVE); MOVE(opponent, MOVE_MIRROR_COAT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, max ? MOVE_MAX_GEYSER : MOVE_HYDRO_VORTEX, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MIRROR_COAT, opponent);
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike falls back after Soak without spending Z")
{
    GIVEN {
        PLAYER(SPECIES_CHARMANDER) { Item(ITEM_FIRIUM_Z); Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_SOAK); MOVE(player, MOVE_HUNTING_STRIKE, gimmick: GIMMICK_Z_MOVE); }
        TURN { MOVE(player, MOVE_EMBER, gimmick: GIMMICK_Z_MOVE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_SOAK, opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HUNTING_STRIKE, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_INFERNO_OVERDRIVE, player);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike uses nature IV and EV calculations in boxed and party data")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Nature(NATURE_MODEST); AttackIV(31); SpAttackIV(31); Level(50); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        // Set the calculated nature explicitly, independently of personality.
        struct Pokemon mon = *GetBattlerMon(0);
        u32 nature = NATURE_MODEST;
        SetMonData(&mon, MON_DATA_HIDDEN_NATURE, &nature);
        CalculateMonStats(&mon);
        player->attack = GetMonData(&mon, MON_DATA_ATK);
        player->spAttack = GetMonData(&mon, MON_DATA_SPATK);
        EXPECT_EQ(player->attack, 108);
        EXPECT_EQ(player->spAttack, 132);
        EXPECT_EQ(HuntingStrikeCategory(0), DAMAGE_CATEGORY_SPECIAL);
        u32 ev = 252;
        SetMonData(&mon, MON_DATA_ATK_EV, &ev);
        CalculateMonStats(&mon);
        EXPECT_EQ(GetMonData(&mon, MON_DATA_ATK), 136);
        player->attack = GetMonData(&mon, MON_DATA_ATK);
        EXPECT_EQ(HuntingStrikeCategory(0), DAMAGE_CATEGORY_PHYSICAL);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike respects physical and special damage modifiers", s16 damage)
{
    u32 mode = 0;
    for (u32 n = 0; n < 16; n++)
        PARAMETRIZE { mode = n; }
    GIVEN {
        PLAYER(SPECIES_EEVEE) {
            Speed(100); Attack(mode < 8 ? 180 : 80); SpAttack(mode < 8 ? 80 : 180);
            Ability(mode == 1 ? ABILITY_HUGE_POWER : mode == 14 ? ABILITY_NORMALIZE : ABILITY_RUN_AWAY);
            if (mode == 2) Status1(STATUS1_BURN);
            if (mode == 3) Item(ITEM_CHOICE_BAND);
            if (mode == 9) Item(ITEM_CHOICE_SPECS);
        }
        OPPONENT(SPECIES_WOBBUFFET) {
            HP(900); MaxHP(900); Defense(100); SpDefense(100); Speed(500);
            if (mode == 4) Ability(ABILITY_FUR_COAT);
            if (mode == 10) Ability(ABILITY_ICE_SCALES);
            if (mode == 11) Item(ITEM_ASSAULT_VEST);
        }
    } WHEN {
        TURN {
            if (mode == 11) MOVE(opponent, MOVE_FALSE_SWIPE);
            if (mode == 5 || mode == 12) MOVE(opponent, MOVE_REFLECT);
            if (mode == 6 || mode == 13) MOVE(opponent, MOVE_LIGHT_SCREEN);
            if (mode == 7 || mode == 15) MOVE(opponent, MOVE_SNOWSCAPE);
            MOVE(player, MOVE_HUNTING_STRIKE);
        }
        if (mode == 7 || mode == 15) {
            TURN { MOVE(opponent, MOVE_AURORA_VEIL); MOVE(player, MOVE_HUNTING_STRIKE); }
        }
    } SCENE {
        if (mode == 7 || mode == 15) HP_BAR(opponent);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(2.0), results[1].damage);
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.5), results[3].damage);
        EXPECT_MUL_EQ(results[8].damage, Q_4_12(1.5), results[9].damage);
        EXPECT_MUL_EQ(results[11].damage, Q_4_12(1.5), results[8].damage);
        EXPECT_MUL_EQ(results[8].damage, Q_4_12(1.2), results[14].damage);
        EXPECT_EQ(results[0].damage, results[6].damage);
        EXPECT_EQ(results[8].damage, results[12].damage);
        for (u32 j = 0; j < 16; j++)
            if (j == 2 || j == 4 || j == 5 || j == 7 || j == 10 || j == 13 || j == 15)
                EXPECT_MUL_EQ(results[j].damage, Q_4_12(2.0), results[j < 8 ? 0 : 8].damage);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike activates Weak Armor and category berries selectively")
{
    bool32 physical;
    PARAMETRIZE { physical = TRUE; }
    PARAMETRIZE { physical = FALSE; }
    GIVEN {
        PLAYER(SPECIES_MEW) { Attack(physical ? 120 : 50); SpAttack(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_WEAK_ARMOR); Item(physical ? ITEM_KEE_BERRY : ITEM_MARANGA_BERRY); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } THEN {
        EXPECT_EQ(opponent->item, ITEM_NONE);
        EXPECT_EQ(opponent->statStages[STAT_SPEED], DEFAULT_STAT_STAGE + (physical ? 2 : 0));
        EXPECT_EQ(opponent->statStages[STAT_SPDEF], DEFAULT_STAT_STAGE + !physical);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike Ice Face stops only the physical execution")
{
    bool32 physical;
    PARAMETRIZE { physical = TRUE; }
    PARAMETRIZE { physical = FALSE; }
    GIVEN {
        PLAYER(SPECIES_EEVEE) { Attack(physical ? 120 : 50); SpAttack(100); }
        OPPONENT(SPECIES_EISCUE_ICE) { Ability(ABILITY_ICE_FACE); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } THEN {
        EXPECT_EQ(opponent->hp == opponent->maxHP, physical);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike uses Tera but retains underlying Fire for Stellar")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_WATER; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_CHARMANDER) { TeraType(tera); }
        OPPONENT(SPECIES_SQUIRTLE) { Ability(ABILITY_WATER_ABSORB); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE, gimmick: GIMMICK_TERA); }
    } THEN {
        EXPECT_EQ(opponent->hp == opponent->maxHP, tera == TYPE_WATER);
        EXPECT_EQ(HuntingStrikeType(0, ABILITY_NONE), tera == TYPE_WATER ? TYPE_WATER : TYPE_FIRE);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike remains typeless after Burn Up or Double Shock")
{
    enum Move move;
    PARAMETRIZE { move = MOVE_BURN_UP; }
    PARAMETRIZE { move = MOVE_DOUBLE_SHOCK; }
    GIVEN {
        PLAYER(move == MOVE_BURN_UP ? SPECIES_CHARMANDER : SPECIES_PIKACHU);
        OPPONENT(SPECIES_GASTLY) { HP(900); MaxHP(900); }
    } WHEN {
        TURN { MOVE(player, move); }
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } SCENE {
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HUNTING_STRIKE, player);
        HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(HuntingStrikeType(0, ABILITY_NONE), TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike honors Electrify and Ion Deluge")
{
    enum Move setup;
    PARAMETRIZE { setup = MOVE_ELECTRIFY; }
    PARAMETRIZE { setup = MOVE_ION_DELUGE; }
    GIVEN {
        PLAYER(SPECIES_EEVEE) { Speed(50); }
        OPPONENT(SPECIES_DIGLETT) { Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, setup); MOVE(player, MOVE_HUNTING_STRIKE); }
    } THEN {
        EXPECT_EQ(opponent->hp, opponent->maxHP);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike follows Transform and Imposter stats and types")
{
    bool32 imposter;
    PARAMETRIZE { imposter = FALSE; }
    PARAMETRIZE { imposter = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); Moves(MOVE_HUNTING_STRIKE, MOVE_TRANSFORM); Attack(150); SpAttack(30); }
        OPPONENT(SPECIES_SQUIRTLE) { Attack(30); SpAttack(100); Moves(MOVE_HUNTING_STRIKE, MOVE_MIRROR_COAT, MOVE_CELEBRATE); }
    } WHEN {
        if (!imposter) TURN { MOVE(player, MOVE_TRANSFORM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); MOVE(opponent, MOVE_MIRROR_COAT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HUNTING_STRIKE, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MIRROR_COAT, opponent);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(HuntingStrikeType(0, ABILITY_NONE), TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike called by Metronome uses the caller")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Attack(30); SpAttack(100); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_METRONOME, WITH_RNG(RNG_METRONOME, MOVE_HUNTING_STRIKE)); MOVE(opponent, MOVE_MIRROR_COAT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HUNTING_STRIKE, player);
        HP_BAR(opponent);
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike follows native and universal Forecast rain")
{
    bool32 native;
    PARAMETRIZE { native = TRUE; }
    PARAMETRIZE { native = FALSE; }
    GIVEN {
        PLAYER(native ? SPECIES_CASTFORM_NORMAL : SPECIES_MEW) { Ability(ABILITY_FORECAST); }
        OPPONENT(SPECIES_VAPOREON) { Ability(ABILITY_WATER_ABSORB); }
    } WHEN {
        TURN { MOVE(player, MOVE_RAIN_DANCE); }
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } THEN {
        EXPECT_EQ(player->species, native ? SPECIES_CASTFORM_RAINY : SPECIES_MEW);
        EXPECT_EQ(opponent->hp, opponent->maxHP);
        EXPECT_EQ(HuntingStrikeType(0, ABILITY_FORECAST), TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike resolves after native or universal Stance Change")
{
    bool32 native;
    PARAMETRIZE { native = TRUE; }
    PARAMETRIZE { native = FALSE; }
    GIVEN {
        PLAYER(native ? SPECIES_AEGISLASH_SHIELD : SPECIES_CLOYSTER) {
            Ability(ABILITY_STANCE_CHANGE);
            AttackIV(0); DefenseIV(0); SpAttackIV(31); SpDefenseIV(31); Level(50);
            HP(800); MaxHP(800);
        }
        OPPONENT(SPECIES_WOBBUFFET) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); MOVE(opponent, native ? MOVE_MIRROR_COAT : MOVE_COUNTER); }
    } SCENE {
        HP_BAR(opponent);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(player->species, native ? SPECIES_AEGISLASH_BLADE : SPECIES_CLOYSTER);
        EXPECT_EQ(800 - player->hp, 2 * (800 - opponent->hp));
    }
}

SINGLE_BATTLE_TEST("Hunting Strike copied by Copycat or Mirror Move resolves for the new user")
{
    enum Move caller;
    PARAMETRIZE { caller = MOVE_COPYCAT; }
    PARAMETRIZE { caller = MOVE_MIRROR_MOVE; }
    GIVEN {
        PLAYER(SPECIES_SQUIRTLE) { Speed(50); Attack(50); SpAttack(100); }
        OPPONENT(SPECIES_CHARMANDER) { Speed(100); Attack(100); SpAttack(50); Ability(ABILITY_WATER_ABSORB); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_HUNTING_STRIKE); MOVE(player, caller); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HUNTING_STRIKE, opponent);
        HP_BAR(player);
        ABILITY_POPUP(opponent, ABILITY_WATER_ABSORB);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike can be learned by Mimic or Sketch")
{
    enum Move caller;
    PARAMETRIZE { caller = MOVE_SKETCH; }
    PARAMETRIZE { caller = MOVE_MIMIC; }
    GIVEN {
        PLAYER(SPECIES_SMEARGLE) { Speed(50); HP(800); MaxHP(800); Moves(caller); }
        OPPONENT(SPECIES_EEVEE) { Speed(100); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_HUNTING_STRIKE); MOVE(player, caller); }
    } THEN {
        EXPECT_EQ(player->moves[0], MOVE_HUNTING_STRIKE);
        EXPECT_EQ(player->pp[0], caller == MOVE_SKETCH ? 20 : 5);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike called by Sleep Talk uses special damage without spending its PP")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Attack(50); SpAttack(100); Moves(MOVE_HUNTING_STRIKE, MOVE_SLEEP_TALK); Status1(STATUS1_SLEEP_TURN(3)); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_SLEEP_TALK); MOVE(opponent, MOVE_MIRROR_COAT); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HUNTING_STRIKE, player);
        HP_BAR(opponent);
        HP_BAR(player);
    } THEN {
        EXPECT_EQ(player->pp[0], 20);
    }
}

DOUBLE_BATTLE_TEST("Hunting Strike redirects Water before resolving a selected foe")
{
    GIVEN {
        PLAYER(SPECIES_SQUIRTLE);
        PLAYER(SPECIES_MEW);
        OPPONENT(SPECIES_CHARMANDER);
        OPPONENT(SPECIES_GASTRODON) { Ability(ABILITY_STORM_DRAIN); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_HUNTING_STRIKE, target: opponentLeft); }
    } THEN {
        EXPECT_EQ(opponentLeft->hp, opponentLeft->maxHP);
        EXPECT_EQ(opponentRight->statStages[STAT_SPATK], DEFAULT_STAT_STAGE + 1);
        EXPECT(CanTargetBattler(0, 1, MOVE_HUNTING_STRIKE));
        EXPECT(CanTargetBattler(0, 3, MOVE_HUNTING_STRIKE));
        EXPECT(!CanTargetBattler(0, 2, MOVE_HUNTING_STRIKE));
        EXPECT(!CanTargetBattler(1, 3, MOVE_HUNTING_STRIKE));
        EXPECT(CanTargetBattler(0, 2, MOVE_TACKLE));
        EXPECT_EQ(playerRight->hp, playerRight->maxHP);
    }
}

DOUBLE_BATTLE_TEST("Hunting Strike repeats against its chosen opponent under Instruct")
{
    GIVEN {
        PLAYER(SPECIES_MEW) { Speed(200); Moves(MOVE_HUNTING_STRIKE); }
        PLAYER(SPECIES_ORANGURU) { Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(50); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(60); HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_HUNTING_STRIKE, target: opponentRight); MOVE(playerRight, MOVE_INSTRUCT, target: playerLeft); }
    } SCENE {
        HP_BAR(opponentRight);
        HP_BAR(opponentRight);
    } THEN {
        EXPECT_EQ(playerLeft->pp[0], 18);
        EXPECT_EQ(opponentLeft->hp, opponentLeft->maxHP);
    }
}

AI_SINGLE_BATTLE_TEST("Hunting Strike identical scenes complete with native Gulp Missile loading", s16 damage)
{
    bool32 off;
    PARAMETRIZE { off = FALSE; }
    PARAMETRIZE { off = TRUE; }
    FORCE_MOVE_ANIM(TRUE);
    GIVEN {
        gBattleTestRunnerState->data.recordedBattle.battleScene = off;
        PLAYER(SPECIES_CRAMORANT) { Ability(ABILITY_GULP_MISSILE); Moves(MOVE_HUNTING_STRIKE); }
        OPPONENT(SPECIES_WOBBUFFET) { Moves(MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } SCENE {
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } THEN {
        EXPECT_EQ(!!(gHitMarker & HITMARKER_NO_ANIMATIONS), off);
        EXPECT_EQ(player->species, SPECIES_CRAMORANT_GULPING);
        EXPECT_EQ(player->pp[0], 19);
        EXPECT_EQ(gBattleControllerExecFlags, 0);
    } FINALLY {
        EXPECT_GT(results[0].damage, 0);
        EXPECT_EQ(results[0].damage, results[1].damage);
    }
}

AI_SINGLE_BATTLE_TEST("Hunting Strike AI uses projected stats and restores state across private inputs")
{
    bool32 special;
    PARAMETRIZE { special = FALSE; }
    PARAMETRIZE { special = TRUE; }
    GIVEN {
        PLAYER(SPECIES_CHARMANDER) { HP(800); MaxHP(800); Defense(200); SpDefense(50); Moves(MOVE_CELEBRATE); }
        OPPONENT(SPECIES_SQUIRTLE) { Level(50); Attack(special ? 50 : 100); SpAttack(special ? 100 : 50); Moves(MOVE_HUNTING_STRIKE); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE); }
    } THEN {
        EXPECT_LE(gBattleStruct->aiDelayFrames, 6);
        uq4_12_t eff;
        enum PartySlot slot = gBattlerPartyIndexes[1];
        gBattleStruct->dynamicMoveCategory = DAMAGE_CATEGORY_SPECIAL;
        gBattleStruct->dynamicMoveType = TYPE_GHOST;
        struct SimulatedDamage dmg = AI_CalcDamageSaveBattlers(MOVE_HUNTING_STRIKE, 1, 0, &eff, GIMMICK_NONE, GIMMICK_NONE);
        EXPECT_EQ(eff, UQ_4_12(2.0));
        EXPECT_EQ(dmg.maximum, special ? 176 : 48);
        // A trainer-wide Z projection cannot give a crystal-free slot Z power.
        EXPECT_EQ(AI_CalcDamageSaveBattlers(MOVE_HUNTING_STRIKE, 1, 0, &eff, GIMMICK_Z_MOVE, GIMMICK_NONE).maximum, dmg.maximum);
        EXPECT_EQ(AI_CalcDamageSaveBattlers(MOVE_HUNTING_STRIKE, 1, 0, &eff, GIMMICK_DYNAMAX, GIMMICK_NONE).maximum,
                  special ? 320 : 84);
        EXPECT_EQ(GetActiveGimmick(1), GIMMICK_NONE);
        EXPECT_EQ(gBattlerPartyIndexes[1], slot);
        EXPECT_EQ((u32)gBattleStruct->dynamicMoveType, TYPE_GHOST);
        EXPECT_EQ((u32)gBattleStruct->dynamicMoveCategory, DAMAGE_CATEGORY_SPECIAL);
        EXPECT_EQ(opponent->types[0], TYPE_WATER);
        EXPECT_EQ(opponent->attack, special ? 50 : 100);
        player->attack = 20;
        player->spAttack = 200;
        u32 first = AI_CalcDamageSaveBattlers(MOVE_HUNTING_STRIKE, 0, 1, &eff, GIMMICK_NONE, GIMMICK_NONE).maximum;
        player->attack = 200;
        player->spAttack = 20;
        EXPECT_EQ(AI_CalcDamageSaveBattlers(MOVE_HUNTING_STRIKE, 0, 1, &eff, GIMMICK_NONE, GIMMICK_NONE).maximum, first);
        EXPECT_EQ(player->attack, 200);
        EXPECT_EQ(player->spAttack, 20);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike uses physical Fighting or Poison Max power and physical Z damage")
{
    enum Species species;
    enum Move attack;
    enum Item item;
    PARAMETRIZE { species = SPECIES_MACHOP; attack = MOVE_MAX_KNUCKLE; item = ITEM_NONE; }
    PARAMETRIZE { species = SPECIES_EKANS; attack = MOVE_MAX_OOZE; item = ITEM_NONE; }
    PARAMETRIZE { species = SPECIES_MACHOP; attack = MOVE_ALL_OUT_PUMMELING; item = ITEM_FIGHTINIUM_Z; }
    GIVEN {
        PLAYER(species) { Item(item); Attack(110); SpAttack(50); HP(500); MaxHP(500); }
        OPPONENT(SPECIES_MEW) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_HUNTING_STRIKE, gimmick: item ? GIMMICK_Z_MOVE : GIMMICK_DYNAMAX); MOVE(opponent, MOVE_COUNTER); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, attack, player);
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_COUNTER, opponent);
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike follows public primary expenditure without promoting a secondary")
{
    GIVEN {
        PLAYER(SPECIES_CHARIZARD);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_BURN_UP); }
    } THEN {
        EXPECT_EQ(GetPublicPrimaryType(0), TYPE_MYSTERY);
        EXPECT_EQ(HuntingStrikeType(0, ABILITY_NONE), TYPE_MYSTERY);
        EXPECT_EQ(player->types[1], TYPE_FLYING);
    }
}

SINGLE_BATTLE_TEST("Hunting Strike takes ordinary Protean and Libero changes into the next action")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_PROTEAN; }
    PARAMETRIZE { ability = ABILITY_LIBERO; }
    GIVEN {
        PLAYER(SPECIES_EEVEE) { Ability(ability); }
        OPPONENT(SPECIES_GASTLY) { HP(800); MaxHP(800); }
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); }
        TURN { MOVE(player, MOVE_HUNTING_STRIKE); }
    } SCENE {
        HP_BAR(opponent);
        ANIMATION(ANIM_TYPE_MOVE, MOVE_HUNTING_STRIKE, player);
        HP_BAR(opponent);
    } THEN {
        EXPECT_EQ(player->types[0], TYPE_WATER);
    }
}
