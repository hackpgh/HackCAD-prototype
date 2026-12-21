---
requirement: R-APP-028
title: Rename a part, a sketch or a step in place
status: implemented
version: 0.19.2
date: 2026-12-21
issue: 307
---

# R-APP-028 — Rename a part, a sketch or a step in place

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.2 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Window and projects](../narrative/architecture/window.md) |
| 0.19.1 | 2026-12-19 | implemented | #264 | C8 is now met for the Name field of R-APP-029 too: a rename made there shows at once in both lists, the history bar and the label in place, and one made in the tree shows in the field; the panel field uses the same renameIn() as the tree. Test shell.model_tree_rename_test. | [Window and projects](../narrative/architecture/window.md) |
| 0.18.0 | 2026-12-19 | partial | #269 | A double-click on a name in the model tree or the Sketches tab, F2, or Rename in the new row menu puts a name field over the row with the name selected (C1). It opens no sketch and does not roll back the history (C2). The arrow only opens and closes a part (C3). Enter keeps the name, while Esc, a click elsewhere or focus leaving keep the old one (C4). rename_part and rename_feature refuse an empty name or one another part, or another sketch or step of the project, has, ignoring case and end spaces, and the reason shows under the open field and is announced (C5, C6, C11). Each rename is one undo step, without end spaces, and no command is sent for the same name (C7). The new name shows at once in both lists, the history bar and the label in place (C8). Enter or Edit sketch opens a sketch (C9). The menu has Edit sketch / Edit, Rename and Delete as in the history bar (C10). Tests rename.refuses_empty_and_taken_names, rename.takes_free_names_without_their_spaces, shell.model_tree_rename_test. Not met: C8 for the R-APP-029 Name field, which is not built yet | [Window and projects](../narrative/architecture/window.md) |
