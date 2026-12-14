---
id: F-CAM-3
title: Tool library, feeds and speeds
status: active
version: 0.2.0
rev: 0
page: FEAT.CAM
slot: features
order: 3
source: [SRC-15#p25, SRC-15#p26, SRC-15#p34, SRC-15#p54, SRC-15#p55, SRC-20#p19, SRC-20#p20, SRC-20#p21]
requires: [F-CAM-1]
hash: 5674f61b146d
---

G1: A member who cannot judge feeds, speeds or bits still gets a bit that the space owns and settings that suit it.
C1: The tool library covers flat, ball, bull nose, V-bit, tapered ball, drill, countersink, surfacing and tap tools, and the upcut, downcut and compression variants, in inch and metric sizes (CM-5, Must).
C2: A space library lists the bits the space owns, with the shop name and drawer, and those are preferred (CM-5, Must).
C3: Each operation gets a recommended bit with a one-line reason (CM-5, Must).
C4: Feeds and speeds come from the tool, the material and the machine, as Gentle, Normal or Fast, with the numbers always shown and editable (CM-6, Must; UF-32, Should).
C5: When the right bit is missing, a substitute is offered with its consequence stated and the safe default marked (UF-33, Should).
C6: The job's tools can be renumbered after a substitution (UF-37, Could).
AC1: The T-track pocket recommends the 1/4 in flat upcut from drawer B3 and says why (SRC-20#p19, step 17) (UC-1).
AC2: The fence scale's engraving recommends the 60° V-bit (SRC-20#p20, step 18) (UC-1).
AC3: With no 82° countersink in the library, the countersink operation warns, offers the 90° V-bit and states that the screw head sits about 0.01 in proud; accepting it clears the warning (SRC-20#p21, step 19) (UC-2).
AC4: Changing the preset changes the feed shown, and no preset ever exceeds the machine's maximum feed or spindle speed (UC-1).
AC5: After a substitution leaves a gap in the tool numbers, renumbering makes them consecutive in the order they are used (SRC-20#p28) (UC-2).
