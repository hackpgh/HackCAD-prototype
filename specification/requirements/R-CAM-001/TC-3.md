---
id: TC-3
title: A missing machine is not replaced
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** a project whose job refers to a machine profile "Old mill" that no library holds.

**When** the project is opened and simulation and posting are requested.

**Then** the job is kept and marked "machine missing", both requests are refused with that reason, and the reference still reads "Old mill".
