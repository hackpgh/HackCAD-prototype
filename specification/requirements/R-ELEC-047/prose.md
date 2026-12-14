**Requirement.** Every milled board and proto board can be printed as a build sheet. It shows the board at true size twice: the top with its parts, and the underside mirrored left to right, as it looks while soldering. Names on the mirrored side stay readable.

Next to the views are the lists:

- **Assembly order**: jumpers first, then sockets, resistors, diodes and LEDs, switches, sensors, and then everything else from low to high. For the night light: J1, U1, R1, R2, D1, S1, LDR1.
- **Jumpers and wires** with length in inches and millimetres, and colour.
- **Strip cuts**, on stripboard.
- **Drill sizes**: for the night light 12 holes of 0.9 mm (parts and jumper) and 30 of 1.0 mm (headers).
- **Parts to buy**.

The sheet prints at 100% on Letter or A4 and can be saved as a PDF. A 50 mm bar lets the member check the printer. A board larger than the paper is spread over pages with overlap marks. If connections are still open, the sheet says how many. Empty lists are left out.

**Rationale.** A printed underside stops a member from soldering the wrong pad, and the jumper list shows beforehand whether the wire is in stock (SRC-21#p13, SRC-21#p16). "Low parts first" alone would put the tall sockets late, but the tutorial fits U1 second; the order by class gives the tutorial's result. Overlap and bar size are assumed.

**Verification.** Core tests compare the lists and measure the PDF. A shell test does step 11 of the tutorial, and one printout is measured by hand.
