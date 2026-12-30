---
id: UXR-MACH-001
title: Standards are shown by name
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-2, F-MACH-3]
satisfies: [F-MACH-2.AC3]
applies_to: [SCR-MACH-02, SCR-MACH-03]
source: [SRC-16#p32, SRC-15#p51]
hash: 37216e3fdacb
pins: [definition@0.12.4, design@0.17.4]
---

C1: Every value taken from a standard or a chart MUST show on hover where it comes from, such as "ISO 286-2" or "ISO 273, normal".
C2: A value the member typed over MUST be marked as their own, with a way back to the standard one.
V1: Hovering each result on the two screens names a source; typing over one shows the mark.
