**Requirement.** STEP files (AP203, AP214 and AP242) come in at true size, whatever units they use. An inch or a degree that is written without its dimensions, as connector makers do, counts too. An assembly becomes one part per distinct product, with names and colours, and each occurrence is placed as in the file. The import is a single step that can be undone, and new features can be built on the part; its original history is not in the file. The geometry is stored in the project, so the original file is no longer needed. A file that cannot be read changes nothing and gives the reason; if only some faces fail, their number is reported and the member decides. Reading happens in the background and can be cancelled. Small gaps are repaired; a body that stays open is marked as a surface.

Until assemblies exist (stage S12), the occurrences are separate bodies at their positions, each with its own "Import" step in the part of its product; the geometry of a product is stored once. After that they become instances. The kept geometry is not trusted either: it is checked in full before the kernel gets it, because somebody who alters it can make a fitting checksum. AP203 is assumed, because many older files use it.

**Rationale.** Members move from Fusion with STEP geometry; their feature history is not needed (EX-2).

**Verification.** GoogleTest with sample files.
