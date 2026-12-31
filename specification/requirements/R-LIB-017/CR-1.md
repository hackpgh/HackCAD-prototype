---
id: R-LIB-017.CR-1
target: R-LIB-017
kind: correction
version: pending
date: 2026-12-30
issue: 121
summary: "Modules as built: a 5 V buck converter with a maker's drawing instead of the LM2596, for which no reliable source was found (#121)"
from: 1839035b15c5
to: ae7a23b7181d
---

## Clauses

@ C1 edit
~ A-LIB-1 MUST ship modules for the ESP32 DevKit, TMC2209 and A4988 stepper drivers, [-an-]{+a+} [-LM2596-]{+5 V+} buck converter, a one-channel relay and an L298N motor driver.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** The Electronics shelf gets the modules used in the tutorials: ESP32 DevKit, TMC2209 and A4988 stepper drivers, an LM2596 buck converter, a one-channel relay and an L298N motor driver. Each has its true outline, height, mounting holes and ports, and zones that must stay free, for example around an antenna. The details name the exact board version that was measured and warn that boards with the same name differ between makers. Boards with holes bring standoffs as their footprint; those without, such as many driver modules, a holder for their edges. Mounting plates and the typed-in reference board are F-ELEC-9.
+**Requirement.** The Electronics shelf gets the modules used in the tutorials: ESP32 DevKit, TMC2209 and A4988 stepper drivers, a 5 V buck converter, a one-channel relay and an L298N motor driver. Each has its true outline, height, mounting holes and ports, and zones that must stay free, for example around an antenna. The details name the exact board version that was measured and warn that boards with the same name differ between makers. Boards with holes bring standoffs as their footprint; those without, such as many driver modules, a holder for their edges. Mounting plates and the typed-in reference board are F-ELEC-9.
 
-**Rationale.** Cheap modules have no standard, and the 1 or 2 mm between two makers decide whether a case closes (SRC-27#p19). The models behind "buck converter" and "motor driver" (LM2596, L298N) are assumed as the most common ones.
+**Rationale.** Cheap modules have no standard, and the 1 or 2 mm between two makers decide whether a case closes (SRC-27#p19). The models behind "buck converter" and "motor driver" (L298N, and a Pololu step-down board) are assumed. The common LM2596 board was left out: no maker's drawing with its holes was found, and the boards sold under that name differ. It can be typed as a reference board after measuring it.
 
```
