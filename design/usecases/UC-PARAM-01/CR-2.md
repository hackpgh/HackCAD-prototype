---
id: UC-PARAM-01.CR-2
target: UC-PARAM-01
kind: correction
version: 0.17.3
date: 2026-12-27
issue: "#371"
summary: "design audit (#371): woodworking screens, use cases and flow as built, the new criteria for measured sizes and refused cabinet sizes, the link of a printer value, decimals where a length is no whole 1/32 in, Space in Test fit"
pins: [definition@0.12.3]
from: daa7f2aa1b6c
to: f4ae91ce1e44
---

## Clauses

@ X2 edit
~ S3 — a printer or material value is clicked → it is [-read-only, with-]{+read-only;+} a [-link-]{+stock value links+} to [-the-]{+its+} [-profile or stock-]{+stock,+} where it can be [-changed.-]{+changed, and the link of a printer value is off for now.+}

## Files

(none)
