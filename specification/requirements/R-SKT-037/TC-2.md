---
id: TC-2
title: A part made here
verifies: [C1, C2, C8]
---

Framework: GoogleTest (named_features_test, "R-SKT-037 TC-2"); it also checks C1: the list is the named features the part defines.

**Given** a part with the features Extrude 1, Hole 1 (four M5), Slot 1 and a fillet the member has named "Grip edge".

**When** its named features are listed.

**Then** the list is "Hole 1 (4)", "Slot 1", "Grip edge"; with the rollback bar after Hole 1 it is "Hole 1 (4)" alone, and with Slot 1 switched off it is "Hole 1 (4)", "Grip edge".
