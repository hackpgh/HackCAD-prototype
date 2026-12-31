---
id: R-ELEC-033
title: Paste a pin list and export an Arduino header
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 33
source: [F-ELEC-6.C3, F-ELEC-6.C4, F-ELEC-6.AC5, F-ELEC-6.AC6, SRC-15#p29, SRC-24#p21]
requires: [R-ELEC-032]
constrained_by: [A-ELEC-1, A-XCH-1, A-UI-1]
design: [SCR-ELEC-06.E3, SCR-ELEC-06.S3, SCR-ELEC-07.E5, SCR-ELEC-07.E6, SCR-ELEC-07.S5]
hash: 900cd5c4fa2e
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST read a pasted list with one connection per line, two pins written as part and pin ("U1 D9", "U1.D9") separated by a tab, comma, "->", "→" or " to ", with an optional net name after a colon, and skip empty lines and lines that start with #.
C2: A-ELEC-1 MUST match part and pin names without regard to capital letters, against designators first and then part names that occur once.
C3: A-ELEC-1 MUST return for each line either the connection it makes or the reason it cannot be used, with the closest known name when one differs by at most two letters.
C4: A-UI-1 MUST show this result before anything is added, and add the good lines as one undo step when the member confirms.
C5: A-XCH-1 MUST export the pin map as a C header with one line `#define NAME number` per pin in use, sorted by name, include guards, and a comment with the project name.
C6: A-ELEC-1 MUST make each name from the part and its signal in capital letters, digits and underscores, starting with a letter, and let the member change it.
C7: A-XCH-1 MUST refuse the header while two names are equal, naming both pins.
V1: The toaster's header has LED_PIN 8, MOTOR_IN1 4 and MOTOR_IN2 5.
<!-- file: TC-1.md -->
---
id: TC-1
title: Reading lines
verifies: [C1, C2, C3]
---

GoogleTest.
Given parts U1, R1 and D1, when "U1 D9 -> R1 1", "u1.gnd1, d1 cathode : GND", "# note", "" and "U1 D99 -> R1 2" are read, then there are two connections, the second on net GND, and line 5 is returned with "U1 has no pin D99".
Given a project with one ESP32, when "ESP23 4 to R1 1" is read, then the reason suggests ESP32.
<!-- file: TC-2.md -->
---
id: TC-2
title: Header
verifies: [C5, C6, C7]
---

GoogleTest.
Given the toaster with LED DIN on GPIO 8 and driver IN1 and IN2 on GPIO 4 and 5, when the header is exported, then it contains exactly the lines "#define LED_PIN 8", "#define MOTOR_IN1 4" and "#define MOTOR_IN2 5" and compiles in a C++ test file.
When MOTOR_IN2 is renamed MOTOR_IN1, then the export is refused and names GPIO 4 and GPIO 5; the name "2nd led" is stored as "PIN_2ND_LED".
<!-- file: TC-3.md -->
---
id: TC-3
title: Paste on screen
verifies: [C4]
---

Qt Test.
Given a project with the night light's parts and a clipboard with its 10 connections and one faulty line, when Paste pin list is clicked, then 10 lines are ticked and 1 has a reason; nothing is in the netlist yet.
When it is confirmed, then the netlist has 10 connections, and one undo removes them all.
<!-- file: prose.md -->
**Requirement.** Connections can be pasted as text, one per line:

```text
# night light
U1 D9 -> R1 1
R1.2, D1 anode : LED_A
```

Each line names two pins and may end with a net name. Tabs, commas, "->", "→" and "to" all work between the pins, and capital letters do not matter. Before anything is added, HackCAD shows which lines work and why the others do not: "Line 3: no part called ESP23. Did you mean ESP32?" The good lines are then added together as one undo step.

The pin map can be saved as an Arduino header, `<project>_pins.h`, with one `#define` per pin in use. For the toaster that gives `LED_PIN 8`, `MOTOR_IN1 4` and `MOTOR_IN2 5`. Names come from the part and its signal and can be changed. Two equal names stop the export.

**Rationale.** On a bigger board clicking every pin takes too long (UF-76). The header means the code uses the same pin numbers as the model (SRC-24#p21). The text format is assumed; it accepts what people are likely to copy from a spreadsheet or a web page.

**Verification.** Core tests parse good and bad lines and compare the header with a stored file. A shell test pastes the night light's list.
