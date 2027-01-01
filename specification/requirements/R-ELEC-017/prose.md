**Requirement.** Promote turns a breadboard into a milled board or a perfboard in the same project. Rows, rails and wires are read as connections, and the new layout uses the same netlist. The breadboard is kept as it is.

One dialog asks for:

| Setting | Starts as |
|---|---|
| Board size | Fit to parts; or a stock blank such as 70 × 50 or 100 × 70 mm |
| Copper sides | Single-sided |
| Machine and bit | the CNC that is marked for circuit boards, and the finest V-bit of the space with a known tip width; the resulting trace rules are shown |
| Parts side | Bare side, soldered on the copper side |
| Priority | Fewest jumpers; or Smallest board |

Rails become named nets: GND, or the voltage of the supply pin on them, such as 5V or 3V3. If that is not clear, the dialog asks for a name.

Parts keep the arrangement they had on the breadboard, centred on the board. If the arrangement is larger than the board, it is drawn together along that direction, so that every part stays 2 mm inside the edge. Parts missing from the breadboard are put beside the others and listed. A blank that is too small is refused with the smallest size that works. Connections start as airwires, ready for Route assist or auto layout. A Nano in sockets gets 1.0 mm holes.

**Rationale.** The member tested this arrangement, so the board should still look like it (SRC-28#p13). The night light is about 74 mm long on the breadboard and the blank is 70 mm, so some drawing together is needed; how that is done is assumed, as is the 2 mm edge. Parts that end up overlapping are shown by the design check.

**As built (#129).**

- The machine is not stored with the board. It is only used to say when the board is larger than its travel; Mill this board asks for the machine again or takes the one that is marked.
- Smallest board acts only together with Fit to parts: it draws the parts together as far as they do not touch. A blank is not tried turned by 90°.
- Nets that the breadboard joins can get another name, and a wire of the breadboard then shows that name; no wire, part or hole of it changes.
- A rail name that exists gets a number when HackCAD chose it, such as "GND 2", and is refused when the member typed it.
- No auto layout follows yet (#131).
- The library has no capacitor, so the test for a part beside the breadboard uses a second photoresistor.

**Verification.** Core tests promote the night light to both kinds of board. A shell test does step 7 of the tutorial.
