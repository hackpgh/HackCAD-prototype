---
id: R-WOOD-001
title: Lumber and sheet stock with true sizes
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 1
source: [F-WOOD-1.C1, F-WOOD-1.C2, F-WOOD-1.AC1]
constrained_by: [A-LIB-1, A-UI-1, M-STOCK-1]
design: [SCR-WOOD-01.E1, SCR-WOOD-01.E6, SCR-WOOD-01.S2, SCR-WOOD-01.S3, SCR-WOOD-01.I3, SCR-WOOD-01.A1, UXR-WOOD-001]
hash: 46c9e8306ae6
pins: [specification@0.21.1]
---

C1: A-LIB-1 MUST hold each stock with: name, form (board, rough board or sheet), material, nominal and actual thickness and width, the lengths or sheet size sold, whether it has grain, and the source of its sizes.
C2: A-LIB-1 MUST ship softwood boards 1×2, 1×3, 1×4, 1×6, 1×8, 1×10 and 1×12 and 2×2, 2×3, 2×4, 2×6, 2×8, 2×10 and 2×12, in lengths of 96 in.
C3: A-LIB-1 MUST ship sheets of 48 × 96 in: plywood 1/4, 1/2 and 3/4 in, birch plywood 3/4 in, MDF 1/4, 1/2 and 3/4 in and hardboard 1/8 and 1/4 in; 3/4 in plywood has an actual thickness of 23/32 in, 3/4 in birch plywood 0.71 in and 3/4 in MDF 0.75 in.
C4: A-LIB-1 MUST ship rough hardwood boards in the thicknesses 4/4, 5/4, 6/4, 8/4 and 12/4 (1, 1 1/4, 1 1/2, 2 and 3 in) for walnut, maple, oak and cherry.
C5: A-LIB-1 MUST let a space or a member override the actual sizes of an entry and add entries, keeping the shipped value to return to.
C6: A-LIB-1 MUST refuse a size that is not greater than 0, naming the field.
C7: A-UI-1 MUST show the actual size under the name on every stock card.
V1: The shipped table matches its reference values, and overrides are kept apart from it.
<!-- file: TC-1.md -->
---
id: TC-1
title: Reference sizes
verifies: [C1, C2, C3, C4]
---

GoogleTest.

**Given** the shipped library,
**when** the entries of the table above are looked up, and 4/4 and 12/4 walnut,
**then** each actual size equals the table's to 0.0005 in, the rough boards are 1 and 3 in thick, sheets are 48 × 96 in, MDF has no grain and plywood has, and every entry names a source.
<!-- file: TC-2.md -->
---
id: TC-2
title: Local sizes
verifies: [C5, C6]
---

GoogleTest.

**Given** 3/4 in plywood,
**when** the space sets its actual thickness to 0.70 and then resets it, and a member tries 0,
**then** it reads 0.70, then 23/32, and 0 is refused naming "actual thickness".
<!-- file: TC-3.md -->
---
id: TC-3
title: Names and true sizes together
verifies: [C7]
---

Qt Test.

**Given** the Sheet goods shelf,
**when** the card of birch plywood 3/4 in is shown,
**then** it reads "Plywood, 3/4 in (birch)" and "actual 0.71 in", and the hover line reads "Sold as 3/4 in, really 0.71 in".
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Sizes match the shop
verifies: [C2, C3]
---

Manual, at HackPGH, before release.

Measure one piece of each stock on the rack with callipers in three places. Where the average differs by more than 1/64 in from the library, set the space's value and note the supplier.
<!-- file: prose.md -->
**Requirement.** The library ships with common softwood boards (1× and 2× sizes), sheets of 48 × 96 in (plywood, birch plywood, MDF and hardboard) and rough hardwood in quarters (4/4 to 12/4) in walnut, maple, oak and cherry. Each has its name, the size it is sold as, the size it really is, and where that size comes from. Examples:

| Name | Really is | Source |
|---|---|---|
| 2×4 | 1 1/2 × 3 1/2 in | SRC-15#p6 |
| 1×4 | 3/4 × 3 1/2 in | PS 20 |
| 2×6 | 1 1/2 × 5 1/2 in | PS 20 |
| 2×8 | 1 1/2 × 7 1/4 in | PS 20 |
| 2×10 | 1 1/2 × 9 1/4 in | PS 20 |
| 3/4 in plywood | 23/32 in thick | SRC-15#p6 |
| 3/4 in birch plywood | 0.71 in thick | SRC-23#p5 |
| 3/4 in MDF | 0.75 in thick | SRC-20#p4 |

A space or a member can correct a size to match their supplier, or add a stock; the shipped value stays available. Sizes must be above zero. Cards always show the true size under the name.

**Rationale.** PS 20 is the American Softwood Lumber Standard (dry, surfaced sizes). The remaining table values must be checked against PS 20 when the data file is written; 1/2 and 1/4 in plywood actual sizes (commonly 15/32 and 7/32 in) and the hardwood species list are assumed and to verify against the standard and the space's supplier.

**Verification.** GoogleTest reads the shipped table; Qt Test the cards.
