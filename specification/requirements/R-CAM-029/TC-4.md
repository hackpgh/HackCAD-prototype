---
id: TC-4
title: Sharing
verifies: [C9, C10, C11, C12]
---

**Runner.** GoogleTest (core)

**Given** a Not ready profile, a Ready one, and a second version of the Ready one with more travel.

**When** each is saved to the space library.

**Then** the first is refused with what is missing; the others are offered to a second member, the first version is kept, and the change of travel is listed with name and date. When the shared file was changed by hand or by somebody else meanwhile, the second is refused until the member agrees to replace that one.
