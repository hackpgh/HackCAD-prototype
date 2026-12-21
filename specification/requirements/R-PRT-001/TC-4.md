---
id: TC-4
title: Profiles of the space and of the member
verifies: [C7]
---

GoogleTest.

**Given** an empty space folder and an empty member folder,
**when** the profiles are loaded, then a copy of the MK4 with slip 0.15 is saved in the member folder and they are loaded again,
**then** both times there are two profiles, and the second time the MK4 is the member's with slip 0.15; a space folder that cannot be reached counts as away.
