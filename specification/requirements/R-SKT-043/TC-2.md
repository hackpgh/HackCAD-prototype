---
id: TC-2
title: Look, do not touch
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** the instance in Bracket.

**When** a hole is dragged; the instance is turned by 90°; its chip is read and clicked.

**Then** the hole does not move by itself; the whole instance turns; the chip reads "Linked · Hole pattern in Plate" and selects the source.
