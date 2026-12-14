---
id: TC-M1
title: Clean install without a network
verifies: [C2, C3, C4]
---

Manual, on clean Windows 10 x64, Windows 11 arm64, macOS 13, Ubuntu x64 and Linux arm64.

**Given** a computer without HackCAD or developer tools, disconnected from the network, and a standard (not administrator) account.
**When** the package is installed and HackCAD is started by double-clicking `bracket.hackcad`.
**Then** no security warning and no administrator prompt appears on Windows or macOS, and the project opens.
