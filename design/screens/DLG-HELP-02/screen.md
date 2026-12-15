---
id: DLG-HELP-02
title: Tester reports settings
status: active
version: 0.4.9
rev: 2
maturity: draft
area: HELP
serves: [F-APP-3]
satisfies: [F-APP-3.AC2, F-APP-3.AC4]
over: DLG-SHELL-03
source: [SRC-17#p8, SRC-29#p8]
hash: ee482e182a6c
pins: [definition@0.3.2]
---

E1: Line "For testers: send problem reports straight to the developers. You need a GitHub token for the repository with Issues: read and write" | — | with a "How to make a token" link
E2: "Repository" field | the configuration | `hackpgh/HackCAD-prototype` at first; owner/name
E3: "Token" field | typed or pasted | shown as dots; empty when one is stored, with "A token is saved on this computer"
E4: "Save token" button | — | tests the token, then stores it
E5: "Remove token" button | the credential store | only when one is stored
S1: state saved: → a green check mark, "Ready. Help ▸ Report a problem is now in the menu"
S2: state token rejected: → "GitHub didn't accept this token"; nothing is stored
S3: state offline: → "Can't check the token now. Save it anyway?" with "Save" and "Cancel"
S4: state no credential store: → "This computer has no safe place for the token, so reports are off"
S5: state bad repository name: → "Use the form owner/name"
S6: state checking: → "Checking the token with GitHub…"; the token field is locked meanwhile
S7: state repository not found: → "Can't find ‹repository›, or this token can't see it"; nothing is stored
I1: entry: Settings ▸ Tester reports
I2: "Remove token" acts at once and hides the menu item
A1: the token field is announced as a password field and its content is never read out
