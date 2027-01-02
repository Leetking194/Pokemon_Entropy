#ifndef GUARD_BATTLE_PUBLIC_TYPES_H
#define GUARD_BATTLE_PUBLIC_TYPES_H

#include "constants/battle.h"
#include "constants/pokemon.h"
#include "constants/species.h"

#define PUBLIC_TYPE_ABSENT  254
#define PUBLIC_TYPE_UNKNOWN 255

#define PUBLIC_TYPE_VALID           (1 << 0)
#define PUBLIC_TYPE_ROOST           (1 << 1)
#define PUBLIC_TYPE_SPENT_FIRE      (1 << 2)
#define PUBLIC_TYPE_SPENT_ELECTRIC  (1 << 3)
#define PUBLIC_TYPE_LINKED_TERRAIN  (1 << 4)
#define PUBLIC_TYPE_DEPENDENCY_MASK (3 << 5)
#define PUBLIC_TYPE_INDEPENDENT     (0 << 5)
#define PUBLIC_TYPE_ZEN             (1 << 5)
#define PUBLIC_TYPE_RAGE            (2 << 5)
#define PUBLIC_TYPE_UNRESOLVED      (3 << 5)
#define PUBLIC_TYPE_SPECIES_RELATIVE (1 << 7)

// Expenditure history only applies to species-relative cores. An absolute
// core can reuse that bit to distinguish an announced item from a move.
#define PUBLIC_TYPE_ITEM_CORE PUBLIC_TYPE_SPENT_FIRE

// Keep duplicate slots until projection. TYPE_NONE disables an entire overlay.
// Expenditure flags describe history for rebasing, not further removals.
struct __attribute__((packed)) PublicTypeRecord
{
    u8 foundation[2];
    u8 added;
    u8 adaptation[2];
    u8 tera;
    u8 flags;
};

struct __attribute__((packed)) PublicDefense
{
    u8 core[2];
    u8 added;
    u8 tera;
    bool8 available;
    bool8 certain;
};

struct PublicDefense ProjectPublicDefense(struct PublicTypeRecord record);
struct PublicDefense GetPublicDefense(enum BattlerId battler);
enum Type GetPublicPrimaryType(enum BattlerId battler);
void PublishBattlerIntroduction(enum BattlerId battler, enum Species species);
void ExchangeBattlerPresentations(enum BattlerId first, enum BattlerId second);
void RetireBattlerPresentation(enum BattlerId battler);

void PublishTypeReplacement(enum BattlerId battler, enum Type type);
void PublishAdditionalType(enum BattlerId battler, enum Type type);
void PublishTypeExpenditure(enum BattlerId battler, enum Type type);
void PublishRoost(enum BattlerId battler);
void ExpirePublicRoost(enum BattlerId battler);

void PublishIllusionReveal(enum BattlerId battler, enum Species species);
void PublishNativeForm(enum BattlerId battler, enum Species species);
void PublishTransformTypes(enum BattlerId copier, enum BattlerId source);
void PublishReflectTypes(enum BattlerId copier, enum BattlerId source);

void PublishTerrainType(enum BattlerId battler, enum Type type);
void ExpirePublicTerrain(void);
void PublishWeatherAdaptation(enum BattlerId battler, u32 weather);
void PublishPossibleWeatherLoss(enum BattlerId battler);
void PublishModeType(enum BattlerId battler, enum Type type, bool32 active);
void PublishTeraType(enum BattlerId battler, u8 type, bool32 returning);

#endif
