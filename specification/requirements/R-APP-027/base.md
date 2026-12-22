---
id: R-APP-027
title: All wording can be translated
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 27
source: [F-APP-5.C6, SRC-15#p58]
constrained_by: [A-UI-1, A-API-1]
design: [DLG-SHELL-03.E1, DLG-SHELL-03.S2]
requires: [R-TYPE-004]
hash: 17bec43df2af
pins: [specification@0.20.18]
---

C1: A-UI-1 MUST take every text a member sees from a translation catalogue, with English as the source.
C2: A-API-1 MUST send messages from the core as a message ID with named values, never as a finished sentence.
C3: A-UI-1 MUST show the English text for an entry that is not translated.
C4: A-UI-1 MUST load community translations from files, without a new build of the app.
C5: A-UI-1 MUST support plural forms and placeholders that change their order.
C6: A-UI-1 MUST leave project data unchanged by the language: parameter names, features' stored names and numbers in files.
V1: With a test language that marks every text, no unmarked text is visible.
<!-- file: TC-1.md -->
---
id: TC-1
title: The marked language
verifies: [C1, C4]
---

Qt Test, shell.

**Given** a generated catalogue in which every text is wrapped, such as "[!! Save !!]", placed in the translations folder.
**When** the app starts with it and every screen, menu and dialog is opened.
**Then** every visible text is marked, except names the member typed, numbers and units, and file names.
<!-- file: TC-2.md -->
---
id: TC-2
title: Messages from the core
verifies: [C2, C5]
---

GoogleTest and Qt Test.

**Given** a catalogue that puts the value before the noun and has separate forms for one and several, and the core's register of messages.
**When** the message "bodies exported" is shown for 1 and for 3.
**Then** the core sent only an ID with `count`; the two texts use the right forms and order; and every registered message ID has an English text.
<!-- file: TC-3.md -->
---
id: TC-3
title: Gaps and stored data
verifies: [C3, C6]
---

Qt Test, shell.

**Given** a catalogue with 50 % of the entries removed, in a language with a decimal comma.
**When** a project with the parameter `wall = 2.4` and the feature "Extrude 1" is created in it, saved and opened in English.
**Then** the missing texts show in English; the document text equals one saved in English; and `wall` is 2.4.
<!-- file: prose.md -->
**Requirement.** Every text a member sees comes from a translation catalogue whose source is English. The core sends message IDs with values, such as "fillet too large" with the radius and edge length, and the shell forms the sentence. Texts without a translation show in English. Community translations are files that can be added without building the app again. Plurals and word order are handled. The language never changes project data: parameter names, stored feature names and numbers in files stay as they are.

**Rationale.** English ships first, and translations come from the community (SRC-15#p58). That works only if no sentence is fixed in the code.

**Verification.** A generated test language, and a scan of the source.
