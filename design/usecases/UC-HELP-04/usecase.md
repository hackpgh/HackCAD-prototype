---
id: UC-HELP-04
title: Report a problem as a tester
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-APP-3]
realizes: [F-APP-3.UC-1, F-APP-3.UC-2]
satisfies: [F-APP-3.AC1, F-APP-3.AC2, F-APP-3.AC3]
persona: [all]
screens: [DLG-HELP-01, DLG-HELP-02]
flow: FL-HELP-04
source: [SRC-29#p8, SRC-17#p8]
hash: fd956a8d7dad
pins: [definition@0.4.3, design@0.8.0]
---

G1: Tell the developers what went wrong in under a minute.
P1: The tester has a GitHub token for the repository.
T1: Something does not work as expected.
S1: Once only, the tester opens DLG-HELP-02, pastes the token and clicks "Save token".
S2: The tester chooses Help ▸ Report a problem, types a title and notes in DLG-HELP-01, and reads the preview.
S3: The tester clicks "Send report" and sees the number of the new issue.
X1: S1 — GitHub rejects the token → nothing is stored and the page says so
X2: S3 — there is no network → the text is kept for "Try again", or copied with "Copy report"
X3: S3 — the token has expired → "Change token" opens the settings and the text is kept
O1: An issue labelled `tester-report` exists in the repository under the tester's own name.
