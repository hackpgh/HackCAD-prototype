---
id: TC-6
title: Very deep and very long formulas
verifies: [C7, C8, C10, C11]
---

Framework: GoogleTest, `params_deep.*`, on a thread with a stack of 512 KB.

**Given** a millimetre project with wall = 2.

**When** 20000 opening brackets, 1 in 20000 pairs of brackets, 20000 minus signs before 1, and 100 and 101 pairs of brackets are evaluated; a sum of 20000 ones is evaluated and a name is replaced in one; wall is set to 1 in 20000 pairs of brackets; and a project file is opened whose parameters have such formulas.

**Then** more than 100 brackets or signs are refused at the first one too many, 100 pairs give 1 and the sum 20000; wall stays 2; the file opens with every formula as it was typed, the deep ones without a value and with the reason.
