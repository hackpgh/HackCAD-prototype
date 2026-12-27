---
id: UXR-WOOD-001.CR-1
target: UXR-WOOD-001
kind: correction
version: 0.17.3
date: 2026-12-27
issue: "#371"
summary: "design audit (#371): woodworking screens, use cases and flow as built, the new criteria for measured sizes and refused cabinet sizes, the link of a printer value, decimals where a length is no whole 1/32 in, Space in Test fit"
pins: [definition@0.12.3]
from: ec47a473a3d9
to: ab12c759475e
---

## Clauses

@ C1 replace
- Lengths in woodworking projects MUST be shown as fractions to the nearest 1/32 in, with the exact decimal on hover.
+ Lengths of a stock and of the parts cut from it MUST be shown as fractions of an inch where they are a whole number of 1/32 in, and with decimals where they are not, such as 0.71 in; a fraction of a stock shows its decimal on hover.

## Files

(none)
