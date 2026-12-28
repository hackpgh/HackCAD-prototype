---
id: TC-4
title: What a drawing leaves out
verifies: [C8]
---

Qt Test.

**Given** an SVG drawing without units that has a closed square and one text,
**when** it is brought onto a face,
**then** the panel says "1 closed outline · 1 text left out: turn it into paths first · the file names no unit: check the width".

Automated: shell test `viewport_artwork_test`, `whatADrawingLeavesOut`.
