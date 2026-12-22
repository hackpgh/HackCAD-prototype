---
title: Languages, names and keys
---

# Languages, names and keys

How the app takes its words from translation files, what a screen reader is told, and how the keys of the tools are kept
apart, as the code on `main` is built (#142). It implements R-APP-027 (all wording can be translated), the naming and key parts of
R-APP-025 (keyboard and screen readers) and the Language field of DLG-SHELL-03 E1, which R-APP-026 shares with theme and scale.

## Translation files

`src/shell/translations.h` holds all of it.

- **A language is a file.** `hackcad_<code>.ts`, such as `hackcad_de.ts`, in a folder `translations` beside the program (on macOS
  also in the bundle's `Resources/translations`) or in the member's profile folder; `translationFolders()` names them and
  `languagesIn()` lists English and every language that has a file, each by its own name and with how much of it is translated.
  A file in the profile folder wins over one beside the program. The field stays enabled with English alone, so that Tab and a
  screen reader reach it, and its tip says where the files go.
- **The app reads `.ts` itself.** `Catalogue` is a `QTranslator` that reads the Qt Linguist XML with `QXmlStreamReader`, so a
  community file works as it is saved from Qt Linguist, with no `lrelease` and no new build (C4). vcpkg's Qt has no Linguist
  tools, so the release build could not compile `.qm` files anyway. An entry that is missing, empty or marked unfinished
  answers nothing, and Qt then shows the English text (C3).
- **Plurals.** `tr("%n bodies", nullptr, n)` in the code; the file has one `numerusform` per form of the language, and
  `pluralForm()` picks one by the rules of the language (one form for Japanese, Chinese and others; French; the Slavic rules;
  one and other for the rest). A language without rules here falls back to one and other. Placeholders are numbered (`%1`, `%2`),
  so a translation may put them in another order (C5).
- **Choosing one.** `Settings::language()` keeps the code with the member's other settings. `main()` calls `useLanguage()` before
  the first window, and the settings dialog calls it again when the member chooses another: what opens from then on is in the
  new language, and the windows that are open change at the next start, which the line under the field says. Turning every
  open window over at once would need each of them to rebuild its words on `QEvent::LanguageChange`, which none does yet.

### The English source

English is the source language: the texts in `tr()` are the English text. With Qt's Linguist tools installed (they come with
the Qt installer, not with vcpkg), the build target `hackcad_translations` runs `lupdate` over the shell and writes
`translations/hackcad_en.ts`; a translator copies it to `hackcad_<code>.ts` and fills it in Qt Linguist. Every `tr()` must have
a context that `lupdate` can see: a class with `Q_OBJECT`, or `Q_DECLARE_TR_FUNCTIONS(<context>)` in a class (as `RuleWords`,
`NameWords`, `TargetWords`, `PanelWords` and `CardButton` have), or `QT_TRANSLATE_NOOP("<context>", …)` for a table. A
`tr()` in a class without either takes the context of its Qt base class at run time, which no catalogue has.

## Words from the core

The core has no Qt and never translates (A-API-1).

- **Messages.** `src/core/messages.h` is the register of what the core says as an ID with named values instead of a sentence
  (C2), each with its English forms for one and for several; `hc_messages()` gives it to the shell. The first is "bodies
  exported" with `count`, which the export answer carries as `message`. `sayMessage()` in the shell forms the sentence: from
  the catalogue (context `CoreMessage`, source the English form for several, the ID as its disambiguation, with plural forms), else from the register's English.
- **Everything else the core says** is still an English sentence: problems, reasons, the names of project types, tool sets,
  tools, shelves and templates from the core's data. `coreWords()` passes them through the context `CoreWords`, so a catalogue
  can translate them, but `lupdate` cannot see them, so they are not in the English source; a translator adds them by hand.
- **Data is never translated** (C6): names the member typed, parameter names, the stored names of features, numbers in files.
  A project made in another language is saved byte for byte as one made in English (`translation_test`).

## What a screen reader is told

Each control has an accessible name: the text of a button or a label, the label of a form row, or `setAccessibleName()` where
the label is elsewhere (as the folder fields of the settings dialog). `ValueField::setLabel()` names its line after the field's
label, and its value shows with its unit.

`showsWordsFrom(widget, WordsFrom::data | WordsFrom::core)` marks a widget whose words are not the shell's: the member's data
(names, file names, languages by their own name) or a sentence of the core. The check below skips those, and reads everything
else.

## The checks

- `screen_words_test` (in shards, as the screen pictures) opens every screen and state registered for the screen pictures
  with a `MarkingTranslator` installed, which wraps every text it is asked for as `[!! text !!]`, and fails on a visible text
  that is not marked, outside numbers, units, size codes such as A4 or M5, the names in the project and the name HackCAD
  (R-APP-027 V1, TC-1), and on a focusable control without a name (R-APP-025 C5, TC-3). Its slot `theCheckFindsWhatIsMissing`
  shows that it finds both. `tests/shell/words_on_screen.h` has the walk.
- `translation_test`: a file is a language without a build, missing entries show in English, plurals and order, the core's
  message in another language, and project data the same in every language (R-APP-027 TC-2, TC-3). `messages_test` (core):
  every registered message has English.
- `key_map_test` (R-APP-025 TC-2): `keyClashes()` over the words of every tool finds no key that starts two tools, and refuses a
  copy with Fillet and Chamfer both on F, naming both; "sefh" typed into a parameter's name stays text and starts no tool; S in
  the 3D view starts Sketch. A field takes a printable key before any shortcut (`QEvent::ShortcutOverride`), so no code is needed
  for that.

## Known limits

- Stepping through faces and edges with the arrow keys and the announcements of R-APP-025 C3 and C6 are not built.
- The units of value fields are shown in their value but not checked by a test.
- A language change reaches the open windows only at the next start.
- No translation ships; the English source lacks the core's sentences and data names (above). A human translator, and a pass with
  real screen readers (R-APP-025 TC-M1), are still needed.
