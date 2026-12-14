---
id: TC-4
title: Not by accident
verifies: [C12, C13]
---

**Runner.** Qt Test (shell)

**Given** a first job with the dialog open.

**When** dry run is turned off, and Enter and then Escape are pressed at the question.

**Then** both keep the dry run; only clicking Cut for real turns it off.
