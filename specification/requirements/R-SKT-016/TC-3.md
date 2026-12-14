---
id: TC-3
title: Conflict and projected styles
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** a sketch with an unresolved width clash, a projected edge and a construction line.

**When** the canvas items are read.

**Then** the clashing dimensions have the style `conflict` with a triangle, the projected edge `projected` with a link mark, and the construction line thin dashes.
