**Requirement.** A placed part is a reference to its source and a position. It holds no geometry of its own, so a change to the source appears at every place.

- The assembly solver must store an instance as a source reference (part, library component, board, linked file or sub-assembly), a position and rotation, a size choice where the source has one, its insert mode and its name.
- The assembly solver must show a change to the source in all of its instances after the next rebuild, with their positions unchanged.
- The assembly solver must not copy geometry into the document for an instance.
- The assembly solver must keep an instance whose source cannot be found, with its position and joints, and must report it as missing.
- The document store must make inserting, moving, renaming and deleting instances undoable, and must remove the joints of a deleted instance in the same step.

**Rationale.** "Instances hold only a transform and a source reference, keeping large assemblies light" (SRC-15#p45).

**Verification.** GoogleTest compares positions and geometry after an edit, and reads the saved file. Editing one side plate changes both plates of the gantry.
