**Requirement.** A board drawn in HackCAD has an outline, one or two copper layers, silkscreen on both sides, and a drill layer. It is 1.6 mm thick unless the member says otherwise. More than two copper layers are refused. A board with one copper layer has it on the bottom, so that parts with legs stand on the side without copper.

- The outline is a rectangle with rounded corners (radius up to half the shorter side) or a closed sketch. Width, height and radius can be typed while dragging, with Tab between them.
- Parts come from the library with their footprint: pads, drills, silkscreen outline, pin numbers and names. Their position is measured from the board's centre to the middle of the part, for example X −92, Y 22, and is exact. For a control, such as a stick or a potentiometer, it is the middle of the shaft or lever, because that is where the opening of the case goes.
- A part can be on the top or the bottom. On the bottom its footprint is mirrored and its surface pads are on the bottom copper. It is drawn dashed while the top is shown.
- A connector whose middle is dropped within 3 mm of the edge turns to face outward and sits on the outline.
- Dashed guides appear when a part lines up with another to within 0.5 mm.
- Vias exist only on two-layer boards. Keep-out areas stay free of copper, and copper inside them is a design error.

The board appears in the tree with the CNC chip.

The library comes with 13 electronic parts: three controller boards, an LED, a resistor and a photoresistor, four controls, and three sockets for power. Their sizes come from the makers' data sheets, and each part names its sheet. The copper ring around a hole is HackCAD's own size where the sheet gives none. A size that no source states, such as the height of a Raspberry Pi Pico on its pins, is left out and asked for.

**Rationale.** The limit of two layers keeps the board tool small; larger designs use KiCad (SRC-15#p61). The centre as zero point follows from the tutorial's X −92 on a 220 mm board. The 3 mm, 0.5 mm and 1.6 mm values are assumed. Footprint collections are not copied, because of their licences and because their sizes would come without a source.

**Verification.** Core tests check the outline area, placement, mirroring and refusals. A shell test draws the handheld's board as in steps 3 to 5 of its tutorial.
