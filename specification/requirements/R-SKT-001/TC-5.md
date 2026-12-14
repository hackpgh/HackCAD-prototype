---
id: TC-5
title: Wrong item types are rejected
verifies: [C6]
---

Framework: GoogleTest.

**Given** two lines.

**When** a concentric constraint is added to them.

**Then** the call returns the error `concentric: needs arcs or circles, got line, line`, and the sketch has no new constraint.
