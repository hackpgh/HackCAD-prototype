---
id: TC-2
title: Numbers are not reused
verifies: [C2]
---

GoogleTest.

**Given** a part with Fillet 1 and Fillet 2.

**When** Fillet 2 is deleted, a new fillet is made, and it is renamed "Rim".

**Then** the new step was named Fillet 3 before the renaming, and the references of later steps do not change with the name.
