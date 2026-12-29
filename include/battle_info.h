#ifndef GUARD_BATTLE_STATUS_MENU_H
#define GUARD_BATTLE_STATUS_MENU_H

// Menu-owned presentation only. No source references or raw personality.
struct BattleInfoIdentity
{
    enum Species species;
    enum Species iconSpecies;
    u8 nickname[POKEMON_NAME_LENGTH + 1];
    u8 gender;
    u8 level;
    u8 iconVariant;
};

bool32 GetBattleInfoIdentity(enum BattlerId battler, struct BattleInfoIdentity *out);
bool32 CaptureBattleInfoIdentities(struct BattleInfoIdentity identities[static MAX_BATTLERS_COUNT]);

void DrawBattleInfoCardLabel(u32 cardX, u32 cardY, s32 contentYOffset, const struct BattleInfoIdentity *identity);
void DrawBattleInfoDetailLabel(u32 windowId, const struct BattleInfoIdentity *identity);

#define BATTLE_INFO_LEVEL_TEXT_SIZE (2 + 3 + 1) // Level symbol, decimal digits, EOS

#define BATTLE_INFO_STAT_TEXT_SIZE (5 + 1)
#define BATTLE_INFO_HP_TEXT_SIZE (5 + 1 + 5 + 1)

// Return window-local x, or -1 and an empty string when concealed.
s32 FormatBattleInfoStat(u8 dst[static BATTLE_INFO_STAT_TEXT_SIZE], enum BattlerId battler, u32 row);
s32 FormatBattleInfoHP(u8 dst[static BATTLE_INFO_HP_TEXT_SIZE], enum BattlerId battler);
void FormatBattleInfoLevel(u8 dst[static BATTLE_INFO_LEVEL_TEXT_SIZE], u32 level);
enum BattleInfoLabels GetBattleInfoAddedType(enum BattlerId battler);
void DrawBattleInfoAvailability(u32 windowId, enum BattlerId battler);
#define BATTLE_INFO_SPEED_TEXT_SIZE (9 + 1)
void FormatBattleInfoSpeed(u8 dst[static BATTLE_INFO_SPEED_TEXT_SIZE], u32 speed);
void DrawBattleInfoSpeed(enum BattlerId battler, s32 cardX);
void DrawBattleInfoSpeedValue(s32 cardX, u32 speed);
void DrawBattleInfoLabelStrip(u32 window, const u8 *left, const u8 *right);
void DrawBattleInfoResources(void);
// Only a verified public presentation source may supply this identity.
// Never populate it from the Battle Info card or a party slot.
struct BattleInfoAppearance
{
    enum Species species;
    u8 level;
};

struct BattleInfoEstimateInput
{
    struct BattleInfoAppearance appearance;
    u8 stage;
    bool8 tailwind;
    bool8 paralyzed;
    bool8 swamp;
};

#define BATTLE_INFO_RANGE_SIZE (4 + 1 + 4 + 1)
bool32 FormatBattleInfoEstimate(const struct BattleInfoEstimateInput *input, u8 range[static BATTLE_INFO_RANGE_SIZE]);
bool32 GetBattleInfoEstimateAppearance(enum BattlerId battler, const struct BattleInfoIdentity *identities,
                                     struct BattleInfoAppearance *out);
void DrawBattleInfoEstimate(enum BattlerId battler, s32 cardX, const struct BattleInfoAppearance *appearance);
void DrawBattleInfoTrickRoom(void);
bool32 CanOpenBattleInfo(void);
void CB2_BattleInfoFromBattle(void);

#if TESTING
struct BattleInfoTypeSample
{
    u8 icons[2];
    u8 added;
    u8 indicator;
    u8 text;
};

const u8 *SampleBattleInfoTrainerName(enum BattlerId battler);
struct BattleInfoTypeSample SampleBattleInfoTypes(enum BattlerId battler);
#endif

#endif // GUARD_BATTLE_STATUS_MENU_H
