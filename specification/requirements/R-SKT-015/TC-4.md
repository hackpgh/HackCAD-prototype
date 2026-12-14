---
id: TC-4
title: Enter belongs to the field first
verifies: [C5]
---

Framework: Qt Test.

**Given** a rectangle whose width field is open.

**When** 50 and Enter are typed, and then Enter again after the tool has ended.

**Then** the first accepts the width and the sketch stays open; the second finishes the sketch.
