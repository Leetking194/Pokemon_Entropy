# A006 Flower Gift

Step 202G validated Flower Gift and ENG-002 through ENG-010 on
`feature/universal-flower-gift`. Integration into `project-development`
is pending. Ability 122 keeps its AI rating of 4. The summary reads
“Sun boosts team Atk & Sp.Def.”

## Team bonuses

Any species can provide Flower Gift. In effective ordinary or primal
sunlight, each living, active holder with a functioning ability supports
itself and its ally. Each provider contributes a 1.5× modifier to physical
offense and to defenses that use Special Defense. Two qualifying providers
stack to 2.25× before damage rounding. A special move that uses Defense,
such as Psyshock under normal conditions, bypasses the defensive bonus.

An active Utility Umbrella excludes its holder as a provider. If both
allies have Flower Gift and one carries the umbrella, both still receive
the other holder's 1.5× contribution. Magic Room disables the umbrella.
Air Lock and Cloud Nine make sunlight ineffective for the whole field.

`CanApplyFlowerGift` in `src/battle_util.c` uses the damage context for
weather and held effects. The caller checks each provider's effective
ability, including for AI projections. Switching out, fainting or losing
the ability ends that contribution. Existing ability transfer, suppression,
bypass and Ability Shield rules apply. No new persistent state is needed.

## Native forms and shared engine corrections

Cherrim retains its Overcast and Sunshine forms. Nonnative holders keep
their own species. Damage eligibility is independent of the displayed form.
In the current configuration, Cherrim needs effective Flower Gift and sun
to sustain Sunshine. Castform similarly needs Forecast and matching weather.
Legacy ability-independent form rules and Transform restrictions still apply.

- **ENG-002** limits weather cleanup to the fallback form when a required
  ability is missing or suppressed.
- **ENG-003** rechecks both participants after Skill Swap. Weather form
  changes preserve the exchanged abilities.
- **ENG-004** preserves temporary abilities and Transform snapshots through
  ordinary Dynamax while scaling the user's HP. Genuine Mega and Gigantamax
  forms still supply their own abilities.
- **ENG-005** checks suppression before the AI uses a known temporary
  ability and ignores stale records after a form replaces that ability.
- **ENG-006** reverts ability-dependent weather forms under Neutralizing Gas.
  Ability Shield protects its holder. Restoration waits until the last
  applicable provider leaves or suppression otherwise ends.
- **ENG-007** lets native forms respond immediately when the last Air Lock
  or Cloud Nine leaves. The current weather determines the form, including
  replacement or expiry during suppression. Ability Shield cannot restore
  ineffective weather. [Forecast](forecast.md) adaptation and
  [Ice Face](ice-face.md) once-per-storm recovery remain separate.
- **ENG-008** restores the copied sprite and palette on Dynamax expiry,
  even after the target leaves. A true switch clears the copy.
- **ENG-009** gives the Imposter animation the same user and target as the
  mechanical copy, then restores the previous animation context.
- **ENG-010** supplies the target personality on the first manual Transform
  animation. Gen 4 onward copies target shininess. Earlier rules retain
  user shininess. Immediate Dynamax uses the same visual identity.

## Validation

The director exercised 14 QA1 groups. Twelve passed completely. The two
partial groups exposed weather restoration and sprite defects. All six
focused QA2 groups passed with no new defects reported. Manual checks
covered visible changes, including the pink and blue Wobbuffet copies.
Permanent tests cover additional palette combinations and exact mechanics.

For focused checks use `make check -j12 TESTS="Flower Gift"` and the
`Weather form`, `AI ability suppression`, `Dynamax`, `Imposter` and
`Transform` filters. The complete `make check -j12` run recorded 6,378
results, including 5,960 passes, 18 known failures, seven expected failures,
two intentional crash tests and 391 TODOs. There were zero unexpected
failures. All 6,289 retained A005 outcomes were unchanged. The suite
added 89 passing titles and retired one obsolete Imposter TODO.
Historical known failures retain their classifications. ENG-001, the
defeat-test HP investigation, remains deferred.

Production `entropy-a006-rc1.gba` used 27,072,296 ROM bytes before padding,
984 more than A005 and 9,496 more than upstream `expansion/1.18.0`.
EWRAM remained at 226,724 bytes and IWRAM at 28,016 bytes. Measured battle
and persistent structure sizes were unchanged. All 4,722 production
ability slots matched A005. The disposable QA species assignments and
gimmick shortcuts are absent from RC1.

RC1 SHA-256
`d444acd7514bf9a9b2586b74e20daf03a41b0fed9a2f07270e2a578e3223bae2`
