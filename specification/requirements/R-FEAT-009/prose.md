**Requirement.** As soon as a tool has what it needs, a dashed translucent blue ghost shows the result. A cut shows the piece that will be removed. The ghost, the value beside the pointer and the field in the panel always agree, whether the member drags or types. Dragged values snap to a round step that depends on the zoom (0.1 to 5 mm, or 1/32 to 1/4 in; assumed), typed values are taken exactly, with units, expressions and names. Dragging an extrude into the body makes it a cut, and dragging out makes it a join again, unless the member chose the operation. A value that cannot be built turns the ghost red with one line of reason, and Enter does nothing until it works. Only Enter or OK commits. Esc leaves no trace, and a click into empty space does not commit.

**Rationale.** This is the app's central promise: see the result first (SRC-16#p1, SRC-16#p6).

**Verification.** One script is run against every tool in the toolbar.
