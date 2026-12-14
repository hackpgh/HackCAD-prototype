---
id: FL-HELP-04
title: Sending a report
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
realizes: [UC-HELP-04]
source: [SRC-17#p8, SRC-29#p8]
hash: 28a1a236be9f
pins: [definition@0.2.0]
---

N1: start "Help menu opens" → N2
N2: decision "Is a token stored?" → N4 "yes" | N3 "no"
N3: end "No Report a problem item"
N4: action "Write title and notes; read the preview" [DLG-HELP-01] → N5
N5: decision "Send?" → N6 "Send report" | N11 "Cancel"
N6: action "Create the issue" [DLG-HELP-01] → N7
N7: decision "Did GitHub accept it?" → N8 "yes" | N9 "token refused" | N10 "no network or busy"
N8: end "Issue number shown"
N9: action "Change the token; text is kept" [DLG-HELP-02] → N5
N10: action "Try again or copy the report" [DLG-HELP-01] → N5
N11: end "Nothing sent"
