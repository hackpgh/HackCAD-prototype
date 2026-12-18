---
title: "Features: Project types and workspaces"
def_version: 0.7.0
status: draft
updated: 2026-12-18
page_id: FEAT.TYPE
---

# Features: Project types and workspaces

### F-TYPE-1 — Project type at creation, switchable, Show all tools

**Requires:** F-TYPE-2

**Problem.** A CAD program that shows everything overwhelms a newcomer, and one that hides things frustrates everyone else. Woodworkers, printers, electronics builders and machinists each need a different small set of tools first.

**Change.** A new project starts with one question: what are you making? Woodworking, 3D print, Electronics or Machining then sets the starting units, tools, library shelves, drawing style and export choices. The model underneath is the same for all four. The type can be changed at any time without changing the model, and every tool stays reachable from every type. A project that crosses crafts adds tool sets (for example Motion and Electronics on a 3D print project) when it is created or later. The type itself does not change.

**Done when.** A 3D print project opens empty in millimetres; a woodworking one opens in inch fractions with Lumber, Sheet goods and Hardware; switching the type changes no size or feature; and a tool from another type can be used in fewer than three actions (assumed).

**Common tools (SRC-38).** Every craft draws and models with the same basic tools: sketch, extrude, revolve, sweep, loft, fillet and chamfer, hole, pattern, combine and measure. They are at hand in every type, first, and the type adds its own after them; only the tools of other crafts wait behind Show all tools.

**F-TYPE-1.UC-1 — Start a project for my craft**

**Actor:** Member. **Precondition:** HackCAD is running with no project open.

**Goal:** Get the right units, tools and parts for what they are making, without knowing tool names.

**Outcome:** An empty project of the chosen type is open, with any extra tool sets added.

**F-TYPE-1.UC-2 — Use a tool from another craft**

**Actor:** Member. **Precondition:** A project of one type is open and needs a tool another type shows.

**Goal:** Use that tool, or change the type, without starting again.

**Outcome:** The tool has been used, and nothing already modelled has changed.

### F-TYPE-2 — Type profiles as data files

**Requires:** F-APP-1

**Problem.** Every makerspace stocks different materials and owns different machines. If the project types were fixed in the program, only a developer could adapt them.

**Change.** Each project type is a data file listing its start templates, tools, units, library shelves, drawing template and export choices. A space can put its own version in a shared folder to replace a type or change parts of it. A file that cannot be read never stops the app: the built-in type is used, and the message names the file and the fault. Projects do not depend on the customisation, so they open anywhere.

There is no editing screen for profiles. Members see their effect when they create a project.

**Done when.** A space file that puts Hardware first takes effect on every lab computer; a broken file is reported and ignored; and projects made with a customised type open on a computer without it.

**F-TYPE-2.UC-1 — Fit a project type to our shop**

**Actor:** Space admin. **Precondition:** The admin can write to the space's shared folder.

**Goal:** Make new projects start with the shelves and units this shop uses.

**Outcome:** New projects on every lab computer follow the space's file; existing projects are unchanged.

### F-TYPE-3 — Workspace tabs and tool sets

**Requires:** F-TYPE-1

**Problem.** Members leave FreeCAD because of its mode changes: the window rearranges itself and tools vanish without explanation. Tutorial reviews found the same risk when the tools changed from modelling to electronics with no visible sign.

**Change.** A project has one window and a few workspaces: Model, Assembly, Drawing and CAM. Print joins them in 3D print projects, or in any project once a body is to be printed. Moving between workspaces never loses the selection, undo history or unsaved work. Tool sets such as Motion and Electronics add groups of tools. It is always visible which group is showing, and changing it does not change the workspace. Only tools that apply to the current selection are offered, and anything else can be found by typing its name.

**Done when.** Four workspaces appear in a machining project and Print joins once a body is to be printed; selection and undo survive a change of workspace; a face offers sketch, push-pull, fillet and hole; and typing "gear" finds the gear pair tool in any project.

**Shrinking groups (SRC-34).** When every tool shows, grouped by craft, the bar overflows on a laptop. A member can shrink the groups they are not using down to their names and keep the one they care about in full; the choice follows the member.

**F-TYPE-3.UC-1 — Move between modelling and making**

**Actor:** Member. **Precondition:** A project is open with something selected.

**Goal:** Go from the model to a drawing, toolpaths or print plates and back.

**Outcome:** The member is in the chosen workspace with the same selection, history and unsaved work.

**F-TYPE-3.UC-2 — Find the tool I need**

**Actor:** Member whose project uses more than one tool set. **Precondition:** The wanted tool is not showing.

**Goal:** Bring up the right tools, or go straight to one tool by name.

**Outcome:** The tool is active, and the member can tell which group of tools is showing.

### F-TYPE-4 — Guided mode

**Requires:** F-TYPE-1

**Problem.** The same explanation that rescues a beginner slows down a regular. Members of every level share the same computers.

**Change.** Guided mode is on for new members. It teaches each tool where it is used: a hint for the next step and, for tools with several steps, a numbered card that ticks off progress. A tool's hints shorten after three successful uses and stop after six, for that tool only. Error explanations and the reasons behind recommendations never fade, because they are information rather than instruction. Members can turn guided mode off and on at any time, or bring all hints back. The setting and the progress follow the member, not the computer. Turning guided mode off changes no tool and no result.

**Done when.** A first project opens guided; hints shorten after three uses and stop after six, tool by tool; two members on one computer do not affect each other; and the same inputs give the same part in both modes.

**F-TYPE-4.UC-1 — Learn a tool while using it**

**Actor:** New member. **Precondition:** Guided mode is on.

**Goal:** Use an unfamiliar tool correctly the first time.

**Outcome:** The tool's result is in the model, and later uses need less and less explanation.

**F-TYPE-4.UC-2 — Work without the guidance**

**Actor:** Intermediate member on a shared computer. **Precondition:** Another member uses guided mode there.

**Goal:** Turn the guidance off for themselves only.

**Outcome:** Tools work the same with less on screen, and the other member still has guided mode.

### F-TYPE-5 — Picture toolbar

**Requires:** F-TYPE-3

**Problem.** Words such as fillet, shell and chamfer mean nothing to someone new, while a small picture explains them at once. Pictures also take room that experienced members want back.

**Change.** Each tool can appear as a card with a before-and-after picture, its name and a few words, such as "Round an edge". This is the default while guided mode is on. Members can hide the pictures for a compact view, where pausing on a tool for half a second still shows its picture. After each tool on the bar has been used about 20 times, the app offers the compact view once. It never switches by itself. The choice is stored per member. One picture represents a tool everywhere it is named, so what a member learns in one place works in all of them.

**Done when.** With guided mode on, every tool has a picture and three to five words; a half-second pause shows it in compact view; the offer is made once; and the choice follows the member.

**F-TYPE-5.UC-1 — Recognise a tool by its picture**

**Actor:** New member. **Precondition:** The member knows the shape they want but not the tool's name.

**Goal:** Pick the right tool the first time.

**Outcome:** The chosen tool does what its picture showed.

**F-TYPE-5.UC-2 — Get the space back**

**Actor:** Member who knows the tools. **Precondition:** Pictures are showing.

**Goal:** See more of the model without losing the help.

**Outcome:** The tools take less room and each picture is still one pause away.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.7.0 | 2026-12-18 | SRC-39 (#243): Text is a woodworking tool too (CNC toolpaths) as well as 3D print; not common to every type; Shell stays with 3D print |
| 0.6.0 | 2026-12-18 | SRC-38 (#243): common modelling tools at hand in every type, ahead of the type's own (C6, AC6) |
| 0.5.1 | 2026-12-18 | definition audit: criteria brought in line with what is built (#232) |
| 0.4.0 | 2026-12-14 | SRC-34 (developer prompt 2026-12-14): groups of tools shown side by side can be shrunk to their names, kept per member (C6, AC6) |
| 0.3.1 | 2026-12-14 | Measurable acceptance criteria for F-TYPE-2 AC3, F-VIEW-6 AC1, F-CAM-7 AC1; F-FEAT-1 requires F-SKT-1 (audit, #146) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.6.0 | 2026-12-18 | SRC-38 (#243): common modelling tools at hand in every type, ahead of the type's own (C6, AC6) |
| 0.5.1 | 2026-12-18 | definition audit: criteria brought in line with what is built (#232) |
| 0.4.0 | 2026-12-14 | SRC-34 (developer prompt 2026-12-14): groups of tools shown side by side can be shrunk to their names, kept per member (C6, AC6) |
| 0.3.1 | 2026-12-14 | Measurable acceptance criteria for F-TYPE-2 AC3, F-VIEW-6 AC1, F-CAM-7 AC1; F-FEAT-1 requires F-SKT-1 (audit, #146) |
| 0.2.0 | 2026-12-14 | Page created |
