---
id: UXR-PRINT-001
title: Gaps are shown with a number and a plain word
status: active
version: 0.1.0
rev: 0
maturity: draft
area: PRINT
serves: [F-PRT-1, F-PRT-3]
satisfies: [F-PRT-1.AC4]
applies_to: [DLG-PRINT-01, SCR-PRINT-01, SCR-PRINT-02]
source: [SRC-16#p32]
hash: 12359010f1ce
pins: [definition@0.12.1, design@0.17.1]
---

C1: Every clearance, finish and support result MUST show a plain word and its number together, such as "Normal · 0.2 mm".
C2: A check that fails MUST say by how much and offer the tool that fixes it.
V1: A walk through the three items finds no number without a word, no word without a number, and no red state without an action.
