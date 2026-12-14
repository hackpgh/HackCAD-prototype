---
id: FL-EXPORT-02
title: Cutting file check
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
realizes: [UC-EXPORT-02]
source: [SRC-16#p19, SRC-15#p52]
hash: dde80fc1134d
pins: [definition@0.2.0]
---

N1: start "Flat face or sketch chosen" [DLG-EXPORT-02] → N2
N2: decision "Are all loops closed?" → N6 "yes" | N3 "no"
N3: decision "How big is the gap?" → N4 "under 0.01 mm" | N5 "0.01 mm or more"
N4: action "Join closes it without asking" [DLG-EXPORT-02] → N6
N5: decision "Close it with a line?" [DLG-EXPORT-02] → N6 "close it" | N7 "leave it"
N6: decision "Does the kerf fit everywhere?" → N9 "yes" | N8 "no"
N7: action "Member ticks that open lines are exported as they are" [DLG-EXPORT-02] → N6
N8: action "Mark the contour that is too narrow" [DLG-EXPORT-02] → N6
N9: end "File written at true size"
