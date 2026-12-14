---
id: TC-2
title: The face disappears
verifies: [C3]
---

Framework: GoogleTest.

**Given** a sketch with four lines and six constraints on the top of a boss.

**When** the boss's feature is deleted and the model rebuilds.

**Then** the sketch has the status `face lost`, four lines, six constraints and its former plane.
