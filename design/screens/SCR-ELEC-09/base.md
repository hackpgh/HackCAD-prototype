---
id: SCR-ELEC-09
title: Electronics design check
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-23#p12, SRC-19#p21, SRC-24#p20, SRC-27#p20, SRC-15#p28]
serves: [F-ELEC-7, F-ELEC-9 (E5)]
satisfies: [F-ELEC-7.AC1, F-ELEC-7.AC2, F-ELEC-7.AC3, F-ELEC-7.AC4, F-ELEC-9.AC3]
maturity: draft
hash: fc1a481e22af
pins: [definition@0.2.0]
---

E1: Result list | the last check | errors (red), warnings (amber) and passes (green), each with one sentence
E2: E-stop row | each emergency stop | "The E-stop breaks the mill's power through the relay." or "The E-stop only tells the ESP32. It must cut motor power itself, or through a relay."
E3: Battery checklist | each battery pocket | "Protected cell", "Fuse fitted", "No sharp edges near the pocket", each to be ticked
E4: Cable row | each cable | "Display cable bends to 8 mm. It needs at least 12 mm."
E5: Clearance row | parts inside a body | "3 mm clear around every part" and "USB port lines up with the side hole"
E6: Cable chain | the moving cable | length, links, bend radius and the travel it covers
S1: state not run: → "Click Design check."
S2: state all clear: → "No problems found."
S3: state checklist open: a battery is not confirmed → amber "Battery: 2 of 3 points to confirm"
S4: state out of date: the project changed since the check → "Out of date" with Run again
I1: entry: Design check in the Electronics tools
I2: clicking a row selects the part and zooms to it
I3: ticking a battery point records it in the project; changing the battery clears the ticks
A1: rows give their level as a word ("Error", "Warning", "OK") as well as a colour
<!-- file: prose.md -->
Design check looks at the project's electronics for things that are unsafe or will not fit. Every finding is one plain sentence that can be clicked.
