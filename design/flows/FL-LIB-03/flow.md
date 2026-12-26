---
id: FL-LIB-03
title: Publish and use a sample project
status: active
version: 0.17.0
rev: 1
maturity: draft
area: LIB
serves: [F-LIB-3]
realizes: [UC-LIB-03]
hash: e20b4e55af69
pins: [definition@0.12.1, design@0.17.1]
refs: [DLG-LIB-02, SCR-LIB-03]
---

N1: start "The member clicks Project ▸ Publish as sample project, or opens the start…" [DLG-LIB-02] → N2
N2: action "The member picks the gallery and ticks what goes along, such as the motion…" [DLG-LIB-02] → N3
N3: action "The member clicks Publish; the card appears in the gallery" → N4
N4: decision "the network drive cannot be reached?" → N9 "yes" | N5 "no"
N5: action "Another member clicks the card on the start screen (SCR-LIB-03) and then…" [SCR-LIB-03] → N6
N6: decision "the sample was made with a newer HackCAD?" → N10 "yes" | N7 "no"
N7: action "A new project opens with a name based on the sample" → N8
N8: end "The sample is never changed by those who use it"
N9: end "Publish is refused and nothing is written"
N10: end "'Made with a newer version', and opening it follows the normal rules for…"
