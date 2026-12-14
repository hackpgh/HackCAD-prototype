**Requirement.** One fillet step holds groups A, B, C and so on, each with its edges and one radius. All groups are rounded together. A group can be "Same as" another group or use a parameter; a circle of groups is refused. A click on an edge takes all edges that continue it smoothly (within 0.1°; assumed), and this stays true after later changes: if the outline gets another corner, the new edge is rounded too. With Tangent chain off only the clicked edge is taken. "Inside corners" picks every inside edge of the body at once. An edge belongs to one group; its badge can be dragged to another. Removing a group leaves the letters of the others as they are.

**Rationale.** Grouped radii work the same way as in the sketch's Corners panel (SRC-15#p40). Edges are found again by their names (R-HIST-005), which is where fillets break in other tools.

**Verification.** Volumes, counts of rounded edges, and changes of earlier steps.
