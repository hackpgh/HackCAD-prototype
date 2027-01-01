---
id: TC-7
title: Which way round, and what is left to the member
verifies: [C13, C15]
---

**Runner.** GoogleTest (core) and Qt Test (shell)

**Given** a bottom whose two holes fit it both ways, the same with a third hole that fits one way only, the same without holes, and a bottom that none of two holes meets while the top has copper at both; and the panels of an import and of its isolation.

**When** the files are read and the job is made.

**Then** the first and the third say that HackCAD cannot tell, the second does not; the fourth says that none of the 2 holes is at the bottom copper and to look whether all files belong to the same board; the import shows the side with "seen from above" and the words about dust; the isolation names the flat blank, the zero on the copper, the meter, the dust and that the files are not compared with the drawing.
