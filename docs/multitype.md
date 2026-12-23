# A005 Multitype

Step 197A implements the director-approved rules on
`feature/ability-005-multitype`. The ability ID is 121 and the AI rating is 8.

## Item and type rules

Arceus keeps its species forms. For other holders, `GetMultitypeType` in
`src/pokemon.c` uses the Arceus held-item table as the exact allowlist.
Each of the 17 Plates and 17 corresponding generic Z-Crystals replaces
both type slots. Normalium Z, signature crystals, unrelated items and an
empty slot leave the species pair intact. The summary uses the same lookup.
Changing the item does not rewrite nonnative species, stats or moves.

The holder's own qualifying item is protected. The raw ID establishes
typing and protection even in Magic Room or under Embargo. The effective
hold effect separately determines the Plate power bonus and Judgment.
A crystal can make a holder Fire while ordinary Judgment remains Normal.
Existing Arceus and general crystal transfer rules still apply.

## Timing and ownership

- Entry and candidate simulation start with the item pair before hazards.
  A real transfer can establish the pair during battle. Suppression changes,
  weather and turn boundaries do not reapply it.
- Soak, Magic Powder and targeting the holder with Reflect Type fail.
  Conversion, Conversion 2 and using Reflect Type can replace the pair.
  Burn Up and Double Shock can leave a typeless holder. The independent
  added type and Roost's temporary filtering follow normal rules.
- The battle-only `multitypeOverridden` bit records when a move has changed
  the pair. Refreshes preserve those edits during ordinary Max and on
  retention or loss through form changes. Otherwise genuine forms supply
  their own pair and ability. Switch, faint and Transform clear the bit.
  Transform and Imposter copy a snapshot without reapplying the user's item.
- Ordinary Tera takes defensive precedence. Stellar reads the underlying
  types. Two five-bit party fields remember the pair at activation across
  switches. They share the existing battle allocation with Forecast's
  separate field. No save data is added.
- Native stale-form recovery on item refresh or battle start requires a
  permanent non-Multitype ability that matches the Normal form at the same
  valid slot. Cross-form slot conflicts require a future randomizer policy.
  Battle-only ability changes cannot normalize stored species.

## Validation

Run `make check -j12 TESTS="Multitype"` and `make check -j12 TESTS="Forecast"`.
The Multitype tests cover the item table, transfer directions, independent
damage effects, type edits, hazards, forms, revival, Tera controls and AI
projections. The summary description “Matches Plate or Z-Crystal.” measures
144 pixels with FONT_NORMAL in the 18-tile summary window.

Future manual checks should use a separate save and an authorized build.
Compare the summary after each item change with entry hazard damage and the
battle type display. Check ordinary and Stellar Tera before adding the
Dynamax Band where Max has priority. In doubles compare the first ally
preview, reopened menu and actual action. Keep evidence separated by ROM.
