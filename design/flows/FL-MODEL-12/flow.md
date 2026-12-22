---
id: FL-MODEL-12
title: Name a sketch or a part
status: active
version: 0.16.7
rev: 0
maturity: draft
area: MODEL
serves: [F-APP-6]
realizes: [UC-MODEL-13]
hash: 0c461e728829
pins: [definition@0.11.2, design@0.16.15]
---

N1: start "The member double-clicks the name of the sketch or part in the model tree or…" [SCR-MODEL-01] → N2
N2: action "The name turns into a field with the whole name selected (SCR-MODEL-01.I6)" [SCR-MODEL-01] → N3
N3: action "The member types the new name and presses Enter; the field closes and the row…" → N4
N4: decision "the name is empty, or another part (for a part) or another sketch or step of…?" → N9 "yes" | N5 "no"
N5: decision "the member presses Esc or clicks elsewhere?" → N10 "yes" | N6 "no"
N6: action "The new name stands at once in the Sketches tab, the history bar…" [SCR-MODEL-02] → N7
N7: decision "the member undoes?" → N11 "yes" | N8 "no"
N8: end "The sketch or part has the member's name everywhere it is named; the rename…"
N9: end "the field stays open with the reason under it, such as 'Another sketch is…"
N10: end "the old name stays"
N11: end "the old name comes back everywhere in one step"
