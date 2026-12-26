**Requirement.** The type and tool sets can be changed at any time from the type chip or Project ▸ Tool sets. Only those two fields of the project change, and the change can be undone. So that each body is still made as before, the process of a body that the new type would change is written into the project; the Print tab therefore stays while a body is printed. Units, parameters, features and bodies stay as they are, so a woodworking project switched to 3D print keeps its inches. The toolbar, shelves and tabs follow at once. "Show all tools" lists every tool, grouped by craft, and marks those that cannot use the current selection. Turning a tool set off hides its tools, but what was made with them stays and can still be edited.

Keeping the units on a change of type is assumed from "the model underneath is identical" (SRC-15#p4).

**Rationale.** Types are starting points, not walls (PT-1).

**Verification.** GoogleTest on the document, Qt Test on the shell.
