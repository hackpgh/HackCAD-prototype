---
id: TC-2
title: A motor with its inner edges
verifies: [C2, C3, C5, C6, C9]
---

Framework: GoogleTest.

**Given** the built-in NEMA 17 motor.

**When** its shape is made from the side its shaft is on, first without and then with inner edges; a part made for the test with no closed outline from one side is asked for that side.

**Then** without inner edges it has the outer outline only; with them also the Ø22 mm boss, the Ø5 mm shaft with its flat and four holes on a 31 mm square, each once and no hidden edge; both have three degrees of freedom; the part without an outline gives a reason.
