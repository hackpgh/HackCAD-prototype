---
title: "Requirements: App and documents"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.APP
---

# Requirements: App and documents

### R-APP-001 — Every change is a versioned command

**Requirement.** A document changes only through commands. Each committed command is written as JSON with a schema number (starting at 1), a type, its arguments and an ID, and is added to the document's command log. Running the written form again gives the same document. A command with an unknown type, a newer schema number, unsuitable arguments, an unknown field or an ID that was used before is refused with an error that names the field, and nothing changes. After each command, undo and redo the document announces which entities were added, changed or removed. Previews, selections and camera moves are not commands and leave no log entry; the core knows neither selection nor camera. A part counts as changed when its own name changes, not when one of its features does.

**Rationale.** Undo, redo, autosave and crash recovery all reuse this one log (SRC-15#p45). If any change bypassed it, all four would be wrong at once.

**Verification.** GoogleTest rebuilds documents from their logs and compares them, and feeds in faulty commands.

---

### R-APP-002 — Undo and redo without a limit

**Requires:** R-APP-001

**Requirement.** Every committed change since the project was opened can be undone, in reverse order, without a limit, and redone. Undo restores the earlier document exactly; redo restores the later one. A new change after an undo clears the redo list. Changes that belong together, such as one drag, undo as one step. Saving, autosaving and changing workspace do not affect the lists. Ctrl/Cmd+Z undoes and Shift+Ctrl/Cmd+Z redoes everywhere, and the Edit menu names the step, as in "Undo Fillet 2", "Undo Edit Extrude 1" or "Undo Delete Base".

The undo list is not stored in the project file, so it starts empty when a saved project is opened (assumed; the sources do not say). After a crash it comes back, because the log is replayed (R-APP-008).

There are no workspaces yet, so the shortcuts are proven in the one window there is. The tabs come with R-TYPE-005, and C6 needs its test there as well. Autosave comes with R-APP-007.

**Rationale.** Members experiment only when going back is certain (AP-1, SRC-16#p1).

**Verification.** GoogleTest runs 500 random changes back and forth. Qt Test checks the shortcuts and menu.

---

### R-APP-003 — C interface, version 0

**Requires:** R-APP-001

**Requirement.** The shell reaches the core only through plain C functions whose names begin with `hc_`. They create, open, save and close a document, execute a command, undo and redo, poll events and fetch a body's mesh. Commands and events are UTF-8 JSON that follow one published schema, and the interface reports the schema version. Every call that can fail returns a status, with the reason available separately. C++ exceptions never cross the interface. Null pointers, closed documents and text that is not JSON give an error instead of a crash. A mesh comes with positions, normals, triangles tagged with the face they belong to, and edge lines tagged with their edge.

`hc_save` writes the project as a `.hackcad` file (R-APP-004) and `hc_open` reads it, so a file opens in a later version. A message with a field the schema does not name is refused. A context stays after `hc_close`, and `hc_new` or `hc_open` gives it a document again; using it after `hc_destroy` is not detected.

The function list is version 0 and grows with each stage. The exact function names other than the `hc_` prefix are for the architecture element A-API-1 to fix.

**Rationale.** The same core later serves iPad and web shells (SRC-17#p7). Face and edge IDs on the mesh are what let the shell highlight and select without touching geometry.

**Verification.** A contract test in C, and a schema check of every command and event.

---

### R-APP-004 — The .hackcad file

**Requires:** R-APP-001

**Requirement.** A project is one zip file ending in `.hackcad`. It contains `manifest.json` (format version, app version, units, thumbnail reference), `document.json` (parameters, parts, features, sketches, assemblies, drawings), a `library/` folder with a copy of every library template used, and optionally a thumbnail and a shape cache. The project opens from these alone, so neither the library nor a network is needed. The cache is only a shortcut: if it is missing, damaged or old, shapes are rebuilt. A file that is not a zip, or lacks a readable manifest or document, is refused with a message naming the file and the missing part, and is left untouched. Files are shared between members, so entries that try to write outside the archive are rejected, and reading stops at 1 GB of unpacked JSON (limit assumed).

Entries are stored without compression: autosave is quicker, and no library for zip files is needed. Other programs compress when they pack a project again, so reading deflate is built in.

This HackCAD makes no thumbnail and no shape cache, and has no library parts, parameters or drawings yet. It keeps what it finds in `library/`, drops a cache when it saves, and leaves out of `document.json` what a project cannot have yet.

**Rationale.** The file stores intent; shapes are a disposable cache (SRC-15#p46). Library copies keep old projects stable when the library changes.

**Verification.** GoogleTest round trips and damaged files.

---

### R-APP-005 — Saving is stable, complete and safe

**Requires:** R-APP-004

**Requirement.** The same document always produces byte-identical JSON: fixed key order, one entry per feature, UTF-8, and line feeds. Numbers are written so that they read back as exactly the same value, always with a decimal point, whatever the system language. Fields and archive entries that this version does not know are kept and written back in place. Saving writes a temporary file beside the project and swaps it in only when complete. If saving fails because the disk is full, the file is locked or permission is missing, the existing file stays as it was and the reason is reported.

Known fields come in alphabetical order, and fields that are not known take their place among them. Numbers are read as 64-bit floating point, so an unknown whole number above 2^53 would lose digits.

The operating system may let a file be replaced that is write-protected itself, so HackCAD first asks whether it may write to the file.

**Rationale.** Projects live well in version control only if a small change makes a small difference (SRC-15#p48). Keeping unknown data protects files shared between members on different versions.

**Verification.** GoogleTest compares bytes, injects unknown fields and simulates failures.

---

### R-APP-006 — Old and newer files open

**Requires:** R-APP-005

**Requirement.** Each change of the file format comes with one small, tested function that turns version N into version N + 1. An older file is upgraded in memory by running these in order. Before the first save in the new format, the original is kept beside the project as, for example, `bracket.v3.hackcad`; an existing copy is never overwritten. A file from a newer HackCAD is reported as such, with the version that wrote it, and opens only after the member agrees. What this version does not understand is kept (R-APP-005), and the file keeps its higher format number when saved.

Keeping a copy and asking for confirmation are assumed; the sources require migrations and the preservation of unknown fields.

The app version stays with the format version, so that the message at the next opening still names the HackCAD that the file needs.

Version 0 is the first and the current one, so there are no migration functions yet; the order is tested with made-up later formats. The question to the member belongs to the start screen (SCR-SHELL-01.S6), which is not built. The C interface already answers `HC_NEWER_FILE`, and `hc_open_newer` opens the file.

**Rationale.** Members' files outlive app versions, and lab computers are not all updated on the same day.

**Verification.** GoogleTest with a stored sample file for every released format.

---

### R-APP-007 — Autosave

**Requires:** R-APP-005

**Requirement.** While a project has unsaved changes, a recovery copy is written every 60 seconds. It goes to the member's local application data folder, never to the project file. Writing happens in the background and holds up a change for at most 5 ms (assumed limit). The copy is deleted after a successful save or a normal close. The status bar shows the time of the last copy, or an amber warning with the reason if it could not be written.

That autosave uses a separate copy, rather than overwriting the project, is assumed. It lets a member try something and close without saving.

The app calls the core once a second, and the core decides whether a copy is due. A project that undo brought back to its saved state needs none. The journal of R-APP-008 is written to the same folder. The warning also appears when that cannot be written; the missing lines follow as soon as it is possible again.

**The journal line during a copy (#218).** On a Mac the system sometimes held the journal line of a change for 24 to 61 ms (9 of 120 first runs of TC-2 in an optimised build) while it freed the space of the copy before, deleted a second earlier. The developer decided on 2026-12-17 that the journal stays on the window's thread, since R-APP-008 must lose no change in a crash; the copy was to be written differently first, and the hitch accepted under C3 only if that did not help. Writing past the system's cache or in flushed pieces did not help; keeping the old copy did. So the copy before the newest is kept as a spare and the next copy is written over its space, still under another name, flushed and then renamed, so that a crash always finds a whole copy. From the third copy of a session on, no change was held more than 5 ms in 120 first runs (longest 3.3 ms more than the median). The first two copies of a session still make new files: when the second one was measured, 1 run in 60 had a change held 40.7 ms.

**Rationale.** Autosave must protect work without making decisions for the member or interrupting a drag (AP-1).

**Verification.** GoogleTest with a controllable clock; Qt Test for the status bar.

---

### R-APP-008 — Crash recovery by replay

**Requires:** R-APP-002, R-APP-007

**Requirement.** Every finished change, undo and redo is added to a journal before the app reports it as done. After a crash the project is rebuilt from the last recovery copy (or the saved file) plus the journal, including the undo list. A half-written last entry is ignored. If an entry cannot be replayed, recovery stops just before it and says how many changes were left out. At the first start after a crash, the app asks before anything else: "Restore", "Open last saved version" or "Decide later". Choosing the saved version opens it exactly as saved and deletes the recovery data; deciding later keeps it. A project that is simply open in another HackCAD window is not treated as crashed.

The journal is replayed from the saved file, or from the new project, because that brings back every undo step since. When the file is missing or is not the same any more, or the journal is damaged, the newest recovery copy is the start; the undo list then begins at that copy. In the first minute after a change there is no copy yet, so if the file disappears in that time too, there is nothing to rebuild from.

"Handed to the operating system" protects against a crash of HackCAD, not against a power cut: after one, the last changes may be missing, but those up to the last recovery copy are on the disk.

**Rationale.** Autosave alone can lose up to a minute. The journal closes that gap (SRC-15#p57).

**Verification.** A GoogleTest harness that kills a child process, and a Qt Test of the dialog.

---

### R-APP-009 — Project units and how values are shown

**Requires:** R-APP-001

**Requirement.** Each project shows lengths in millimetres, inch fractions or decimal inches. This is only a way of showing them: changing it never changes a stored length. Fractions are rounded to the nearest 1/32 and reduced (`1 3/8`). Decimal inches have 3 places. Millimetres have at most 2 places, or 3 in machining projects, without trailing zeros (the 2 is assumed). When the shown text is not exact, the value is marked as rounded, and the rounded text is never saved. A difference below a millionth of a micrometre does not count as rounding, because that is only how computers store numbers. Resting the pointer on a length shows it in the other system; when the millimetre text itself is rounded, the exact millimetres are shown there too. The mark for a rounded value is `≈`. The unit can be changed from the status bar and undone.

**Rationale.** Woodworkers read fractions, printers read millimetres, and a project often mixes both (AP-3). Rounding on screen must never creep into the part.

**Verification.** GoogleTest on formatting; Qt Test on the status bar and hover.

---

### R-APP-010 — Type a length in any unit

**Requires:** R-APP-009

**Requirement.** Any length field accepts a value in any unit: `25mm`, `2.5 cm`, `0.75"`, `1 3/8in`, `1'`. Letter case and the space before the unit do not matter. Without a unit, the project's unit applies. `3/8`, `1 3/8` and `1-3/8` are fractions and mixed numbers. With spaces around the minus sign, `1 - 3/8` is a subtraction and belongs to expressions (F-PRM-1). That distinction is assumed, because the sources show `1-3/8` as a size and also allow formulas. A decimal comma is accepted, but text using both signs is refused. Conversion is exact (1 in = 25.4 mm) and the result is not rounded. Unreadable text is refused with a reason that quotes the problem, and the old value stays.

This requirement covers single values. Formulas and parameter names belong to the parameter engine.

**Rationale.** Datasheets are in millimetres and lumber is in inches. Members should type what they read.

**Verification.** GoogleTest with a table of inputs.

---

### R-APP-011 — Save, close and the status bar

**Requires:** R-APP-005, R-APP-009

**Requirement.** The status bar always shows whether the project is saved and which units and precision it uses. It sums up the selection, such as "1 face · 1,600 mm²". It also has room for one message from the active workspace and shows how long the last rebuild took, for 5 seconds (assumed). Ctrl/Cmd+S saves; a new project asks for a place once and suggests its name. Closing with unsaved changes asks "Save changes to ‹name›?" with Save, Don't save and Cancel. Cancel, or a failed save, keeps the project open. A read-only or locked file offers "Save as…".

The same question comes before another project is created or opened. If that project cannot be opened, the old one stays open with its changes, even after "Don't save". A failed save says why and offers another place. When the app adds the ending `.hackcad` to a typed name and a file of that name is there already, it asks for the place again instead of replacing that file.

Undoing back to the saved state counts as saved, so the app does not ask needlessly.

**The summary counts solids (#252).** A sketch selected outside sketch mode is not a body: the summary counts it as nothing, so a sketch alone leaves it blank, as an empty selection does.

**Rationale.** Members should never wonder whether their work is safe.

**Verification.** Qt Test on the real window.

---

### R-APP-012 — Build a problem report

**Requirement.** A report is built by a function with no side effects from a title, the tester's notes, the app's version and build, the operating system, the graphics card and driver, and the active workspace. The notes come first, unchanged, then a "System" section with one line per detail. A detail that cannot be found is written as "unknown". An empty title is refused, and titles stop at 256 characters, which is GitHub's limit. The report never contains the project's name, a file path, the member's name or the token. Text such as `@sam` is altered so that it notifies nobody on GitHub (assumed, as a courtesy and a safeguard).

**Rationale.** A pure function is easy to test, and it lets the preview show exactly what will be posted.

**Verification.** GoogleTest with fixed input and expected text.

---

### R-APP-013 — Send the report to GitHub

**Requires:** R-APP-012

**Requirement.** Reports go through one interface, so that a relay server can later replace GitHub without changing the form. The GitHub sink creates one issue labelled `tester-report` in the configured repository, `hackpgh/HackCAD-prototype` by default, and returns its number and address. If the label does not exist it is created; if that fails, the issue is still created. Only HTTPS with certificate checks is used, and a send is given up after 15 seconds (assumed). Failures are told apart: no connection, token refused, repository not found, wait until a given time, or server error. A failed send is never repeated automatically, because that could create two issues. Sending does not block the app and can be cancelled.

**Rationale.** Per-tester tokens are a temporary solution (SRC-17#p8); the interface keeps the change small.

**Verification.** GoogleTest or Qt Test against a fake HTTP server on the local machine. The test build accepts its certificate; nothing is ever sent to GitHub from a test.

---

### R-APP-014 — Tester token and the report form

**Requires:** R-APP-013

**Requirement.** The tester's token is kept only in the system's credential store: Keychain, Credential Manager or the Secret Service. It never appears in a settings file, log, journal, report or message. If the computer has no credential store, the token is not stored and reports stay off. Help ▸ "Report a problem" is in the menu only while a token is stored, and appears or disappears without a restart. A new token is checked against the repository first and stored only if it works. If GitHub cannot be reached, it is stored unchecked only when the tester confirms. The form shows the complete report, the repository and the label, updated with each keystroke. The title and notes survive a failed send, a cancel and closing the form. The repository is entered as `owner/name`.

**Rationale.** Lab computers are shared, so a token in a file would be open to everyone (SRC-17#p8).

**Verification.** Qt Test with a fake credential store and server, and one manual check per system.

---

### R-APP-015 — Recent projects and starter templates

**Requires:** R-TYPE-003

**Requirement.** The start screen and File ▸ Open recent list the member's last 10 projects (number assumed), newest first, with thumbnail, name, folder and date. A missing file is marked "File not found" and can be located or removed. The start screen never waits for a slow or disconnected network drive. The list belongs to the member, and each file appears once. Starter templates (box, enclosure and bracket, plus those of the project type, such as a bookshelf) open as new, unsaved projects, so the template itself never changes. A `.hackcad` file can be opened by dropping it on the start screen or by double-clicking it.

The gallery of published sample projects beside these belongs to F-LIB-3.

**Rationale.** Most sessions continue earlier work, and a template is a friendlier start than an empty window (SRC-15#p38).

**Verification.** Qt Test on the start screen.

---

### R-APP-016 — Hint bar and first actions

**Requires:** R-TYPE-004

**Requirement.** The hint bar always shows one sentence on what to do next, with the shortcut: "Click a face to sketch on it · S". It depends on the active tool, how far the member has got and what is selected, and it moves on within 0.1 seconds of the action being done. Every tool state and every workspace has a hint. A tool started without a selection asks for it here rather than opening an empty dialog. Empty panels say what they are for and what to do first, such as "No parts yet · Drag stock from the library". Every recommended value has a one-line reason under it. A tool may place up to three choices in the bar, such as "Select the matching one too?" (three is assumed).

Shortening and hiding hints as a member learns is R-TYPE-014.

**Rationale.** New members leave when they do not know the next step (AP-2).

**Verification.** A completeness test over the tool register, and Qt Test of the bar.

---

### R-APP-017 — Error coach

**Requires:** R-APP-016

**Requirement.** When a feature cannot be built, the error coach says what failed, why, with the measured sizes, and offers two ways on. For example: "Fillet too large for this edge. The edge is 3 mm long and the radius is 2 mm. Try 1.5 mm · Edit fillet". If a size is the problem, the first button carries the largest value that works. That value is found by actually trying it and is rounded down to a tidy 0.5 mm or 1/32 in (rounding assumed). If none is found within 1 second, another helpful action is offered, such as a chamfer. The coach never blocks the window, and the rest of the model stays usable. A fix is one step that can be undone. When several features fail, the first is explained and the later ones are counted. Unknown failures get a general explanation with Edit and Suppress, and the technical text is under Details.

**Rationale.** A refused operation without a reason is why members gave up on other programs (SRC-15#p38). A suggested value that fails too would be worse than none.

**Verification.** GoogleTest on real failing models; Qt Test of the card.

---

### R-APP-018 — Installers for each system

**Requirement.** Every release from the beta on has signed packages: an installer for Windows 10/11 (x64 and arm64), also listed in winget; one universal, signed and notarised app for macOS 13 or later; and an AppImage, a Flatpak and a .deb for Linux (x64 and arm64). On Windows a member can install it for themselves without administrator rights, or an administrator for everyone (assumed). The packages contain everything, so no network is needed. They make `.hackcad` files open with a double-click. LGPL libraries are separate files that can be replaced, and Help ▸ About shows their licences and where to get the source. Updating or removing the app keeps projects, settings and recovery data. Checksums are published for every file.

Releases 0.1 to 0.3 are unsigned test builds and are not covered here.

**Rationale.** A security warning at the first start drives new members away, and lab administrators will not bypass one.

**Verification.** CI inspects the packages; a person installs them on clean machines.

---

### R-APP-019 — Library and update packages are verified

**Requirement.** A library or update package is installed only if its signature is valid for a key built into the app or added by the space's admin. An unsigned or changed package, or one with an unknown key, is refused with the reason, and what is installed stays as it was. Templates may hold data only. A package that contains a script, an executable or a link that leads outside it is refused. Installation is all or nothing. An older package than the installed one needs the admin's confirmation (assumed, to prevent an accidental downgrade).

This applies to packages. Templates that members publish to the space library are files on a shared drive and belong to F-LIB-3.

**Rationale.** Packages pass through shared drives and USB sticks in a makerspace, so their origin must be checked by the app itself (SRC-15#p58).

**Verification.** GoogleTest with test keys.

---

### R-APP-020 — Works offline and sends nothing unasked

**Requirement.** HackCAD works fully without a network and without an account. Only two things use the network, and only when the member asks: sending a problem report, and checking for updates. The update check is off until turned on, and sends only the app version and the kind of system. HackCAD collects no usage data. Links, such as a datasheet, open in the system's browser when clicked. No other part of the app opens a connection.

The sources allow telemetry if a member opts in. None is planned, so none is built. The update check is assumed from "update packages are signed".

**Rationale.** Lab computers may be offline, and the project promises no account and no tracking (SRC-15#p1, SRC-15#p57).

**Verification.** A symbol check on the libraries, and tutorial scripts run in a sandbox without a network.

---

### R-APP-021 — Tutorial engine

**Requires:** R-APP-016

**Requirement.** A tutorial is a data file. Each step has its text, a reason, the control to point at, and a condition on the model that decides when it is done. A step is ticked when the condition holds, no matter which way the member got there, and unticked if an undo makes it false. Each step has short actions, one at a time, and the control of the action is ringed in the real window, with an arrow beside it; a hidden panel or tab is opened first. No tool is locked. If the member has done something that prevents the step, the app offers to undo to the last finished step. "Skip step" does the step for them. A tutorial that is left can be continued at the same step, as long as its project file is there; otherwise it begins anew. A faulty tutorial file is refused with the number of the faulty step.

**Rationale.** Checking the model, not the clicks, means the member has really done it (AC4) and can explore on the way.

**Verification.** GoogleTest on the engine; Qt Test that plays a tutorial.

---

### R-APP-022 — A 10-minute tutorial for each project type

**Requires:** R-APP-021

**Requirement.** Four tutorials ship with the app: a phone stand (3D print), a shelf (woodworking), an ESP32 case (electronics) and a drilled bracket (machining). Each has at most 12 steps (assumed, so that it fits in 10 minutes). Each includes a sketch, a push-pull and a change to an existing value, because these are the core of every later project. Each ends with the output that craft needs: a print file for the stand and the case, a printed plan for the shelf, and a PDF drawing for the bracket. They use only tools that exist: the case has no lid and no board in it, the shelf is two boards without a joint, and the two shop projects are in inches. All parts they use are included, so they run offline. A first-time member should finish one within 10 minutes.

**Rationale.** The success target is that 80 % of new members finish their first own part within 15 minutes after this tutorial (SRC-15#p3).

**Verification.** CI plays them; a moderated session at HackPGH measures the time.

---

### R-APP-023 — Hints for eccentric spacers and belt tension

**Requires:** R-APP-016

**Requirement.** Two hints explain things that cannot be seen in a model. With V-wheels, a short animation shows an eccentric spacer being turned until the wheel touches the rail. With an idler's tension slot, a note says how to tension the belt and links to the twang test: pluck the belt and listen. If the system asks for reduced motion, two still pictures replace the animation. Both are included in the app and work offline. They follow the same fading rules as other hints.

Both are Could items (UF-21, UF-22) and the first to be cut if time is short.

**As built (#140).** The spacer is that of the eccentric V-wheel kit in the library; the picture is drawn by the app and shows more offset than a real one. The note on the belt appears for an idler end made by mirroring a motor mount: when it was just made, when its step is selected, and when its slot or a face that the slot goes through is clicked. Its button "Twang test" opens the topic beside the work; the topic is also found in the search of commands. The topic gives no frequency, as the right note depends on the belt and its length. Its advice on the low note and on pinching the belt is that of Prusa Research, and the plucking and the warning about a tight belt that of the Voron project (both read on 2027-01-01). No maker's page on turning the spacer was found; what the hint says about it is common practice.

**Rationale.** The camera slider review found that members did not know why one side of the wheels has odd spacers, or how tight a belt should be.

**Verification.** Qt Test with the slider's parts.

---

### R-APP-024 — Speed on the hardware floor

**Requires:** R-VIEW-001

**Requirement.** The hardware floor is a typical five-year-old lab PC: 8 GB of memory and integrated graphics with Direct3D 12, Metal or Vulkan. On it, an empty project appears within 3 seconds of starting, and a model of 500,000 triangles turns at 60 frames per second in a full-HD window. Larger models use coarser meshes for parts that look small, distant ones above all, while the view moves, and stay at 30 frames per second or more at 2 million triangles. Full detail returns within half a second after the view stops. The flying toaster project stays below 1.5 GB of memory.

The 30 frames, half second and 1.5 GB are assumed. The sources give the 3 seconds, the 60 frames and the need for coarser meshes beyond 500,000 triangles.

**Rationale.** The lab computers decide whether members use the app at all.

**Verification.** A benchmark that runs in CI for trends, and by hand on the reference lab PC for the limits.

---

### R-APP-025 — Everything from the keyboard, announced to screen readers

**Requires:** R-TYPE-004, R-VIEW-003

**Requirement.** Every command can be used from the keyboard through a shortcut, a menu or command search. The focus moves from toolbar to tree, viewport, properties and timeline, and a ring shows where it is. In the viewport the arrow keys step through the faces and edges of a body, and Enter selects. Single-letter shortcuts never act while the member is typing. Every panel, control and field has a name for screen readers, with the unit for values. The app announces what has been stepped to ("Top face of Extrude 1") and what a tool did ("Extrude 2 added, 12 mm"). The key map is the one in the design, and the build fails if two commands share a key in the same context.

**Rationale.** Full keyboard use is a requirement for some members and a speed gain for all (SRC-15#p58).

**Verification.** Qt Test that uses only key events and reads the accessibility tree, and a manual pass with real screen readers.

**As built (#142).** The keys of the tools are one list, the words of the tools, and `key_map_test` refuses a list in which two tools share a key, naming both (C7); it runs with the tests, not while compiling. A letter typed into a text or value field is text and starts no tool, because a field takes a printable key before any shortcut (C4). Every screen registered for the screen pictures is opened with the marked language of R-APP-027, and every visible control must have a name a screen reader says (`screen_words_test`, C5); a value field says its unit as part of its value, which that check does not read. Not built yet: stepping through faces and edges with the arrow keys and the announcements (C3, C6; TC-1 and the announcement part of TC-3), and the manual pass with screen readers (TC-M1).

---

### R-APP-026 — Scale, themes, contrast and motion

**Requires:** R-TYPE-004

**Requirement.** The interface scales from 100 to 200 % in steps of 25 % (steps assumed), in addition to the system's scaling and without a restart. At 200 % in the smallest window, 1280 × 800, everything can still be reached and no text is cut off. The themes are light, dark, high contrast and "System", and the 3D view follows them. Text has a contrast of at least 4.5:1 and outlines in the view at least 3:1. Every colour state also has a shape, line style or icon: dashes for previews, a triangle for errors, open dots for free sketch lines. If the system asks for reduced motion, the camera jumps rather than turns, and playback goes in steps. Buttons are at least 24 × 24 px.

**Boxes and fields.** An empty box or field is nothing but its edge (#352). In the light and the dark theme the line has the colour of quiet text, with the focus it is twice as thick and blue; in high contrast it is white, with the focus yellow. In a selected row the line has the colour of normal text; in high contrast the black box on the yellow row is what stands out. Greyed-out boxes and fields are fainter, in high contrast dotted, and are not held to 3:1. Buttons, tabs, frames of groups and sliders keep the faint lines of the style in light and dark: their words, their shade or their handle show them.

**Wide letters.** C2 is met with the letters as they are and, for the top row, with letters up to three times as wide (TC-5): the workspace tabs show their whole names while the window has room and shorten them when it has not, and the search becomes an icon. With letters twice as wide the conflict card (DLG-SKETCH-03), the parameters panel (SCR-PARAM-01) and the start screen (SCR-SHELL-01) keep all their text at every scale from 100 to 200 % (#219): their sentences go on in a second line, and the tabs of the panel take a row of their own above the search instead of scrolling. With such letters the hint bar of the sketch (SCR-SKETCH-01) and the label of the left side of the split panel (SCR-MODEL-03, at 175 %) still lose text; the conflict card is checked on its own until the hint bar fits.

**Rationale.** Colour-blind members and people with low vision must be able to read the same screen (SRC-16#p8).

**Verification.** Automated layout and contrast checks, and app-to-app screenshots per theme.

---

### R-APP-027 — All wording can be translated

**Requires:** R-TYPE-004

**Requirement.** Every text a member sees comes from a translation catalogue whose source is English. The core sends message IDs with values, such as "fillet too large" with the radius and edge length, and the shell forms the sentence. Texts without a translation show in English. Community translations are files that can be added without building the app again. Plurals and word order are handled. The language never changes project data: parameter names, stored feature names and numbers in files stay as they are.

**Rationale.** English ships first, and translations come from the community (SRC-15#p58). That works only if no sentence is fixed in the code.

**Verification.** A generated test language, and a scan of the source.

**As built (#142).** A catalogue is a Qt Linguist file, `hackcad_<code>.ts`, in the folder `translations` beside HackCAD or in the member's profile folder; the app reads it itself at start, so a community file needs no compiler and no new build (C4), and an entry that is missing or unfinished shows in English (C3). Plurals follow the rules of the language for the languages the app knows rules for, and placeholders are numbered, so a translation can change their order (C5). The English source for translators is `translations/hackcad_en.ts`, written by the build target `hackcad_translations` where Qt's Linguist tools are installed; it holds the texts of the shell. The core's register of messages (C2) begins with "bodies exported", which the export sends as an ID with `count`; the core's other answers are still English sentences, which the shell passes through the context CoreWords, as it does the names of project types, tool sets, tools, shelves and templates that come from the core's data. Those are translatable but not in the English source yet, so a translator adds them by hand. Words the member typed, the names of things in the project and of languages are never translated (C6).

---

### R-APP-028 — Rename a part, a sketch or a step in place

**Requires:** R-APP-002, R-SKT-038

**Requirement.** A double-click on a name in the model tree or the Sketches tab renames it in place, as F2 and Rename in the row's menu do; Enter keeps it, Esc keeps the old one. An empty or taken name is refused with its reason under the field. One undo takes a rename back, and the name changes everywhere at once. A sketch opens from the lists with Enter or Edit sketch; the history bar and the sketch drawn in the 3D view still open it on a double-click.

**Rationale.** Testers expected a double-click on the name to rename it, as in a file browser, and could not tell their sketches apart (SRC-41). The core already had rename_part and rename_feature; only the history bar used them. Names are compared without letter case, so "Lid" and "lid" do not stand side by side in a list; parts and steps have separate name spaces because a step's name is used inside its part's history and a part's name in parameters and exports.

**Verification.** Qt Test on the model tree and the Sketches tab with simulated double-clicks and keys, reading the names in each place.

**As built (#269).** The shell compares the field with the old name and sends no command when they are the same, so no empty undo step is made; the commands themselves still accept the same name. The Name field of R-APP-029 named in C8 is built by #264 and renames with the same command and reasons.

---

### R-APP-029 — A Name field in Properties

**Requires:** R-APP-028

**Requirement.** The Properties panel shows a Name field for the one selected part, sketch or step, and the open sketch's panel has it above its constraints. Editing it renames with the rules of R-APP-028.

**Rationale.** Testers looked for the name in the sketch's properties beside its rules (SRC-41). Leaving the field keeps a valid name, as other fields of the panel do, so a name is not lost by clicking into the view.

**Verification.** Qt Test on the panel with the model tree beside it.

**As built (#264).** A part counts as selected (C1) when its row alone is chosen in the model tree; a click on a body in the view or on a step row selects that step, so the field then names the step. While a tool is on, the panel shows the tool's fields and no Name field. The field stands above the panel's heading, which still names the selection, and above the Corners panel of an open sketch. When a refused or empty name is left, the old name comes back and the reason stays under the field until something is typed.

---

### R-APP-030 — Open the last autosave of a damaged file

**Requires:** R-APP-007, R-APP-008

**Requirement.** When a project file is damaged, HackCAD says so and why. If it still has an automatic copy of that project, it offers "Open last autosave" with the copy's date and time. The copy opens as a project without a file name, so saving asks for a place and never writes over the damaged file by itself. The automatic copy is kept until then.

HackCAD deletes the automatic copy after a normal save or close (R-APP-007 C4). So the offer is there when HackCAD or the computer stopped in the middle of work, and not for a file that was damaged long after it was closed.

**Rationale.** The start screen was designed with this choice, but no requirement had it (SRC-45). A disk or network drive that fails while saving is just the moment at which the copy is still there.

**Verification.** Qt Test with prepared files.

---

### R-APP-901 — One build description with pinned libraries

**Requirement.** One set of CMake files builds HackCAD on macOS, Linux and Windows. Libraries come from a vcpkg manifest with one pinned baseline. Three presets exist from the start: `mac-arm64`, `linux-x64` and `win-x64`; each uses the Ninja generator and a vcpkg triplet that builds shared libraries (`arm64-osx-dynamic`, `x64-linux-dynamic`, `x64-windows`). The build makes a core library, `hackcad_core`, that knows nothing of Qt, and the app `HackCAD` that links it. Anything that needs Qt sits behind the option `HACKCAD_BUILD_SHELL` (on by default), so the core can be built on its own. The project template's plain commands keep working: if `VCPKG_ROOT` is set, the build uses vcpkg by itself; if not, it uses the libraries installed on the machine; and if one is missing or too old, it stops and says which, and which preset to use instead.

Qt is the exception to the pinned versions: building it takes long and many developers have it already, so a Qt that CMake can find is used, and vcpkg builds the pinned one only when there is none. In the manifest, Qt is in the feature `shell` and GoogleTest in the feature `tests`. The choice is kept per build folder, so building again from a terminal without `VCPKG_ROOT` does not switch libraries halfway.

**Rationale.** Every machine then builds the same library versions, and the split between core and shell is enforced by the build rather than by habit (SRC-17#p7). The dynamic triplets matter because vcpkg links statically by default on macOS and Linux, which would break the LGPL rule in ADR-5. The generator, option and triplet names are assumed; the sources only fix the presets, the manifest and the split. The oldest versions accepted are assumed too: the major version that is pinned, and for Qt the long-term version before it.

**Verification.** CI configures and builds each preset from a clean checkout, builds the core without Qt, and checks that the core library has no Qt symbol in it. A run with a library missing shows the message.

---

### R-APP-902 — Core tests run with GoogleTest

**Requires:** R-APP-901

**Requirement.** Tests of the core are written with GoogleTest and need neither Qt nor a display. The one test from the project template, which checks that the core's title is "HackCAD", moves from Qt Test to GoogleTest. Tests of the app itself use Qt Test. All of them run with `ctest --test-dir build`, and labels tell them apart: `core` and `shell` here, `build` for checks of the build itself, and later `acceptance` for tutorial steps. Checks done by hand and benchmarks are not part of that command.

**Rationale.** The same core tests must also run on iPadOS and WebAssembly, where Qt is absent (SRC-17#p8). One command for everything is what developers, CI and the issue queue already use.

**Verification.** The tests are listed and run by label, a deliberately wrong expectation makes the command fail, and the core test program starts on a machine without a display.

---

### R-APP-903 — Libraries are evaluated, recorded and licence-checked

**Requires:** R-APP-901

**Requirement.** No library enters the build without a written evaluation. A file in the code repository, `docs/dependencies.md`, has one entry per library: what it is for and how hard that is to write ourselves, how stable and well kept it is, what it pulls in, how much of it we use, its licence, and the pinned version. The first entries are Qt 6, Open CASCADE, Eigen and GoogleTest. A check compares the file with the vcpkg manifest and fails when a library is missing or its licence is not allowed. Allowed licences are MIT, BSD, Boost, Apache-2.0, zlib and MPL-2.0; LGPL is allowed when the library is shared. GPL is never allowed. The check reads the licence as the identifier in backticks at the start of the field. It covers the libraries named in the manifest; what those pull in is written by hand in the entry.

**Rationale.** One developer must be able to update, audit and rebuild everything (SRC-17#p2), and one GPL library would close the App Store to the later iPad apps (SRC-17#p9). The file name and the exact list of licences are assumed from the licences the sources accept.

**Verification.** The check passes on the repository, and fails on copies of it with an unrecorded library, a GPL library, and an LGPL library built statically.

---

### R-APP-904 — Every push builds and tests on three systems

**Requires:** R-APP-901, R-APP-902

**Requirement.** A GitHub Actions workflow builds HackCAD and runs its tests on macOS, Linux and Windows for every push to any branch and for every pull request. Each system uses its preset, and the presets for Linux and Windows choose Clang; on macOS the system's compiler is Clang already. The libraries themselves are built by vcpkg with the usual compiler of the system, which fits. Compiler warnings from Clang count as errors in our own code but not in libraries. Built libraries are cached by manifest and system, so a run that changes no library does not rebuild them. One system failing does not stop the others. Test results and logs can be downloaded from the run.

The cache key ends with the number of the run, because GitHub never changes a stored cache: a run that built a library stores a new cache, and the next run takes the newest one for its preset, baseline and manifest, or failing that for its preset and baseline. vcpkg then checks for each library whether the stored build still fits. This also keeps what was built before a run failed.

**Rationale.** Development happens on macOS and Linux while most makerspace machines run Windows, so Windows problems must be found by CI, not in the shop (SRC-17#p7-8). Building on each system avoids cross-compiling. Hosted runners are free for a public repository.

**Verification.** Tests read the workflow file and try the warning options on every system; trial pushes show the three jobs, a failing test on one system and a cache hit.

---

### R-APP-905 — Memory checks, coverage and comment reports

**Requires:** R-APP-904

**Requirement.** One more CI job, on Linux, runs the core tests with the address and undefined-behaviour sanitizers; any finding fails the job. CI also writes two reports: line coverage of the core, shown next to the target of 85%, and the list of files, classes and functions that have no Doxygen comment. The reports are for reading. A low number does not fail a build.

**Rationale.** The core is C++, and memory errors are its main language risk (SRC-17#p4, SRC-17#p10). The V1 plan made 85% coverage and comments part of the definition of done (SRC-29#p1); the confirmed plan keeps them as reports and leaves turning them into gates to the developer (plan section 5).

**Verification.** A trial branch with a read past the end of an array fails the sanitizer job. A trial branch with uncovered, uncommented code stays green and both reports show it.

---

### R-APP-906 — Tutorial steps run as scripts in the real window

**Requires:** R-APP-902, R-APP-916

**Requirement.** Each tutorial step becomes one Qt Test script. It finds controls by their object name, clicks, drags and types as a person would, waits until the model has finished rebuilding, and then checks the result by asking the core with `hc_query` (R-APP-916), which must exist before the scripts can read a result. Steps of one tutorial build on each other: the script for step 5 first replays steps 1 to 4, or opens the project those steps saved. Scripts are named after tutorial and step, such as `acceptance.S7.01`, and can be run one by one or all together.

The first scripts cover step 1 of three tutorials: the bins (S7: a 3D print project `bit-bins` with no tool sets), the camera slider (S2: `cam-slider`, 3D print, with Motion and Electronics) and the flying toaster (S8: `flying-toaster`, 3D print, with Motion and Electronics, millimetres).

**Rationale.** The nine tutorials are the acceptance tests of the whole plan (SRC-29#p1). Acting through the window and checking through the core finds both kinds of fault: a button that does nothing, and a model that is wrong. The test names and the 30-second limit are assumed.

**Verification.** The three scripts pass on all three systems. Broken versions of the app make them fail with a message that names the step and the control.

---

### R-APP-907 — Window pictures are compared with accepted baselines

**Requires:** R-APP-906

**Requirement.** After each scripted step the harness saves a picture of the window, with the 3D view included. The window is always 1440 × 900 at a scale of 1, in the light theme, with animations off and a text cursor that does not blink. If the step has an accepted baseline for that operating system, the two are compared: a pixel counts as different when any colour channel differs by more than 8 of 255, and the step fails when more than 0.1% of pixels differ, or more than 64 pixels of one 32 × 32 square, so that one moved button is not lost in a large window. The run then keeps the new picture, the baseline and a picture of the differences.

If there is no baseline yet, the step does not fail for that reason; it is listed as "not accepted" and its picture is kept. Beside each baseline the accept command keeps how it was taken: the Qt version, what drew the 3D view and the font. A step taken another way is listed as "not comparable" and does not fail either, because a new Qt, another graphics driver on GitHub's computers or another default font changes many pixels without anything being wrong. A person accepts a picture with one command, `python3 tools/baselines.py accept S7.01 --os linux --from <folder>`, which copies it into the repository, where the change is seen in review. Nothing accepts pictures automatically, and the tutorial pictures are never used.

**Rationale.** The app's own earlier look is the only fair thing to compare with; the tutorial pictures are drawings (plan section 0). Baselines are kept per system because fonts and graphics drivers differ. Accepting from a downloaded CI folder lets a Mac user accept the Windows picture. A plain Qt window grab misses a 3D view drawn on its own surface, so the view is read back from the renderer and placed in the picture. Size, tolerance, file names and the command are assumed. The square was added as built (#10): a flat toolbar button moved by 10 pixels changes about 200 pixels, well under 0.1% of the window.

**Verification.** Small changes inside the tolerance pass and larger ones fail, with all three pictures kept; a run of the same build passes again. Missing baselines are listed, and so are baselines taken another way. Only the accept command changes a baseline.

---

### R-APP-908 — The core also builds for iPadOS and WebAssembly

**Requires:** R-APP-904

**Requirement.** CI builds the core, without the Qt app, for two targets that HackCAD will need after 1.0. For Apple devices it packs `HackCADCore.xcframework` with macOS, iPadOS and simulator versions, and runs the core tests in an iPad simulator. For the web it builds with Emscripten and runs the core tests under Node. Both are smoke builds: they show at once when a change would shut these targets out. They are not part of a stage's exit, so a failure is shown as a warning and does not turn the push red.

**Rationale.** Small iPad apps and a web version will use the same core (SRC-17#p2). Building them on every change is cheap insurance that they "never rot" (SRC-17#p11). On iPadOS the libraries are linked statically, which the review accepts because HackCAD's source is public (SRC-17#p6). The review's open point, the size of Open CASCADE as WebAssembly, is measured here.

**Verification.** CI produces both builds and runs the tests on both; a small Swift program calls the C interface from the framework.

**As built** (#158). Under Node the `wasm` build cannot start a second program, so three tests, `session.a_second_window_is_not_a_crash`, `session.killed_at_a_random_moment` and `files.a_killed_save_harms_nothing`, are skipped there and named in the summary; C3 is met for the others. Whether C3 may except them is not decided. Two tests fail under Node on a Mac only, since macOS answers the deletion of a folder differently from Linux; GitHub has not run the job yet. The requirement stays partial.

- TC-4 (Python): The summary names what failed or was skipped.

---

### R-APP-909 — Speed is measured on every change

**Requires:** R-APP-904

**Requirement.** Three benchmark programs measure what people feel: a drag step of a sketch of 200 entities (budget 16 ms), the preview of an extrude on a body of 200 faces (100 ms), and rebuilding a part with 50 steps (1 s). CI runs them on every push, for the new version and for the version it is compared with, one after the other on the same machine. The build fails when a result is over its budget or more than 10% slower than before. The results are kept and shown as a table on the page of the run.

**Rationale.** These budgets are what makes dragging feel live (SRC-15#p57), and small losses add up unless someone counts them. Hosted CI machines differ from run to run, so comparing two versions on the same machine is fairer than comparing with a stored number. A budget is set for a recent Mac; GitHub's machines are two to three times slower, so each budget is multiplied by how much longer a fixed piece of work takes there than on that Mac. Each value is a median of many runs (300 drag steps, 100 previews, 10 rebuilds), and a failure must show in a second run of both versions, since a shared machine is sometimes slow for a moment. Those rules are assumed; the budgets and the 10% come from the sources. The budgets on the slowest supported computer are checked separately before 1.0.

**Verification.** The comparison is tested with made-up results, and a trial version with an added delay fails.

---

### R-APP-910 — Early releases are unsigned builds with an install note

**Requires:** R-APP-904

**Requirement.** Pushing a tag such as `v0.1.0` makes CI build, test and package HackCAD for macOS, Linux and Windows, and attach the three packages to a GitHub pre-release. A package is a folder in an archive that runs without installing anything else: it holds the app, its libraries as separate files, the built-in library and profiles, all licence texts, and `INSTALL.txt`. The note says how to start the app on that system although it is not signed: on macOS through System Settings ▸ Privacy & Security ▸ Open Anyway, on Windows through More info ▸ Run anyway, and on Linux by unpacking and running it. The same workflow serves 0.2 and 0.3. Signed installers come with 1.0.

**Rationale.** Testers at HackPGH should get a release after stage S5 without waiting for certificates (plan section 0). "Unsigned" means without a developer identity; Apple Silicon refuses to run code with no signature at all, so the macOS build carries a local, ad-hoc one. The licence texts and separate libraries meet the LGPL duties in ADR-5.

**Verification.** A trial tag produces the pre-release, the packages start on clean machines, and a tester follows each note by hand.

**One command.** `tools/package.py` is the whole of packaging (`version`, `make`, `check`, `sums`); the workflow only calls it, so a package can be made and checked on any computer the same way (C10). `SHA256SUMS` is written as `sha256sum` writes it, so `sha256sum -c` checks the archives.

---

### R-APP-911 — Fast start on the slowest supported computer

**Requires:** R-APP-909

**Requirement.** On the hardware floor, a PC with 8 GB of memory and an integrated graphics chip such as a typical five-year-old lab machine, HackCAD shows an empty document that answers to the mouse in under 3 seconds. The time runs from starting the program to the first drawn frame of the empty Model workspace, and it is the median of five starts after the computer has been restarted and has settled. The app can measure itself: `HackCAD --measure-startup` opens an empty document of the first type on the start screen (woodworking), prints the time of each phase since the process started and closes; it uses a settings file and a recovery folder of its own, so that it never touches the member's. The three speed budgets that CI watches must also hold on this machine.

**Rationale.** Shop PCs are shared and often old; a slow start is the first thing a new member sees (SRC-15#p57). CI machines are faster than the floor, so this must be measured on a real one. The measuring option, the median of five and the wait after restart are assumed.

**Verification.** A tester runs the measurements on the shop's floor machine and keeps the output with the release. An automatic test checks that the option works and reports every phase.

---

### R-APP-912 — Smooth view with large models

**Requires:** R-APP-909

**Requirement.** Turning, moving and zooming a model of 500,000 triangles runs at 60 frames per second on the hardware floor. For larger models the renderer swaps parts that look small on screen for lighter versions, so that it never draws more than 500,000 triangles while the view is moving. When the view stops, the full detail comes back within half a second. A light version keeps the outline: no edge moves by more than one pixel on screen. Only when the lightest such versions still come to more than 500,000 triangles do the parts smallest on screen get lighter versions than that, so that the limit holds.

**Rationale.** A view that stutters makes every tool feel broken, and large assemblies are a Must (SRC-15#p57, SRC-15#p62). The sources give the frame rate, the 500,000 triangles and lighter meshes beyond that. The half second, the one-pixel limit and the way of measuring are assumed.

**Verification.** A scripted camera move measures frame times on the floor machine. Automatic tests count drawn triangles and check that detail returns.

---

### R-APP-913 — All nine tutorials pass from start to end

**Requires:** R-APP-906, R-APP-907

**Requirement.** Before 1.0, every step of all nine tutorials has a script, and each tutorial runs in one go from the start screen to its last step on macOS, Linux and Windows. That is 175 numbered steps: S1 mill stand 18, S2 camera slider 23, S3 router table 23, S4 cast frame 18, S5 coffee table 18, S6 handheld 23, S7 bins 16, S8 flying toaster 24, S9 night light 12; and the extra KiCad step 2b of S6. Earlier stages used simple stand-in shapes where a library part did not exist yet; the full runs use the real library parts. Things a script cannot do, such as printing, milling and soldering, are checked by the files the app makes.

Where the finished app differs from a tutorial on purpose, the script follows the app, and the difference is recorded in the requirement or design item it belongs to.

**Rationale.** "All nine tutorials end to end on three systems" is the gate for release 1.0 (SRC-29#p4). Single steps passing from saved results is not enough, because faults build up along a long project.

**Verification.** A list compares the scripts with the steps, and the full runs pass on the three systems without a retry.

---

### R-APP-914 — Finished tutorial projects ship in the gallery

**Requires:** R-APP-913

**Requirement.** The nine finished tutorial projects ship with the app as samples on the start screen. They are made by the full tutorial runs, not by hand, so they always match the app's version. Opening a sample gives the member a copy to play with; the original stays as it was. Each sample shows its name, project type and a picture, and works without a network.

**Rationale.** The slider tutorial asks for this: a finished sample lets members skip to changing the travel and see what happens (SRC-27#p27). Producing them from the tests also proves that each release can open and rebuild real projects.

**Verification.** Each sample is opened, rebuilt and changed in an automatic test.

---

### R-APP-915 — Screens match their mockups

**Requires:** R-APP-026

**Requirement.** The app is drawn in one style, Fusion, on Windows, macOS and Linux. Every screen is built to its mockup in the design, and each part of it carries the name of the clause that describes it, so a test can find it and a reviewer can compare it. Parts that later issues will build are listed, not failed.

**Rationale.** Screens are built one issue at a time, each by a fresh reader of the documents. A drawing leaves less to interpret than words do, and stable names tie each control to its clause. The picture is for a person to put beside the mockup; pixel comparison is only between the app's own pictures (ADR-7). 

The list of built clauses is the data file `tests/shell/screens/built.json`. A build does not need the documents, so what the check reads of the design is copied into the code by `tools/screen_clauses.py`, and compared with the design on computers that have both. GitHub's do not, so there only the copy counts.

A clause also quotes examples, such as "3D print ▾"; the list names those as exceptions, so that leaving something out is a decision someone wrote down. An element that the mockup leaves out on purpose has to be looked for in its own state; otherwise the check would either fail for no reason or pass without looking.

Place, order, grouping and the kind of control are not checked by a program: a person compares the picture with the mockup.

**Verification.** The check passes on the screens built so far, and fails when wording changes or an element goes missing.

---

### R-APP-916 — Test programs read the model with one read-only query

**Requires:** R-APP-003

**Requirement.** Anything that has to look at the model without changing it asks the core with one function, `hc_query`, and gets JSON back. The first two views are `project` (name, type, the type in use, units, precision, tool sets) and `outline` (parts and their features), which carry what the shell already reads with `hc_get_project` and `hc_get_outline`. A read never makes a log entry, an event or a new revision. An unknown view or bad arguments give an error with a reason. Each view's arguments and its answer have their own entries in the published schema (`query:<view>` and `view:<view>`), so a new view does not change the schema version. The other views that A-API-1 lists (history, parameters, constraints, warnings, tables, toolpaths, measurements) arrive with the features that need them, and each takes its place beside the first two.

**Rationale.** The acceptance scripts of R-APP-906 check results through the core, as the interface of a future iPad or web shell would, and not by reading the shell's own objects. The query is one function for every read so that the schema, the checks and the error handling are written once. The view names and the status values are assumed; the existing read functions stay.

**Verification.** A test reads both views before and after reading them again, and the revision and the log do not move.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#368): the tests hold on a busy computer; the autosave test judges the best of up to 24 runs, during the copy and after it on their own; the shared ways to wait and to judge a time are named |
| 0.21.1 | 2026-12-25 | Source: the criterion for the start-screen templates (#354) |
| 0.21.0 | 2026-12-25 | as built (#141): lighter meshes while the camera moves, HackCAD --measure-startup and --measure-orbit, and the benchmark names of the floor run; New R-APP-030: Open the last autosave of a damaged file; as built (#142): key map checked by key_map_test, letters in fields are text, every control named (screen_words_test); C7 refused by the tests; arrow stepping and announcements (C3, C6) not built yet; R-APP-027: .ts files read at start from the app's or the profile's translations folder, English source by hackcad_translations, the core's register begins with bodies exported, the other core sentences go through CoreWords; DLG-SHELL-03 E1: a language reaches what opens afterwards and all at the next start; as built (#141): HackCAD --measure-startup, and the benchmark names of the floor run; as built (#138): TC-3 clicks 'Open the release page' of the update check, since no library part has a datasheet link (R-LIB-001 C3) |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.13 | 2026-12-21 | as built (#64): the hint row ends a tool's hint with its key and holds up to three choice buttons; a recommended value has its reason under it; the error coach fills the card DLG-MODEL-01 with the measured cause, Try <largest size that builds>, the count of later steps and a Details toggle; no coach line, learned hints, slow-preview note, pictures or F1 yet; TC-1 is a Qt test of each built tool's first hint |
| 0.20.11 | 2026-12-21 | as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template) |
| 0.19.2 | 2026-12-19 | as built (#264): the Name field of Properties is built; a part is selected when its row alone is chosen in the tree, no field while a tool is on, a refused name left keeps its reason |
| 0.19.1 | 2026-12-19 | as built (#269): the shell sends no command when the name is the same (C7); the R-APP-029 Name field of C8 is not built yet |
| 0.17.1 | 2026-12-19 | as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner |
| 0.15.2 | 2026-12-18 | as built (#252): the summary counts solid bodies only; a selected sketch alone leaves it blank (C2); TC-5 |
| 0.12.5 | 2026-12-18 | as built (#219): the three screens keep their text with letters twice as wide; the hint bar and the split label still lose some |
| 0.10.33 | 2026-12-17 | as built (#218): a copy goes over the space of the copy before the last, so the journal line of a change is no longer held while the system frees an old copy; the developer's decision and the measured outcome |
| 0.10.28 | 2026-12-17 | as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220 |
| 0.10.25 | 2026-12-17 | as built (#217): TC-2 judges the 5 ms in optimised builds; builds with sanitizers or without optimisation and WebAssembly are held to half of a change that waits for its copy |
| 0.10.24 | 2026-12-17 | as built (#189): a top row too narrow for tabs, type chip and search turns the search field into a magnifier icon and then shortens tab names (SCR-SHELL-02.S11); TC-5 checks the row fits 1280 px at 200 % with wide letters (R-APP-026.C2) |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.8.6 | 2026-12-15 | as built (#161): TC-2 says how the time is measured, that a blocking copy is noticed, and that the simulator does not judge times; as built (#161): TC-4 has a server that answers only after the checks, the best of up to 5 rounds, and sending that holds up the window on purpose |
| 0.6.1 | 2026-12-14 | as built (#10): the stuck-step test shortens the wait and checks the 30 s default; Create's action is disconnected in a test, not a separate build; as built (#10): a step also fails when more than 64 pixels of one 32 x 32 square differ, so a moved button is caught; a baseline taken with another Qt, graphics device or font is not comparable (C9, TC-5); TC-2 compares with an empty view; the text cursor does not blink. CR-1 holds most of this under the summary meant for R-APP-906 |
| 0.6.0 | 2026-12-14 | as built (#149): the project view also gives the type in use and the precision; each view has query:/view: entries in the schema, so a new view keeps the schema version |
| 0.5.0 | 2026-12-14 | audit 1 (#146): hc_save and hc_open use the .hackcad file; R-APP-003 prose |
| 0.4.5 | 2026-12-14 | as built (#8): a test of the question that the app asks; as built (#8): the shortcuts are also tested in another workspace; as built (#8): the question before another project takes the place of the open one, and what happens when saving fails |
| 0.4.4 | 2026-12-14 | as built (#7): what counts as rounded, its mark, and the exact millimetres on hover |
| 0.4.2 | 2026-12-14 | as built (#5): several projects one after the other, Discard for one that was never saved, and what happens without the file; as built (#5): a second original gets a number; the app version stays with a newer format version; as built (#5): another try 60 s after a failure; how the tests fail a folder and judge delays; as built (#5): access rights and links are kept; failures of the real disk have a test case; as built (#5): stored without compression, deflate is read; what is refused; parameters, shells, library parts and the cache are not there to test yet |
| 0.4.1 | 2026-12-14 | as built (#145): the app follows the system's light or dark setting; exceptions, other states and unlisted controls are checked; the clauses are copied into the code |
| 0.3.4 | 2026-12-14 | as built (#3): optional group, unknown fields and repeated ids refused, events for undo and redo; as built (#3): groups by field, names of steps in the Edit menu; workspaces and autosave not there to test yet; as built (#3): undo and redo, and an interim file until the .hackcad file |
| 0.3.2 | 2026-12-14 | as built (#2): presets choose Clang, actions pinned and recorded, read-only workflow; warnings tested by ctest instead of trial branches |
| 0.3.1 | 2026-12-14 | as built (#1): an installed Qt is used before vcpkg's, oldest accepted versions, choice kept per build folder, fuller messages; as built (#1): the allowed licences are a clause, and a static LGPL library found by the build is refused too |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.1 | 2026-12-25 | Source: the criterion for the start-screen templates (#354) |
| 0.21.0 | 2026-12-25 | as built (#141): lighter meshes while the camera moves, HackCAD --measure-startup and --measure-orbit, and the benchmark names of the floor run; New R-APP-030: Open the last autosave of a damaged file; as built (#142): key map checked by key_map_test, letters in fields are text, every control named (screen_words_test); C7 refused by the tests; arrow stepping and announcements (C3, C6) not built yet; R-APP-027: .ts files read at start from the app's or the profile's translations folder, English source by hackcad_translations, the core's register begins with bodies exported, the other core sentences go through CoreWords; DLG-SHELL-03 E1: a language reaches what opens afterwards and all at the next start; as built (#141): HackCAD --measure-startup, and the benchmark names of the floor run; as built (#138): TC-3 clicks 'Open the release page' of the update check, since no library part has a datasheet link (R-LIB-001 C3) |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.13 | 2026-12-21 | as built (#64): the hint row ends a tool's hint with its key and holds up to three choice buttons; a recommended value has its reason under it; the error coach fills the card DLG-MODEL-01 with the measured cause, Try <largest size that builds>, the count of later steps and a Details toggle; no coach line, learned hints, slow-preview note, pictures or F1 yet; TC-1 is a Qt test of each built tool's first hint |
| 0.20.11 | 2026-12-21 | as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template) |
| 0.19.2 | 2026-12-19 | as built (#264): the Name field of Properties is built; a part is selected when its row alone is chosen in the tree, no field while a tool is on, a refused name left keeps its reason |
| 0.19.1 | 2026-12-19 | as built (#269): the shell sends no command when the name is the same (C7); the R-APP-029 Name field of C8 is not built yet |
| 0.17.1 | 2026-12-19 | as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner |
| 0.15.2 | 2026-12-18 | as built (#252): the summary counts solid bodies only; a selected sketch alone leaves it blank (C2); TC-5 |
| 0.12.5 | 2026-12-18 | as built (#219): the three screens keep their text with letters twice as wide; the hint bar and the split label still lose some |
| 0.10.33 | 2026-12-17 | as built (#218): a copy goes over the space of the copy before the last, so the journal line of a change is no longer held while the system frees an old copy; the developer's decision and the measured outcome |
| 0.10.28 | 2026-12-17 | as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220 |
| 0.10.25 | 2026-12-17 | as built (#217): TC-2 judges the 5 ms in optimised builds; builds with sanitizers or without optimisation and WebAssembly are held to half of a change that waits for its copy |
| 0.10.24 | 2026-12-17 | as built (#189): a top row too narrow for tabs, type chip and search turns the search field into a magnifier icon and then shortens tab names (SCR-SHELL-02.S11); TC-5 checks the row fits 1280 px at 200 % with wide letters (R-APP-026.C2) |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.8.6 | 2026-12-15 | as built (#161): TC-2 says how the time is measured, that a blocking copy is noticed, and that the simulator does not judge times; as built (#161): TC-4 has a server that answers only after the checks, the best of up to 5 rounds, and sending that holds up the window on purpose |
| 0.6.1 | 2026-12-14 | as built (#10): the stuck-step test shortens the wait and checks the 30 s default; Create's action is disconnected in a test, not a separate build; as built (#10): a step also fails when more than 64 pixels of one 32 x 32 square differ, so a moved button is caught; a baseline taken with another Qt, graphics device or font is not comparable (C9, TC-5); TC-2 compares with an empty view; the text cursor does not blink. CR-1 holds most of this under the summary meant for R-APP-906 |
| 0.6.0 | 2026-12-14 | as built (#149): the project view also gives the type in use and the precision; each view has query:/view: entries in the schema, so a new view keeps the schema version |
| 0.5.0 | 2026-12-14 | audit 1 (#146): hc_save and hc_open use the .hackcad file; R-APP-003 prose |
| 0.4.5 | 2026-12-14 | as built (#8): a test of the question that the app asks; as built (#8): the shortcuts are also tested in another workspace; as built (#8): the question before another project takes the place of the open one, and what happens when saving fails |
| 0.4.4 | 2026-12-14 | as built (#7): what counts as rounded, its mark, and the exact millimetres on hover |
| 0.4.2 | 2026-12-14 | as built (#5): several projects one after the other, Discard for one that was never saved, and what happens without the file; as built (#5): a second original gets a number; the app version stays with a newer format version; as built (#5): another try 60 s after a failure; how the tests fail a folder and judge delays; as built (#5): access rights and links are kept; failures of the real disk have a test case; as built (#5): stored without compression, deflate is read; what is refused; parameters, shells, library parts and the cache are not there to test yet |
| 0.4.1 | 2026-12-14 | as built (#145): the app follows the system's light or dark setting; exceptions, other states and unlisted controls are checked; the clauses are copied into the code |
| 0.3.4 | 2026-12-14 | as built (#3): optional group, unknown fields and repeated ids refused, events for undo and redo; as built (#3): groups by field, names of steps in the Edit menu; workspaces and autosave not there to test yet; as built (#3): undo and redo, and an interim file until the .hackcad file |
| 0.3.2 | 2026-12-14 | as built (#2): presets choose Clang, actions pinned and recorded, read-only workflow; warnings tested by ctest instead of trial branches |
| 0.3.1 | 2026-12-14 | as built (#1): an installed Qt is used before vcpkg's, oldest accepted versions, choice kept per build folder, fuller messages; as built (#1): the allowed licences are a clause, and a static LGPL library found by the build is refused too |
| 0.2.0 | 2026-12-14 | Page created |
