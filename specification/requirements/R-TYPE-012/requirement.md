---
id: R-TYPE-012
title: One picture per tool
status: active
version: 0.11.1
rev: 1
page: REQ.TYPE
slot: reqs
order: 12
source: [F-TYPE-5.AC1, F-TYPE-5.C4, SRC-15#p33, SRC-16#p9, SRC-16#p33, SRC-28#p22]
constrained_by: [A-UI-1, A-REND-1, A-BLD-1]
design: [SCR-SHELL-05.E3, SCR-SHELL-03.E2]
requires: [R-TYPE-006]
hash: 20ae1bf14130
pins: [specification@0.10.28]
refs: [A-BLD-1, A-UI-1]
---

C1: A-UI-1 MUST take a tool's picture, name and description from one entry in the tool register, and use it in the toolbar, hover cards, command search and menus.
C2: A-BLD-1 MUST generate the pictures of tools that make or change solids with the app's off-screen renderer, from a small sample model per tool, showing before and after with the changed part in orange.
C3: A-BLD-1 MUST use SVG drawings kept in the repository for all other tools.
C4: A-BLD-1 MUST fail the build when a registered tool has no picture, or no description of three to five words; in the prototype a shell test fails instead, and a tool without a picture shows the first letter of its name.
C5: A-UI-1 MUST show pictures sharply at 100 % to 200 % and readably in every theme.
C6: A-BLD-1 MUST NOT use the tutorial or reference-guide images.
V1: The same image is found in all four places for each tool.
