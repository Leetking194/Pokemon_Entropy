#include "global.h"
#include "test/battle.h"
#include "battle_gimmick.h"
#include "battle_util.h"
#include "battle_terastal.h"

#define PLAYER_MODE ((u32)gBattleStruct->battlerState[B_BATTLER_0].virtualMode)

SINGLE_BATTLE_TEST("Mode copying uses the recipient's own bases and HP with Role Play, Trace and Entrainment")
{
    enum Move move;
    bool32 low, sourceLow;
    PARAMETRIZE { move = MOVE_ROLE_PLAY; low = TRUE; sourceLow = FALSE; }
    PARAMETRIZE { move = MOVE_ROLE_PLAY; low = FALSE; sourceLow = TRUE; }
    PARAMETRIZE { move = MOVE_ENTRAINMENT; low = TRUE; sourceLow = TRUE; }
    PARAMETRIZE { move = MOVE_NONE; low = TRUE; sourceLow = FALSE; }
    PARAMETRIZE { move = MOVE_NONE; low = FALSE; sourceLow = TRUE; }
    GIVEN {
        PLAYER(SPECIES_ALAKAZAM) {
            Ability(move == MOVE_NONE ? ABILITY_TRACE : ABILITY_INNER_FOCUS);
            Nature(NATURE_HARDY); SpAttackIV(31); SpeedIV(31); Level(50); Speed(140);
            if (low)
                HP(1);
        }
        OPPONENT(SPECIES_GARCHOMP) {
            Ability(ABILITY_RAGE_MODE); Speed(100);
            if (sourceLow)
                HP(1);
        }
    } WHEN {
        if (move == MOVE_ROLE_PLAY)
            TURN { MOVE(player, MOVE_ROLE_PLAY); }
        else if (move == MOVE_ENTRAINMENT)
            TURN { MOVE(opponent, MOVE_ENTRAINMENT); }
        else
            TURN {}
    } THEN {
        EXPECT_EQ(player->ability, ABILITY_RAGE_MODE);
        EXPECT_EQ(player->spAttack, low ? 173 : 155);
        EXPECT_EQ(player->speed, low ? 177 : 140);
        EXPECT_EQ(PLAYER_MODE, low ? VIRTUAL_RAGE_OWNS_FIRE : VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->types[2], low ? TYPE_FIRE : TYPE_MYSTERY);
    }
}

DOUBLE_BATTLE_TEST("Mode copying Doodle resolves separate native and opposite regional routes")
{
    GIVEN {
        PLAYER(SPECIES_DARMANITAN) { Ability(ABILITY_SHEER_FORCE); HP(1); }
        PLAYER(SPECIES_DARMANITAN_GALAR) { Ability(ABILITY_GORILLA_TACTICS); HP(1); }
        OPPONENT(SPECIES_WYNAUT) { Ability(ABILITY_ZEN_MODE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_DOODLE, target: opponentLeft); }
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_DARMANITAN_ZEN);
        EXPECT_EQ(playerLeft->ability, ABILITY_ZEN_MODE);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(playerRight->species, SPECIES_DARMANITAN_GALAR_STANDARD);
        EXPECT_EQ(playerRight->types[2], TYPE_PSYCHIC);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_2), ABILITY_ZEN_MODE);
    }
}

DOUBLE_BATTLE_TEST("Mode copying Receiver and Power of Alchemy activate independently of the fainted ally")
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_RECEIVER; }
    PARAMETRIZE { ability = ABILITY_POWER_OF_ALCHEMY; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_WOBBUFFET);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ability); HP(1); }
        OPPONENT(SPECIES_SNORLAX) { Ability(ABILITY_ZEN_MODE); HP(1); }
    } WHEN {
        TURN { MOVE(playerLeft, MOVE_SCRATCH, target: opponentRight); }
    } THEN {
        EXPECT_EQ(opponentLeft->ability, ABILITY_ZEN_MODE);
        EXPECT_EQ(opponentLeft->types[2], TYPE_PSYCHIC);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_1), ABILITY_ZEN_MODE);
        EXPECT_EQ(GetVirtualModeAbility(B_BATTLER_3), ABILITY_NONE);
    }
}

SINGLE_BATTLE_TEST("Mode copying Transform discards old ownership before copying equal and displaced third slots")
{
    enum Ability ability;
    bool32 displaced;
    PARAMETRIZE { ability = ABILITY_ZEN_MODE; displaced = FALSE; }
    PARAMETRIZE { ability = ABILITY_RAGE_MODE; displaced = FALSE; }
    PARAMETRIZE { ability = ABILITY_RAGE_MODE; displaced = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ability); MaxHP(200); HP(80); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ability); HP(1); Moves(MOVE_RECOVER, MOVE_CELEBRATE, MOVE_SWORDS_DANCE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, displaced ? MOVE_TRICK_OR_TREAT : MOVE_CELEBRATE); MOVE(opponent, MOVE_SWORDS_DANCE); }
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 0); SWITCH(opponent, 1); }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->species, SPECIES_GARCHOMP);
        EXPECT_EQ(player->ability, ability);
        EXPECT_EQ(player->types[2], displaced ? TYPE_GHOST : ability == ABILITY_ZEN_MODE ? TYPE_PSYCHIC : TYPE_FIRE);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(player->moves[0], MOVE_RECOVER);
        EXPECT_EQ(player->hp, 180);
        EXPECT_GT(player->speed, 0);
        if (ability == ABILITY_RAGE_MODE)
            EXPECT_GT(player->attack, GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_ATK));
        else
            EXPECT_GT(player->defense, GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_DEF));
    }
}

SINGLE_BATTLE_TEST("Mode copying inactive Transform never activates on damage")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { MaxHP(200); HP(150); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); Level(50); Moves(MOVE_CELEBRATE, MOVE_SEISMIC_TOSS); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 0); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->hp, 100);
        EXPECT_EQ(player->ability, ABILITY_RAGE_MODE);
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
    }
}

SINGLE_BATTLE_TEST("Mode copying failed Transform keeps the user's grant and bonuses")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_SUBSTITUTE); }
        TURN { MOVE(player, MOVE_TRANSFORM); }
    } THEN {
        EXPECT(!player->volatiles.transformed);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_RAGE_OWNS_FIRE);
        EXPECT_EQ(player->types[2], TYPE_FIRE);
        EXPECT_GT(player->attack, GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_ATK));
    }
}

SINGLE_BATTLE_TEST("Mode copying later Imposter and manual Transform preserve an active snapshot through Max")
{
    bool32 imposter, expire;
    PARAMETRIZE { imposter = FALSE; expire = FALSE; }
    PARAMETRIZE { imposter = FALSE; expire = TRUE; }
    PARAMETRIZE { imposter = TRUE; expire = FALSE; }
    PARAMETRIZE { imposter = TRUE; expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_WYNAUT);
        PLAYER(SPECIES_DITTO) { Ability(imposter ? ABILITY_IMPOSTER : ABILITY_LIMBER); DynamaxLevel(10); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); Moves(MOVE_SCRATCH, MOVE_CELEBRATE); }
    } WHEN {
        TURN { SWITCH(player, 1); }
        if (!imposter)
            TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 1, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, moveSlot: 1); }
            TURN { MOVE(player, moveSlot: 1); }
        }
    } THEN {
        EXPECT(player->volatiles.transformed);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ(player->speed, opponent->speed);
        EXPECT_EQ(player->types[2], TYPE_FIRE);
        EXPECT_EQ(player->ability, ABILITY_RAGE_MODE);
        EXPECT_EQ(GetActiveGimmick(B_BATTLER_0), expire ? GIMMICK_NONE : GIMMICK_DYNAMAX);
    }
}

SINGLE_BATTLE_TEST("Mode copying ordinary Max preserves acquired stats, stages and owned, displaced or removed Fire")
{
    enum Move move = MOVE_NONE;
    bool32 expire = FALSE;
    for (u32 j = 0; j < 2; j++) {
        PARAMETRIZE { move = MOVE_CELEBRATE; expire = j; }
        PARAMETRIZE { move = MOVE_TRICK_OR_TREAT; expire = j; }
        PARAMETRIZE { move = MOVE_BURN_UP; expire = j; }
        PARAMETRIZE { move = MOVE_SOAK; expire = j; }
    }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) {
            Ability(ABILITY_ROUGH_SKIN); Nature(NATURE_HARDY); AttackIV(31); SpeedIV(31); HPIV(31); Level(50);
            HP(91); DynamaxLevel(10); Moves(MOVE_ROLE_PLAY, MOVE_SWORDS_DANCE, MOVE_BURN_UP, MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Ability(ABILITY_RAGE_MODE); MaxHP(1500); HP(1500); }
    } WHEN {
        TURN { MOVE(player, MOVE_ROLE_PLAY); }
        TURN { MOVE(player, MOVE_SWORDS_DANCE); }
        if (move == MOVE_BURN_UP)
            TURN { MOVE(player, move); }
        else
            TURN { MOVE(opponent, move); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } SCENE {
        MESSAGE("Rage Mode triggered!");
        NOT MESSAGE("Rage Mode triggered!");
    } THEN {
        EXPECT_EQ(player->hp, expire ? 91 : 182);
        EXPECT_EQ(player->maxHP, expire ? 183 : 366);
        EXPECT_EQ(player->ability, ABILITY_RAGE_MODE);
        EXPECT_EQ(player->attack, 160);
        EXPECT_EQ(player->speed, 142);
        EXPECT_EQ(player->statStages[STAT_ATK], DEFAULT_STAT_STAGE + 2);
        EXPECT_EQ(player->types[0], move == MOVE_SOAK ? TYPE_WATER : TYPE_DRAGON);
        EXPECT_EQ(player->types[1], move == MOVE_SOAK ? TYPE_WATER : TYPE_GROUND);
        EXPECT_EQ(player->types[2], move == MOVE_CELEBRATE ? TYPE_FIRE : move == MOVE_TRICK_OR_TREAT ? TYPE_GHOST : TYPE_MYSTERY);
        EXPECT_EQ(PLAYER_MODE, move == MOVE_CELEBRATE ? VIRTUAL_RAGE_OWNS_FIRE : VIRTUAL_RAGE);
    }
}

SINGLE_BATTLE_TEST("Mode copying Max uses scaled HP for damage and healing")
{
    bool32 heal;
    PARAMETRIZE { heal = FALSE; }
    PARAMETRIZE { heal = TRUE; }
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_ZEN_MODE); HPIV(31); Level(50); HP(116); DynamaxLevel(10); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        if (heal)
            TURN { MOVE(player, MOVE_SCRATCH); MOVE(opponent, MOVE_HEAL_PULSE); }
    } SCENE {
        HP_BAR(player, damage: 50);
        MESSAGE("Zen Mode triggered!");
        if (heal)
            MESSAGE("Zen Mode ended!");
    } THEN {
        EXPECT_EQ(player->maxHP, 366);
        EXPECT_EQ(player->hp, heal ? 274 : 182);
        EXPECT_EQ(player->types[2], heal ? TYPE_MYSTERY : TYPE_PSYCHIC);
    }
}

SINGLE_BATTLE_TEST("Mode copying Mega X uses fresh bases and distinguishes retained, gained and replaced Zen")
{
    enum Ability before, after;
    bool32 displaced;
    PARAMETRIZE { before = ABILITY_ZEN_MODE; after = ABILITY_ZEN_MODE; displaced = FALSE; }
    PARAMETRIZE { before = ABILITY_ZEN_MODE; after = ABILITY_ZEN_MODE; displaced = TRUE; }
    PARAMETRIZE { before = ABILITY_ZEN_MODE; after = ABILITY_TOUGH_CLAWS; displaced = FALSE; }
    PARAMETRIZE { before = ABILITY_BLAZE; after = ABILITY_ZEN_MODE; displaced = FALSE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(before); FormAbility(SPECIES_CHARIZARD_MEGA_X, after); Item(ITEM_CHARIZARDITE_X);
            Nature(NATURE_HARDY); DefenseIV(31); SpeedIV(31); Level(50); HP(1);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (displaced)
            TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_MEGA); }
    } SCENE {
        MESSAGE("Zen Mode triggered!");
        NOT MESSAGE("Zen Mode triggered!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_CELEBRATE, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_CHARIZARD_MEGA_X);
        EXPECT_EQ(player->ability, after);
        EXPECT_EQ(player->defense, after == ABILITY_ZEN_MODE ? 162 : 131);
        EXPECT_EQ(player->speed, after == ABILITY_ZEN_MODE ? 80 : 120);
        EXPECT_EQ(player->types[0], TYPE_FIRE);
        EXPECT_EQ(player->types[1], TYPE_DRAGON);
        EXPECT_EQ(player->types[2], displaced ? TYPE_GHOST : after == ABILITY_ZEN_MODE ? TYPE_PSYCHIC : TYPE_MYSTERY);
        EXPECT_EQ(PLAYER_MODE, displaced ? VIRTUAL_ZEN : after == ABILITY_ZEN_MODE ? VIRTUAL_ZEN_OWNS_PSYCHIC : VIRTUAL_MODE_INACTIVE);
    }
}

SINGLE_BATTLE_TEST("Mode copying Gigantamax retains or replaces Zen through expiration and early departure")
{
    enum Ability after = ABILITY_NONE;
    u32 phase = 0;
    for (u32 j = 0; j < 3; j++) {
        PARAMETRIZE { after = ABILITY_ZEN_MODE; phase = j; }
        PARAMETRIZE { after = ABILITY_BLAZE; phase = j; }
    }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_ZEN_MODE); FormAbility(SPECIES_CHARIZARD_GMAX, after); GigantamaxFactor(TRUE);
            Nature(NATURE_HARDY); DefenseIV(31); Level(50); HP(40); DynamaxLevel(10); Moves(MOVE_CELEBRATE);
        }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_TRICK_OR_TREAT); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (phase == 1) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
        if (phase == 2) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        bool32 active = phase != 0 || after == ABILITY_ZEN_MODE;
        bool32 continuous = phase != 2 && after == ABILITY_ZEN_MODE;
        EXPECT_EQ(player->species, phase == 0 ? SPECIES_CHARIZARD_GMAX : SPECIES_CHARIZARD);
        EXPECT_EQ(player->ability, phase == 0 ? after : ABILITY_ZEN_MODE);
        EXPECT_EQ(player->hp, phase == 0 ? 80 : 40);
        EXPECT_EQ(player->defense, active ? 141 : 98);
        EXPECT_EQ(player->types[2], continuous ? TYPE_GHOST : active ? TYPE_PSYCHIC : TYPE_MYSTERY);
        EXPECT_EQ(PLAYER_MODE, continuous ? VIRTUAL_ZEN : active ? VIRTUAL_ZEN_OWNS_PSYCHIC : VIRTUAL_MODE_INACTIVE);
    }
}

SINGLE_BATTLE_TEST("Mode copying preserves split pairs and Speed Swap across ordinary Max and genuine Mega")
{
    bool32 mega;
    PARAMETRIZE { mega = TRUE; }
    PARAMETRIZE { mega = FALSE; }
    GIVEN {
        PLAYER(SPECIES_CHARIZARD) {
            Ability(ABILITY_ZEN_MODE); HP(1); Speed(110);
            if (mega) {
                Item(ITEM_CHARIZARDITE_X);
                FormAbility(SPECIES_CHARIZARD_MEGA_X, ABILITY_ZEN_MODE);
            }
        }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(75); }
    } WHEN {
        TURN { MOVE(player, MOVE_POWER_SPLIT); MOVE(opponent, MOVE_GUARD_SPLIT); }
        TURN { MOVE(player, MOVE_SPEED_SWAP); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: mega ? GIMMICK_MEGA : GIMMICK_DYNAMAX); }
        if (!mega) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } THEN {
        EXPECT_EQ(player->attack, opponent->attack);
        EXPECT_EQ(player->defense, opponent->defense);
        EXPECT_EQ(player->spAttack, opponent->spAttack);
        EXPECT_EQ(player->spDefense, opponent->spDefense);
        EXPECT_EQ(player->speed, 75);
        EXPECT(player->splitAttack && player->splitDefense && player->volatiles.speedSwapped);
        EXPECT(gBattleStruct->battlerState[B_BATTLER_0].guardSplit && gBattleStruct->battlerState[B_BATTLER_0].powerSplit);
    }
}

SINGLE_BATTLE_TEST("Mode copying a half-HP Max round trip reconciles only the actual thresholds")
{
    GIVEN {
        PLAYER(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HPIV(31); Level(50); HP(92); DynamaxLevel(10); Moves(MOVE_SCRATCH); }
        OPPONENT(SPECIES_WOBBUFFET) { Level(1); MaxHP(2000); HP(2000); Defense(500); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SEISMIC_TOSS); }
        TURN { MOVE(player, MOVE_SCRATCH); }
        TURN { MOVE(player, MOVE_SCRATCH); }
    } SCENE {
        HP_BAR(player, damage: 1);
        MESSAGE("Rage Mode triggered!");
        NOT MESSAGE("Rage Mode triggered!");
        MESSAGE("Rage Mode ended!");
    } THEN {
        EXPECT_EQ(player->hp, 92);
        EXPECT_EQ(player->maxHP, 183);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("Mode copying native Max crosses into canonical forms without virtual stats")
{
    bool32 galar;
    PARAMETRIZE { galar = FALSE; }
    PARAMETRIZE { galar = TRUE; }
    GIVEN {
        PLAYER(galar ? SPECIES_DARMANITAN_GALAR : SPECIES_DARMANITAN) {
            Ability(galar ? ABILITY_RAGE_MODE : ABILITY_ZEN_MODE); HPIV(31); AttackIV(31); Nature(NATURE_HARDY);
            Level(50); HP(115); DynamaxLevel(10); Moves(MOVE_SCRATCH);
        }
        OPPONENT(SPECIES_WOBBUFFET) { Level(50); MaxHP(1000); HP(1000); }
    } WHEN {
        TURN { MOVE(player, MOVE_SCRATCH, gimmick: GIMMICK_DYNAMAX); MOVE(opponent, MOVE_SEISMIC_TOSS); }
    } THEN {
        EXPECT_EQ(player->hp, 180);
        EXPECT_EQ(player->maxHP, 360);
        EXPECT_EQ(player->species, galar ? SPECIES_DARMANITAN_GALAR_ZEN : SPECIES_DARMANITAN_ZEN);
        EXPECT_EQ(player->attack, galar ? 180 : 50);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
    }
}

SINGLE_BATTLE_TEST("Mode copying a native Zen appearance remains a snapshot after its source heals")
{
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); }
        OPPONENT(SPECIES_DARMANITAN) { Ability(ABILITY_ZEN_MODE); HP(1); MaxHP(200); Moves(MOVE_RECOVER, MOVE_CELEBRATE); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 1); MOVE(opponent, MOVE_RECOVER); }
    } THEN {
        EXPECT_EQ(opponent->species, SPECIES_DARMANITAN_STANDARD);
        EXPECT_EQ(player->species, SPECIES_DARMANITAN_ZEN);
        EXPECT_EQ(player->types[1], TYPE_PSYCHIC);
        EXPECT_EQ(player->types[2], TYPE_MYSTERY);
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
        EXPECT_LT(player->attack, opponent->attack);
    }
}

SINGLE_BATTLE_TEST("Mode copying snapshot retains Fire STAB and Stellar expenditure after the source heals")
{
    enum Type tera;
    PARAMETRIZE { tera = TYPE_WATER; }
    PARAMETRIZE { tera = TYPE_STELLAR; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_LIMBER); TeraType(tera); }
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); MaxHP(1000); HP(400); Moves(MOVE_EMBER, MOVE_RECOVER); }
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 0, gimmick: GIMMICK_TERA); MOVE(opponent, MOVE_RECOVER); }
    } THEN {
        EXPECT_EQ(PLAYER_MODE, VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(opponent->types[2], TYPE_MYSTERY);
        EXPECT_EQ(player->types[2], TYPE_FIRE);
        EXPECT_GT(player->attack, opponent->attack);
        struct DamageContext ctx = { .battlerAtk = B_BATTLER_0, .moveType = TYPE_FIRE };
        EXPECT_EQ(GetTeraMultiplier(&ctx), UQ_4_12(1.5));
        if (tera == TYPE_STELLAR)
            EXPECT(!IsTypeStellarBoosted(B_BATTLER_0, TYPE_FIRE));
        enum Type types[3];
        GetBattlerTypes(B_BATTLER_0, FALSE, types);
        EXPECT_EQ(types[2], tera == TYPE_STELLAR ? TYPE_FIRE : TYPE_WATER);
    }
}

SINGLE_BATTLE_TEST("Mode copying source faint leaves the snapshot intact until a true switch")
{
    bool32 leave;
    PARAMETRIZE { leave = FALSE; }
    PARAMETRIZE { leave = TRUE; }
    GIVEN {
        PLAYER(SPECIES_DITTO) { Ability(ABILITY_ZEN_MODE); HP(1); Moves(MOVE_TRANSFORM, MOVE_CELEBRATE); }
        PLAYER(SPECIES_WYNAUT);
        OPPONENT(SPECIES_GARCHOMP) { Ability(ABILITY_RAGE_MODE); HP(1); Moves(MOVE_SCRATCH, MOVE_CELEBRATE); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_TRANSFORM); }
        TURN { MOVE(player, moveSlot: 0); SEND_OUT(opponent, 1); }
        if (leave) {
            TURN { SWITCH(player, 1); }
            TURN { SWITCH(player, 0); }
        }
    } THEN {
        EXPECT_EQ(player->species, leave ? SPECIES_DITTO : SPECIES_GARCHOMP);
        EXPECT_EQ(player->ability, leave ? ABILITY_ZEN_MODE : ABILITY_RAGE_MODE);
        EXPECT_EQ(PLAYER_MODE, leave ? VIRTUAL_ZEN_OWNS_PSYCHIC : VIRTUAL_MODE_INACTIVE);
        EXPECT_EQ(player->types[2], leave ? TYPE_PSYCHIC : TYPE_FIRE);
        EXPECT_EQ(player->moves[0], leave ? MOVE_TRANSFORM : MOVE_SCRATCH);
    }
}

SINGLE_BATTLE_TEST("Mode copying Gigantamax gains Rage before acting and releases it on reversion")
{
    bool32 expire;
    PARAMETRIZE { expire = FALSE; }
    PARAMETRIZE { expire = TRUE; }
    GIVEN {
        PLAYER(SPECIES_VENUSAUR) {
            Ability(ABILITY_OVERGROW); GigantamaxFactor(TRUE); FormAbility(SPECIES_VENUSAUR_GMAX, ABILITY_RAGE_MODE);
            Nature(NATURE_HARDY); SpeedIV(31); Level(50); HP(40); DynamaxLevel(10); Moves(MOVE_CELEBRATE);
        }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_DYNAMAX); }
        if (expire) {
            TURN { MOVE(player, MOVE_CELEBRATE); }
            TURN { MOVE(player, MOVE_CELEBRATE); }
        }
    } SCENE {
        MESSAGE("Rage Mode triggered!");
        ANIMATION(ANIM_TYPE_MOVE, MOVE_MAX_GUARD, player);
        NOT MESSAGE("Rage Mode triggered!");
    } THEN {
        EXPECT_EQ(player->species, expire ? SPECIES_VENUSAUR : SPECIES_VENUSAUR_GMAX);
        EXPECT_EQ(player->ability, expire ? ABILITY_OVERGROW : ABILITY_RAGE_MODE);
        EXPECT_EQ(PLAYER_MODE, expire ? VIRTUAL_MODE_INACTIVE : VIRTUAL_RAGE_OWNS_FIRE);
        EXPECT_EQ(player->types[2], expire ? TYPE_MYSTERY : TYPE_FIRE);
        EXPECT_EQ(player->speed, expire ? 100 : 133);
    }
}
