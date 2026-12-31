**Requirement.** Every operation has a plain name and one sentence that says what it does.

- The app window must hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, Pin holes, Isolation and Outline.
- The app window must show that sentence under the name in the operation panel and, on hover or keyboard focus, in the toolbar for every type that has a tool there.
- The app window must keep the sentences in the translatable strings, and must have one for every operation type.

**Rationale.** Bore, tap and helical are machining terms (UF-45, SRC-22#p22). The length limit is assumed, to fit one line. The sentences stand beside the names of the operations, so that both change together. Peck drill has no tool in the toolbar, because Drill comes up by itself where a hole is deep.

**Verification.** Qt Test goes through the operation types of the interface description and reads the panel and the toolbar. A member can read what Bore means without leaving the panel.
