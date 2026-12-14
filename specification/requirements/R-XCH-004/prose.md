**Requirement.** A 3MF file holds one object per body, in millimetres, with its name, filament slot and colour. A body without a slot uses slot 1. A face with its own colour, such as embossed letters, keeps it without becoming a separate object. The slots are written the way the chosen slicer (Bambu Studio or PrusaSlicer) reads them, because the two differ. Colours are also written in the standard form for other programs. The file records the project name and app version, but no path or member name.

**Rationale.** The slot for each body and face is what saves members from colouring the model again in the slicer (EX-3, P3-1).

**Verification.** Reading back with lib3mf, and opening in both slicers.
