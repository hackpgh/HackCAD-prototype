---
id: TC-8
title: Random setups swept through the blank
verifies: [C6, C7, C8, V2]
---

**Runner.** GoogleTest (core)

**Given** random parts in random blanks with two or three setups, random flips, zeros, facings that are on or off, pockets, holes and outlines.

**When** the bit of every path is moved through a model of the blank that keeps what the setups before left.

**Then** the blank is as thick as each setup says, no cut goes into the part, no quick move meets material, nothing cuts deeper under the blank than 0.5 mm or the typed distance, and where the zero was cut away the setup says so.
