---
id: R-ELEC-023.CR-1
target: R-ELEC-023
kind: correction
version: pending
date: 2026-12-30
issue: 121
summary: "Standoffs as built: refused when lower than the parts under the board, corner supports rise beside it, openings are looked for up to 30 mm away (#121)"
from: 7aad7c36d6e4
to: 03da9a2421e9
---

## Clauses

@ C3 edit
~ A-EVAL-1 MUST insert a module as Part + standoffs on a flat face of a body by adding one standoff under each mounting hole to that body, at a default height of 5 mm, with the [-module-]{+lower face of the module's board+} on top of [-them.-]{+them; a height that is less than the parts and soldered pins under the board reach down MUST be refused with that length.+}
@ C4 edit
~ A-EVAL-1 MUST use four corner supports for a module without mounting holes, each reaching 2 mm under the board's [-corner.-]{+corner and rising beside it.+}
@ C6 edit
~ A-ELEC-1 MUST report for a module inside a body the smallest distance to that body and to other parts, not counting its own standoffs, and for each port whether an opening lies in front of [-it-]{+it, up to 30 mm away,+} within 1 mm of its [-centre.-]{+centre; a port whose height is not stated is compared sideways only, and a module that is inside no body MUST be reported as not checked.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The Electronics shelf has ready-made modules: ESP32 DevKit, ESP32-C3 SuperMini, TMC2209 and external stepper drivers, buck converter, 1-channel relay module, DRV8833 motor driver, 4-axis FluidNC controller and an 8-LED WS2812B strip. Each has its real outline, mounting holes, ports, named pins, height and the source of its sizes, and says whether it runs warm.
+**Requirement.** The Electronics shelf has ready-made modules: ESP32 DevKit, ESP32-C3 SuperMini, TMC2209 and external stepper drivers, a 5 V buck converter, 1-channel relay module, DRV8833 motor driver, 4-axis FluidNC controller and an 8-LED WS2812B strip. Each has its real outline, mounting holes, ports, named pins, height and the source of its sizes, and says whether it runs warm.
 
@@ -8,2 +8,4 @@
 
+Measured parts are named by maker and version, because boards sold under the same name differ. A size that its source does not state is marked as our own in the part, never presented as measured.
+
 **Verification.** Core tests insert modules with and without holes and measure the clearance. A shell test repeats step 19 of the flying toaster.
```
