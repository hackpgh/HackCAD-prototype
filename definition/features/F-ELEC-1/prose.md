**Problem.** Members who need a factory-made board design it in KiCad. Their enclosure then has to be rebuilt by hand whenever the board changes, and measurements are copied twice.

**Change.** HackCAD links the KiCad file. The board arrives as a read-only reference with its outline, holes, parts and connectors, and it updates when the file is saved in KiCad. Cases, openings and joints built on it follow. The project says what changed each time. A member who wants to change the board in HackCAD makes a copy, which stops following KiCad.

Files from the current and previous major KiCad version are read. For anything else, a STEP export of the board works as the fallback.
