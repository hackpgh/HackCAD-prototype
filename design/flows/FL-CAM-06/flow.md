---
id: FL-CAM-06
title: Machine a casting held in a vise
status: active
version: 0.16.7
rev: 0
maturity: draft
area: CAM
serves: [F-CAM-2, F-CAM-4]
realizes: [UC-CAM-06]
hash: 12658385381a
pins: [definition@0.12.1, design@0.17.1]
---

N1: start "The member clicks Job setup with the casting selected" [DLG-CAM-01] → N2
N2: action "The member sets Stock to As-cast body and Workholding to Vise, soft jaws, and…" [DLG-CAM-01] → N3
N3: action "The member clicks the inner face's centre as Zero and reads the grip check" → N4
N4: decision "the gripped face is thin or rough, or the contact is small?" → N9 "yes" | N5 "no"
N5: action "The member adds Face, then Drill on the tapped-hole group, then Bore on the…" [SCR-CAM-02] → N6
N6: decision "no tap of that size is in the space library?" → N10 "yes" | N7 "no"
N7: action "The member simulates and reads the final sizes (SCR-CAM-03)" [SCR-CAM-03] → N8
N8: end "The job removes only the machining allowance and reaches the holes' thread…"
N9: end "an amber line says which and by how much; the member picks another face or…"
N10: end "the tap operation offers Add bit and cannot be posted without one"
