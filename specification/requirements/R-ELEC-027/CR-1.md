---
id: R-ELEC-027.CR-1
target: R-ELEC-027
kind: correction
version: pending
date: 2027-01-01
issue: "#122"
summary: "As built (#122): a port of unknown height is listed and gets no opening, Cutout asks for controls or ports in one dialog, and what is not checked is said"
from: 25af1704e497
to: 7119453fbaa3
---

## Clauses

@ meta.design
- [DLG-ELEC-03.E7, DLG-ELEC-03.E8, DLG-ELEC-03.E9, DLG-ELEC-03.S4, DLG-ELEC-03.A1]
+ [DLG-ELEC-03.E7, DLG-ELEC-03.E8, DLG-ELEC-03.E9, DLG-ELEC-03.S4, DLG-ELEC-03.A1, DLG-ELEC-04.E7, DLG-ELEC-04.E9, DLG-ELEC-04.E10]
@ C1 edit
~ A-EVAL-1 MUST cut an opening for each port whose front lies within 3 mm of the inside of a wall it faces, [-with-]{+as+} [-the-]{+a+} [-port's shape made-]{+rectangle+} 1 mm larger on every [-side.-]{+side than the port; a port whose height is not known MUST be listed without an opening.+}
@ C2 edit
~ A-EVAL-1 MUST do the same for a shell that the member modelled, through Cutout [-▸-]{+with+} [-Ports-]{+Openings+} [-with-]{+for set to Ports,+} a board and a shell [-picked.-]{+picked; the wall is measured where the port points at it.+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -7,2 +7,2 @@
 Qt Test.
-Given the handheld's back shell and board, when Cutout ▸ Ports is chosen, the finger notch is ticked on microSD and OK clicked, then the shell has openings for USB-C, microSD and the power switch, and the microSD one has the notch.
+Given the back wall of a shell that the member drew and a board typed with a USB-C port, a microSD socket and a power switch, when Cutout is set to Ports, the finger notch is ticked on microSD and OK clicked, then the shell has openings for USB-C, microSD and the power switch, and the microSD one has the notch.
--- a/prose.md
+++ b/prose.md
@@ -1,6 +1,8 @@
-**Requirement.** Wherever a port faces a wall and is within 3 mm of it, the case gets an opening of the port's shape, 1 mm larger on every side. A 9 × 3.2 mm USB-C port gets 11 × 5.2 mm. This works in the Enclosure dialog, and with Cutout ▸ Ports for a shell the member has modelled, such as the back of the handheld.
+**Requirement.** Wherever a port faces a wall and is within 3 mm of it, the case gets an opening of the port's shape, 1 mm larger on every side. A 9 × 3.2 mm USB-C port gets 11 × 5.2 mm. This works in the Enclosure dialog, and with Cutout, set to Ports, for a shell the member has modelled, such as the back of the handheld.
 
-Every port is listed. One that does not reach the wall is shown with its distance and gets no opening. One that is not wanted can be turned off. Openings move with their ports.
+Every port is listed. One that does not reach the wall is shown with its distance and gets no opening. So is one whose height nobody knows: HackCAD does not guess. One that is not wanted can be turned off. Openings move with their ports.
 
 A card socket can have a finger notch, a half-round dip 12 mm wide and 6 mm deep, so the card can be pressed. Parts that run warm, such as motor drivers, get vent slots in the lid above them.
+
+**What is not checked.** The openings fit the sizes HackCAD has for the ports. The housing of a plug is larger than the port and is not known, and whether the board can be put in past a port that reaches into the wall is not checked. The dialogs say so.
 
```
