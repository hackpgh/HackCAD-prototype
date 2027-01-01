---
id: F-ELEC-5
title: Enclosure from board, place from case
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 5
source: [SRC-15#p8, SRC-15#p9, SRC-15#p20, SRC-15#p28, SRC-15#p32, SRC-16#p23, SRC-19#p7, SRC-19#p17, SRC-19#p18, SRC-19#p19, SRC-19#p27, SRC-19#p28, SRC-23#p13, SRC-27#p21, SRC-28#p19]
requires: [F-ELEC-1, F-ELEC-2, F-ELEC-9, F-FEAT-4, F-FEAT-5, F-ASM-4, F-SKT-10, F-PRT-1, F-LIB-3]
hash: e37be6a430ce
pins: [definition@0.12.4]
---

G1: A member wants a case that fits the real board the first time, with every port, button and screen in the right place.
C1: Must: a case with standoffs, port openings and a lid is made from a board (EL-5).
C2: Must: this works for a board drawn in the app, linked from KiCad or described by measurements, and for a plate of modules (EL-5).
C3: Could: an opening for a push-push card gets a finger notch (UF-64).
C4: Openings for buttons and sticks are sized from their caps plus a clearance, and (Should) the stack of switch, cap and opening is shown while the clearance is set (UF-60).
C5: Must: while controls are placed on a board, the case outline can be seen around them (UF-55).
C6: Must: a part can be positioned from an opening in the case, and it is always clear whether the case drives the part or the part drives the case (UF-107).
C7: Must: a finished handheld project is available as a sample to copy and change (UF-55).
AC1: Enclosing a 100 × 70 mm measured board with 2 mm walls, a 40 mm fan and a snap-fit lid gives two printable bodies, a base and a lid, with standoffs under the four mounting holes (UC-1) (SRC-23#p13, step 12).
AC2: Enclosing the slider's 74 × 66 mm plate gives a 78 × 70 mm box with openings at the USB port and the 12 V jack, and vents over the drivers (UC-1) (SRC-27#p21, step 20).
AC3: When a connector moves on the board, its opening in the case moves with it (UC-1) (SRC-19#p18, step 15).
AC4: Each port opening is 1 mm larger than its port on every side; the microSD opening has a finger notch when it is asked for; a port that is turned off has no opening (UC-1) (SRC-19#p18, step 15).
AC5: The handheld's front shell gets 11 control openings, each 0.4 mm larger than its cap, including a cross for the D-pad (UC-2) (SRC-19#p17, step 14).
AC6: While the clearance is changed, a section through one button shows the switch, the cap and the opening at their current sizes (UC-2) (SRC-19#p17, step 14).
AC7: While controls are placed on a board without its own case, a ghost of the case outline surrounds the board, and it is not part of the board (UC-2) (SRC-19#p7, step 4).
AC8: A display positioned from the case's screen window is centred on that window and stays centred when the window moves (UC-3) (SRC-28#p19).
AC9: The direction of drive can be reversed, and a choice that would make the case and the part drive each other is refused with a reason (UC-3) (SRC-28#p19).
AC10: The handheld sample opens as a copy with its controls placed, its pins mapped, its board routed and its case fitted (UC-4) (SRC-19#p27).
<!-- file: prose.md -->
**Problem.** Cases are usually designed from calliper readings. Ports end up a millimetre off, buttons stick, and a board revision means measuring again.

**Change.** HackCAD builds the case from the board itself. Standoffs grow under the mounting holes, openings are cut where connectors meet the walls, and buttons get openings sized from their caps. If the board changes, the openings follow. It works the same for a drawn board, a KiCad board, a board described by a few measurements, and a plate of ready-made modules.

It also works the other way round. A screen or button can be placed from an opening that already exists in the case. HackCAD always shows which side drives the other, and it refuses loops.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Make a case for a board
---

Actor: a member with a board or a plate of modules.
Precondition: the board's outline, holes and ports are known.
Goal: a printable case that fits.
Outcome: a base and a lid with standoffs and openings in the right places.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Fit buttons and sticks to a case
---

Actor: a member building a handheld.
Precondition: controls on a board and a case around it.
Goal: buttons that move freely and stick out by the right amount.
Outcome: an opening for every control, checked in section.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Line a part up with an existing case
---

Actor: a member whose case shape is fixed.
Precondition: a case with openings, and a part to place.
Goal: the part sits exactly at its opening and stays there.
Outcome: the part is positioned from the case, and the driving side is clear.
<!-- file: usecases/UC-4.md -->
---
id: UC-4
title: Start from a finished handheld
---

Actor: a member who wants a handheld, not a lesson.
Precondition: the sample gallery.
Goal: change the size and controls of a working design.
Outcome: an own copy of the sample that can be edited.
