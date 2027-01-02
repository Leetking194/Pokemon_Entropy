#include "global.h"
#include "battle.h"
#include "pokemon.h"
#include "battle_util.h"
#include "constants/hold_effects.h"
#include "battle_public_types.h"

STATIC_ASSERT(NUMBER_OF_MON_TYPES <= PUBLIC_TYPE_ABSENT, PublicTypeSentinelCollision);
STATIC_ASSERT(sizeof(struct PublicTypeRecord) == 7, PublicTypeRecordSize);
STATIC_ASSERT(__alignof__(struct PublicTypeRecord) == 1, PublicTypeRecordAlignment);

static bool32 IsCoreValue(u8 type)
{
    return (type > TYPE_NONE && type < NUMBER_OF_MON_TYPES && type != TYPE_MYSTERY && type != TYPE_STELLAR)
        || type == PUBLIC_TYPE_ABSENT || type == PUBLIC_TYPE_UNKNOWN;
}

static struct PublicDefense DefensiveSlots(struct PublicTypeRecord record)
{
    bool32 adapted = record.adaptation[0] != TYPE_NONE || record.adaptation[1] != TYPE_NONE;
    if (!(record.flags & PUBLIC_TYPE_VALID)
     || !IsCoreValue(record.foundation[0]) || !IsCoreValue(record.foundation[1]) || !IsCoreValue(record.added)
     || (adapted && (!IsCoreValue(record.adaptation[0]) || !IsCoreValue(record.adaptation[1])))
     || record.tera == PUBLIC_TYPE_ABSENT
     || (record.tera != TYPE_NONE && record.tera != TYPE_STELLAR && !IsCoreValue(record.tera)))
        return (struct PublicDefense){0};

    const u8 *core = adapted ? record.adaptation : record.foundation;
    u8 first = core[0], second = core[1], added = record.added;
    if (record.tera == PUBLIC_TYPE_UNKNOWN)
    {
        // Stellar remains possible.
        first = second = added = PUBLIC_TYPE_UNKNOWN;
    }
    else if (record.tera != TYPE_NONE && record.tera != TYPE_STELLAR)
    {
        first = record.tera;
        second = added = PUBLIC_TYPE_ABSENT;
    }
    else if (record.tera == TYPE_NONE && (record.flags & PUBLIC_TYPE_ROOST))
    {
        if (first == TYPE_FLYING && second == TYPE_FLYING)
            first = second = B_ROOST_PURE_FLYING >= GEN_5 ? TYPE_NORMAL : PUBLIC_TYPE_ABSENT;
        else if (first == TYPE_FLYING)
            first = PUBLIC_TYPE_ABSENT;
        else if (second == TYPE_FLYING)
            second = PUBLIC_TYPE_ABSENT;
    }

    return (struct PublicDefense){
        .core = {first, second}, .added = added, .tera = record.tera, .available = TRUE,
    };
}

struct PublicDefense ProjectPublicDefense(struct PublicTypeRecord record)
{
    struct PublicDefense slots = DefensiveSlots(record);
    if (!slots.available)
        return slots;

    u8 first = slots.core[0], second = slots.core[1], added = slots.added;
    if (first == PUBLIC_TYPE_ABSENT)
    {
        first = second;
        second = PUBLIC_TYPE_ABSENT;
    }
    if (first == second && first != PUBLIC_TYPE_UNKNOWN)
        second = PUBLIC_TYPE_ABSENT;
    if (added != PUBLIC_TYPE_UNKNOWN && (added == first || added == second))
        added = PUBLIC_TYPE_ABSENT;

    return (struct PublicDefense){
        .core = {first, second},
        .added = added,
        .tera = record.tera,
        .available = TRUE,
        .certain = first != PUBLIC_TYPE_UNKNOWN && second != PUBLIC_TYPE_UNKNOWN && added != PUBLIC_TYPE_UNKNOWN,
    };
}

struct PublicDefense GetPublicDefense(enum BattlerId battler)
{
    if (!gMain.inBattle || gBattleStruct == NULL || gBattlersCount > MAX_BATTLERS_COUNT || (u32)battler >= gBattlersCount
     || (gBattleScripting.monCaught && !IsOnPlayerSide(battler))
     || HasAnyBattleFlags(BATTLE_TYPE_GHOST | BATTLE_TYPE_SAFARI | BATTLE_TYPE_CATCH_TUTORIAL)
     || GetBattlerPosition(battler) >= MAX_POSITION_COUNT || GetBattlerAtPosition(GetBattlerPosition(battler)) != battler
     || !IsBattlerAlive(battler) || gBattleStruct->battlerState[battler].notOnField
     || gBattlerPartyIndexes[battler] >= PARTY_SIZE)
        return (struct PublicDefense){0};

    enum Species species = gBattleStruct->publicSpecies[battler];
    if (species == SPECIES_NONE || species >= NUM_SPECIES || species == SPECIES_EGG)
        return (struct PublicDefense){0};
    return ProjectPublicDefense(gBattleStruct->publicTypes[battler]);
}

// Unlike display icons, a primary-type move cannot fill an expended slot
// from the second type. Keep the same visibility checks as GetPublicDefense.
enum Type GetPublicPrimaryType(enum BattlerId battler)
{
    if (!GetPublicDefense(battler).available)
        return TYPE_NONE;
    u8 type = DefensiveSlots(gBattleStruct->publicTypes[battler]).core[0];
    if (type == PUBLIC_TYPE_ABSENT)
        return TYPE_MYSTERY;
    return type == PUBLIC_TYPE_UNKNOWN ? TYPE_NONE : type;
}

void PublishBattlerIntroduction(enum BattlerId battler, enum Species species)
{
    if ((u32)battler >= gBattlersCount || battler >= MAX_BATTLERS_COUNT)
        return;

    // A Max release can reuse the ball callback for a continuing occupant.
    bool32 entering = gBattleStruct->publicSpecies[battler] == SPECIES_NONE;
    if (!entering && species < NUM_SPECIES && gSpeciesInfo[species].isGigantamax)
    {
        PublishNativeForm(battler, species);
        return;
    }
    PublishBattlerSpecies(battler, species);
    species = gBattleStruct->publicSpecies[battler];
    if (entering && species != SPECIES_NONE && species != SPECIES_EGG)
    {
        gBattleStruct->publicTypes[battler] = (struct PublicTypeRecord){
            .foundation = {GetSpeciesType(species, 0), GetSpeciesType(species, 1)},
            .added = PUBLIC_TYPE_ABSENT,
            .flags = PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE | PUBLIC_TYPE_INDEPENDENT,
        };
    }
}

void RetireBattlerPresentation(enum BattlerId battler)
{
    gBattleStruct->pendingItemType &= ~(1u << battler);
    gBattleStruct->publicSpecies[battler] = SPECIES_NONE;
    gBattleStruct->publicTypes[battler] = (struct PublicTypeRecord){0};
}

void ExchangeBattlerPresentations(enum BattlerId first, enum BattlerId second)
{
    enum Species species;
    struct PublicTypeRecord types;
    if (((gBattleStruct->pendingItemType >> first) ^ (gBattleStruct->pendingItemType >> second)) & 1)
        gBattleStruct->pendingItemType ^= (1u << first) | (1u << second);
    SWAP(gBattleStruct->publicSpecies[first], gBattleStruct->publicSpecies[second], species);
    SWAP(gBattleStruct->publicTypes[first], gBattleStruct->publicTypes[second], types);
}

// Events can edit an introduced occupant, never establish one.
static struct PublicTypeRecord *EventRecord(enum BattlerId battler)
{
    if (gBattleStruct == NULL || (u32)battler >= gBattlersCount || battler >= MAX_BATTLERS_COUNT
     || !(gBattleStruct->publicTypes[battler].flags & PUBLIC_TYPE_VALID))
        return NULL;
    return &gBattleStruct->publicTypes[battler];
}

// A new absolute core drops the old type and its provenance. A live
// Mimicry recipient can still be reset at terrain end, even after Soak.
// Only the recipient's own outstanding expiration risk can survive a copy.
static u8 ReplacementFlags(const struct PublicTypeRecord *row)
{
    u8 keep = PUBLIC_TYPE_ROOST;
    if (gFieldTimers.terrain != B_TERRAIN_NONE)
        keep |= PUBLIC_TYPE_LINKED_TERRAIN;
    return PUBLIC_TYPE_VALID | (row->flags & keep);
}

void PublishTypeReplacement(enum BattlerId battler, enum Type type)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || type >= NUMBER_OF_MON_TYPES || !IsCoreValue(type))
        return;

    *row = (struct PublicTypeRecord){
        .foundation = {type, type},
        .added = PUBLIC_TYPE_ABSENT,
        .tera = row->tera,
        .flags = ReplacementFlags(row),
    };
}

void PublishAdditionalType(enum BattlerId battler, enum Type type)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || (type != TYPE_GRASS && type != TYPE_GHOST))
        return;

    // Even a matching grant now belongs to the move.
    row->added = type;
    row->flags &= ~PUBLIC_TYPE_DEPENDENCY_MASK;
}

void PublishRoost(enum BattlerId battler)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row != NULL)
        row->flags |= PUBLIC_TYPE_ROOST;
}

void ExpirePublicRoost(enum BattlerId battler)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row != NULL)
        row->flags &= ~PUBLIC_TYPE_ROOST;
}

void PublishTypeExpenditure(enum BattlerId battler, enum Type type)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || row->tera != TYPE_NONE || (type != TYPE_FIRE && type != TYPE_ELECTRIC))
        return;

    // Rebase a relative foundation later even if the disguise lacked this type.
    if (row->flags & PUBLIC_TYPE_SPECIES_RELATIVE)
        row->flags |= type == TYPE_FIRE ? PUBLIC_TYPE_SPENT_FIRE : PUBLIC_TYPE_SPENT_ELECTRIC;

    for (u32 i = 0; i < 2; i++)
    {
        if (row->foundation[i] == type)
            row->foundation[i] = PUBLIC_TYPE_ABSENT;
        if (row->adaptation[i] == type)
            row->adaptation[i] = PUBLIC_TYPE_ABSENT;
    }
    if (row->added == type)
    {
        row->added = PUBLIC_TYPE_ABSENT;
        row->flags &= ~PUBLIC_TYPE_DEPENDENCY_MASK;
    }
}

// The disclosed species replaces only an innate foundation. An independent
// conversion, addition or mask survives the end of the disguise.
void PublishIllusionReveal(enum BattlerId battler, enum Species species)
{
    if (gBattleStruct == NULL || battler >= MAX_BATTLERS_COUNT || battler >= gBattlersCount)
        return;
    PublishBattlerSpecies(battler, species);
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || !(row->flags & PUBLIC_TYPE_SPECIES_RELATIVE)
     || species == SPECIES_NONE || species >= NUM_SPECIES || species == SPECIES_EGG)
        return;

    for (u32 i = 0; i < 2; i++)
    {
        u8 type = GetSpeciesType(species, i);
        if ((type == TYPE_FIRE && (row->flags & PUBLIC_TYPE_SPENT_FIRE))
         || (type == TYPE_ELECTRIC && (row->flags & PUBLIC_TYPE_SPENT_ELECTRIC)))
            type = PUBLIC_TYPE_ABSENT;
        row->foundation[i] = type;
    }
    // A weather pair can have retained the old secondary or duplicated
    // its primary. Do not infer which from concealed Forecast state.
    if (row->adaptation[1] != TYPE_NONE && row->adaptation[1] != PUBLIC_TYPE_ABSENT
     && row->adaptation[1] != row->foundation[1])
        row->adaptation[1] = PUBLIC_TYPE_UNKNOWN;
}

void PublishNativeForm(enum BattlerId battler, enum Species species)
{
    if (gBattleStruct == NULL || battler >= MAX_BATTLERS_COUNT || battler >= gBattlersCount)
        return;
    struct PublicTypeRecord *row = EventRecord(battler);
    enum Species previous = gBattleStruct->publicSpecies[battler];
    PublishBattlerSpecies(battler, species);
    if (row == NULL || species == SPECIES_NONE || species >= NUM_SPECIES || species == SPECIES_EGG)
        return;

    const struct SpeciesInfo *form = &gSpeciesInfo[species];
    struct PublicTypeRecord next = {
        .foundation = {form->types[0], form->types[1]},
        .added = PUBLIC_TYPE_ABSENT,
        .flags = PUBLIC_TYPE_VALID | PUBLIC_TYPE_SPECIES_RELATIVE | (row->flags & PUBLIC_TYPE_ROOST),
        .tera = row->tera,
    };

    bool32 announced = (row->flags & (PUBLIC_TYPE_SPECIES_RELATIVE | PUBLIC_TYPE_ITEM_CORE)) == PUBLIC_TYPE_ITEM_CORE;
    bool32 refreshing = gBattleStruct->pendingItemType & (1u << battler);
    // A retained announcement has its own public foundation. Do not replace
    // it with the generic form projection during the animation.
    if (announced && refreshing)
        return;

    // Gimmick forms do not establish the previous ability. A retained
    // override and the ordinary reset may disagree on individual slots.
    bool32 independent = form->isMegaEvolution || form->isPrimalReversion || form->isUltraBurst
                      || form->isGigantamax || (previous < NUM_SPECIES && gSpeciesInfo[previous].isGigantamax);
    if (independent && (!(row->flags & PUBLIC_TYPE_SPECIES_RELATIVE)
                     || (row->flags & (PUBLIC_TYPE_SPENT_FIRE | PUBLIC_TYPE_SPENT_ELECTRIC))))
    {
        for (u32 i = 0; i < 2; i++)
            if (next.foundation[i] != row->foundation[i])
                next.foundation[i] = PUBLIC_TYPE_UNKNOWN;
    }
    if (row->adaptation[0] != TYPE_NONE)
    {
        // Join continuation of the public weather contribution with reset.
        next.adaptation[0] = row->adaptation[0] == next.foundation[0] ? next.foundation[0] : PUBLIC_TYPE_UNKNOWN;
        // ApplyForecastType duplicates its primary only on a monotype.
        next.adaptation[1] = form->types[0] == form->types[1] ? next.adaptation[0] : next.foundation[1];
    }
    if (row->added != PUBLIC_TYPE_ABSENT && (independent || row->adaptation[0] != TYPE_NONE
        || (row->flags & PUBLIC_TYPE_DEPENDENCY_MASK)))
    {
        next.added = PUBLIC_TYPE_UNKNOWN;
        next.flags |= PUBLIC_TYPE_UNRESOLVED;
    }
    if (announced || refreshing)
    {
        next.added = row->added;
        next.flags &= ~PUBLIC_TYPE_DEPENDENCY_MASK;
        next.flags |= row->flags & PUBLIC_TYPE_DEPENDENCY_MASK;
    }
    *row = next;
}

static void InstallCopy(struct PublicTypeRecord *row, u8 first, u8 second, u8 added)
{
    *row = (struct PublicTypeRecord){
        .foundation = {first, second},
        .added = added,
        .tera = row->tera,
        .flags = ReplacementFlags(row),
    };
}

void PublishTransformTypes(enum BattlerId copier, enum BattlerId source)
{
    struct PublicTypeRecord *row = EventRecord(copier);
    const struct PublicTypeRecord *target = EventRecord(source);
    if (row == NULL)
        return;
    if (target == NULL)
    {
        InstallCopy(row, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN);
        return;
    }

    // Raw underlying membership, including holes. No weather ownership.
    const u8 *core = target->adaptation[0] != TYPE_NONE ? target->adaptation : target->foundation;
    InstallCopy(row, core[0], core[1], target->added);
}

void PublishReflectTypes(enum BattlerId copier, enum BattlerId source)
{
    struct PublicTypeRecord *row = EventRecord(copier);
    const struct PublicTypeRecord *target = EventRecord(source);
    if (row == NULL)
        return;
    struct PublicDefense slots = target == NULL ? (struct PublicDefense){0} : DefensiveSlots(*target);
    u8 first = slots.core[0], second = slots.core[1];
    if (!slots.available || (first == PUBLIC_TYPE_ABSENT && second == PUBLIC_TYPE_ABSENT && slots.added == PUBLIC_TYPE_ABSENT))
    {
        // Success against an apparently typeless source gives no copyable ID.
        InstallCopy(row, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN, PUBLIC_TYPE_UNKNOWN);
        return;
    }

    if (first == PUBLIC_TYPE_ABSENT && second == PUBLIC_TYPE_ABSENT)
        first = second = slots.added == PUBLIC_TYPE_UNKNOWN ? PUBLIC_TYPE_UNKNOWN : TYPE_NORMAL;
    else if (first == PUBLIC_TYPE_ABSENT)
        first = second;
    else if (second == PUBLIC_TYPE_ABSENT)
        second = first;
    InstallCopy(row, first, second, slots.added);
}

static u8 CommonType(u8 first, u8 second)
{
    return first == second ? first : PUBLIC_TYPE_UNKNOWN;
}

void PublishTerrainType(enum BattlerId battler, enum Type type)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || type >= NUMBER_OF_MON_TYPES || !IsCoreValue(type))
        return;
    PublishTypeReplacement(battler, type);
    row->flags |= PUBLIC_TYPE_LINKED_TERRAIN;
}

void ExpirePublicTerrain(void)
{
    for (enum BattlerId i = 0; i < gBattlersCount; i++)
    {
        struct PublicTypeRecord *row = EventRecord(i);
        if (row == NULL || !(row->flags & PUBLIC_TYPE_LINKED_TERRAIN))
            continue;

        // Expiration is public, the per-occupant ability check is silent.
        // A reset uses the presented species, never a pre-terrain snapshot.
        enum Species species = gBattleStruct->publicSpecies[i];
        for (u32 j = 0; j < 2; j++)
            row->foundation[j] = CommonType(row->foundation[j], GetSpeciesType(species, j));
        if (row->added != PUBLIC_TYPE_ABSENT)
        {
            row->added = PUBLIC_TYPE_UNKNOWN;
            row->flags |= PUBLIC_TYPE_UNRESOLVED;
        }
        // If the core was subsequently adapted, the same potential reset
        // also affects that overlay.
        if (row->adaptation[0] != TYPE_NONE)
            for (u32 j = 0; j < 2; j++)
                row->adaptation[j] = CommonType(row->adaptation[j], GetSpeciesType(species, j));
        row->flags &= ~PUBLIC_TYPE_LINKED_TERRAIN;
    }
}

void PublishModeType(enum BattlerId battler, enum Type type, bool32 active)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || (type != TYPE_PSYCHIC && type != TYPE_FIRE))
        return;

    u8 dependency = type == TYPE_PSYCHIC ? PUBLIC_TYPE_ZEN : PUBLIC_TYPE_RAGE;
    if (!active)
    {
        if ((row->flags & PUBLIC_TYPE_DEPENDENCY_MASK) == PUBLIC_TYPE_UNRESOLVED && row->added == type)
            row->added = PUBLIC_TYPE_UNKNOWN;
        if ((row->flags & PUBLIC_TYPE_DEPENDENCY_MASK) == dependency && row->added == type)
        {
            row->added = PUBLIC_TYPE_ABSENT;
            row->flags &= ~PUBLIC_TYPE_DEPENDENCY_MASK;
        }
        return;
    }

    const u8 *core = row->adaptation[0] != TYPE_NONE ? row->adaptation : row->foundation;
    if (core[0] == type || core[1] == type || row->added == type)
        return;

    row->flags &= ~PUBLIC_TYPE_DEPENDENCY_MASK;
    if (core[0] == PUBLIC_TYPE_UNKNOWN || core[1] == PUBLIC_TYPE_UNKNOWN)
    {
        row->added = PUBLIC_TYPE_UNKNOWN;
        row->flags |= PUBLIC_TYPE_UNRESOLVED;
    }
    else
    {
        // Even an unknown extra must now be this type. Its owner may differ.
        row->flags |= row->added == PUBLIC_TYPE_UNKNOWN ? PUBLIC_TYPE_UNRESOLVED : dependency;
        row->added = type;
    }
}

static void ApplyPublicWeather(struct PublicTypeRecord *row, u8 type)
{
    u8 first = row->foundation[0], second = row->foundation[1];
    row->adaptation[0] = type;
    if (first == PUBLIC_TYPE_UNKNOWN || second == PUBLIC_TYPE_UNKNOWN)
        row->adaptation[1] = CommonType(type, second);
    else
        row->adaptation[1] = first == second ? type : second;
}

void PublishPossibleWeatherLoss(enum BattlerId battler)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || row->tera != TYPE_NONE || row->adaptation[0] == TYPE_NONE)
        return;
    for (u32 i = 0; i < 2; i++)
        row->adaptation[i] = CommonType(row->adaptation[i], row->foundation[i]);
}

void PublishWeatherAdaptation(enum BattlerId battler, u32 weather)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || row->tera != TYPE_NONE)
        return;

    // The first change has no established overlay to restore. A later
    // generic message can also mean restoration under blocked weather.
    u8 type = GetForecastType(weather, HOLD_EFFECT_NONE);
    bool32 prior = row->adaptation[0] != TYPE_NONE;
    if (type == TYPE_NONE)
        row->adaptation[0] = row->adaptation[1] = TYPE_NONE;
    else
    {
        ApplyPublicWeather(row, type);
        if (prior)
            PublishPossibleWeatherLoss(battler);
    }
}

void PublishTeraType(enum BattlerId battler, u8 type, bool32 returning)
{
    struct PublicTypeRecord *row = EventRecord(battler);
    if (row == NULL || row->tera != TYPE_NONE || type == TYPE_NONE)
        return;
    row->tera = type == TYPE_STELLAR || (type < NUMBER_OF_MON_TYPES && IsCoreValue(type)) ? type : PUBLIC_TYPE_UNKNOWN;

    // Only a single trainer per side gives an unambiguous public key here.
    // Never use a party slot to distinguish partners or reassigned teams.
    bool32 unique = !HasAnyBattleFlags(BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_TWO_OPPONENTS
                                      | BATTLE_TYPE_LINK | BATTLE_TYPE_FRONTIER);
    enum BattleTrainer trainer = GetBattlerSide(battler) == B_SIDE_PLAYER ? B_TRAINER_PLAYER : B_TRAINER_OPPONENT_A;
    if (returning)
    {
        u8 carry = unique ? gBattleStruct->publicTeraWeather[trainer] : PUBLIC_TYPE_UNKNOWN;
        if (carry != TYPE_NONE)
            ApplyPublicWeather(row, carry);
    }
    else if (unique)
    {
        u8 carry = row->adaptation[0];
        if (carry == PUBLIC_TYPE_ABSENT || (carry != TYPE_NONE && carry == row->foundation[0]))
            carry = PUBLIC_TYPE_UNKNOWN;
        gBattleStruct->publicTeraWeather[trainer] = carry;
    }
}
