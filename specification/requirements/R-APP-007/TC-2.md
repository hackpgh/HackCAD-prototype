---
id: TC-2
title: Autosave does not get in the way
verifies: [C3]
---

GoogleTest, core.

**Given** a document with 2,000 features and a 128 MB file in its project, which makes the copy take several times the limit, two copies already made, so that every copy of the run is written over the space of the copy before (#218), and a commands-per-second driver sending a small change every 16 ms.
**When** an autosave starts during the run.
**Then** no command takes more than 5 ms longer than the median of those before the autosave. Because a busy computer holds up programs too, the run is repeated up to 24 times until the limit has held twice: once for the changes while the copy is written, with the one that sees its end, and once for the 20 changes after it, which may be in different runs. A copy that is in the way is so in every run. Every run's times are printed. A change that waits for its copy has to take at least 10 ms, or the test fails, since it could not notice a copy that holds up the window. Every copy holds the whole project as it was when the copy began, and after a crash no change is lost, also none made while the copy was written. A copy goes into the file of the copy before the last, also when it is shorter, and a crash after it is restored from it.

The 5 ms are judged in the optimised builds that members get. A build with sanitizers or without optimisation, and the WebAssembly build of the core run under Node, are held instead to half of the change that waits for its copy: their own slowness and pauses (6 to 13 ms in some runs with the sanitizers on Linux, 15 to 38 ms in every WebAssembly run, see #218) are not those of the app on a computer, but a copy that holds up the window still fails. In the iPadOS simulator the times are printed and not judged, since they say nothing about an iPad; everything else is checked there too.
