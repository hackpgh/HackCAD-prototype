---
id: TC-2
title: Autosave does not get in the way
verifies: [C3]
---

GoogleTest, core.

**Given** a document with 2,000 features and a 128 MB file in its project, which makes the copy take several times the limit, and a commands-per-second driver sending a small change every 16 ms.
**When** an autosave starts during the run.
**Then** no command takes more than 5 ms longer than the median of those before the autosave. Because a busy computer holds up programs too, the run is repeated up to 8 times and has to succeed once; every run's times are printed. A change that waits for its copy has to take at least 10 ms, or the test fails, since it could not notice a copy that holds up the window. Every copy holds the whole project as it was when the copy began, and after a crash no change is lost, also none made while the copy was written.

In the iPadOS simulator the times are printed and not judged, since they say nothing about an iPad; everything else is checked there too.
