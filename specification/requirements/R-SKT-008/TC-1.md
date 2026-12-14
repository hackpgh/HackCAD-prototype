---
id: TC-1
title: A centred 42 × 42 rectangle
verifies: [C5, C6, C7, C8]
---

Framework: Qt Test.

**Given** an empty sketch on the Top plane with the Rectangle tool active.

**When** Ctrl is held, the origin is clicked, the mouse is moved, and 42, Tab, 42, Enter are typed.

**Then** the corners are (±21, ±21) within 1e-6 mm, the two sizes are driving dimensions, and the state is `defined`.
