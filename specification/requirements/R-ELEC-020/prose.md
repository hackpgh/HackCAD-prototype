**Requirement.** Choosing Link a KiCad file reads a `.kicad_pcb` file and adds it as a read-only board: outline, thickness, holes, parts with position, rotation and side, and the connectors at the edge as ports. It uses the same common form as a drawn board, so cases and assemblies treat them alike.

- Files of the current and the previous major KiCad version are read: 10 and 9 when this was built. Other versions are refused with the version found and the advice to link a STEP export.
- A part's body is its STEP model if that file is on the computer. Otherwise it is a box from its courtyard, with a height from HackCAD's library or 2 mm, marked "estimated".
- From a STEP export, the largest flat solid is the board, its through holes are the holes and the other solids are the parts.
- The project remembers the path, a content hash and the last loaded board. It therefore opens on a computer that does not have the KiCad file.
- A damaged file, or one whose board outline is not closed, is refused with the place, and nothing is added.
- What is in the file but not taken over is named with its kind and its place, for example a loose line on the outline layer, an unknown layer, a copper area or a 3D model that is not on this computer. Missing 3D models come last, for the list ends after 200 things and a large board can miss a model for every part.
- The file is read by a process of its own with limits on size, depth and counts. Above 400 pad holes none of them is cut into the 3D board, and above 20,000 pieces the traces are left out; both are said.
- The parts of a linked board do not join the project's netlist, so they cannot be wired here. Make a copy (R-ELEC-022) brings them in.
- Like a drawn board, a linked one is not offered on a mounting plate.

The board has a violet chip "Linked · KiCad" with a lock. Any attempt to edit it answers "This board comes from KiCad. Change it there, or click Make a copy."

**Rationale.** Members who order factory boards use KiCad, and its file format changes between versions, so support is limited to two and STEP is the fallback (SRC-15#p61). The reader is written in the project: the format is plain text, and only a small part of it is needed. The chip is violet as in SRC-19#p5, although SRC-16#p9 keeps violet for reference overlays only. The 2 mm height and 3 mm edge distance are assumed.

**Verification.** Core tests read sample files of both versions, a STEP export and broken files. A shell test links the handheld board as in step 2b. The sample files were written for the tests from the public description of the format; the repository holds no file of somebody else. By hand, 39 demo boards that KiCad itself saved (branches 9.0 and 10.0 of its source, 2027-01-01) were compared with what an independent script finds in them: 38 are read, with the same outline, holes, pads and sides; one is damaged as published and is refused.
