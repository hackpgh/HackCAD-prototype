---
id: UC-SHELL-03
title: Find a tool, switch workspace or change the type
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-TYPE-3, F-TYPE-1]
realizes: [F-TYPE-3.UC-1, F-TYPE-3.UC-2, F-TYPE-1.UC-2]
satisfies: [F-TYPE-3.AC1, F-TYPE-3.AC2, F-TYPE-3.AC3, F-TYPE-3.AC5, F-TYPE-1.AC3, F-TYPE-1.AC4]
persona: [all]
screens: [SCR-SHELL-02, SCR-SHELL-03, SCR-SHELL-04, SCR-SHELL-05, DLG-SHELL-01]
flow: FL-SHELL-03
source: [SRC-15#p23, SRC-15#p35, SRC-16#p4, SRC-27#p25]
hash: b398b74826fb
pins: [definition@0.5.1, design@0.10.8]
---

G1: Reach the right tools without losing the place in the work.
P1: A project is open.
T1: The tool the member wants is not on the toolbar.
S1: The member looks at the switcher in SCR-SHELL-05 and clicks "Electronics"; the tools and shelves change.
S2: For a tool in another workspace, the member clicks its tab or presses Ctrl/Cmd+1 to 5; the selection stays.
S3: For a tool by name, the member presses Ctrl/Cmd+K, types "gear" in SCR-SHELL-03 and presses Enter.
S4: If the project has changed character, the member opens DLG-SHELL-01 from the type chip and changes the type or the sets.
X1: S3 — the tool needs a selection → the hint bar asks for it
X2: S3 — nothing matches → "Browse all tools" lists every tool by craft
X3: S4 — a set in use is turned off → its tools are hidden and what was made with them stays
O1: The wanted tool is active and nothing in the model has changed.
<!-- file: prose.md -->
Three ways to the same tool, from the most visible to the fastest. The camera slider review found that members lost track when the toolbar changed without a visible control; the switcher fixes that.
