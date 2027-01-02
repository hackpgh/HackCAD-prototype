**Requirement.** The library offers four kinds of proto board, all with holes 0.1 in (2.54 mm) apart.

| Type | Size | Joined inside |
|---|---|---|
| Breadboard, full | 63 columns, 830 holes | five holes per column on each side of the channel; four rails |
| Breadboard, half | 30 columns, 400 holes | the same |
| Breadboard, mini | 17 columns, 170 holes | the same, without rails |
| Perfboard | 1–100 × 1–100 holes, 24 × 18 to start | nothing, every pad is separate |
| Stripboard | the same | one strip per row, along the columns |
| Bus-pattern board | 1–100 columns, ten rows | like a breadboard with rails, but soldered |

The two halves of a breadboard are 7.62 mm apart (from row e to row f), so a chip or an Arduino Nano can straddle the channel. Sizes outside the limits are refused, and the dialog keeps Add board disabled.

A project can hold several layouts of the same circuit. Each has its own placements and wires, and each starts with the circuit's parts listed under Parts to place. On a new breadboard the top + rail takes the main supply net and the top − rail the main ground net, when the circuit has them. Other rails have no net until a leg with a net is put into them or the member picks one under Power rails in the panel. A board that is added before the circuit has nets starts without them, and they are not filled in later. A proto board can be deleted; the circuit stays.

A layout that is made by Show as breadboard (R-ELEC-045) can be two to four full breadboards, one below the other. They are one layout, but no hole of one is joined to a hole of another. The Add board dialog offers single boards only.

**Rationale.** The map of joined holes is what makes the shorted-part warning, the hover help and the count of open connections possible. The breadboards are those of BusBoard Prototype Systems, from its data sheets BB830 Rev 7, BB400 Rev 7 and BB170 Rev 4.00 (checked 2026-12-28): hole counts, the place of the rail holes and rails that run through from end to end. The BB830 sheet gives no size in millimetres; 165.1 × 52.7 mm is measured from its drawing. Other makers split the rails of a full board in the middle; on such a board the two halves need a wire that HackCAD does not ask for. The bus-pattern board follows the data sheet SB400 Rev 4.00, without its two extra rails and the pads along its centre line. Perfboard and stripboard have the size of their holes, columns × rows × 2.54 mm. The size limits and the 24 × 18 start size are our own.

**Verification.** Core tests count holes and groups for each type and check spacing. A shell test adds a half breadboard through the dialog as in step 1 of the night light tutorial.
