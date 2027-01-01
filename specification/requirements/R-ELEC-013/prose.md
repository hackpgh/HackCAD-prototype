**Requirement.** The library has a ready-made controller board: D-pad, ABXY, Start, Select, an analog stick with its ADC, and a Raspberry Pi Zero 2 W. Its pins are mapped and its two copper layers are routed at 0.6 mm width and 0.4 mm clearance, with no errors and nothing open. Inserting it gives the member an own board to change, and its nets do not collide with nets already in the project.

HackCAD's board tool is meant for small boards. When a board has more than 50 connections, the panel suggests KiCad once. The member can carry on; Link a KiCad file opens Add board with that card chosen. The template is inserted from the card Game controller of Add board.

**Rationale.** Pin mapping and routing are the hardest part of the handheld for novices; starting from a finished board avoids both (UF-56). The sources say only "a board with many more nets" than the handheld's 22, so 50 is assumed.

**Verification.** A core test checks the shipped template in CI. A shell test raises a board above 50 connections.
