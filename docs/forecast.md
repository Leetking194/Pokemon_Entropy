# Ability #004 — Universal Forecast

Pokémon Entropy v0.1.0 • Comprehensive Ability Overhaul • Step 191A

Implementation and owner QA complete on the feature branch. Integration remains pending.
The summary reads “Changes its primary type with the weather.”

## Battle rules

| Effective weather | Non-native primary | Castform |
|---|---|---|
| Sun or harsh sunlight | Fire | Sunny |
| Rain or heavy rain | Water | Rainy |
| Hail or snow | Ice | Snowy |
| Sandstorm | Rock | Normal |
| Strong winds | Flying | Normal |
| Clear, fog, unsupported or suppressed | Underlying primary | Normal |

Castform retains real forms and animations. Other holders use a popup and adaptation
message for meaningful changes. Their species, sprite, base stats and permanent data
stay intact. Forecast never grants Cherrim or Eiscue their own weather abilities.

A monotype changes both copies of its type. A dual type keeps its secondary.
Charizard becomes effectively Flying in strong winds, then Water/Flying in rain.
A temporary duplicate never deletes the secondary. Independent third types persist.

## State and timing

- In `include/battle.h` each active ForecastState stores the underlying pair,
  weather key and ownership bit. In `src/battle_util.c`, GetForecastType and
  ApplyForecastType map conditions to types. TryUpdateForecast restores an owned
  pair before rebasing it. Repeat callbacks do not stack changes or repeat messages.
- Soak, Magic Powder and Reflect Type replace the pair and release ownership.
  The key prevents immediate reapplication until a genuine reevaluation. Forest's
  Curse and Trick-or-Treat use the separate added type. Roost filters on read.
  Removing Fire with Burn Up must also affect later restoration.
- Entry hazards use entry typing before adaptation. Switching and fainting clear
  active ownership. Baton Pass transfers none. Revived entrants reevaluate normally.
  Ability loss restores silently. Acquisition, Skill Swap, Gastro Acid, Neutralizing
  Gas and Ability Shield use effective ability rules. Air Lock and Cloud Nine
  suspend weather effects. Utility Umbrella excludes sun and rain. Move-end and
  end-turn checks catch item changes and Magic Room expiry.
- Mega and Gigantamax refresh from the genuine form and ability. Ordinary Dynamax
  continues adaptation. Z-Moves need no special typing rule. Transform and Imposter
  take a snapshot and suspend adaptation. Ordinary and Stellar Tera freeze the
  contribution. PartyState.teraForecastType retains it through switching within
  the battle. Other temporary effects follow their own cleanup rules.
- Active damage, STAB and immunities use battle types. The AI switch and field
  evaluators use simulated ability, weather and item information. Candidate
  hazards use pre-adaptation typing, subsequent matchups use adapted typing.
  Prediction leaves live ownership alone. Existing two-type heuristics still
  limit scoring of added types.

## Corrections established during implementation

A baseline Damp Castform knocking out Wynaut in sun incorrectly became Sunny
(1051) during cleanup. The weather table now requires Forecast for that change
from Normal (351). Regression coverage also protects unrelated form tables.

Development tests caught G-Max expiry returning Fire in rain and duplicate popups.
Rebasing on actual form refresh restores Water without redundant presentation.
Hazard scoring now rejects a revived Charizard that would faint on entry.
End-turn checks restore Umbrella protection after Magic Room. Type removal no
longer restores a discarded secondary Fire on ability loss. FONT_SHORT_NARROWER
fits the requested description in 145 of 146 pixels, down from 154.

## Archived automated validation and resources

Step 189A passed 45/45 Forecast titles in `test/battle/ability/forecast.c`
(17 existing, 28 new). Another 176 focused titles yielded 165 passes, three
known failures and eight TODO. Step 189B preserved all 6,227 A003 outcomes.
All 28 additions passed. Of 6,255 total, 5,835 passed, 18 were known failures,
nine expected failures (two intentional crashes), 393 TODO and zero unexpected
failures. No tests or builds were repeated for Step 191A.

RC1 built with zero compiler warnings. Used ROM was 27,069,552 bytes (+2,480
over A003, +6,752 over expansion baseline), leaving 6,484,880 bytes. Static
EWRAM and IWRAM stayed at 226,724 and 28,016 bytes. Dynamic BattleStruct grew
from 1,204 to 1,220 bytes for four aligned records. PartyState and BattlerState
remain eight bytes each and BattlePokemon remains 140 bytes.

Under `~/projects/rom-builds/`, entropy-forecast-rc1.gba is production. QA1
sets slot one to Forecast (59) for Duskull, Garchomp, Charizard, Ferrothorn
and Ice Face Eiscue. QA2 keeps those assignments and relaxes only player Max
battle availability and Orb charging in an isolated build. Castform and alternate
forms retain production assignments. See `forecast-rc1-qa1-logs/` and
`gimmick-qa-v1/` for external evidence and tooling.

## Owner validation

All nine groups passed for Forecast. The separate doubles preview issue remains open.

| Step | Owner observations |
|---|---|
| 190.1 | Castform transformed normally. Duskull adapted with unchanged sprite and raw stats. Post-battle restoration passed. |
| 190.2 | Garchomp and Ferrothorn retained secondary typing. Ground immunity and weather-dependent Fire damage behaved as expected. Fire against Fire/Steel is neutral before weather. Exact damage modifiers were unmeasured. |
| 190.3 | Mega Rayquaza and Charizard demonstrated strong winds, duplicate collapse, weather transitions and restoration. |
| 190.4 | All nine checks passed across Cloud Nine suppression and resumption, Skill Swap loss and acquisition, Gastro Acid through weather change and Utility Umbrella blocking rain and sun while allowing snow. |
| 190.5 | All 12 turns passed. Soak replacement and Forest's Curse additions survived the appropriate weather transitions and restoration. |
| 190.6 | Eiscue gained no Ice Face shield, Noice transition or stat redistribution. |
| 190.7 | Mega Charizard X lost Forecast, stayed independent of weather and reverted correctly after battle. |
| 190.8 | QA2 passed Fairy and Stellar Tera, Mega, Z, Dynamax and Gigantamax. The frozen contribution survived switching and weather expiry. Fairy removed Ground immunity and Stellar retained it. G-Max Charizard lost Forecast and regained it on reversion in existing weather. |
| 190.9 | Battle cleanup, fresh entry, in-game save, emulator restart, reload, renewed adaptation and final restoration passed. |

Supplemental owner check — Damp Psyduck used Knock Off on Forecast Duskull.
Water-type Duskull lost 19 HP in rain and Ice-type Duskull lost 13 HP in snow.
This reduction is consistent with the expected 1.5× physical Defense modifier
for Ice types in snow. Damage rolls were uncontrolled, so the exact multiplier
remains unverified. Ordinary Dynamax HP scaling was also not independently measured.

Mega and Tera coexisted on separate Pokémon. Mega Charizard could not Tera.
Charizard could Tera after ordinary Dynamax expired. Normalium Z Duskull could
not Tera after using a Z-Move. This observation alone cannot separate the held
item from prior use. Retained-ability Mega/G-Max variants have automated
FormAbility coverage only. The owner exercised real ability-changing forms.

## Separate issues

GIM-001 remains open in the inherited doubles player controller. After selecting
Dynamax, Gigantamax, a Z-Move or Mega, an eligible ally could initially show Max
moves. PlayerHandleChooseMove initializes strings before resetting the shared
playerSelect toggle. IsGimmickSelected combines that stale toggle with the
incoming ally's eligibility. Actual pending choices are per battler. Ordinary
moves executed correctly, reopening Fight corrected names and subsequent Max
turns were unaffected. Tera after spent Dynamax did not reproduce it. Track
separately with live menu checks. No controller correction is included here.
ENG-001 remains a deferred defeat-test HP investigation.
