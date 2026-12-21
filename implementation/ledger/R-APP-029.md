---
requirement: R-APP-029
title: A Name field in Properties
status: implemented
version: 0.19.2
date: 2026-12-21
issue: 307
---

# R-APP-029 — A Name field in Properties

<!-- written by `vio-docs ledger record`; never edit -->

| Version | Date | Status | Issue | Change in the code | Pages |
|---|---|---|---|---|---|
| 0.19.2 | 2026-12-21 | implemented | #307 | Audit of the implementation site: the clauses were reworded or added by later specification audits to match the code as built; the code was read again and is unchanged by this. What is recorded before still holds. | [Window and projects](../narrative/architecture/window.md) |
| 0.18.0 | 2026-12-19 | implemented | #264 | A field labelled Name stands at the top of the properties panel for the one part, sketch or step selected, and none for several, none or while a tool is on; a part counts when its row alone is chosen in the tree (C1). For an open sketch it stands above the Corners panel and the Constraints (C2). Enter, or leaving the field with a changed name, renames with rename_part or rename_feature and the reasons of R-APP-028; Esc, or leaving with a refused or empty name, puts the old name back and the reason stays under the field (C3). A rename in the tree, undo and redo show in the field at once (C4). The field is named Name and its reason has the accessible role of an alert (C5). Test shell.model_tree_rename_test (renameInProperties, propertiesNameFollowsTheSelection). | [Window and projects](../narrative/architecture/window.md) |
