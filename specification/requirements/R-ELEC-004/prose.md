**Requirement.** A part dragged over a proto board snaps to the holes. While it moves, every hole under its legs shows whether it is good (green ring with a tick) or bad (red ring with a cross).

A position is not allowed, and the drop is refused, when:

- a leg is off the board;
- a hole is already in use;
- a two-row part such as a chip does not straddle the centre channel;
- its legs do not match holes 2.54 mm apart, as with a USB-C socket or a barrel jack: such a part needs an adapter board;
- the leads of a two-lead part are too short or too long for the two holes;
- two legs that must stay apart land in holes that are joined, so the part would be shorted.

The ghost then turns red and one sentence says why: "Both leads of R1 are in column 18, so it does nothing." The marks follow the pointer within 50 ms.

Resistors, diodes and other two-lead parts stretch: the second lead can go to any hole within the part's shortest and longest lead span. The span is shown, for example "R1 · 4 holes" from column 18 to column 22. Parts can also be picked from the list Not on the board yet, which empties as they land. The panel confirms the result, for example "All 30 legs land in free holes".

**Rationale.** Standing a resistor in one column is the most common breadboard mistake, and catching it before the drop worked best in the tutorial review (SRC-21#p16). The 50 ms figure is assumed.

Three limits are known. Holes under the body of a part are not blocked, only the holes its legs use. A part that joins two nets by standing in one column with another part is not refused: the board marks it as an extra connection and the panel names both nets. On a stripboard a part with two rows of legs across the same strips, such as the Nano, counts as shorted until each of those strips is cut between the rows with **Cut strip**. The shortest and longest lead spans of the resistor, the LED and the photoresistor are our own judgement.

**Verification.** Core tests try each reason with a Nano, a resistor and an LED. Shell tests replay steps 2 to 4 of the night light tutorial.
