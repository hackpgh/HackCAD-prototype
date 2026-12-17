---
id: FL-MODEL-02
title: Rebuild and repair
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-HIST-2]
realizes: [UC-MODEL-02]
source: [SRC-16#p14, SRC-15#p45]
hash: b1fd675a5d9a
pins: [definition@0.4.5, design@0.8.10]
---

N1: start "An earlier step was edited" → N2
N2: action "Rebuild from the first changed step" → N3
N3: decision "Is every face and edge found again?" → N4 "yes" | N5 "a clear likely match" | N7 "no"
N4: decision "Did the step build?" → N13 "yes" | N8 "no"
N5: action "Build with the likely match and mark the step amber" [SCR-MODEL-02] → N6
N6: decision "Member checks the match" → N13 "Looks right" | N9 "Pick another"
N7: action "Step turns red: needs a face or edge; closest match highlighted" [DLG-MODEL-01] → N10
N8: action "Step turns red: cause and a value that works" [DLG-MODEL-01] → N10
N9: action "Member picks a face or edge in the viewport" → N2
N10: decision "What does the member choose?" → N9 "Use this one, or pick" | N11 "Try the value, or Edit" | N12 "Suppress" | N14 "Undo"
N11: action "The step's value changes" → N2
N12: action "The step is skipped" → N2
N13: end "Model built to the end"
N14: end "Model as it was before the edit"
