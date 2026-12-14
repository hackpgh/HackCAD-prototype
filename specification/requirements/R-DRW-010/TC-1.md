---
id: TC-1
title: Defaults and changes
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** Shop drawing sheets in a millimetre and an inch document, the first with a plain dimension and one with ±0.02,
**when** they are made and the first sheet's tolerance is changed to ±0.2,
**then** the blocks read "Unless stated: ±0.1 mm, angles ±0.5°" and "Unless stated: ±0.005 in, angles ±0.5°", then the first ±0.2 mm; the second dimension still reads ±0.02 and the plain one shows no tolerance.
