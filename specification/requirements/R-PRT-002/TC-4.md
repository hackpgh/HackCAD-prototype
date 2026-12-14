---
id: TC-4
title: Editing makes a copy for one printer
verifies: [C6, C7, C8]
---

Qt Test.

**Given** the picker on the shipped MK4,
**when** the test clicks Edit clearances, types 2.5, then 0.15 for Normal and saves,
**then** 2.5 is refused with "Enter a gap between 0 and 2 mm"; a member-owned MK4 has slip 0.15 marked "edited" with today's date; the shipped MK4 and the P1S still have 0.2.
