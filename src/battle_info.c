#include "global.h"
#include "battle_info.h"
#include "battle_public_types.h"
#include "battle_main.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_interface.h"
#include "battle_gimmick.h"
#include "battle_dynamax.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "battle_util2.h"
#include "event_data.h"
#include "bg.h"
#include "data.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "line_break.h"
#include "palette.h"
#include "party_menu.h"
#include "item.h"
#include "battle_partner.h"
#include "link.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "pokemon_summary_screen.h"
#include "scanline_effect.h"
#include "decompress.h"
#include "sound.h"
#include "sprite.h"
#include "strings.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "config/battle_info.h"
#include "constants/battle_info.h"
#include "constants/battle.h"
#include "constants/party_menu.h"
#include "constants/abilities.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/pokemon.h"

_Static_assert(B_BATTLE_INFO_BUTTON == R_BUTTON || B_BATTLE_INFO_BUTTON == L_BUTTON, "must be L_BUTTON or R_BUTTON");

struct PrintText
{
    u8 windowId;
    u8 font;
    u8 left;
    u8 top;
    u8 letterSpacing;
    u8 lineSpacing;
    const u8 *color;
    s8 speed;
    const u8 *string;
};

struct BattleInfo
{
    u8 label;
    u8 durationRemaining;
    u8 baseTotalDuration;
    u8 stackCount:4;
    u8 setterSide:2;
    u8 durationKnown:1;
    u8 padding:1;
};

struct BattleInfoCard
{
    enum BattlerId battler;
    // Fixed on-screen card origins. Signed content offsets are applied later.
    u8 x;
    u8 y;
    u8 hpBarSpriteId;
    u8 monIconSpriteId;
    u8 gimmickSpriteId;
    u8 statusSpriteId;
    u8 updateSpriteId;
    u8 hpBarLeftEndcapSpriteId;
    u8 hpBarRightEndcapSpriteId;
};

struct BattleInfoTyping
{
    struct PublicDefense defense;
    u8 localAssignment;
};

struct BattleInfoMenuData
{
    u8 menuState;
    u8 page;
    u8 selectedCard;
    u8 cursorSpriteId;
    u8 iconSpriteId;
    u8 hpBarSpriteId;
    u8 hpBarLeftEndcapSpriteId;
    u8 hpBarRightEndcapSpriteId;
    u8 statusSpriteId;
    u8 teraTypeSpriteId;
    u8 gimmickSpriteId;
    u8 typeIconSpriteIds[2];
    u8 statPipSpriteIds[B_INFO_DETAIL_STAT_ROW_COUNT][B_INFO_DETAIL_STAT_PIPS_PER_ROW];
    struct BattleInfoIdentity identities[MAX_BATTLERS_COUNT];
    struct BattleInfoCard cards[MAX_BATTLERS_COUNT];
    struct BattleInfo activeEffects[B_INFO_DETAIL_MAX_ACTIVE_EFFECTS];
    u8 activeEffectsCount;
    u8 effectsCursor;
    u8 effectsScrollbarSpriteId;
    u16 effectsScroll:15;
    u16 effectsOverflow:1;
    u8 windowIds[WIN_DETAIL_COUNT];
    struct BattleInfoTyping typing[MAX_BATTLERS_COUNT];
    u16 bg0Tilemap[BG_SCREEN_SIZE];
    u16 bg1Tilemap[BG_SCREEN_SIZE];
};

STATIC_ASSERT(WINDOW_NONE <= 0xFF && DISPLAY_WIDTH <= 256 && DISPLAY_HEIGHT <= 256, BattleInfoCompactFields);
STATIC_ASSERT(sizeof(struct BattleInfo) == 4, BattleInfoEffectSize);
STATIC_ASSERT(B_INFO_DETAIL_MAX_ACTIVE_EFFECTS <= UINT8_MAX, BattleInfoEffectCountFits);
STATIC_ASSERT(sizeof(struct BattleInfoMenuData) == 8804, BattleInfoMenuBudget);

static EWRAM_DATA struct BattleInfoMenuData *sData = NULL;

static void CB2_BattleInfoMenu(void);
static void Task_BattleInfoLoadPage(u8 taskId);
static void BattleInfoVBlankCB(void);
static void BattleInfoMainCB(void);
static void BattleInfoResetSpriteIds(void);
static void BattleInfoInitBgs(void);
static void BattleInfoInit(void);
static void Overview_Enter(void);
static void Overview_Exit(void);
static void Overview_ComputeRowLayout(u8 *outXs);
static void Overview_InitCardValues(void);
static void Overview_DrawCards(void);
static void Overview_DrawCard(struct BattleInfoCard *card);
static void CreateGimmickIndicator(struct BattleInfoCard *card, u32 iconCenterY);
static void CreateMonAndStatusIcon(struct BattleInfoCard *card, enum Species species, u32 personality, u32 contentYOffset);
static void CreateHpBar(struct BattleInfoCard *card, u32 contentYOffset);
static void Overview_SetBgTile(s32 x, u32 y, u32 tileNum, u32 attrs);
static void BackdropLoadBaseTilemap(void);
static void LoadBackdropAssets(void);
static void Overview_ComputeTrainerNameBoxLayout(u32 labelWidth, u32 centerRow, u32 *outTextLenTiles, u32 *outHeaderX, u32 *outHeaderWidth);
static void Overview_DrawStatusCard(u32 x, u32 y, enum BattlerId battler, bool32 isActive);
static void DrawHeaderBoxRow(u32 cornerLeftTile, u32 fillTile, u32 cornerRightTile, u32 baseAttrs, s32 x, u32 y, u32 width);
static void Overview_DrawBackground(void);
static void Overview_DrawTrainerNameBox(enum BattleSide side);
static void Overview_DrawTrainerNameBoxHelper(u32 labelWidth, u32 top, u32 centerRow, enum BattleSide side);
static void Overview_FillBgRect(u32 x, u32 y, u32 width, u32 height, u32 tileNum, u32 attrs);
static void Overview_DrawCardBackground(const struct BattleInfoCard *card, bool32 isActive);
static void Overview_UpdateCardSelectionHighlight(u32 oldSelectedIndex);
static void Overview_UpdateOldSelectedCard(u32 oldSelectedIndex);
static void Overview_UpdateNewSelectedCard(void);
static void Overview_DrawNameBoxes(void);
static void Overview_DrawLabels(void);
static void Overview_DrawTrainerLabelText(u32 windowId, const u8 *label, s32 labelX);
static void Overview_FlushLabelWindow(u32 windowId);
static void Overview_DrawMultiTrainerNameBoxes(enum BattleSide side);
static void Overview_ComputeHeaderBoxAtCard(u32 cardX, const u8 *label, u32 *outHeaderX, u32 *outWidth);
static void Overview_DrawHeaderBoxAtCard(const struct BattleInfoCard *card, u32 top, const u8 *label);
static void Overview_DrawHeaderBoxWidth(s32 x, u32 y, u32 width, enum BattleSide side);
static const u8 *GetTrainerNameForBattler(enum BattlerId battler);
static void Overview_ClearWindows(void);
static void Overview_InitCursor(void);
static void Overview_UpdateCursorPos(void);
static void Overview_GetCursorPos(const struct BattleInfoCard *card, s16 *outX, s16 *outY);
static void Task_BattleMenuStatus_HandleInput(u8 taskId);
static void Overview_HandleInput(u8 taskId);

static void Overview_TryMoveCursor(u32 direction);
static void Detail_Enter(void);
static void Detail_Exit(void);
static void Detail_HandleInput(u8 taskId);
static void Detail_CreateWindows(void);
static void Detail_DestroyWindows(void);
static void Detail_RefreshStats(void);
static void Detail_DrawItemAbilityWindow(void);
static const u8 *GetGimmickIndicatorData(enum BattlerId battler, u32 *palTag);
static void Detail_DestroyHpBar(void);
static void Detail_RefreshHpBar(void);
static void Detail_DestroyStatusIcon(void);
static void Detail_RefreshStatusIcon(void);
static void Detail_DrawLRButtonGlyphs(void);
static s32 Detail_DrawLRButtonGlyphsItemAbility(struct PrintText text, s32 rGlyphWidth);
static void Detail_DrawLRButtonGlyphsStats(struct PrintText text, s32 alignedAbsY);
static void Detail_DestroyGimmickIndicator(void);
static void Detail_RefreshGimmickIndicator(void);
static void Detail_DestroyTeraTypeIndicator(void);
static void Detail_RefreshTeraTypeIndicator(void);
static void Detail_RefreshItemAbilityWindow(void);
static void PrintHeldItemText(struct PrintText text, enum BattlerId battler);
static void PrintAbilityText(struct PrintText text, enum BattlerId battler);
static void Detail_RefreshHeader(void);
static void Detail_PrintMonName(struct PrintText text, const struct BattleInfoIdentity *identity, s32 levelX);
static void Detail_DisplayMonGender(struct PrintText text, const struct BattleInfoIdentity *identity, s32 genderX);
static void Detail_DisplayMonLevel(struct PrintText text, const struct BattleInfoIdentity *identity, s32 levelX);
static void Detail_DisplayGimmickIndicator(struct PrintText text);
static void Detail_RefreshIcon(void);
static void Detail_RefreshTypeIcons(void);
static void Detail_DestroyTypeIcons(void);
static void Detail_DrawBoxRow(void);
static void Detail_CreateStatPips(void);
static void Detail_DestroyStatPips(void);
static void Detail_RefreshStatPips(void);
static s32 Detail_GetStatRowTextY(u32 row);
static void Detail_SetStatPipSpriteGraphic(u32 spriteId, u32 tileTag);
static void Detail_CycleBattler(s32 direction);
static void Detail_PreviousBattler(void);
static void Detail_NextBattler(void);
static void Detail_InitEffectsList(void);
static void Detail_BuildActiveEffectsForBattler(void);
static void TryAddActiveWeather(enum BattleInfoLabels label, enum BattleSide side);
static void TryAddActiveTerrain(enum BattleInfoLabels label, enum BattleSide side);
static void TryAddActiveScreen(enum BattleInfoLabels label, u32 sideStatus, u32 remaining, u32 extendedTotal, enum BattleSide side);
static bool32 ShouldShowIncreasedDuration(enum BattleSide side);

struct DisplayTimer
{
    s8 baseTotal;
    s8 extendedTotal;
    s8 remaining;
};
static void SetRemainingDuration(struct DisplayTimer *timer);
static void TryAddActiveFieldStatus(enum BattleInfoLabels label, u32 fieldStatus, u32 timer, u32 totalTimer, enum BattleSide side);
static void TryAddActiveSideStatus(enum BattleInfoLabels label, u32 sideStatus, u32 timer, u32 totalTimer, enum BattleSide side);
static void TryAddActiveStatus(enum BattleInfoLabels label, u32 timerOrFlag, enum BattleSide side);
static void TryAddActiveStatusTimer(enum BattleInfoLabels label, u32 remaining, u32 baseTotal, enum BattleSide side);
static void TryAddActiveStatusInternal(enum BattleInfoLabels label, u32 timerOrFlag, u32 baseTotal, enum BattleSide side, bool32 isTimer);
static enum BattleInfoLabels GetStatusEffectFromWeather(void);
static enum BattleInfoLabels GetStatusEffectFromTerrain(void);
static enum BattleInfoLabels GetInfoFromSemiInvulnerableState(u32 semiInvulnerable);
static void TryAddActiveDamageNonTypes(enum BattleSide side);
static void TryAddActiveThirdType(enum BattlerId battler, enum BattleSide side);

struct Durations
{
    u16 total;
    u16 remaining;
};
static bool32 Detail_SetDisplayedDuration(const struct BattleInfo *entry, enum BattleSide viewerSide, struct Durations *duration);

static void Detail_BuildTurnFractionText(u8 *dst, u32 remaining, u32 total);
static bool32 Detail_TryMoveEffectCursor(s32 direction);
static void Detail_RefreshEffectsWindow(void);
static void Detail_RefreshDescriptionWindow(void);
static void Detail_RefreshEffectsSection(void);
static void Detail_RefreshEffectsScrollbar(void);
static void Detail_DestroyIconSprite(void);
static void Detail_UpdateScrollbarLane(bool32 hasScrollbar);
static void Detail_SetDescriptionPlaceholder(enum BattleInfoLabels  label);
static void Detail_ClampTextLines(u8 *text, u32 maxLines);
static void Detail_ResetWithTransparentTextColor(u32 windowId);
static const u8 *GetSideTrainerName(enum BattleSide side);
static u32 GetOpponentTrainerCount(void);
static void BattleInfoDestroy(void);
static void DestroyOverviewCardSprites(struct BattleInfoCard *card);
static u32 CreateHpBarSprite(u32 tileTag, u32 x, u32 y);
static void DestroyHpBarEndcaps(u8 *leftEndcapSpriteId, u8 *rightEndcapSpriteId);
static void CreateHpBarEndcaps(u8 *leftEndcapSpriteId, u8 *rightEndcapSpriteId);
static void CreateEndCapSprite(const struct SpriteTemplate *template, u8 *endcapSpriteId);
static void UpdateHpBarEndcaps(u32 leftEndCapSpriteId, u32 rightEndCapSpriteId, u32 barCenterX, u32 barY, u32 segmentCount);
static void UpdateEndcapsSprites(u32 endcapSpriteId, u32 x, u32 y);
static void UpdateHpBarTilesWithWidth(u32 spriteId, u32 hp, u32 maxHp, u32 totalPixels, u32 segmentCount);
static void UpdateHpBarTiles(u32 spriteId, u32 hp, u32 maxHp);
static void DrawHpBarSprite(struct BattleInfoCard *card);
static u32 GetBarGfxId(u32 hp, u32 maxHp);
static u32 GetAilmentFromBattler(enum BattlerId battler);
static bool32 CanViewCard(enum BattlerId battler);
static u32 GetCardCount(void);
static enum BattlerId GetSelectedBattler(void);
static enum BattlerId GetBattlerFromSlot(u32 slot);
static void PrintTextOnWindow(struct PrintText *text);
static u32 MakeEven(u32 value);
static u32 PixelsToTiles(u32 width);

static const u8 sTextColor_BattleInfo_Default[] =
{
    B_INFO_TEXT_COLOR_TRANSPARENT,
    B_INFO_TEXT_COLOR_WHITE,
    B_INFO_TEXT_COLOR_DARK_GRAY
};

static const u8 sTextColor_BattleInfo_Male[] =
{
    B_INFO_TEXT_COLOR_TRANSPARENT,
    B_INFO_TEXT_COLOR_BLUE,
    B_INFO_TEXT_COLOR_LIGHT_BLUE
};

static const u8 sTextColor_BattleInfo_Female[] =
{
    B_INFO_TEXT_COLOR_TRANSPARENT,
    B_INFO_TEXT_COLOR_PINK,
    B_INFO_TEXT_COLOR_DARK_PINK
};

static const u8 sText_BattleInfo_DetailLButtonGlyph[] = _("{L_BUTTON}");
static const u8 sText_BattleInfo_DetailRButtonGlyph[] = _("{R_BUTTON}");

static const u8 *const sBattleInfoDetailStatLabels[B_INFO_DETAIL_STAT_ROW_COUNT] =
{
    COMPOUND_STRING("Atk"),
    COMPOUND_STRING("Def"),
    COMPOUND_STRING("SpA"),
    COMPOUND_STRING("SpD"),
    COMPOUND_STRING("Spe"),
    COMPOUND_STRING("Accuracy"),
    COMPOUND_STRING("Evasion"),
};

static const enum Stat sBattleInfoDetailStatIds[B_INFO_DETAIL_STAT_ROW_COUNT] =
{
    STAT_ATK,
    STAT_DEF,
    STAT_SPATK,
    STAT_SPDEF,
    STAT_SPEED,
    STAT_ACC,
    STAT_EVASION,
};

struct BattleInfoEffectData
{
    const u8 *name;
    const u8 *description;
};

static const struct BattleInfoEffectData sBattleInfoEffects[INFO_COUNT] =
{
    [INFO_HARSH_SUNLIGHT] =
    {
        COMPOUND_STRING("Harsh Sunlight"),
        COMPOUND_STRING("Boosts the damage dealt by Fire-type moves by 50% and halves the damage dealt by Water-type moves.")
    },
    [INFO_RAIN] =
    {
        COMPOUND_STRING("Rain"),
        COMPOUND_STRING("Boosts the damage dealt by Water-type moves by 50% and halves the damage dealt by Fire-type moves.")
    },
    [INFO_SANDSTORM] =
    {
        COMPOUND_STRING("Sandstorm"),
        COMPOUND_STRING("Pokémon that are not Rock, Ground, or Steel types take damage equal to 1/16 of their max HP at the end of every turn. Boosts the Sp. Def stats of Rock-type Pokémon by 50%.")
    },
    [INFO_SNOW] =
    {
        COMPOUND_STRING("Snow"),
        COMPOUND_STRING("Boosts the Defense stats of Ice-type Pokémon by 50%.")
    },
    [INFO_ELECTRIC_TERRAIN] =
    {
        COMPOUND_STRING("Electric Terrain"),
        COMPOUND_STRING("Pokémon on the ground have the power of their Electric-type moves boosted by 30% and they cannot fall asleep.")
    },
    [INFO_GRASSY_TERRAIN] =
    {
        COMPOUND_STRING("Grassy Terrain"),
        COMPOUND_STRING("Pokémon on the ground have the power of their Grass-type moves boosted by 30% and they have 1/16 of their max HP restored at the end of every turn.")
    },
    [INFO_MISTY_TERRAIN] =
    {
        COMPOUND_STRING("Misty Terrain"),
        COMPOUND_STRING("Halves the damage dealt by Dragon-type moves used against Pokémon on the ground. Pokémon on the ground are also immune to status conditions and cannot become confused.")
    },
    [INFO_TRICK_ROOM] =
    {
        COMPOUND_STRING("Trick Room"),
        COMPOUND_STRING("Pokémon with lower Speed stats move first.")
    },
    [INFO_MAGIC_ROOM] =
    {
        COMPOUND_STRING("Magic Room"),
        COMPOUND_STRING("Most held items do not work.")
    },
    [INFO_WONDER_ROOM] =
    {
        COMPOUND_STRING("Wonder Room"),
        COMPOUND_STRING("Pokémon's Defense and Sp. Def stats are swapped.")
    },
    [INFO_CRITICAL_HIT_BOOST] =
    {
        COMPOUND_STRING("Critical Hit Boost"),
        COMPOUND_STRING("The Pokémon's attacks are more likely to be critical hits.")
    },
    [INFO_CONFUSION] =
    {
        COMPOUND_STRING("Confused"),
        COMPOUND_STRING("For 1-4 turns, the Pokémon has a 1-in-3 chance of hurting itself.")
    },
    [INFO_INFATUATION] =
    {
        COMPOUND_STRING("Infatuation"),
        COMPOUND_STRING("The Pokémon has a 50% chance of being unable to use its moves while the Pokémon that gave it the Infatuated status is on the field.")
    },
    [INFO_NIGHTMARE] =
    {
        COMPOUND_STRING("Nightmare"),
        COMPOUND_STRING("The Pokémon will lose HP each turn as long as it is sleeping.")
    },
    [INFO_DROWSY] =
    {
        COMPOUND_STRING("Drowsy"),
        COMPOUND_STRING("The Pokémon will fall asleep at the end of the next turn after becoming drowsy.")
    },
    [INFO_ENCORE] =
    {
        COMPOUND_STRING("Encore"),
        COMPOUND_STRING("The Pokémon can only use {STR_VAR_1}.")
    },
    [INFO_NATIVE_ZEN] =
    {
        COMPOUND_STRING("Zen Mode"),
        COMPOUND_STRING("This form changes the Pokémon's base stats.")
    },
    [INFO_NATIVE_RAGE] =
    {
        COMPOUND_STRING("Rage Mode"),
        COMPOUND_STRING("This form changes the Pokémon's base stats.")
    },
    [INFO_ZEN] =
    {
        COMPOUND_STRING("Zen Mode"),
        COMPOUND_STRING("Lowers Speed to boost defenses and adds the Psychic type.")
    },
    [INFO_RAGE] =
    {
        COMPOUND_STRING("Rage Mode"),
        COMPOUND_STRING("Boosts offenses and Speed and adds the Fire type.")
    },
    [INFO_ZEN_STATS] =
    {
        COMPOUND_STRING("Zen Mode"),
        COMPOUND_STRING("Lowers Speed to boost defenses.")
    },
    [INFO_RAGE_STATS] =
    {
        COMPOUND_STRING("Rage Mode"),
        COMPOUND_STRING("Boosts offenses and Speed.")
    },
    [INFO_STANCE_SHIELD] =
    {
        COMPOUND_STRING("Shield Stance"),
        COMPOUND_STRING("Uses its original stat distribution.")
    },
    [INFO_STANCE_BLADE] =
    {
        COMPOUND_STRING("Blade Stance"),
        COMPOUND_STRING("Swaps base Atk and Def, and base Sp. Atk and Sp. Def.")
    },
    [INFO_SCHOOLING] =
    {
        COMPOUND_STRING("Schooling - Active"),
        COMPOUND_STRING("Increases offensive and defensive stats while reducing Speed.")
    },
    [INFO_SCHOOLING_COPIED] =
    {
        COMPOUND_STRING("Schooling - Active (Copied)"),
        COMPOUND_STRING("Retains copied Schooling stats without further HP-based transitions.")
    },
    [INFO_CONSTRUCT_ACTIVE] =
    {
        COMPOUND_STRING("Power Construct - Active"),
        COMPOUND_STRING("Defensive stats enhanced by Power Construct.")
    },
    [INFO_CONSTRUCT_COPIED] =
    {
        COMPOUND_STRING("Power Construct (Copied)"),
        COMPOUND_STRING("Copied defensive enhancements without increased maximum HP.")
    },
    [INFO_ARROKUDA] = { COMPOUND_STRING("Caught: Arrokuda"), COMPOUND_STRING("On hit: 1/4 base max HP and Defense -1.") },
    [INFO_PIKACHU] = { COMPOUND_STRING("Caught: Pikachu"), COMPOUND_STRING("On hit: 1/4 base max HP and paralysis.") },
    [INFO_FISH_ASLEEP] = { COMPOUND_STRING("Arrokuda (idle)"), COMPOUND_STRING("Dormant until Gulp Missile returns.") },
    [INFO_MOUSE_ASLEEP] = { COMPOUND_STRING("Pikachu (idle)"), COMPOUND_STRING("Dormant until Gulp Missile returns.") },
    [INFO_COPIED_PREY] = { COMPOUND_STRING("Copied form"), COMPOUND_STRING("Copied appearance does not grant prey.") },
    [INFO_CONSTRUCT_SPENT] =
    {
        COMPOUND_STRING("Power Construct - Spent"),
        COMPOUND_STRING("Power Construct cannot activate again during this battle.")
    },
    [INFO_BATTLE_BOND_SPENT] =
    {
        COMPOUND_STRING("Battle Bond - Spent"),
        COMPOUND_STRING("Battle Bond cannot activate again until this Pokémon leaves the field.")
    },
    [INFO_SHIELDS_METEOR] =
    {
        COMPOUND_STRING("Meteor Mode"),
        COMPOUND_STRING("Uses original base stats and prevents new major status conditions.")
    },
    [INFO_SHIELDS_CORE] =
    {
        COMPOUND_STRING("Core Mode"),
        COMPOUND_STRING("Swaps offensive and defensive base stats and increases base Speed.")
    },
    [INFO_SHIELDS_FIXED_METEOR] =
    {
        COMPOUND_STRING("Meteor Mode (Copied)"),
        COMPOUND_STRING("Retains copied Meteor stats and status protection.")
    },
    [INFO_SHIELDS_FIXED_CORE] =
    {
        COMPOUND_STRING("Core Mode (Copied)"),
        COMPOUND_STRING("Retains copied Core stats without further transformations.")
    },
    [INFO_COPIED_ZEN] =
    {
        COMPOUND_STRING("Zen Mode (Copied)"),
        COMPOUND_STRING("Copied higher defenses and lower Speed.")
    },
    [INFO_COPIED_RAGE] =
    {
        COMPOUND_STRING("Rage Mode (Copied)"),
        COMPOUND_STRING("Copied higher offensive stats and Speed.")
    },
    [INFO_GAS] =
    {
        COMPOUND_STRING("Neutralizing Gas"),
        COMPOUND_STRING("Suppresses affected Abilities while the gas is present.")
    },
    [INFO_SUBSTITUTE] =
    {
        COMPOUND_STRING("Substitute"),
        COMPOUND_STRING("A substitute protects this Pokémon from attacks and effects.")
    },
    [INFO_TRANSFORMED] =
    {
        COMPOUND_STRING("Transformed"),
        COMPOUND_STRING("Copied another Pokémon's form and battle properties.")
    },
    [INFO_DYNAMAX] =
    {
        COMPOUND_STRING("Dynamax"),
        COMPOUND_STRING("Raises HP and enables Max Moves.")
    },
    [INFO_GIGANTAMAX] =
    {
        COMPOUND_STRING("Gigantamax"),
        COMPOUND_STRING("Raises HP and enables its G-Max Move.")
    },
    [INFO_SLOW_START] =
    {
        COMPOUND_STRING("Slow Start"),
        COMPOUND_STRING("Reduces Attack and Speed for the first five turns.")
    },
    [INFO_NO_ABILITY] =
    {
        COMPOUND_STRING("Ability Suppressed"),
        COMPOUND_STRING("This Pokémon's Ability has been suppressed.")
    },
    [INFO_TORMENT] =
    {
        COMPOUND_STRING("Unable to Repeat"),
        COMPOUND_STRING("The Pokémon cannot use the same move twice in a row.")
    },
    [INFO_TAILWIND] =
    {
        COMPOUND_STRING("Tailwind"),
        COMPOUND_STRING("Doubles the Pokémon's Speed stat.")
    },
    [INFO_LUCKY_CHANT] =
    {
        COMPOUND_STRING("Lucky Chant"),
        COMPOUND_STRING("The opponent's moves won't result in a critical hit.")
    },
    [INFO_GRUDGE] =
    {
        COMPOUND_STRING("Grudge"),
        COMPOUND_STRING("If the Pokémon faints as a result of a move, the PP of that move will be reduced to 0.")
    },
    [INFO_HEALING_PREVENTED] =
    {
        COMPOUND_STRING("Healing Prevented"),
        COMPOUND_STRING("The Pokémon is unable to restore HP through moves, Abilities, or held items.")
    },
    [INFO_IDENTIFIED] =
    {
        COMPOUND_STRING("-"),
        COMPOUND_STRING("The Pokémon will be hit by certain moves that usually wouldn't affect it. If the Pokémon's evasiveness has been boosted, the benefits will be ignored when it is attacked.")
    },
    [INFO_MOVE_DISABLED] =
    {
        COMPOUND_STRING("Move Disabled"),
        COMPOUND_STRING("{STR_VAR_1} cannot be used.")
    },
    [INFO_CANT_ESCAPE] =
    {
        COMPOUND_STRING("Can't Escape"),
        COMPOUND_STRING("The Pokémon cannot be switched out of battle.")
    },
    [INFO_LOCK_ON] =
    {
        COMPOUND_STRING("Lock-On"),
        COMPOUND_STRING("On the next turn after gaining the Locked On status, the Pokémon's move will not miss if targeting the Pokémon that was locked onto.")
    },
    [INFO_EMBARGO] =
    {
        COMPOUND_STRING("Embargo"),
        COMPOUND_STRING("The Pokémon cannot use its held item and no items can be used on it.")
    },
    [INFO_CHARGE] =
    {
        COMPOUND_STRING("Electric Boost"),
        COMPOUND_STRING("The power of the next Electric-type move used by the Pokémon will be doubled.")
    },
    [INFO_GRAVITY] =
    {
        COMPOUND_STRING("Gravity"),
        COMPOUND_STRING("Boosts the accuracy of moves by 67%. Pokémon such as Flying types or ones with the Levitate Ability become grounded. Moves that involve flying or leaping cannot be used.")
    },
    [INFO_MIST] =
    {
        COMPOUND_STRING("Mist"),
        COMPOUND_STRING("The Pokémon's stats won't be lowered.")
    },
    [INFO_SAFEGUARD] =
    {
        COMPOUND_STRING("Safeguard"),
        COMPOUND_STRING("The Pokémon is immune to status conditions and cannot become confused.")
    },
    [INFO_STEALTH_ROCK] =
    {
        COMPOUND_STRING("Stealth Rock"),
        COMPOUND_STRING("Pokémon that switch into battle will take damage equal to 1/8 of their max HP. This damage differs depending on the Pokémon's type matchup with the Rock type.")
    },
    [INFO_STOCKPILING] =
    {
        COMPOUND_STRING("Stockpiling"),
        COMPOUND_STRING("The Pokémon's Defense and Sp. Def stats are boosted by 1 stage for each time it has used Stockpile.")
    },
    [INFO_TAUNT] =
    {
        COMPOUND_STRING("Taunted"),
        COMPOUND_STRING("The Pokémon can use only attacks.")
    },
    [INFO_TELEKINESIS] =
    {
        COMPOUND_STRING("Telekinesis"),
        COMPOUND_STRING("Moves used against the Pokémon will hit without fail, except for one-hit KO moves. Also, Ground-type moves won't hit the Pokémon.")
    },
    [INFO_MAGNET_RISE] =
    {
        COMPOUND_STRING("Magnet Rise"),
        COMPOUND_STRING("The Pokémon floats off the ground, making it immune to Ground-type moves, as well as the Spikes, Toxic Spikes, and Sticky Web statuses.")
    },
    [INFO_TOXIC_SPIKES] =
    {
        COMPOUND_STRING("Toxic Spikes"),
        COMPOUND_STRING("Pokémon that switch into battle will be poisoned or, if 2 layers of Toxic Spikes are set, badly poisoned. Pokémon such as Flying types or ones with the Levitate Ability are unaffected.")
    },
    [INFO_MUD_SPORT] =
    {
        COMPOUND_STRING("Mud Sport"),
        COMPOUND_STRING("The power of Electric-type moves will be halved.")
    },
    [INFO_WISH] =
    {
        COMPOUND_STRING("Wish"),
        COMPOUND_STRING("At the end of the next turn after the Wish status is activated, the HP of the Pokémon in the affected spot will be restored by 1/2 of the max HP of the Pokémon that caused the status.")
    },
    [INFO_STICKY_WEB] =
    {
        COMPOUND_STRING("Sticky Web"),
        COMPOUND_STRING("Pokémon that switch into battle will have their Speed stats lowered by 1 stage. Pokémon such as Flying types or ones with the Levitate Ability are unaffected.")
    },
    [INFO_INGRAIN] =
    {
        COMPOUND_STRING("Ingrained"),
        COMPOUND_STRING("The Pokémon loses 1/4 of its max HP at the end of every turn.")
    },
    [INFO_CURSE] =
    {
        COMPOUND_STRING("Cursed"),
        COMPOUND_STRING("The Pokémon loses 1/4 of its max HP at the end of every turn.")
    },
    [INFO_ADDED_UNKNOWN] =
    {
        COMPOUND_STRING("Added ?"),
        COMPOUND_STRING("Additional typing is uncertain.")
    },
    [INFO_ADDED_OTHER] =
    {
        COMPOUND_STRING("Added"),
        COMPOUND_STRING("The Pokémon has an additional type.")
    },
    [INFO_ADDED_PSYCHIC] =
    {
        COMPOUND_STRING("Added Psychic"),
        COMPOUND_STRING("The Pokémon also has the Psychic type.")
    },
    [INFO_ADDED_FIRE] =
    {
        COMPOUND_STRING("Added Fire"),
        COMPOUND_STRING("The Pokémon also has the Fire type.")
    },
    [INFO_TRICK_OR_TREAT] =
    {
        COMPOUND_STRING("Added Ghost"),
        COMPOUND_STRING("The Pokémon gains the Ghost type.")
    },
    [INFO_LIGHT_SCREEN] =
    {
        COMPOUND_STRING("Light Screen"),
        COMPOUND_STRING("Halves the damage taken from special moves. In Double Battles, this damage is reduced by 1/3 instead.")
    },
    [INFO_REFLECT] =
    {
        COMPOUND_STRING("Reflect"),
        COMPOUND_STRING("Halves the damage taken from physical moves. In Double Battles, this damage is reduced by 1/3 instead.")
    },
    [INFO_IMPRISON] =
    {
        COMPOUND_STRING("Sealing Off"),
        COMPOUND_STRING("Any moves known by the Pokémon that caused this status cannot be used by its opponents.")
    },
    [INFO_PERISHING] =
    {
        COMPOUND_STRING("Perishing"),
        COMPOUND_STRING("The Pokémon will faint 3 turns after gaining the Perishing status.")
    },
    [INFO_SPIKES] =
    {
        COMPOUND_STRING("Spikes"),
        COMPOUND_STRING("Pokémon that switch into battle will take damage equal to 1/8 of their max HP. This damage will increase if 2 layers of Spikes are set, and again if 3 layers are set. Pokémon such as Flying types or ones with the Levitate Ability are unaffected.")
    },
    [INFO_WATER_SPORT] =
    {
        COMPOUND_STRING("Water Sport"),
        COMPOUND_STRING("The power of Fire-type moves will be halved.")
    },
    [INFO_DESTINY_BOND] =
    {
        COMPOUND_STRING("Destiny Bound"),
        COMPOUND_STRING("If the Pokémon is knocked out by an opponent, that opponent will also be knocked out.")
    },
    [INFO_FORESTS_CURSE] =
    {
        COMPOUND_STRING("Added Grass"),
        COMPOUND_STRING("The Pokémon gains the Grass type.")
    },
    [INFO_LEECH_SEED] =
    {
        COMPOUND_STRING("Leech Seeded"),
        COMPOUND_STRING("The Pokémon takes damage equal to 1/8 of its max HP at the end of every turn. Whichever Pokémon is in the spot of the Pokémon that caused the Leech Seeded status has its HP restored by the same amount.")
    },
    [INFO_BOUND] =
    {
        COMPOUND_STRING("Bound"),
        COMPOUND_STRING("For 4-5 turns, the Pokémon takes damage equal to 1/8 of its max HP at the end of every turn. It cannot be switched out of battle.")
    },
    [INFO_BIDE] =
    {
        COMPOUND_STRING("Bide"),
        COMPOUND_STRING("The Pokémon endures attacks for two turns, then strikes back to inflict double the damage it has taken.")
    },
    [INFO_RAMPAGING] =
    {
        COMPOUND_STRING("Rampaging"),
        COMPOUND_STRING("For 2-3 turns, the Pokémon continues its attack and is unable to take any other actions. After that, it becomes confused.")
    },
    [INFO_BADLY_POISONED] =
    {
        COMPOUND_STRING("Badly Poisoned"),
        COMPOUND_STRING("The Pokémon takes increasing poison damage at the end of every turn, starting at 1/16 of the Pokémon's max HP, then 2/16, then 3/16, and so on. If the Pokémon switches out and reenters battle, the damage restarts at 1/16 of its max HP.")
    },
    [INFO_FUTURE_ATTACK] =
    {
        COMPOUND_STRING("Future Attack"),
        COMPOUND_STRING("The Pokémon in the targeted spot will take damage 2 turns after the Future Attack status is activated.")
    },
    [INFO_UPROAR] =
    {
        COMPOUND_STRING("Uproar"),
        COMPOUND_STRING("For 3 turns, the Pokémon continues its attack and is unable to take any other actions. During this time, no Pokémon on the field can fall asleep.")
    },
    [INFO_AQUA_RING] =
    {
        COMPOUND_STRING("Aqua Ring"),
        COMPOUND_STRING("The Pokémon has 1/16 of its max HP restored at the end of every turn.")
    },
    [INFO_AUTOTOMIZE] =
    {
        COMPOUND_STRING("Autotomize"),
        COMPOUND_STRING("The Pokémon's weight is reduced, and its Speed is sharply increased.")
    },
    [INFO_SMACK_DOWN] =
    {
        COMPOUND_STRING("Landed"),
        COMPOUND_STRING("The Pokémon is now grounded and can be affected by Ground-type moves.")
    },
    [INFO_FAIRY_LOCK] =
    {
        COMPOUND_STRING("Fairy Locked"),
        COMPOUND_STRING("No Pokémon on the field can be switched out of battle until the end of the next turn after the Fairy Locked status is activated.")
    },
    [INFO_RAINBOW] =
    {
        COMPOUND_STRING("Rainbow"),
        COMPOUND_STRING("The additional effects of moves are more likely to occur.")
    },
    [INFO_SWAMP] =
    {
        COMPOUND_STRING("Swamp"),
        COMPOUND_STRING("Speed is reduced by 75% in swampy conditions.")
    },
    [INFO_SEA_OF_FIRE] =
    {
        COMPOUND_STRING("Sea of Fire"),
        COMPOUND_STRING("Pokémon that are not Fire types will take damage every turn.")
    },
    [INFO_EXTREMELY_HARSH_SUNLIGHT] =
    {
        COMPOUND_STRING("Extremely Harsh Sunlight"),
        COMPOUND_STRING("Boosts the power of Fire-type moves and protects Pokémon from Water-type moves.")
    },
    [INFO_HEAVY_RAIN] =
    {
        COMPOUND_STRING("Heavy Rain"),
        COMPOUND_STRING("Boosts the power of Water-type moves and protects Pokémon from Fire-type moves.")
    },
    [INFO_STRONG_WINDS] =
    {
        COMPOUND_STRING("Strong Winds"),
        COMPOUND_STRING("The power of moves that are super effective against Flying-type Pokémon is decreased.")
    },
    [INFO_PSYCHIC_TERRAIN] =
    {
        COMPOUND_STRING("Psychic Terrain"),
        COMPOUND_STRING("Pokémon on the ground have the power of their Psychic-type moves boosted by 30% and they are immune to priority moves.")
    },
    [INFO_THROAT_CHOP] =
    {
        COMPOUND_STRING("Throat Chopped"),
        COMPOUND_STRING("The Pokémon cannot use any sound-based moves for 2 turns.")
    },
    [INFO_AURORA_VEIL] =
    {
        COMPOUND_STRING("Aurora Veil"),
        COMPOUND_STRING("Halves the damage taken from physical and special moves. In Double Battles, this damage is reduced by 1/3 instead.")
    },
    [INFO_LASER_FOCUS] =
    {
        COMPOUND_STRING("Laser Focus"),
        COMPOUND_STRING("The next move used will always result in a critical hit.")
    },
    [INFO_TAR_SHOT] =
    {
        COMPOUND_STRING("Tar Shot"),
        COMPOUND_STRING("The Pokémon has been made weaker to Fire-type moves.")
    },
    [INFO_OCTOLOCK] =
    {
        COMPOUND_STRING("Octolock"),
        COMPOUND_STRING("The Pokémon's Defense and Sp. Def are both lowered with each passing turn.")
    },
    [INFO_WIDE_OPEN] =
    {
        COMPOUND_STRING("Wide Open"),
        COMPOUND_STRING("Opponents’ moves will not miss the Pokémon and will deal double damage.")
    },
    // G-Max effects
    [INFO_G_MAX_WILDFIRE] =
    {
        COMPOUND_STRING("G-Max Wildfire"),
        COMPOUND_STRING("Pokémon that are not Fire types will take damage every turn for four turns.")
    },
    [INFO_G_MAX_VOLCALITH] =
    {
        COMPOUND_STRING("G-Max Volcalith"),
        COMPOUND_STRING("Pokémon that are not Rock types will take damage every turn for four turns.")
    },
    [INFO_G_MAX_STEELSURGE] =
    {
        COMPOUND_STRING("G-Max Steelsurge"),
        COMPOUND_STRING("Pokémon that switch into battle will take damage.")
    },
    [INFO_G_MAX_VINE_LASH] =
    {
        COMPOUND_STRING("G-Max Vine Lash"),
        COMPOUND_STRING("Pokémon that are not Grass types will take damage every turn for four turns.")
    },
    [INFO_G_MAX_CANNONADE] =
    {
        COMPOUND_STRING("G-Max Cannonade"),
        COMPOUND_STRING("Pokémon that are not Water types will take damage every turn for four turns.")
    },
    [INFO_FOG] =
    {
        COMPOUND_STRING("Fog"),
        COMPOUND_STRING("All moves are less accurate, apart from moves that are always sure to hit.")
    },
    [INFO_SALT_CURE] =
    {
        COMPOUND_STRING("Salt Cured"),
        COMPOUND_STRING("The Pokémon takes damage equal to 1/16 of its max HP at the end of every turn. If the Pokémon is a Steel type or Water type, it takes damage equal to 1/8 of its max HP instead.")
    },
    [INFO_SYRUPY] =
    {
        COMPOUND_STRING("Syrupy"),
        COMPOUND_STRING("The Pokémon's Speed stat is lowered by 1 stage at the end of every turn.")
    },
    [INFO_GOING_ALL_OUT] =
    {
        COMPOUND_STRING("Going All Out"),
        COMPOUND_STRING("The Pokémon's Attack and Sp. Atk are both boosted thanks to a Trainer's cheer.")
    },
    [INFO_HANGING_TOUGH] =
    {
        COMPOUND_STRING("Hanging Tough"),
        COMPOUND_STRING("The Pokémon's Defense and Sp. Def are both boosted thanks to a Trainer's cheer.")
    },
    [INFO_BATTLE_STATE_112] =
    {
        COMPOUND_STRING("-"),
        COMPOUND_STRING("No description.")
    },
    [INFO_RECHARGING] =
    {
        COMPOUND_STRING("Recharging"),
        COMPOUND_STRING("The Pokémon cannot take any actions for 1 turn.")
    },
    [INFO_CHARGING] =
    {
        COMPOUND_STRING("Charging"),
        COMPOUND_STRING("The Pokémon spends 1 turn charging before using a move.")
    },
    [INFO_SKY_HIGH] =
    {
        COMPOUND_STRING("Sky-High"), // Fly, Bounce, Sky Drop
        COMPOUND_STRING("The Pokémon cannot be hit by most moves, excluding moves such as Thunder, Hurricane, and Smack Down. The Pokémon is also unaffected by the terrain.")
    },
    [INFO_SUBMERGED] =
    {
        COMPOUND_STRING("Submerged"), // Dive
        COMPOUND_STRING("The Pokémon cannot be hit by most moves, but Surf and Whirlpool will hit and will deal double damage. The Pokémon is also unaffected by the terrain.")
    },
    [INFO_UNDERGROUND] =
    {
        COMPOUND_STRING("Underground"), // Dig
        COMPOUND_STRING("The Pokémon cannot be hit by most moves, but Earthquake will hit and will deal double damage. The Pokémon is also unaffected by the terrain.")
    },
    [INFO_CONCEALED] =
    {
        COMPOUND_STRING("Concealed"), // Shadow Force, Phantom Force
        COMPOUND_STRING("The Pokémon cannot be hit by moves and is unaffected by the terrain.")
    },
    [INFO_MINIMIZED] =
    {
        COMPOUND_STRING("Minimized"),
        COMPOUND_STRING("Moves such as Supercell Slam, Body Slam, Dragon Rush, Flying Press, Heat Crash, and Heavy Slam will not miss the Pokémon and will deal double damage.")
    },
    [INFO_ATK_DEF_SWAPPED] =
    {
        COMPOUND_STRING("Atk/Def Swapped"), // Power Trick
        COMPOUND_STRING("The Pokémon's Attack and Defense stats are swapped.")
    },
    [INFO_FLASH_FIRE] =
    {
        COMPOUND_STRING("Flash Fire"),
        COMPOUND_STRING("Boosts the power of the Pokémon's Fire-type moves by 50%.")
    },
    [INFO_MICLE_BERRY] =
    {
        COMPOUND_STRING("Micle Berry"),
        COMPOUND_STRING("Boosts the accuracy of the Pokémon's next move by 20%.")
    },
};

static const u8 sBattleInfoHpBarTiles[8 * TILE_SIZE_4BPP] = {0};
static const u8 sBattleInfoHpBarLeftEndcapGfx[] = INCBIN_U8("graphics/battle_interface/hpbar_left_endcap.4bpp");
static const u8 sBattleInfoHpBarRightEndcapGfx[] = INCBIN_U8("graphics/battle_interface/hpbar_right_endcap.4bpp");
static const u16 sBattleInfoMenuBgPalette[] = INCBIN_U16("graphics/battle_interface/battle_status_menu.gbapal");
static const u32 sBattleInfoMenuBgTiles[] = INCBIN_U32("graphics/battle_interface/battle_status_menu.4bpp");
static const u16 sBattleInfoMenuOverviewBaseTilemap[] = INCBIN_U16("graphics/battle_interface/active_battlers_overview.bin");
static const u16 sBattleInfoMenuDetailsBaseTilemap[] = INCBIN_U16("graphics/battle_interface/active_battlers_details.bin");

static const struct OamData sOamData_BattleInfoHpBar =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(32x8),
    .tileNum = 0,
    .priority = 1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct Subsprite sBattleInfoHpBarSubsprites[] =
{
    {
        .x = -16,
        .y = 0,
        .shape = SPRITE_SHAPE(32x8),
        .size = SPRITE_SIZE(32x8),
        .tileOffset = 0,
        .priority = 1
    },
    {
        .x = 16,
        .y = 0,
        .shape = SPRITE_SHAPE(32x8),
        .size = SPRITE_SIZE(32x8),
        .tileOffset = 4,
        .priority = 1
    }
};

static const struct SubspriteTable sBattleInfoHpBarSubspriteTable[] =
{
    {ARRAY_COUNT(sBattleInfoHpBarSubsprites), sBattleInfoHpBarSubsprites}
};

static const struct SpriteSheet sSpriteSheet_BattleInfoHpBar =
{
    sBattleInfoHpBarTiles, sizeof(sBattleInfoHpBarTiles), B_INFO_HP_BAR_TILE_TAG_BASE
};

static const struct SpritePalette sSpritePalette_BattleInfoHpBar =
{
    gBattleInterface_BallDisplayPal, B_INFO_HP_BAR_PAL_TAG
};

static const struct SpriteTemplate sSpriteTemplate_BattleInfoHpBar =
{
    .tileTag = B_INFO_HP_BAR_TILE_TAG_BASE,
    .paletteTag = B_INFO_HP_BAR_PAL_TAG,
    .oam = &sOamData_BattleInfoHpBar,
    .callback = SpriteCallbackDummy
};

static const struct OamData sOamData_BattleInfoHpBarEndcap =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x8),
    .tileNum = 0,
    .priority = 1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct SpriteSheet sSpriteSheet_BattleInfoHpBarLeftEndcap =
{
    sBattleInfoHpBarLeftEndcapGfx, sizeof(sBattleInfoHpBarLeftEndcapGfx), B_INFO_HP_BAR_ENDCAP_LEFT_TILE_TAG
};

static const struct SpriteSheet sSpriteSheet_BattleInfoHpBarRightEndcap =
{
    sBattleInfoHpBarRightEndcapGfx, sizeof(sBattleInfoHpBarRightEndcapGfx), B_INFO_HP_BAR_ENDCAP_RIGHT_TILE_TAG
};

static const struct SpritePalette sSpritePalette_BattleInfoHpBarEndcap =
{
    gBattleInterface_BallDisplayPal, B_INFO_HP_BAR_ENDCAP_PAL_TAG
};

static const struct SpriteTemplate sSpriteTemplate_BattleInfoHpBarLeftEndcap =
{
    .tileTag = B_INFO_HP_BAR_ENDCAP_LEFT_TILE_TAG,
    .paletteTag = B_INFO_HP_BAR_ENDCAP_PAL_TAG,
    .oam = &sOamData_BattleInfoHpBarEndcap,
    .callback = SpriteCallbackDummy
};

static const struct SpriteTemplate sSpriteTemplate_BattleInfoHpBarRightEndcap =
{
    .tileTag = B_INFO_HP_BAR_ENDCAP_RIGHT_TILE_TAG,
    .paletteTag = B_INFO_HP_BAR_ENDCAP_PAL_TAG,
    .oam = &sOamData_BattleInfoHpBarEndcap,
    .callback = SpriteCallbackDummy
};

static const u8 sBattleInfoUpdateIconGfx[] = INCBIN_U8("graphics/battle_interface/update_indicator.4bpp");

static const struct OamData sOamData_BattleInfoUpdateIcon =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x8),
    .tileNum = 0,
    .priority = 1,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct SpriteSheet sSpriteSheet_BattleInfoUpdateIcon =
{
    sBattleInfoUpdateIconGfx, sizeof(sBattleInfoUpdateIconGfx), B_INFO_UPDATE_ICON_TILE_TAG
};

static const struct SpriteTemplate sSpriteTemplate_BattleInfoUpdateIcon =
{
    .tileTag = B_INFO_UPDATE_ICON_TILE_TAG,
    .paletteTag = TAG_MISC_INDICATOR_PAL,
    .oam = &sOamData_BattleInfoUpdateIcon,
    .callback = SpriteCallbackDummy
};

static const u8 sBattleInfoDetailStatPipDotGfx[] = INCBIN_U8("graphics/battle_interface/battle_status_stat_slot_indicator.4bpp");
static const u8 sBattleInfoDetailStatPipUpGfx[] = INCBIN_U8("graphics/battle_interface/battle_status_stat_raise_indicator.4bpp");
static const u8 sBattleInfoDetailStatPipDownGfx[] = INCBIN_U8("graphics/battle_interface/battle_status_stat_drop_indicator.4bpp");

static const struct OamData sOamData_BattleInfoDetailStatPip =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x8),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct SpriteSheet sSpriteSheet_BattleInfoDetailStatPipDot =
{
    sBattleInfoDetailStatPipDotGfx, sizeof(sBattleInfoDetailStatPipDotGfx), B_INFO_DETAIL_STAT_PIP_DOT_TILE_TAG
};

static const struct SpriteSheet sSpriteSheet_BattleInfoDetailStatPipUp =
{
    sBattleInfoDetailStatPipUpGfx, sizeof(sBattleInfoDetailStatPipUpGfx), B_INFO_DETAIL_STAT_PIP_UP_TILE_TAG
};

static const struct SpriteSheet sSpriteSheet_BattleInfoDetailStatPipDown =
{
    sBattleInfoDetailStatPipDownGfx, sizeof(sBattleInfoDetailStatPipDownGfx), B_INFO_DETAIL_STAT_PIP_DOWN_TILE_TAG
};

static const struct SpriteTemplate sSpriteTemplate_BattleInfoDetailStatPip =
{
    .tileTag = B_INFO_DETAIL_STAT_PIP_DOT_TILE_TAG,
    .paletteTag = B_INFO_DETAIL_STAT_PIP_PAL_TAG,
    .oam = &sOamData_BattleInfoDetailStatPip,
    .callback = SpriteCallbackDummy,
};

static const u8 sBattleInfoDetailEffectsScrollbarGfx[] = INCBIN_U8("graphics/battle_interface/scrollbar.4bpp");

static const struct OamData sOamData_BattleInfoDetailEffectsScrollbar =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x8),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct SpriteSheet sSpriteSheet_BattleInfoDetailEffectsScrollbar =
{
    sBattleInfoDetailEffectsScrollbarGfx, sizeof(sBattleInfoDetailEffectsScrollbarGfx), B_INFO_DETAIL_EFFECTS_SCROLLBAR_TILE_TAG
};

static const struct SpriteTemplate sSpriteTemplate_BattleInfoDetailEffectsScrollbar =
{
    .tileTag = B_INFO_DETAIL_EFFECTS_SCROLLBAR_TILE_TAG,
    .paletteTag = TAG_MISC_INDICATOR_PAL,
    .oam = &sOamData_BattleInfoDetailEffectsScrollbar,
    .callback = SpriteCallbackDummy,
};

static const u8 sBattleInfoCursorGfx[] = INCBIN_U8("graphics/battle_interface/arrow_indicator.4bpp");

static const struct OamData sOamData_BattleInfoCursor =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(16x16),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct SpriteTemplate sSpriteTemplate_BattleInfoCursor =
{
    .tileTag = B_INFO_CURSOR_TILE_TAG,
    .paletteTag = TAG_MISC_INDICATOR_PAL,
    .oam = &sOamData_BattleInfoCursor,
    .callback = SpriteCallbackDummy
};

static const struct SpriteSheet sSpriteSheet_BattleInfoCursor =
{
    sBattleInfoCursorGfx, sizeof(sBattleInfoCursorGfx), B_INFO_CURSOR_TILE_TAG
};

static const struct OamData sOamData_BattleInfoDetailGimmick =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .mosaic = FALSE,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x16),
    .x = 0,
    .matrixNum = 0,
    .size = SPRITE_SIZE(8x16),
    .tileNum = 0,
    .priority = 0,
    .paletteNum = 0,
    .affineParam = 0,
};

static const struct SpriteTemplate sSpriteTemplate_BattleInfoDetailGimmick =
{
    .tileTag = B_INFO_DETAIL_GIMMICK_TILE_TAG,
    .paletteTag = TAG_MISC_INDICATOR_PAL,
    .oam = &sOamData_BattleInfoDetailGimmick,
    .callback = SpriteCallbackDummy,
};

static const struct BgTemplate sBattleInfoMenuBgTemplates[] =
{
    [B_INFO_TEXT_BG] = {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
    [B_INFO_BACKDROP_BG] = {
        .bg = 1,
        .charBaseIndex = 3,
        .mapBaseIndex = 30,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0,
    },
};

static const struct WindowTemplate sBattleInfoMenuWindowTemplates[] =
{
    [WIN_LABEL_TOP] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 0,
        .width = 32,
        .height = B_INFO_LABEL_TILE_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_LABEL_TOP_BASE,
    },
    [WIN_LABEL_BOTTOM] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = B_INFO_LABEL_BOTTOM_TILE_TOP,
        .width = 32,
        .height = B_INFO_LABEL_TILE_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_LABEL_BOTTOM_BASE,
    },
    [WIN_ROW_ENEMY] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = B_INFO_ROW_Y_ENEMY / 8,
        .width = 32,
        .height = B_INFO_CARD_TILE_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_ROW_ENEMY_BASE,
    },
    [WIN_ROW_PLAYER] = {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = B_INFO_ROW_Y_PLAYER / 8,
        .width = 32,
        .height = B_INFO_CARD_TILE_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_ROW_PLAYER_BASE,
    },
    DUMMY_WIN_TEMPLATE
};

static const struct WindowTemplate sBattleInfoDetailWindowTemplates[WIN_DETAIL_COUNT] =
{
    [WIN_DETAIL_HEADER] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 0,
        .width = B_INFO_DETAIL_HEADER_WIN_W,
        .height = B_INFO_DETAIL_HEADER_WIN_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_DETAIL_HEADER_BASE,
    },
    [WIN_DETAIL_ITEM_ABILITY] = {
        .bg = 0,
        .tilemapLeft = 7,
        .tilemapTop = 4,
        .width = B_INFO_DETAIL_ITEM_WIN_W,
        .height = B_INFO_DETAIL_ITEM_WIN_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_DETAIL_ITEM_BASE,
    },
    [WIN_DETAIL_STATS] = {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 9,
        .width = B_INFO_DETAIL_STATS_WIN_W,
        .height = B_INFO_DETAIL_STATS_WIN_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_DETAIL_STATS_BASE,
    },
    [WIN_DETAIL_EFFECTS] = {
        .bg = 0,
        .tilemapLeft = 16,
        .tilemapTop = 0,
        .width = B_INFO_DETAIL_EFFECTS_WIN_W,
        .height = B_INFO_DETAIL_EFFECTS_WIN_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_DETAIL_EFFECTS_BASE,
    },
    [WIN_DETAIL_DESCRIPTION] = {
        .bg = 0,
        .tilemapLeft = 16,
        .tilemapTop = 12,
        .width = B_INFO_DETAIL_DESC_WIN_W,
        .height = B_INFO_DETAIL_DESC_WIN_H,
        .paletteNum = B_INFO_TEXT_PAL,
        .baseBlock = B_INFO_WIN_DETAIL_DESC_BASE,
    },
};

bool32 GetBattleInfoIdentity(enum BattlerId battler, struct BattleInfoIdentity *out)
{
    memset(out, 0, sizeof(*out));
    if (!gMain.inBattle || gBattleStruct == NULL || gBattlersCount > MAX_BATTLERS_COUNT || (u32)battler >= gBattlersCount
     || (gBattleScripting.monCaught && !IsOnPlayerSide(battler))
     || HasAnyBattleFlags(BATTLE_TYPE_GHOST | BATTLE_TYPE_SAFARI | BATTLE_TYPE_CATCH_TUTORIAL)
     || GetBattlerPosition(battler) >= MAX_POSITION_COUNT || GetBattlerAtPosition(GetBattlerPosition(battler)) != battler
     || !IsBattlerAlive(battler) || gBattleStruct->battlerState[battler].notOnField
     || gBattlerPartyIndexes[battler] >= PARTY_SIZE)
        return FALSE;

    enum Species species = gBattleStruct->publicSpecies[battler];
    if (species == SPECIES_NONE || species >= NUM_SPECIES || species == SPECIES_EGG)
        return FALSE;

    const struct Pokemon *occupant = GetBattlerMon(battler);
    if (occupant->level == 0 || occupant->level > MAX_LEVEL)
        return FALSE;
    const struct Pokemon *label = occupant;
    const struct Illusion *illusion = &gBattleStruct->illusion[battler];
    if (illusion->state == ILLUSION_ON)
    {
        const struct Pokemon *party = GetBattlerParty(battler);
        u32 i;
        for (i = 0; i < PARTY_SIZE; i++)
            if (illusion->mon == &party[i])
                break;
        if (i == PARTY_SIZE || illusion->mon == occupant)
            return FALSE;
        label = illusion->mon;
    }
    else if (illusion->state != ILLUSION_OFF)
    {
        return FALSE;
    }

    // Healthbox level belongs to the occupant. Secure label reads operate
    // exclusively on a copy, even when the disguise donor is now on field.
    if (!label->box.hasSpecies || label->box.isEgg || label->box.isBadEgg)
        return FALSE;
    struct Pokemon copy = *label;
    u8 nickname[POKEMON_NAME_LENGTH + 1];
    out->gender = GetHealthboxLabel(&copy, nickname);
    StringCopy(out->nickname, nickname);
    out->level = occupant->level;
    out->species = species;

    // Resolve Unown now. For sexually dimorphic icons only the low-byte
    // gender comparison matters. Unown A must retain selector zero.
    u32 personality = gBattleMons[battler].volatiles.transformed ? gTransformedPersonalities[battler] : copy.box.personality;
    out->iconSpecies = GetIconSpecies(species, personality);
    if (gSpeciesInfo[species].iconSpriteFemale != NULL && !IsPersonalityFemale(species, personality))
        out->iconVariant = 255;
    return TRUE;
}

bool32 CaptureBattleInfoIdentities(struct BattleInfoIdentity identities[static MAX_BATTLERS_COUNT])
{
    memset(identities, 0, sizeof(*identities) * MAX_BATTLERS_COUNT);
    if (!gMain.inBattle || gBattleStruct == NULL || gBattlersCount == 0 || gBattlersCount > MAX_BATTLERS_COUNT)
        return FALSE;
    for (u32 i = 0; i < gBattlersCount; i++)
    {
        if (IsBattlerAlive(i) && !GetBattleInfoIdentity(i, &identities[i]))
        {
            memset(identities, 0, sizeof(*identities) * MAX_BATTLERS_COUNT);
            return FALSE;
        }
    }
    return TRUE;
}

bool32 CanOpenBattleInfo(void)
{
    // Ghost battles lack published identities even after a Silph Scope reveal.
    return B_INFO_ENABLED
        && !HasAnyBattleFlags(BATTLE_TYPE_GHOST)
        && !(B_BATTLE_INFO_BUTTON == L_BUTTON && gSaveBlock2Ptr->optionsButtonMode == OPTIONS_BUTTON_MODE_L_EQUALS_A);
}

static bool32 BattleInfo_IsLocalBattler(enum BattlerId battler);

static bool32 IsDisplayType(u32 type)
{
    return type > TYPE_NONE && type < TYPE_STELLAR && type != TYPE_MYSTERY;
}

static u8 LocalMembership(enum Type type)
{
    return IsDisplayType(type) ? type : PUBLIC_TYPE_ABSENT;
}

// The session already validated the living occupants and their identities.
// Capture once, while the battle controllers and mandatory indicators are live.
static struct BattleInfoTyping CaptureBattleInfoTyping(enum BattlerId battler)
{
    if (!BattleInfo_IsLocalBattler(battler))
        return (struct BattleInfoTyping){ .defense = GetPublicDefense(battler) };

    enum Type types[3];
    GetBattlerTypes(battler, FALSE, types);
    bool32 active = GetActiveGimmick(battler) == GIMMICK_TERA;
    bool32 charged = FlagGet(B_FLAG_TERA_ORB_CHARGED);
    enum Type tera = active || charged ? GetBattlerTeraType(battler) : TYPE_NONE;
    struct PublicTypeRecord exact = {
        .foundation = { LocalMembership(types[0]), LocalMembership(types[1]) },
        .added = LocalMembership(types[2]),
        .tera = active ? tera : TYPE_NONE,
        .flags = PUBLIC_TYPE_VALID,
    };
    return (struct BattleInfoTyping){
        .defense = ProjectPublicDefense(exact),
        .localAssignment = charged && (IsDisplayType(tera) || tera == TYPE_STELLAR) ? tera : TYPE_NONE,
    };
}

void CB2_BattleInfoFromBattle(void)
{
    struct BattleInfoTyping typing[MAX_BATTLERS_COUNT] = {0};
    struct BattleInfoIdentity identities[MAX_BATTLERS_COUNT];
    // Capture the whole session before teardown. Never draw a partial
    // set of cards or recover an unpublished face from its party slot.
    bool32 ready = CaptureBattleInfoIdentities(identities);
    if (ready)
        for (u32 b = 0; b < gBattlersCount; b++)
            if (identities[b].species != SPECIES_NONE)
                typing[b] = CaptureBattleInfoTyping(b);
    CloseMainBattleScreen();
    sData = ready ? AllocZeroed(sizeof(struct BattleInfoMenuData)) : NULL;

    if (sData == NULL)
    {
        SetMainCallback2(CB2_SetUpReshowBattleScreenAfterMenu);
        return;
    }

    memcpy(sData->identities, identities, sizeof(identities));
    memcpy(sData->typing, typing, sizeof(typing));
    SetMainCallback2(CB2_BattleInfoMenu);
}

static void CB2_BattleInfoMenu(void)
{
    switch (gMain.state)
    {
    case 0:
        SetVBlankHBlankCallbacksToNull();
        ClearScheduledBgCopiesToVram();
        gMain.state++;
        break;
    case 1:
        ScanlineEffect_Stop();
        FreeAllSpritePalettes();
        ResetPaletteFade();
        ResetSpriteData();
        if (!MenuHelpers_IsLinkActive())
            ResetTasks();
        BattleInfoResetSpriteIds();
        gPaletteFade.bufferTransferDisabled = TRUE;
        gMain.state++;
        break;
    case 2:
        BattleInfoInitBgs();
        gMain.state++;
        break;
    case 3:
        InitWindows((const struct WindowTemplate[]){DUMMY_WIN_TEMPLATE});
        DeactivateAllTextPrinters();
        BattleInfoInit();
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        gPaletteFade.bufferTransferDisabled = FALSE;
        gMain.state++;
        break;
    case 4:
        sData->menuState = B_INFO_STATE_HANDLE_INPUT;
        CreateTask(Task_BattleInfoLoadPage, 0);
        SetVBlankCallback(BattleInfoVBlankCB);
        SetMainCallback2(BattleInfoMainCB);
        gMain.state++;
        break;
    }
}

static void Task_BattleInfoLoadPage(u8 taskId)
{
    if (gPaletteFade.active)
        return;

    switch (sData->menuState)
    {
    case B_INFO_STATE_CLEAR_PAGE:
        if (sData->page == B_INFO_PAGE_DETAIL)
            Overview_Exit();
        else if (sData->page == B_INFO_PAGE_OVERVIEW)
            Detail_Exit();
        sData->menuState++;
        break;
    case B_INFO_STATE_ENTER_PAGE:
        if (sData->page == B_INFO_PAGE_DETAIL)
            Detail_Enter();
        else if (sData->page == B_INFO_PAGE_OVERVIEW)
            Overview_Enter();
        sData->menuState = B_INFO_STATE_HANDLE_INPUT;
        break;
    case B_INFO_STATE_EXIT:
        BattleInfoDestroy();
        FreeAllWindowBuffers();
        DestroyTask(taskId);
        SetMainCallback2(CB2_SetUpReshowBattleScreenAfterMenu);
        break;
    case B_INFO_STATE_HANDLE_INPUT:
        gTasks[taskId].func = Task_BattleMenuStatus_HandleInput;
        sData->menuState++;
        break;
    case B_INFO_STATE_DONE:
        break;
    }
}

static void BattleInfoVBlankCB(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void BattleInfoMainCB(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void DestroySpriteById(u8 *spriteId)
{
    if (*spriteId == SPRITE_NONE)
        return;
    DestroySprite(&gSprites[*spriteId]);
    *spriteId = SPRITE_NONE;
}

static void BattleInfoResetSpriteIds(void)
{
    sData->cursorSpriteId = SPRITE_NONE;
    sData->iconSpriteId = SPRITE_NONE;
    sData->hpBarSpriteId = SPRITE_NONE;
    sData->hpBarLeftEndcapSpriteId = SPRITE_NONE;
    sData->hpBarRightEndcapSpriteId = SPRITE_NONE;
    sData->statusSpriteId = SPRITE_NONE;
    sData->teraTypeSpriteId = SPRITE_NONE;
    sData->gimmickSpriteId = SPRITE_NONE;
    sData->effectsScrollbarSpriteId = SPRITE_NONE;
    sData->typeIconSpriteIds[0] = SPRITE_NONE;
    sData->typeIconSpriteIds[1] = SPRITE_NONE;

    for (u32 i = 0; i < B_INFO_DETAIL_STAT_ROW_COUNT; i++)
    {
        for (u32 j = 0; j < B_INFO_DETAIL_STAT_PIPS_PER_ROW; j++)
            sData->statPipSpriteIds[i][j] = SPRITE_NONE;
    }

    for (u32 i = 0; i < MAX_BATTLERS_COUNT; i++)
    {
        sData->cards[i].hpBarSpriteId = SPRITE_NONE;
        sData->cards[i].monIconSpriteId = SPRITE_NONE;
        sData->cards[i].gimmickSpriteId = SPRITE_NONE;
        sData->cards[i].statusSpriteId = SPRITE_NONE;
        sData->cards[i].updateSpriteId = SPRITE_NONE;
        sData->cards[i].hpBarLeftEndcapSpriteId = SPRITE_NONE;
        sData->cards[i].hpBarRightEndcapSpriteId = SPRITE_NONE;
    }
}

static void BattleInfoInitBgs(void)
{
    ResetVramOamAndBgCntRegs();
    ResetBgsAndClearDma3BusyFlags(0);
    CpuFill16(0, (void *)BG_CHAR_ADDR(0), BG_CHAR_SIZE);
    CpuFill16(0, (void *)BG_CHAR_ADDR(2), BG_CHAR_SIZE);
    CpuFill16(0, (void *)BG_CHAR_ADDR(3), BG_CHAR_SIZE);

    InitBgsFromTemplates(0, sBattleInfoMenuBgTemplates, ARRAY_COUNT(sBattleInfoMenuBgTemplates));
    SetBgTilemapBuffer(B_INFO_TEXT_BG, sData->bg0Tilemap);
    SetBgTilemapBuffer(B_INFO_BACKDROP_BG, sData->bg1Tilemap);
    FillBgTilemapBufferRect(B_INFO_TEXT_BG, 0, 0, 0, B_INFO_TILEMAP_WIDTH, B_INFO_TILEMAP_HEIGHT, 0);
    FillBgTilemapBufferRect(B_INFO_BACKDROP_BG, 0, 0, 0, B_INFO_TILEMAP_WIDTH, B_INFO_TILEMAP_HEIGHT, 0);
    CopyBgTilemapBufferToVram(B_INFO_TEXT_BG);
    CopyBgTilemapBufferToVram(B_INFO_BACKDROP_BG);

    ResetAllBgsCoordinates();
    LoadBgTiles(B_INFO_BACKDROP_BG, sBattleInfoMenuBgTiles, sizeof(sBattleInfoMenuBgTiles), 0);
    LoadPalette(sBattleInfoMenuBgPalette, BG_PLTT_ID(0), sizeof(sBattleInfoMenuBgPalette));
    LoadPalette(gBattleInfoTextPalette, BG_PLTT_ID(B_INFO_TEXT_PAL), PLTT_SIZE_4BPP);

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(B_INFO_BACKDROP_BG);
    ShowBg(B_INFO_TEXT_BG);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
}

static void BattleInfoInit(void)
{
    LoadMonIconPalettes();
    LoadPartyMenuAilmentGfx();
    LoadSpriteSheet(&sSpriteSheet_BattleInfoHpBar);
    LoadSpriteSheet(&sSpriteSheet_BattleInfoHpBarLeftEndcap);
    LoadSpriteSheet(&sSpriteSheet_BattleInfoHpBarRightEndcap);
    LoadSpritePalette(&sSpritePalette_BattleInfoHpBar);
    LoadSpritePalette(&sSpritePalette_BattleInfoHpBarEndcap);
    LoadSpriteSheet(&sSpriteSheet_BattleInfoUpdateIcon);
    LoadCompressedSpriteSheet(&gSpriteSheet_MoveTypes);
    LoadSpritePaletteInSlot(&(struct SpritePalette){ .data = gMoveTypes_Pal,      .tag = gSpriteTemplate_MoveTypes.paletteTag }, 13);
    LoadSpritePaletteInSlot(&(struct SpritePalette){ .data = gMoveTypes_Pal + 16, .tag = B_INFO_MOVE_TYPES_PAL_TAG_1 }, 14);
    LoadSpritePaletteInSlot(&(struct SpritePalette){ .data = gMoveTypes_Pal + 32, .tag = B_INFO_MOVE_TYPES_PAL_TAG_2 }, 15);
    LoadSpriteSheet(&sSpriteSheet_BattleInfoDetailEffectsScrollbar);
    LoadSpriteSheet(&sSpriteSheet_BattleInfoCursor);
    LoadIndicatorSpritesGfx();
    InitWindows(sBattleInfoMenuWindowTemplates);
    Overview_Enter();
}

static void Overview_Enter(void)
{
    sData->page = B_INFO_PAGE_OVERVIEW;
    LoadBackdropAssets();
    Overview_InitCardValues();
    Overview_DrawBackground();
    Overview_DrawCards();
    Overview_DrawLabels();
    Overview_InitCursor();
    ShowBg(B_INFO_BACKDROP_BG);
    ShowBg(B_INFO_TEXT_BG);
}

static void Overview_Exit(void)
{
    DestroySpriteById(&sData->cursorSpriteId);

    for (u32 i = 0; i < GetCardCount(); i++)
        DestroyOverviewCardSprites(&sData->cards[i]);

    Overview_ClearWindows();
}

static void Overview_ClearWindows(void)
{
    // The two label and two card windows exist even in singles.
    for (u32 i = WIN_LABEL_TOP; i <= WIN_ROW_PLAYER; i++)
    {
        FillWindowPixelBuffer(i, PIXEL_FILL(B_INFO_TEXT_COLOR_TRANSPARENT));
        ClearWindowTilemap(i);
        CopyWindowToVram(i, COPYWIN_GFX);
    }

    CopyBgTilemapBufferToVram(B_INFO_TEXT_BG);
}

static void Detail_Enter(void)
{
    DestroySpriteById(&sData->cursorSpriteId);

    sData->page = B_INFO_PAGE_DETAIL;
    sData->iconSpriteId = SPRITE_NONE;
    sData->hpBarSpriteId = SPRITE_NONE;
    sData->statusSpriteId = SPRITE_NONE;
    sData->teraTypeSpriteId = SPRITE_NONE;
    sData->gimmickSpriteId = SPRITE_NONE;
    LoadBackdropAssets();
    BackdropLoadBaseTilemap();
    FillBgTilemapBufferRect(B_INFO_TEXT_BG, 0, 0, 0, B_INFO_TILEMAP_WIDTH, B_INFO_TILEMAP_HEIGHT, 0);
    CopyBgTilemapBufferToVram(B_INFO_TEXT_BG);
    Detail_CreateWindows();
    Detail_DrawBoxRow();
    Detail_RefreshStats();
    Detail_DrawItemAbilityWindow();
    Detail_InitEffectsList();
    Detail_CreateStatPips();
    Detail_RefreshStatPips();
    Detail_RefreshHeader();
    Detail_RefreshItemAbilityWindow();
    Detail_RefreshIcon();
    Detail_RefreshHpBar();
    Detail_RefreshStatusIcon();
    ShowBg(B_INFO_BACKDROP_BG);
    ShowBg(B_INFO_TEXT_BG);
}

static void Detail_ResetEffects(void)
{
    sData->activeEffectsCount = 0;
    sData->effectsCursor = 0;
    sData->effectsScroll = 0;
    sData->effectsOverflow = FALSE;
}

static void Detail_Exit(void)
{
    Detail_DestroyWindows();
    Detail_DestroyHpBar();
    Detail_DestroyStatusIcon();
    Detail_DestroyTeraTypeIndicator();
    Detail_DestroyGimmickIndicator();
    Detail_DestroyTypeIcons();
    Detail_DestroyStatPips();
    DestroySpriteById(&sData->effectsScrollbarSpriteId);
    DestroySpriteById(&sData->cursorSpriteId);
    Detail_DestroyIconSprite();
    Detail_ResetEffects();

    FillBgTilemapBufferRect(B_INFO_TEXT_BG, 0, 0, 0, B_INFO_TILEMAP_WIDTH, B_INFO_TILEMAP_HEIGHT, 0);
    CopyBgTilemapBufferToVram(B_INFO_TEXT_BG);
}

static void Detail_CreateWindows(void)
{
    for (u32 i = 0; i < WIN_DETAIL_COUNT; i++)
        sData->windowIds[i] = WINDOW_NONE;

    for (u32 i = 0; i < WIN_DETAIL_COUNT; i++)
    {
        if (i == WIN_DETAIL_ITEM_ABILITY)
            continue;

        sData->windowIds[i] = AddWindow(&sBattleInfoDetailWindowTemplates[i]);
        if (sData->windowIds[i] != WINDOW_NONE)
            Detail_ResetWithTransparentTextColor(sData->windowIds[i]);
    }

    sData->windowIds[WIN_DETAIL_ITEM_ABILITY] = sData->windowIds[WIN_DETAIL_HEADER];
}

static void Detail_DestroyWindows(void)
{
    u32 mergedInfoWindowId = sData->windowIds[WIN_DETAIL_HEADER];

    for (u32 i = 0; i < WIN_DETAIL_COUNT; i++)
    {
        u32 windowId = sData->windowIds[i];

        if (windowId == WINDOW_NONE)
            continue;

        if (i == WIN_DETAIL_ITEM_ABILITY && windowId == mergedInfoWindowId)
        {
            sData->windowIds[i] = WINDOW_NONE;
            continue;
        }

        FillWindowPixelBuffer(windowId, PIXEL_FILL(B_INFO_TEXT_COLOR_TRANSPARENT));
        ClearWindowTilemap(windowId);
        CopyWindowToVram(windowId, COPYWIN_GFX);
        RemoveWindow(windowId);
        sData->windowIds[i] = WINDOW_NONE;
    }

    CopyBgTilemapBufferToVram(B_INFO_TEXT_BG);
}

static bool32 BattleInfo_IsLocalBattler(enum BattlerId battler)
{
    return (u32)battler < MAX_BATTLERS_COUNT
        && battler < gBattlersCount
        && GetBattlerPosition(battler) < MAX_POSITION_COUNT
        && IsOnPlayerSide(battler)
        && gBattlerBattleController[battler] == BATTLE_CONTROLLER_PLAYER
        && IsBattlerAlive(battler);
}

s32 FormatBattleInfoStat(u8 dst[static BATTLE_INFO_STAT_TEXT_SIZE], enum BattlerId battler, u32 row)
{
    dst[0] = EOS;
    if (row >= ARRAY_COUNT(sBattleInfoDetailStatIds) || !BattleInfo_IsLocalBattler(battler))
        return -1;

    // Stored replacements and snapshots are already reflected here. Stages have their own pips.
    const struct BattlePokemon *mon = &gBattleMons[battler];
    u16 value;
    switch (sBattleInfoDetailStatIds[row])
    {
    case STAT_ATK:   value = mon->attack; break;
    case STAT_DEF:   value = mon->defense; break;
    case STAT_SPATK: value = mon->spAttack; break;
    case STAT_SPDEF: value = mon->spDefense; break;
    case STAT_SPEED: value = mon->speed; break;
    default: return -1;
    }

    ConvertIntToDecimalStringN(dst, value, STR_CONV_MODE_LEFT_ALIGN, 5);
    s32 width = GetStringWidth(FONT_SMALL_NARROW, dst, 0);
    if (width <= 0 || width > 25)
    {
        dst[0] = EOS;
        return -1;
    }
    return 46 - width;
}

s32 FormatBattleInfoHP(u8 dst[static BATTLE_INFO_HP_TEXT_SIZE], enum BattlerId battler)
{
    dst[0] = EOS;
    if (!BattleInfo_IsLocalBattler(battler))
        return -1;

    const struct BattlePokemon *mon = &gBattleMons[battler];
    u8 *end = ConvertIntToDecimalStringN(dst, mon->hp, STR_CONV_MODE_LEFT_ALIGN, 5);
    *end++ = CHAR_SLASH;
    ConvertIntToDecimalStringN(end, mon->maxHP, STR_CONV_MODE_LEFT_ALIGN, 5);
    s32 width = GetStringWidth(FONT_SMALL_NARROWER, dst, 0);
    if (width <= 0 || width > 44)
    {
        dst[0] = EOS;
        return -1;
    }
    return 49 + (44 - width) / 2;
}

static void Detail_RefreshStats(void)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_STATS];
    Detail_ResetWithTransparentTextColor(windowId);
    for (u32 i = 0; i < B_INFO_DETAIL_STAT_ROW_COUNT; i++)
    {
        AddTextPrinterParameterized4(
            windowId, FONT_SMALL_NARROW, 4,
            Detail_GetStatRowTextY(i), 0, 0,
            sTextColor_BattleInfo_Default, TEXT_SKIP_DRAW,
            sBattleInfoDetailStatLabels[i]
        );
        u8 number[BATTLE_INFO_STAT_TEXT_SIZE];
        s32 x = FormatBattleInfoStat(number, GetSelectedBattler(), i);
        if (x >= 0)
            AddTextPrinterParameterized4(windowId, FONT_SMALL_NARROW, x, Detail_GetStatRowTextY(i),
                                         0, 0, sTextColor_BattleInfo_Default, TEXT_SKIP_DRAW, number);
    }
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void Detail_DrawItemAbilityWindow(void)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_ITEM_ABILITY];
    Detail_ResetWithTransparentTextColor(windowId);
    Detail_DrawLRButtonGlyphs();
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void Detail_DestroyHpBar(void)
{
    DestroySpriteById(&sData->hpBarSpriteId);

    DestroyHpBarEndcaps(&sData->hpBarLeftEndcapSpriteId, &sData->hpBarRightEndcapSpriteId);
    FreeSpriteTilesByTag(B_INFO_DETAIL_HP_BAR_TILE_TAG);
}

static void SetHpBarEndcapInvisible(u32 hpBarEndcap)
{
    if (hpBarEndcap == SPRITE_NONE)
        return;
    gSprites[hpBarEndcap].invisible = TRUE;
}

static void Detail_RefreshHpBar(void)
{
    enum BattlerId battler = GetSelectedBattler();
    u32 hp = gBattleMons[battler].hp;
    u32 maxHp = gBattleMons[battler].maxHP;
    struct Sprite *sprite;

    if (sData->hpBarSpriteId == SPRITE_NONE)
    {
        sData->hpBarSpriteId = CreateHpBarSprite(B_INFO_DETAIL_HP_BAR_TILE_TAG, 21, 70);
        CreateHpBarEndcaps(&sData->hpBarLeftEndcapSpriteId, &sData->hpBarRightEndcapSpriteId);
    }

    sprite = &gSprites[sData->hpBarSpriteId];
    sprite->x = 21;
    sprite->y = 70;

    if (maxHp <= 0)
    {
        sprite->invisible = TRUE;
        SetHpBarEndcapInvisible(sData->hpBarLeftEndcapSpriteId);
        SetHpBarEndcapInvisible(sData->hpBarRightEndcapSpriteId);
        return;
    }

    UpdateHpBarTilesWithWidth(
        sData->hpBarSpriteId, hp, maxHp,
        B_INFO_DETAIL_HEALTHBAR_PIXELS,
        B_INFO_DETAIL_HP_BAR_SEGMENTS
    );

    sprite->invisible = FALSE;
    UpdateHpBarEndcaps(
        sData->hpBarLeftEndcapSpriteId,
        sData->hpBarRightEndcapSpriteId,
        21, 70, B_INFO_DETAIL_HP_BAR_SEGMENTS
    );
}

static void Detail_DestroyStatusIcon(void)
{
    DestroySpriteById(&sData->statusSpriteId);
}

static void Detail_RefreshStatusIcon(void)
{
    u32 ailment = GetAilmentFromBattler(GetSelectedBattler());

    Detail_DestroyStatusIcon();

    if (ailment == AILMENT_NONE || ailment == AILMENT_PKRS)
        return;

    sData->statusSpriteId = CreateSprite(&gSpriteTemplate_StatusIcons, 46, 66, 0);
    StartSpriteAnim(&gSprites[sData->statusSpriteId], ailment - 1);
    gSprites[sData->statusSpriteId].oam.priority = 0;
}

static void Detail_DrawLRButtonGlyphs(void)
{
    s32 rGlyphWidth = GetKeypadIconWidth(CHAR_R_BUTTON);

    if (rGlyphWidth == 0)
        rGlyphWidth = GetStringWidth(FONT_SHORT_NARROW, sText_BattleInfo_DetailRButtonGlyph, 0);

    struct PrintText text = {
        .font = FONT_SHORT_NARROW,
        .color = sTextColor_BattleInfo_Default,
        .speed = TEXT_SKIP_DRAW,
        .string = sText_BattleInfo_DetailRButtonGlyph,
    };

    s32 alignedAbsY = Detail_DrawLRButtonGlyphsItemAbility(text, rGlyphWidth);
    text.string = sText_BattleInfo_DetailLButtonGlyph;
    text.color = sTextColor_BattleInfo_Default,
    Detail_DrawLRButtonGlyphsStats(text, alignedAbsY);
}

static s32 Detail_DrawLRButtonGlyphsItemAbility(struct PrintText text, s32 rGlyphWidth)
{
    u32 window = sData->windowIds[WIN_DETAIL_ITEM_ABILITY];
    u32 windowWidth = WindowWidthPx(window);
    u32 windowHeight = GetWindowAttribute(window, WINDOW_HEIGHT) * 8;
    s32 absTop = GetWindowAttribute(window, WINDOW_TILEMAP_TOP) * 8;

    s32 itemY = windowHeight - KEYPAD_ICON_HEIGHT - 1;
    itemY -= 5;
    itemY = max(itemY, 1);

    s32 alignedAbsY = absTop + itemY;
    s32 itemX = windowWidth - rGlyphWidth - 2;
    itemX = max(itemX, 1);
    itemY -= 1;
    itemY = max(itemY, 0);

    text.windowId = window;
    text.left = itemX;
    text.top = itemY;
    PrintTextOnWindow(&text);
    return alignedAbsY;
}

static void Detail_DrawLRButtonGlyphsStats(struct PrintText text, s32 alignedAbsY)
{
    u32 window = sData->windowIds[WIN_DETAIL_STATS];
    s32 absTop = GetWindowAttribute(window, WINDOW_TILEMAP_TOP) * 8;

    s32 statsY = alignedAbsY - absTop;
    statsY -= 1;
    statsY = max(statsY, 0);

    text.windowId = window;
    text.left = 1;
    text.top = statsY;
    PrintTextOnWindow(&text);
}

static void Detail_DestroyTeraTypeIndicator(void)
{
    DestroySpriteById(&sData->teraTypeSpriteId);
    FreeSpriteTilesByTag(B_INFO_DETAIL_TERA_TYPE_TILE_TAG);
}

static void Detail_RefreshTeraTypeIndicator(void)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_HEADER];
    struct SpriteSheet sheet;
    struct SpriteTemplate template = sSpriteTemplate_BattleInfoDetailGimmick;

    Detail_DestroyTeraTypeIndicator();

    u8 teraType = sData->typing[GetSelectedBattler()].localAssignment;
    if (teraType == TYPE_NONE)
        return;
    const u32 *indicatorData = GetTeraIndicatorSpriteSrc(teraType);
    if (indicatorData == NULL)
        return;

    sheet.data = (const u8 *)indicatorData;
    sheet.size = B_INFO_DETAIL_GIMMICK_GFX_SIZE;
    sheet.tag = B_INFO_DETAIL_TERA_TYPE_TILE_TAG;
    LoadSpriteSheet(&sheet);

    template.tileTag = B_INFO_DETAIL_TERA_TYPE_TILE_TAG;
    template.paletteTag = TAG_TERA_INDICATOR_PAL;

    u32 windowLeftPx = GetWindowAttribute(windowId, WINDOW_TILEMAP_LEFT) * 8;
    u32 windowTopPx = GetWindowAttribute(windowId, WINDOW_TILEMAP_TOP) * 8;
    sData->teraTypeSpriteId = CreateSprite(&template, windowLeftPx + 24 + (B_INFO_DETAIL_GIMMICK_W / 2), windowTopPx + 23, 0);

    if (sData->teraTypeSpriteId != SPRITE_NONE)
        gSprites[sData->teraTypeSpriteId].oam.priority = 0;
}

static const u8 *GetGimmickIndicatorData(enum BattlerId battler, u32 *palTag)
{
    // Both overview and detail use this selector. Never let the generic
    // Tera branch recover an unobserved assignment on return.
    u8 tera = sData->typing[battler].defense.tera;
    *palTag = TAG_NONE;
    if (IsDisplayType(tera) || tera == TYPE_STELLAR)
    {
        *palTag = TAG_TERA_INDICATOR_PAL;
        return (const u8 *)GetTeraIndicatorSpriteSrc(tera);
    }
    if (tera == PUBLIC_TYPE_UNKNOWN || GetActiveGimmick(battler) == GIMMICK_TERA)
        return NULL;

    const u32 *indicatorData = GetIndicatorSpriteSrc(battler);

    *palTag = GetIndicatorPalTag(battler);
    if (indicatorData == NULL || *palTag == TAG_NONE)
        return NULL;

    return (const u8 *)indicatorData;
}

static void Detail_DestroyGimmickIndicator(void)
{
    DestroySpriteById(&sData->gimmickSpriteId);
    FreeSpriteTilesByTag(B_INFO_DETAIL_GIMMICK_TILE_TAG);
}

static void Detail_RefreshGimmickIndicator(void)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_HEADER];
    struct SpriteTemplate template = sSpriteTemplate_BattleInfoDetailGimmick;

    Detail_DestroyGimmickIndicator();

    u32 palTag;
    const u8 *indicatorData = GetGimmickIndicatorData(GetSelectedBattler(), &palTag);
    if (indicatorData == NULL || palTag == 0)
        return;

    struct SpriteSheet sheet = {
        .data = indicatorData,
        .size = B_INFO_DETAIL_GIMMICK_GFX_SIZE,
        .tag = B_INFO_DETAIL_GIMMICK_TILE_TAG,
    };
    LoadSpriteSheet(&sheet);

    template.paletteTag = palTag;
    u32 windowLeftPx = GetWindowAttribute(windowId, WINDOW_TILEMAP_LEFT) * 8;
    u32 windowTopPx = GetWindowAttribute(windowId, WINDOW_TILEMAP_TOP) * 8;
    u32 indicatorLeftPx = windowLeftPx + 2;
    u32 indicatorTopPx = windowTopPx + 33;

    sData->gimmickSpriteId = CreateSprite(&template, indicatorLeftPx + (B_INFO_DETAIL_GIMMICK_W / 2), indicatorTopPx + (B_INFO_DETAIL_GIMMICK_H / 2), 0);

    if (sData->gimmickSpriteId != SPRITE_NONE)
        gSprites[sData->gimmickSpriteId].oam.priority = 0;
}

// One bit per pixel, high bit on the left. Leave a pixel for the black outline.
static const u8 sAvailableMark[8] = {
    0b00000000,
    0b00000010,
    0b00000110,
    0b00001100,
    0b01011000,
    0b01110000,
    0b00100000,
    0b00000000,
};

static const u8 sSuppressedMark[8] = {
    0b00000000,
    0b01000010,
    0b01100110,
    0b00111100,
    0b00111100,
    0b01100110,
    0b01000010,
    0b00000000,
};

static void DrawAvailabilityMark(u32 windowId, u32 left, u32 top, bool32 available)
{
    const u8 *rows = available ? sAvailableMark : sSuppressedMark;
    u8 color = available ? B_INFO_TEXT_COLOR_GREEN : B_INFO_TEXT_COLOR_RED;

    for (u32 y = 0; y < 8; y++)
    {
        u32 outline = (rows[y] << 1) | (rows[y] >> 1);
        if (y > 0)
            outline |= rows[y - 1];
        if (y < 7)
            outline |= rows[y + 1];

        for (u32 x = 0; x < 8; x++)
        {
            u32 bit = 0x80 >> x;
            if (rows[y] & bit)
                FillWindowPixelRect(windowId, color, left + x, top + y, 1, 1);
            else if (outline & bit)
                FillWindowPixelRect(windowId, B_INFO_TEXT_COLOR_BLACK, left + x, top + y, 1, 1);
        }
    }
}

// Called only for visible rows, after the shared header has been cleared and printed.
void DrawBattleInfoAvailability(u32 windowId, enum BattlerId battler)
{
    if (!BattleInfo_IsLocalBattler(battler))
        return;

    struct BattlerEffects effects = InspectBattlerEffects(battler);
    if (!effects.valid)
        return;

    if (effects.item != ITEM_NONE && effects.rawHoldEffect != HOLD_EFFECT_NONE)
        DrawAvailabilityMark(windowId, 100, 37, effects.holdEffect != HOLD_EFFECT_NONE);
    if (effects.rawAbility != ABILITY_NONE)
        DrawAvailabilityMark(windowId, 100, 60, effects.ability != ABILITY_NONE);
}

static void Detail_RefreshItemAbilityWindow(void)
{
    enum BattlerId battler = GetSelectedBattler();
    u32 windowId = sData->windowIds[WIN_DETAIL_HEADER];
    u32 statsWindowId = sData->windowIds[WIN_DETAIL_STATS];

    if (IsOnPlayerSide(battler) || B_INFO_OPPOSING_INFORMATION)
    {
        struct PrintText text = {
            .windowId = windowId,
            .font = FONT_SHORT_NARROW,
            .color = sTextColor_BattleInfo_Default,
            .speed = TEXT_SKIP_DRAW,
            .left = 50,
        };

        PrintHeldItemText(text, battler);
        PrintAbilityText(text, battler);
        DrawBattleInfoAvailability(windowId, battler);
    }

    u8 hp[BATTLE_INFO_HP_TEXT_SIZE];
    s32 x = FormatBattleInfoHP(hp, battler);
    if (x >= 0)
        AddTextPrinterParameterized4(windowId, FONT_SMALL_NARROWER, x, 77,
                                     0, 0, sTextColor_BattleInfo_Default, TEXT_SKIP_DRAW, hp);

    Detail_DrawLRButtonGlyphs();
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    PutWindowTilemap(statsWindowId);
    CopyWindowToVram(statsWindowId, COPYWIN_FULL);
}

#define MAX_VALUE_WIDTH ((B_INFO_DETAIL_ITEM_WIN_W * 8) - 6)
static void PrintHeldItemText(struct PrintText text, enum BattlerId battler)
{
    text.top = 33;
    text.string = COMPOUND_STRING("Held Item");
    PrintTextOnWindow(&text);

    enum Item heldItem = gBattleMons[battler].item;
    const u8 *string = (heldItem != ITEM_NONE) ? GetItemName(heldItem) : COMPOUND_STRING("None");

    text.font = GetFontIdToFit(string, FONT_SMALL, 0, MAX_VALUE_WIDTH);
    text.top = 43;
    text.string = string;
    PrintTextOnWindow(&text);
}

static void PrintAbilityText(struct PrintText text, enum BattlerId battler)
{
    text.top = 56;
    text.string = COMPOUND_STRING("Ability");
    PrintTextOnWindow(&text);

    enum Ability ability = gBattleMons[battler].ability;
    const u8 *string = (ability != ABILITY_NONE) ? gAbilitiesInfo[ability].name : COMPOUND_STRING("None");

    text.font = GetFontIdToFit(string, FONT_SMALL, 0, MAX_VALUE_WIDTH);
    text.top = 66;
    text.string = string;
    PrintTextOnWindow(&text);
}
#undef MAX_VALUE_WIDTH

void FormatBattleInfoLevel(u8 dst[static BATTLE_INFO_LEVEL_TEXT_SIZE], u32 level)
{
    dst[0] = CHAR_EXTRA_SYMBOL;
    dst[1] = CHAR_LV_2;
    ConvertIntToDecimalStringN(dst + 2, level, STR_CONV_MODE_LEFT_ALIGN, 3);
}

static void Detail_RefreshHeader(void)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_HEADER];
    const struct BattleInfoIdentity *identity = &sData->identities[GetSelectedBattler()];

    Detail_ResetWithTransparentTextColor(windowId);
    DrawBattleInfoDetailLabel(windowId, identity);
    Detail_RefreshTypeIcons();
    Detail_DisplayGimmickIndicator((struct PrintText){
        .windowId = windowId,
        .color = sTextColor_BattleInfo_Default,
        .speed = TEXT_SKIP_DRAW,
    });

    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

void DrawBattleInfoDetailLabel(u32 windowId, const struct BattleInfoIdentity *identity)
{
    s32 genderX = WindowWidthPx(windowId) - 2 - B_INFO_GENDER_W;
    u8 maxLevelText[BATTLE_INFO_LEVEL_TEXT_SIZE];

    FormatBattleInfoLevel(maxLevelText, 999);

    s32 levelMaxWidth = GetStringWidth(FONT_SMALL, maxLevelText, 0);
    s32 levelX = genderX - 2 - levelMaxWidth;
    levelX = max(levelX, 2);

    struct PrintText text = {
        .windowId = windowId,
        .color = sTextColor_BattleInfo_Default,
        .speed = TEXT_SKIP_DRAW,
    };

    Detail_PrintMonName(text, identity, levelX);
    Detail_DisplayMonGender(text, identity, genderX);
    Detail_DisplayMonLevel(text, identity, levelX);
}

static void Detail_PrintMonName(struct PrintText text, const struct BattleInfoIdentity *identity, s32 levelX)
{
    const u8 *monName = identity->nickname;
    u32 maxNameWidth = max(levelX - 4, 16);
    text.font = GetFontIdToFit(monName, FONT_NORMAL, 0, maxNameWidth);
    text.left = 4;
    text.top = 2;
    text.string = monName;
    PrintTextOnWindow(&text);
}

static void Detail_DisplayMonGender(struct PrintText text, const struct BattleInfoIdentity *identity, s32 genderX)
{
    enum Gender gender = identity->gender;

    if (gender == MON_MALE || gender == MON_FEMALE)
    {
        text.color = (gender == MON_MALE) ? sTextColor_BattleInfo_Male : sTextColor_BattleInfo_Female;

        u8 genderSymbol[2];
        genderSymbol[0] = (gender == MON_MALE) ? CHAR_MALE : CHAR_FEMALE;
        genderSymbol[1] = EOS;
        text.font = FONT_SMALL;
        text.left = genderX;
        text.top = 2;
        text.string = genderSymbol;
        PrintTextOnWindow(&text);
    }
}

static void Detail_DisplayMonLevel(struct PrintText text, const struct BattleInfoIdentity *identity, s32 levelX)
{
    u32 level = identity->level;
    u8 levelText[BATTLE_INFO_LEVEL_TEXT_SIZE];
    FormatBattleInfoLevel(levelText, level);

    text.font = FONT_SMALL;
    text.left = levelX;
    text.top = 2;
    text.string = levelText;
    PrintTextOnWindow(&text);
}

static void Detail_DisplayGimmickIndicator(struct PrintText text)
{
    Detail_DestroyGimmickIndicator();

    if (sData->typing[GetSelectedBattler()].localAssignment != TYPE_NONE)
    {
        text.font = FONT_SMALL_NARROWER;
        text.left = 2;
        text.top = 14;
        text.string = COMPOUND_STRING("Tera\nType:");
        PrintTextOnWindow(&text);
        Detail_RefreshTeraTypeIndicator();
    }
    else
    {
        Detail_DestroyTeraTypeIndicator();
    }

    Detail_RefreshGimmickIndicator();
}

static void Detail_RefreshIcon(void)
{
    const struct BattleInfoIdentity *identity = &sData->identities[GetSelectedBattler()];
    Detail_DestroyIconSprite();
    sData->iconSpriteId = CreateMonIcon(identity->iconSpecies, SpriteCB_MonIcon, 33, 52, 0, identity->iconVariant);
    if (sData->iconSpriteId != SPRITE_NONE)
        gSprites[sData->iconSpriteId].oam.priority = 0;
}

static void Detail_DestroyTypeIcons(void)
{
    for (u32 i = 0; i < ARRAY_COUNT(sData->typeIconSpriteIds); i++)
        DestroySpriteById(&sData->typeIconSpriteIds[i]);
}

static void PrintTypeHint(u32 windowId, u32 x, u32 y, const u8 *string)
{
    struct PrintText text = {
        .windowId = windowId, .left = x, .top = y,
        .font = FONT_SMALL_NARROWER, .color = sTextColor_BattleInfo_Default,
        .speed = TEXT_SKIP_DRAW, .string = string,
    };
    PrintTextOnWindow(&text);
}

// Called after clearing the merged header, before its single VRAM copy.
static void Detail_RefreshTypeIcons(void)
{
    const struct PublicDefense *view = &sData->typing[GetSelectedBattler()].defense;
    u32 windowId = sData->windowIds[WIN_DETAIL_HEADER];
    Detail_DestroyTypeIcons();
    if (!view->available)
        return;

    if (view->tera == PUBLIC_TYPE_UNKNOWN)
        PrintTypeHint(windowId, 2, 17, COMPOUND_STRING("Tera ?"));

    u32 left = WindowWidthPx(windowId) - 67;
    if (view->core[0] == PUBLIC_TYPE_ABSENT && view->core[1] == PUBLIC_TYPE_ABSENT
     && view->added == PUBLIC_TYPE_ABSENT)
        PrintTypeHint(windowId, left, 17, COMPOUND_STRING("Typeless"));

    for (u32 slot = 0; slot < 2; slot++)
    {
        u8 type = view->core[slot];
        u32 x = left + 33 * slot;
        if (type == PUBLIC_TYPE_UNKNOWN && (slot == 0 || view->core[0] != PUBLIC_TYPE_UNKNOWN))
            PrintTypeHint(windowId, x + 13, 17, COMPOUND_STRING("?"));
        if (!IsDisplayType(type))
            continue;

        u32 spriteId = CreateSprite(&gSpriteTemplate_MoveTypes,
            GetWindowAttribute(windowId, WINDOW_TILEMAP_LEFT) * 8 + x + 16,
            GetWindowAttribute(windowId, WINDOW_TILEMAP_TOP) * 8 + 25, 0);
        if (spriteId == SPRITE_NONE)
            continue;
        StartSpriteAnim(&gSprites[spriteId], type);
        gSprites[spriteId].oam.paletteNum = gTypesInfo[type].palette;
        gSprites[spriteId].oam.priority = 0;
        sData->typeIconSpriteIds[slot] = spriteId;
    }
}

static void Detail_DrawBoxRow(void)
{
    enum BattleSide side = GetBattlerSide(GetSelectedBattler());
    u32 width = 15;

    if (side == B_SIDE_OPPONENT)
    {
        DrawHeaderBoxRow(B_INFO_BG_TILE_DETAIL_OPPONENT_TOP_LEFT, B_INFO_BG_TILE_DETAIL_OPPONENT_TOP_EDGE, B_INFO_BG_TILE_DETAIL_OPPONENT_TOP_RIGHT, 0, 1, 0, width);
        DrawHeaderBoxRow(B_INFO_BG_TILE_DETAIL_OPPONENT_SIDE_LEFT, B_INFO_BG_TILE_DETAIL_OPPONENT_FILL, B_INFO_BG_TILE_DETAIL_OPPONENT_SIDE_RIGHT, 0, 1, 1, width);
        for (u32 i = 10; i < 19; i++)
            DrawHeaderBoxRow(B_INFO_BG_TILE_DETAIL_OPPONENT_SIDE_LEFT, B_INFO_BG_TILE_DETAIL_OPPONENT_FILL, B_INFO_BG_TILE_DETAIL_OPPONENT_SIDE_RIGHT, 0, 1, i, width);
        DrawHeaderBoxRow(B_INFO_BG_TILE_DETAIL_OPPONENT_BOTTOM_LEFT, B_INFO_BG_TILE_DETAIL_OPPONENT_BOTTOM_EDGE, B_INFO_BG_TILE_DETAIL_OPPONENT_BOTTOM_RIGHT, 0, 1, 19, width);
    }
    else
    {
        DrawHeaderBoxRow(B_INFO_BG_TILE_DETAIL_PLAYER_TOP_LEFT, B_INFO_BG_TILE_DETAIL_PLAYER_TOP_EDGE, B_INFO_BG_TILE_DETAIL_PLAYER_TOP_RIGHT, 0, 1, 0, width);
        DrawHeaderBoxRow(B_INFO_BG_TILE_DETAIL_PLAYER_SIDE_LEFT, B_INFO_BG_TILE_DETAIL_PLAYER_FILL, B_INFO_BG_TILE_DETAIL_PLAYER_SIDE_RIGHT, 0, 1, 1, width);
        for (u32 i = 10; i < 19; i++)
            DrawHeaderBoxRow(B_INFO_BG_TILE_DETAIL_PLAYER_SIDE_LEFT, B_INFO_BG_TILE_DETAIL_PLAYER_FILL, B_INFO_BG_TILE_DETAIL_PLAYER_SIDE_RIGHT, 0, 1, i, width);
        DrawHeaderBoxRow(B_INFO_BG_TILE_DETAIL_PLAYER_BOTTOM_LEFT, B_INFO_BG_TILE_DETAIL_PLAYER_BOTTOM_EDGE, B_INFO_BG_TILE_DETAIL_PLAYER_BOTTOM_RIGHT, 0, 1, 19, width);
    }
}

static s32 Detail_GetStatRowTextY(u32 row)
{
    u32 y = 15 + row * 9;

    if (row >= 5)
        y += 3;

    return y;
}

static void Detail_SetStatPipSpriteGraphic(u32 spriteId, u32 tileTag)
{
    u32 tileStart;

    if (spriteId == SPRITE_NONE)
        return;

    tileStart = GetSpriteTileStartByTag(tileTag);

    if (tileStart == 0xFFFF)
        return;

    gSprites[spriteId].oam.tileNum = tileStart;
}

static void Detail_CreateStatPips(void)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_STATS];

    Detail_DestroyStatPips();

    LoadSpritePaletteInSlot(&(struct SpritePalette){
        .data = gBattleInfoTextPalette,
        .tag = B_INFO_DETAIL_STAT_PIP_PAL_TAG,
    }, B_INFO_DETAIL_STAT_PIP_PAL_NUM);
    LoadSpriteSheet(&sSpriteSheet_BattleInfoDetailStatPipDot);
    LoadSpriteSheet(&sSpriteSheet_BattleInfoDetailStatPipUp);
    LoadSpriteSheet(&sSpriteSheet_BattleInfoDetailStatPipDown);

    s32 windowLeftPx = GetWindowAttribute(windowId, WINDOW_TILEMAP_LEFT) * 8;
    s32 windowTopPx = GetWindowAttribute(windowId, WINDOW_TILEMAP_TOP) * 8;

    for (u32 row = 0; row < B_INFO_DETAIL_STAT_ROW_COUNT; row++)
    {
        s32 rowY = windowTopPx + Detail_GetStatRowTextY(row) + 8;

        for (u32 col = 0; col < B_INFO_DETAIL_STAT_PIPS_PER_ROW; col++)
        {
            u32 spriteId = CreateSprite(&sSpriteTemplate_BattleInfoDetailStatPip,
                                       windowLeftPx + 56 + col * 8,
                                       rowY, 0);
            sData->statPipSpriteIds[row][col] = spriteId;

            if (spriteId == SPRITE_NONE)
                continue;

            gSprites[spriteId].invisible = FALSE;
            gSprites[spriteId].oam.priority = 0;
        }
    }
}

static void Detail_DestroyStatPips(void)
{
    for (u32 row = 0; row < B_INFO_DETAIL_STAT_ROW_COUNT; row++)
    {
        for (u32 col = 0; col < B_INFO_DETAIL_STAT_PIPS_PER_ROW; col++)
        {
            u32 spriteId = sData->statPipSpriteIds[row][col];

            if (spriteId == SPRITE_NONE)
                continue;
            DestroySprite(&gSprites[spriteId]);
            sData->statPipSpriteIds[row][col] = SPRITE_NONE;
        }
    }

    FreeSpriteTilesByTag(B_INFO_DETAIL_STAT_PIP_DOT_TILE_TAG);
    FreeSpriteTilesByTag(B_INFO_DETAIL_STAT_PIP_UP_TILE_TAG);
    FreeSpriteTilesByTag(B_INFO_DETAIL_STAT_PIP_DOWN_TILE_TAG);
    FreeSpritePaletteByTag(B_INFO_DETAIL_STAT_PIP_PAL_TAG);
}

static void Detail_RefreshStatPips(void)
{
    enum BattlerId battler = GetSelectedBattler();

    for (u32 row = 0; row < B_INFO_DETAIL_STAT_ROW_COUNT; row++)
    {
        s32 delta = gBattleMons[battler].statStages[sBattleInfoDetailStatIds[row]] - DEFAULT_STAT_STAGE;
        u32 absDelta = (delta >= 0) ? delta : -delta;
        u32 tileTag = B_INFO_DETAIL_STAT_PIP_DOT_TILE_TAG;

        if (absDelta > B_INFO_DETAIL_STAT_PIPS_PER_ROW)
            absDelta = B_INFO_DETAIL_STAT_PIPS_PER_ROW;

        if (delta > 0)
            tileTag = B_INFO_DETAIL_STAT_PIP_UP_TILE_TAG;
        else if (delta < 0)
            tileTag = B_INFO_DETAIL_STAT_PIP_DOWN_TILE_TAG;

        for (u32 col = 0; col < B_INFO_DETAIL_STAT_PIPS_PER_ROW; col++)
        {
            u32 spriteId = sData->statPipSpriteIds[row][col];
            u32 currentTag = (col < absDelta) ? tileTag : B_INFO_DETAIL_STAT_PIP_DOT_TILE_TAG;

            Detail_SetStatPipSpriteGraphic(spriteId, currentTag);
        }
    }
}

static void Detail_CycleBattler(s32 direction)
{
    Detail_DestroyGimmickIndicator();
    Detail_DestroyTeraTypeIndicator();

    if (direction < 0)
        Detail_PreviousBattler();
    else
        Detail_NextBattler();

    Detail_RefreshIcon();
    Detail_RefreshHpBar();
    Detail_RefreshStatusIcon();
    Detail_RefreshHeader();
    Detail_RefreshStats(); // Clear old values before the item/ability refresh redraws L.
    Detail_DrawBoxRow();
    Detail_RefreshItemAbilityWindow();
    Detail_RefreshStatPips();
    Detail_InitEffectsList();
}

static void Detail_PreviousBattler(void)
{
    do {
        if (sData->selectedCard == 0)
            sData->selectedCard = GetCardCount() - 1;
        else
            sData->selectedCard--;
    } while (!CanViewCard(GetSelectedBattler()));
}

static void Detail_NextBattler(void)
{
    do {
        sData->selectedCard++;
        if (sData->selectedCard >= GetCardCount())
            sData->selectedCard = 0;
    } while (!CanViewCard(GetSelectedBattler()));
}

static void Detail_InitEffectsList(void)
{
    DestroySpriteById(&sData->effectsScrollbarSpriteId);
    Detail_ResetEffects();
    Detail_BuildActiveEffectsForBattler();
    Detail_RefreshEffectsSection();
}

// A public dependency proves a grant. The type alone (including a
// copied type) says nothing about its owner. Only the local controller
// can still identify a virtual mode after the dependency is lost.
static void TryAddModeAndType(enum BattlerId battler, enum BattleSide side)
{
    bool32 local = BattleInfo_IsLocalBattler(battler);
    enum Species species = local ? gBattleMons[battler].species : sData->identities[battler].species;
    struct PublicDefense view = sData->typing[battler].defense;
    enum Ability mode = ABILITY_NONE;
    bool32 owns = FALSE;

    if (gBattleMons[battler].volatiles.transformed)
    {
        if (local)
        {
            enum CopiedMode snapshot = gBattleMons[battler].copiedMode;
            TryAddActiveStatus(INFO_COPIED_ZEN, snapshot == COPIED_MODE_ZEN, side);
            TryAddActiveStatus(INFO_COPIED_RAGE, snapshot == COPIED_MODE_RAGE, side);
        }
    }
    else
    {
        if (local)
        {
            mode = GetVirtualModeAbility(battler);
            u32 state = gBattleStruct->battlerState[battler].virtualMode;
            owns = state == VIRTUAL_ZEN_OWNS_PSYCHIC || state == VIRTUAL_RAGE_OWNS_FIRE;
        }
        else if (view.available)
        {
            const struct PublicTypeRecord *record = &gBattleStruct->publicTypes[battler];
            u32 dependency = record->flags & PUBLIC_TYPE_DEPENDENCY_MASK;
            if (dependency == PUBLIC_TYPE_ZEN && record->added == TYPE_PSYCHIC)
                mode = ABILITY_ZEN_MODE;
            if (dependency == PUBLIC_TYPE_RAGE && record->added == TYPE_FIRE)
                mode = ABILITY_RAGE_MODE;
            owns = mode != ABILITY_NONE;
        }

        // Describe the presented native form, without attributing an ability.
        if (mode == ABILITY_NONE && species == SPECIES_DARMANITAN_ZEN)
            TryAddActiveStatus(INFO_NATIVE_ZEN, TRUE, side);
        if (mode == ABILITY_NONE && species == SPECIES_DARMANITAN_GALAR_ZEN)
            TryAddActiveStatus(INFO_NATIVE_RAGE, TRUE, side);
    }

    if (mode != ABILITY_NONE)
    {
        bool32 zen = mode == ABILITY_ZEN_MODE;
        if (owns && view.added == (zen ? TYPE_PSYCHIC : TYPE_FIRE))
        {
            TryAddActiveStatus(zen ? INFO_ZEN : INFO_RAGE, TRUE, side);
            return;
        }
        TryAddActiveStatus(zen ? INFO_ZEN_STATS : INFO_RAGE_STATS, TRUE, side);
    }
    TryAddActiveThirdType(battler, side);
}

static void Detail_BuildActiveEffectsForBattler(void)
{
    enum BattlerId battler = GetSelectedBattler();
    enum BattleSide side = GetBattlerSide(battler);

    struct FieldTimer *fieldStatus = &gFieldTimers;
    struct SideTimer *sideStatus = &gSideTimers[side];
    struct Volatiles *vol = &gBattleMons[battler].volatiles;

    TryAddActiveWeather(GetStatusEffectFromWeather(), side);
    TryAddActiveTerrain(GetStatusEffectFromTerrain(), side);
    TryAddActiveFieldStatus(INFO_TRICK_ROOM, STATUS_FIELD_TRICK_ROOM, fieldStatus->trickRoomTimer, 5, side);
    TryAddActiveFieldStatus(INFO_MAGIC_ROOM, STATUS_FIELD_MAGIC_ROOM, fieldStatus->magicRoomTimer, 5, side);
    TryAddActiveFieldStatus(INFO_WONDER_ROOM, STATUS_FIELD_WONDER_ROOM, fieldStatus->wonderRoomTimer, 5, side);
    TryAddActiveFieldStatus(INFO_GRAVITY, STATUS_FIELD_GRAVITY, fieldStatus->gravityTimer, 5, side);
    TryAddActiveFieldStatus(INFO_MUD_SPORT, STATUS_FIELD_MUDSPORT, fieldStatus->mudSportTimer, 5, side);
    TryAddActiveFieldStatus(INFO_WATER_SPORT, STATUS_FIELD_WATERSPORT, fieldStatus->waterSportTimer, 5, side);
    TryAddActiveFieldStatus(INFO_FAIRY_LOCK, STATUS_FIELD_FAIRY_LOCK, fieldStatus->fairyLockTimer, 2, side);

    TryAddActiveStatus(INFO_GAS, IsNeutralizingGasOnField(), side);

    #define SIDE_STATUS(s) (gSideStatuses[side] & s) != 0
    TryAddActiveScreen(INFO_LIGHT_SCREEN, SIDE_STATUS(SIDE_STATUS_LIGHTSCREEN), sideStatus->lightscreenTimer, sideStatus->lightscreenTimerTotal, side);
    TryAddActiveScreen(INFO_REFLECT, SIDE_STATUS(SIDE_STATUS_REFLECT), sideStatus->reflectTimer, sideStatus->reflectTimerTotal, side);
    TryAddActiveScreen(INFO_AURORA_VEIL, SIDE_STATUS(SIDE_STATUS_AURORA_VEIL), sideStatus->auroraVeilTimer, sideStatus->auroraVeilTimerTotal, side);
    TryAddActiveSideStatus(INFO_MIST, SIDE_STATUS(SIDE_STATUS_MIST), sideStatus->mistTimer, 5, side);
    TryAddActiveSideStatus(INFO_SAFEGUARD, SIDE_STATUS(SIDE_STATUS_SAFEGUARD), sideStatus->safeguardTimer, 5, side);
    TryAddActiveSideStatus(INFO_LUCKY_CHANT, SIDE_STATUS(SIDE_STATUS_LUCKY_CHANT), sideStatus->luckyChantTimer, 5, side);
    TryAddActiveSideStatus(INFO_TAILWIND, SIDE_STATUS(SIDE_STATUS_TAILWIND), sideStatus->tailwindTimer, (GetConfig(B_TAILWIND_TURNS) >= GEN_5 ? 4 : 3), side);
    TryAddActiveSideStatus(INFO_RAINBOW, SIDE_STATUS(SIDE_STATUS_RAINBOW), sideStatus->rainbowTimer, 4, side);
    TryAddActiveSideStatus(INFO_SWAMP, SIDE_STATUS(SIDE_STATUS_SWAMP), sideStatus->swampTimer, 4, side);
    TryAddActiveSideStatus(INFO_SEA_OF_FIRE, SIDE_STATUS(SIDE_STATUS_SEA_OF_FIRE), sideStatus->seaOfFireTimer, 4, side);
    #undef SIDE_STATUS
    TryAddActiveSideStatus(INFO_STEALTH_ROCK, IsHazardOnSide(side, HAZARDS_STEALTH_ROCK), 0, 0, side);
    TryAddActiveSideStatus(INFO_SPIKES, IsHazardOnSide(side, HAZARDS_SPIKES), sideStatus->spikesAmount, 0, side);
    TryAddActiveSideStatus(INFO_TOXIC_SPIKES, IsHazardOnSide(side, HAZARDS_TOXIC_SPIKES), sideStatus->toxicSpikesAmount, 0, side);
    TryAddActiveSideStatus(INFO_STICKY_WEB, IsHazardOnSide(side, HAZARDS_STICKY_WEB), 0, 0, side);
    TryAddActiveSideStatus(INFO_G_MAX_STEELSURGE, IsHazardOnSide(side, HAZARDS_STEELSURGE), 0, 0, side);
    TryAddActiveDamageNonTypes(side);

    TryAddActiveStatus(GetInfoFromSemiInvulnerableState(vol->semiInvulnerable), vol->semiInvulnerable, side);
    TryAddActiveStatus(INFO_INFATUATION, vol->infatuation, side);
    TryAddActiveStatus(INFO_NIGHTMARE, vol->nightmare, side);
    TryAddActiveStatus(INFO_TORMENT, vol->torment, side);
    TryAddActiveStatus(INFO_GRUDGE, vol->grudge, side);
    TryAddActiveStatus(INFO_LOCK_ON, vol->lockOn, side);
    TryAddActiveStatus(INFO_INGRAIN, vol->root, side);
    TryAddActiveStatus(INFO_AQUA_RING, vol->aquaRing, side);
    TryAddActiveStatus(INFO_CURSE, vol->cursed, side);
    TryAddActiveStatus(INFO_DESTINY_BOND, vol->destinyBond, side);
    TryAddActiveStatus(INFO_AUTOTOMIZE, vol->autotomizeCount, side);
    TryAddActiveStatus(INFO_TAR_SHOT, vol->tarShot, side);
    TryAddActiveStatus(INFO_OCTOLOCK, vol->octolock, side);
    TryAddActiveStatus(INFO_WIDE_OPEN, vol->glaiveRush, side);
    TryAddActiveStatus(INFO_ATK_DEF_SWAPPED, vol->powerTrick, side);
    TryAddActiveStatus(INFO_SMACK_DOWN, vol->smackDown, side);
    TryAddActiveStatus(INFO_SALT_CURE, vol->saltCure, side);
    TryAddActiveStatus(INFO_TAUNT, vol->tauntTimer, side);
    TryAddActiveStatus(INFO_CHARGE, vol->chargeTimer, side);
    TryAddActiveStatus(INFO_BOUND, vol->wrapTurns, side);
    TryAddActiveStatus(INFO_RAMPAGING, vol->rampageTurns, side);
    TryAddActiveStatus(INFO_CONFUSION, vol->confusionTimer, side);
    TryAddActiveStatus(INFO_CANT_ESCAPE, vol->escapePrevention, side);
    TryAddActiveStatus(INFO_CRITICAL_HIT_BOOST, vol->criticalHitBoost, side);
    TryAddActiveStatus(INFO_IDENTIFIED, vol->foresight, side);
    TryAddActiveStatus(INFO_IDENTIFIED, vol->miracleEye, side);
    TryAddActiveStatus(INFO_SUBSTITUTE, vol->substitute, side);
    TryAddActiveStatus(INFO_TRANSFORMED, vol->transformed, side);
    u8 construction = *ConstructState(battler);
    bool32 local = BattleInfo_IsLocalBattler(battler);
    u32 prey = MissileFor(battler, local);
    if (prey)
    {
        bool32 dormant = local ? InspectBattlerEffects(battler).ability != ABILITY_GULP_MISSILE
                               : (gBattleStruct->missile[battler] & MISSILE_DORMANT) != 0;
        if (prey == MISSILE_ARROKUDA)
            TryAddActiveStatus(dormant ? INFO_FISH_ASLEEP : INFO_ARROKUDA, TRUE, side);
        else
            TryAddActiveStatus(dormant ? INFO_MOUSE_ASLEEP : INFO_PIKACHU, TRUE, side);
    }
    else if (vol->transformed && gBattleStruct->illusion[battler].state == ILLUSION_OFF
          && (gBattleMons[battler].species == SPECIES_CRAMORANT_GULPING
           || gBattleMons[battler].species == SPECIES_CRAMORANT_GORGING))
        TryAddActiveStatus(INFO_COPIED_PREY, TRUE, side);
    if (construction & (local ? CONSTRUCT_COPY : CONSTRUCT_PUBLIC_COPY))
        TryAddActiveStatus(INFO_CONSTRUCT_COPIED, TRUE, side);
    else if (construction & (local ? CONSTRUCT_SPENT : CONSTRUCT_PUBLIC))
        TryAddActiveStatus((construction & (CONSTRUCT_ACTIVE | CONSTRUCT_NATIVE)) ? INFO_CONSTRUCT_ACTIVE : INFO_CONSTRUCT_SPENT, TRUE, side);
    if (gBattleStruct->battleBond[battler] & (BattleInfo_IsLocalBattler(battler) ? BOND_SPENT : BOND_PUBLIC))
        TryAddActiveStatus(INFO_BATTLE_BOND_SPENT, TRUE, side);

    const struct SchoolState *school = &gBattleStruct->school[battler];
    enum PublicSchool evidence = school->visible;
    if (BattleInfo_IsLocalBattler(battler))
        evidence = !school->active ? SCHOOL_UNSEEN : school->fixed ? SCHOOL_COPIED : SCHOOL_ACTIVE;
    if (evidence != SCHOOL_UNSEEN)
        TryAddActiveStatus(evidence == SCHOOL_COPIED ? INFO_SCHOOLING_COPIED : INFO_SCHOOLING, TRUE, side);

    enum ShieldsDownMode shell = BattleInfo_IsLocalBattler(battler)
        ? GetShieldsDownMode(battler, InspectBattlerEffects(battler).ability)
        : gBattleStruct->publicShieldsDown[battler];
    switch (shell)
    {
    case SHIELDS_METEOR:
        TryAddActiveStatus(INFO_SHIELDS_METEOR, TRUE, side);
        break;
    case SHIELDS_CORE:
        TryAddActiveStatus(INFO_SHIELDS_CORE, TRUE, side);
        break;
    case SHIELDS_FIXED_METEOR:
        TryAddActiveStatus(INFO_SHIELDS_FIXED_METEOR, TRUE, side);
        break;
    case SHIELDS_FIXED_CORE:
        TryAddActiveStatus(INFO_SHIELDS_FIXED_CORE, TRUE, side);
        break;
    default:
        break;
    }
    enum PublicStance stance = gBattleStruct->publicStance[battler];
    if (BattleInfo_IsLocalBattler(battler))
    {
        stance = PUBLIC_STANCE_UNKNOWN;
        if (InspectBattlerEffects(battler).ability == ABILITY_STANCE_CHANGE)
            stance = CurrentStance(battler) == STANCE_BLADE ? PUBLIC_STANCE_BLADE : PUBLIC_STANCE_SHIELD;
    }
    if (stance != PUBLIC_STANCE_UNKNOWN)
        TryAddActiveStatus(stance == PUBLIC_STANCE_BLADE ? INFO_STANCE_BLADE : INFO_STANCE_SHIELD, TRUE, side);
    // Max starts at three and loses exactly one turn per public end turn.
    // ENG-018 moves this clock with the occupant and retires it on exit.
    if (GetActiveGimmick(battler) == GIMMICK_DYNAMAX)
    {
        enum Species species = sData->identities[battler].species;
        enum BattleInfoLabels label = gSpeciesInfo[species].isGigantamax ? INFO_GIGANTAMAX : INFO_DYNAMAX;
        u32 turns = gBattleStruct->dynamax.dynamaxTurns[battler];
        if (turns && turns <= DYNAMAX_TURNS_COUNT)
            TryAddActiveStatusTimer(label, turns, DYNAMAX_TURNS_COUNT, side);
        else
            TryAddActiveStatus(label, TRUE, side);
    }
    TryAddActiveStatus(INFO_NO_ABILITY, vol->gastroAcid, side);
    TryAddActiveStatus(INFO_IMPRISON, vol->imprison, side);
    TryAddActiveStatus(INFO_LEECH_SEED, vol->leechSeed, side);
    TryAddActiveStatus(INFO_MINIMIZED, vol->minimize, side);
    TryAddActiveStatus(INFO_RECHARGING, vol->rechargeTimer, side);
    TryAddActiveStatus(INFO_FLASH_FIRE, vol->flashFireBoosted, side);
    TryAddActiveStatus(INFO_CHARGING, gBattleMons[battler].volatiles.chargeTurn, side);
    TryAddActiveStatus(INFO_MICLE_BERRY, gBattleStruct->battlerState[battler].usedMicleBerry, side);
    TryAddActiveStatusTimer(INFO_DROWSY, vol->yawn, 2, side);
    TryAddActiveStatusTimer(INFO_HEALING_PREVENTED, vol->healBlockTimer, B_HEAL_BLOCK_TIMER, side);
    TryAddActiveStatusTimer(INFO_EMBARGO, vol->embargoTimer, B_EMBARGO_TIMER, side);
    TryAddActiveStatusTimer(INFO_TELEKINESIS, vol->telekinesisTimer, B_TELEKINESIS_TIMER, side);
    TryAddActiveStatusTimer(INFO_MAGNET_RISE, vol->magnetRiseTimer, B_MAGNET_RISE_TIMER, side);
    TryAddActiveStatusTimer(INFO_BIDE, vol->bideTurns, 2, side);
    TryAddActiveStatusTimer(INFO_FUTURE_ATTACK, gBattleStruct->futureSight[battler].counter, 3, side);
    TryAddActiveStatusTimer(INFO_THROAT_CHOP, vol->throatChopTimer, B_THROAT_CHOP_TIMER, side);
    TryAddActiveStatusTimer(INFO_LASER_FOCUS, vol->laserFocusTimer, B_LASER_FOCUS_TIMER, side);
    // No public record tracks Slow Start loss and reactivation.
    if (BattleInfo_IsLocalBattler(battler) && vol->slowStartTimer && InspectBattlerEffects(battler).ability == ABILITY_SLOW_START)
        TryAddActiveStatusTimer(INFO_SLOW_START, vol->slowStartTimer, B_SLOW_START_TIMER, side);
    TryAddActiveStatusTimer(INFO_SYRUPY, vol->syrupBombTimer, B_SYRUP_BOMB_TIMER, side);
    TryAddActiveStatusTimer(INFO_WISH, gBattleStruct->wish[battler].counter, 2, side);
    TryAddActiveStatusTimer(INFO_PERISHING, vol->perishSongTimer, 3, side);
    TryAddActiveStatusTimer(INFO_STOCKPILING, vol->stockpileCounter, 3, side);

    TryAddModeAndType(battler, side);

    if (B_DISABLE_TURNS >= GEN_5)
        TryAddActiveStatusTimer(INFO_MOVE_DISABLED, vol->disableTimer, B_DISABLE_TIMER, side);
    else
        TryAddActiveStatus(INFO_MOVE_DISABLED, vol->disableTimer, side);

    if (B_UPROAR_TURNS >= GEN_5)
        TryAddActiveStatusTimer(INFO_UPROAR, vol->uproarTurns, B_UPROAR_TURN_COUNT - 2, side);
    else
        TryAddActiveStatus(INFO_UPROAR, vol->uproarTurns, side);

    if (B_ENCORE_TURNS >= GEN_5)
        TryAddActiveStatusTimer(INFO_ENCORE, vol->encoreTimer, B_ENCORE_TIMER, side);
    else
        TryAddActiveStatus(INFO_ENCORE, vol->encoreTimer, side);
}

static void TryAddActiveWeather(enum BattleInfoLabels label, enum BattleSide side)
{
    if (gBattleStruct->weatherDuration > 0)
    {
        struct DisplayTimer timer = {
            .baseTotal = 5,
            .extendedTotal = gBattleStruct->weatherDurationTotal,
            .remaining = gBattleStruct->weatherDuration,
        };

        if (ShouldShowIncreasedDuration(gBattleStruct->weatherSide))
        {
            TryAddActiveStatusTimer(label, timer.remaining, timer.extendedTotal, side);
        }
        else
        {
            SetRemainingDuration(&timer);
            TryAddActiveStatusTimer(label, timer.remaining, timer.baseTotal, side);
        }
    }
    else
    {
        TryAddActiveStatus(label, PERMANENT_STATUS, side);
    }
}

static void TryAddActiveTerrain(enum BattleInfoLabels status, enum BattleSide side)
{
    if (gFieldTimers.terrainTimer > 0)
    {
        struct DisplayTimer timer = {
            .baseTotal = 5,
            .extendedTotal = gFieldTimers.terrainTimerTotal,
            .remaining = gFieldTimers.terrainTimer,
        };

        if (ShouldShowIncreasedDuration(gFieldTimers.terrainSide))
        {
            TryAddActiveStatusTimer(status, timer.remaining, timer.extendedTotal, side);
        }
        else
        {
            SetRemainingDuration(&timer);
            TryAddActiveStatusTimer(status, timer.remaining, timer.baseTotal, side);
        }
    }
    else
    {
        TryAddActiveStatus(status, PERMANENT_STATUS, side);
    }
}

static void TryAddActiveScreen(enum BattleInfoLabels label, u32 sideStatus, u32 remaining, u32 extendedTotal, enum BattleSide side)
{
    if (remaining > 0)
    {
        struct DisplayTimer timer = {
            .baseTotal = 5,
            .extendedTotal = extendedTotal,
            .remaining = remaining,
        };

        if (ShouldShowIncreasedDuration(side))
        {
            TryAddActiveStatusTimer(label, timer.remaining, timer.extendedTotal, side);
        }
        else
        {
            SetRemainingDuration(&timer);
            TryAddActiveSideStatus(label, sideStatus, timer.remaining, timer.baseTotal, side);
        }
    }
    else
    {
        TryAddActiveSideStatus(label, sideStatus, PERMANENT_STATUS, 0, side);
    }
}

static bool32 ShouldShowIncreasedDuration(enum BattleSide side)
{
    if (side == B_SIDE_PLAYER)
        return TRUE;

    if (B_INFO_ALWAYS_SHOW_ACCURATE_DURATION)
        return TRUE;

    return FALSE;
}

static void SetRemainingDuration(struct DisplayTimer *timer)
{
    if (timer->extendedTotal == timer->baseTotal)
        return;

    s32 durationDifference = timer->extendedTotal - timer->baseTotal;

    if (timer->remaining == durationDifference)
        timer->baseTotal = timer->extendedTotal;
    else
        timer->remaining = timer->remaining - durationDifference;
}

static void TryAddActiveFieldStatus(enum BattleInfoLabels label, u32 fieldStatus, u32 timer, u32 totalTimer, enum BattleSide side)
{
    if ((gFieldStatuses & fieldStatus) == 0)
        return;

    if (timer > 0)
        TryAddActiveStatusTimer(label, timer, totalTimer, side);
    else
        TryAddActiveStatus(label, PERMANENT_STATUS, side);
}

static void TryAddActiveSideStatus(enum BattleInfoLabels label, u32 sideStatus, u32 timer, u32 totalTimer, enum BattleSide side)
{
    if (!sideStatus)
        return;

    if (timer > 0)
        TryAddActiveStatusTimer(label, timer, totalTimer, side);
    else
        TryAddActiveStatus(label, PERMANENT_STATUS, side);
}

static void TryAddActiveStatus(enum BattleInfoLabels label, u32 timerOrFlag, enum BattleSide side)
{
    bool32 isNotTimer = FALSE;
    TryAddActiveStatusInternal(label, timerOrFlag, 0, side, isNotTimer);
}

static void TryAddActiveStatusTimer(enum BattleInfoLabels label, u32 remaining, u32 baseTotal, enum BattleSide side)
{
    bool32 isTimer = TRUE;
    TryAddActiveStatusInternal(label, remaining, baseTotal, side, isTimer);
}

static void TryAddActiveStatusInternal(enum BattleInfoLabels label, u32 timerOrFlag, u32 baseTotal, enum BattleSide side, bool32 isTimer)
{
    if (label == INFO_NONE || (u32)label >= INFO_COUNT || timerOrFlag == 0)
        return;

    if (sData->activeEffectsCount >= ARRAY_COUNT(sData->activeEffects))
    {
        sData->effectsOverflow = TRUE;
        return;
    }

    if (baseTotal == 0)
        baseTotal = timerOrFlag;

    struct BattleInfo entry = {0};

    if (isTimer)
    {
        entry.durationRemaining = timerOrFlag;
        entry.baseTotalDuration = baseTotal;
        entry.durationKnown = TRUE;
    }

    entry.label = label;
    entry.setterSide = side;

    sData->activeEffects[sData->activeEffectsCount++] = entry;
}

static bool32 Detail_SetDisplayedDuration(const struct BattleInfo *entry, enum BattleSide viewerSide, struct Durations *duration)
{
    if (!entry->durationKnown)
        return FALSE;

    u32 actualTotal = entry->baseTotalDuration;
    if (actualTotal == 0)
        return FALSE;

    u32 remaining = entry->durationRemaining;
    u32 displayedTotal = actualTotal;

    duration->remaining = remaining;
    duration->total = displayedTotal;
    return TRUE;
}

static enum BattleInfoLabels GetStatusEffectFromWeather(void)
{
    switch (GetBattleWeather(gBattleWeather))
    {
    case BATTLE_WEATHER_NONE:          return INFO_NONE;
    case BATTLE_WEATHER_RAIN:          return INFO_RAIN;
    case BATTLE_WEATHER_RAIN_DOWNPOUR: return INFO_RAIN;
    case BATTLE_WEATHER_RAIN_PRIMAL:   return INFO_HEAVY_RAIN;
    case BATTLE_WEATHER_SUN:           return INFO_HARSH_SUNLIGHT;
    case BATTLE_WEATHER_SUN_PRIMAL:    return INFO_EXTREMELY_HARSH_SUNLIGHT;
    case BATTLE_WEATHER_SANDSTORM:     return INFO_SANDSTORM;
    case BATTLE_WEATHER_HAIL:          return INFO_SNOW;
    case BATTLE_WEATHER_SNOW:          return INFO_SNOW;
    case BATTLE_WEATHER_FOG:           return INFO_FOG;
    case BATTLE_WEATHER_STRONG_WINDS:  return INFO_STRONG_WINDS;
    case BATTLE_WEATHER_COUNT:         return INFO_NONE;
    }

    return INFO_NONE;
}

static enum BattleInfoLabels GetStatusEffectFromTerrain(void)
{
    switch (gFieldTimers.terrain)
    {
    case B_TERRAIN_ELECTRIC: return INFO_ELECTRIC_TERRAIN;
    case B_TERRAIN_GRASSY:   return INFO_GRASSY_TERRAIN;
    case B_TERRAIN_MISTY:    return INFO_MISTY_TERRAIN;
    case B_TERRAIN_PSYCHIC:  return INFO_PSYCHIC_TERRAIN;
    case B_TERRAIN_NONE:     return INFO_NONE;
    case B_TERRAIN_COUNT:    return INFO_NONE;
    }

    return INFO_NONE;
}

static enum BattleInfoLabels GetInfoFromSemiInvulnerableState(u32 semiInvulnerable)
{
    switch (semiInvulnerable)
    {
    case STATE_UNDERGROUND:       return INFO_UNDERGROUND;
    case STATE_UNDERWATER:        return INFO_SUBMERGED;
    case STATE_ON_AIR:            return INFO_SKY_HIGH;
    case STATE_PHANTOM_FORCE:     return INFO_CONCEALED;
    case STATE_SKY_DROP_ATTACKER: return INFO_SKY_HIGH;
    case STATE_SKY_DROP_TARGET:   return INFO_SKY_HIGH;
    }

    return INFO_NONE;
}

static void TryAddActiveDamageNonTypes(enum BattleSide side)
{
    if (!(gSideStatuses[side] & SIDE_STATUS_DAMAGE_NON_TYPES))
        return;

    switch (gSideTimers[side].damageNonTypesType)
    {
    case TYPE_FIRE:
        TryAddActiveStatus(INFO_G_MAX_WILDFIRE, PERMANENT_STATUS, side);
        break;
    case TYPE_ROCK:
        TryAddActiveStatus(INFO_G_MAX_VOLCALITH, PERMANENT_STATUS, side);
        break;
    case TYPE_GRASS:
        TryAddActiveStatus(INFO_G_MAX_VINE_LASH, PERMANENT_STATUS, side);
        break;
    case TYPE_WATER:
        TryAddActiveStatus(INFO_G_MAX_CANNONADE, PERMANENT_STATUS, side);
        break;
    default:
        break;
    }
}

static enum BattleInfoLabels AddedTypeLabel(struct PublicDefense view)
{
    if (!view.available)
        return INFO_NONE;
    switch (view.added)
    {
    case PUBLIC_TYPE_UNKNOWN:
        return INFO_ADDED_UNKNOWN;
    case TYPE_GHOST:
        return INFO_TRICK_OR_TREAT;
    case TYPE_GRASS:
        return INFO_FORESTS_CURSE;
    case TYPE_PSYCHIC:
        return INFO_ADDED_PSYCHIC;
    case TYPE_FIRE:
        return INFO_ADDED_FIRE;
    default:
        return IsDisplayType(view.added) ? INFO_ADDED_OTHER : INFO_NONE;
    }
}

enum BattleInfoLabels GetBattleInfoAddedType(enum BattlerId battler)
{
    return AddedTypeLabel(CaptureBattleInfoTyping(battler).defense);
}

static void TryAddActiveThirdType(enum BattlerId battler, enum BattleSide side)
{
    enum BattleInfoLabels label = AddedTypeLabel(sData->typing[battler].defense);
    if (label != INFO_NONE)
        TryAddActiveStatus(label, TRUE, side);
}

static void Detail_BuildTurnFractionText(u8 *dst, u32 remaining, u32 total)
{
    u8 *str = dst;

    str = ConvertIntToDecimalStringN(str, remaining, STR_CONV_MODE_LEFT_ALIGN, 2);
    *(str++) = CHAR_SLASH;
    str = ConvertIntToDecimalStringN(str, total, STR_CONV_MODE_LEFT_ALIGN, 2);
    *str = EOS;
}

static bool32 Detail_TryMoveEffectCursor(s32 direction)
{
    if (sData->activeEffectsCount == 0)
        return FALSE;

    if (direction < 0)
    {
        if (sData->effectsCursor == 0)
            return FALSE;
        sData->effectsCursor--;
    }
    else if (direction > 0)
    {
        if (sData->effectsCursor + 1 >= sData->activeEffectsCount)
            return FALSE;
        sData->effectsCursor++;
    }
    else
    {
        return FALSE;
    }

    if (sData->effectsCursor < sData->effectsScroll)
        sData->effectsScroll = sData->effectsCursor;
    else if (sData->effectsCursor >= sData->effectsScroll + B_INFO_DETAIL_EFFECTS_VISIBLE_ROWS)
        sData->effectsScroll = sData->effectsCursor - B_INFO_DETAIL_EFFECTS_VISIBLE_ROWS + 1;

    return TRUE;
}

static void Detail_CopyTextToFit(u8 *dst, const u8 *src, u32 fontId, u32 maxWidth)
{
    const u8 *in = src;
    u8 *out = dst;

    if (maxWidth == 0)
    {
        dst[0] = EOS;
        return;
    }

    while (*in != EOS)
    {
        *out = *in;
        out[1] = EOS;
        if (GetStringWidth(fontId, dst, 0) > maxWidth)
        {
            *out = EOS;
            break;
        }
        out++;
        in++;
    }
    *out = EOS;
}

static void Detail_DisplayRow(u32 windowId, u32 row, u32 index, u32 fractionYOffset)
{
    u32 top = 16 + row * 12;
    const struct BattleInfo *entry = &sData->activeEffects[index];
    const struct BattleInfoEffectData *effectData = &sBattleInfoEffects[entry->label];

    assertf(effectData->name != NULL, "missing info label name/description for %d", entry->label)
    {
        return;
    }

    struct PrintText text = {
        .windowId = windowId,
        .color = sTextColor_BattleInfo_Default,
        .speed = TEXT_SKIP_DRAW,
    };

    if (index == sData->effectsCursor)
    {
        text.font = FONT_SMALL_NARROWER;
        text.left = 2;
        text.top = top;
        text.string = gText_SelectorArrow2;
        PrintTextOnWindow(&text);
    }

    struct Durations duration = {0};
    bool32 isDuration = Detail_SetDisplayedDuration(entry, B_SIDE_PLAYER, &duration);

    if (isDuration || entry->stackCount > 0)
    {
        u8 durationString[24];
        u8 nameBuffer[64];

        u8 *str = durationString;

        switch (entry->label)
        {
        case INFO_PERISHING:
            str = ConvertIntToDecimalStringN(str, duration.remaining, STR_CONV_MODE_LEFT_ALIGN, 1);
            StringCopy(str, COMPOUND_STRING(" turns"));
            break;
        case INFO_STOCKPILING:
        case INFO_TOXIC_SPIKES:
        case INFO_SPIKES:
            *(str++) = CHAR_PLUS;
            str = ConvertIntToDecimalStringN(str, duration.remaining, STR_CONV_MODE_LEFT_ALIGN, 1);
            *str = EOS;
            break;
        default:
            if (isDuration)
            {
                Detail_BuildTurnFractionText(durationString, duration.remaining, duration.total);
            }
            else if (entry->stackCount > 0)
            {
                *(str++) = CHAR_PLUS;
                str = ConvertIntToDecimalStringN(str, entry->stackCount, STR_CONV_MODE_LEFT_ALIGN, 1);
                *str = EOS;
            }
            break;
        }

        s32 windowWidth = WindowWidthPx(windowId);
        s32 durationWidth = GetStringWidth(FONT_SMALL_NARROWER, durationString, 0);

        s32 durationX = windowWidth - 6 - 2 - durationWidth;
        durationX = max(durationX, 10);

        s32 maxNameWidth = durationX - 10 - 2;
        maxNameWidth = max(maxNameWidth, 0);

        Detail_CopyTextToFit(nameBuffer, effectData->name, FONT_SHORT_NARROWER, maxNameWidth);

        text.font = FONT_SHORT_NARROWER;
        text.left = 10;
        text.top = top;
        text.string = nameBuffer;
        PrintTextOnWindow(&text);

        text.font = FONT_SMALL_NARROWER;
        text.left = durationX;
        text.top = top + fractionYOffset;
        text.string = durationString;
        PrintTextOnWindow(&text);
    }
    else
    {
        text.font = FONT_SHORT_NARROWER;
        text.left = 10;
        text.top = top;
        u8 added[6 + TYPE_NAME_LENGTH + 1];
        text.string = effectData->name;
        if (entry->label == INFO_ADDED_OTHER)
        {
            u8 type = sData->typing[GetSelectedBattler()].defense.added;
            if (IsDisplayType(type))
            {
                StringCopy(StringCopy(added, COMPOUND_STRING("Added ")), gTypesInfo[type].name);
                text.string = added;
            }
        }
        PrintTextOnWindow(&text);
    }
}

static void Detail_RefreshEffectsWindow(void)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_EFFECTS];
    u32 fractionYOffset = 0;

    if (GetFontAttribute(FONT_SMALL_NARROWER, FONTATTR_MAX_LETTER_HEIGHT) < 12)
        fractionYOffset = (12 - GetFontAttribute(FONT_SMALL_NARROWER, FONTATTR_MAX_LETTER_HEIGHT)) / 2;

    Detail_ResetWithTransparentTextColor(windowId);
    AddTextPrinterParameterized4(
            windowId,
            FONT_NARROWER,
            6, 2, 0, 0,
            sTextColor_BattleInfo_Default,
            TEXT_SKIP_DRAW,
            sData->effectsOverflow ? COMPOUND_STRING("Effects (list full)") : COMPOUND_STRING("Active States and Effects")
        );

    if (sData->activeEffectsCount != 0)
    {
        for (u32 row = 0; row < B_INFO_DETAIL_EFFECTS_VISIBLE_ROWS; row++)
        {
            u32 rowIndex = sData->effectsScroll + row;

            if (rowIndex >= sData->activeEffectsCount)
                break;

            Detail_DisplayRow(windowId, row, rowIndex, fractionYOffset);
        }
    }

    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    Detail_RefreshEffectsScrollbar();
    DestroySpriteById(&sData->cursorSpriteId);
}

static void Detail_RefreshEffectsScrollbar(void)
{
    if (sData->activeEffectsCount <= B_INFO_DETAIL_EFFECTS_VISIBLE_ROWS)
    {
        Detail_UpdateScrollbarLane(FALSE);
        DestroySpriteById(&sData->effectsScrollbarSpriteId);
        return;
    }

    Detail_UpdateScrollbarLane(TRUE);

    u32 windowId = sData->windowIds[WIN_DETAIL_EFFECTS];
    u32 windowLeftPx = GetWindowAttribute(windowId, WINDOW_TILEMAP_LEFT) * 8;
    u32 windowTopPx = GetWindowAttribute(windowId, WINDOW_TILEMAP_TOP) * 8;
    u32 scrollbarX = windowLeftPx + WindowWidthPx(windowId) - 5;
    u32 scrollbarMinY = windowTopPx + 16 + 7;
    u32 scrollbarMaxY = scrollbarMinY + 3 + (B_INFO_DETAIL_EFFECTS_VISIBLE_ROWS - 1) * 12;
    u32 maxScroll = sData->activeEffectsCount - B_INFO_DETAIL_EFFECTS_VISIBLE_ROWS;

    if (sData->effectsScroll > maxScroll)
        sData->effectsScroll = maxScroll;

    u32 spriteId;
    if (sData->effectsScrollbarSpriteId == SPRITE_NONE)
    {
        spriteId = CreateSprite(&sSpriteTemplate_BattleInfoDetailEffectsScrollbar, scrollbarX, scrollbarMinY, 0);
        if (spriteId == SPRITE_NONE)
            return;
        sData->effectsScrollbarSpriteId = spriteId;
        gSprites[spriteId].oam.priority = 0;
    }

    spriteId = sData->effectsScrollbarSpriteId;
    gSprites[spriteId].x = scrollbarX;
    gSprites[spriteId].y = scrollbarMinY + (sData->effectsScroll * (scrollbarMaxY - scrollbarMinY) + (maxScroll / 2)) / maxScroll;
    gSprites[spriteId].invisible = FALSE;
}

static void SetBg1Tilemap(u32 bottomTileY, u32 laneX, u32 scrollbarTile, bool32 hasScrollbar)
{
    u32 index = bottomTileY * B_INFO_TILEMAP_WIDTH + laneX;

    if (hasScrollbar)
        sData->bg1Tilemap[index] = (sData->bg1Tilemap[index] & 0xFC00) | scrollbarTile;
    else
        sData->bg1Tilemap[index] = sBattleInfoMenuDetailsBaseTilemap[index];
}

static void Detail_UpdateScrollbarLane(bool32 hasScrollbar)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_EFFECTS];
    s32 laneX = GetWindowAttribute(windowId, WINDOW_TILEMAP_LEFT) + (WindowWidthPx(windowId) - 6) / 8;

    if (laneX < 0 || laneX >= B_INFO_TILEMAP_WIDTH)
        return;

    s32 laneYStart = (GetWindowAttribute(windowId, WINDOW_TILEMAP_TOP) + (16 / 8)) + 1;
    s32 laneTileCount = (((B_INFO_DETAIL_EFFECTS_VISIBLE_ROWS * 12)) / 8) - 1;

    if (laneTileCount <= 0)
        return;

    for (u32 i = 0; i < laneTileCount; i++)
    {
        s32 tileY = laneYStart + i;

        if (tileY < 0 || tileY >= B_INFO_TILEMAP_HEIGHT)
            continue;

        SetBg1Tilemap(tileY, laneX, B_INFO_BG_TILE_SCROLLBAR_LANE, hasScrollbar);
    }

    if (laneTileCount > 0)
    {
        s32 topTileY = laneYStart - 1;
        if (topTileY >= 0 && topTileY < B_INFO_TILEMAP_HEIGHT)
            SetBg1Tilemap(topTileY, laneX, B_INFO_BG_TILE_SCROLLBAR_TOP, hasScrollbar);
    }

    CopyBgTilemapBufferToVram(B_INFO_BACKDROP_BG);
}

static void Detail_SetDescriptionPlaceholder(enum BattleInfoLabels label)
{
    gStringVar1[0] = EOS;
    switch (label)
    {
    case INFO_ENCORE:
        StringCopy(gStringVar1, COMPOUND_STRING("its last move"));
        break;
    case INFO_MOVE_DISABLED:
        StringCopy(gStringVar1, COMPOUND_STRING("A move"));
        break;
    case INFO_G_MAX_WILDFIRE:
        StringCopy(gStringVar1, COMPOUND_STRING("Fire"));
        break;
    case INFO_G_MAX_VOLCALITH:
        StringCopy(gStringVar1, COMPOUND_STRING("Rock"));
        break;
    case INFO_G_MAX_VINE_LASH:
        StringCopy(gStringVar1, COMPOUND_STRING("Grass"));
        break;
    case INFO_G_MAX_CANNONADE:
        StringCopy(gStringVar1, COMPOUND_STRING("Water"));
        break;
    default:
        StringCopy(gStringVar1, COMPOUND_STRING(""));
        break;
    }
}

static void Detail_ClampTextLines(u8 *text, u32 maxLines)
{
    u32 line = 1;

    while (*text != EOS)
    {
        if (*text == CHAR_NEWLINE)
        {
            line++;
            if (line > maxLines)
            {
                *text = EOS;
                return;
            }
        }
        text++;
    }
}

static void Detail_RefreshDescriptionWindow(void)
{
    u32 windowId = sData->windowIds[WIN_DETAIL_DESCRIPTION];
    u32 descFont = FONT_SMALL_NARROWER;

    u8 descriptionBuffer[512] = {0};
    enum BattleInfoLabels label = INFO_NONE;
    if (sData->effectsCursor < sData->activeEffectsCount)
        label = sData->activeEffects[sData->effectsCursor].label;
    const u8 *desc = label != INFO_NONE && (u32)label < INFO_COUNT ? sBattleInfoEffects[label].description : NULL;

    Detail_ResetWithTransparentTextColor(windowId);

    if (sData->activeEffectsCount == 0 || desc == NULL)
    {
        descriptionBuffer[0] = EOS;
    }
    else
    {
        Detail_SetDescriptionPlaceholder(label);
        StringExpandPlaceholders(descriptionBuffer, desc);
    }

    u32 wrapWidth = WindowWidthPx(windowId) - (2 * 2) - 2;
    wrapWidth = max(wrapWidth, 8);

    u32 windowHeightPx = GetWindowAttribute(windowId, WINDOW_HEIGHT) * 8;
    u32 availableHeight = (windowHeightPx > 2 + 1) ? windowHeightPx - 2 - 1 : 1;

    u32 lineHeight = GetFontAttribute(descFont, FONTATTR_MAX_LETTER_HEIGHT) + GetFontAttribute(descFont, FONTATTR_LINE_SPACING);
    lineHeight = max(lineHeight, 1);

    u32 maxLines = availableHeight / lineHeight;
    maxLines = max(maxLines, 1);

    BreakStringAutomatic(descriptionBuffer, wrapWidth, maxLines, descFont, HIDE_SCROLL_PROMPT);

    u8 *end = descriptionBuffer + StringLength(descriptionBuffer);
    WrapFontIdToFit(descriptionBuffer, end, descFont, wrapWidth);
    Detail_ClampTextLines(descriptionBuffer, maxLines);

    if (descriptionBuffer[0] != EOS)
    {
        AddTextPrinterParameterized4(windowId, descFont, 4, 2, 0, 0,
                                     sTextColor_BattleInfo_Default, TEXT_SKIP_DRAW, descriptionBuffer);
    }

    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void Detail_RefreshEffectsSection(void)
{
    Detail_RefreshEffectsWindow();
    Detail_RefreshDescriptionWindow();
}

static void Detail_DestroyIconSprite(void)
{
    if (sData->iconSpriteId == SPRITE_NONE)
        return;
    FreeAndDestroyMonIconSprite(&gSprites[sData->iconSpriteId]);
    sData->iconSpriteId = SPRITE_NONE;
}

static void Detail_ResetWithTransparentTextColor(u32 windowId)
{
    FillWindowPixelBuffer(windowId, PIXEL_FILL(B_INFO_TEXT_COLOR_TRANSPARENT));
}

static void Overview_ComputeRowLayout(u8 *outXs)
{
    u32 screenWidthTiles = DISPLAY_WIDTH / 8;
    u32 count = GetCardCount() / 2;
    u32 totalWidthTiles = count * B_INFO_CARD_TILE_W + (count - 1);

    s32 startXTile = (screenWidthTiles - totalWidthTiles) / 2;
    startXTile = max(startXTile, B_INFO_SAFE_LEFT_TILE);
    if (startXTile + totalWidthTiles - 1 > B_INFO_SAFE_RIGHT_TILE)
        startXTile = B_INFO_SAFE_RIGHT_TILE - totalWidthTiles + 1;
    startXTile = max(startXTile, B_INFO_SAFE_LEFT_TILE);

    for (u32 i = 0; i < count; i++)
        outXs[i] = (startXTile + i * B_INFO_CARD_TILE_W) * 8;
}

static void Overview_InitCardValues(void)
{
    u32 sideSlots = GetCardCount() / 2;
    u8 rowXs[MAX_BATTLERS_COUNT];
    Overview_ComputeRowLayout(rowXs);

    for (u32 i = 0; i < GetCardCount(); i++)
    {
        u32 battler = GetBattlerFromSlot(i);
        struct BattleInfoCard *card = &sData->cards[i];
        card->x = rowXs[i < sideSlots ? i : i - sideSlots];
        card->battler = battler;
        card->y = IsOnPlayerSide(battler) ? B_INFO_ROW_Y_PLAYER : B_INFO_ROW_Y_ENEMY;
    }
}

void FormatBattleInfoSpeed(u8 dst[static BATTLE_INFO_SPEED_TEXT_SIZE], u32 speed)
{
    // Nine digits fit the region and keep the converter's signed products safe.
    if (speed > 999999999u)
        StringCopy(dst, COMPOUND_STRING("OVER"));
    else
        ConvertUIntToDecimalStringN(dst, speed, STR_CONV_MODE_LEFT_ALIGN, 9);
}

static void Overview_PrintCentered(u32 window, u32 font, s32 left, s32 width, u32 y, const u8 *text)
{
    s32 pixels = GetStringWidth(font, text, 0);
    if (pixels <= 0 || pixels > width || left < 0 || left + width > DISPLAY_WIDTH)
        return;

    AddTextPrinterParameterized4(window, font, left + (width - pixels) / 2, y,
                                 0, 0, sTextColor_BattleInfo_Default, TEXT_SKIP_DRAW, text);
}

void DrawBattleInfoSpeed(enum BattlerId battler, s32 cardX)
{
    u32 speed;
    if (!BattleInfo_IsLocalBattler(battler) || !InspectBattlerSpeed(battler, &speed))
        return;

    DrawBattleInfoSpeedValue(cardX, speed);
}

void DrawBattleInfoSpeedValue(s32 cardX, u32 speed)
{
    // Singles and the left card leave eight pixels for the cursor on the left.
    const s32 width = 38;
    s32 left = cardX + B_INFO_CARD_W / 2 > DISPLAY_WIDTH / 2
             ? cardX + B_INFO_CARD_W + 6 : cardX - 8 - width;
    u8 value[BATTLE_INFO_SPEED_TEXT_SIZE];
    FormatBattleInfoSpeed(value, speed);
    Overview_PrintCentered(WIN_ROW_PLAYER, FONT_SMALL_NARROW, left, width, 18, COMPOUND_STRING("Speed"));
    Overview_PrintCentered(WIN_ROW_PLAYER, FONT_SMALL_NARROWER, left, width, 30, value);
}

static u32 EstimateSpeedEndpoint(const struct BattleInfoEstimateInput *input, u32 base, bool32 maximum)
{
    u32 investment = maximum ? MAX_PER_STAT_IVS + MAX_PER_STAT_EVS / 4 : 0;
    u32 speed = (2 * base + investment) * input->appearance.level / 100 + 5;
    speed = speed * (maximum ? 110 : 90) / 100;
    speed = speed * gStatStageRatios[input->stage][0] / gStatStageRatios[input->stage][1];
    if (input->tailwind)
        speed *= 2;
    if (input->paralyzed)
        speed /= GetConfig(B_PARALYSIS_SPEED) >= GEN_7 ? 2 : 4;
    if (input->swamp)
        speed /= 4;
    return speed;
}

bool32 FormatBattleInfoEstimate(const struct BattleInfoEstimateInput *input, u8 range[static BATTLE_INFO_RANGE_SIZE])
{
    enum Species species = input->appearance.species;
    range[0] = EOS;
    if (species == SPECIES_NONE || (u32)species >= NUM_SPECIES || input->stage > MAX_STAT_STAGE
        || input->appearance.level == 0 || input->appearance.level > MAX_LEVEL)
        return FALSE;

    u32 base = gSpeciesInfo[species].baseSpeed;
    if (base == 0)
        return FALSE;

    u32 low = EstimateSpeedEndpoint(input, base, FALSE);
    u32 high = EstimateSpeedEndpoint(input, base, TRUE);
    if (high > 9999)
        StringCopy(range, COMPOUND_STRING("OVER"));
    else
    {
        u8 *end = ConvertUIntToDecimalStringN(range, low, STR_CONV_MODE_LEFT_ALIGN, 4);
        *end++ = CHAR_HYPHEN;
        ConvertUIntToDecimalStringN(end, high, STR_CONV_MODE_LEFT_ALIGN, 4);
    }
    return TRUE;
}

static bool32 CanEstimateOpponentSpeed(enum BattlerId battler)
{
    return !HasAnyBattleFlags(~(BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_IS_MASTER))
        && !gBattleScripting.monCaught
        && (u32)battler < MAX_BATTLERS_COUNT && battler < gBattlersCount
        && GetBattlerPosition(battler) < MAX_POSITION_COUNT && !IsOnPlayerSide(battler)
        && IsBattlerAlive(battler);
}

bool32 GetBattleInfoEstimateAppearance(enum BattlerId battler, const struct BattleInfoIdentity *identities,
                                     struct BattleInfoAppearance *out)
{
    *out = (struct BattleInfoAppearance){0};
    if (!CanEstimateOpponentSpeed(battler))
        return FALSE;

    // Use the card occupant's published form and displayed level, even for
    // copies and disguises. The rest of the snapshot stays in the menu.
    out->species = identities[battler].species;
    out->level = identities[battler].level;
    return out->species != SPECIES_NONE && out->level != 0;
}

void DrawBattleInfoEstimate(enum BattlerId battler, s32 cardX, const struct BattleInfoAppearance *appearance)
{
    if (appearance == NULL || !CanEstimateOpponentSpeed(battler) || cardX < 0 || cardX > DISPLAY_WIDTH - B_INFO_CARD_W)
        return;

    const struct BattleInfoEstimateInput input = {
        .appearance = *appearance,
        .stage = gBattleMons[battler].statStages[STAT_SPEED],
        .tailwind = (gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_TAILWIND) != 0,
        .paralyzed = (gBattleMons[battler].status1 & STATUS1_PARALYSIS) != 0,
        .swamp = (gSideStatuses[B_SIDE_OPPONENT] & SIDE_STATUS_SWAMP) != 0,
    };
    u8 range[BATTLE_INFO_RANGE_SIZE];
    u8 level[BATTLE_INFO_LEVEL_TEXT_SIZE];
    if (!FormatBattleInfoEstimate(&input, range))
        return;
    FormatBattleInfoLevel(level, appearance->level);
    const s32 width = 38;
    s32 left = cardX + B_INFO_CARD_W / 2 > DISPLAY_WIDTH / 2
             ? cardX + B_INFO_CARD_W + 6 : cardX - 8 - width;
    Overview_PrintCentered(WIN_ROW_ENEMY, FONT_SMALL_NARROW, left, width, 27 - B_INFO_ROW_Y_ENEMY, COMPOUND_STRING("Est Spe"));
    Overview_PrintCentered(WIN_ROW_ENEMY, FONT_SMALL_NARROWER, left, width, 39 - B_INFO_ROW_Y_ENEMY, range);
    Overview_PrintCentered(WIN_ROW_ENEMY, FONT_SMALL_NARROWER, left, width, 51 - B_INFO_ROW_Y_ENEMY, level);
}

void DrawBattleInfoTrickRoom(void)
{
    if (gFieldStatuses & STATUS_FIELD_TRICK_ROOM)
        Overview_PrintCentered(WIN_LABEL_TOP, FONT_SMALL_NARROW, 182, 54, 6,
                               COMPOUND_STRING("TRICK ROOM"));
}

// Ownership follows controllers, even for fainted or empty positions.
// Only local in-game partners have verified split ownership here.
static u32 Overview_LocalTrainerSlots(void)
{
    const u32 allowed = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_IS_MASTER
                      | BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_MULTI;
    bool32 partner = HasAnyBattleFlags(BATTLE_TYPE_INGAME_PARTNER);
    if (gBattleStruct == NULL || HasAnyBattleFlags(~allowed)
     || partner != HasAnyBattleFlags(BATTLE_TYPE_MULTI)
     || (!HasAnyBattleFlags(BATTLE_TYPE_DOUBLE) && (partner || HasAnyBattleFlags(BATTLE_TYPE_TWO_OPPONENTS)))
     || gBattlersCount != (IsDoubleBattle() ? 4 : 2))
        return 0;

    enum BattlerId local = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
    if (local >= gBattlersCount || gBattlerBattleController[local] != BATTLE_CONTROLLER_PLAYER
     || GetBattlerTrainer(local) != B_TRAINER_PLAYER)
        return 0;
    if (!IsDoubleBattle())
        return 1u << local;

    enum BattlerId ally = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
    if (ally >= gBattlersCount)
        return 0;
    if (partner)
    {
        if (gBattlerBattleController[ally] != BATTLE_CONTROLLER_PLAYER_PARTNER || GetBattlerTrainer(ally) != B_TRAINER_PARTNER)
            return 0;
        return 1u << local;
    }
    if (gBattlerBattleController[ally] != BATTLE_CONTROLLER_PLAYER || GetBattlerTrainer(ally) != B_TRAINER_PLAYER)
        return 0;
    return (1u << local) | (1u << ally);
}

static void Overview_DrawResource(u32 slots, enum Gimmick gimmick, const u8 *label, u32 x, u32 y, u32 markX, u32 font)
{
    // HasTrainerUsedGimmick also counts allied reservations. Only committed
    // bits count here, including the Max bit mirrored onto the local trainer.
    bool32 spent = FALSE;
    for (enum BattlerId i = 0; i < gBattlersCount; i++)
        if ((slots & (1u << i)) && gBattleStruct->gimmick.activated[i][gimmick])
            spent = TRUE;

    // Both narrow Latin fonts have four blank rows above their visible ink.
    AddTextPrinterParameterized4(WIN_LABEL_BOTTOM, font, x, y - 4, 0, 0,
                                 sTextColor_BattleInfo_Default, TEXT_SKIP_DRAW, label);
    if (spent || HasPlayerUnlockedGimmick(gimmick))
        DrawAvailabilityMark(WIN_LABEL_BOTTOM, markX, y, !spent);
    else
        FillWindowPixelRect(WIN_LABEL_BOTTOM, B_INFO_TEXT_COLOR_LIGHT_GRAY, markX + 1, y + 3, 6, 2);
}

void DrawBattleInfoResources(void)
{
    u32 slots = Overview_LocalTrainerSlots();
    if (!slots)
        return;

    if (HasAnyBattleFlags(BATTLE_TYPE_INGAME_PARTNER))
    {
        // Keep column 47 transparent before the local trainer box at x48.
        Overview_DrawResource(slots, GIMMICK_MEGA, COMPOUND_STRING("Mega"), 0, 4, 17, FONT_SMALL_NARROWER);
        Overview_DrawResource(slots, GIMMICK_Z_MOVE, COMPOUND_STRING("Z"), 34, 4, 39, FONT_SMALL_NARROWER);
        Overview_DrawResource(slots, GIMMICK_DYNAMAX, COMPOUND_STRING("Max"), 0, 14, 13, FONT_SMALL_NARROWER);
        Overview_DrawResource(slots, GIMMICK_TERA, COMPOUND_STRING("Tera"), 22, 14, 39, FONT_SMALL_NARROWER);
        return;
    }

    u32 offset = IsDoubleBattle() ? 8 : 0;
    Overview_DrawResource(slots, GIMMICK_MEGA, COMPOUND_STRING("Mega"), 29 - offset, 8, 51 - offset, FONT_SMALL_NARROW);
    Overview_DrawResource(slots, GIMMICK_Z_MOVE, COMPOUND_STRING("Z"), 65 - offset, 8, 72 - offset, FONT_SMALL_NARROW);
    Overview_DrawResource(slots, GIMMICK_DYNAMAX, COMPOUND_STRING("Max"), 160 - offset, 8, 177 - offset, FONT_SMALL_NARROW);
    Overview_DrawResource(slots, GIMMICK_TERA, COMPOUND_STRING("Tera"), 191 - offset, 8, 212 - offset, FONT_SMALL_NARROW);
}

static void Overview_DrawCards(void)
{
    FillWindowPixelBuffer(WIN_ROW_ENEMY, PIXEL_FILL(B_INFO_TEXT_COLOR_TRANSPARENT));
    FillWindowPixelBuffer(WIN_ROW_PLAYER, PIXEL_FILL(B_INFO_TEXT_COLOR_TRANSPARENT));

    for (u32 i = 0; i < GetCardCount(); i++)
    {
        if (!CanViewCard(GetBattlerFromSlot(i)))
            continue;

        struct BattleInfoCard *card = &sData->cards[i];
        Overview_DrawCard(card);
        if (card->y == B_INFO_ROW_Y_PLAYER)
            DrawBattleInfoSpeed(card->battler, card->x);
        else
        {
            struct BattleInfoAppearance appearance;
            if (GetBattleInfoEstimateAppearance(card->battler, sData->identities, &appearance))
                DrawBattleInfoEstimate(card->battler, card->x, &appearance);
        }
    }

    for (u32 window = WIN_ROW_ENEMY; window <= WIN_ROW_PLAYER; window++)
    {
        PutWindowTilemap(window);
        CopyWindowToVram(window, COPYWIN_FULL);
    }
}

static void Overview_DrawCard(struct BattleInfoCard *card)
{
    const s32 contentYOffset = -2;
    const struct BattleInfoIdentity *identity = &sData->identities[card->battler];

    DrawBattleInfoCardLabel(card->x, card->y, contentYOffset, identity);
    if (sData->typing[card->battler].defense.tera == PUBLIC_TYPE_UNKNOWN)
        PrintTypeHint(card->y == B_INFO_ROW_Y_ENEMY ? WIN_ROW_ENEMY : WIN_ROW_PLAYER, card->x + 5, 17, COMPOUND_STRING("?"));
    else
        CreateGimmickIndicator(card, card->y + 28 + contentYOffset);
    CreateMonAndStatusIcon(card, identity->iconSpecies, identity->iconVariant, contentYOffset);
    CreateHpBar(card, contentYOffset);
}

void DrawBattleInfoCardLabel(u32 cardX, u32 cardY, s32 contentYOffset, const struct BattleInfoIdentity *identity)
{
    u32 windowId = (cardY == B_INFO_ROW_Y_ENEMY) ? WIN_ROW_ENEMY : WIN_ROW_PLAYER;
    u32 gender = identity->gender;
    bool32 hasGender = gender == MON_MALE || gender == MON_FEMALE;
    u32 localX = cardX;
    u32 localY = cardY;

    u32 row = (windowId == WIN_ROW_ENEMY) ? B_INFO_ROW_Y_ENEMY : B_INFO_ROW_Y_PLAYER;
    localY -= (row / 8) * 8;

    u32 maxNameWidth = B_INFO_CARD_W - 6;
    maxNameWidth -= hasGender ? B_INFO_GENDER_W + 4 : 0;

    const u8 *name = identity->nickname;

    FillWindowPixelRect(windowId, PIXEL_FILL(B_INFO_TEXT_COLOR_TRANSPARENT), localX, localY, B_INFO_CARD_W, B_INFO_CARD_H);

    struct PrintText text = {
        .windowId = windowId,
        .speed = TEXT_SKIP_DRAW,
    };

    text.font = GetFontIdToFit(name, FONT_NORMAL, 0, maxNameWidth);
    text.top = localY + 3 + contentYOffset;
    text.left = localX + 6;
    text.color = sTextColor_BattleInfo_Default;
    text.string = name;
    PrintTextOnWindow(&text);

    if (hasGender)
    {
        u8 genderSymbol[2];
        genderSymbol[0] = (gender == MON_MALE) ? CHAR_MALE : CHAR_FEMALE;
        genderSymbol[1] = EOS;

        text.font = FONT_SMALL;
        text.top = localY + 2 + contentYOffset;
        text.left = localX + B_INFO_CARD_W - B_INFO_GENDER_W - 2;
        text.color = (gender == MON_MALE) ? sTextColor_BattleInfo_Male : sTextColor_BattleInfo_Female;
        text.string = genderSymbol;
        PrintTextOnWindow(&text);
    }
}

static void CreateGimmickIndicator(struct BattleInfoCard *card, u32 iconCenterY)
{
    u32 gimmickIndicatorPalTag;
    const u8 *gimmickIndicatorData = GetGimmickIndicatorData(card->battler, &gimmickIndicatorPalTag);

    if (gimmickIndicatorData == NULL || gimmickIndicatorPalTag == TAG_NONE)
        return;

    card->gimmickSpriteId = SPRITE_NONE;
    u32 gimmickTileTag = B_INFO_OVERVIEW_GIMMICK_TILE_TAG_BASE + card->battler;

    struct SpriteTemplate gimmickTemplate;
    gimmickTemplate = sSpriteTemplate_BattleInfoDetailGimmick;
    gimmickTemplate.tileTag = gimmickTileTag;
    gimmickTemplate.paletteTag = gimmickIndicatorPalTag;

    struct SpriteSheet gimmickSheet;
    gimmickSheet.data = gimmickIndicatorData;
    gimmickSheet.size = B_INFO_DETAIL_GIMMICK_GFX_SIZE;
    gimmickSheet.tag = gimmickTileTag;
    LoadSpriteSheet(&gimmickSheet);

    u32 x = card->x + (B_INFO_DETAIL_GIMMICK_W / 2) + 5;
    u32 y = iconCenterY - (B_INFO_DETAIL_GIMMICK_H / 2) - 3;
    card->gimmickSpriteId = CreateSprite(&gimmickTemplate, x, y, 0);

    if (card->gimmickSpriteId != SPRITE_NONE)
        gSprites[card->gimmickSpriteId].oam.priority = 0;
}

static void CreateMonAndStatusIcon(struct BattleInfoCard *card, enum Species species, u32 personality, u32 contentYOffset)
{
    u32 iconCenterX = card->x + (B_INFO_CARD_W / 2);
    u32 iconCenterY = card->y + 28 + contentYOffset;

    card->monIconSpriteId = CreateMonIcon(species, SpriteCB_MonIcon, iconCenterX, iconCenterY, 0, personality);
    gSprites[card->monIconSpriteId].oam.priority = 0;

    u32 ailment = GetAilmentFromBattler(card->battler);
    if (ailment != AILMENT_NONE && ailment != AILMENT_PKRS)
    {
        u32 statusX = iconCenterX + 13;
        u32 statusY = iconCenterY + 14;

        card->statusSpriteId = CreateSprite(&gSpriteTemplate_StatusIcons, statusX, statusY, 0);
        StartSpriteAnim(&gSprites[card->statusSpriteId], ailment - 1);
        gSprites[card->statusSpriteId].oam.priority = 0;
    }
}

static void CreateHpBar(struct BattleInfoCard *card, u32 contentYOffset)
{
    card->hpBarSpriteId = CreateHpBarSprite(B_INFO_HP_BAR_TILE_TAG_BASE + card->battler, card->x - 16, card->y + 46 + contentYOffset);
    CreateHpBarEndcaps(&card->hpBarLeftEndcapSpriteId, &card->hpBarRightEndcapSpriteId);
    DrawHpBarSprite(card);
}

static void Overview_SetBgTile(s32 x, u32 y, u32 tileNum, u32 attrs)
{
    sData->bg1Tilemap[y * B_INFO_TILEMAP_WIDTH + x] = tileNum | attrs;
}

static void LoadBackdropAssets(void)
{
    LoadBgTiles(B_INFO_BACKDROP_BG, sBattleInfoMenuBgTiles, sizeof(sBattleInfoMenuBgTiles), 0);
    LoadPalette(sBattleInfoMenuBgPalette, BG_PLTT_ID(0), sizeof(sBattleInfoMenuBgPalette));
}

static void BackdropLoadBaseTilemap(void)
{
    u32 mode = B_INFO_TILEMAP_WIDTH * B_INFO_TILEMAP_HEIGHT * sizeof(u16);
    CpuCopy16(sBattleInfoMenuDetailsBaseTilemap, sData->bg1Tilemap, mode);
    CopyBgTilemapBufferToVram(B_INFO_BACKDROP_BG);
}

static u32 GetCenterRow(void)
{
    u32 screenWidthTiles = DISPLAY_WIDTH / 8;
    u32 totalWidthTiles = B_INFO_NUM_SINGLE_BATTLE_MONS * B_INFO_CARD_TILE_W;

    s32 startXTile = (screenWidthTiles - totalWidthTiles) / 2;
    startXTile = max(startXTile, B_INFO_SAFE_LEFT_TILE);

    if (startXTile + totalWidthTiles - 1 > B_INFO_SAFE_RIGHT_TILE)
        startXTile = B_INFO_SAFE_RIGHT_TILE - totalWidthTiles + 1;
    startXTile = max(startXTile, B_INFO_SAFE_LEFT_TILE);

    u8 outXs[B_INFO_NUM_SINGLE_BATTLE_MONS];
    for (u32 i = 0; i < B_INFO_NUM_SINGLE_BATTLE_MONS; i++)
        outXs[i] = (startXTile + i * B_INFO_CARD_TILE_W) * 8;

    u32 outRowLeft = outXs[0];
    u32 outRowRight = outXs[B_INFO_NUM_SINGLE_BATTLE_MONS - 1] + B_INFO_CARD_W;

    return (outRowLeft + outRowRight) / 2;
}

static u32 GetSideCenterRow(enum BattleSide side)
{
    s32 minX = -1;
    s32 maxX = -1;

    for (u32 i = 0; i < GetCardCount(); i++)
    {
        struct BattleInfoCard *card = &sData->cards[i];
        if (GetBattlerSide(card->battler) != side)
            continue;

        if (minX < 0 || card->x < minX)
            minX = card->x;
        if ((card->x + B_INFO_CARD_W) > maxX)
            maxX = card->x + B_INFO_CARD_W;
    }

    if (minX < 0)
        return GetCenterRow();

    return (minX + maxX) / 2;
}

static void Overview_ComputeTrainerNameBoxLayout(u32 labelWidth, u32 centerRow, u32 *outTextLenTiles, u32 *outHeaderX, u32 *outHeaderWidth)
{
    u32 textLenTiles = MakeEven(max(PixelsToTiles(labelWidth), 1));

    s32 headerWidth = textLenTiles + 2;
    s32 headerX = (centerRow - ((headerWidth * 8) / 2)) / 8;
    headerX = max(headerX, B_INFO_SAFE_LEFT_TILE);
    if (headerX + headerWidth - 1 > B_INFO_SAFE_RIGHT_TILE)
        headerX = B_INFO_SAFE_RIGHT_TILE - headerWidth + 1;

    if (outTextLenTiles != NULL)
        *outTextLenTiles = textLenTiles;
    *outHeaderX = headerX;
    *outHeaderWidth = headerWidth;
}

static u32 GetCardTile(enum BattleSide side, bool32 isActive, u32 role)
{
    if (side == B_SIDE_OPPONENT)
    {
        if (isActive)
            return B_INFO_BG_TILE_CARD_OPPONENT_BASE_ACTIVE + role;
        return B_INFO_BG_TILE_CARD_OPPONENT_BASE_INACTIVE + role;
    }
    else
    {
        if (isActive)
            return B_INFO_BG_TILE_CARD_PLAYER_BASE_ACTIVE + role;
        return B_INFO_BG_TILE_CARD_PLAYER_BASE_INACTIVE + role;
    }
}

static void Overview_DrawStatusCard(u32 x, u32 y, enum BattlerId battler, bool32 isActive)
{
    enum BattleSide side = GetBattlerSide(battler);
    u32 topLeftTile    = GetCardTile(side, isActive, B_INFO_CARD_ROLE_TOP_LEFT);
    u32 topEdgeTile    = GetCardTile(side, isActive, B_INFO_CARD_ROLE_TOP_EDGE);
    u32 topRightTile    = GetCardTile(side, isActive, B_INFO_CARD_ROLE_TOP_RIGHT);
    u32 sideLeftTile   = GetCardTile(side, isActive, B_INFO_CARD_ROLE_SIDE_LEFT);
    u32 fillTile       = GetCardTile(side, isActive, B_INFO_CARD_ROLE_INTERIOR);
    u32 sideRightTile   = GetCardTile(side, isActive, B_INFO_CARD_ROLE_SIDE_RIGHT);
    u32 bottomLeftTile = GetCardTile(side, isActive, B_INFO_CARD_ROLE_BOTTOM_LEFT);
    u32 bottomEdgeTile = GetCardTile(side, isActive, B_INFO_CARD_ROLE_BOTTOM_EDGE);
    u32 bottomRightTile = GetCardTile(side, isActive, B_INFO_CARD_ROLE_BOTTOM_RIGHT);

    u32 width = B_INFO_CARD_TILE_W;
    u32 height = B_INFO_CARD_TILE_H;
    u32 topAttrs = 0;
    u32 bottomAttrs = 0;

    DrawHeaderBoxRow(topLeftTile, topEdgeTile, topRightTile, topAttrs, x, y, width);
    for (u32 yi = y + 1; yi < y + height - 1; yi++)
        DrawHeaderBoxRow(sideLeftTile, fillTile, sideRightTile, 0, x, yi, width);
    DrawHeaderBoxRow(bottomLeftTile, bottomEdgeTile, bottomRightTile, bottomAttrs, x, y + height - 1, width);
}

static void Overview_DrawHeaderBoxWidth(s32 x, u32 y, u32 width, enum BattleSide side)
{
    if (max(0, x) + width > B_INFO_TILEMAP_WIDTH)
        x = B_INFO_TILEMAP_WIDTH - width;

    if (side == B_SIDE_OPPONENT)
    {
        DrawHeaderBoxRow(B_INFO_BG_TILE_HEADER_OPPONENT_TOP_LEFT, B_INFO_BG_TILE_HEADER_OPPONENT_TOP_EDGE, B_INFO_BG_TILE_HEADER_OPPONENT_TOP_RIGHT, 0, x, y, width);
        DrawHeaderBoxRow(B_INFO_BG_TILE_HEADER_OPPONENT_SIDE_LEFT, B_INFO_BG_TILE_HEADER_OPPONENT_FILL, B_INFO_BG_TILE_HEADER_OPPONENT_SIDE_RIGHT, 0, x, y + 1, width);
        DrawHeaderBoxRow(B_INFO_BG_TILE_HEADER_OPPONENT_BOTTOM_LEFT, B_INFO_BG_TILE_HEADER_OPPONENT_BOTTOM_EDGE, B_INFO_BG_TILE_HEADER_OPPONENT_BOTTOM_RIGHT, 0, x, y + 2, width);
    }
    else
    {
        DrawHeaderBoxRow(B_INFO_BG_TILE_HEADER_PLAYER_TOP_LEFT, B_INFO_BG_TILE_HEADER_PLAYER_TOP_EDGE, B_INFO_BG_TILE_HEADER_PLAYER_TOP_RIGHT, 0, x, y, width);
        DrawHeaderBoxRow(B_INFO_BG_TILE_HEADER_PLAYER_SIDE_LEFT, B_INFO_BG_TILE_HEADER_PLAYER_FILL, B_INFO_BG_TILE_HEADER_PLAYER_SIDE_RIGHT, 0, x, y + 1, width);
        DrawHeaderBoxRow(B_INFO_BG_TILE_HEADER_PLAYER_BOTTOM_LEFT, B_INFO_BG_TILE_HEADER_PLAYER_BOTTOM_EDGE, B_INFO_BG_TILE_HEADER_PLAYER_BOTTOM_RIGHT, 0, x, y + 2, width);
    }
}

static void DrawHeaderBoxRow(u32 cornerLeftTile, u32 fillTile, u32 cornerRightTile, u32 baseAttrs, s32 x, u32 y, u32 width)
{
    Overview_SetBgTile(x, y, cornerLeftTile, baseAttrs);
    Overview_SetBgTile(x + width - 1, y, cornerRightTile, baseAttrs);
    for (u32 xi = x + 1; xi < x + width - 1; xi++)
        Overview_SetBgTile(xi, y, fillTile, baseAttrs);
}

static void Overview_DrawCardBackground(const struct BattleInfoCard *card, bool32 isActive)
{
    u32 cardTileX = card->x / 8;
    u32 cardTileY = card->y / 8;
    Overview_FillBgRect(
        cardTileX,
        cardTileY,
        B_INFO_CARD_TILE_W,
        B_INFO_CARD_TILE_H,
        B_INFO_BG_TILE_FILL,
        0
    );
    Overview_DrawStatusCard(cardTileX, cardTileY, card->battler, isActive);
}

static void Overview_DrawBackground(void)
{
    CpuCopy16(sBattleInfoMenuOverviewBaseTilemap, sData->bg1Tilemap,
              B_INFO_TILEMAP_WIDTH * B_INFO_TILEMAP_HEIGHT * sizeof(u16));

    struct TileCoords {
        u32 top;
        u32 height;
    } tileCoords[] = {
        { B_INFO_ROW_Y_ENEMY / 8, B_INFO_CARD_TILE_H },
        { B_INFO_ROW_Y_PLAYER / 8, B_INFO_CARD_TILE_H },
        { 0, B_INFO_LABEL_TILE_H },
        { B_INFO_LABEL_BOTTOM_TILE_TOP, B_INFO_LABEL_TILE_H },
    };

    for (u32 i = 0; i < ARRAY_COUNT(tileCoords); i++)
    {
        Overview_FillBgRect(
            B_INFO_SAFE_LEFT_TILE,
            tileCoords[i].top,
            B_INFO_SAFE_RIGHT_TILE - B_INFO_SAFE_LEFT_TILE + 1,
            tileCoords[i].height,
            B_INFO_BG_TILE_FILL, 0
        );
    }

    for (u32 i = 0; i < GetCardCount(); i++)
        Overview_DrawCardBackground(&sData->cards[i], i == sData->selectedCard);

    Overview_DrawNameBoxes();
    CopyBgTilemapBufferToVram(B_INFO_BACKDROP_BG);
}

static void Overview_DrawTrainerNameBox(enum BattleSide side)
{
    u32 labelWidth = GetStringWidth(FONT_SMALL, GetSideTrainerName(side), 0);
    u32 top = (side == B_SIDE_PLAYER) ? B_INFO_LABEL_BOTTOM_TILE_TOP : 0;
    Overview_DrawTrainerNameBoxHelper(labelWidth, top, GetSideCenterRow(side), side);
}

static const u8 *GetTrainerNameForBattler(enum BattlerId battler)
{
    if (HasAnyBattleFlags(BATTLE_TYPE_LINK))
    {
        return gLinkPlayers[GetBattlerMultiplayerId(battler)].name;
    }

    if (IsOnPlayerSide(battler))
    {
        if (GetBattlerPosition(battler) == B_POSITION_PLAYER_RIGHT && (HasAnyBattleFlags(BATTLE_TYPE_INGAME_PARTNER)))
        {
            static u8 trainerName[TRAINER_NAME_LENGTH + 1];
            GetInGamePartnerName(trainerName, gPartnerTrainerId);
            return trainerName;
        }

        return gSaveBlock2Ptr->playerName;
    }

    u32 trainerId = (GetBattlerPosition(battler) == B_POSITION_OPPONENT_RIGHT && GetOpponentTrainerCount() >= 2)
                   ? TRAINER_BATTLE_PARAM.opponentB
                   : TRAINER_BATTLE_PARAM.opponentA;

    return GetTrainerNameFromId(trainerId);
}

#if TESTING
const u8 *SampleBattleInfoTrainerName(enum BattlerId battler)
{
    return GetTrainerNameForBattler(battler);
}
#endif

static void Overview_DrawMultiTrainerNameBoxes(enum BattleSide side)
{
    for (u32 i = 0; i < GetCardCount(); i++)
    {
        struct BattleInfoCard *card = &sData->cards[i];
        if (GetBattlerSide(card->battler) != side)
            continue;
        const u8 *label = GetTrainerNameForBattler(card->battler);
        u32 top = (side == B_SIDE_PLAYER) ? B_INFO_LABEL_BOTTOM_TILE_TOP : 0;
        Overview_DrawHeaderBoxAtCard(card, top, label);
    }
}

static void Overview_ComputeHeaderBoxAtCard(u32 cardX, const u8 *label, u32 *outHeaderX, u32 *outWidth)
{
    u32 labelWidth = GetStringWidth(FONT_SMALL, label, 0);
    u32 textLenTiles = MakeEven(max(PixelsToTiles(labelWidth), 1));

    s32 minTile = cardX / 8;
    s32 maxTile = minTile + B_INFO_CARD_TILE_W - 1;
    u32 boxWidth = min(B_INFO_TILEMAP_WIDTH, textLenTiles + 2);
    if (boxWidth > (u32)(maxTile - minTile + 1))
        boxWidth = maxTile - minTile + 1;

    s32 boxCenterPx = cardX + B_INFO_CARD_W / 2;
    s32 boxLeftPx = boxCenterPx - ((s32)boxWidth * 8) / 2;
    s32 headerX = boxLeftPx / 8;
    headerX = max(headerX, minTile);
    if (headerX + (s32)boxWidth - 1 > maxTile)
        headerX = maxTile - boxWidth + 1;
    headerX = max(headerX, minTile);

    *outHeaderX = headerX;
    *outWidth = boxWidth;
}

static void Overview_DrawHeaderBoxAtCard(const struct BattleInfoCard *card, u32 top, const u8 *label)
{
    u32 headerX = 0;
    u32 boxWidth = 0;
    enum BattleSide side = GetBattlerSide(card->battler);
    Overview_ComputeHeaderBoxAtCard(card->x, label, &headerX, &boxWidth);
    Overview_DrawHeaderBoxWidth(headerX, top, boxWidth, side);
}

static void Overview_DrawTrainerNameBoxHelper(u32 labelWidth, u32 top, u32 centerRow, enum BattleSide side)
{
    u32 textLenTiles = 0;
    u32 headerX = 0;
    u32 headerWidth = 0;

    Overview_ComputeTrainerNameBoxLayout(labelWidth, centerRow, &textLenTiles, &headerX, &headerWidth);
    Overview_DrawHeaderBoxWidth(headerX, top, min(B_INFO_TILEMAP_WIDTH, MakeEven(textLenTiles) + 2), side);
}

static void Overview_FillBgRect(u32 x, u32 y, u32 width, u32 height, u32 tileNum, u32 attrs)
{
    for (u32 yi = y; yi < y + height; yi++)
    {
        for (u32 xi = x; xi < x + width; xi++)
            Overview_SetBgTile(xi, yi, tileNum, attrs);
    }
}

static bool32 ShouldShowTrainerNames(void)
{
    switch (B_INFO_SHOW_TRAINER_NAMES)
    {
    case B_INFO_SHOW_TRAINER_NAMES_BLANK:  return FALSE;
    case B_INFO_SHOW_TRAINER_NAMES_LINK:   return HasAnyBattleFlags(BATTLE_TYPE_LINK);
    case B_INFO_SHOW_TRAINER_NAMES_ALWAYS: return TRUE;
    }

    return FALSE;
}

static void Overview_DrawNameBoxes(void)
{
    if (!ShouldShowTrainerNames())
        return;

    if (GetOpponentTrainerCount() != 0) // not trainer battle
    {
        if (GetOpponentTrainerCount() >= 2)
            Overview_DrawMultiTrainerNameBoxes(B_SIDE_OPPONENT);
        else
            Overview_DrawTrainerNameBox(B_SIDE_OPPONENT);
    }

    if (HasPartnerTrainer(B_BATTLER_0))
        Overview_DrawMultiTrainerNameBoxes(B_SIDE_PLAYER);
    else
        Overview_DrawTrainerNameBox(B_SIDE_PLAYER);
}

static void Overview_DrawLabels(void)
{
    for (u32 window = WIN_LABEL_TOP; window <= WIN_LABEL_BOTTOM; window++)
    {
        enum BattleSide side = window == WIN_LABEL_TOP ? B_SIDE_OPPONENT : B_SIDE_PLAYER;
        const u8 *left = NULL;
        const u8 *right = NULL;
        if (ShouldShowTrainerNames() && (side == B_SIDE_PLAYER || GetOpponentTrainerCount() != 0))
        {
            if (IsDoubleBattle() && (side == B_SIDE_PLAYER ? HasPartnerTrainer(B_BATTLER_0) : GetOpponentTrainerCount() >= 2))
            {
                u32 slot = side == B_SIDE_PLAYER ? GetCardCount() / 2 : 0;
                left = GetTrainerNameForBattler(sData->cards[slot].battler);
                right = GetTrainerNameForBattler(sData->cards[slot + 1].battler);
            }
            else
                left = GetSideTrainerName(side);
        }

        DrawBattleInfoLabelStrip(window, left, right);
        Overview_FlushLabelWindow(window);
    }
}

void DrawBattleInfoLabelStrip(u32 window, const u8 *left, const u8 *right)
{
    FillWindowPixelBuffer(window, PIXEL_FILL(B_INFO_TEXT_COLOR_TRANSPARENT));
    if (left != NULL)
    {
        u8 xs[MAX_BATTLERS_COUNT];
        Overview_ComputeRowLayout(xs);
        for (u32 i = 0; i < (right ? 2 : 1); i++)
        {
            const u8 *label = i ? right : left;
            u32 width = GetStringWidth(FONT_SMALL, label, 0);
            u32 x, tiles;
            if (right)
                Overview_ComputeHeaderBoxAtCard(xs[i], label, &x, &tiles);
            else
                Overview_ComputeTrainerNameBoxLayout(width, xs[0] + GetCardCount() * B_INFO_CARD_W / 4, NULL, &x, &tiles);
            Overview_DrawTrainerLabelText(window, label, x * 8 + (tiles * 8 - width) / 2);
        }
    }
    if (window == WIN_LABEL_TOP)
        DrawBattleInfoTrickRoom();
    else
        DrawBattleInfoResources();
}

static void Overview_DrawTrainerLabelText(u32 windowId, const u8 *label, s32 labelX)
{
    u32 labelHeight = GetFontAttribute(FONT_SMALL, FONTATTR_MAX_LETTER_HEIGHT);
    if (labelHeight == 0 || labelHeight > B_INFO_LABEL_H)
        labelHeight = 8;

    s32 labelY = (B_INFO_LABEL_H - labelHeight) / 2;
    labelY -= 2;
    labelY = max(labelY, 0);

    struct PrintText text = {
        .windowId = windowId,
        .font = FONT_SMALL,
        .color = sTextColor_BattleInfo_Default,
        .speed = TEXT_SKIP_DRAW,
        .top = labelY,
    };

    text.left = labelX;
    text.string = label;
    PrintTextOnWindow(&text);
}

static void Overview_FlushLabelWindow(u32 windowId)
{
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static const u8 *GetSideTrainerName(enum BattleSide side)
{
    if (side == B_SIDE_PLAYER)
        return gSaveBlock2Ptr->playerName;
    return GetTrainerNameFromId(TRAINER_BATTLE_PARAM.opponentA);
}

static u32 GetOpponentTrainerCount(void)
{
    if (!IsTrainerBattle())
        return 0;

    if (HasAnyBattleFlags(BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_MULTI) && !IsMultiVsOneOpponentBattle())
        return 2;

    return 1;
}

static void DestroyOverviewCardSprites(struct BattleInfoCard *card)
{
    DestroyHpBarEndcaps(&card->hpBarLeftEndcapSpriteId, &card->hpBarRightEndcapSpriteId);
    DestroySpriteById(&card->statusSpriteId);
    DestroySpriteById(&card->updateSpriteId);

    if (card->monIconSpriteId != SPRITE_NONE)
    {
        FreeAndDestroyMonIconSprite(&gSprites[card->monIconSpriteId]);
        card->monIconSpriteId = SPRITE_NONE;
    }

    if (card->gimmickSpriteId != SPRITE_NONE)
    {
        // The card owns its tiles. The indicator palette is shared with
        // the detail page, and the creation template was stack-local.
        DestroySpriteById(&card->gimmickSpriteId);
        FreeSpriteTilesByTag(B_INFO_OVERVIEW_GIMMICK_TILE_TAG_BASE + card->battler);
    }

    if (card->hpBarSpriteId != SPRITE_NONE)
    {
        DestroySpriteAndFreeResources(&gSprites[card->hpBarSpriteId]);
        card->hpBarSpriteId = SPRITE_NONE;
    }
}

static void BattleInfoDestroy(void)
{
    DestroySpriteById(&sData->cursorSpriteId);
    Detail_DestroyWindows();
    Detail_DestroyHpBar();
    Detail_DestroyStatusIcon();
    Detail_DestroyTeraTypeIndicator();
    Detail_DestroyGimmickIndicator();
    Detail_DestroyTypeIcons();
    Detail_DestroyStatPips();
    DestroySpriteById(&sData->effectsScrollbarSpriteId);
    Detail_DestroyIconSprite();

    for (u32 i = 0; i < GetCardCount(); i++)
        DestroyOverviewCardSprites(&sData->cards[i]);

    RemoveWindow(WIN_LABEL_TOP);
    RemoveWindow(WIN_LABEL_BOTTOM);
    RemoveWindow(WIN_ROW_ENEMY);
    RemoveWindow(WIN_ROW_PLAYER);

    FreeSpritePaletteByTag(B_INFO_HP_BAR_PAL_TAG);
    FreeSpritePaletteByTag(B_INFO_HP_BAR_ENDCAP_PAL_TAG);
    FreeSpriteTilesByTag(B_INFO_HP_BAR_ENDCAP_LEFT_TILE_TAG);
    FreeSpriteTilesByTag(B_INFO_HP_BAR_ENDCAP_RIGHT_TILE_TAG);
    FreeSpriteTilesByTag(B_INFO_UPDATE_ICON_TILE_TAG);
    FreeSpriteTilesByTag(B_INFO_CURSOR_TILE_TAG);
    FreeSpriteTilesByTag(B_INFO_DETAIL_EFFECTS_SCROLLBAR_TILE_TAG);
    FreeSpritePaletteByTag(gSpriteTemplate_MoveTypes.paletteTag);
    FreeSpritePaletteByTag(B_INFO_MOVE_TYPES_PAL_TAG_1);
    FreeSpritePaletteByTag(B_INFO_MOVE_TYPES_PAL_TAG_2);
    FreeSpriteTilesByTag(TAG_STATUS_ICONS);
    FreeSpritePaletteByTag(TAG_STATUS_ICONS);
    FreeMonIconPalettes();

    FREE_AND_SET_NULL(sData);
}

static u32 CreateHpBarSprite(u32 tileTag, u32 x, u32 y)
{
    struct SpriteSheet sheet = {
        sBattleInfoHpBarTiles, sizeof(sBattleInfoHpBarTiles), tileTag
    };

    struct SpriteTemplate template = sSpriteTemplate_BattleInfoHpBar;
    u32 spriteId;

    LoadSpriteSheet(&sheet);
    template.tileTag = tileTag;
    spriteId = CreateSprite(&template, x, y, 0);

    if (spriteId != SPRITE_NONE)
    {
        SetSubspriteTables(&gSprites[spriteId], sBattleInfoHpBarSubspriteTable);
        gSprites[spriteId].subspriteMode = SUBSPRITES_IGNORE_PRIORITY;
        gSprites[spriteId].invisible = TRUE;
        gSprites[spriteId].oam.priority = 0;
    }

    return spriteId;
}

static void DestroyHpBarEndcaps(u8 *leftEndcapSpriteId, u8 *rightEndcapSpriteId)
{
    DestroySpriteById(leftEndcapSpriteId);
    DestroySpriteById(rightEndcapSpriteId);
}

static void CreateHpBarEndcaps(u8 *leftEndcapSpriteId, u8 *rightEndcapSpriteId)
{
    DestroyHpBarEndcaps(leftEndcapSpriteId, rightEndcapSpriteId);
    CreateEndCapSprite(&sSpriteTemplate_BattleInfoHpBarLeftEndcap, leftEndcapSpriteId);
    CreateEndCapSprite(&sSpriteTemplate_BattleInfoHpBarRightEndcap, rightEndcapSpriteId);
}

static void CreateEndCapSprite(const struct SpriteTemplate *template, u8 *endcapSpriteId)
{
    *endcapSpriteId = CreateSprite(template, 0, 0, 0);
    if (*endcapSpriteId == SPRITE_NONE)
        return;
    gSprites[*endcapSpriteId].oam.priority = 0;
    gSprites[*endcapSpriteId].invisible = TRUE;
}

static void UpdateHpBarEndcaps(u32 leftEndCapSpriteId, u32 rightEndCapSpriteId, u32 barCenterX, u32 barY, u32 segmentCount)
{
    u32 leftEdge = barCenterX - 32;
    UpdateEndcapsSprites(leftEndCapSpriteId, leftEdge, barY);

    u32 rightEndcapStart = leftEdge + 8 + (segmentCount * 8);
    UpdateEndcapsSprites(rightEndCapSpriteId, rightEndcapStart, barY);
}

static void UpdateEndcapsSprites(u32 endcapSpriteId, u32 x, u32 y)
{
    if (endcapSpriteId == SPRITE_NONE)
        return;
    gSprites[endcapSpriteId].x = x + 20;
    gSprites[endcapSpriteId].y = y + 4;
    gSprites[endcapSpriteId].invisible = FALSE;
}

static void UpdateHpBarTilesWithWidth(u32 spriteId, u32 hp, u32 maxHp, u32 totalPixels, u32 segmentCount)
{
    u32 array[B_INFO_HP_BAR_SEGMENTS];
    u32 filledPixels = GetScaledHPFraction(hp, maxHp, totalPixels);
    u32 barElementId = GetBarGfxId(hp, maxHp);

    for (u32 i = 0; i < B_INFO_HP_BAR_SEGMENTS; i++)
        array[i] = 0;

    if (filledPixels == 0 && hp > 0)
        filledPixels = 1;

    for (u32 i = 0; i < segmentCount; i++)
    {
        if (filledPixels >= 8)
        {
            array[i] = 8;
            filledPixels -= 8;
        }
        else
        {
            array[i] = filledPixels;
            filledPixels = 0;
        }
    }

    u32 tileNum = gSprites[spriteId].oam.tileNum;
    for (u32 segment = 0; segment < B_INFO_HP_BAR_SEGMENTS; segment++)
    {
        void *dst = (void *)(OBJ_VRAM0 + (tileNum + 1 + segment) * TILE_SIZE_4BPP);

        if (segment >= segmentCount)
            CpuFill16(0, dst, TILE_SIZE_4BPP);
        else
            CpuCopy32(&gHealthboxElementsGfxTable[barElementId][array[segment] * TILE_SIZE_4BPP], dst, TILE_SIZE_4BPP);
    }
}

static void UpdateHpBarTiles(u32 spriteId, u32 hp, u32 maxHp)
{
    UpdateHpBarTilesWithWidth(spriteId, hp, maxHp, B_INFO_HEALTHBAR_PIXELS, B_INFO_HP_BAR_SEGMENTS);
}

static void DrawHpBarSprite(struct BattleInfoCard *card)
{
    struct Sprite *sprite;
    u32 hp = gBattleMons[card->battler].hp;
    u32 maxHp = gBattleMons[card->battler].maxHP;

    sprite = &gSprites[card->hpBarSpriteId];
    sprite->x = card->x + (B_INFO_CARD_W / 2) - 16;
    sprite->y = card->y + 44;

    UpdateHpBarTiles(card->hpBarSpriteId, hp, maxHp);
    UpdateHpBarEndcaps(
        card->hpBarLeftEndcapSpriteId,
        card->hpBarRightEndcapSpriteId,
        sprite->x, sprite->y, B_INFO_HP_BAR_SEGMENTS
    );
    sprite->invisible = FALSE;
}

static u32 GetBarGfxId(u32 hp, u32 maxHp)
{
    switch (GetHPBarLevel(hp, maxHp))
    {
    case HP_BAR_GREEN:
    case HP_BAR_FULL:
        return HEALTHBOX_GFX_HP_BAR_GREEN;
    case HP_BAR_YELLOW:
        return HEALTHBOX_GFX_HP_BAR_YELLOW;
    case HP_BAR_RED:
    default:
        return HEALTHBOX_GFX_HP_BAR_RED;
    }

    return HEALTHBOX_GFX_HP_BAR_RED;
}

static u32 GetAilmentFromBattler(enum BattlerId battler)
{
    if (!IsBattlerAlive(battler))
        return AILMENT_FNT;
    return GetAilmentFromStatus(gBattleMons[battler].status1);
}

static void Overview_GetCursorPos(const struct BattleInfoCard *card, s16 *outX, s16 *outY)
{
    *outX = card->x + 2;
    *outY = card->y + (B_INFO_CARD_H / 2) + 2;
}

static void Overview_InitCursor(void)
{
    s16 cursorX;
    s16 cursorY;

    DestroySpriteById(&sData->cursorSpriteId);

    Overview_GetCursorPos(&sData->cards[sData->selectedCard], &cursorX, &cursorY);
    sData->cursorSpriteId = CreateSprite(&sSpriteTemplate_BattleInfoCursor, cursorX, cursorY, 0);
    if (sData->cursorSpriteId != SPRITE_NONE)
        gSprites[sData->cursorSpriteId].oam.priority = 0;
}

static void Overview_UpdateCursorPos(void)
{
    struct BattleInfoCard *card;
    card = &sData->cards[sData->selectedCard];
    Overview_GetCursorPos(card, &gSprites[sData->cursorSpriteId].x, &gSprites[sData->cursorSpriteId].y);
}

static void Task_BattleMenuStatus_HandleInput(u8 taskId)
{
    if (sData->page == B_INFO_PAGE_OVERVIEW)
        Overview_HandleInput(taskId);
    else
        Detail_HandleInput(taskId);
}

static void Overview_HandleInput(u8 taskId)
{
    if (JOY_NEW(DPAD_LEFT))
    {
        Overview_TryMoveCursor(B_INFO_CURSOR_LEFT);
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        Overview_TryMoveCursor(B_INFO_CURSOR_RIGHT);
    }
    else if (JOY_NEW(DPAD_UP))
    {
        Overview_TryMoveCursor(B_INFO_CURSOR_UP);
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        Overview_TryMoveCursor(B_INFO_CURSOR_DOWN);
    }
    else if (JOY_NEW(A_BUTTON) && CanViewCard(GetSelectedBattler()))
    {
        PlaySE(SE_SELECT);
        sData->menuState = B_INFO_STATE_CLEAR_PAGE;
        sData->page = B_INFO_PAGE_DETAIL;
        gTasks[taskId].func = Task_BattleInfoLoadPage;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        sData->menuState = B_INFO_STATE_EXIT;
        gTasks[taskId].func = Task_BattleInfoLoadPage;
    }
}

static void Detail_HandleInput(u8 taskId)
{
    s32 scrollDir = 0;

    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        sData->menuState = B_INFO_STATE_CLEAR_PAGE;
        sData->page = B_INFO_PAGE_OVERVIEW;
        gTasks[taskId].func = Task_BattleInfoLoadPage;
    }
    else if (JOY_NEW(L_BUTTON))
    {
        PlaySE(SE_SELECT);
        Detail_CycleBattler(-1);
    }
    else if (JOY_NEW(R_BUTTON))
    {
        PlaySE(SE_SELECT);
        Detail_CycleBattler(1);
    }
    else
    {
        if (JOY_REPEAT(DPAD_UP))
            scrollDir = -1;
        else if (JOY_REPEAT(DPAD_DOWN))
            scrollDir = 1;

        if (scrollDir != 0 && Detail_TryMoveEffectCursor(scrollDir))
        {
            PlaySE(SE_SELECT);
            Detail_RefreshEffectsSection();
        }
    }
}

static void Overview_TryMoveCursor(u32 direction)
{
    u32 currSelectedCard = sData->selectedCard;

    switch (direction)
    {
    case B_INFO_CURSOR_LEFT:
    case B_INFO_CURSOR_RIGHT:
        if (IsDoubleBattle())
        {
            PlaySE(SE_SELECT);
            sData->selectedCard ^= 1;
        }
        break;
    case B_INFO_CURSOR_UP:
    case B_INFO_CURSOR_DOWN:
        PlaySE(SE_SELECT);
        if (IsDoubleBattle())
            sData->selectedCard ^= 2;
        else
            sData->selectedCard ^= 1;
        break;
    }

    Overview_UpdateCardSelectionHighlight(currSelectedCard);
    Overview_UpdateCursorPos();
}

static void Overview_UpdateCardSelectionHighlight(u32 oldSelectedIndex)
{
    Overview_UpdateOldSelectedCard(oldSelectedIndex);
    Overview_UpdateNewSelectedCard();
    CopyBgTilemapBufferToVram(B_INFO_BACKDROP_BG);
}

static void Overview_UpdateOldSelectedCard(u32 oldSelectedIndex)
{
    Overview_DrawCardBackground(&sData->cards[oldSelectedIndex], FALSE);
}

static void Overview_UpdateNewSelectedCard(void)
{
    Overview_DrawCardBackground(&sData->cards[sData->selectedCard], TRUE);
}

static u32 GetCardCount(void)
{
    return gBattlersCount;
}

static bool32 CanViewCard(enum BattlerId battler)
{
    return IsBattlerAlive(battler);
}

static enum BattlerId GetSelectedBattler(void)
{
    return sData->cards[sData->selectedCard].battler;
}

static enum BattlerId GetBattlerFromSlot(u32 slot)
{
    if (IsDoubleBattle())
    {
        switch (slot)
        {
        case 0: return B_BATTLER_3;
        case 1: return B_BATTLER_1;
        case 2: return B_BATTLER_0;
        case 3: return B_BATTLER_2;
        }
    }
    else
    {
        switch (slot)
        {
        case 0: return B_BATTLER_1;
        case 1: return B_BATTLER_0;
        }
    }

    return B_BATTLER_1;
}

static void PrintTextOnWindow(struct PrintText *text)
{
    AddTextPrinterParameterized4(
        text->windowId,
        text->font,
        text->left,
        text->top,
        text->letterSpacing,
        text->lineSpacing,
        text->color,
        text->speed,
        text->string
    );
}

static u32 MakeEven(u32 value)
{
    if (value % 2 != 0)
        value++;
    return value;
}

static u32 PixelsToTiles(u32 width)
{
    return (width + TILE_WIDTH - 1) / TILE_WIDTH;
}

#if TESTING
// Exercise the menu's sprite, indicator and effect selectors with a temporary
// header window. No callbacks, battle teardown or user input are simulated.
struct BattleInfoTypeSample SampleBattleInfoTypes(enum BattlerId battler)
{
    struct BattleInfoTypeSample result = {0};
    if (sData != NULL || battler >= gBattlersCount || !IsBattlerAlive(battler))
        return result;
    struct Window saved = gWindows[WIN_ROW_ENEMY];
    sData = AllocZeroed(sizeof(*sData));
    BattleInfoResetSpriteIds();
    sData->windowIds[WIN_DETAIL_HEADER] = WIN_ROW_ENEMY;
    gWindows[WIN_ROW_ENEMY] = (struct Window){
        .window = sBattleInfoDetailWindowTemplates[WIN_DETAIL_HEADER],
        .tileData = AllocZeroed(B_INFO_DETAIL_HEADER_WIN_W * B_INFO_DETAIL_HEADER_WIN_H * 32),
    };
    Overview_InitCardValues();
    for (u32 b = 0; b < gBattlersCount; b++)
        sData->typing[b] = CaptureBattleInfoTyping(b);
    for (u32 slot = 0; slot < GetCardCount(); slot++)
        if (sData->cards[slot].battler == battler)
            sData->selectedCard = slot;
    // Prime the same window and sprite slots from a neighbour, then cycle back.
    Detail_PreviousBattler();
    Detail_ResetWithTransparentTextColor(WIN_ROW_ENEMY);
    Detail_RefreshTypeIcons();
    Detail_NextBattler();
    Detail_ResetWithTransparentTextColor(WIN_ROW_ENEMY);
    Detail_RefreshTypeIcons();
    for (u32 slot = 0; slot < 2; slot++)
    {
        u8 id = sData->typeIconSpriteIds[slot];
        if (id != SPRITE_NONE)
            result.icons[slot] = gSprites[id].animNum;
    }
    TryAddActiveThirdType(battler, GetBattlerSide(battler));
    if (sData->activeEffectsCount)
        result.added = sData->activeEffects[0].label;
    u32 tag;
    const u8 *gfx = GetGimmickIndicatorData(battler, &tag);
    if (gfx != NULL && tag == TAG_TERA_INDICATOR_PAL)
    {
        struct BattleInfoCard *card = &sData->cards[sData->selectedCard];
        CreateGimmickIndicator(card, 32);
        u8 id = card->gimmickSpriteId;
        u8 palette = IndexOfSpritePaletteTag(tag);
        bool32 loaded = id != SPRITE_NONE && gSprites[id].oam.paletteNum == palette;
        DestroyOverviewCardSprites(card);
        if (loaded && IndexOfSpritePaletteTag(tag) == palette)
            for (u32 type = TYPE_NORMAL; type <= TYPE_STELLAR; type++)
                if (type != TYPE_MYSTERY && gfx == (const u8 *)GetTeraIndicatorSpriteSrc(type))
                    result.indicator = type;
    }
    for (u32 tile = 0; tile < B_INFO_DETAIL_HEADER_WIN_W * 5; tile++)
        for (u32 byte = 0; byte < 32; byte++)
            if (gWindows[WIN_ROW_ENEMY].tileData[tile * 32 + byte] != PIXEL_FILL(B_INFO_TEXT_COLOR_TRANSPARENT))
                result.text |= 1 << ((tile % B_INFO_DETAIL_HEADER_WIN_W) / 5);
    Detail_DestroyTypeIcons();
    Free(gWindows[WIN_ROW_ENEMY].tileData);
    gWindows[WIN_ROW_ENEMY] = saved;
    Free(sData);
    sData = NULL;
    return result;
}
#endif

#if TESTING
// Sample the actual composed row. Zero means absent, one means untimed,
// otherwise return remaining * 10 + total. Reject duplicates and missing text.
bool32 ShieldsLabelsFit(void);
bool32 ShieldsLabelsFit(void)
{
    for (u32 i = INFO_SHIELDS_METEOR; i <= INFO_COPIED_PREY; i++)
    {
        const struct BattleInfoEffectData *data = &sBattleInfoEffects[i];
        if (GetStringWidth(FONT_SHORT_NARROWER, data->name, 0) > B_INFO_DETAIL_EFFECTS_WIN_W * 8 - 10)
            return FALSE;
        u8 buf[256];
        u32 font = FONT_SMALL_NARROWER;
        u32 width = B_INFO_DETAIL_DESC_WIN_W * 8 - 6;
        u32 height = GetFontAttribute(font, FONTATTR_MAX_LETTER_HEIGHT) + GetFontAttribute(font, FONTATTR_LINE_SPACING);
        u32 lines = (B_INFO_DETAIL_DESC_WIN_H * 8 - 3) / height;
        StringCopy(buf, data->description);
        BreakStringAutomatic(buf, width, lines, font, HIDE_SCROLL_PROMPT);
        u32 used = 1;
        for (const u8 *it = buf; *it != EOS; it++)
            if (*it == CHAR_NEWLINE)
                used++;
        if (used > lines || GetStringWidth(font, buf, 0) > width)
            return FALSE;
    }
    return TRUE;
}

u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label);
u32 SampleBattleInfoEffect(enum BattlerId battler, enum BattleInfoLabels label)
{
    if (sData || !IsBattlerAlive(battler))
        return 255;
    sData = AllocZeroed(sizeof(*sData));
    sData->cards[0].battler = battler;
    sData->typing[battler] = CaptureBattleInfoTyping(battler);
    sData->identities[battler].species = gBattleStruct->publicSpecies[battler];
    Detail_BuildActiveEffectsForBattler();
    u32 sample = 0;
    for (u32 n = 0; n < sData->activeEffectsCount; n++)
    {
        const struct BattleInfo *entry = &sData->activeEffects[n];
        if (entry->label != label)
            continue;
        const struct BattleInfoEffectData *data = &sBattleInfoEffects[label];
        if (sample || !data->name || !data->description
         || (label == INFO_NO_ABILITY && StringCompare(data->name, COMPOUND_STRING("Ability Suppressed")) != 0))
        {
            sample = 255;
            break;
        }
        struct Durations duration;
        sample = Detail_SetDisplayedDuration(entry, B_SIDE_PLAYER, &duration)
            ? 10 * duration.remaining + duration.total : 1;
    }
    Free(sData);
    sData = NULL;
    return sample;
}

// Exercise the real list and cursor with the requested row below the fold.
bool32 SampleScrolledEffect(enum BattlerId battler, enum BattleInfoLabels label);
bool32 SampleScrolledEffect(enum BattlerId battler, enum BattleInfoLabels label)
{
    if (sData || !IsBattlerAlive(battler))
        return FALSE;
    sData = AllocZeroed(sizeof(*sData));
    sData->cards[0].battler = battler;
    sData->typing[battler] = CaptureBattleInfoTyping(battler);
    sData->identities[battler].species = gBattleStruct->publicSpecies[battler];
    Detail_BuildActiveEffectsForBattler();
    bool32 found = FALSE;
    while (Detail_TryMoveEffectCursor(1))
    {
        if (sData->activeEffects[sData->effectsCursor].label == label)
            found = sData->effectsScroll > 0 && sData->effectsCursor == sData->effectsScroll + 5;
    }
    while (Detail_TryMoveEffectCursor(-1))
        ;
    found &= !sData->effectsOverflow && !sData->effectsScroll && !sData->effectsCursor;
    Free(sData);
    sData = NULL;
    return found;
}

bool32 SampleBattleInfoCapacity(void);
bool32 SampleBattleInfoCapacity(void)
{
    // Independent contract so a smaller array cannot pass by truncating early.
    enum { expectedCapacity = 96 };
    static const u8 counts[] = {0, 1, 6, 7, 63, 64, 65, 80, 81, 82, 95, 96, 97, 0};
    bool32 ok = TRUE;
    sData = AllocZeroed(sizeof(*sData));
    for (u32 n = 0; n < ARRAY_COUNT(counts); n++)
    {
        Detail_ResetEffects();
        sData->effectsScrollbarSpriteId = SPRITE_NONE;
        TryAddActiveStatus(INFO_NONE, TRUE, B_SIDE_PLAYER);
        TryAddActiveStatus(INFO_COUNT, TRUE, B_SIDE_PLAYER);
        TryAddActiveStatus(INFO_SUBSTITUTE, FALSE, B_SIDE_PLAYER);
        ok &= !sData->activeEffectsCount && !sData->effectsOverflow;
        for (u32 j = 0; j < counts[n]; j++)
            TryAddActiveStatusTimer(INFO_DYNAMAX, j + 1, expectedCapacity, B_SIDE_PLAYER);
        u32 count = min(counts[n], expectedCapacity);
        ok &= sData->effectsOverflow == (counts[n] > count);
        ok &= sData->activeEffectsCount == count && sData->effectsCursor == 0;
        ok &= !sData->effectsScroll && sData->effectsScrollbarSpriteId == SPRITE_NONE;
        if (!ok)
            break;
        for (u32 j = 0; j < count; j++)
        {
            const struct BattleInfo *entry = &sData->activeEffects[j];
            ok &= entry->label == INFO_DYNAMAX && entry->durationKnown;
            ok &= entry->durationRemaining == j + 1 && entry->baseTotalDuration == expectedCapacity;
        }
        for (u32 j = 1; j < count; j++)
        {
            ok &= Detail_TryMoveEffectCursor(1) && sData->effectsCursor == j;
            ok &= sData->effectsScroll == (j < 6 ? 0 : j - 5);
        }
        ok &= !Detail_TryMoveEffectCursor(1);
        ok &= sData->effectsCursor == (count ? count - 1 : 0);
        ok &= sData->effectsScroll == (count > 6 ? count - 6 : 0);
        ok &= sData->effectsOverflow == (counts[n] > count);
        for (u32 j = 1; j < count; j++)
        {
            ok &= Detail_TryMoveEffectCursor(-1) && sData->effectsCursor == count - 1 - j;
            ok &= sData->effectsScroll == min(count > 6 ? count - 6 : 0, count - 1 - j);
        }
        ok &= !Detail_TryMoveEffectCursor(-1) && !sData->effectsScroll;
    }
    Free(sData);
    sData = NULL;
    return ok;
}
#endif
