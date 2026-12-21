---
id: FL-EXPORT-03
title: Import a file
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
realizes: [UC-EXPORT-05]
source: [SRC-15#p18]
hash: 99d8f58d9c69
pins: [definition@0.11.1, design@0.16.6]
---

N1: start "File chosen or dropped" → N2
N2: decision "Can it be read?" → N4 "yes" | N3 "no"
N3: end "Reason shown; project unchanged" [DLG-EXPORT-04]
N4: decision "STEP or mesh?" → N5 "STEP" | N6 "mesh"
N5: decision "Part or reference?" [DLG-EXPORT-04] → N8 "part" | N9 "reference"
N6: decision "Does the file state its units?" → N9 "yes" | N7 "no"
N7: action "Member confirms units from the size shown" [DLG-EXPORT-04] → N9
N8: end "Editable body with one Import step"
N9: end "Grey, locked reference"
