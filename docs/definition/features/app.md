---
title: "Features: App and documents"
def_version: 0.12.1
status: draft
updated: 2026-12-25
page_id: FEAT.APP
---

# Features: App and documents

### F-APP-1 — Projects and .hackcad documents

**Problem.** Members want a file they own: no subscription, no account, and no risk that a project made today cannot be opened next year. They also work in different units, often within one project.

**Change.** A project is one local `.hackcad` file. It holds the member's intent (parameters, parts, features, sketches, assemblies and drawings) and a copy of every library part used, so it opens on any computer, with or without a network. Shapes are rebuilt from that intent. Each project is set to millimetres or inches, but any field accepts any unit (`25mm`, `1-3/8`, `1 3/8in`, `0.75"`), and changing the project's units never changes a size. Older files are upgraded on opening. Data that an older app does not recognise is kept when it saves. Files are also tidy enough for version control: changing one feature changes one entry.

The app opens with the ten most recent projects (number assumed) and a few starter templates (box, enclosure, bracket), so nobody has to hunt for a file or face an empty screen.

**Done when.** A project reopens with the same history and the same volumes (within 0.001 %, assumed); a 25 mm value typed in an inch project is exactly 25 mm; every earlier file format still opens; a project with library parts opens with no network; and the recent list shows the last ten projects and marks missing files.

**F-APP-1.UC-1 — Work in the units the craft uses**

**Actor:** Member. **Precondition:** A project is open in inches.

**Goal:** Enter a part's datasheet size in millimetres without converting it by hand.

**Outcome:** The value is stored exactly as typed, is shown in the project's units, and no other size has changed.

**F-APP-1.UC-2 — Save a project and open it elsewhere**

**Actor:** Member moving between home and a lab computer. **Precondition:** The project contains library parts and an editable history.

**Goal:** Carry on with the same project on another computer, perhaps with a newer HackCAD and no network.

**Outcome:** The project opens with the same sizes, names and history, and every step is still editable.

**F-APP-1.UC-3 — Return to recent work**

**Actor:** Member. **Precondition:** The member has opened projects on this computer before.

**Goal:** Continue yesterday's project without looking for its file.

**Outcome:** The project is open after one choice; a project whose file was moved or deleted is clearly marked.

### F-APP-2 — Undo, autosave and crash recovery

**Requires:** F-APP-1

**Problem.** Novices learn by trying things. They only do that when a wrong step, or a crash on an old lab computer, cannot cost them their work.

**Change.** Every change can be undone and redone without a limit, whether it was made in a sketch, on the model or in another workspace. Work is saved automatically every 60 seconds to a recovery copy; the member's own file changes only when they save. The app also records each change as it happens. After a crash it reopens, offers the recovered work, and replays everything up to the last finished change. The member can decline and go back to the last saved version. If one feature cannot be built, the problem is shown on that feature and the rest of the project stays usable.

**Done when.** 500 mixed changes (a test size, assumed; there is no limit) undo to the start and redo to the end; killing the app at any moment loses no finished change; declining recovery gives the last saved project; and autosave never interrupts a drag or typing.

**F-APP-2.UC-1 — Try something and go back**

**Actor:** Member. **Precondition:** A project with several changes made in sketches and on the model.

**Goal:** Explore an idea and return to how things were.

**Outcome:** The project is back at the chosen earlier state, and the idea can still be brought back.

**F-APP-2.UC-2 — Carry on after a crash**

**Actor:** Member on a lab computer. **Precondition:** The app or the computer stopped while there was unsaved work.

**Goal:** Get the work back without redoing it.

**Outcome:** The project is restored up to the last finished change, or the member chooses the last saved version.

### F-APP-3 — Problem reports from inside the app

**Requires:** F-TYPE-3

**Problem.** HackCAD is tried on real hardware at HackPGH almost daily. Problems noticed there are lost unless reporting them takes seconds and includes the facts a developer needs.

**Change.** A tester writes a title and some notes. The app adds its version and build, the operating system, the graphics card and driver, and the active workspace, then shows exactly what will be posted. Sending creates an issue labelled `tester-report` in `hackpgh/HackCAD-prototype`. The repository is a setting, so it can change later. Testers enter their own GitHub token once. It is kept in the operating system's credential store, because lab computers are shared, and the app offers reporting only when a token is set. Reports are text only for now; attachments and a relay without personal tokens come later.

**Done when.** A report becomes one labelled issue that matches its preview; without a token reporting is not offered; a failed send keeps the text and explains why; and the token appears in no file or log.

**F-APP-3.UC-1 — Report a problem while testing**

**Actor:** Tester. **Precondition:** A token is set and the app has just done something wrong.

**Goal:** Tell the developer what happened, with the facts about this computer.

**Outcome:** A labelled issue exists with the tester's words and the system details, and the tester carries on working.

**F-APP-3.UC-2 — Become a tester**

**Actor:** Tester. **Precondition:** The tester has a GitHub token for the repository (Issues, read and write).

**Goal:** Turn on problem reports on this computer, for this member only.

**Outcome:** Reporting is available, and the token is held only in the credential store and can be removed.

### F-APP-4 — Hints, error coach and built-in tutorial

**Requires:** F-TYPE-3, F-HIST-1

**Problem.** Members give up on CAD programs when they do not know the next step or cannot tell why something was refused. Manuals do not help in the middle of a task.

**Change.** A hint always says the next step in one sentence, with the shortcut. When something fails, the error coach says what failed and why, with the measured cause, and offers two fixes as buttons, for example "Fillet too large for this edge · Try 1.5 mm · Edit fillet". Recommended values carry a one-line reason, and empty panels say what to do first. Failures never end in a dead-end dialog.

A 10-minute tutorial for each project type lets a newcomer build something real: a phone stand (3D print), a shelf (woodworking), an ESP32 case (electronics) or a drilled bracket (machining). Each step is ticked when it has been done. Two small hints come from the camera slider tutorial: an animation of an eccentric spacer closing the gap on a V-wheel, and a belt tension note on idler slots.

**Done when.** The hint follows what the member does; a too-large fillet can be fixed with one click; every tutorial runs from start to finish; and 80 % of new members finish their first part within 15 minutes in a moderated test.

**F-APP-4.UC-1 — Know what to do next**

**Actor:** New member. **Precondition:** A tool is active or a panel is empty.

**Goal:** Continue without asking someone or leaving the app.

**Outcome:** The member has done the next step and the advice has moved on.

**F-APP-4.UC-2 — Get unstuck after a failure**

**Actor:** Member. **Precondition:** A feature cannot be built with the values given.

**Goal:** Understand the cause and repair the part.

**Outcome:** The model builds again with a value the member accepted, or the feature is open for editing.

**F-APP-4.UC-3 — Learn by building something**

**Actor:** New member. **Precondition:** HackCAD is installed; no experience is needed.

**Goal:** Build a first real part for their own craft in about 10 minutes.

**Outcome:** A finished tutorial project that the member made, and the confidence to start their own.

### F-APP-5 — Installers, offline use, accessibility, localisation

**Requires:** F-APP-1

**Problem.** Lab computers are old, shared and sometimes offline. Members use Windows, macOS and Linux, and some rely on a keyboard, a screen reader or large text. A free tool that fails any of them is not free for everyone.

**Change.** HackCAD installs from signed packages on Windows 10/11 (x64 and arm64), macOS 13 or later (universal) and Linux (AppImage, Flatpak and .deb, for x64 and arm64). It needs no network and no account, and sends nothing unless the member asks it to. It runs on 8 GB of memory with integrated graphics. Every action works from the keyboard. Panels, values and results are announced to screen readers. The interface scales from 100 to 200 %, has light, dark and high-contrast themes, and pairs every colour with a shape, line style or icon. All wording can be translated, with English first. Library and update packages are signed, and templates contain data only.

Releases 0.1 to 0.3 are unsigned test builds. Signed installers come with the beta.

**Done when.** Each installer runs on a clean computer without a warning; the tutorials work offline; the app starts in under 3 seconds and turns a 500,000-triangle model at 60 frames per second on the hardware floor; a part can be made with the keyboard alone; nothing is cut off at 200 % in a 1280 × 800 window; and a tampered package is refused.

**Readable text (SRC-34).** Text sizes follow the system's own fonts, measured in points, so they hold on a high-density laptop screen as on a desktop monitor, and the interface scale only ever makes them larger. A tool that cannot be used yet still has a readable name; it is told apart by more than faint grey.

**F-APP-5.UC-1 — Install on a lab computer**

**Actor:** Space admin. **Precondition:** A five-year-old computer with 8 GB of memory, possibly offline.

**Goal:** Give members a working HackCAD without accounts or an internet connection.

**Outcome:** HackCAD starts and works fully on that computer.

**F-APP-5.UC-2 — Work with the keyboard and large text**

**Actor:** Member with limited vision or mobility. **Precondition:** HackCAD is installed.

**Goal:** Model a part without a mouse, at a readable size.

**Outcome:** The part is finished and every control could be reached and read.

**F-APP-5.UC-3 — Update the shared library safely**

**Actor:** Space admin. **Precondition:** A library or update package has been downloaded.

**Goal:** Install it knowing it is genuine.

**Outcome:** A genuine package is installed; a changed one is refused and nothing is altered.

### F-APP-6 — Names for parts, sketches and steps

**Requires:** F-APP-2, F-HIST-1

**Problem.** Every part and sketch got a number for a name ("Part 1", "Sketch 4") and there was no way to change it outside the history bar, so in a project of a dozen sketches a member could not tell which one held the hinge holes. Testers expected a double-click on the name in the list to rename it, and the name to be editable in the sketch's properties beside its rules (SRC-41).

**Change.** A double-click on a name in the list of parts and sketches turns it into a field; Enter keeps the new name and Esc keeps the old one. The arrow that opens and closes a part does what it always did. The properties of a selected part, sketch or step, and of the open sketch above its rules, have a Name field too. A name cannot be empty and cannot repeat another part's, or another sketch's or step's of the project; the reason is said in a few words. The new name shows at once in the lists, the history and the sketch's label in the 3D view, and one undo brings the old name back.

**Done when.** A sketch and a part are renamed from the list and from their properties, the names show everywhere, a bad name is refused with its reason, undo restores the old name, and the renamed sketch still opens for editing.

**F-APP-6.UC-1 — Give a sketch or a part a name that says what it is**

**Actor.** A member working in a project with several parts and sketches.

**Precondition.** The project has at least one part or sketch with the name HackCAD gave it.

**Goal.** Call the sketch or part by what it is, such as "Hinge holes" or "Lid", so it can be found again.

**Outcome.** The new name stands everywhere the sketch or part is named, and the old name can be brought back with one undo.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.1 | 2026-12-25 | AC7 for the starter templates of C7, as built (#354) |
| 0.12.0 | 2026-12-25 | open a damaged project from its autosave (#348, SRC-45) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.4.6 | 2026-12-17 | definition audit: F-SKT-5 AC5 and AC8 as built (first way at once, others beside; slowest clash 4.7 s), F-APP-5 AC5 at wide letters, F-APP-2 AC4 measured (#221) |
| 0.4.1 | 2026-12-15 | audit (#168): F-VIEW-1 cites SRC-35 and SRC-36, gains the icon row (C8, AC9-AC12) as built; smoothness and typical part replaced by 60 fps at 500,000 triangles; F-APP-5 AC5 gets the 1280 x 800 window; F-HIST-5 C2 and C4 get 150 ms and 1 second |
| 0.4.0 | 2026-12-14 | SRC-34 (developer prompt 2026-12-14): text readable on high-density screens at 100 %, never below the system's standard sizes, unusable tools still legible (C8, AC7) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.0 | 2026-12-25 | open a damaged project from its autosave (#348, SRC-45) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.4.6 | 2026-12-17 | definition audit: F-SKT-5 AC5 and AC8 as built (first way at once, others beside; slowest clash 4.7 s), F-APP-5 AC5 at wide letters, F-APP-2 AC4 measured (#221) |
| 0.4.1 | 2026-12-15 | audit (#168): F-VIEW-1 cites SRC-35 and SRC-36, gains the icon row (C8, AC9-AC12) as built; smoothness and typical part replaced by 60 fps at 500,000 triangles; F-APP-5 AC5 gets the 1280 x 800 window; F-HIST-5 C2 and C4 get 150 ms and 1 second |
| 0.4.0 | 2026-12-14 | SRC-34 (developer prompt 2026-12-14): text readable on high-density screens at 100 %, never below the system's standard sizes, unusable tools still legible (C8, AC7) |
| 0.2.0 | 2026-12-14 | Page created |
