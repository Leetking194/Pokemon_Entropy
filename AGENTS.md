# Pokémon Entropy

Pokémon Entropy is a customizable Pokémon randomizer and Nuzlocke ROM hack.
Randomized abilities and moves should remain mechanically functional outside
their original species restrictions wherever practical.

The project director owns gameplay design, balance, and manual playtesting in
mGBA. The agent handles source investigation, implementation, automated QA,
debugging, documentation, and build preparation. Ask the director when a
genuine design decision is required. Never make unapproved balance changes.

## Repository and environment

- Repository Leetking194/Pokemon_Entropy in `~/projects/pokeemerald-expansion`
- Upstream rh-hideout/pokeemerald-expansion at `expansion/1.18.0`
- Primary development branch `project-development`
- Initial Zero to Hero feature branch `feature/universal-zero-to-hero`
- Ubuntu under WSL2 with ARM GCC 14.2.1 and 12 parallel build jobs

## Universal ability design

1. Make every ability work on any Pokémon wherever technically practical.
2. Preserve canonical behavior for native holders whenever possible.
3. Preserve each Pokémon's species identity.
4. Do not automatically optimize abilities around the recipient's strongest stats or moves.
5. Keep detrimental abilities such as Truant, Slow Start, and Defeatist detrimental.
6. Keep situational abilities situational.
7. Keep weather, terrain, move, and item requirements meaningful.
8. Give non-native recipients an equivalent mechanical benefit from species-specific transformations without requiring thousands of new sprites or forms.
9. End ability-generated transformations when the originating ability is lost unless explicitly designed otherwise.
10. Keep ability descriptions accurate to the implemented mechanics.
11. Make future randomization deterministic and consistent across save and reload.
12. Obtain director approval for gameplay balance decisions.

## Development workflow

- Check the working directory, branch, and Git status before editing. Work on dedicated feature branches and preserve all existing user changes, including uncommitted work.
- Require explicit approval before committing, pushing to GitHub, merging into `project-development`, or performing any destructive Git operation.
- Inspect the actual source before implementing changes. Follow existing engine conventions and test framework patterns. Prefer centralized, maintainable solutions over duplicated special cases.
- Do not silently change unrelated mechanics.
- Perform routine inspection, edits, test creation, compilation, and debugging yourself. Avoid asking the director to copy code, run routine commands, or relay compiler output when you can do it directly.
- Iterate until the assignment is complete or a genuine blocker requires input.
- Cover distinct execution paths and meaningful edge cases. Avoid redundant tests.
- Investigate failed assertions before deciding whether production code or tests are wrong. Never remove or weaken existing tests just to make the suite pass.

## Build and automated QA

Run applicable commands from the repository root.

| Purpose | Command |
| --- | --- |
| Whitespace validation | `git diff --check` |
| Targeted Zero to Hero tests | `make check -j12 TESTS="Zero to Hero"` |
| Targeted Forecast tests | `make check -j12 TESTS="Forecast"` |
| Full regression suite | `make check -j12` |
| Production ROM build | `make -j12` |

Record unexpected and known failures, compiler warnings, memory usage, and
ROM size where relevant. Only report tests as passing after executing them
successfully. Leave manual emulator testing to the project director.

Before large builds check free bytes and inodes on the project filesystem
and /tmp, available RAM and swap. Prefer fresh isolated project workspaces
and project-local TMPDIR. Preserve existing builds, archives and failure
evidence. Do not clean or relocate them without director approval.

### Clean isolated builds

A clean dependency scan can miss the generated mining headers. In the
isolated root generate them explicitly before the build. Use TEST=1 for
tests or TEST=0 for production, matching the subsequent build.

```sh
make -j12 TEST=1 src/data/mining_minigame/enums.h \
  src/data/mining_minigame/objects.h src/data/mining_minigame/tile_data.h
```

If the scan already missed them, preserve the failed log, generate the
headers and run `touch -c src/mining_minigame.c` **only in that isolated
copy** to refresh dependency discovery. From that root run
`sha256sum --quiet -c "$evidence/source-inputs.sha256"` against the original
pre-build input manifest in the external evidence directory. Stop on any
byte mismatch. Resume the matching build with a fresh log and repeat the
input check. Step 204F verified this recovery for both configurations.

## Manual QA scope

The director tests one subtest at a time. Give the setup, action and expected
observable result for the current subtest, then wait for the director's
observation before moving on.

- Number independently selectable QA matches sequentially by picker position,
  with no subletters. Battle Scene repeats may reuse the same number with
  explicit ON/OFF labels.
- Aim for roughly four to eight meaningful manual scenarios for an ordinary
  ability. This is a flexible guide with no minimum or maximum. Explain what
  justifies extra scenarios, such as complex interactions, visible changes,
  newly discovered defects or gaps in automated coverage.
- Require representative manual checks of the core ability, significant native
  species behavior, visible graphics and menu changes, and confirmed defect
  reproductions wherever practical. Passing graphics buffer checks alone
  cannot establish what appears on screen.
- Use permanent automated tests for exact arithmetic, detailed lifecycle
  permutations, internal state, multiple battler positions, AI behavior, generation-specific
  rules and unchanged systems that already passed validation. Keep all
  automated regression requirements in force.
- After a correction, retest the affected behavior and any interactions at
  risk. Carry forward unrelated manual passes. Reuse a suitable authorized
  QA build when it contains the changes under test and avoid extra builds
  that would add no meaningful coverage.
- On a dedicated disposable save, prefer running from a trainer battle
  once required observations are complete. The director confirmed this
  counts as a loss and returns the player to a Pokémon Center with a
  healed party. Account for loss-related side effects and restore any
  intentionally weakened fixture HP before the next relevant subtest.
  Wait for required opponent replacements, victories or other outcome
  checks before ending the battle.
- Include a reliable powerful cleanup move when opponents must be defeated
  for the test. Against Roxanne, a multihit move can finish Nosepass
  despite Sturdy. Other fixtures can leave those slots free.
- A007 covered six scenarios in 28 subtests on one disposable build with
  zero observed defects. See [Zen Mode and Rage Mode](docs/zen-rage-mode.md).

## Ability and gimmick QA

- Use the verified external QA Builder v2.1 for A007. Keep v2, its
  historical fixtures and outputs intact.
  Read `~/projects/rom-builds/qa-builder-v2.1/README.txt`. Keep `a005.json` and
  the validated A005 QA1 output intact. Prepare a separate external JSON
  configuration for each new roster. From the verified project root run
  the following with `--check` first, then without it for an authorized
  build using a different fresh directory.
  `python3 -B ~/projects/rom-builds/qa-builder-v2.1/build-qa-v2.py CONFIG_JSON NEW_EXTERNAL_DIRECTORY`.
  Check-only addresses are predictions. Use only final linked symbols
  for patching. See the [reviewed reference profiles](docs/zen-rage-mode.md#disposable-qa).
  Check the linked manifest against the approved party, Box 14 slots, stock,
  optional keys and expected abilities. Both builders include tracked working
  edits and reject untracked nonignored inputs.
- Use a dedicated post-starter battery save for each QA ROM. Before testing
  high-level Pokémon in battle, have the director manually enable all eight
  badges on that save to avoid disobedience. Never automate badge granting.
  Keep a pre-key checkpoint. Test persistence by closing mGBA completely and
  reopening the same ROM with Continue.

A004 Forecast passed 45/45 targeted tests, full regression with zero unexpected
failures and owner checks 190.1–190.9. See `docs/forecast.md` for coverage,
measurement limits and the separate GIM-001 doubles preview issue.

- Keep production gates and species assignments intact. Use a separate save
  and label gameplay evidence by ROM. Forecast RC1 is production, QA1 changes
  first ability slots only and QA2 also permits player Max activation outside
  flagged battles and treats the Tera Orb as charged.
- QA Builder v1 remains a supported fallback for gate and ability overrides
  without roster generation. Read `~/projects/rom-builds/gimmick-qa-v1/README.txt`.
  From the verified repository root run `python3 ~/projects/rom-builds/gimmick-qa-v1/build-gimmick-qa.py NEW_EXTERNAL_DIRECTORY SPECIES_NAME=ABILITY_NAME`.
  Supply one pair per approved base form or omit pairs for just the gate changes.
  Use a fresh directory. The builder copies tracked working files without Git.
- Preserve the build output and offset checks. Run `sha256sum -c qa.gba.sha256`
  in the output directory. Verify the exact overrides and unchanged alternate
  forms. Never use a QA ROM as a production milestone.
- Recheck key items, held items, form eligibility, selection priority and usage
  restrictions each revision. Test Tera before adding the Dynamax Band when
  Max takes priority. In doubles compare the ally's first preview with the
  reopened menu and actual action. Record discrepancies separately.

## Assignment completion reports

- For every assignment, save a comprehensive, self-contained UTF-8 plain-text
  report outside Git in `~/projects/reports/MM.DD.YYYY/`. Use the current
  `America/Los_Angeles` date and create the directory if needed. Request sandbox
  approval when needed. Continue maintaining permanent project documentation
  in the repository.
- Find historical reports recursively, including files at the reports root.
  Keep all reports permanently. Never rename or relocate an existing report
  without explicit director approval.
- Use a unique descriptive `.txt` filename with the ability or feature identifier,
  assignment purpose and revision number where applicable. Never overwrite a
  report. Create the file exclusively and increment the revision on collision.
- Write for the project's external design and review assistant. Include relevant
  implementation details, design decisions, validation results, bug findings,
  unresolved issues, artifact paths, Git status and recommended next steps.
- Separate verified results from assumptions and recommendations. Identify any
  decisions made without explicit director approval and any authorization still
  required before proceeding.
- Do not print the full report in the terminal. Return a concise completion
  summary, report filename, absolute Linux path and Windows-accessible WSL path.

## Planned roadmap

The project director may approve or revise this roadmap.

| Version | Milestone |
| --- | --- |
| v0.0.1 | Development environment |
| v0.0.2 | Baseline ROM and repository |
| v0.1.0 | Comprehensive Ability Overhaul |
| v0.2.0 | Independent seeded ability randomizer |
| v0.3.0 | Universal move overhaul |
| v0.4.0 | Move randomizer |
| v0.5.0 | Encounter randomizer |
| v0.6.0 | Trainer randomizer |
| v0.7.0 | Nuzlocke engine |
| v0.8.0 | Anti-grind and quality-of-life features |
| v0.9.0 | Items and battle gimmicks |
| v0.10.0 | Run tracking |
| v1.0.0 | First complete release |

## Storage and retention

- Before and after development or maintenance, record Linux allocation, free
  blocks and inodes on the project and temporary filesystems, available RAM
  and swap, allocated and apparent sizes of `~/projects` and
  `~/projects/rom-builds`, Ubuntu VHDX length and Windows free space on C
  and connected D and E drives. Estimate peak needs and recheck space before
  large operations. Review capacity first if C has less than 50 GB free.
  Linux space recovery does not guarantee Windows host recovery. WSL
  compaction requires separate director approval and manual execution.
- Permanently preserve development reports, Git history, integrated milestone
  ROMs and checksums, milestone QA ROMs and saves, final milestone regression
  results, essential toolchain and build metadata and unique diagnostic evidence.
  Keep all necessary uncommitted source recovery material until safely integrated.
- Keep the latest two accepted complete environments and the active assignment
  environment. Document any additional complete environment needed for a
  specific unresolved dependency or investigation.
- Prefer one fresh, isolated authoritative build environment per assignment.
  Use bounded incremental diagnostics where practical. Avoid duplicating
  entire source and object trees for each variation. Preserve decisive
  before-and-after evidence. Never reduce source isolation, test reliability,
  failure evidence or regression coverage to save space.
- After each acceptance, review superseded environments promptly. Prepare
  compact evidence, preferably on D in project storage, and exact nonoverlapping
  retirement proposals. Do not retain or archive full historical builds by
  default. Record paths, allocations, dependencies, verified hashes, replacement
  mappings and recovery instructions. Distinguish historical citations from
  active dependencies. Preserve patches, untracked contents, manifests, unique
  fixtures and logs, and regression comparisons.
- Before proposing retirement, reconstruct each source state in isolation from
  its exact Git base, tracked patch, untracked inputs, modes and configuration.
  Verify against the original input manifest and verify retained evidence and
  path mappings. Matching source bytes alone cannot prove byte-identical
  executables. Exclude unresolved states, dependencies and unique binaries.
- Refresh and verify independent E backups at integrated milestones and before
  major retirement. Verify required base objects, source inputs and recovery
  dependencies. Prefer compact incremental supplements when the verified chain
  supports them. Avoid routine full project archives and WSL exports. Never
  overwrite a backup or remove the only verified recovery copy. Require E for
  independent backup and retirement verification. Ordinary development may
  proceed with E disconnected.
- Never automatically delete or overwrite development evidence. Obtain explicit
  director approval for each exact deletion set. Immediately before retirement,
  revalidate sources, backups, hashes, paths, links and retained dependencies.
  Stop on any drift.
