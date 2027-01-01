---
id: DLG-ELEC-01.CR-6
target: DLG-ELEC-01
kind: correction
version: pending
date: 2026-12-31
issue: "#118"
summary: "as built (#118): Assist, Tidy routing and the KiCad suggestion are built, and Add board has a game controller that is ready made"
pins: [definition@0.12.4]
from: b4b83f0894b1
to: d59418f6ff34
---

## Clauses

@ E1 edit
~ Route cards | fixed list: "Draw a board here", "Link a KiCad file", "Proto board", "Reference [-board"-]{+board", "Game controller"+} | pick one; each card has a picture and one line: "Mill it in the space", "Made by a fab house", "Plan and test on a breadboard or perfboard", "Type the size of a board you [-have"-]{+have", "Buttons, stick and Pi, already connected"+}
@ E2 edit
~ Continue | — | enabled once a card is picked; for the card of drawing it closes the dialog and opens the Board view on a millimetre grid with the outline tool active; {+for the game controller it reads "Add board"; +}with Proto board picked the same button is E7
@ I2 edit
~ exit: drawing opens SCR-ELEC-02;{+ the game controller opens it with its parts and traces in place, all of them the member's own to change;+} a linked file opens SCR-ELEC-02 with the panel of SCR-ELEC-04

## Files

```diff
--- /dev/null
+++ b/controller.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 170 84" width="170" height="84"><rect width="170" height="84" fill="#f7f8fa"/><rect x="25" y="18" width="120" height="48" rx="14" fill="#bfe3cb" stroke="#6b7278" stroke-width="1.3"/><path d="M44 32L44 24L72 24M52 42L74 42M126 42L98 42M118 52L118 60L90 60" stroke="#c4782f" stroke-width="1.6" fill="none"/><rect x="72" y="22" width="26" height="40" rx="2" fill="#6fae86" stroke="#6b7278" stroke-width="1.3"/><circle cx="44" cy="32" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="36" cy="42" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="52" cy="42" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="44" cy="52" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="118" cy="32" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="110" cy="42" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="126" cy="42" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/><circle cx="118" cy="52" r="3.5" fill="#fff" stroke="#6b7278" stroke-width="1.3"/></svg>
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -6,3 +6,3 @@
 VStack(alignment: .leading, spacing: 18) {
-  Framed(title: "Add board", width: 850) {
+  Framed(title: "Add board", width: 1030) {
     VBoxLayout(spacing: 12) {
@@ -14,2 +14,3 @@
           RouteCard(picture: "DLG-ELEC-01/reference.svg", name: "Reference board", line: "Type the size of a board you have")
+          RouteCard(picture: "DLG-ELEC-01/controller.svg", name: "Game controller", line: "Buttons, stick and Pi, already connected")
         }
@@ -28,3 +29,3 @@
       }
-      .frame(width: 786).id("E4")
+      .frame(width: 966).id("E4")
       HBoxLayout(spacing: 8) {
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-This dialog offers every way to get a board into the project: draw it, link it from KiCad, plan it on a proto board, or describe a board that already exists.
+This dialog offers every way to get a board into the project: draw it, link it from KiCad, plan it on a proto board, describe a board that already exists, or start from a finished game controller.
```
