---
id: TC-1
title: Only the copy changes
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** an end plate with a NEMA 17 footprint (Ø22 bore, four M3 holes on a 31 mm square), mirrored about the rail, belt along X.

**When** the copy is made an idler end; then the original becomes 1 mm thicker.

**Then** the copy has one slot 5.5 mm wide, with centres 10 mm apart along X, and no motor holes; the original still has five holes; both are 1 mm thicker.

Test: `mirror_test` `from_a_mirrored_motor_mount`; without a footprint, `refused_without_a_motor_footprint` (code lost_reference).
