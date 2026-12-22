---
id: R-APP-025.CR-1
target: R-APP-025
kind: correction
version: pending
date: 2026-12-22
issue: "#142"
summary: "as built (#142): key map checked by key_map_test, letters in fields are text, every control named (screen_words_test); C7 refused by the tests; arrow stepping and announcements (C3, C6) not built yet; R-APP-027: .ts files read at start from the app's or the profile's translations folder, English source by hackcad_translations, the core's register begins with bodies exported, the other core sentences go through CoreWords; DLG-SHELL-03 E1: a language reaches what opens afterwards and all at the next start"
from: 55fb7ab9b3ce
to: 3af1b758bd24
---

## Clauses

@ C7 edit
~ A-UI-1 MUST follow the key map in the design, and {+its tests MUST +}refuse[- at build time-] two commands with the same key in the same context.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,6 +6,6 @@
 
-Qt Test, shell.
+Qt Test, shell: `key_map_test`. The key map check is `keyClashes()` over the words of every tool.
 
 **Given** the parameter name field with the focus, and then the viewport.
-**When** "sefh" is typed in each; and the key map check runs on the register, and on a copy with Fillet and Chamfer both on F.
+**When** "sefh" is typed in the field and S in the viewport; and the key map check runs on the register, and on a copy with Fillet and Chamfer both on F.
 **Then** the field contains "sefh" and no tool started; in the viewport S starts Sketch; the register passes and the copy is refused, naming both commands.
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-Qt Test reading the accessibility tree.
+Qt Test reading the accessibility tree. The names are checked by `screen_words_test` on every registered screen and state; the units of value fields and the announcements are not checked yet.
 
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** Qt Test that uses only key events and reads the accessibility tree, and a manual pass with real screen readers.
+
+**As built (#142).** The keys of the tools are one list, the words of the tools, and `key_map_test` refuses a list in which two tools share a key, naming both (C7); it runs with the tests, not while compiling. A letter typed into a text or value field is text and starts no tool, because a field takes a printable key before any shortcut (C4). Every screen registered for the screen pictures is opened with the marked language of R-APP-027, and every visible control must have a name a screen reader says (`screen_words_test`, C5); a value field says its unit as part of its value, which that check does not read. Not built yet: stepping through faces and edges with the arrow keys and the announcements (C3, C6; TC-1 and the announcement part of TC-3), and the manual pass with screen readers (TC-M1).
```
