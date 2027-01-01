**Requirement.** Make a copy turns a linked KiCad board into an ordinary HackCAD board that can be edited. It brings the outline, holes, parts, nets, traces and vias. A short question first says that the copy no longer follows KiCad. The linked board stays in the project, and later changes in KiCad reach only that one.

A board with more than two copper layers cannot be copied, and the message says how many it has. A board linked as a STEP file has no connections in it, so its copy has only the outline, holes and parts.

The copied parts join the project's netlist. Each is a block of the same height; the 3D model from KiCad is not taken over. The copy lies around its own centre, like a drawn board. A board whose traces were left out because there are too many cannot be copied, and the message says so.

**Rationale.** The link is read-only so that there is one master. A copy is the deliberate way out (SRC-19#p5). Two copper layers are the limit of HackCAD's board tool.

**Verification.** Core tests copy boards with two and four layers and reload the original.
