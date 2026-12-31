---
id: TC-8
title: Random setups swept through the blank
verifies: [C6, C7, C8, C9, V2]
---

**Runner.** GoogleTest (core)

**Given** random parts in random blanks with two or three setups, random flips, zeros, facings that are on or off, pockets, holes and outlines; and random parts with steps on both sides in up to four setups, whose blank comes off in pieces by pockets that overlap, leave a rest, are off or have no bit.

**When** the bit of every path is moved through a model of the blank that keeps what the setups before left.

**Then** the blank is as thick as each setup says, or the setup says that it is not certain and the thickness lies between the two that it names, no cut goes into the part, no quick move meets material, nothing cuts deeper under the blank than 0.5 mm or the typed distance, and where the zero was cut away the setup says so.
