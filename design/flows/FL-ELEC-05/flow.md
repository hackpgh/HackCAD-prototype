---
id: FL-ELEC-05
title: Fit an enclosure around a board
status: active
version: 0.16.7
rev: 0
maturity: draft
area: ELEC
serves: [F-ELEC-5]
realizes: [UC-ELEC-01]
hash: 1d0deab594ba
pins: [definition@0.11.1]
---

N1: start "The member clicks Enclosure, or right-clicks the board and chooses Enclosure…" [DLG-ELEC-03] → N2
N2: action "The member picks the board; DLG-ELEC-03 shows a preview with standoffs under…" [DLG-ELEC-03] → N3
N3: decision "the board has no mounting holes?" → N13 "yes" | N4 "no"
N4: action "The member checks wall, clearance, standoffs and lid, which are filled in…" → N5
N5: action "The member checks the list of openings, one for each port that meets a wall" → N6
N6: decision "a port is not wanted?" → N14 "yes" | N7 "no"
N7: decision "a port does not reach the wall?" → N15 "yes" | N8 "no"
N8: action "The member clicks OK; the base and the lid appear with the print chip" → N9
N9: action "For a board with buttons, the member chooses Cutout ▸ From board and picks…" [DLG-ELEC-04] → N10
N10: action "The member watches the section while setting the clearance, and clicks OK" → N11
N11: decision "the cap would sit below the case?" → N16 "yes" | N12 "no"
N12: end "The project has a base and a lid that follow the board. History shows one…"
N13: end "corner supports are used, and the dialog says so"
N14: end "the member unticks it and its opening disappears"
N15: end "it is listed with its distance and left unticked; the member moves the part…"
N16: end "the row is amber and suggests a taller cap or a thinner shell"
