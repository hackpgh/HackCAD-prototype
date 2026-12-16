---
id: UXR-SKETCH-003
title: Nothing in a sketch changes silently
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-3, F-SKT-5, F-SKT-10]
applies_to: [SCR-SKETCH-01, DLG-SKETCH-03, DLG-SKETCH-05]
source: [SRC-15#p40, SRC-16#p7, SRC-16#p31]
maturity: draft
hash: 224845cef9fd
pins: [definition@0.4.3, design@0.8.1]
---

C1: A rule added, dropped or refused by HackCAD MUST be shown: a glyph when added, a note in the hint bar when dropped, a card when it clashes.
C2: A note in the hint bar MUST stay for at least 4 seconds or until the next action, whichever is later.
C3: A sketch MUST NOT change while a question about it is open.
V1: Adding a redundant horizontal rule shows the note "Already horizontal, so this rule wasn't added" and leaves the rule count unchanged.
<!-- file: prose.md -->
The 4 seconds are assumed; the sources say only "a brief note".
