---
id: UXR-SHELL-006
title: Empty panels and recommendations explain themselves
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-4]
satisfies: [F-APP-4.AC1]
source: [SRC-16#p11, SRC-16#p31, SRC-16#p32]
hash: 4d295d785b4e
pins: [definition@0.11.2, design@0.16.15]
---

C1: Every panel, tree and list MUST say what it is for when it is empty and offer the first action, such as "No parts yet · Drag stock from the library".
C2: Every recommended value MUST have a one-line reason under it.
C3: A craft or engineering term MUST have a one-line explanation on hover, with a picture where one helps.
C4: Presets MUST lead with plain words, such as "Fine · Medium · Coarse", with the numbers still on screen.
C5: A view, state or tool group that differs from the usual MUST be named by a visible control or label.
V1: A walk through every panel of a new project finds no blank panel and no unexplained term.
