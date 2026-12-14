---
id: TC-3
title: Stored and safe
verifies: [C6, C7]
---

GoogleTest.

**Given** an SVG with a script and an external image link, an empty SVG, and a 60 MB file.

**When** each is dropped; the first file is then deleted and the project reopened.

**Then** the first is placed without any network or script activity and is still there after reopening; the others are refused as "no outlines" and "too large".
