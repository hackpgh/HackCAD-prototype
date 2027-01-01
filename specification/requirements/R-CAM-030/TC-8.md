---
id: TC-8
title: An untested machine says so
verifies: [C12]
---

**Runner.** GoogleTest (core), Qt Test (shell)

**Given** a job for the machine that comes with HackCAD, with no air-cut test on it.

**When** it is posted, and again after a test was confirmed.

**Then** the heading, the dialog, the question before cutting for real and the setup sheet say that nobody has tested the machine, and none of them does afterwards. After another test file was saved, they say that it was never reported.
