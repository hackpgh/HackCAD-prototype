**Requirement.** Choosing Link a KiCad file reads a `.kicad_pcb` file and adds it as a read-only board: outline, thickness, holes, parts with position, rotation and side, and the connectors at the edge as ports. It uses the same common form as a drawn board, so cases and assemblies treat them alike.

- Files of the current and the previous major KiCad version are read. Other versions are refused with the version found and the advice to link a STEP export.
- A part's body is its STEP model if that file is on the computer. Otherwise it is a box from its courtyard, with a height from HackCAD's library or 2 mm, marked "estimated".
- From a STEP export, the largest flat solid is the board, its through holes are the holes and the other solids are the parts.
- The project remembers the path, a content hash and the last loaded board. It therefore opens on a computer that does not have the KiCad file.
- A damaged file is refused and nothing is added.

The board has a lock and a violet chip "Linked · KiCad". Any attempt to edit it answers "This board comes from KiCad. Change it there, or click Make a copy."

**Rationale.** Members who order factory boards use KiCad, and its file format changes between versions, so support is limited to two and STEP is the fallback (SRC-15#p61). The reader is written in the project: the format is plain text, and only a small part of it is needed. The chip is violet as in SRC-19#p5, although SRC-16#p9 keeps violet for reference overlays only. The 2 mm height and 3 mm edge distance are assumed.

**Verification.** Core tests read sample files of both versions, a STEP export and broken files. A shell test links the handheld board as in step 2b.
