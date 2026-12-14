---
id: TC-5
title: The locked rows
verifies: [C7]
---

Framework: Qt Test.

**Given** a project with P1 chosen.

**When** the Printer heading is opened, a row's field is clicked, and then its link.

**Then** the rows are read-only with a lock and "From P1", and the link opens the profile.
