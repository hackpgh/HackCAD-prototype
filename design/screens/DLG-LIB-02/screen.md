---
id: DLG-LIB-02
title: Publish as sample project
status: active
version: 0.17.1
rev: 4
area: LIB
maturity: draft
serves: [F-LIB-3]
satisfies: [F-LIB-3.AC4]
source: [SRC-18#p31, SRC-24#p25]
hash: 9683d1102e5e
pins: [definition@0.12.1]
refs: [DLG-SHELL-03]
---

E1: Title and description | fields | filled from the project.
E2: Gallery | the space's gallery or My samples | the space's only when its folder was reached; a space sample is in the gallery at once, or, in a space that asks for approval (DLG-SHELL-03.E8), waits for the admin.
E3: Include | Motion study, Print plates, Pin map | only what the project has; ticked by default.
E4: Picture | from the current view, or moving if the motion study is included | —
E5: Publish | button | "Publishing…" while the sample is written; the dialog can be closed meanwhile, and a refusal says why.
S1: unsaved changes: "Save the project first", with Save and continue.
S2: linked files outside the project: a list of the files; "A copy is included".
I1: entry: Project ▸ Publish as sample project.
A1: the include list says what each item adds.
