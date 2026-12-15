---
id: TC-8
title: Keys and other tools in the middle of a shape
verifies: [C12, C14]
---

Framework: Qt Test, `viewport_drawing_test`.

**Given** a chain with one finished line.

**When** Enter is pressed; then a new line is started and the Rectangle tool is chosen.

**Then** Enter ends the chain and keeps the line, the started line is dropped, the Rectangle tool is on, and the sketch has one line.
