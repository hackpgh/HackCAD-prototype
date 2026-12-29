**Requirement.** A member draws a trace from pad to pad with bends between. A trace belongs to one net and one copper side, and keeps the width of the rules. Hand-drawn traces are locked, which means that automatic tools never move them; any trace can be locked or unlocked. Segments can be dragged, bends added, and a net deleted or re-routed. Each of these is one undo step. A trace to a pin that is on no net asks first whether to connect it.

Moving a part leaves its traces where they are, and the connections that are now open show as airwires again. Traces that stretch with the part, and jumpers, come with route assist (R-ELEC-012, R-ELEC-018).

A connection counts as made when copper, vias or jumpers join its pins. The rest are drawn as dashed blue airwires.

Design check lists errors with their place and values:

- copper of different nets closer than the clearance;
- a trace narrower than the bit allows;
- a drill hole closer than 1 mm to the edge or 0.5 mm to another hole;
- a part or pad beyond the outline, or two parts overlapping on one side;
- copper in a keep-out area;
- a hole without copper through a trace, via or pad;
- a surface pad on a side that has no copper.

Open connections are counted separately. A finished board reads "0 errors · 0 unrouted".

**Rationale.** Manual editing stays first class: it is the fallback whenever automatic layout disappoints (SRC-28#p14, SRC-15#p62). The hole distances are assumed values for 1.6 mm copper-clad board.

**Verification.** Core tests build small boards with one fault each. A shell test routes a net by hand and reads the result line.
