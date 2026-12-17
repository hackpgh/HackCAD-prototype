---
id: UC-MACH-02
title: From finished part to pattern
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MACH
serves: [F-MACH-5]
realizes: [F-MACH-5.UC-1, F-MACH-5.UC-2]
satisfies: [F-MACH-5.AC1, F-MACH-5.AC2, F-MACH-5.AC3, F-MACH-5.AC4, F-MACH-5.AC5, F-MACH-5.AC6, F-MACH-5.AC7, F-MACH-5.AC8]
screens: [SCR-MACH-05]
flow: FL-MACH-01
source: [SRC-22#p9, SRC-22#p10, SRC-22#p11, SRC-22#p12, SRC-22#p16]
hash: 97d467b19227
pins: [definition@0.3.0, design@0.4.8]
---

G1: Make a pattern that can be printed, pressed in sand and cast.
P1: The part is finished, its machined faces are marked and the Casting tool set is on.
T1: The member selects the part ▸ Casting ▸ Make pattern.
S1: On SCR-MACH-05 the member sets metal and mould and clicks the parting face.
S2: The member runs Draft check and adds 2° to the red faces.
S3: The member sets the machining allowance and leaves small holes solid.
S4: The member accepts the shrink value and runs Core check.
S5: The member sends the pattern to the Print tab.
X1: S1 — the face is not flat → another face is asked for
X2: S2 — a face cannot take the draft → it stays red, with the reason
X3: S4 — the metal has no sourced value → the member types the space's own
X4: T1 — the member drags a face of the pattern later → the edit is refused with a way to the finished part
O1: A pattern marked print, an as-cast shape for the CNC job, and the finished part as it was.
<!-- file: prose.md -->
The order of the steps is fixed, because shrinkage has to come last.
