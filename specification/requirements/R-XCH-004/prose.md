**Requirement.** A 3MF file holds one object per body, in millimetres, with its name, filament slot and colour. A body without a slot uses slot 1. A face with its own colour, such as embossed letters, keeps it without becoming a separate object. The slicers paint at most 16 slots, so a face in a higher slot keeps its body's slot, and the export says so. The slots are written the way the chosen slicer (Bambu Studio or PrusaSlicer) reads them, because the two differ. Colours are also written in the standard form for other programs. The file records the project name and app version, but no path or member name.

**Rationale.** The slot for each body and face is what saves members from colouring the model again in the slicer (EX-3, P3-1).

**Verification.** Reading the file back with HackCAD's own reader of the zip and its XML, as a slicer would, and opening it in both slicers. Outside the tests, `unzip -t` and `xmllint` find the archive and every XML part well formed.
