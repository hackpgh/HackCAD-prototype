---
id: TC-2
title: Packages are complete
verifies: [C3, C4, C5, C6, C8]
---

**Given** the three archives of `v0.0.1`.
**When** a Python check unpacks them and the app runs with `--version`.
**Then** each prints `0.0.1`; each has `INSTALL.txt`, separate Qt and Open CASCADE library files, and one licence file per manifest library; and `codesign --verify --deep` accepts the macOS app.
