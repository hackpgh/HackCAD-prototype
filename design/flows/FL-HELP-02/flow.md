---
id: FL-HELP-02
title: Tutorial step
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
realizes: [UC-HELP-02]
source: [SRC-16#p11]
hash: 68d4c04e8958
pins: [definition@0.2.0]
---

N1: start "Step appears and its control is ringed" [SCR-HELP-04] → N2
N2: decision "What does the member do?" → N3 "the step" | N4 "something else" | N5 "Show me" | N6 "Skip step" | N9 "leave"
N3: action "Tick the step" [SCR-HELP-04] → N7
N4: action "Offer to undo to the last step" [SCR-HELP-04] → N2
N5: action "Play the step without doing it" [SCR-HELP-04] → N2
N6: action "Do the step for the member" [SCR-HELP-04] → N7
N7: decision "Last step?" → N8 "yes" | N1 "no"
N8: end "Part finished; offer export or a new project"
N9: end "Project kept; start screen offers to continue" [SCR-SHELL-01]
