# Pokémon Entropy · Ability 001 · Zero to Hero

Base `expansion/1.18.0`, feature commits `897924bdc5` and `a964c298e9`, plus
the switch-out refactor and regression tests on `feature/universal-zero-to-hero`.

## Mechanics

A living holder must actually leave for a replacement. On return, Palafin
uses Hero Form (457 → 650 BST) until battle end. Without the ability it stays
in Zero Form. Other species keep their appearance, identity and typing.
Only their active battle stats change. HP and Speed receive no bonus.

| Current form BST | ≤300 | 350 | 400 | 450 | 500 | 550 | 600 | 650 | 700 | ≥750 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Bonus | 193 | 165 | 135 | 105 | 75 | 50 | 30 | 20 | 15 | 10 |

Interpolate linearly, rounding the reduction to nearest with halves up.
Split the budget across Atk/Def/SpA/SpD in the ratio 90/25/53/25. Allocate
floors first, then largest remainders, breaking ties in stat index order.
For example, Duskull, Dusclops and Dusknoir get 193, 102 and 62 points.
Charizard gets 58, Mega Charizard X gets 23 if it retains the ability, and
Arceus gets 13. The recipient's moves and strongest stats have no influence.

## Implementation and fixes

- In `src/battle_script_commands.c`, `Cmd_switchoutabilities` calls
  `TryActivateZeroToHeroOnSwitchOut` before marking a battler off-field.
  It requires a replacement, presence, the ability and no Transform.
  Palafin uses the ability-gated form table. Other holders use the per-party
  `zeroToHeroTriggered` bit. The separate `transformZeroToHero` bit tracks
  the announcement. Fresh battle allocation resets both.
- `Cmd_switchindataupdate` and stat refreshes call `ApplyZeroToHeroStats`.
  In `src/battle_util.c`, the budget, distribution and `CalculateHeroicStat`
  helpers use current base stats, level, IVs, hypertraining, EVs, nature and
  configured friendship. Recalculation starts from ordinary stats, so
  bonuses cannot stack. `RecalcBattlerStats` refreshes the ability first and
  clears both flags on loss. Gaining the ability requires a new switch.

## Bug register

| ID | Status | Resolution or remaining question |
| --- | --- | --- |
| ZTH-001 | Resolved | A Pursuit knockout prevents activation. |
| ZTH-002 | Resolved | Visual recall, including Dynamax expiry, cannot activate the ability. |
| ZTH-003 | Resolved | Palafin's switch form table requires Zero to Hero. |
| ZTH-004 | Resolved | Pursuit uses Zero Form defenses before the first successful switch. |
| ZTH-005 | Resolved | Automated regression passed for the centralized hook. The director confirmed accepted Shift for both holders, decline and cancellation in QA2 (MAN-03–06). |
| ZTH-006 | Resolved | Wild forced escape skips activation. The wild Roar regression failed before the fix and passed afterward. |
| ENG-001 | Deferred | Automated post-defeat current HP was nonzero for both Zero to Hero and Damp. A fainted holder had zero HP while battle continued. MAN-09 confirmed normal recovery in mGBA. The automated discrepancy remains unexplained. |

Shift runs switch-out abilities before recall. Reading the ability at recall
was too late because the battler was already off-field. The centralized hook
runs before that state change. Wild forced escape uses a separate caller
with `hasReplacement=FALSE`, preserving other switch-out effects. Keep the
assembler operand and C command in sync when rebuilding scripts.

## Switch audit

Reviewed all eight script uses of `switchoutabilities` in
`data/battle_scripts_1.s`, including C dispatch into shared scripts.

| Path | Activation condition |
| --- | --- |
| Ordinary player or opponent switch | Survive all Pursuit interceptions and reach DoSwitchOut. |
| Shift after an opposing faint | Accept and select a replacement. No and party cancellation bypass the hook. |
| Move party screen | Parting Shot and damage pivots check eligibility and Pursuit. Chilly Reception checks replacement independently of weather. Shed Tail checks replacement, existing Substitute and HP greater than half rounded up. Only its decoy passes. |
| Baton Pass and switching Teleport | Move cancellation checks eligibility first. Passed stages exclude heroic state. Wild opponent Teleport uses escape. |
| RoarSuccessSwitch | A valid replacement was chosen for the forced target, including damaging phazing and Red Card. |
| RoarSuccessEndBattle | Wild forced escape has no replacement, including wild singles Red Card. |
| SwitchOutEffects | Queued U-turn, Volt Switch and Flip Turn use the actual attacker. Emergency Exit and Wimp Out require their own ability. Their trainer path checks replacement and their wild escape bypasses the hook. No dual-ability test is warranted. |
| Eject item | Button and Pack check eligibility and use the scripting battler. |

Parting Shot uses `CanPartingShotTrigger` and the Pursuit switch script.
Gen 7+ needs a stat change or the Mirror Armor allowance. Clear Body and
both stats at minimum block ordinary drops. Contrary raises stats until
capped. A single successful change suffices. Gen 6 can pivot despite
prevented drops. Protect, Taunt and Soundproof prevent the tested pivot.
Magic Bounce switches the reflector. Magic Coat lets a Zero to Hero
reflector demonstrate positive activation. A stat change alone cannot
activate a user without a reserve.

Faint replacements, Healing Wish, Lunar Dance, Run and visual recalls alone
do not call the activation hook. Existing ability flags prohibit copying,
swapping, tracing, suppression and overwriting. Transform and Imposter
have dedicated tests outside the targeted prefix.

## Manual QA in mGBA

The project director confirmed **11/11 passed** on
`entropy-zero-to-hero-qa2.gba` with no new gameplay defects. MAN-03
previously failed before the switch-out refactor. The test build forces
Set in `src/battle_main.c` and the prompt reads live joypad input, so
MAN-03–06 provide direct menu coverage.

| ID | Result | Verified behavior |
| --- | --- | --- |
| MAN-01 | Pass | Duskull activates and receives the expected stats while retaining its identity. |
| MAN-02 | Pass | Palafin enters Hero Form and reverts after battle. |
| MAN-03 | Pass | Accepting Shift with Duskull activates the bonus on return. |
| MAN-04 | Pass | Accepting Shift with Palafin produces Hero Form on return. |
| MAN-05 | Pass | Declining Shift leaves the holder unactivated. |
| MAN-06 | Pass | Canceling party selection leaves the holder unactivated. |
| MAN-07 | Pass | A new battle requires fresh activation. |
| MAN-08 | Pass | Ordinary wild Run leaves no persistent bonus. |
| MAN-09 | Pass | Defeat and recovery work normally in mGBA. See ENG-001. |
| MAN-10 | Pass | Permanent summary stats remain intact. |
| MAN-11 | Pass | Save and reload preserve ordinary stats and clear battle-only activation. |

### Repeating the checks

Use a separate QA2 save. Choose Shift, a trainer with multiple Pokémon and
a healthy reserve. Save before the fight and reload that starting point
for each choice. Start with a fresh holder, avoid level changes and use
active battle data for boosts. Party summary stats alone cannot verify them.

Reference stats in HP/Atk/Def/SpA/SpD/Spe order at level 50, Hardy, 31 IVs,
zero EVs (HP denotes maximum).

| Holder | Fresh | On return |
| --- | --- | --- |
| Duskull | 95/60/110/50/110/45 | 95/150/135/103/135/45 |
| Palafin | 175/90/92/73/82/120 | 175/180/117/126/107/120 |

KO the first foe and test each Shift choice from the same starting point.
After accepting, return the holder to battle and check its row above.
Repeat the switch to check for stacking. After declining or canceling,
verify ordinary stats before making a real switch. Check the next battle
without reloading, then compare summary stats after Run, defeat and
save/reload. Account for any level or EV changes.

## QA isolation

QA-only commit `a866432acb` changes first-slot abilities for Charizard,
the Duskull line and Arceus in three species headers. Use a separate copy
of tracked working files and apply only that commit's diff there. For a
snapshot without Git metadata, use the build's documented `.histignore`
marker in the copy. Never stage these headers in the feature branch.
Keep QA2 ROM and save names separate from baseline, RC1 and QA1.

## Automated release record · 2026-12-19

ARM GCC 14.2.1, 12 jobs. These results come from the preserved RC2 logs.

| Check | Result |
| --- | --- |
| `git diff --check` | Clean |
| `make check -j12 TESTS="Zero to Hero"` | 75/75 passed |
| `make check -j12` | 6,147 total, 5,727 passed, 18 known failing, 9 expected failing, 393 to do, 0 unexpected failures |
| `make -j12` | Success, no compiler warnings, 33,554,432-byte padded ROM |
| EWRAM / IWRAM | 226,724 / 28,016 bytes, both unchanged |
| ROM used | 27,063,784 bytes, 48 below the prior build and 984 above the supplied original baseline |

The historical feature result was 5,699 passes in 6,119 tests. The difference
matches 20 pre-existing uncommitted tests and eight new tests (19 scenarios).
No clean upstream comparison was performed. The full suite also exercises
tests whose names start with other words, including Transform and Imposter.

The new cases cover Parting Shot eligibility, reflection and blockers,
missing reserves across three moves, Chilly Reception under normal and
primal weather, Shed Tail transfer and failure, and wild Roar. Earlier
coverage includes native and universal stats, both sides, repeated switches,
Pursuit, item and move pivots, ability restrictions, Haze, Clear Smog,
Unaware, level-up, Mega ability transitions, Dynamax, Gigantamax, Tera,
Z-Moves and battle exits. A separate host check compared the extracted C
budget and allocation helpers against exact rational arithmetic for every
BST from 0 to 1,530. All 1,531 matched.

Verified SHA-256 sidecars in ignored build directories. Production logs
are under `build/rc2/`. QA2 differs from production in exactly 22 ability
words (Charizard, three Duskull family members and 18 Arceus forms).

| Artifact | SHA-256 |
| --- | --- |
| `build/rc2/entropy-zero-to-hero-rc2.gba` | `bdd9fb225865d695c517596c50a37f50491d2c66cb23476e26524d4a2502ec03` |
| `build/qa2/entropy-zero-to-hero-qa2.gba` | `43b32efc055753205a1c1250a3213365dfa7b7b25121122dc5894c4689e47981` |

## Final release review

**The project director approved RC2 as the final production implementation
without rebuilding.** Automated and
manual validation are complete. All six implementation bugs are resolved.
ENG-001 remains a separate engine/test-framework investigation. Integration
into `project-development` awaits director approval.

Both ROMs in `~/projects/rom-builds/` passed their SHA-256 checks against
the values above. Logs are in `zero-to-hero-rc2-qa2-logs/` there. Of 30,412
tracked files compared with the QA2 source snapshot, only the three expected
species headers differed. Their production versions match
`project-development` at `d3a8882267`. No production or test edits were
made during final review.

Existing AI switch preferences for proactively activating the ability are
specific to Palafin. Other holders can activate through ordinary switches.
Future randomizer work can revisit AI strategy separately.
Future maintenance should keep the heroic and ordinary stat formulas in
sync. Automated Shift menu coverage and minor formatting cleanup remain
optional follow-ups. None requires a change to the approved RC2.
