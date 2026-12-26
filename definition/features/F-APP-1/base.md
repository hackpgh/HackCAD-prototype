---
id: F-APP-1
title: Projects and .hackcad documents
status: active
version: 0.2.0
rev: 0
page: FEAT.APP
slot: features
order: 1
source: [SRC-15#p18, SRC-15#p19, SRC-15#p38, SRC-15#p46, SRC-15#p48, SRC-16#p10]
hash: ad7f6614e108
---

G1: A member keeps a whole project in one local file that opens anywhere, stays editable and never goes out of date.
C1: A project is one `.hackcad` file on the member's own disk or network drive; no account or server is involved. Must.
C2: The file stores what the member did (parameters, features, sketches, assemblies, drawings), and the shapes are rebuilt from it. Must.
C3: Each project works in millimetres or inches, chosen when it is created and changeable later (AP-3). Must.
C4: A member can type a value in any unit, in any project, and it is converted (25mm, 1-3/8, 1 3/8in, 0.75"). Must.
C5: Files written by an older HackCAD open in a newer one; data written by a newer HackCAD survives a save in an older one. Must.
C6: Library parts used in a project travel inside its file, so it opens without the library or a network. Must.
C7: The start of the app offers the member's recent projects and starter templates (box, enclosure, bracket). Should.
AC1: A saved project that is closed and reopened has the same parameters, history and names, and every body has the same volume to within 0.001 % (UC-2).
AC2: In a project set to inches, typing 25mm gives a length of exactly 25 mm, and switching the project to millimetres changes no size (UC-1).
AC3: A project saved by every earlier released file format opens and rebuilds without an error (UC-2).
AC4: Saving an unchanged project twice gives the same document text, and changing one feature changes only that feature's entry (UC-2).
AC5: A project using a library part opens with that part intact on a computer with no network and no library folder (UC-2).
AC6: The ten most recent projects are listed newest first, and one whose file has gone is marked instead of failing (UC-3).
<!-- file: prose.md -->
**Problem.** Members want a file they own: no subscription, no account, and no risk that a project made today cannot be opened next year. They also work in different units, often within one project.

**Change.** A project is one local `.hackcad` file. It holds the member's intent (parameters, parts, features, sketches, assemblies and drawings) and a copy of every library part used, so it opens on any computer, with or without a network. Shapes are rebuilt from that intent. Each project is set to millimetres or inches, but any field accepts any unit (`25mm`, `1-3/8`, `1 3/8in`, `0.75"`), and changing the project's units never changes a size. Older files are upgraded on opening. Data that an older app does not recognise is kept when it saves. Files are also tidy enough for version control: changing one feature changes one entry.

The app opens with the ten most recent projects (number assumed) and a few starter templates (box, enclosure, bracket), so nobody has to hunt for a file or face an empty screen.

**Done when.** A project reopens with the same history and the same volumes (within 0.001 %, assumed); a 25 mm value typed in an inch project is exactly 25 mm; every earlier file format still opens; a project with library parts opens with no network; and the recent list shows the last ten projects and marks missing files.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Work in the units the craft uses
---

**Actor:** Member. **Precondition:** A project is open in inches.

**Goal:** Enter a part's datasheet size in millimetres without converting it by hand.

**Outcome:** The value is stored exactly as typed, is shown in the project's units, and no other size has changed.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Save a project and open it elsewhere
---

**Actor:** Member moving between home and a lab computer. **Precondition:** The project contains library parts and an editable history.

**Goal:** Carry on with the same project on another computer, perhaps with a newer HackCAD and no network.

**Outcome:** The project opens with the same sizes, names and history, and every step is still editable.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Return to recent work
---

**Actor:** Member. **Precondition:** The member has opened projects on this computer before.

**Goal:** Continue yesterday's project without looking for its file.

**Outcome:** The project is open after one choice; a project whose file was moved or deleted is clearly marked.
