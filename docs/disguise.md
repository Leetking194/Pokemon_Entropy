# Ability #002 — Universal Disguise

Pokémon Entropy v0.1.0 • RC1 approved by the project owner • Integration pending

## Gameplay

Every eligible holder absorbs one qualifying direct strike per battle. The hit
still connects. Contact effects, eligible secondary effects and hit counters
continue through the normal move pipeline. Only the blocked strike deals zero
attack damage. Later hits, including Parental Bond's second strike, resolve
normally. This applies on either side, including allies, critical hits, fixed
damage, valid OHKOs, delayed hits at impact, actual confusion self-damage and
partial Z/Max damage through protection.

Misses, invalid targets, immunities, full protection, Substitute interception,
ability bypass and indirect HP loss do not spend the shield. A move that passes
through Substitute can still break it. Normal Mold Breaker and Ability Shield
checks apply. Disguise retains the existing copying, swapping, tracing,
overwriting and suppression restrictions. Transformed battlers cannot use it.

B_DISGUISE_HP_LOSS selects zero cost in Gen VII or max(1, floor(ordinary
maximum HP / 8)) from Gen VIII. This passive cost can KO even through Endure
and Focus Sash, including a one-HP holder. No minimum surviving HP applies.

Only intact normal and Totem Mimikyu with Disguise use the existing Busted
animation and form refresh. Existing battle-end reversion remains in place.
Already-Busted forms are never eligible. Other holders get the ability popup,
breaking message and cost with no form refresh or new assets. Temporary types
and stat stages remain intact. The ability never writes a non-native form or
permanent stat change.

**Entropy revival policy.** Each individual can spend Disguise once per
battle. Neither healing, switching, Baton Pass, fainting, revival, form
changes nor gimmicks recharge it. Reviving an unspent holder leaves it
unspent. Losing the ability disables protection and retains history. First
acquisition or reacquisition while unspent gives protection. A genuine holder
cannot use it during Transform but keeps its own history. A new battle starts
fresh. No special reversion on ability loss is added for Busted forms.

## Engine changes

- include/battle.h uses one padding bit each in PartyState (disguiseSpent)
  and SpecialStatus (disguiseBroke). The former uses trainer and party slot,
  like Zero to Hero, and lives in the zero-allocated BattleStruct. The latter
  queues presentation per target for one strike. It is cleared before the
  break script and on damage reset, switch and faint. No save schema change.
- src/battle_util.c exposes HasIntactDisguise for live or simulated ability
  and explicit slot. DoesDisguiseBlockMove in src/battle_script_commands.c
  and spread feedback in src/battle_move_resolution.c query eligibility.
  TryMoveDamageUpdate commits only after Substitute, keeps the existing
  zero-damage bookkeeping and sets the pending event. Confirmed confusion
  self-damage commits directly regardless of the selected move category.
- AbilityBattleEffects resolves the pending hit before generic form checks.
  PrepareDisguiseBreak selects native or message-only scripts and assigns
  the exact passive cost, including zero. data/battle_scripts_1.s reaches
  the debit only from confirmed breaks. Generic form completion no longer
  tests for Disguise. IsMimikyuDisguised remains a species predicate.
- src/battle_end_turn.c refreshes delayed bypass at impact for Disguise
  targets only. The original caster must still be on the field. A replacement
  cannot lend its bypass. Ability Shield still gates actual suppression of
  the target's ability by an attack.
- src/battle_ai_util.c uses AI_DisguiseBlocksMove with simulated knowledge,
  Substitute, Infiltrator, bypass, Ability Shield, strike count and Parental
  Bond. HasMoldBreakerEffect separates prediction from recording knowledge.
  CanEndureHit checks chipped HP against cost. HasHPForDamagingSetup checks
  tied maximum threats. ShouldUseZMove avoids wasting a damaging Z-Move on
  a surviving intact holder. In src/battle_ai_switch.c GetSwitchinHitsToKO
  uses the candidate slot after the live index has been restored, accounts
  for hazards and substitutes the cost for the first eligible attack once.
  Multihit estimates conservatively give no whole-move shield credit. This
  heuristic does not simulate the exact damage of each remaining strike.
- src/battle_main.c clears pending presentation on slot reuse. Declarations
  are in include/battle_util.h, battle_ai_util.h and battle_scripts.h.
  src/data/abilities.h describes one blocked damaging hit. No species header,
  generic form eligibility rule or test harness change is needed.

## Bug register and investigation limits

- DSG-001 — resolved in RC1. With an on-field, faster Mold Breaker caster,
  Doom Desire could hit a Disguise target after the target's Celebrate and
  incorrectly spend protection. Reproduced during implementation. The delayed
  path skips normal bypass initialization. Both speed orders, ordinary hits
  and a replacement attacker now have controls. The underlying timing risk
  existed in the original code. The exact failure was not separately run on
  untouched A001. Other breakable abilities remain a separate audit topic.
- Before production edits a forced critical hit showed the native critical
  message and no Gen VII HP loss. The existing critical roll and player
  evolution counter are unchanged. No separate RNG parity claim is made.
  A switched-out Mold Breaker caster's delayed attack was blocked on the
  native baseline. Generic form-script coupling and species-only AI were
  source findings, not independently reproduced cartridge defects.
- ENG-001 remains deferred from Ability #001. Post-defeat current HP in the
  automated harness requires separate investigation. No defeat rewrite.

## Automated validation

- ARM GCC 14.2.1. git diff --check clean. make check -j12 TESTS="Disguise"
  passed 44/44. The original 11 remain, plus 33 tests including two
  baseline characterization cases. Counts are test titles, with parameter
  variants inside them. New cases are in test/battle/ability/disguise.c.
- make check -j12 completed with 6,180 tests, 5,760 passed, 18 known
  failures, 9 expected failures and 393 TODO. Zero unexpected failures.
  Comparing title and outcome with multiplicity against the archived A001
  feature log preserved all 6,147 results and added exactly 33 passes.
  The nine expected results include two intentional runner crash tests.
- Focused checks passed for Ice Face (8), Gulp Missile (13), Meloetta (2),
  Critical hits (5), Shield Dust (7), Weakness berries (4), Rocky Helmet
  (2), Rage Fist (18), Revival Blessing (8) and Zero to Hero (75).
  Reflect Damage had 27 passes and 6 TODO. These overlap the full suite.
- Cases cover native and Totem controls, ability absence, physical/special,
  level and fixed damage, OHKO, multihit and Parental Bond, type and status
  preservation, Substitute and sound, ability bypass, suppression and Shield,
  low HP, double confusion, revival, spread and ally hits, switching and
  recovery, Mega and reversible G-Max changes, retained/lost/gained ability,
  ordinary Dynamax HP, Tera, Z and Max through Protect, delayed attacks,
  Transform, Imposter, setup, Z preference and simulated slot history.
  The slot test exercises the shared predictor directly. It does not assert
  a complete trainer switch choice or every AI score.
- ARM layout before and after in bytes — PartyState 8, usedHeldItem offset 6,
  SpecialStatus 84, BattleStruct 1,204. Existing padding holds both bits.

## Builds and isolation

make -j12 completed without production compiler warnings. Linker use in bytes
is EWRAM 226,724 (unchanged), IWRAM 28,016 (unchanged), ROM 27,065,272
(+1,488 over A001 at 27,063,784). QA1 linked to the same sizes.

Preserved under ~/projects/rom-builds/ with matching .sha256 files

- entropy-disguise-rc1.gba
  d3c242b3973f5dba61f73571fa6f1758678e0bf6b364016e5d2a59c1ba5d8d71
- entropy-disguise-qa1.gba
  f25916da78a2a55ad1c04b4da8f197f7260eb59b199bdc781378920199faf8cb
- disguise-rc1-qa1-logs/ contains validation, build and isolation records.

Production species headers match A001. QA used a separate filesystem copy.
Only gen_3_families.h and gen_5_families.h differed across 30,414 tracked
files. The entire binary diff consists of four first-ability words at the
verified gSpeciesInfo offsets for Shedinja, Duskull and both Meloetta forms.
No QA branch or commit. Keep QA1 and its save separate from production.

## Manual QA results in mGBA

The project owner reported **11/11 passes and zero failures** on QA1 and
approved RC1. Each row records a passed test.

| Test | Observed result |
| --- | --- |
| DSG-MAN-01 | Mimikyu absorbed the hit, displayed its Busted sprite and went from 130 to 114 HP. Later hits dealt ordinary damage. |
| DSG-MAN-02 | Mimikyu reverted after battle and retained 107/130 HP. |
| DSG-MAN-03 | Duskull absorbed Rock Tomb, displayed the breaking message and kept its sprite. HP fell from 95 to 84. |
| DSG-MAN-04 | Recover restored 95/95 HP. Rock Tomb then left 91/95 without reactivation. |
| DSG-MAN-05 | Mimikyu used its independent protection after switching in. On return, Duskull took ordinary Rock Tomb damage and had 88/95 HP left. |
| DSG-MAN-06 | Duskull's permanent stats, species, typing, sprite, ability and post-battle HP were correct. |
| DSG-MAN-07 | In the next battle Duskull absorbed a critical Rock Tomb and retained 84/95 HP. |
| DSG-MAN-08 | An in-game save, full emulator restart and reload preserved Pokémon data. Duskull broke Disguise normally in the next battle at 84/95 HP. |
| DSG-MAN-09 | Shedinja fainted from the minimum one-HP cost without glitches or a freeze. |
| DSG-MAN-10 | In doubles Duskull and Meloetta hit each other with Dragon Rage. Both shields broke independently without sprite changes. Later Rock Tomb hits did not reactivate Duskull's shield. |
| DSG-MAN-11 | Meloetta retained spent protection through Aria → Pirouette → Aria. Subsequent Dragon Rage hits dealt ordinary damage. |

The owner reused Duskull from the Zero to Hero QA save and assigned Recover
and Dragon Rage through the in-battle debug menu as needed. DSG-MAN-04 used
Recover itself, with no healing item. These setup changes required no source
or ROM changes. The investigation limits above still apply.

## Reproduction procedure

Use entropy-disguise-qa1.gba with a disposable entropy-disguise-qa1.sav.
Keep production and older saves separate. Use a save with Pokédex and party
access, free party slots and no relevant weather. Enable battle animations.
Hold GBA R and press Start outdoors. Choose Give X… → Pokémon (Complex).
Use Up/Down to change values, Left/Right for digit position and A to confirm.
Use level 50, any valid gender, non-shiny, first ability Disguise, Hardy,
31 in all six IVs, zero EVs, Dynamax level 0, Gigantamax off and default
Tera type. No held items. Enter these species and four moves in order.

| Species ID | Moves with IDs | Full HP → after one break |
| --- | --- | --- |
| Duskull 355 | Celebrate 606, Recover 105, Dragon Rage 82, Surf 57 | 95 → 84 |
| Mimikyu 778 | Celebrate 606, Recover 105, Dragon Rage 82, Surf 57 | 130 → 114 |
| Shedinja 292 | Celebrate 606, Protect 182, Dragon Rage 82, Surf 57 | 1 → 0 |
| Meloetta Aria 648 | Relic Song 547, Recover 105, Dragon Rage 82, Celebrate 606 | 175 → 154 |

For future runs, give one suitable party member a reliable multi-hit move
to finish Nosepass through Sturdy after the controlled checks.

Reorder via the normal party menu. Between trials use R + Start → Party… →
Heal party. Use Trainers… → Trainer 1 → 265 (Leader Roxanne, first team),
Trainer 2 and Partner unset, Double Battle off unless specified, Try Battle.
Avoid Party… → Start Debug Battle, which replaces the party. Geodude's Rock
Throw or Rock Tomb qualifies. Defense Curl, misses and Tackle into Ghost
do not. Wait with Celebrate until a qualifying hit. Watch HP immediately
after the popup. Normal secondary effects such as a Speed drop may occur.

1. Lead Mimikyu. Check one popup, the named busted message, animation,
   Busted sprite and 16 HP cost. The next hit deals ordinary damage.
   Finish using Surf and check ordinary form in the summary.
2. Lead Duskull. Check one popup, named message, 11 HP cost and unchanged
   sprite, with no refresh. Recover, switch out and back. A subsequent
   qualifying hit deals normal damage without another popup. Finish, check
   summary stats (95/60/110/50/110/45 in HP/Atk/Def/SpA/SpD/Spe order),
   heal and repeat the first hit in a new battle. Save outside battle,
   reload and confirm a fresh shield. Avoid leveling between comparisons.
3. Lead Shedinja with a reserve. A qualifying rock hit must show the break,
   one HP lost and one faint, then allow normal replacement.
4. Double Battle on, Duskull and Meloetta leading. Target each ally with
   the other's Dragon Rage on turn one. Check separate names, HP bars and
   costs before the slower opponents move. Subsequent hits are ordinary.
   With both still active, use Relic Song to change form on a successful
   hit, then repeat or switch to revert. No extra debit or new protection
   on either change. If needed repeat the form check in singles. Both
   Meloetta forms have the QA override. This reversible path avoids changing
   the normal build's disabled Dynamax battle flag.

For future regressions, record turn order, HP, form, messages and save context.
