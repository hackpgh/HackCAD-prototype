---
id: DLG-EXPORT-03.CR-3
target: DLG-EXPORT-03
kind: clarification
version: 0.17.1
date: 2026-12-25
issue: "#354"
summary: "design audit (#354): brought in line with the built app: missing relations, stale steps and mockups"
pins: [definition@0.12.1]
from: 2484cc3f5b33
to: 6d460ce3a245
---

## Clauses

@ meta.satisfies
- [F-XCH-4.AC1, F-XCH-4.AC2, F-XCH-4.AC5]
+ [F-XCH-4.AC1, F-XCH-4.AC2, F-XCH-4.AC5, F-XCH-4.AC8]
@ E4 edit
~ "Export PDF" button | — | the default button; asks where to save, writes the [-file-]{+file, whose text can be searched,+} and closes the dialog; disabled, with the reason as its tooltip, until every page is drawn

## Files

(none)
