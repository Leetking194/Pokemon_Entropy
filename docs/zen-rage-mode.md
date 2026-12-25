# A007 Zen Mode and Rage Mode

Step 204F validated `feature/a007-zen-rage-mode`. Integration and archival
are pending. Both summaries read “Mysterious changes at half HP or less.”

Zen Mode keeps ID 161. Rage Mode starts the Entropy extension at 320,
the exclusive Gen 9 boundary. All previous IDs and generation boundaries
remain intact. The engine has 321 IDs and 318 defined gameplay abilities
after excluding None and placeholders 314 and 317. Both allow ordinary
copying and Trace. Generation 7 and later ability data prohibit swapping,
suppression and overwriting. Both retain the Imposter restriction flag.

## Regional and universal routes

Unovan Darmanitan uses Zen Mode. Galarian Darmanitan uses Rage Mode.
Only the Galarian Standard and Zen hidden slots (index 2) changed from
161 to 320. Matching holders use canonical forms, stats, types and animations.
Opposite-region holders use the universal route from Standard. A native
form losing eligibility returns to Standard before universal calculation.

A living holder with a lasting effective ability activates when
`maxHP > 0 && 2u * currentHP <= maxHP`, using current scaled HP. Healing
above half or losing the effective ability releases the mode. Evaluate
after a complete move including all strikes, recoil, drain and immediate
recovery, after each settled residual event and after entry hazards and
entry effects resolve. Check actual survivors and occupants. A transient
crossing alone has no effect. Reevaluate acquisition and restoration at
settled checkpoints. Dynamic Speed ordering applies to remaining actions
where supported, respecting priority and Trick Room. Switches and fainting
clear state. Baton Pass transfers none. Revival and reentry evaluate anew.

### Virtual base stats

Sum the current genuine form's six natural base stats including HP. Clamp
outside the table to the nearest endpoint. Interpolate linearly between
knots and round the final bonus B to nearest, halves up. Rounding the
decrement first gives the wrong result at ties.

| BST | 200 | 250 | 300 | 350 | 400 | 450 | 480 | 500 | 550 | 600 | 650 | 700 | 750 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B | 150 | 130 | 110 | 95 | 80 | 67 | 60 | 55 | 42 | 30 | 20 | 10 | 5 |

Use integer division in the allocations below.

- Zen sacrifices `min(S - 1, 40, (40 * S + 47) / 95)` from positive natural
  Speed S, leaving at least 1. Split B plus the sacrifice equally between
  Defense and Special Defense. Give the odd point to the lower natural
  defense, favoring Defense on a tie. Both offenses stay unchanged.
- Rage gives `O = (B + 1) / 3` to the stronger natural offense and B − O
  to Speed. Equal offenses share O with any odd point going to Attack.
  Both defenses stay unchanged.

Each route gains exactly B without changing HP or maximum HP. Wide bases
can exceed 255. Rebuild from natural inputs with normal level, nature,
IV, hyper-training, EV and applicable friendship rules. Preserve independent
Guard Split, Power Split and Speed Swap replacements, Power Trick routing
and stat stages. Haze clears stages independently. Saved stats stay intact.

## Typing and presentation

Activation adds Psychic for Zen or Fire for Rage in slot three. Preserve
the first two slots. If any slot already contains the grant, leave all
slots alone and claim nothing. Otherwise replace the previous addition.
Three existing BattlerState padding bits distinguish inactive and each
active mode with or without ownership. Release removes only a still-owned
matching third type before clearing identity. There is no type history.

The most recent successful effect wins. Trick-or-Treat or Forest's Curse
can displace a grant. Successful independent replacement relinquishes
ownership even for equal values. Failed changes and previews leave it alone.
Soak and Magic Powder can replace typing. Burn Up can remove granted Fire.
Double Shock leaves unrelated grants intact. Stats persist through type loss.
Only fresh activation can reclaim the slot. Universal sprites stay unchanged.
Popups and triggered/ended messages occur on edges. Battle Info shows the
current effective addition, including replacements.

Ordinary Tera displays and defends exclusively as its Tera type. Mode
changes still update underlying STAB. Water Tera Garchomp has Dragon,
Ground and Water STAB at 1.5× and adds Fire at 1.5× during owned Rage.
Fire Tera instead goes from 1.5× to 2× and back on release. Stellar
defends with current underlying typing, displays the distinct addition
and uses current membership for STAB without renewing spent boosts.
Ordinary post-Tera move restrictions and Forecast and Multitype policies
remain intact.

## Copies, forms and AI

Ordinary copying evaluates the recipient's bases, HP and eligibility.
Successful Transform and Imposter clear old ownership before copying live
non-HP stats, types, stages, moves and ability. The snapshot has no mode
ownership or independent HP cycle and survives source departure until
true switching. Failed copies preserve the user's state.

Ordinary Dynamax preserves the live view, temporary ability, snapshot,
independent replacements and displaced typing through entry and expiration.
Actual HP crossings still apply to eligible holders. Genuine Mega and
Gigantamax changes release outgoing contributions on ability replacement
and use the new form's natural properties. Evaluate a newly acquired mode
afresh. A continuous retained mode recomputes from new bases, avoids
natural duplicates and preserves a distinct independent addition or empty
slot without reclaiming it. Apply the same distinction on form restoration.

Both ratings are 5. The contextual acquisition score adds 2 for a living,
untransformed low-HP recipient. AI uses live stats, Speed and effective
types. Replacement scoring applies hazards before projecting surviving
candidates after modeled healing. Projections respect known abilities,
suppression and items, restore scratch state and spend no Stellar boosts.
A repeated plain attack estimate adjusts subsequent hits across settled
HP bands, including modeled Wish. The crossing hit uses prior properties.
No transition occurs between strikes. This approximation cannot predict
every reaction, doubles action sequence or switch choice.

## Disposable QA

QA Builder v2.1 resolves constrained symbolic aliases such as
`ABILITY_RAGE_MODE = ABILITIES_COUNT_GEN9` against ARM constants. It
rejects unknown or cyclic definitions. Check-only uses pinned A005
references for 320 entries or the reviewed 204D test ELF and source
inventory for 321. It verifies ABI, symbols, table bounds, names, metadata
and slots. Missing or stale evidence fails closed. New extensions require
reviewed profiles. Preserve the original v2 toolkit and historical fixtures.
Preview addresses never authorize writes. The full builder derives offsets
from its own linked ELF and checks the ROM before and after patching.

The director passed 6/6 scenarios and 28/28 subtests on one disposable
QA1 build with zero observed gameplay or visual defects. Checks covered
Zen activation and healing, Rage after hazards and type displacement,
both regions, Water and Stellar Tera, copied Dynamax and an AI replacement.
This last observation cannot establish every scoring decision. RC1 received
automated and linked-image checks only.

## Validation and production evidence

ENG-011 was test-worker EWRAM carryover. Reset transformed personalities
and shininess at each battle trial while retaining within-battle metadata
and all assertions. All six Transform palette cases passed.

Of 6,461 results, 6,043 passed, including 83 new permanent passes.
The native Zen timing title changed from end-of-turn to settled damage.
All historical classifications were retained, including 18 known failures,
7 expected failures, 2 intentional crashes and 391 TODOs. Zero unexpected
failures. No production QA overrides or roster handlers.

Production used 27,077,424 ROM bytes before padding, up 5,128 over A006
and 14,624 over the original expansion. EWRAM 226,724 and IWRAM 28,016
bytes were unchanged. No persistent structure growth. Static measurements
provide no runtime stack or heap guarantee.

Under `~/projects/rom-builds/` the verified SHA-256 values are

- `entropy-v0.1.0-dev-a007-rc1.gba`
  `2a2bc64f5144aad838e717993232ceb6398f7cfdc159f818b779c4703cc673b6`
- `entropy-a007-rc1-logs/SHA256SUMS` (56 entries)
  `642808f3bee2fad8ab48c807265f214d7964d7e9f7b70bb96ebf71407ad234c1`
- `entropy-a007-qa1/qa.gba`
  `71bf27c35f725dd1b751f97cb6920f56155b897e3e251f496ee111cf886991c9`

## Next engineering assignment

After integration, before A008 Stance Change, separately investigate live
numerical stats alongside stage indicators in L-button Battle Info. Consider
current/max HP if space permits. Preserve typing, effects, stages and
opponent information restrictions. Label raw live values distinctly from
stage-adjusted values and situational damage calculations. This work is pending.
