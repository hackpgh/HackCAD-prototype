**Requirement.** The library offers four kinds of proto board, all with holes 0.1 in (2.54 mm) apart.

| Type | Size | Joined inside |
|---|---|---|
| Breadboard, full | 63 columns, 830 holes | five holes per column on each side of the channel; four rails |
| Breadboard, half | 30 columns, 400 holes | the same |
| Breadboard, mini | 17 columns, 170 holes | the same, without rails |
| Perfboard | 1–100 × 1–100 holes, 24 × 18 to start | nothing, every pad is separate |
| Stripboard | the same | one strip per row, along the columns |
| Bus-pattern board | 1–100 columns | like a breadboard with rails, but soldered |

The two halves of a breadboard are 7.62 mm apart (from row e to row f), so a chip or an Arduino Nano can straddle the channel. Sizes outside the limits are refused, and the dialog keeps Add board disabled.

A project can hold several layouts of the same circuit. Each has its own placements and wires, and each starts with the circuit's parts listed under Parts to place. On a new breadboard the top + rail takes the main supply net and the top − rail the main ground net, when the circuit has them. Other rails have no net until something gives them one.

**Rationale.** The map of joined holes is what makes the shorted-part warning, the hover help and the count of open connections possible. The hole counts are those of common boards and are assumed, as are the size limits and the 24 × 18 start size. Some full-size breadboards have rails that are split in the middle; the library's is not.

**Verification.** Core tests count holes and groups for each type and check spacing. A shell test adds a half breadboard through the dialog as in step 1 of the night light tutorial.
