# HackCAD design

The design shows how a person uses HackCAD: what they want to do, the screens they meet, what each button does, and what they see when something goes wrong. It sits between the [definition](../definition/index.md), which says what the app is for, and the [specification](../specification/index.md), which says exactly what the software must do.

## The idea behind the interface

HackCAD is one window. What to do is at the top, what exists is on the left, the model is in the middle, what you are changing is on the right, and what happened so far runs along the bottom. Tabs switch between workspaces (Model, Assembly, Drawing, CAM and, when something will be printed, Print) over the same project, and the regions never move.

Six principles decide the details:

1. **Select, then act.** Click something, and the toolbar offers only what applies to it.
2. **See the result first.** Every tool shows a preview before you commit.
3. **Drag, or type the number.** Both always work.
4. **Use the words of the craft.** Woodworkers see dado and cut list; machinists see tolerance and hole table.
5. **Mistakes are cheap.** Undo has no limit, and a problem is shown where it is, with a way to fix it.
6. **Teach in place.** Guided mode explains each step where it happens, and steps back as you gain confidence.

Every tool follows the same cycle: select, preview, commit.

## How to read it

There is one page per area of the app. Start with the [start screen and application shell](shell.md), then [modelling](model.md) and [sketching](sketch.md); the other pages can be read in any order. Each page has the same four parts, as far as the area needs them:

| Part | What it tells you | ID |
|---|---|---|
| Use cases | What a person wants to get done, step by step | `UC-` |
| Flows | The path through a task that has choices or can go wrong | `FL-` |
| Screens and dialogs | Every element with its real label, what it shows when empty or in error, and its shortcuts | `SCR-`, `DLG-` |
| UX requirements | Rules that hold on many screens, such as how conflicts are shown | `UXR-` |

Text in the app is quoted as a user will see it. A use case names the feature it makes possible, and a screen names the use cases it serves.

Each screen and dialog has a **mockup**: a drawing of the window the app must match. The orange numbers on it are the rows of the element table below it; they are not part of the app. The drawings show the main state with example content. They follow the light or dark setting of this site.

The [tutorials](../implementation/guide/index.md) were written during this design, before the app existed. Their pictures show the intended look; where they differ from these pages, these pages count.

## Rules for every screen

### UXR-GEN-001 Every screen matches its mockup { #uxr-gen-001 }

A description in words can be built in many ways. The mockups fix one, so that two people building two screens end up with the same app.

A mockup is a drawing, not a photograph: fonts and spacing differ a little between systems, so it is compared by eye and by element, not pixel by pixel. The app's own pictures are what later builds are compared with pixel by pixel.

The mockups share one set of parts (the window, toolbars, chips and cards) in `design/mockups/`, so a change to a shared part changes every drawing that uses it.

| | Statement |
|---|---|
| C1 | A built screen MUST have every element its mockup shows for the same state, with the same wording, kind of control, order, grouping and place in the window. |
| C2 | Every screen MUST be drawn in Qt's Fusion style on all systems, in the light and the dark palette; only the menu bar follows the system (SCR-SHELL-02.E13). |
| C3 | A window of 1440 × 900 SHOULD have its regions at the sizes the mockup shows: left panels 250 px wide, right panels 270 px wide. |
| C4 | The numbered badges, the caption, the captioned panels drawn outside the window or on a grey ground to show another state, and the example content (project names, parts, values, dates and model pictures) are not part of the app and MUST NOT be copied into it as fixed content. |
| C5 | A state without a mockup MUST follow its S clause and keep the layout of the mockup. |
| C6 | Where a mockup and a clause of the same screen differ, the clause counts; the mockup MUST be corrected in the same issue. |
| C7 | A change that moves, adds, removes or rewords an element MUST change the mockup in the same issue, with the reason in the change record. |
| V1 | For each built screen a window picture at the mockup's size, theme and state is put beside the mockup, and every E clause is checked against both. |
