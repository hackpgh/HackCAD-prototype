---
id: TC-7
title: Names of parts with settings
verifies: [C10, C11, C12]
---

Framework: GoogleTest.

**Given** the part Back with the setting length, and half = Back.length / 2.

**When** Back is deleted; then Back is renamed to rail, and then to "My rail"; a second part rail gets a setting length; a part "My shelf" gets a setting.

**Then** the deletion is refused and names half; half is rail.length / 2; the other names and settings are refused with the reason.
