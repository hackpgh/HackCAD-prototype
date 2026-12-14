**Requirement.** If the project has plates, each body is written at its place and orientation on its plate. Without plates, bodies are placed side by side. Bambu Studio gets all plates in one file. PrusaSlicer works with one bed per file here, so it gets one file per plate, such as `flying-toaster-plate-2.3mf` (assumed, to be confirmed with the current PrusaSlicer). HackCAD looks for both programs, proposes the one that matches the chosen printer, and lets the member choose another. "Save and open" starts it with the finished files. If it is missing or does not start, the file is kept and the message says where.

**Rationale.** The plate layout made in HackCAD must not be lost on the way to the slicer (SRC-24#p24, step 23).

**Verification.** GoogleTest on positions, Qt Test with a stand-in slicer, and a manual check.
