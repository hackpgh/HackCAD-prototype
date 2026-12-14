---
id: TC-M1
title: Real credential stores
verifies: [C1]
---

Manual, once per release on Windows 11, macOS and Ubuntu.

**Given** a new tester account on the computer.
**When** the tester saves a token, restarts HackCAD and opens the Help menu; then logs in as another user of the same computer.
**Then** the entry is visible in Credential Manager, Keychain Access or Passwords and Keys; reporting is available after the restart and not for the other user.
