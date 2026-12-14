**Requirement.** Every project has the tabs Model, Assembly, Drawing and CAM, in that order. 3D print projects also have Print. A click or Ctrl/Cmd+1 to 5 switches. The selection, undo list, unsaved work and each workspace's camera stay as they were. A tool that is still in use is cancelled, as with Esc, so switching never commits anything (assumed; the sources say only that nothing is lost). A switch takes at most 0.2 seconds (assumed), although a large drawing may still be filling in.

Print in other project types is R-TYPE-010.

**Rationale.** The tabs are views of one document. If switching lost anything, members would avoid it.

**Verification.** Qt Test on the shell.
