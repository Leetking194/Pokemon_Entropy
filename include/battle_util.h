#ifndef GUARD_BATTLE_UTIL_H
#define GUARD_BATTLE_UTIL_H

#include "move.h"
#include "constants/battle_util.h"
#include "constants/battle_string_ids.h"
#include "constants/hold_effects.h"
#include "constants/battle_stat_change.h"

bool32 LevelUpConstruction(enum PartySlot slot);
u32 ConstructBudget(u32 total, u32 highest);
void CalculateConstructBases(u32 *bases, u32 highest);
u8 *ConstructState(enum BattlerId battler);
bool32 TryPowerConstruct(enum BattlerId battler);
void LeaveConstruction(enum BattlerId battler, bool32 force);
void CopyConstruction(enum BattlerId user, enum BattlerId target);
void RefreshConstruction(enum BattlerId battler, u32 hp, bool32 scaled);
bool32 ProjectConstruction(enum BattlerId battler, u32 hp, struct BattlePokemon *out);
u32 SchoolingBonus(u32 bst);
u32 SchoolingWeight5(u32 disparity);
void CalculateSchoolingBases(u32 *bases);
bool32 ProjectSchooling(enum BattlerId battler, u32 hp, struct BattlePokemon *out);
bool32 TrySchoolingTransition(enum BattlerId battler, enum Ability ability, bool32 acquisition);

enum ShieldsDownMode
{
    SHIELDS_NONE,
    SHIELDS_PENDING,
    SHIELDS_METEOR,
    SHIELDS_CORE,
    SHIELDS_FIXED_METEOR,
    SHIELDS_FIXED_CORE,
    SHIELDS_FIXED_PROVISIONAL,
};

void BeginShieldsDownEntry(enum BattlerId battler, enum Ability ability);
enum ShieldsDownMode ProjectShieldsDown(enum BattlerId battler, enum Ability ability, u32 settledHP, struct BattlePokemon *out);
bool32 ProjectEntryMode(struct BattlePokemon *bp, struct Pokemon *mon, enum Ability ability);
void ClearShieldsDown(enum BattlerId battler);
enum ShieldsDownMode GetShieldsDownMode(enum BattlerId battler, enum Ability ability);
bool32 TryShieldsDownTransition(enum BattlerId battler, enum Ability ability, bool32 entry);
u32 GetShieldsDownSpeedBonus(u32 bst);
u32 CalculateShieldsDownStat(struct Pokemon *mon, enum Species species, enum Stat stat, bool32 core);

enum Stance
{
    STANCE_SHIELD,
    STANCE_BLADE,
    STANCE_UNCHANGED,
    STANCE_PENDING_NATIVE_RESET,
};

enum PublicStance
{
    PUBLIC_STANCE_UNKNOWN,
    PUBLIC_STANCE_SHIELD,
    PUBLIC_STANCE_BLADE,
};

enum StanceProjection
{
    STANCE_CURRENT_HOLDER,
    STANCE_SWITCH_IN,
    STANCE_ACQUISITION,
};

struct StanceStats
{
    u16 attack, defense, spAttack, spDefense;
};

enum Stance CurrentStance(enum BattlerId battler);
bool32 ProjectStance(enum BattlerId battler, enum Stance stance, enum StanceProjection context, struct StanceStats *stats);
enum Stance GetMoveStance(enum Move move);
u32 CalculateStanceStat(struct Pokemon *mon, enum Species species, enum Stat stat, enum Stance stance);
bool32 TryVirtualStanceChange(enum BattlerId battler, enum Stance stance);
void CopyStanceSnapshot(enum BattlerId user, enum BattlerId donor);
bool32 TryCopiedNativeStance(enum BattlerId battler, enum Stance stance);

struct DamageContext
{
    enum BattlerId battlerAtk:3;
    enum BattlerId battlerDef:3;
    u32 fixedBasePower:8;
    u32 weather:16;
    u32 unused:2;

    enum Move move;
    enum Move chosenMove; // For Trump Card and Me First
    enum Move baseMove; // For z-moves and dynamax-moves
    enum Type moveType;

    uq4_12_t typeEffectivenessModifier;
    enum Ability abilities[MAX_BATTLERS_COUNT];
    enum HoldEffect holdEffects[MAX_BATTLERS_COUNT];

    // Flags
    u32 isCrit:1;
    u32 randomFactor:1;
    u32 updateFlags:1;
    u32 isAnticipation:1;
    u32 isSelfInflicted:1;
    u32 aiCalc:1;
    u32 aiCheckBerryModifier:1; // Flags that KOing through a berry should be checked
    u32 airBalloonBlocked:1;
    u32 abilityBlocked:1;
    u32 runScript:1;  // Used during actual combat where scripts have to be run / flags need to be set
    u32 terrain:4;
    u32 useStoredTypeEffectiveness:1;
    u32 padding:17;
};

// Helper struct to keep the arg list small and prevent constant recalculations of abilities/hold effects.
struct BattleCalcValues
{
    enum BattlerId battlerAtk:3;
    enum BattlerId battlerDef:3;
    enum Move move:16;
    enum BattleMoveEffects moveEffect:10;
    enum Ability abilities[MAX_BATTLERS_COUNT];
    enum HoldEffect holdEffects[MAX_BATTLERS_COUNT];
    u32 onlyChecking:1;
    u32 isStatusMove:1;
};

void HandleAction_ThrowBall(void);
enum BattleWeather GetBattleWeather(u32 weather);
bool32 EndOrContinueWeather(void);
enum DamageCategory GetReflectDamageMoveDamageCategory(enum BattlerId battler, enum Move move);
bool32 ShouldTeraShellDistortTypeMatchups(struct DamageContext *ctx);
bool32 IsUnnerveBlocked(enum BattlerId battler, enum Item itemId);
bool32 IsAffectedByFollowMe(enum BattlerId battlerAtk, enum BattleSide defSide, enum Move move);
void HandleAction_UseMove(void);
void HandleAction_Switch(void);
void HandleAction_UseItem(void);
bool32 TryRunFromBattle(enum BattlerId battler);
void HandleAction_Run(void);
void HandleAction_WallyBallThrow(void);
void HandleAction_TryFinish(void);
void HandleAction_NothingIsFainted(void);
void HandleAction_ActionFinished(void);
enum BattlerId GetBattlerForBattleScript(u8 caseId);
bool32 IsBattlerMarkedForControllerExec(enum BattlerId battler);
void MarkBattlerForControllerExec(enum BattlerId battler);
void MarkBattlerReceivedLinkData(enum BattlerId battler);
void CancelMultiTurnMoves(enum BattlerId battler);
bool32 IsLastMonToMove(enum BattlerId battler);
void PrepareStringBattleWithWait(enum StringID stringId, enum BattlerId battler);
void PrepareStringBattle(enum StringID stringId, enum BattlerId battler);
void PrepareStringBattleWithWait(enum StringID stringId, enum BattlerId battler);
void ResetSentPokesToOpponentValue(void);
void OpponentSwitchInResetSentPokesToOpponentValue(enum BattlerId battler);
void UpdateSentPokesToOpponentValue(enum BattlerId battler);
void BattleScriptPush(const u8 *bsPtr);
void BattleScriptPushCursor(void);
void BattleScriptCall(const u8 *bsPtr);
void BattleScriptPop(void);
u32 TrySetCantSelectMoveBattleScript(enum BattlerId battler);
u32 CheckMoveLimitations(enum BattlerId battler, u8 unusableMoves, u32 check);
bool32 AreAllMovesUnusable(enum BattlerId battler);
u8 GetImprisonedMovesCount(enum BattlerId battler, enum Move move);
s32 GetDrainedBigRootHp(enum BattlerId battler, s32 hp);
bool32 IsAbilityAndRecord(enum BattlerId battler, enum Ability battlerAbility, enum Ability abilityToCheck);
bool32 HandleFaintedMonActions(void);
bool32 HasNoMonsToSwitch(enum BattlerId battler, enum PartySlot partyIdBattlerOn1, enum PartySlot partyIdBattlerOn2);
enum WeatherFailure TryChangeBattleWeather(enum BattlerId battler, u32 battleWeatherId, enum Ability ability);
bool32 TryChangeBattleTerrain(enum BattlerId battler, enum BattleTerrain terrain);
bool32 IsPowderMoveBlocked(struct DamageContext *ctx);
bool32 CanTargetBlockPranksterMove(struct DamageContext *ctx, s32 movePriority);
bool32 CanPsychicTerrainProtectTarget(struct DamageContext *ctx, s32 movePriority);
bool32 CanMoveBeBlockedByTarget(struct DamageContext *ctx, s32 movePriority);
bool32 CanAbilityAbsorbMove(struct DamageContext *ctx);
bool32 TryFieldEffects(enum FieldEffectCases caseId);
u32 AbilityBattleEffects(enum AbilityEffect caseID, enum BattlerId battler, enum Ability ability, enum Move move, bool32 shouldAbilityTrigger);
bool32 TryPrimalReversion(enum BattlerId battler);
bool32 IsNeutralizingGasOnField(void);
bool32 HasMoldBreakerEffect(enum BattlerId battler, enum Ability ability, enum Move move);
bool32 IsMoldBreakerTypeAbility(enum BattlerId battler, enum Ability ability, enum Move move);
// Live battle data only. Callers must enforce information visibility.
struct BattlerEffects
{
    bool8 valid;
    enum Ability rawAbility;
    enum Ability ability; // Lasting availability, ignoring move-specific bypass.
    enum Item item;
    enum HoldEffect rawHoldEffect;
    enum HoldEffect holdEffect; // Ordinary held effect, not raw-ID eligibility.
};

struct BattlerEffects InspectBattlerEffects(enum BattlerId battler);
enum Ability GetBattlerAbilityIgnoreMoldBreaker(enum BattlerId battler);
enum Ability GetBattlerAbilityNoAbilityShield(enum BattlerId battler);
enum Ability GetBattlerAbilityInternal(enum BattlerId battler, bool32 ignoreMoldBreaker, bool32 noAbilityShield);
enum Ability GetBattlerAbility(enum BattlerId battler);
bool32 IsAbilityOnSideWithArr(enum BattlerId effectBattler, enum Ability ability, enum Ability abilities[], enum BattlerId *abilityBattler);
bool32 IsBattlerLoafing(enum BattlerId battler);
bool32 AreEndTurnEventsRunning(void);
void UpdateTruantToggle(enum BattlerId battler);
void OverwriteBattlerAbility(enum BattlerId battler, enum Ability ability);
void UpdateTruantToggleForAbilityChange(enum BattlerId battler, enum Ability oldAbility);
void UpdateTruantTogglesOnNeutralizingGasEnd(void);
void ResetTruantToggleOnAbilitySuppression(enum BattlerId battler);
u32 IsAbilityOnSide(enum BattlerId battler, enum Ability ability);
u32 IsAbilityOnField(enum Ability ability);
u32 IsAbilityPreventingEscape(enum BattlerId battler);
bool32 IsBattlerProtected(struct BattleCalcValues *cv);
enum ProtectType GetProtectType(enum ProtectMethod method);
bool32 CanBattlerEscape(enum BattlerId battler); // no ability check
void BattleScriptExecute(const u8 *BS_ptr);
void BattleScriptPushCursorAndCallback(const u8 *BS_ptr);
void ClearVariousBattlerFlags(enum BattlerId battler);
void HandleAction_RunBattleScript(void);
u32 SetRandomTarget(enum BattlerId battlerAtk);
u32 GetBattleMoveTarget(enum Move move, enum MoveTarget moveTarget);
enum Obedience GetAttackerObedienceForAction(void);
enum HoldEffect GetBattlerHoldEffect(enum BattlerId battler);
enum HoldEffect GetBattlerHoldEffectIgnoreAbility(enum BattlerId battler);
enum HoldEffect GetBattlerHoldEffectIgnoreNegation(enum BattlerId battler);
enum HoldEffect GetBattlerHoldEffectInternal(enum BattlerId battler, enum Ability ability);
u32 GetBattlerHoldEffectParam(enum BattlerId battler);
bool32 CanBattlerAvoidContactEffects(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum HoldEffect holdEffectAtk, enum Move move);
bool32 IsMoveMakingContact(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum HoldEffect holdEffectAtk, enum Move move);
bool32 IsBattlerGrounded(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect);
u32 GetMoveSlot(enum Move *moves, enum Move move);
u32 GetBattlerWeight(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect);
u32 GetCriticalHitOdds(u32 critChance);
s32 CalcCritChanceStage(struct DamageContext *ctx);
s32 CalcCritChanceStageGen1(struct DamageContext *ctx);
s32 CalculateMoveDamage(struct DamageContext *ctx);
s32 CalculateMoveDamageVars(struct DamageContext *ctx);
s32 DoFixedDamageMoveCalc(struct DamageContext *ctx);
s32 ApplyModifiersAfterDmgRoll(struct DamageContext *ctx, s32 dmg);
uq4_12_t CalcTypeEffectivenessMultiplier(struct DamageContext *ctx);
uq4_12_t CalcPartyMonTypeEffectivenessMultiplier(enum Move move, enum Species speciesDef, enum Ability abilityDef);
uq4_12_t GetTypeModifier(enum Type atkType, enum Type defType);
uq4_12_t GetOverworldTypeEffectiveness(struct Pokemon *mon, enum Type moveType);
void UpdateMoveResultFlags(uq4_12_t modifier, u32 *resultFlags);
s32 GetStealthHazardDamage(enum TypeSideHazard hazardType, enum BattlerId battler);
s32 GetStealthHazardDamageByTypesAndHP(enum TypeSideHazard hazardType, enum Type type1, enum Type type2, u32 maxHp);
bool32 CanMegaEvolve(enum BattlerId battler);
bool32 CanUltraBurst(enum BattlerId battler);
void ActivateMegaEvolution(enum BattlerId battler);
void ActivateUltraBurst(enum BattlerId battler);
bool32 IsBattlerMegaEvolved(enum BattlerId battler);
bool32 IsBattlerPrimalReverted(enum BattlerId battler);
bool32 IsBattlerUltraBursted(enum BattlerId battler);
enum Species GetBattleFormChangeTargetSpecies(enum BattlerId battler, enum FormChanges method, enum Ability ability);
bool32 TryRevertPartyMonFormChange(enum PartySlot partyIndex);
bool32 TryBattleFormChange(enum BattlerId battler, enum FormChanges method, enum Ability ability);
bool32 DoBattlersShareType(enum BattlerId battler1, enum BattlerId battler2);
void GiveBattlerItem(enum BattlerId battler, enum Item item);
bool32 AI_CanBattlerGetOrLoseItem(enum BattlerId fromBattler, enum BattlerId battler, enum Item itemId);
bool32 CanBattlerGetOrLoseItem(enum BattlerId fromBattler, enum BattlerId battler, enum Item itemId);
enum Species GetBattlerVisualSpecies(enum BattlerId battler);
bool32 TryClearIllusion(enum BattlerId battler, enum Ability ability);
enum Species GetIllusionMonSpecies(enum BattlerId battler);
struct Pokemon *GetIllusionMonPtr(enum BattlerId battler);
void ClearIllusionMon(enum BattlerId battler);
enum PartySlot GetIllusionMonPartyId(struct Pokemon *party, struct Pokemon *mon, struct Pokemon *partnerMon, enum BattlerId battler);
void SetIllusionMon(struct Pokemon *mon, enum BattlerId battler);
enum ImmunityHealStatusOutcome TryImmunityAbilityHealStatus(enum BattlerId battler);
bool32 ShouldGetStatBadgeBoost(u16 flagId, enum BattlerId battler);
uq4_12_t GetBadgeBoostModifier(void);
enum DamageCategory GetBattleMoveCategory(enum Move move);
void SetDynamicMoveCategory(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move);
bool32 CanFling(enum BattlerId battlerAtk, enum Ability abilityAtk);
bool32 IsTelekinesisBannedSpecies(enum Species species);
bool32 IsHealBlockPreventingMove(enum BattlerId battler, enum Move move);
bool32 IsGravityPreventingMove(enum Move move);
bool32 IsBelchPreventingMove(enum BattlerId battler, enum Move move);
bool32 HasEnoughHpToEatBerry(enum BattlerId battler, enum Ability ability, u32 hpFraction, enum Item itemId);
bool32 IsPartnerMonFromSameTrainer(enum BattlerId battler);
enum DamageCategory HuntingStrikeCategory(enum BattlerId battler);
void SetHuntingStrikeCategory(enum BattlerId battler, enum Move move);
enum Type HuntingStrikeType(enum BattlerId battler, enum Ability ability);
enum DamageCategory GetCategoryBasedOnStats(enum BattlerId battler);
void SetShellSideArmCategory(void);
bool32 MoveIsAffectedBySheerForce(enum Move move);
bool32 IsSheerForceAffected(enum Move move, enum Ability ability);
void SetItemsToRestoreAfterBattle(enum BattleTrainer trainer, u32 partySlot);
void TryRestoreHeldItems(void);
void RestoreCaughtWildMonHeldItem(struct Pokemon *mon, enum BattlerId battler);
struct LostItem *GetLostItemState(enum BattleTrainer trainer, u32 slot);
bool32 CanStealItem(enum BattlerId battlerStealing, enum BattlerId battlerItem, enum Item item);
void TrySaveExchangedItem(enum BattlerId battler, enum Item stolenItem);
bool32 IsBattlerAffectedByHazards(enum BattlerId battler, enum HoldEffect holdEffect, bool32 toxicSpikes);
void SortBattlersByRawSpeed(enum BattlerId battlers[]);
void SortBattlersBySpeed(enum BattlerId *battlers, bool32 slowToFast);
bool32 BlocksPrankster(enum Move move, enum BattlerId battlerPrankster, enum BattlerId battlerDef, bool32 checkTarget);
bool32 PickupHasValidTarget(enum BattlerId battler);
bool32 CantPickupItem(u32 battler);
u32 GetWeather(void);
u32 InspectWeather(void);
u32 GetAttackerWeather(enum HoldEffect holdEffect, enum Ability ability, u32 weather);
bool32 IsBattlerWeatherAffected(enum HoldEffect holdEffect, u32 weather, u32 weatherFlags);
enum MoveTarget GetBattlerMoveSelectionTargetType(enum BattlerId battler, enum Move move);
enum MoveTarget GetBattlerMoveTargetType(enum BattlerId battler, enum Move move);
bool32 CanTargetBattler(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Move move);
enum VirtualModeState
{
    VIRTUAL_MODE_INACTIVE,
    VIRTUAL_ZEN,
    VIRTUAL_ZEN_OWNS_PSYCHIC,
    VIRTUAL_RAGE,
    VIRTUAL_RAGE_OWNS_FIRE,
};

static inline bool32 IsHpModeAbility(enum Ability ability)
{
    return ability == ABILITY_ZEN_MODE || ability == ABILITY_RAGE_MODE;
}

u32 GetVirtualModeBonus(u32 bst);
u32 GetZenModeSpeedCost(u32 speed);
void ResetSplitStats(enum BattlerId battler);
bool32 CalculateVirtualModeBases(enum Species species, enum Ability ability, u32 bases[NUM_STATS]);
enum Ability GetVirtualModeAbility(enum BattlerId battler);
bool32 ProjectFreshHpMode(struct BattlePokemon *candidate, struct Pokemon *mon, enum Ability ability);
bool32 ApplyVirtualModeStats(enum BattlerId battler, struct Pokemon *mon);
bool32 ReleaseVirtualModeStats(enum BattlerId battler, struct Pokemon *mon);
void ReplaceAdditionalType(enum BattlerId battler, enum Type type);
void ResetVirtualModeState(enum BattlerId battler);
bool32 TryAnnounceItemType(enum BattlerId battler);
bool32 TryPendingItemType(void);
bool32 TryReconcileHpModes(void);

void ApplyZeroToHeroStats(enum BattlerId battler);
void CopyMonLevelAndBaseStatsToBattleMon(enum BattlerId battler, struct Pokemon *mon, bool32 updateSpeedStat);
void InitBattlerTypes(enum BattlerId battler);
void CopyMonAbilityAndTypesToBattleMon(enum BattlerId battler, struct Pokemon *mon);
void RecalcBattlerStats(enum BattlerId battler, struct Pokemon *mon, bool32 isDynamaxing, bool32 formChanged);
bool32 IsGen6ExpShareEnabled(void);
bool32 MoveHasAdditionalEffect(enum Move move, enum MoveEffect moveEffect);
bool32 MoveHasAdditionalEffectOnSide(enum Move move, enum MoveEffect moveEffect);
bool32 MoveHasAdditionalEffectWithChance(enum Move move, enum MoveEffect moveEffect, u32 chance);
bool32 MoveHasAdditionalEffectSelf(enum Move move, enum MoveEffect moveEffect);
bool32 IsMoveEffectRemoveSpeciesType(enum Move move, enum MoveEffect moveEffect, enum Type type);
bool32 MoveHasChargeTurnAdditionalEffect(enum Move move);
bool32 CanTargetPartner(enum BattlerId battlerAtk, enum BattlerId battlerDef);
bool32 IsBattlerUnaffectedByMove(enum BattlerId battler);
bool32 IsBattlerMoveResultSet(enum BattlerId battler, enum MoveResultFlags flag);
void AddBattlerMoveResultFlag(enum BattlerId battler, enum MoveResultFlags flag);
bool32 MoodyCantRaiseStat(u32 stat);
bool32 MoodyCantLowerStat(u32 stat);
bool32 IsPsychicTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsMistyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsGrassyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsElectricTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsAnyTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain currTerrain);
bool32 IsBattlerTerrainAffected(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect, enum BattleTerrain terrain, enum BattleTerrain currTerrain);
enum Stat GetHighestStatId(enum BattlerId battler);
enum Stat GetParadoxHighestStatId(enum BattlerId battler);
enum Stat GetParadoxBoostedStatId(enum BattlerId battler);

bool32 CanBeSlept(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef, enum SleepClauseBlock isBlockedBySleepClause);
bool32 CanBePoisoned(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef);
bool32 CanBeBurned(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability ability);
bool32 CanBeParalyzed(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef);
bool32 CanBeFrozen(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityDef);
bool32 CanSetNonVolatileStatus(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum MoveEffect secondaryMoveEffect, enum ResultOption option);
bool32 CanBeConfused(enum BattlerId battlerAtk, enum BattlerId effectBattler);
bool32 IsSafeguardProtected(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk);
u32 GetBattlerAffectionHearts(enum BattlerId battler);
void TryToRevertMimicryAndFlags(void);
u32 CountBattlerStatIncreases(enum BattlerId battler, bool32 countEvasionAcc);
bool32 BattlerHasCopyableChanges(enum BattlerId battler);
bool32 ChangeTypeBasedOnTerrain(enum BattlerId battler);
u32 GetBattlerGender(enum BattlerId battler);
bool32 AreBattlersOfOppositeGender(enum BattlerId battler1, enum BattlerId battler2);
bool32 AreBattlersOfSameGender(enum BattlerId battler1, enum BattlerId battler2);
u32 CalcSecondaryEffectChance(enum BattlerId battler, enum Ability battlerAbility, const struct AdditionalEffect *additionalEffect, enum Move move);
bool32 MoveEffectIsGuaranteed(enum BattlerId battler, enum Ability battlerAbility, const struct AdditionalEffect *additionalEffect, enum Move move);
void GetBattlerTypes(enum BattlerId battler, bool32 ignoreTera, enum Type types[static 3]);
bool32 CanMonParticipateInSkyBattle(struct Pokemon *mon);
void RemoveBattlerType(enum BattlerId battler, enum Type type);
enum Type GetBattleMoveType(enum Move move);
void TryActivateSleepClause(enum BattlerId battler, enum PartySlot indexInParty);
void TryDeactivateSleepClause(enum BattlerId battler, enum PartySlot indexInParty);
bool32 IsSleepClauseActiveForSide(enum BattleSide battlerSide);
bool32 IsSleepClauseEnabled(void);
bool32 PlayerAndPartnerSharePartyMenu(void);
bool32 AreMultiPartiesHalfTeams(void);
bool32 IsPlayerMultiPartyFullTeam(void);
void ClearDamageCalcResults(void);
u32 DoesDestinyBondFail(enum BattlerId battler);
bool32 IsMoveEffectBlockedByTarget(enum Ability ability);
bool32 SetTargetToNextPursuiter(enum BattlerId battlerDef);
bool32 IsPursuitTargetSet(void);
void ClearPursuitValuesIfSet(enum BattlerId battler);
void ClearPursuitValues(void);
bool32 HasWeatherEffect(void);
bool32 HadMoreThanHalfHpNowDoesnt(enum BattlerId battler);
bool32 TrySwitchInEjectPack(enum EjectPackTiming timing);
bool32 EmergencyExitCanBeTriggered(enum BattlerId battler, enum Ability ability);
bool32 TryTriggerSymbiosis(enum BattlerId battler, u32 ally);
bool32 TrySymbiosis(enum BattlerId battler, enum Item itemId, const u8 *nextInstr);
void BestowItem(enum BattlerId battlerAtk, enum BattlerId battlerDef);
ARM_FUNC u32 GetBattlerVolatile(enum BattlerId battler, enum Volatile _volatile);
void SetMonVolatile(enum BattlerId battler, enum Volatile _volatile, u32 newValue);
bool32 ItemHealMonVolatile(enum BattlerId battler, enum Item itemId);
void PushHazardTypeToQueue(enum BattleSide side, enum Hazards hazardType);
void SetSpikesLayer(enum BattleSide side, u32 amount);
void SetToxicSpikesLayer(enum BattleSide side, u32 amount);
bool32 IsHazardOnSide(enum BattleSide side, enum Hazards hazardType);
bool32 AreAnyHazardsOnSide(enum BattleSide side);
bool32 IsHazardOnSideAndClear(enum BattleSide side, enum Hazards hazardType);
void RemoveHazardFromField(enum BattleSide side, enum Hazards hazardType);
enum TwoTurnMoveActivation GetTwoTurnMoveActivation(struct BattleCalcValues *cv, u32 weather);
bool32 CanMoveSkipAccuracyCalc(struct BattleCalcValues *cv, u32 weather, enum ResultOption option);
u32 GetTotalAccuracy(struct BattleCalcValues *cv, u32 weather);
bool32 DoesOHKOMoveMissTarget(struct BattleCalcValues *cv);
bool32 DoesMoveMissTarget(struct BattleCalcValues *cv);
bool32 IsSemiInvulnerable(enum BattlerId battler, enum SemiInvulnerableExclusion excludeCommander);
bool32 CanBreakThroughSemiInvulnerablity(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum Move move);
bool32 BreaksThroughSemiInvulnerableState(enum BattlerId battlerAtk, enum BattlerId battlerDef, enum Ability abilityAtk, enum Ability abilityDef, enum Move move, enum SemiInvulnerableState state);
bool32 IsBattlerOnAir(enum BattlerId battler);
bool32 HasPartnerTrainer(enum BattlerId battler);
bool32 IsAffectedByPowderMove(enum BattlerId battler, enum Ability ability, enum HoldEffect holdEffect);
enum Move GetNaturePowerMove(void);
void RemoveAbilityFlags(enum BattlerId battler);
void RemoveRuinAbilityFlags(enum BattlerId battler);
void CheckSetUnburden(enum BattlerId battler);
bool32 IsDazzlingAbility(enum Ability ability);
bool32 IsAllowedToUseBag(void);
bool32 IsAnyTargetTurnDamaged(enum BattlerId battlerAtk, enum SubCheck subCheck);
bool32 IsAnyTargetAffected(void);
bool32 IsMimikyuDisguised(enum BattlerId battler);
enum Type GetForecastType(u32 weather, enum HoldEffect holdEffect);
void ApplyForecastType(enum Type types[static 3], enum Type type);
bool32 TryUpdateForecast(enum BattlerId battler);
bool32 HasIntactIceFace(enum BattlerId battler, enum Ability ability, enum PartySlot slot);
void ApplyIceFaceStats(enum BattlerId battler, struct Pokemon *mon, bool32 freshCopy);
const u8 *BreakIceFace(enum BattlerId battler);
bool32 HasIntactDisguise(enum BattlerId battler, enum Ability ability, enum PartySlot slot);
u32 GetDisguiseCost(u32 maxHP);
const u8 *PrepareDisguiseBreak(enum BattlerId battler, enum FormChanges method);
bool32 IsDoubleSpreadMove(void);
bool32 IsBattlerInvalidForSpreadMove(enum BattlerId battlerAtk, enum BattlerId battlerDef);
void SetStartingStatus(enum StartingStatus status);
void ResetStartingStatuses(void);
bool32 IsUsableWhileAsleepEffect(enum BattleMoveEffects effect);
bool32 ChangeOrderTargetAfterAttacker(enum BattlerId battlerDef);
void TryUpdateEvolutionTracker(enum EvolutionConditions evolutionCondition, u32 upAmount, enum Move usedMove);
bool32 CanUseMoveConsecutively(enum BattlerId battler);
void TryResetConsecutiveUseCounter(enum BattlerId battler);
void SetOrClearRageVolatile(void);
enum BattlerId GetTargetBySlot(enum BattlerId battlerAtk, u32 slot);
bool32 IsNaturalEnemy(enum Species speciesAttacker, enum Species speciesTarget);
enum Stat GetDownloadStat(enum BattlerId battler);
bool32 BattlerJustSwitchedIn(enum BattlerId battler);
bool32 IsBattlersFirstTurn(enum BattlerId battler);
struct PartyState *GetBattlerPartyState(enum BattlerId battler);
void SetValuesOnFaint(enum BattlerId battler);
bool32 IsVictoryCatch(void);
bool32 IsVictoryCatchGuaranteed(void);
bool32 IsBattlerInvolvedInSkyDrop(enum BattlerId battler);
const u8 *GetRestFailureScript(enum BattlerId battler, enum Ability ability);
bool32 IsAsleepOrComatose(enum BattlerId battler, enum Ability ability);
u32 GetWeatherFromOverworldWeather(u32 owWeather);
enum BattleTerrain GetBattleTerrainFromOverworldWeather(u32 owWeather);
bool32 IsCommanderActive(enum BattlerId battler);
bool32 IsWholeSideAlive(enum BattlerId sideBattler);
bool32 IsBattlerJawLocked(enum BattlerId battler);

// Damage calc modifiers
uq4_12_t GetBurnOrFrostBiteModifier(struct DamageContext *ctx);
uq4_12_t GetSameTypeAttackBonusModifier(struct DamageContext *ctx);
uq4_12_t GetMoveAgainstProtectionModifier(struct DamageContext *ctx);
uq4_12_t GetOtherModifiers(struct DamageContext *ctx);

#endif // GUARD_BATTLE_UTIL_H
