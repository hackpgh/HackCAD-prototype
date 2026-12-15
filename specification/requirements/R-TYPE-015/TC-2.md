---
id: TC-2
title: Kept for the member
verifies: [C6]
---

Qt Test, shell.

**Given** the project above with Woodworking and Motion shrunk, and a profile holding also the name "Laser", which no group has.
**When** "Show all tools" is turned off and on; then another project is opened.
**Then** the member's profile lists the shrunk groups as soon as they are clicked; Woodworking and Motion are still shrunk after turning "Show all tools" on again and in the other project; and "Laser" changes nothing and causes no error.
