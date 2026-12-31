---
id: R-ELEC-035.CR-1
target: R-ELEC-035
kind: correction
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): the check says that it does not certify a machine and names what it does not look at; a motor without an E-stop or with an unknown supply reads as not checked; sources added"
from: c22261bd0989
to: ebd68c0b1706
---

## Clauses

@ meta.design
- [SCR-ELEC-09.E1, SCR-ELEC-09.E2, SCR-ELEC-09.S1, SCR-ELEC-09.S2, SCR-ELEC-09.S4, SCR-ELEC-09.I1, SCR-ELEC-09.I2, SCR-ELEC-09.A1]
+ [SCR-ELEC-09.E1, SCR-ELEC-09.E2, SCR-ELEC-09.S1, SCR-ELEC-09.S2, SCR-ELEC-09.S4, SCR-ELEC-09.I1, SCR-ELEC-09.I2, SCR-ELEC-09.A1, SCR-ELEC-09.E7]
@ C7 insert after C6
+ A-ELEC-1 MUST report as not checked each motor whose supply the netlist does not name, and each motor with a supply in a project without an E-stop.
@ C8 insert after C7
+ A-UI-1 MUST say in the result of Design check that it does not certify a machine, and name what it did not look at.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,7 +4,10 @@
 - **Error** when the E-stop only tells a controller pin, when a controller pin drives the relay without passing the E-stop, or when one motor's supply goes around it. The motor is named.
-- **Warning** when the E-stop is not connected at all.
+- **Warning** when a contact of the E-stop is not connected.
+- **Not checked** when the circuit has a motor and no E-stop, or does not say what supplies a motor.
 
-Design check lists all findings of the electronics area in one panel, each with a level and one sentence. After any change the list is marked as out of date.
+Design check lists all findings of the electronics area in one panel, each with a level and one sentence. After any change the list is marked as out of date. Where the wiring does not say enough, the check takes the worse case. A wire to the ground does not count as a way to stop a motor.
 
-**Rationale.** A software-only emergency stop fails exactly when it is needed. This is a Must because a member can be hurt (UF-01, SRC-23#p12).
+The check helps a member to find mistakes. It does not certify a machine, and the panel says so. It names what it does not look at: short circuits, wrong voltages on a pin, what a wire, a contact or a relay can carry, whether the button stays pressed in, power that a controller gets over USB, and a motor that runs straight from a controller.
+
+**Rationale.** A software-only emergency stop fails exactly when it is needed. This is a Must because a member can be hurt (UF-01, SRC-23#p12). The EU Machinery Directive 2006/42/EC asks in Annex I, 1.2.4.1, that the energy supply to the actuators is cut off once a machine has stopped, and in 1.2.4.3 that the emergency stop latches and is available and operational at all times, regardless of the operating mode, and that it backs up other safeguards and does not replace them ([text of the directive](https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32006L0042), checked 2026-12-31). That it is wired to the motor power and not through a program is this project's own requirement: no source that was read says it in those words. ISO 13850, NFPA 79 and OSHA 1910.144 could not be read and are not used.
 
```
