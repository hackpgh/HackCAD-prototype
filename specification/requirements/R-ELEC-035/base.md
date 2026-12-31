---
id: R-ELEC-035
title: E-stop safety rule and the electronics design check
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 35
source: [F-ELEC-7.C1, F-ELEC-7.AC1, SRC-15#p22, SRC-23#p12]
requires: [R-ELEC-023, R-ELEC-031]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-09.E1, SCR-ELEC-09.E2, SCR-ELEC-09.S1, SCR-ELEC-09.S2, SCR-ELEC-09.S4, SCR-ELEC-09.I1, SCR-ELEC-09.I2, SCR-ELEC-09.A1]
hash: c22261bd0989
pins: [specification@0.21.4]
---

C1: A-LIB-1 MUST mark emergency-stop parts with the rule `breaks_motor_power` and give relays and power parts the pin roles that the rule needs (supply in, switched out, coil).
C2: A-ELEC-1 MUST pass the rule when every path in the netlist from a motor supply to a motor or its driver goes through the E-stop's contact, or through a relay's switched contact whose coil current goes through the E-stop's contact.
C3: A-ELEC-1 MUST report an error when the E-stop is connected only to controller pins, or when the relay's coil is driven by a controller pin without passing the E-stop.
C4: A-ELEC-1 MUST report an error when at least one motor supply bypasses the E-stop, naming that motor.
C5: A-ELEC-1 MUST report a warning when an E-stop is in the project and not connected.
C6: A-UI-1 MUST run all electronics checks from Design check, list each finding with its level and one sentence, and mark the list as out of date after a change to the project.
V1: The mill's E-stop through the relay passes; the same E-stop wired only to GPIO 4 is an error.
<!-- file: TC-1.md -->
---
id: TC-1
title: Safe circuits
verifies: [C1, C2]
---

GoogleTest.
Given a supply, an E-stop contact in series, and a mill, then the rule passes.
Given a supply to the mill through a relay contact, and the relay's coil fed through the E-stop contact, then the rule passes, also when a controller pin is in series with the coil as well.
<!-- file: TC-2.md -->
---
id: TC-2
title: Unsafe circuits
verifies: [C3, C4, C5]
---

GoogleTest.
Given an E-stop between GPIO 4 and ground only, then there is an error that names the E-stop and the ESP32.
Given a relay coil driven by GPIO 5 and an E-stop on GPIO 4, then there is an error.
Given two motors of which one is supplied around the E-stop, then the error names that motor.
Given an E-stop without connections, then there is one warning and no error.
<!-- file: TC-3.md -->
---
id: TC-3
title: Mill stand (S1 step 11)
verifies: [C6]
---

Qt Test.
Given the control pod wired with the E-stop through the relay, when Design check is clicked, then the E-stop row is OK and reads "The E-stop breaks the mill's power through the relay."
When the E-stop is rewired to a GPIO pin only, then the list is marked out of date; when it is run again, then the row is an error and clicking it selects the E-stop.
<!-- file: prose.md -->
**Requirement.** An emergency stop must cut motor power itself, or through a relay whose coil it interrupts. It must work even if the controller has crashed. Design check follows the wiring from each motor supply to each motor:

- **Passes** when every path goes through the E-stop, or through a relay that drops out when the E-stop is pressed.
- **Error** when the E-stop only tells a controller pin, when a controller pin drives the relay without passing the E-stop, or when one motor's supply goes around it. The motor is named.
- **Warning** when the E-stop is not connected at all.

Design check lists all findings of the electronics area in one panel, each with a level and one sentence. After any change the list is marked as out of date.

**Rationale.** A software-only emergency stop fails exactly when it is needed. This is a Must because a member can be hurt (UF-01, SRC-23#p12).

**Verification.** Core tests build the safe and unsafe circuits. A shell test does step 11 of the mill stand.
