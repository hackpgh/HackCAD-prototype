**Requirement.** 3D print projects always have the Print tab. In any other project it appears as soon as one body is marked for printing, and goes away when none is left. If Print is open at that moment, the Model workspace opens instead. The plate layout is kept and comes back with the tab. The app never jumps to Print by itself. The "3D print" tool set alone does not add the tab; only a body marked for printing does.

**Rationale.** Mixed projects such as the mill stand have a few printed parts. The tab should be there when it is useful, not before (TU-1).

**Verification.** Qt Test on the shell.
