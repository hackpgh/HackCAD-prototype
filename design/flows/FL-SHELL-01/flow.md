---
id: FL-SHELL-01
title: "Every tool: select, preview, commit"
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
realizes: [UC-SHELL-09]
source: [SRC-16#p5, SRC-16#p6]
hash: d156c1977850
pins: [definition@0.2.0]
---

N1: start "Nothing selected" [SCR-SHELL-02] → N2
N2: action "Click geometry or choose a tool" [SCR-SHELL-02] → N3
N3: decision "Does the tool have what it needs?" → N5 "yes" | N4 "no"
N4: action "Hint bar asks for the pick" [SCR-HELP-01] → N3
N5: action "Dashed preview follows every drag and keystroke" [SCR-SHELL-02] → N6
N6: decision "Is the input valid?" → N8 "yes" | N7 "no"
N7: action "Preview turns red with a one-line reason" [SCR-SHELL-02] → N5
N8: decision "Commit or cancel?" → N9 "Enter or OK" | N10 "Esc"
N9: action "Change joins the history and stays selected" [SCR-SHELL-02] → N11
N10: action "Tool ends; a second Esc clears the selection" [SCR-SHELL-02] → N1
N11: decision "Keep it?" → N13 "yes" | N12 "undo"
N12: action "Ctrl/Cmd+Z returns to the state before" [SCR-SHELL-02] → N1
N13: end "Ready for the next tool"
