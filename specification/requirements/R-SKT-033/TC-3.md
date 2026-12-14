---
id: TC-3
title: Per member
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a new member with guided mode on and another with it off.

**When** both open the project, and the first one switches to Standard.

**Then** they begin with Guided and Standard; afterwards the project file is unchanged, and the second member's setting too.
