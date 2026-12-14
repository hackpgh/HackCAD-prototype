---
id: SCR-SHELL-04
title: Status bar
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-TYPE-3, F-APP-1 (E2), F-APP-2 (E1 S1 S2)]
satisfies: [F-APP-1.AC2, F-APP-2.AC4]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p10, SRC-16#p13, SRC-15#p39, SRC-25#p6, SRC-27#p3]
hash: 3af5dd39c9b5
pins: [definition@0.2.0]
---

E1: Save state | the document | "Saved", "Unsaved changes" or "Saving…"
E2: Units and precision, such as "mm · 0.01" or "in · 1/32" | the document | a click opens a menu: "Millimetres", "Inches (fractions)", "Inches (decimals)"
E3: Selection summary | the selection | such as "1 face · 1,600 mm²", "3 bodies"; blank with no selection
E4: Message area | the active workspace | what is still free in a sketch ("2 things free: height, position"), or the time of the last rebuild
E5: Printer and bed check | the chosen printer profile | such as "Prusa MK4 · fits"; only in projects with a printer
S1: state autosaved: an autosave has finished → E1 adds "recovery copy 14:32"
S2: state autosave failed: the recovery copy cannot be written → E1 turns amber with an exclamation mark: "Can't autosave: ‹reason›"
S3: state narrow window: → E4 shortens first, then E3; E1 and E2 always show
I1: entry: always visible in SCR-SHELL-02
I2: hovering any shortened text shows it in full
A1: E1 and E4 are announced politely when they change, never interrupting speech
<!-- file: prose.md -->
One line that answers "is my work safe, what units am I in, what have I selected?". Other areas add their own message to E4: the sketcher names what is still free, and the print tools show the bed check in E5.
