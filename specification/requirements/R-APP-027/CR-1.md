---
id: R-APP-027.CR-1
target: R-APP-027
kind: correction
version: pending
date: 2026-12-22
issue: "#142"
summary: "as built (#142): key map checked by key_map_test, letters in fields are text, every control named (screen_words_test); C7 refused by the tests; arrow stepping and announcements (C3, C6) not built yet; R-APP-027: .ts files read at start from the app's or the profile's translations folder, English source by hackcad_translations, the core's register begins with bodies exported, the other core sentences go through CoreWords; DLG-SHELL-03 E1: a language reaches what opens afterwards and all at the next start"
from: 17bec43df2af
to: dc540c050849
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,3 +6,3 @@
 
-Qt Test, shell.
+Qt Test, shell: `screen_words_test`. As built, the marks come from a translator that the test installs, which wraps every text it is asked for, instead of a generated file; "every screen" is every screen and state registered for the screen pictures, with their menus and dialogs where those are registered.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,3 +6,3 @@
 
-GoogleTest and Qt Test.
+GoogleTest `messages_test` and `export_test`, and Qt Test `translation_test` and `export_dialog_test`.
 
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,3 +6,3 @@
 
-Qt Test, shell.
+Qt Test, shell: `translation_test`.
 
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** A generated test language, and a scan of the source.
+
+**As built (#142).** A catalogue is a Qt Linguist file, `hackcad_<code>.ts`, in the folder `translations` beside HackCAD or in the member's profile folder; the app reads it itself at start, so a community file needs no compiler and no new build (C4), and an entry that is missing or unfinished shows in English (C3). Plurals follow the rules of the language for the languages the app knows rules for, and placeholders are numbered, so a translation can change their order (C5). The English source for translators is `translations/hackcad_en.ts`, written by the build target `hackcad_translations` where Qt's Linguist tools are installed; it holds the texts of the shell. The core's register of messages (C2) begins with "bodies exported", which the export sends as an ID with `count`; the core's other answers are still English sentences, which the shell passes through the context CoreWords, as it does the names of project types, tool sets, tools, shelves and templates that come from the core's data. Those are translatable but not in the English source yet, so a translator adds them by hand. Words the member typed, the names of things in the project and of languages are never translated (C6).
```
