**Requirement.** The Electronics shelf gets the modules used in the tutorials: ESP32 DevKit, TMC2209 and A4988 stepper drivers, an LM2596 buck converter, a one-channel relay and an L298N motor driver. Each has its true outline, height, mounting holes and ports, and zones that must stay free, for example around an antenna. The details name the exact board version that was measured and warn that boards with the same name differ between makers. Boards with holes bring standoffs as their footprint; those without, such as many driver modules, a holder for their edges. Mounting plates and the typed-in reference board are F-ELEC-9.

**Rationale.** Cheap modules have no standard, and the 1 or 2 mm between two makers decide whether a case closes (SRC-27#p19). The models behind "buck converter" and "motor driver" (LM2596, L298N) are assumed as the most common ones.

**Verification.** A table of measured boards, and one check with real boards.
