---
id: DLG-HELP-01
title: Report a problem
status: active
version: 0.4.9
rev: 2
maturity: draft
area: HELP
serves: [F-APP-3]
satisfies: [F-APP-3.AC1, F-APP-3.AC3]
over: SCR-SHELL-02
source: [SRC-29#p8, SRC-17#p8]
hash: c766b86e2667
pins: [definition@0.3.2]
refs: [DLG-HELP-02]
---

E1: "Title" field | typed by the tester | one line; a counter shows from 200 of 256 characters
E2: "What happened?" field | typed by the tester | several lines; placeholder "What did you do, what did you expect, what happened instead?"
E3: "This will be posted" preview | the report | the complete text: title, notes, version and build, system, graphics card and driver, workspace, label and repository
E4: "Send report" button | — | enabled once the title has text
E5: "Cancel" button | — | —
S1: state sending: → "Sending…"; the fields are locked and Cancel stops the sending
S2: state sent: → "Thanks! Report #‹n› was created" with "Open it" and "Close"
S3: state no network: → "Can't reach GitHub. Your text is safe" with "Try again" and "Copy report"
S4: state token refused: → "GitHub didn't accept your token. It may have expired" with "Change token" (DLG-HELP-02) and "Copy report"
S5: state repository not found: → "Can't find ‹repository›, or your token can't see it" with "Open settings"
S6: state too many requests: → "GitHub asks us to wait until ‹time›" with "Copy report"
S7: state server error: → "GitHub had a problem (‹status›). Your text is safe" with "Try again" and "Copy report"
I1: entry: Help ▸ Report a problem, which is in the menu only when a token is set
I2: E3 updates as the tester types
I3: Esc closes; text not yet sent is kept until it is sent or HackCAD closes
A1: the result is announced; focus moves to the first button of the message
