# Ability #003 — Universal Ice Face

Pokémon Entropy v0.1.0 • Step 184A • Owner approved RC3 as the final A003 release candidate

## Battle rules

Eiscue retains its native Ice and Noice forms, stat changes, animation and
battle-end reversion. Other holders retain their own identity, typing and
sprite. A qualifying physical hit connects for zero damage, breaks the face
and costs no HP. Later strikes land normally. The resolved category governs,
so Psyshock is special and an actual confusion self-hit qualifies even when
a status move was selected. Substitute, immunity, miss, full protection and
legitimate ability bypass do not spend protection. The existing ability
restrictions and Ability Shield handling remain in force.

When a non-native face breaks, take these amounts from the current form's
unmodified defensive bases using unsigned 32-bit integer arithmetic.

    d = min(40, Defense - 1, floor((4 × Defense + 5) / 11))
    s = min(40, SpDefense - 1, floor((4 × SpDefense + 4) / 9))
    new bases = Defense - d, SpDefense - s, Speed + d + s

The transfer conserves BST and leaves HP and offensive bases alone. There
is no independent Speed cap. Duskull goes from 90/90/25 to 57/50/98.
The highest result in the configured A002 table was 253 for Deoxys Speed.
The calculation uses current-form inputs on every change, never accumulated
rounded deltas. Stages, temporary types and party stats are independent.

## State and timing

- PartyState.iceFaceBroken belongs to the trainer and party slot. It survives
  switching, pivots, Baton Pass, healing, fainting, revival and ability loss.
  A fresh battle allocates zeroed state. No state is passed to another mon.
- SpecialStatus.iceFaceBroke queues just the intercepted target for move-end
  handling. TryMoveDamageUpdate runs after Substitute and retains Assurance
  and strike bookkeeping. Confirmed confusion uses BreakIceFace directly.
  Native Eiscue keeps its form-table route. The two new scripts only show
  a popup and message. No virtual form refresh or switch-in activation.
- Effective hail or snow starting, or the holder entering it, offers one
  restoration. weatherAbilityDone also counts the event when intact.
  Failed restarts, other switches and unchanged weather cannot refill it.
  Expiration leaves repaired faces intact. In the tested configuration a
  hail-to-snow change restored protection. Air Lock leaving enabled an
  unused opportunity but did not renew a spent one. Physical Max Hailstorm
  left both native and virtual faces broken with icy weather active.
  Hail chip and snow's Ice-type Defense bonus retain their ordinary rules.
- Gaining the ability under existing icy weather is not a new storm.
  Loss suspends the effect. Reacquisition resumes history. Genuine form
  changes recalculate from the new species. Transform suspends protection
  and virtual stats while copied. Gimmicks alone confer no recharge.

## Implementation and limitations

HasIntactIceFace is a read-only predicate. AbilityBattleEffects handles
renewal separately from the Eiscue table. SetIceFaceStats and the A001
wrapper share CalculateBattleStatFromBase for IVs, hyper training, EVs,
level, effective nature and configured friendship. ApplyIceFaceStats
reapplies broken stats on battle data loads. Live virtual changes leave
Speed Swap and Guard Split values in place and follow Defense through
Power Trick. A native form refresh recomputed the tested Defense, Special
Defense and Speed. Independent engine refreshes such as leveling or changing
form still follow their own stat replacement rules. Arbitrary sequences of
overlapping stat replacements have not been exhaustively tested.

AI_IceFaceBlocksMove uses known or simulated abilities, candidate history,
category, bypass, Ability Shield, Substitute and strike count. CanEndureHit
allows chipped holders. Setup considers tied threats. Z selection checks
the underlying move. Switch estimates use the candidate slot, predict icy
entry and charge no damage for the first blocked strike. They do not
simulate every subsequent strike or forecast future turn order after a
break. A multihit threat gets no whole-attack protection credit. The native
Noice candidate's exact post-restoration damage and Speed remain estimates.

## Verification

Run make check -j12 TESTS="Ice Face" for the focused suite. Step 177A
passed 53/53 titles (8 existing, 45 added). Variants cover all six approved
non-native examples, weather timing, form cycling, restoration, ability
changes, temporary effects, party integrity, spread attacks, gimmicks,
delayed moves, items and AI. The ARM layout comparison showed no size
growth in PartyState, BattlerState, SpecialStatus or BattleStruct.

RC1 recorded 5,805 passes across 6,225 titles with no unexpected failures.
Owner QA1 passed 13 of 15 checks. Step 179D passed 55 Ice Face, 17 Forecast
and 11 Flower Gift titles after the correction below.

## Defects and owner validation

**ICE-001 — Resolved.** On a knockout,
faint processing revisited weather forms before experience or replacement.
The A002 and RC1 versions of `BS_TryRevertWeatherForm` could restore Noice
Face despite the holder having spent the current storm's opportunity.
The command now skips spent Noice Face holders and marks a successful
restoration as spent. Other weather forms retain their existing handling.

Two regression titles cover singles and doubles with Eiscue and Duskull
variants. Break, restore with Snowscape, break again and KO Geodude with
Water Gun. Neither the KO nor Nosepass entering should restore protection.
Repeat with Wobbuffet in doubles. Its reported restoration alongside
Eiscue did not reproduce in the scripted battle. Verify broken Defense 57,
Sp. Defense 52 and raw Speed 100 at level 50 Hardy, 31 IVs and zero EVs.
Confirm a further physical hit deals damage to each holder.

The owner passed all 15 QA2 gameplay checks and the ICE-001 retests in
native singles, mixed doubles and non-native doubles.

**ICE-002 — Resolved in RC3.**
The owner saw a living attacker rise offscreen during an opponent KO.
The QA2 trace `ICE002-20261220-165901.tsv` shows the original weather
indicator removed on debug entry. While the menu was active, action
selection created a second indicator in sprite slot 0 at sample 2931.
The return redraw cleared sprites but left that task running. Duskull
inherited slot 0 at sample 3918. The task then reduced Duskull's base Y
from 88 to −8 over 96 frames and freed the sprite at sample 4329.
Duskull still had 91 HP and its own sprite callback was idle.

In `src/battle_main.c`, `HandleTurnActionSelectionState` now calls
`ShowWeatherIndicator` only while `BattleMainCB2` owns the screen.
Selection can continue during menus without creating a task that will
outlive its sprite. Normal selection can recreate the indicator on return.

The external harness `~/projects/reports/ability-003-ice-face-graphics-correction-replay.py`
runs from the repository root. It reproduced the loss with A002 source
under simulated menu and sprite allocation conditions. The corrected
code passed redraw, normal and instant indicator removal, and clear
weather checks. The owner has not reproduced the issue live on A002.
Headless battle tests disable weather indicators.

The A002 source already allowed indicator creation while a menu owned
the display. The isolated replay demonstrates this mechanism. The live
failure was captured on QA2, and the live correction was verified on QA3.

### Owner results

The original gameplay checklist passed 15/15 and ICE-001 passed 3/3.
All seven RC3 checks passed on QA3.

| Check | Result |
| --- | --- |
| RC3-01 Non-native snowy doubles | Pass |
| RC3-02 Mixed native and non-native snowy doubles | Pass |
| RC3-03 Repeated debug menu redraw | Pass |
| RC3-04 Weather indicator lifecycle | Pass |
| RC3-05 Water Gun knockout control | Pass |
| RC3-06 Clear-weather control | Pass |
| RC3-07 Runtime sprite ownership | Pass |

The QA3 capture contains 6,012 consecutive samples and a clean END.
After three debug redraws the indicator returned only after the battle
screen resumed. Its final slide-out began at sample 3823 and freed
sprite 15 at 3840. Neither player sprite moved upward continuously.
No weather task referenced a battler sprite ID.

External evidence under `~/projects/rom-builds/` includes matching
symbols and loggers in each diagnostic directory.

- QA2 failure — `ice-face-ice002-diagnostic-1/ICE002-20261220-165901.tsv`
- QA3 verification — `ice-face-ice002-diagnostic-2/ICE002-20261220-172455.tsv`
- QA3 SHA-256 — `ed57bc842668d66d08cc3c5b62fffd93d942e24f2c0f0da4f0e4fcd25dadeeb5`

Step 182 full regression matched every RC2 title and outcome, including
duplicates. Of 6,227 results, 5,807 passed, 18 were known failures, 9
were expected failures (including two intentional crashes) and 393 were
TODO. No unexpected failures occurred. RC3 used 27,067,072 ROM bytes
(+40 vs RC2), 226,724 EWRAM bytes and 28,016 IWRAM bytes (both unchanged).
ENG-001 remains a separate deferred engine investigation.
