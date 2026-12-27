**Requirement.** The library ships with common softwood boards (1× and 2× sizes), sheets of 48 × 96 in (plywood, birch plywood, MDF and hardboard) and rough hardwood in quarters (4/4 to 12/4) in walnut, maple, oak and cherry. Each has its name, the size it is sold as, the size it really is, and where that size comes from. Examples:

| Name | Really is | Source |
|---|---|---|
| 2×4 | 1 1/2 × 3 1/2 in | PS 20 |
| 1×4 | 3/4 × 3 1/2 in | PS 20 |
| 2×6 | 1 1/2 × 5 1/2 in | PS 20 |
| 2×8 | 1 1/2 × 7 1/4 in | PS 20 |
| 2×10 | 1 1/2 × 9 1/4 in | PS 20 |
| 3/4 in plywood | 23/32 in thick | PS 1-19 |
| 3/4 in birch plywood | 0.71 in thick | SRC-23#p5 |
| 3/4 in MDF | 0.75 in thick | ANSI A208.2 |

A space or a member can correct a size to match their supplier, or add a stock; the value below stays available, so Reset returns to it. The order is: built in, then the space, then the member's own. What is entered for the space goes in at once, unless the space has turned approval on; then only somebody who may approve can change it, and others keep the size in their own library. While the shared folder is away, the last copy of the space's sizes serves. Sizes must be above zero. Cards always show the true size under the name.

A size is written as a fraction only when it is one: 23/32 in, but 0.71 in.

**Rationale.** The sizes were checked on 2026-12-25 against the published standards, and each entry names its own:

| Stock | Checked against | Result |
|---|---|---|
| Softwood 1×2 to 2×12 | [NIST PS 20-20](https://www.nist.gov/system/files/documents/2021/10/26/PS%2020-20%20Revsion%201%20October%202021.pdf), Table 3, dry | confirmed; the length of 96 in is a choice |
| Plywood 1/2 and 3/4 in | NIST PS 1-19, Table 10 | confirmed: 15/32 and 23/32 in |
| Plywood 1/4 in | NIST PS 1-19 | **not confirmed**: 7/32 in is the common value; the standard allows 0.219 to 0.281 in |
| Birch plywood 3/4 in | ANSI/HPVA HP-1-2024 | **not confirmed by a maker**: 0.71 in (SRC-23#p5) is inside the limits, which allow 0.703 in and more |
| MDF 1/4, 1/2 and 3/4 in | ANSI A208.2-2022 | confirmed, ± 0.005 in; sheets are often sold a little larger, 49 × 97 in |
| Hardboard 1/8 and 1/4 in | ANSI A135.4-2012, Table 2 | the nominal values; the standard allows 0.115 to 0.155 and 0.210 to 0.265 in |
| Rough hardwood 4/4 to 12/4 | NHLA rules, 2023 | thickness confirmed; boards come in random widths, so 6 × 96 in is an assumption |

A size that is not confirmed says so in the panel of the stock. The four kinds of hardwood are a choice, not a standard.

**Verification.** GoogleTest reads the shipped table and the files of a space and a member; Qt Test the cards and the panel. TC-M1 needs the rack of the shop and has not been done.
