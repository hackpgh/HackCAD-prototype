---
id: UC-LIB-01
title: Publish a part as a template
status: active
version: 0.17.0
rev: 1
area: LIB
maturity: draft
persona: all
serves: [F-LIB-3]
realizes: [F-LIB-3.UC-1]
satisfies: [F-LIB-3.AC1, F-LIB-3.AC2, F-LIB-3.AC3]
screens: [DLG-LIB-01, DLG-LIB-04, SCR-LIB-01]
flow: FL-LIB-02
source: [SRC-15#p9 UC-08, SRC-16#p15, SRC-25#p17]
hash: 76adac1f03ee
pins: [definition@0.12.1, design@0.17.1]
refs: [DLG-LIB-01, DLG-LIB-04, SCR-LIB-01]
---

G1: Let others use a part at their own sizes without breaking it.
P1: The project is saved and the part has at least one parameter.
T1: The member clicks Library ▸ Publish as template.
S1: The member picks the library and the shelf (DLG-LIB-01).
S2: The member ticks the settings that others may change; the rest show a lock.
S3: The member adds named sizes if wanted, and checks the snap points.
S4: The member clicks Publish.
S5: In a space that asks for approval, the admin opens the request, tries the part and approves it (DLG-LIB-04).
S6: The part appears on the shelf with its picture and owner (SCR-LIB-01).
X1: S1 — My library is chosen → no approval: the part is available to the member at once.
X2: S3 — one of the sizes cannot be built → that row is red and Publish is off until it is corrected or removed.
X3: S4 — the network drive cannot be reached → "The space library is not reachable", with "Save to My library" and "Try again".
X4: S5 — the admin does not approve → the owner sees the reason on the part in My library.
O1: The template is on the shelf with the open settings, the locked values, its owner and its version.
