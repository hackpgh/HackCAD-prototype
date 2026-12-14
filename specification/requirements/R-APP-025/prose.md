**Requirement.** Every command can be used from the keyboard through a shortcut, a menu or command search. The focus moves from toolbar to tree, viewport, properties and timeline, and a ring shows where it is. In the viewport the arrow keys step through the faces and edges of a body, and Enter selects. Single-letter shortcuts never act while the member is typing. Every panel, control and field has a name for screen readers, with the unit for values. The app announces what has been stepped to ("Top face of Extrude 1") and what a tool did ("Extrude 2 added, 12 mm"). The key map is the one in the design, and the build fails if two commands share a key in the same context.

**Rationale.** Full keyboard use is a requirement for some members and a speed gain for all (SRC-15#p58).

**Verification.** Qt Test that uses only key events and reads the accessibility tree, and a manual pass with real screen readers.
