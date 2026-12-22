---
id: TC-3
title: Red hinge
verifies: [C6]
---

Qt Test (`tests/shell/viewport_print_features_test.cpp`, `aHingeThinnerThanTheNozzleIsRed`).

**Given** two shells 2 mm apart and a printer with a 0.4 mm nozzle.

**When** a strip of 0.3 mm is typed.

**Then** the ghost is red with "Thinnest this printer can make is 0.4 mm" and Add is off; at 0.5 mm it is added.
