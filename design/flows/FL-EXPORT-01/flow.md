---
id: FL-EXPORT-01
title: Export and checks
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
realizes: [UC-EXPORT-01, UC-EXPORT-03, UC-EXPORT-04]
source: [SRC-16#p18, SRC-15#p52]
hash: e6f24efb66d3
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "Ctrl/Cmd+E" → N2
N2: action "Choose format and options" [DLG-EXPORT-01] → N3
N3: decision "What kind of output?" → N4 "STL or 3MF" | N10 "PDF" | N8 "STEP"
N4: decision "Does every body fit the bed?" → N6 "yes or no printer" | N5 "no"
N5: decision "Split it?" [DLG-EXPORT-01] → N11 "yes" | N6 "export anyway"
N6: decision "Is every mesh closed?" → N8 "yes" | N7 "no"
N7: action "Name the open bodies and leave them out" [DLG-EXPORT-01] → N8
N8: decision "Can the files be written?" → N9 "yes" | N2 "no"
N9: end "Files saved; opened in the slicer if chosen"
N10: action "Check pages and scale" [DLG-EXPORT-03] → N8
N11: end "Split tool opens"
