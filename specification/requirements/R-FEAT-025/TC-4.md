---
id: TC-4
title: Shared printer
verifies: [C5]
---

Qt Test.

**Given** a printer profile from the space library that the member may not change.

**When** a piece is picked and "Save for this project only" clicked.

**Then** the project uses the new value, the shared profile is unchanged, and a new project gets the old value.
