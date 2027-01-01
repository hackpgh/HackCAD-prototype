---
id: R-ELEC-028.CR-1
target: R-ELEC-028
kind: correction
version: pending
date: 2027-01-01
issue: "#122"
summary: "As built (#122): the D-pad's four switches share one cross, so 11 controls give 8 openings; cap sizes are typed because the library has no caps; how wall and chamfer are measured, and what is not checked"
from: b149fbee4404
to: be674a17716a
---

## Clauses

@ C1 edit
~ A-EVAL-1 MUST cut in the picked shell one opening per control of the board,{+ or one cross for the four switches of a D-pad,+} with the shape of the control's cap (round, cross or stick) and the cap's size plus the clearance, 0.4 mm to start, across its full width.
@ C2 edit
~ A-EVAL-1 MUST chamfer the outer edge of each opening by 0.6 mm to start, in one Cutout feature that follows the controls.{+ On a shell that is curved or sloped the chamfer is only as deep where the shell is highest.+}
@ C5 edit
~ A-UI-1 MUST warn when a cap is level with or below the shell's surface, with the distance, and when less than 0.8 mm of wall is left between two [-openings.-]{+openings, measured without their chamfers.+}
@ C6 edit
~ A-ELEC-1 MUST check that the stick can tilt fully in its opening without touching it, and otherwise give the angle at which it [-touches.-]{+touches, when the sizes of its cap and its tilt are typed.+}
@ C7 edit
~ A-ELEC-1 MUST ask for the cap size of a control that has [-none-]{+none,+} [-in-]{+and cut no opening for it;+} the [-library.-]{+library has no caps, so the member types the sizes.+}
@ V1 edit
~ The handheld's front shell gets {+8 openings for its +}11 [-openings,-]{+controls,+} each 0.4 mm wider than its cap, and the D-pad's is [-a-]{+one+} [-cross.-]{+cross over its four switches.+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,2 +8,2 @@
 Given the handheld's front shell and board, when Cutout ▸ From board is chosen and the shell picked, then 11 controls are listed.
-When the clearance is changed from 0.4 to 0.6, then the section shows the new gap within 100 ms; after OK the shell has 11 openings.
+When the clearance is changed from 0.4 to 0.6, then the section shows the new gap within 100 ms; after OK the shell has 8 openings, one of them a cross for the four switches of the D-pad.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,6 @@
-**Requirement.** Cutout ▸ From board cuts an opening for every button and stick in the shell that is picked. Each has the shape of its cap and is 0.4 mm wider, so a 9.0 mm cap gets a 9.4 mm opening. The D-pad gets a cross. The outer edges have a 0.6 mm chamfer. Everything is one step in History and follows the controls. On the handheld this makes 11 openings.
+**Requirement.** Cutout, set to From board, cuts an opening for every button and stick in the shell that is picked. Each has the shape of its cap and is 0.4 mm wider, so a 9.0 mm cap gets a 9.4 mm opening. The four switches of a D-pad share one cross. The outer edges have a 0.6 mm chamfer. Everything is one step in History and follows the controls. On the handheld this makes 8 openings for 11 controls.
 
-While the clearance is changed, a live section through one button shows the switch, the cap and the opening to scale, and how far the cap stands above the case. A cap that ends level with or below the surface is marked, and so are two openings with less than 0.8 mm between them. The stick is checked over its full tilt. A control without a known cap size asks for it.
+While the clearance is changed, a live section through one button shows the switch, the cap and the opening to scale, and how far the cap stands above the case. A cap that ends level with or below the surface is marked, and so are two openings with less than 0.8 mm between them. The stick is checked over its full tilt once the sizes of its cap, the height it turns at and its full tilt are typed; the data sheet of the stick in the library does not give them. The library has no caps, so HackCAD asks for the size of every cap, and cuts no opening until it has one.
+
+**What is not checked.** Only the shell that was picked is measured. A cap that tilts on its switch, a neck that is too thin and a cap that falls through its opening because it has no flange are not found.
 
```
