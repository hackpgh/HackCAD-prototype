**Requirement.** A placed part is a reference to its source and a position. It holds no geometry of its own, so a change to the source appears at every place.

- The assembly solver must store an instance as a source reference (a part of the project, also one that came from the library, or a sub-assembly), a position and rotation, its insert mode and its name. Its size is that of the part: another size is another part, so that every mesh is there once. A board or a file of another project cannot be placed yet; an instance of one is kept and reported as missing.
- The assembly solver must show a change to the source in all of its instances after the next rebuild, with their positions unchanged.
- The assembly solver must not copy geometry into the document for an instance.
- The assembly solver must keep an instance whose source cannot be found, with its position and joints, and must report it as missing.
- The document store must make inserting, moving, renaming and deleting instances undoable, and must remove the joints of a deleted instance in the same step.

**Rationale.** "Instances hold only a transform and a source reference, keeping large assemblies light" (SRC-15#p45).

**Verification.** GoogleTest compares positions and geometry after an edit, and reads the saved file. Editing one side plate changes both plates of the gantry.
