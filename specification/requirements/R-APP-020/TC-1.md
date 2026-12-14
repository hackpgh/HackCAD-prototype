---
id: TC-1
title: Only two modules can use the network
verifies: [C1]
---

CI script.

**Given** the built libraries on each system, with the modules of the report sink and the update check set apart.
**When** the imported symbols of all other HackCAD modules are listed.
**Then** none is a socket, DNS or HTTP function.
