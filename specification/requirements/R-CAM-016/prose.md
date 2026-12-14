**Requirement.** Every operation has a plain name and one sentence that says what it does.

- The help engine must hold one sentence of at most 90 characters for each of: Face, Pocket, Contour, Drill, Peck drill, Spot, Bore, Tap, Countersink, Engrave, V-carve, Relief rough, Relief finish, Isolation and Outline.
- The app window must show that sentence under the name in the operation panel and, on hover or keyboard focus, in the toolbar.
- The help engine must keep the sentences in the translatable strings, and must have one for every operation type.

**Rationale.** Bore, tap and helical are machining terms (UF-45, SRC-22#p22). The length limit is assumed, to fit one line.

**Verification.** GoogleTest goes through the operation types; Qt Test reads the panel and the toolbar. A member can read what Bore means without leaving the panel.
