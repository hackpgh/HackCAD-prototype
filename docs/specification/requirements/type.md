---
title: "Requirements: Project types and workspaces"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.TYPE
---

# Requirements: Project types and workspaces

### R-TYPE-001 — The four built-in project types

**Requires:** R-APP-009

**Requirement.** Four project types ship as data files: Woodworking, 3D print, Electronics and Machining. Each gives start templates, default units, the order of toolbar groups and library shelves, the tool sets it includes, a drawing template and default exports. It also has one line that describes it on the start screen.

| | Woodworking | 3D print | Electronics | Machining |
|---|---|---|---|---|
| Units | inch fractions | mm | mm | decimal inches |
| Shelves | Lumber, Sheet goods, Hardware, Router bases | Printer profiles, Hardware | Boards, Components, Controls, Power, Motion | Metal stock, Profiles, Motion, Hardware |
| Exports | PDF, CSV, DXF | STL, 3MF | G-code, STL | PDF, DXF, STEP |
| Tools first | cut from stock, panel from boards, joinery, cabinet, drawers, arrange, exploded view | split with pins, shell, draft, fits, colour, orient | board, place part, route, enclosure | hole wizard, thread, pocket, chamfer, tolerance |

Five tool sets can be added to any type: Motion, Electronics, CNC toolpaths, 3D print and Casting. Electronics is already part of the electronics type, and 3D print of the 3D print type. IDs of tools or shelves that do not exist yet are ignored and logged once, so a profile can be complete before every tool is built.

Decimal inches for machining is assumed, because the design allows inches or millimetres and the cast-frame tutorial switches to millimetres. The shelf lists combine the design document's table with what the tutorials show.

**Rationale.** Types as data keep one core for four crafts (SRC-15#p45).

**Verification.** GoogleTest reads the shipped files.

**Common tools (SRC-38, #243).** A profile lists only its own tools; the tools every craft uses are one shared list (R-TYPE-017), shown before them.

---

### R-TYPE-002 — Space profiles override built-in ones

**Requires:** R-TYPE-001

**Requirement.** Profiles are read from the app and then from the folder `profiles/` in the space's shared folder. A space file with the same ID replaces only the keys it contains, so a file that reorders the shelves changes nothing else. A file with a new ID adds a project type. It names one of the built-in types as `basedOn` and takes from it every key it does not have, as the app ships that type and not as another space file changed it; without a name it is shown by its ID. Only files ending in `.json` are read, hidden ones are passed over, and a space folder without `profiles/` simply has none. Every file is checked; one over 1 MB, or a second one with an ID already taken, is faulty too. A faulty one is ignored as a whole, and the app names the file, the key and the reason. If the shared folder does not answer within 2 seconds (assumed), the built-in types are used. A project remembers its type and the built-in type that one was based on, so it opens on a computer without the space's files. Profiles are data and cannot run code.

**Rationale.** A space can adapt HackCAD to its shop (PT-3), and a typing mistake on the shared drive must not stop every lab computer.

**Verification.** GoogleTest with temporary folders.

---

### R-TYPE-003 — Create a project on the start screen

**Requires:** R-TYPE-001

**Requirement.** The start screen appears when HackCAD starts without a file and when a project is closed. It asks "What are you making?" with one card per type. Nothing is selected at first, and Create waits until a type is chosen. Choosing a type sets its usual units, until the member chooses units themselves. Below are the tool sets the type does not already include. An empty name becomes "untitled" (assumed). Names that cannot be used as a file name on every system are refused as they are typed. Create, Enter or a double-click on a card opens an empty project in the Model workspace.

**Rationale.** This is step 1 of every tutorial and the first impression of the app.

**Verification.** Qt Test scripts of step 1 for three tutorials.

---

### R-TYPE-004 — Main window with fixed regions

**Requires:** R-TYPE-003

**Requirement.** A project has one window with twelve regions: workspace tabs, project type chip, command search, context toolbar, model tree, library rail, viewport, view cube, properties panel, hint bar, history timeline and status bar. What to do is on top, what exists is on the left, the model is in the middle, what is being changed is on the right, and what happened is along the bottom. The regions are in the same place in every workspace; only their contents change. The smallest window is 1280 × 800. Below 1440 px, times the interface scale, the side panels become icon rails that open over the view. Window size and panel widths are remembered per member, and a window is never left outside the visible screens. Every control has a fixed object name for the test scripts. The window answers a click or key within 0.1 seconds, even while geometry is being built (limit assumed).

In the first stage, regions are placeholders with their name and empty text. Later stages fill them.

**Rationale.** A window that never rearranges itself is the answer to members' complaint about workbench switching in FreeCAD (SRC-15#p2).

**Verification.** Qt Test on positions and sizes.

---

### R-TYPE-005 — Workspace tabs keep everything

**Requires:** R-TYPE-004

**Requirement.** Every project has the tabs Model, Assembly, Drawing and CAM, in that order. 3D print projects also have Print. A click or Ctrl/Cmd+1 to 5 switches. The selection, undo list, unsaved work and each workspace's camera stay as they were. A tool that is still in use is cancelled, as with Esc, so switching never commits anything (assumed; the sources say only that nothing is lost). A switch takes at most 0.2 seconds (assumed), although a large drawing may still be filling in.

Print in other project types is R-TYPE-010.

**Rationale.** The tabs are views of one document. If switching lost anything, members would avoid it.

**Verification.** Qt Test on the shell.

---

### R-TYPE-006 — Toolbar: tool sets and selection

**Requires:** R-TYPE-004, R-TYPE-001

**Requirement.** When a project uses tool sets, a switcher at the left of the Model toolbar shows "Model" and each set, with the current one filled. Choosing a set changes the tools and the library shelves, never the workspace tab. The toolbar offers only tools that can use what is selected, in the order the project type gives; with nothing selected it shows the type's starting tools. A flat face, for example, offers Sketch, Push-pull, Fillet and Hole. A step stays selected after it was made, and a selected body or step offers the tools that then ask for a face, an edge or a region of it, such as Extrude, Hole, Fillet and Chamfer. A tool in use stays visible until it ends. Tools that do not fit go into a "More ▾" menu. Every tool declares once what it can work on, and the toolbar, menus, command search and hints all use that declaration. A tool of Model that is started elsewhere, such as by opening a step in the History bar on the CAM tab, brings the Model workspace first, because a click there is for something else: a placed part, the zero of a job or a part on the plate. Measure works where it is, Job setup goes to CAM, and Print plans is a dialog.

**Rationale.** The camera slider review found that members lost their way when the toolbar changed with no visible control (UF-11).

**Verification.** Qt Test with the shipped tools and a test tool.

---

### R-TYPE-007 — Change the type, add tool sets, show all tools

**Requires:** R-TYPE-006, R-APP-002

**Requirement.** The type and tool sets can be changed at any time from the type chip or Project ▸ Tool sets. Only those two fields of the project change, and the change can be undone. So that each body is still made as before, the process of a body that the new type would change is written into the project; the Print tab therefore stays while a body is printed. Units, parameters, features and bodies stay as they are, so a woodworking project switched to 3D print keeps its inches. The toolbar, shelves and tabs follow at once. "Show all tools" lists every tool, grouped by craft, and marks those that cannot use the current selection. Turning a tool set off hides its tools, but what was made with them stays and can still be edited.

Keeping the units on a change of type is assumed from "the model underneath is identical" (SRC-15#p4).

**Rationale.** Types are starting points, not walls (PT-1).

**Verification.** GoogleTest on the document, Qt Test on the shell.

---

### R-TYPE-008 — Command search

**Requires:** R-TYPE-006

**Requirement.** Ctrl/Cmd+K opens a search over every tool of every type, library items, settings and help topics. Results update within 0.1 seconds of each key. An exact name comes first, then names that start with the text, then the rest; tools that can be used now come before those that cannot. Each tool shows its shortcut, and its type or workspace if that is not the current one. Choosing a tool runs it, moving to its workspace if needed, or says what to select first. Using a tool from another type does not change the project's type or tool sets. With nothing typed, the last five tools show; with no match, "Browse all tools" is offered.

The sources describe the search (SRC-16#p4), but the plan names it in no draft. It is built with the shell because it is how every tool stays reachable from every type.

**Rationale.** Tools can be hidden only if they are easy to find.

**Verification.** Qt Test over the whole tool register.

---

### R-TYPE-009 — Guided mode belongs to the member

**Requires:** R-TYPE-004

**Requirement.** Guided mode is on for anyone without a stored setting. G, the Help menu or Settings turns it on or off at once. The setting, hint progress, theme, scale, language, navigation and toolbar choices are stored in the member's profile folder. This can be a folder on the network drive, so that it follows the member between lab computers; otherwise it is the system's normal per-user folder. If the network folder is missing, a local copy is used and changes are written later, the newest one winning (assumed). Nothing of this goes into project files. Guided mode changes only hints, step cards and two defaults (toolbar pictures and dimension style). Tools and results are the same either way.

The setting itself is needed from the first stage, because dimension styles and the picture toolbar follow it. The teaching content comes later (R-APP-016, R-TYPE-013, R-TYPE-014).

**Rationale.** Lab computers are shared; one member's progress must not change another's screen (SRC-16#p11).

**Verification.** Qt Test with temporary profile folders.

---

### R-TYPE-010 — When the Print tab appears

**Requires:** R-TYPE-005

**Requirement.** 3D print projects always have the Print tab. In any other project it appears as soon as one body is marked for printing, and goes away when none is left. If Print is open at that moment, the Model workspace opens instead. The plate layout is kept and comes back with the tab. The app never jumps to Print by itself. The "3D print" tool set alone does not add the tab; only a body marked for printing does.

**Rationale.** Mixed projects such as the mill stand have a few printed parts. The tab should be there when it is useful, not before (TU-1).

**Verification.** Qt Test on the shell.

---

### R-TYPE-011 — Show or hide toolbar pictures

**Requires:** R-TYPE-006, R-TYPE-009

**Requirement.** With pictures shown, each tool is a card with a before-and-after picture, its name and a short description; the bar is 65 px taller (70 px in the macOS window). With pictures hidden, tools are compact buttons, and resting the pointer on one for half a second shows the same card. Pictures show by default with guided mode on. Once a member has clicked "Show tool pictures" or "Hide tool pictures" on the toolbar, or "Show step pictures" or "Hide step pictures" on the history timeline, that choice applies to both. When every tool on the visible bar has been used 20 times, the app offers once to hide the pictures. It never asks again and never switches by itself.

**Rationale.** Pictures explain a tool faster than words, but cost room that experienced members want (UF-109).

**Verification.** Qt Test with a simulated use count.

---

### R-TYPE-012 — One picture per tool

**Requires:** R-TYPE-006

**Requirement.** Each tool has one entry with its picture, name and a description of three to five words ("Round an edge"). The toolbar, hover cards, command search and menus all use that entry. For tools that make or change solids, the picture is produced by the app's own off-screen renderer from a small sample model: before and after, with the changed part in orange. All other tools, such as constraints or the Wire tool, use simple SVG drawings kept in the repository. The build fails if a tool lacks a picture or a description of the right length. Pictures stay sharp from 100 to 200 % and readable in each theme.

The design document takes pictures from the reference guide's renderer (UF-110). That renderer is not in the repository, so the app's renderer was chosen instead; no tutorial image is used.

**Rationale.** A picture learned in one place then helps everywhere, and generated pictures cannot go out of date.

**Verification.** A build check and Qt Test.

---

### R-TYPE-013 — Step cards

**Requires:** R-TYPE-009, R-APP-016

**Requirement.** Tools with several steps, such as joinery, splitting for the bed and CAM operations, show a numbered card at the top of the properties panel while guided mode is on. Done steps are ticked and the first open one is marked. A step is ticked when its result is there, in whatever order, and unticked when it is undone. The card only informs; it never locks a field. The one-line reasons under recommended values stay, even with guided mode off.

How the card shrinks with experience is R-TYPE-014.

**As built (#140).** A "tool" is an entry of the tool register, which is what the toolbar and the search start. A step about a pick is done while the pick is there. A step about a field is done once the member has set the field and its value can be used; a value that HackCAD filled in and the member left alone keeps the step open, as nobody can tell whether it was looked at. Opening an existing step of the history shows no card. Where the list would take more than a quarter of the panel, its progress line stands in for it, and a click opens the list. Drawing tools in a sketch, cuts of a milling job, tools on a board page and assembly panels are not in the register and have no list.

**Rationale.** A list of steps shows a newcomer how far they are, which single hints cannot (PT-2).

**Verification.** Two Qt Tests, one of them over the tool register.

---

### R-TYPE-014 — Hints fade with success

**Requires:** R-TYPE-013

**Requirement.** For each member and tool, HackCAD counts successful uses: a commit that is not undone straight away (definition assumed). The hint is complete for the first three uses, short for the next three, and gone after six. The step card of a tool with five or more steps becomes a single progress line after six uses; shorter cards disappear. Error messages, reasons, questions and warnings never fade. Help ▸ "Reset hints" starts the member's counts again.

**As built (#140).** Commands that follow each other while a tool stays on are one use, and taking all of them back as the next action takes the use back; doing them again returns it. Changing an existing step with its tool counts as a use. A tool that never changes the document, such as Measure, has no successful use and keeps its full hint. After six uses a tool that still waits for its first click keeps the short form, as an empty hint row would leave the member with a tool that does nothing. With guided mode off nothing changes: only such a hint shows, in full. The count is kept in the member's profile, never in the project, and is read when the tool starts, so a hint does not change its form while the tool is on.

**Rationale.** Guidance that does not fade gets switched off, and then it is missing for the next unfamiliar tool (SRC-16#p11).

**Verification.** Two Qt Tests on the counting, the hints and the cards.

---

### R-TYPE-015 — Shrink groups of the Show all tools bar

**Requires:** R-TYPE-007, R-TYPE-009

**Requirement.** While "Show all tools" shows every tool grouped by craft, each group's title is a header that shrinks the group to its name and its number of tools, or opens it again. Option (Alt) + click keeps only that group open. Where room is short, the names of shrunk groups are shortened first, so that the open group gets it. Shrunk groups take no tools onto the bar or into "More ▾", which only collects open tools that did not fit, so a member keeps the group they work with in full. An active tool of a shrunk group still shows after its header. The shrunk groups belong to the member and hold in every project.

With tool sets on and "Show all tools" off, the switcher already shows one set at a time (R-TYPE-006), so nothing shrinks there.

**Rationale.** With several crafts showing, the bar overflows on a laptop and the wanted tools land in "More ▾" (SRC-34). The choice is the member's, as "Show all tools" is.

**As built.** "Show all tools" shows eight groups, whichever tool sets are on. Their headers alone take about 840 px of a window of 1280 px, so shrinking three groups is not enough to show all of Electronics there, as TC-1 first asked: 3D print comes before it. Option + click on Electronics shows it in full, also with the letters of a Mac, because the names "Woodworking" and "CNC toolpaths" get shorter.

Opening a craft group while "All crafts" is open first showed only its header: the eleven common tools of All crafts come first and took the row, so every tool of the group went into "More ▾" (#255). A group opened by its header now shrinks the open groups before it, the nearest first, until its tools are on the bar (C8). The change of C8 was recorded in CR-2 for #255 and released in specification 0.14.11, the release of #250; the code is of #255.

**Verification.** Qt Test with the shipped tools in a narrow window, in every width with usual and large text.

---

### R-TYPE-016 — Readable toolbar text

**Requires:** R-TYPE-006

**Requirement.** Tool names on the toolbar use the system's standard control text, 13 pt on a Mac, never anything smaller, and sizes are set in points so that a Retina screen shows them at the same physical size as other apps. Descriptions are 1.5 pt smaller but not below the system's small text. A tool that cannot be used with the selection keeps a readable name in the theme's secondary grey and gets no hover, instead of the pale disabled grey. The bar grows with its font.

**Cause found (SRC-34).** There were two causes, and neither is a fault in scaling. First, Qt gives tool buttons a font of their own on macOS, the small system font of 10 pt, while the tool-set segments beside them use 13 pt (Qt 6.12.1, measured while building). The toolbar therefore sets the size of the app's font on its tools. Second, with nothing selected most tools cannot be used, and Qt drew their names in the disabled grey #a0a0a0 on the #efefef toolbar, a contrast of about 2.3:1, on flat buttons without a frame. The secondary grey is #6b6b6b in the light theme and #9c9c9c in the dark one, both above 4.5:1 (4.6:1 and 4.7:1). The toolbar's fixed height of 34 px would have cut off larger text; it is still 34 px at the usual font. The interface scale that lets a member enlarge everything is R-APP-026.

**Verification.** Qt Test at device pixel ratio 1 and 2, reading the fonts, and the colours from pictures of the toolbar in both themes. One test gives tool buttons a smaller font on purpose, as macOS does.

---

### R-TYPE-017 — Common tools in every project type

**Requires:** R-TYPE-001, R-TYPE-006, R-TYPE-007

**Requirement.** Eleven modelling tools are common to every project type: Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine and Measure. Mirror shares its tool with Pattern and Combine (SCR-MODEL-11 I1), so it stands beside them. They are one shared list in the data, and the Model toolbar of every type shows them first, then the type's own tools. Where the toolbar is too narrow, the type's own tools go into "More ▾" before any of them.

**Rationale.** The developer found Extrude, Sketch, Fillet and Pattern ("repeat") only behind Show all tools in a Woodworking project (SRC-38). Each profile listed its own idea of the basic tools: Revolve, Sweep and Loft were in no woodworking list, and the woodworking tools came first, so in a narrow window the basic tools were the ones moved into More. One shared list puts them in every type in the same place.

**Notes for the builder.** The list lives in the data beside the profiles (for example a `common` key of `tool_sets.json`, or its own file); the profiles drop those IDs. `ToolRegister::tools()` puts the common list before the type's own tools; `groups()` puts it first in All crafts. Tools no issue has built yet (Fillet and chamfer #40, Hole #42, Pattern #43, Combine, Measure #144) stay on the toolbar, greyed, saying they come in a later version (R-TYPE-006). Text belongs to Woodworking, for CNC toolpaths, as well as to 3D print, and is not common to every type; Shell stays with 3D print only (SRC-39). The Text tool is built by #80 (R-SKT-042); until then it shows greyed on the toolbar of both types, saying it comes in a later version (R-TYPE-006), like the other tools not built. Chamfer stays with Machining beside the common Fillet and chamfer.

**Verification.** A new project of each type, with nothing selected, shows the common tools first and then its own; a narrow window moves its own tools into More first.

- TC-1 (GoogleTest): The common list and the profiles.
- TC-2 (Qt Test): Common tools first in every type.
- TC-3 (Qt Test): A narrow window keeps the common tools.

A finished sketch that is selected counts as a sketch, not as a body (C7): the tools that turn a sketch into a part stay on offer, while those that work on bodies, such as Pattern, Mirror and Combine, are left out until a body is selected (#249).

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#79): the tool Turning profile and the button Turning template stand in their toolbars; as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood; audit (#402): mark_machined is a tool of machining projects, as built; as built (#83): woodworking also has the shelf Router bases; as built (#116): the shelf Components of an electronics project |
| 0.21.2 | 2026-12-27 | as built (#77): Woodworking has the tools Panel from boards, Cabinet and Drawers; as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit; as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.19.12 | 2026-12-20 | As built (#41): Draft is an own tool of 3D print, after Shell (print3d split, shell, draft, fits, colour, orient, text), so that moulds and printed parts that come out of a mould find it beside Shell |
| 0.17.2 | 2026-12-19 | audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250) |
| 0.14.11 | 2026-12-18 | as built (#255): a group opened by its header shows its tools; the open groups before it shrink too, the nearest first (C8); TC-3 |
| 0.14.9 | 2026-12-18 | as built (#249): a selected finished sketch counts as a sketch, which Sketch, Extrude, Revolve, Sweep, Loft and Measure use (R-TYPE-017 C7); Extrude starts on its material regions (R-FEAT-002 C10) |
| 0.14.8 | 2026-12-18 | as built (#243): Mirror is common beside Pattern (SCR-MODEL-11 I1), eleven tools; Parameters, which the app adds, follows the type's own tools and goes into More first; TC-2 with tool pictures hidden; no separator between common and own tools |
| 0.14.0 | 2026-12-18 | SRC-39 (#243): Text is a woodworking tool too (CNC toolpaths) as well as 3D print; not common to every type; Shell stays with 3D print |
| 0.13.0 | 2026-12-18 | SRC-38 (#243): a profile lists only its own toolbar tools, not the common ones (C2) |
| 0.12.0 | 2026-12-17 | The two picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar; a low window hides the step pictures and their button (developer's decision of 2026-12-17, #38) |
| 0.11.1 | 2026-12-17 | as built (#38): picture cards 56 x 40 px, the bar 65 px taller (70 px on macOS); compact buttons show the name; hover card under the button; toggle at the right end, hidden below 640 px; sketch bar stays compact; the offer counts the built tools on the bar; a test, not the build, checks pictures and descriptions |
| 0.10.11 | 2026-12-16 | as built (#27): a worker thread rebuilds only what changed and keeps the last good model |
| 0.8.10 | 2026-12-15 | as built (#157): the width below which the side panels become rails grows with the interface scale |
| 0.8.9 | 2026-12-15 | as built (#156): headers of all groups stay on the bar and shrunk names get shorter before a tool goes into More, Option (Alt) + Enter; TC-1 checks every Electronics tool after the Option-click, since eight headers leave no room for it before; tool names on a Mac were 10 pt, not 13 pt |
| 0.8.6 | 2026-12-15 | as built (#161): TC-2 does not judge the time in the simulator |
| 0.8.3 | 2026-12-15 | as built (#155): the cause was also a 10 pt font that macOS gives to tool buttons; how the test measures |
| 0.7.1 | 2026-12-14 | as built (#150): TC-1 says how the 100 ms of C2 is measured: window and search shown first, best of three times per text, times logged, a deliberately slowed search noticed |
| 0.4.5 | 2026-12-14 | as built (#8): the notice is tested in the app; as built (#8): the tools in the order and with the names of the project type |
| 0.4.4 | 2026-12-14 | as built (#7): what a new type takes from the built-in type it is based on, and which files are read; as built (#7): a type has a line that describes it |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.2 | 2026-12-27 | as built (#77): Woodworking has the tools Panel from boards, Cabinet and Drawers; as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit; as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.19.12 | 2026-12-20 | As built (#41): Draft is an own tool of 3D print, after Shell (print3d split, shell, draft, fits, colour, orient, text), so that moulds and printed parts that come out of a mould find it beside Shell |
| 0.17.2 | 2026-12-19 | audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250) |
| 0.14.11 | 2026-12-18 | as built (#255): a group opened by its header shows its tools; the open groups before it shrink too, the nearest first (C8); TC-3 |
| 0.14.9 | 2026-12-18 | as built (#249): a selected finished sketch counts as a sketch, which Sketch, Extrude, Revolve, Sweep, Loft and Measure use (R-TYPE-017 C7); Extrude starts on its material regions (R-FEAT-002 C10) |
| 0.14.8 | 2026-12-18 | as built (#243): Mirror is common beside Pattern (SCR-MODEL-11 I1), eleven tools; Parameters, which the app adds, follows the type's own tools and goes into More first; TC-2 with tool pictures hidden; no separator between common and own tools |
| 0.14.0 | 2026-12-18 | SRC-39 (#243): Text is a woodworking tool too (CNC toolpaths) as well as 3D print; not common to every type; Shell stays with 3D print |
| 0.13.0 | 2026-12-18 | SRC-38 (#243): a profile lists only its own toolbar tools, not the common ones (C2) |
| 0.12.0 | 2026-12-17 | The two picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar; a low window hides the step pictures and their button (developer's decision of 2026-12-17, #38) |
| 0.11.1 | 2026-12-17 | as built (#38): picture cards 56 x 40 px, the bar 65 px taller (70 px on macOS); compact buttons show the name; hover card under the button; toggle at the right end, hidden below 640 px; sketch bar stays compact; the offer counts the built tools on the bar; a test, not the build, checks pictures and descriptions |
| 0.10.11 | 2026-12-16 | as built (#27): a worker thread rebuilds only what changed and keeps the last good model |
| 0.8.10 | 2026-12-15 | as built (#157): the width below which the side panels become rails grows with the interface scale |
| 0.8.9 | 2026-12-15 | as built (#156): headers of all groups stay on the bar and shrunk names get shorter before a tool goes into More, Option (Alt) + Enter; TC-1 checks every Electronics tool after the Option-click, since eight headers leave no room for it before; tool names on a Mac were 10 pt, not 13 pt |
| 0.8.6 | 2026-12-15 | as built (#161): TC-2 does not judge the time in the simulator |
| 0.8.3 | 2026-12-15 | as built (#155): the cause was also a 10 pt font that macOS gives to tool buttons; how the test measures |
| 0.7.1 | 2026-12-14 | as built (#150): TC-1 says how the 100 ms of C2 is measured: window and search shown first, best of three times per text, times logged, a deliberately slowed search noticed |
| 0.4.5 | 2026-12-14 | as built (#8): the notice is tested in the app; as built (#8): the tools in the order and with the names of the project type |
| 0.4.4 | 2026-12-14 | as built (#7): what a new type takes from the built-in type it is based on, and which files are read; as built (#7): a type has a line that describes it |
| 0.2.0 | 2026-12-14 | Page created |
