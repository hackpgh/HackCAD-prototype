---
id: FL-LIB-01
title: Insert, snap and join
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
serves: [F-LIB-2]
realizes: [UC-LIB-02]
source: [SRC-15#p10, SRC-16#p15]
hash: 2410823ff599
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "Part picked from the library" [SCR-LIB-01] → N2
N2: decision "How is it inserted?" [SCR-LIB-02] → N3 "Reference or Part" | N4 "Footprint"
N3: action "Drag the part; matching geometry lights up" → N5
N4: action "Drag the part; the cut shows as a ghost" → N5
N5: decision "Does something match?" → N6 "yes" | N10 "no"
N6: action "Show the most likely way to join" [SCR-LIB-02] → N7
N7: decision "Accept?" → N8 "Enter" | N6 "Tab: next option" | N10 "Esc"
N8: decision "Footprint?" → N9 "yes" | N11 "no"
N9: action "Cut the missing holes into the host" → N11
N10: action "Leave the part where it was dropped, not joined" → N11
N11: end "Part in the tree with its mode chip"
