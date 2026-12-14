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
