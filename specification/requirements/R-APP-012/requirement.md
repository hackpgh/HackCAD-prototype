---
id: R-APP-012
title: Build a problem report
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 12
source: [F-APP-3.C2, F-APP-3.C3, F-APP-3.AC1, SRC-29#p8, SRC-29#p9]
constrained_by: [A-RPT-1]
design: [DLG-HELP-01.E3]
hash: 7143f323d03b
---

C1: A-RPT-1 MUST build a report with a pure function from the title, notes, app version and build, operating system and version, graphics card and driver, and active workspace.
C2: A-RPT-1 MUST put the notes first, unchanged except as C6 requires, followed by a "System" section with one line per detail.
C3: A-RPT-1 MUST write "unknown" for a detail that cannot be found, and never leave the line out.
C4: A-RPT-1 MUST refuse a title that is empty after trimming, and limit it to 256 characters.
C5: A-RPT-1 MUST NOT include the project's name, file paths, the member's name or the token.
C6: A-RPT-1 MUST neutralise `@` mentions in the title and notes so that no GitHub user is notified.
V1: The same input always gives the same text, and the preview shows that text.
