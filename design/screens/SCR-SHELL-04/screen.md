---
id: SCR-SHELL-04
title: Status bar
status: active
version: 0.16.1
rev: 6
maturity: draft
area: SHELL
serves: [F-TYPE-3, F-APP-1 (E2), F-VIEW-1 (E2), F-APP-2 (E1 S1 S2)]
satisfies: [F-APP-1.AC2, F-APP-2.AC4, F-VIEW-1.AC15]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p10, SRC-16#p13, SRC-15#p39, SRC-25#p6, SRC-27#p3, SRC-38]
hash: 4825fc619f4c
pins: [definition@0.11.2, design@0.16.15]
refs: [DLG-PRINT-01, SCR-PRINT-01, SCR-SHELL-02, SCR-SHELL-06]
---

E1: Save state | the document | "Saved", "Unsaved changes" or "Saving…"
E2: Units and precision, such as "mm · 0.01" or "in · 1/32", followed while the ground grid shows by its step, such as "mm · 0.01 · grid 10 mm" or "in · 1/32 · grid 1 in" (SCR-SHELL-06.E12) | the document and the camera | the step changes with the zoom; a click opens a menu: "Millimetres", "Inches (fractions)", "Inches (decimals)"
E3: Selection summary | the selection | such as "1 face · 1,600 mm²", "3 bodies", counting solid bodies only; blank with no selection and with only sketches selected
E4: Message area | the active workspace | what is still free in a sketch ("2 things free: height, position"), and for a few seconds the time of the last rebuild, after it or alone; where a click does something the text is underlined and its tooltip says what
E5: Printer and bed check | the bed check of the project's printer (SCR-PRINT-01.E6) | "fits the Prusa MK4 (250 × 210)" in green with a check mark, "Baseplate is 44 mm too wide" in red with a warning sign and the buttons "Split for printing" and "Orient", or "Pick a printer to check the bed"; clicking the text opens DLG-PRINT-01; only in 3D print projects, on the Model and Print tabs
S1: state autosaved: an autosave has finished → E1 adds "recovery copy 14:32"
S2: state autosave failed: the recovery copy cannot be written → E1 turns amber with an exclamation mark: "Can't autosave: ‹reason›"
S3: state narrow window: → E4 shortens first, then E3; E1 and E2 always show
S4: state nothing to say: E3 or E4 is empty → the line before it is hidden too
I1: entry: always visible in SCR-SHELL-02
I2: hovering any shortened text shows it in full
A1: E1 and E4 are announced politely when they change, never interrupting speech
