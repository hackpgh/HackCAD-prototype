**Requirement.** A CNC job is stored in the project as plain data: a machine, a blank, a zero and an ordered list of setups, each with its operations. Toolpaths and simulations are worked out from it and are never the source of truth.

- The toolpath engine must store a job with a name, a machine profile reference (its ID and its name), the body that is cut, one stock, one work zero and at least one setup, and a setup with a side, a flip (none, X or Y), registration pins with their diameter, and an ordered list of operations.
- The toolpath engine must store each operation with its type, its geometry references, its tool, its depth, side, stepover, depth per pass, tabs, and the feeds and spindle speed that the user changed, and an on/off state.
- The document store must make every change to a job, a setup or an operation an undoable command.
- The project file must save and reopen a job with every field unchanged, and must not save toolpaths or simulation results as part of the document's intent, nor whether a machine is ready or a blank fits.
- The toolpath engine must keep a job whose machine profile cannot be found, mark it "machine missing", and refuse to simulate or post it.
- The app window must show the job's machine, blank size and fit in one line, and must keep tools that need a job unavailable, with the reason on hover and focus, until one exists.
- The toolpath engine must refuse to delete the last setup of a job.
- The toolpath engine must store with a job the material when a member chose one, and each bit that its operations use, once, with its number and a copy of its data, so that the job knows its bits without the library.

**Rationale.** Storing intent only, as for the rest of the document (SRC-15#p46), means old toolpaths can never be mistaken for current ones. Replacing a missing machine silently would apply the wrong travel and limits. The reference holds the name beside the ID, so that a member can read which machine is meant on a computer that does not have it. Fields and operation types that only a newer HackCAD knows are kept.

**Verification.** GoogleTest round-trips a two-setup job and undoes each kind of edit. A negative test opens a project whose machine profile has been removed. A job survives save, reopen and undo without a difference, and a missing machine never turns into another machine.
