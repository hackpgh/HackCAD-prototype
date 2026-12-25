---
id: FL-LIB-02
title: Publish and approve
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
serves: [F-LIB-3]
realizes: [UC-LIB-01]
source: [SRC-16#p15, SRC-25#p17]
hash: 08a00109bccd
pins: [definition@0.2.0]
---

N1: start "Publish as template" [DLG-LIB-01] → N2
N2: action "Tick the open settings, add sizes, check snap points" → N3
N3: decision "Do all sizes build?" → N4 "yes" | N2 "no: correct the red rows"
N4: decision "Which library?" → N5 "My library" | N6 "Space library"
N5: end "Available to the member at once"
N6: decision "Does the space ask for approval?" → N7 "yes" | N9 "no"
N7: action "The admin tries the part" [DLG-LIB-04] → N8
N8: decision "Approved?" → N9 "yes" | N10 "no"
N9: end "On the shelf for everyone, with picture and owner"
N10: end "Back to the owner with the reason"
<!-- file: prose.md -->
Approval is on by default and is a setting of the space library.
