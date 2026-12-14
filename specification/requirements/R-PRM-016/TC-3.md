---
id: TC-3
title: Names that cannot work
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** the four bins.

**When** the pattern bin-{units_w} is typed by hand; then it is replaced by bin- and a click on the button units_h.

**Then** first the message is "There is no parameter called units_w"; then the pattern reads bin-{units_h}, and the messages are "Screws and Bits would overwrite each other" and "Drivers and Tools would overwrite each other"; Export is disabled both times.
