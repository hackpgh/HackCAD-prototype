---
id: TC-3
title: Units follow until chosen; names are checked
verifies: [C2, C3, C4, C6]
---

Qt Test, shell.

**Given** the start screen.
**When** Woodworking is clicked, then Machining; "Millimetres" is chosen; Woodworking is clicked again; the names `a:b`, `CON` and `part.` are typed; then the name is cleared and Enter pressed; and, on a new start screen, the Electronics card is double-clicked.
**Then** the units show inches, inches, then millimetres and stay so; each bad name disables "Create" with a message naming the problem; Enter creates "untitled"; and the double-click creates an electronics project.
