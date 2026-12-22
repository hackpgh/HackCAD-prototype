---
id: UC-EXPORT-04
title: Print a plan at true scale
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
serves: [F-XCH-4]
realizes: [F-XCH-4.UC-2]
satisfies: [F-XCH-4.AC2, F-XCH-4.AC5]
persona: [all]
screens: [DLG-EXPORT-01, DLG-EXPORT-03]
flow: FL-EXPORT-01
source: [SRC-16#p17, SRC-20#p17, SRC-22#p19]
hash: 45897f464d98
pins: [definition@0.11.2, design@0.16.15]
---

G1: Get a PDF that can be measured with a ruler.
P1: The project has a drawing sheet.
T1: The member clicks "Export PDF" in the Drawing workspace.
S1: DLG-EXPORT-03 shows each page and its scale.
S2: The member chooses the sheets and clicks "Export PDF".
X1: S1 — a dimension lost its edge after a change → "Show me" opens it for review
O1: A vector PDF with one page per sheet, at the scale named in the title block.
