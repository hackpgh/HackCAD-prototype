**Requirement.** Measure starts from the toolbar, the View menu, command search or Shift+M, and also works while a sketch is open; there it starts from the toolbar, menu or search, as Shift+M is Midpoint inside a sketch (#144). The first click shows that thing's own size. The second shows the distance or angle between the two, with a grey line or arc and a label in the viewport. The next click starts over, so several sizes can be checked in a row. Esc clears, and a second Esc or "Done" closes the tool.

Values use the project's units and decimals and can be copied. If the model changes, the value follows; if a picked edge no longer exists, the panel says so instead of showing an old number. Nothing is added to the history or the file, and an open sketch continues where it was.

**Rationale.** The reference guide gives Measure the key M (SRC-18#p28), but M is Joint in the UX design (SRC-16#p34). Shift+M keeps both without giving a key two meanings. The grey matches reference dimensions, which are also values that drive nothing. The 100 ms limit, the key and the Copy button are assumed.

**Verification.** Qt Test drives the picks and checks the label, the clipboard and the unsaved-change mark.
