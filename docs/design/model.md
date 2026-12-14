# Model workspace (features, preview, history)

## Use cases

### UC-MODEL-01 Sketch on a face and push or pull it { #uc-model-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-05](#scr-model-05), [SCR-MODEL-02](#scr-model-02) | [FL-MODEL-01](#fl-model-01) |

**Serves.** [F-FEAT-1](../definition/features/feat.md#f-feat-1-push-pull-extrude-revolve-sweep-loft), [F-FEAT-2](../definition/features/feat.md#f-feat-2-live-ghost-preview) · **Satisfies.** F-FEAT-1.AC1, F-FEAT-1.AC2, F-FEAT-1.AC3, F-FEAT-2.AC1, F-FEAT-2.AC2, F-FEAT-2.AC3, F-FEAT-2.AC5

**Goal.** Turn a flat region or a face into a solid, a pocket or a thicker part of an exact size.

**Preconditions.**

1. A project is open in the Model tab and has a plane or a body to sketch on.

**Trigger.** The member clicks a face or a closed region.

**Main success scenario.**

1. The member hovers a face, which highlights, and clicks it; the toolbar narrows to Sketch, Push-pull, Fillet and Hole.
2. The member presses S, draws a closed shape with typed sizes, and presses Finish sketch; closed regions shade.
3. The member clicks a region and presses E; the Extrude panel (SCR-MODEL-05) opens with an arrow on the region.
4. The member drags the arrow or types a value; a dashed translucent ghost follows and the value floats beside the pointer.
5. The member presses Enter; the step appears in the History bar (SCR-MODEL-02) and stays selected.

**Alternatives and exceptions.**

- **1a** the face is curved → HackCAD offers a tangent plane at the clicked point.
- **3a** the same region exists again → "Select the matching one too?" with Yes and No.
- **3b** the member clicks a solid face instead of a region → Push-pull moves that face and records a step.
- **4a** the drag goes into the body → the ghost becomes a cut and the value shows a cut icon.
- **4b** the value cannot be built → red ghost with a one-line reason; Enter does nothing.
- **5a** Esc instead of Enter → the tool closes and nothing has changed.

**Postconditions and record.** One step is added to the history, and its value can be edited or turned into a parameter.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-02 Recover from a step that cannot be rebuilt { #uc-model-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-01](#scr-model-01), [SCR-MODEL-02](#scr-model-02), [DLG-MODEL-01](#dlg-model-01) | [FL-MODEL-02](#fl-model-02) |

**Serves.** [F-HIST-2](../definition/features/hist.md#f-hist-2-edits-keep-downstream-references-failed-rebuild-recovery), [F-HIST-1](../definition/features/hist.md#f-hist-1-editable-history-timeline) · **Satisfies.** F-HIST-2.AC3, F-HIST-2.AC4, F-HIST-2.AC5, F-HIST-2.AC6, F-HIST-2.AC7

**Goal.** Get back to a working model after an edit broke a later step.

**Preconditions.**

1. A part has a step that failed, or a step whose face or edge was matched by likeness.

**Trigger.** The step turns red (failed) or gets an amber mark (likely match) in the History bar (SCR-MODEL-02).

**Main success scenario.**

1. The member sees that the viewport still shows the last good model, with the banner "Showing the last good model" (SCR-MODEL-01).
2. The member clicks the red step; the error coach (DLG-MODEL-01) names the problem and its cause in one sentence each.
3. The member clicks the first button, a value that works, for example "Try 1.5 mm".
4. The step and the steps after it are rebuilt; the red mark and the banner disappear.

**Alternatives and exceptions.**

- **2a** a face or edge is missing → the coach says which one and highlights the closest match; the member clicks "Use this one" or picks another in the viewport.
- **2b** the mark is amber, not red → the coach says "This edge was matched by likeness" with "Looks right" and "Pick another".
- **3a** the suggested value is not wanted → Edit opens the step's panel.
- **3b** the member wants to continue without the step → Suppress skips it and the later steps build.
- **3c** the member regrets the edit that caused it → Undo takes back that edit.
- **4a** a later step now fails → it turns red and the coach moves on to it.

**Postconditions and record.** The model is built to the end of the history, or the member has deliberately suppressed the step; every choice is one step in undo.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-03 Find and fix the step that spoiled the shape { #uc-model-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-02](#scr-model-02), [SCR-MODEL-03](#scr-model-03), [SCR-MODEL-04](#scr-model-04) | [FL-MODEL-03](#fl-model-03) |

**Serves.** [F-HIST-1](../definition/features/hist.md#f-hist-1-editable-history-timeline), [F-HIST-3](../definition/features/hist.md#f-hist-3-step-pictures-and-split-view), [F-HIST-4](../definition/features/hist.md#f-hist-4-editing-an-earlier-step) · **Satisfies.** F-HIST-1.AC1, F-HIST-1.AC2, F-HIST-3.AC2, F-HIST-3.AC3, F-HIST-3.AC4, F-HIST-4.AC4

**Goal.** Find the step that made a wrong shape and change it.

**Preconditions.**

1. The part has several steps.

**Trigger.** The member sees a wrong shape.

**Main success scenario.**

1. The member scans the pictures in the History bar (SCR-MODEL-02); each shows its change in orange.
2. The member hovers a step; its larger picture appears at the lower right of the viewport and the model does not move.
3. The member presses V; Split view (SCR-MODEL-03) shows that step on the left and the finished part on the right, turning together.
4. The member double-clicks the step; the banner (SCR-MODEL-04) reads "Editing step 4 of 7 · Shell 1".
5. The member changes the value and clicks Back to latest.

**Alternatives and exceptions.**

- **1a** pictures are hidden → names and values are shown, and the picture appears on hover.
- **2a** the member knows the face but not the step → right-click the face ▸ Edit lists the steps that made it, newest first.
- **4a** the member single-clicks → the history rolls back to that step, and new steps are inserted there.

**Postconditions and record.** The step is changed, the later steps are rebuilt, and the view is back at the end of the history.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-04 Edit a sketch that already made a solid { #uc-model-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-02](#scr-model-02), [SCR-MODEL-04](#scr-model-04) | [FL-MODEL-03](#fl-model-03) |

**Serves.** [F-HIST-4](../definition/features/hist.md#f-hist-4-editing-an-earlier-step), [F-HIST-5](../definition/features/hist.md#f-hist-5-final-result-while-sketching) · **Satisfies.** F-HIST-4.AC1, F-HIST-4.AC2, F-HIST-4.AC3, F-HIST-5.AC1, F-HIST-5.AC2, F-HIST-5.AC3, F-HIST-5.AC4, F-HIST-5.AC5

**Goal.** Change an old sketch while seeing the finished part.

**Preconditions.**

1. A sketch feeds at least one later step.

**Trigger.** The member double-clicks the sketch in the History bar (SCR-MODEL-02).

**Main success scenario.**

1. The sketch opens with the amber banner and the Used by strip (SCR-MODEL-04), and the finished part stays visible.
2. The member drags a point; the sketch follows at once, and the solid catches up shortly after the drag pauses.
3. The member compares the new solid with the dashed old outline.
4. The member clicks Finish sketch, then Back to latest if the banner is still shown.

**Alternatives and exceptions.**

- **1a** the member wants the part as it was → "At this step" in the banner shows it.
- **2a** a later step can no longer be built → its chip turns red with the reason; the sketch edit is kept.
- **2b** the part is slow to rebuild → the solid waits until the member lets go, and the hint bar says so.
- **3a** another step needs changing → clicking its chip opens its panel while the sketch stays open.

**Postconditions and record.** The sketch and the part are changed; the old outline disappears when the sketch is finished.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-05 Reorder or switch off a step { #uc-model-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-02](#scr-model-02) | — |

**Serves.** [F-HIST-1](../definition/features/hist.md#f-hist-1-editable-history-timeline) · **Satisfies.** F-HIST-1.AC4, F-HIST-1.AC5, F-HIST-1.AC7

**Goal.** Try the part without a step, or with two steps in another order.

**Preconditions.**

1. The part has at least two steps.

**Trigger.** The member right-clicks or drags a step in the History bar (SCR-MODEL-02).

**Main success scenario.**

1. The member chooses Suppress; the step turns grey with a strike-through and the part is rebuilt without it.
2. The member drags another step to a new place; a bar shows where it will land.
3. The member releases it; the part is rebuilt in the new order.

**Alternatives and exceptions.**

- **2a** the place is before something the step depends on → the bar turns red and the hint bar says "Fillet 2 needs an edge made by Extrude 1".
- **1a** later steps need the suppressed step → they turn red, and the coach offers to switch it on again.

**Postconditions and record.** The new order or the suppressed state is stored in the project and can be undone.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-06 Round and bevel edges { #uc-model-06 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-06](#scr-model-06) | — |

**Serves.** [F-FEAT-3](../definition/features/feat.md#f-feat-3-fillet-and-chamfer-edge-groups) · **Satisfies.** F-FEAT-3.AC1, F-FEAT-3.AC2, F-FEAT-3.AC3, F-FEAT-3.AC4, F-FEAT-3.AC5, F-FEAT-3.AC6

**Goal.** Give several sets of edges their own radius or bevel in one step.

**Preconditions.**

1. The part has a solid body.

**Trigger.** The member presses F (Fillet) or C (Chamfer).

**Main success scenario.**

1. The member clicks an edge; the whole smooth chain is picked as group A (SCR-MODEL-06).
2. The member types the radius, or =name.
3. The member clicks Add group and picks more edges as group B.
4. The member presses Enter; one step appears in the history.

**Alternatives and exceptions.**

- **1a** all inside corners are wanted → the member clicks "Inside corners".
- **1b** only one edge of a chain is wanted → the member switches "Tangent chain" off.
- **2a** the radius is too large → red ghost and "Too large for this edge · Try 1.5 mm".
- **3a** B must equal A → the member sets "Same as A".
- **4a** three rounds meet in a pinched corner → the member sets Corners to "Smooth blend" first.

**Postconditions and record.** One step holds all groups; each value can be edited or named later.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-07 Hollow a body or make a two-part case { #uc-model-07 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-07](#scr-model-07), [SCR-MODEL-10](#scr-model-10) | — |

**Serves.** [F-FEAT-4](../definition/features/feat.md#f-feat-4-shell-draft-two-part-enclosure), [F-FEAT-7](../definition/features/feat.md#f-feat-7-split-a-body), [F-FEAT-12](../definition/features/feat.md#f-feat-12-print-features-snap-fit-living-hinge-diffuser-lip) (S5) · **Satisfies.** F-FEAT-4.AC1, F-FEAT-4.AC2, F-FEAT-4.AC4, F-FEAT-4.AC5, F-FEAT-7.AC1, F-FEAT-12.AC5

**Goal.** Get an even wall, or two hollow halves that lock together.

**Preconditions.**

1. The part has a solid body.

**Trigger.** The member clicks Shell, Draft, Split or Two-part enclosure.

**Main success scenario.**

1. For Shell, the member clicks the faces to leave open and types the wall (SCR-MODEL-07); a section view shows the wall.
2. For Draft, the member picks the walls, the angle and the pull direction.
3. For Split, the member picks the body and the plane, and chooses pins, dovetails or screw bosses (SCR-MODEL-10).
4. For Two-part enclosure, the member types Wall, Split at and Lip clearance in one panel; HackCAD runs shell, split and lip.
5. For halves that are already split, the member clicks Lip and picks the two bodies.

**Alternatives and exceptions.**

- **1a** two layers are wanted → Layers "2: outer + liner" adds Gap, Liner and Ribs.
- **1b** the wall is too thick → red ghost, "Wall too thick here · Try 2.4 mm", with the thin place marked.
- **3a** the plane misses the body → "The plane does not cross this body".

**Postconditions and record.** The steps are in the history; the two-part enclosure is one group whose parts can be opened.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-08 Make a hole, a socket or a fit { #uc-model-08 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-08](#scr-model-08), [SCR-MODEL-09](#scr-model-09) | [FL-MODEL-04](#fl-model-04) |

**Serves.** [F-FEAT-5](../definition/features/feat.md#f-feat-5-holes-and-threads), [F-FEAT-8](../definition/features/feat.md#f-feat-8-fits-and-sockets-on-features) · **Satisfies.** F-FEAT-5.AC1, F-FEAT-5.AC3, F-FEAT-5.AC4, F-FEAT-5.AC6, F-FEAT-8.AC1, F-FEAT-8.AC3, F-FEAT-8.AC4

**Goal.** An opening that fits a chosen screw, insert or part.

**Preconditions.**

1. The part has a body with a face.

**Trigger.** The member presses H, or selects a hole or part and clicks Fit.

**Main success scenario.**

1. The member clicks the face where the hole goes and types X and Y if needed (SCR-MODEL-08).
2. The member picks the type and the screw or insert; diameters and depth fill in.
3. The member sets the depth or Through and presses Enter.
4. To fit a part, the member picks the hole or socket, then the part that goes in, and a fit name (SCR-MODEL-09).
5. The enlarged section of the gap opens.
6. The member clicks Test fit, prints the ring, and picks the size that felt right; the printer's value is saved.

**Alternatives and exceptions.**

- **4a** a pocket shaped like the part is wanted → Socket on the Extrude panel, with depth and fit.
- **4b** no printer is chosen → the built-in defaults are used, and the panel says so with a link to choose a printer.
- **6a** the member is content with the default → Test fit is skipped.

**Postconditions and record.** The opening follows the screw, the part and the printer's value.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-09 Repeat, mirror and combine { #uc-model-09 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-11](#scr-model-11) | — |

**Serves.** [F-FEAT-6](../definition/features/feat.md#f-feat-6-patterns-mirror-multi-body) · **Satisfies.** F-FEAT-6.AC1, F-FEAT-6.AC2, F-FEAT-6.AC3, F-FEAT-6.AC4, F-FEAT-6.AC6

**Goal.** Make copies that follow the original.

**Preconditions.**

1. A step or body exists.

**Trigger.** The member selects it and clicks Pattern or Mirror.

**Main success scenario.**

1. The member chooses Linear, Circular or Along path and types the counts and spacing, or =name (SCR-MODEL-11).
2. The member ticks "Merge into one body" if the copies belong together, and presses Enter.
3. For Mirror, the member picks a plane or a part's "Mid-plane"; "Keep linked" is on.

**Alternatives and exceptions.**

- **1a** the copies should fill the space → Spacing "Fit evenly".
- **3a** the copy is a motor mount that should hold an idler → right-click the copy ▸ "Make this an idler end".
- **3b** the plane lies inside the body and Merge is on → the result is one symmetrical body.

**Postconditions and record.** One step holds the copies; changing the original changes them.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-10 Run a profile around edges { #uc-model-10 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-12](#scr-model-12), [SCR-MODEL-13](#scr-model-13) | — |

**Serves.** [F-FEAT-9](../definition/features/feat.md#f-feat-9-edge-profile), [F-FEAT-1](../definition/features/feat.md#f-feat-1-push-pull-extrude-revolve-sweep-loft) · **Satisfies.** F-FEAT-9.AC1, F-FEAT-9.AC2, F-FEAT-9.AC3, F-FEAT-1.AC5, F-FEAT-1.AC6

**Goal.** The same shape along every picked edge, or along a path.

**Preconditions.**

1. A profile sketch exists.

**Trigger.** The member clicks Edge profile, or Sweep, Revolve or Loft.

**Main success scenario.**

1. The member picks the profile, then the edges (SCR-MODEL-12); the ghost runs around them.
2. The member sets Operation to Cut, Join or New body, and a Fit if the shape must match another.
3. The member presses Enter.
4. For a free path, an axis or a second profile, the member uses Sweep, Revolve or Loft instead (SCR-MODEL-13).

**Alternatives and exceptions.**

- **1a** the profile does not touch the first edge → HackCAD moves it to the edge and shows the point used for the alignment.
- **2a** an inside corner is tighter than the profile → red ghost at that corner, "Profile too wide for this corner".

**Postconditions and record.** The edges carry the profile; redrawing it changes every place where it is used.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-11 Put lettering, artwork or a scale on a part { #uc-model-11 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-14](#scr-model-14) | — |

**Serves.** [F-FEAT-11](../definition/features/feat.md#f-feat-11-decoration-import-emboss-engrave-scales) · **Satisfies.** F-FEAT-11.AC1, F-FEAT-11.AC2, F-FEAT-11.AC3, F-FEAT-11.AC4, F-FEAT-11.AC5

**Goal.** Raised or sunk lettering, artwork or a ruler of exact size.

**Preconditions.**

1. The part has a face.

**Trigger.** The member clicks Text or Engrave, or drops an SVG or DXF file on a face.

**Main success scenario.**

1. The member types the text, or the width of the artwork (SCR-MODEL-14).
2. The member picks Emboss or Engrave and the height or depth.
3. For a scale, the member picks "Scale" or "Fence scale" and clicks the zero point.
4. The member presses Enter.

**Alternatives and exceptions.**

- **1a** the artwork has an open outline → "2 outlines are open" with "Show" and "Close gaps under 0.01 mm".
- **1b** the text does not fit on the face → amber outline and "Text runs over the edge"; Enter still works.

**Postconditions and record.** The face carries the shape as one step, and the text and size stay editable.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-12 Add a clip, hinge, spring or light window { #uc-model-12 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-15](#scr-model-15) | — |

**Serves.** [F-FEAT-12](../definition/features/feat.md#f-feat-12-print-features-snap-fit-living-hinge-diffuser-lip) · **Satisfies.** F-FEAT-12.AC1, F-FEAT-12.AC2, F-FEAT-12.AC3, F-FEAT-12.AC4

**Goal.** A printed mechanism or window with the right gaps.

**Preconditions.**

1. Two bodies, or a body with an opening, exist in a printed part.

**Trigger.** The member opens the Print features group on the toolbar.

**Main success scenario.**

1. The member picks Snap fit, Living hinge, Spring or Diffuser (SCR-MODEL-15).
2. The member picks the two bodies, or the edge of the opening.
3. The member checks the few values, which are filled in from the printer, and presses Enter.

**Alternatives and exceptions.**

- **3a** a section is thinner than the printer can make → red ghost and "Thinnest this printer can make is 0.4 mm".
- **3b** no test piece has been printed for this printer → a Test fit button is offered next to Clearance.

**Postconditions and record.** Both bodies have matching geometry in one step.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-MODEL-01 Select, preview, commit { #fl-model-01 }

Use case [UC-MODEL-01](#uc-model-01) · screens [SCR-MODEL-05](#scr-model-05), [SCR-MODEL-02](#scr-model-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Tool chosen"])
  N2{"Does the selection fit the tool?"}
  N3["Hint bar asks for a pick"]
  N4["Ghost follows drag or typing"]
  N5{"Can it be built?"}
  N6["Red ghost with the reason; model unchanged"]
  N7{"Enter or Esc?"}
  N8(["Step added to the history and selected"]):::done
  N9(["Nothing has changed"]):::done
  N1 --> N2
  N2 -- "yes" --> N4
  N2 -- "no" --> N3
  N3 --> N2
  N4 --> N5
  N5 -- "yes" --> N7
  N5 -- "no" --> N6
  N6 --> N4
  N7 -- "Enter" --> N8
  N7 -- "Esc" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Every tool of the Model tab follows this cycle.

### FL-MODEL-02 Rebuild and repair { #fl-model-02 }

Use case [UC-MODEL-02](#uc-model-02) · screens [SCR-MODEL-01](#scr-model-01), [SCR-MODEL-02](#scr-model-02), [DLG-MODEL-01](#dlg-model-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["An earlier step was edited"])
  N2["Rebuild from the first changed step"]
  N3{"Is every face and edge found again?"}
  N4{"Did the step build?"}
  N5["Build with the likely match and mark the step amber"]
  N6{"Member checks the match"}
  N7["Step turns red: needs a face or edge; closest match highlighted"]
  N8["Step turns red: cause and a value that works"]
  N9["Member picks a face or edge in the viewport"]
  N10{"What does the member choose?"}
  N11["The step's value changes"]
  N12["The step is skipped"]
  N13(["Model built to the end"]):::done
  N14(["Model as it was before the edit"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N4
  N3 -- "a clear likely match" --> N5
  N3 -- "no" --> N7
  N4 -- "yes" --> N13
  N4 -- "no" --> N8
  N5 --> N6
  N6 -- "Looks right" --> N13
  N6 -- "Pick another" --> N9
  N7 --> N10
  N8 --> N10
  N9 --> N2
  N10 -- "Use this one, or pick" --> N9
  N10 -- "Try the value, or Edit" --> N11
  N10 -- "Suppress" --> N12
  N10 -- "Undo" --> N14
  N11 --> N2
  N12 --> N2
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** While any step is red the viewport keeps the last good model. The amber branch is the important one: a likely match is used, but it is never silent.

### FL-MODEL-03 Edit an earlier step { #fl-model-03 }

Use case [UC-MODEL-03](#uc-model-03), [UC-MODEL-04](#uc-model-04) · screens [SCR-MODEL-02](#scr-model-02), [SCR-MODEL-03](#scr-model-03), [SCR-MODEL-04](#scr-model-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Step opened from the bar, a face or Split view"])
  N2["Amber banner: Editing step N of M"]
  N3{"Is it a sketch that feeds later steps?"}
  N4["Finished part shown; Used by strip"]
  N5{"Did the last rebuild take longer than 1 s?"}
  N6["Rebuild about 150 ms after the drag pauses"]
  N7["Rebuild on release; hint bar says so"]
  N8["The step's panel opens with a live ghost"]
  N9{"Did a later step break?"}
  N10["Its chip turns red with the reason; the edit is kept"]
  N11["Finish sketch or OK, then Back to latest"]
  N12(["End of the history; banner gone"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N4
  N3 -- "no" --> N8
  N4 --> N5
  N5 -- "no" --> N6
  N5 -- "yes" --> N7
  N6 --> N9
  N7 --> N9
  N8 --> N9
  N9 -- "yes" --> N10
  N9 -- "no" --> N11
  N10 --> N11
  N11 --> N12
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The edit itself is never blocked, whatever happens to later steps.

### FL-MODEL-04 Choose and test a fit { #fl-model-04 }

Use case [UC-MODEL-08](#uc-model-08) · screens [SCR-MODEL-08](#scr-model-08), [SCR-MODEL-09](#scr-model-09)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Hole, socket or part selected"])
  N2["Pick the part that goes in"]
  N3["Choose Clearance, Running, Slip or Press"]
  N4["Enlarged section shows the gap"]
  N5{"Already tested on this printer?"}
  N6{"Print a test piece?"}
  N7["Print the ring and pick the size that felt right"]
  N8["Value saved to the printer; every use follows"]
  N9(["Fit applied"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 --> N5
  N5 -- "yes" --> N9
  N5 -- "no" --> N6
  N6 -- "yes" --> N7
  N6 -- "no, use the default" --> N9
  N7 --> N8
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Testing is offered, never forced.

## Screens

### DLG-MODEL-01 Error coach for a step { #dlg-model-01 }

**Kind:** — · **Use cases:** [UC-MODEL-02](#uc-model-02) · **Status:** draft

**Purpose.**

The error coach explains one failed or doubtful step at a time. It always offers a way out: a value that works or the closest match, Edit, Suppress, and Undo. A suggested value has been tried in the background before it is shown.

When a step lost a face or edge, the card says in plain words which one and which step made it, and points at the closest match. While the member picks, the viewport shows the part as it is just before the failed step, because only those faces and edges can be used. When HackCAD already used a likely match, the card asks the member to confirm it.

**Mockup.** _To draw._

**States.**

- cannot be built: E1 to E6.
- missing face or edge: E1, E2, E7, E8, E4, E5 and E6; E3 is hidden.
- nothing similar: E7 says "Nothing similar was found · click an edge in the model", and "Use this one" is hidden.
- likely match: title "Check Fillet 2", cause "One edge was matched by likeness after Sketch 1 changed", and E9.
- the maker is switched off: cause "Extrude 1, which made this edge, is suppressed", first fix "Switch Extrude 1 on".
- no value works: E3 is replaced by the alternative, for example "Use a chamfer instead", or is hidden when there is none.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Title | the step and what is wrong | "Fillet 2 could not be built". |
| Cause | one sentence with the measured reason | "The radius 5 mm is larger than the 3 mm wall beside this edge." |
| First fix | a value that was tested and builds | "Try 1.5 mm". |
| Edit | button | opens the step's panel with the failing field selected. |
| Suppress | button | skips the step and builds the later ones. |
| Undo last change | link | takes back the edit that caused the failure. |
| Missing item list | one row per lost face or edge of the step | "Edge between Top face and Side 3 · was made by Extrude 1", with "Use this one" and "Pick another". |
| Closest match | the best candidate, outlined in amber in the viewport with a dashed line from where the old one was | shown while its row is selected. |
| Looks right / Pick another | for a step that was matched by likeness | confirm or replace the match. |

</div>

**Entry and exit.**

- entry: Fix or Check on a step or chip. The coach is a card beside the step, not a modal window; the viewport stays usable.
- picking: the viewport shows the part as it is just before this step, and only faces or only edges, whichever the step needs, can be picked; after the pick or Esc the last good model returns.
- choosing a fix closes the card when the step builds; if another step then fails, the card moves to it.
- Esc closes the card; the step keeps its mark.

### SCR-MODEL-01 Model workspace { #scr-model-01 }

**Kind:** — · **Use cases:** [UC-MODEL-02](#uc-model-02) · **Status:** draft

**Purpose.** The Model workspace is the everyday view: tree on the left, viewport in the middle, properties on the right, history below. This item covers only what modelling adds to the common window frame.

**Mockup.** _To draw._

**States.**

- empty part: the viewport shows the three origin planes and "Click a plane and press S to sketch, or drag in a part from the library".
- rebuilding: a thin progress line under the toolbar after 300 ms; the model stays usable.
- a step failed: E5; the tree marks the part with a warning triangle.
- a step was matched by likeness: no banner; the tree marks the part with an amber exclamation circle and the status bar says "1 step to check".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Model tree | the project's parts, bodies and sketches | each body row has its name, process chip, and show/hide. |
| Body row menu | right-click a body | Rename, Hide, Make a copy, Combine…, Split…, Delete. |
| Toolbar | tools that fit the selection, in the order of the project type | with nothing selected it shows Sketch, Extrude, Revolve, Fillet, Hole, Shell, Pattern, Mirror, Insert. |
| Viewport | the active part | hover highlights, click selects, double-click takes the smooth chain or the whole body, Shift adds. |
| Last good model banner | above the viewport while a step of the active part is not built | "Showing the last good model · Shell 1 needs attention", with Fix. |
| Properties panel | the active tool or the selected step | fields, then OK and Cancel. |

</div>

**Entry and exit.**

- entry: the Model tab, or Ctrl/Cmd+1.
- selecting a face, a body or a step selects it everywhere: tree, viewport and History bar.
- Fix in E5 opens DLG-MODEL-01 for the first failed step.

### SCR-MODEL-02 History bar { #scr-model-02 }

**Kind:** — · **Use cases:** [UC-MODEL-01](#uc-model-01), [UC-MODEL-02](#uc-model-02), [UC-MODEL-03](#uc-model-03), [UC-MODEL-04](#uc-model-04), [UC-MODEL-05](#uc-model-05) · **Status:** draft

**Purpose.**

The History bar runs along the bottom of the window and lists every step that built the active part. With pictures shown, each step is a card with a small view of the part just after it. State is always shown by colour and a second cue: triangle and cross for failed, dashed border for not built, exclamation circle for a likely match, strike-through for suppressed.

A single click rolls back and a double-click edits, as in Fusion. Hovering only looks.

**Mockup.** _To draw._

**States.**

- empty: the part has no steps → "No steps yet · Click a plane and press S to sketch".
- rolled back: the bar is not at the end → steps after the bar are faded and the hint bar says "New steps go here · Roll to end to see the finished part".
- failed step: red border with a warning triangle and a cross on its picture; tooltip gives the one-line reason; a "Fix" link opens DLG-MODEL-01.
- not built: steps after a failed one are grey with a dashed border; tooltip "Not built: waiting for Shell 1".
- likely match: amber exclamation circle; tooltip "Check: an edge was matched by likeness"; a "Check" link opens DLG-MODEL-01.
- being edited: the step has an amber frame while the banner is shown.
- pictures pending: the old picture stays with a small spinner until the new one is ready.
- too many steps to fit: the bar scrolls sideways and keeps the selected step in view.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Step item | one per step of the active part, left to right in build order | shows the tool icon, the name ("Fillet 2") and the key value ("r_top = 12"); a double-click on the name in the properties panel renames it. |
| Step picture | off-screen render of the part just after the step, about 160 × 110 px, 3/4 view from front-right-top | above the name when pictures are shown; the step's change is orange. |
| Rollback bar | vertical handle after the last built step | drag it between steps, or use Roll to end (the arrow at its top). |
| Suppressed item | step with Suppress on | grey, name struck through, tooltip "Suppressed · right-click to switch on". |
| Partly free dot | blue dot at the corner of a step whose sketch still has free directions | tooltip "Sketch 1 is partly free". |
| Hover preview | enlarged picture of the hovered step in the viewport's lower-right corner, above the status pill | has a "Split view (V)" button and the line "Click the step to roll back to it". |
| Show pictures / Hide pictures | follows the toolbar's picture setting | expanded cards or compact chips. |
| Dependency marks | small link icon on steps that depend on the hovered one | shown only while hovering. |
| Context menu | on a step | Edit, Rename, Suppress / Switch on, Roll back to here, Delete. |

</div>

**Entry and exit.**

- click a step → the history rolls back to it; click Roll to end → the finished part.
- hover a step for half a second → E6; moving away hides it; the model in the viewport does not change.
- double-click a step → its panel or sketch opens for editing (SCR-MODEL-04).
- right-click a face in the viewport ▸ Edit → a list of the steps that made the face, newest first, each with its key value ("Fillet 2 — r_top", "Extrude 1 — height", "Sketch 1"); a click opens one.
- drag a step → an insertion bar follows; it is red where the step cannot go, and releasing there does nothing; the hint bar names the dependency.
- V with a step hovered or selected → Split view (SCR-MODEL-03).
- Delete on a step that others use → "Fillet 2 uses Extrude 1. Delete it anyway?" with Delete, Suppress instead, Cancel.

### SCR-MODEL-03 Split view { #scr-model-03 }

**Kind:** — · **Use cases:** [UC-MODEL-03](#uc-model-03) · **Status:** draft

**Purpose.** Split view compares one step with the finished part. The left side can be looked at and measured but not changed: changing history always goes through the editing banner, so there is one way to do it.

**Mockup.** _To draw._

**States.**

- opened: the panes are equal in width and start with the camera of the single view.
- step not built: the left pane shows the last built state before it and the line "Shell 1 could not be built".
- last step chosen: both panes show the same model; the left one still marks its change in orange.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Left pane | the part after the chosen step, with that step's change in orange | label "Step 4 of 7 · Shell 1"; read-only. |
| Right pane | the part at the end of the history | label "Finished part". |
| "Cameras linked" chip | between the panes | click to unlink; then it reads "Cameras separate". |
| "Close split (V)" button | top right of the right pane | returns to the single view. |

</div>

**Entry and exit.**

- entry: V, or Split view on the hover preview; the same key closes it.
- orbit, pan, zoom, section and measure work in both panes; while the cameras are linked, moving one moves the other.
- click another step in the History bar → the left pane changes to it; the history is not rolled back.
- click a face in the left pane → the step that made it opens for editing through the normal banner.
- Esc closes the split view when no tool is active.

### SCR-MODEL-04 Editing banner and Used by strip { #scr-model-04 }

**Kind:** — · **Use cases:** [UC-MODEL-03](#uc-model-03), [UC-MODEL-04](#uc-model-04) · **Status:** draft

**Purpose.** The amber banner is the one sign that the member is in the past. The strip under the toolbar shows what is built on the open sketch, so that no one has to search the history for it.

**Mockup.** _To draw._

**States.**

- nothing after it: the last step is edited → no banner and no strip.
- broken step: its chip is red with a warning triangle and the reason beside it ("wall thicker than the part"); steps after it are grey.
- rebuilding: a small spinner on the chips being rebuilt; the last good solid stays visible.
- on release: after a rebuild of more than about 1 s → the hint bar says "Large part: it rebuilds when you let go".
- At this step: the part as it was before the later steps; E6 is hidden.
- more chips than fit: the strip ends in "+3", which opens the full list.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Amber banner | above the viewport while a step before the end is edited | "Editing step 3 of 9 · Sketch 1". |
| Back to latest | button in the banner | finishes the edit and returns to the end of the history. |
| Result / At this step | two-way switch in the banner, only for a sketch that feeds later steps | Result is the default. |
| Used by strip | under the toolbar while such a sketch is open | chips of the steps built on the sketch, in build order: "Extrude 1 › Fillet 2 › Shell 1". |
| Chip | one step | its name; a click opens the step's panel and the sketch stays open behind it. |
| Old outline | dashed lines of the faces that changed since the sketch was opened | visible until the sketch is finished. |

</div>

**Entry and exit.**

- entry: double-click a step (SCR-MODEL-02), right-click a face ▸ Edit, or a face in Split view.
- exit: Back to latest, or Finish sketch when the sketch was opened from the end; the banner disappears.
- dragging in the sketch never waits for the solid.
- hover a red chip → the full reason and "Fix", which opens DLG-MODEL-01.

### SCR-MODEL-05 Extrude and Push-pull { #scr-model-05 }

**Kind:** — · **Use cases:** [UC-MODEL-01](#uc-model-01) · **Status:** draft

**Purpose.** One panel serves Extrude and Push-pull. On a sketch region it makes a new solid; on a face of a body it moves that face. All tools of the Model tab share its frame: fields in the right panel, the main value floating in the viewport, OK and Cancel in the same place.

**Mockup.** _To draw._

**States.**

- nothing picked: the hint bar asks "Click a closed region or a flat face"; the panel shows no fields.
- cut: the ghost is the removed volume and the value has a cut icon.
- cannot be built: red ghost, and the reason under the field, for example "Taper too steep: the sides meet before 26 mm".
- ghost pending: the last ghost stays until the next is ready.
- matching regions: a card beside the pointer, "Select the matching one too?", with Yes and No.
- cut without contact: "Nothing to cut here · Turn the direction round".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Profile | picked regions or faces | "2 regions", with a cross to clear. |
| Distance | value field; "To face" beside it | accepts numbers, units, expressions and =name. |
| Direction | One side, Symmetric, Two distances | Two distances adds a second field. |
| Start | On the sketch, or Offset with a value | offset from the sketch plane or the picked face. |
| Taper | angle, default 0° | + leans the sides in, − leans them out. |
| Operation | New body, Join, Cut, Intersect | preselected from the drag direction and shown by its icon on the value. |
| Socket | section with "Part it holds", Depth and Fit | empty by default. |
| Arrow and floating value | on the region in the viewport | drag, or type to replace the value. |
| Ghost | dashed translucent blue shape of the result | follows every input. |
| OK and Cancel | at the bottom of the panel, always in the same place | Enter and Esc. |

</div>

**Entry and exit.**

- entry: E, or Push-pull or Extrude on the toolbar, with a region or face selected.
- Tab moves to the next field; typing replaces the value; clicking empty space never commits.
- dragging into the body switches Join to Cut; dragging out switches back; an operation picked by hand is not changed by dragging.
- Enter or OK commits and selects the new step; Esc cancels the tool.

### SCR-MODEL-06 Fillet and Chamfer { #scr-model-06 }

**Kind:** — · **Use cases:** [UC-MODEL-06](#uc-model-06) · **Status:** draft

**Purpose.** One panel for rounds and bevels. Edges are gathered in lettered groups, and each group has one value.

**Mockup.** _To draw._

**States.**

- empty: "Click the edges to round".
- too large: the edges concerned are red and the card reads "Too large for this edge · Try 1.5 mm".
- cannot be built at any size: "This edge cannot be rounded · Use a chamfer instead".
- last edge of a group removed: the group disappears and the letters of the others stay.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Group row | letter, colour, number of edges, value | "A · 8 edges · r_top = 12"; click to make it the active group. |
| Add group | button | starts the next letter; edges picked next go to it. |
| Same as | per group: another group or a parameter | shows "= A" and locks the value. |
| Tangent chain | switch, on by default | picks edges that meet smoothly together. |
| Inside corners | button | picks every inside edge of the body into the active group. |
| Corners | Standard or Smooth blend | Fillet only. |
| Type | Equal distance, Two distances, Distance + angle | Chamfer only; the second and third add a field. |
| Flip side | button | Chamfer only; swaps which face gets the first value. |
| Edge badges | group letter on each picked edge in the viewport | drag a badge to move its edge to another group. |

</div>

**Entry and exit.**

- entry: F for Fillet, C for Chamfer (outside a sketch); double-click an edge to take its whole loop; Shift adds.
- clicking a picked edge again removes it from its group.
- switching between Fillet and Chamfer keeps the edges and groups.

### SCR-MODEL-07 Shell and Draft { #scr-model-07 }

**Kind:** — · **Use cases:** [UC-MODEL-07](#uc-model-07) · **Status:** draft

**Purpose.** The section opens on its own because a hollow body looks solid from outside.

**Mockup.** _To draw._

**States.**

- nothing picked for Shell: the ghost is a closed hollow body, with the hint "Click the faces to leave open".
- wall too thick: red ghost, the thinnest place marked, "Wall too thick here · Try 2.4 mm".
- draft not possible on a face: that face is red, "This face cannot lean this way".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Wall | value | accepts =name. |
| Faces to open | picked faces | "1 face". |
| Side | Inside or Outside | Inside by default. |
| Layers | 1, or "2: outer + liner" | 2 adds Gap, Liner and Ribs (number). |
| Section preview | cut view that opens by itself | shows the wall, the gap and the liner with their sizes. |
| Draft faces | picked faces | Draft only. |
| Angle | value, default 2° | Draft only. |
| Pull direction | arrow on a picked face or plane | Draft only; click it to turn it round. |

</div>

**Entry and exit.**

- entry: Shell or Draft on the toolbar with a body or faces selected.
- closing the panel restores the view that was there before the section opened.

### SCR-MODEL-08 Hole { #scr-model-08 }

**Kind:** — · **Use cases:** [UC-MODEL-08](#uc-model-08) · **Status:** draft

**Purpose.** The member chooses what goes in the hole. The numbers are always visible, so the member can check them, and locked unless Custom is chosen.

**Mockup.** _To draw._

**States.**

- no position: "Click a face, a sketch point or a round edge".
- off the face: the ghost is red, "This hole misses the part".
- too deep for a blind hole: amber, "Breaks through the other side"; OK still works.
- modelled thread finer than the printer can make: amber, "This thread may not print: use a heat-set insert".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Type | Simple, Counterbore, Countersink, Tapped, Heat-set insert, Slot | picture of the section beside each. |
| Screw or insert | list of sizes from the library | fills in the diameters; "Custom" unlocks them. |
| Sizes | diameter, head, depth of head | shown for every type, editable only with Custom. |
| Depth | value, or Through | Through is the default for Simple. |
| Position | X and Y from the face's origin, sketch points, or "Centred on" a round edge | several positions make one step. |
| Thread | Shown only, or Modelled | Tapped only; Shown only is the default. |
| Slot | Length (±) and Direction | Slot only. |
| Pattern from a part | a library part's hole pattern | places all holes of that pattern. |

</div>

**Entry and exit.**

- entry: H, with or without a face selected.
- changing the type keeps the position and, where the size exists for it, the screw.

### SCR-MODEL-09 Fit { #scr-model-09 }

**Kind:** — · **Use cases:** [UC-MODEL-08](#uc-model-08) · **Status:** draft

**Purpose.** Fits are chosen by feel. The number comes from the printer and stays visible.

**Mockup.** _To draw._

**States.**

- no printer chosen: E7 reads "Built-in default · Choose a printer".
- no part picked: "Click the part that goes in".
- shared printer profile that the member may not change: E6 offers "Save for this project only".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Part that goes in | picked part or body | its size is shown: "608 bearing · Ø22". |
| Fit | Clearance, Running, Slip, Press | each with its feel ("Slides in by hand") and its value ("printer.slip = 0.2"). |
| Result | the size that will be made | "Ø21.95". |
| Gap section | magnified section of the gap with its size | opens by itself when a fit is chosen; can be closed. |
| Test fit | button | makes a ring or peg with the same fit and opens it for printing. |
| "Which one fitted?" | row of the test sizes after printing | saves the picked value to the printer. |
| Source line | where the value comes from | "From Prusa MK4 · tested 3 May" or "Default, not tested on this printer". |

</div>

**Entry and exit.**

- entry: Fit on the toolbar or on the menu of a hole, socket or inserted part; also the Fit field of Extrude ▸ Socket and Edge profile.
- saving a test result updates every use of that fit in the project, and the hint bar says how many ("6 places updated").

### SCR-MODEL-10 Split, Lip and Two-part enclosure { #scr-model-10 }

**Kind:** — · **Use cases:** [UC-MODEL-07](#uc-model-07) · **Status:** draft

**Purpose.** Split divides a body; the enclosure runs the whole sequence for a case. Both use the same fields for joining the halves.

**Mockup.** _To draw._

**States.**

- the plane misses the body: red plane, "The plane does not cross this body".
- no room for pins: the pins concerned are red, "Not enough material for this pin · Move it or use a smaller one".
- enclosure preview: the upper half is lifted so that the lip can be seen.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Bodies | picked bodies | bodies that share a shell are offered together: "Outer + liner, both". |
| Split at | plane or flat face, with an offset | the plane starts in the middle of the body and can be dragged. |
| Join with | None, Alignment pins, Dovetails, Screw bosses | pins and bosses can be used together. |
| Number and size | of pins, dovetails or bosses; screw size for bosses | defaults 3 pins and M2 bosses. |
| Clearance | fit name and value | from the printer. |
| Enclosure: Wall | value | Two-part enclosure only. |
| Enclosure: Split at | height | Two-part enclosure only. |
| Enclosure: Lip | Lip and groove with Clearance; which half carries the lip | Two-part enclosure only. |
| Lip tool | Body with lip, Body with groove, Clearance | for two bodies that are already split. |

</div>

**Entry and exit.**

- entry: Split, Lip or Two-part enclosure on the toolbar.
- pins and bosses can be dragged along the cut face.
- committing the enclosure adds a group "Two-part enclosure" to the history with Shell, Split and Lip inside it.

### SCR-MODEL-11 Pattern, Mirror and Combine { #scr-model-11 }

**Kind:** — · **Use cases:** [UC-MODEL-09](#uc-model-09) · **Status:** draft

**Purpose.** Copies are always equal to the original. Mirror says what it does in its tooltip, because members expected more from it than a mirror image.

**Mockup.** _To draw._

**States.**

- count 0: no copies and no original; the step stays in the history, marked "0 copies".
- count 1: only the original.
- copies that miss the body: those copies are amber, "2 copies do not touch the part".
- bodies that do not touch when merged: "These bodies do not touch, so they stay separate".
- no motor holes on the copy: E11 is grey with "Works on a copy of a motor mount".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Items | picked steps or bodies | "Cell (body)". |
| Kind | Linear, Circular, Along path | changes the fields below. |
| Linear | Direction 1 and 2, each with Count and Spacing | the second direction is off by default. |
| Circular | Axis, Count, Angle (360° by default) | equal spacing over the angle. |
| Along path | Path, Count, Keep upright or follow the path | — |
| Spacing | a value, or Fit evenly | Fit evenly needs a length: the body's inside or a picked edge. |
| Merge into one body | tick box | for bodies. |
| Mirror plane | plane, flat face, or a part's Mid-plane | Mirror only. |
| Keep linked | switch, on by default | Mirror only. |
| Combine | Body, Other bodies, Join / Cut / Intersect, Keep the other bodies | Combine only. |
| Make this an idler end | menu item on a mirrored copy | asks for the slot length, default 10 mm. |
| Mirror tooltip | on the tool | "Makes a matching copy on the other side". |

</div>

**Entry and exit.**

- entry: P for Pattern; Mirror and Combine on the toolbar.
- in the viewport each copy has a dot; a click on the dot skips that copy.

### SCR-MODEL-12 Edge profile { #scr-model-12 }

**Kind:** — · **Use cases:** [UC-MODEL-10](#uc-model-10) · **Status:** draft

**Purpose.** Pick a profile, pick the edges. The path and the corners are worked out by the tool.

**Mockup.** _To draw._

**States.**

- no profile yet: "Pick a profile sketch, or sketch a new one".
- open profile: "This profile is open: close it or use Sweep".
- profile too wide for a corner: the corner is red, "Profile too wide for this corner".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Profile | a sketch, or one of the recent profiles with a picture | "Sketch a new one" opens a sketch across the first edge. |
| Edges | picked edges | a tangent chain is picked together. |
| Operation | Cut, Join, New body | Cut by default. |
| Fit | None, Clearance, Running, Slip, Press | for shapes that must match another. |
| Upside down and Other side | two buttons | turn the profile over or to the other side of the edge. |
| Inset | value, default 0 | moves the profile away from the edge. |

</div>

**Entry and exit.**

- entry: Edge profile on the Model toolbar, or the search.
- the ghost appears with the first edge and grows with each further edge.

### SCR-MODEL-13 Revolve, Sweep and Loft { #scr-model-13 }

**Kind:** — · **Use cases:** [UC-MODEL-10](#uc-model-10) · **Status:** draft

**Purpose.** Three tools with one layout: a profile, and what guides it.

**Mockup.** _To draw._

**States.**

- missing input: the hint bar asks for the next pick ("Now click the axis").
- profile crosses the axis: red ghost, "The profile crosses the axis".
- path too tight: red at the bend, "The path bends more tightly than the profile allows".
- loft profiles twisted: lines between matching points are shown and can be dragged.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Profile | picked region | Loft takes two or more, in order, and they can be reordered in a list. |
| Axis | a sketch line or an edge | Revolve only. |
| Angle | 360° by default | Revolve only; drag the arrow or type. |
| Path | connected lines, arcs or splines, or edges | Sweep only. |
| Profile along the path | Follow the path, or Keep upright | Sweep only. |
| Follow face | switch with a face picker | Sweep only; keeps the profile on a curved face. |
| Circle Ø | quick round profile without a sketch | Sweep only. |
| Guide curves | optional | Loft only. |
| Operation | New body, Join, Cut, Intersect | as for Extrude. |

</div>

**Entry and exit.**

- entry: R for Revolve outside a sketch; Sweep and Loft on the toolbar or in the search.

### SCR-MODEL-14 Text, artwork and scales { #scr-model-14 }

**Kind:** — · **Use cases:** [UC-MODEL-11](#uc-model-11) · **Status:** draft

**Purpose.** One tool puts lettering, drawings and rulers on a face. The fence scale is ready-made, because members set the direction wrong when they built it themselves.

**Mockup.** _To draw._

**States.**

- empty: "Type text, or drop an SVG or DXF file on a face".
- file cannot be read: "This file has no outlines HackCAD can use", with the reason.
- lettering too fine for the printer or bit: amber, "Lines thinner than 0.4 mm may not print".
- runs over the edge: amber outline, "Runs over the edge of the face".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Source | Text, a drawing file, a sketch, or a scale | a file can be dropped on a face. |
| Text, Font, Height | fields | Text only. |
| Width | value; the height follows | drawing files only; starts at the size stored in the file. |
| Result | Emboss (raise) or Engrave (sink) | with Height or Depth. |
| Position | centred on the face, or dragged; angle | snaps to the middle of the face. |
| Scale | Length, Tick every, Number every, Zero point, Direction | scales only. |
| Fence scale | preset | two rules front to back, one at each end of the fence, zero at the clicked bit opening, readable from the front. |
| Left-right rule | tick box, off by default | Fence scale only. |
| File report | after a drop | "14 closed outlines · 2 open", with Show and "Close gaps under 0.01 mm". |

</div>

**Entry and exit.**

- entry: Text or Engrave on the toolbar, or dropping a file.
- a double-click on the step reopens the text for editing.

### SCR-MODEL-15 Print features { #scr-model-15 }

**Kind:** — · **Use cases:** [UC-MODEL-12](#uc-model-12) · **Status:** draft

**Purpose.** Four small mechanisms with one layout: what is joined, how it moves, and the gap.

**Mockup.** _To draw._

**States.**

- one body picked: the hint bar says "Now click the body it moves against".
- too thin: red ghost, "Thinnest this printer can make is 0.4 mm".
- no room for the travel: red ghost, "The spring needs 12 mm more room for this travel".
- opening not closed: "Pick the edge of a closed opening".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Snap fit | Body with hook, Body with catch, Number, Width, Overlap, Clearance | hooks are placed along the shared edge and can be dragged. |
| Living hinge | Body 1, Body 2, Thickness, Gap | the strip spans the edge the bodies share. |
| Spring | Moving body, Fixed body, Type "Zigzag flexure", Turns, Travel, Clearance | shown compressed and released. |
| Diffuser | Opening edge, Thickness, Inset, Material | makes a new translucent body. |
| Why line | one sentence under each suggested value | "0.4 mm: print-in-place gap for this printer". |
| Test fit | button beside Clearance | as in SCR-MODEL-09. |

</div>

**Entry and exit.**

- entry: the Print features group on the toolbar.
- dragging in the viewport moves hooks or the spring along the edge.

## UX requirements

### UXR-MODEL-001 Every tool works the same way { #uxr-model-001 }

Members learn the cycle once. A tool that behaves differently is a bug, even if it is convenient by itself.

| | Statement |
|---|---|
| C1 | Every solid tool MUST follow select, preview, commit: a ghost on the first valid input, Enter or OK to commit, Esc to cancel. |
| C2 | A tool started without a fitting selection MUST ask for the pick in the hint bar and MUST NOT open an empty dialog. |
| C3 | OK and Cancel MUST be in the same place in every tool's panel, and clicking empty space MUST NOT commit. |
| C4 | Every number field MUST accept a number, a unit, an expression and =name. |
| V1 | The same scripted sequence (start without a selection, pick, type, Esc; then again with Enter) passes for every tool of the Model toolbar. |

### UXR-MODEL-002 Problems are shown where they are { #uxr-model-002 }

The wording never uses kernel terms. "The radius is larger than the wall beside this edge" is right; "BRep builder failed" is not.

| | Statement |
|---|---|
| C1 | A failed or doubtful step MUST be marked on the step itself and MUST NOT open a window that has to be closed. |
| C2 | Every failure text MUST name the step, give the cause in one plain sentence and offer at least one action. |
| C3 | Each state (failed, not built, likely match, suppressed, being edited) MUST have a cue besides colour. |
| C4 | A match that HackCAD guessed MUST stay marked until the member confirms or replaces it. |
| V1 | Each state is recognisable in a greyscale screenshot, and no failure in the recovery scripts opens a modal window. |

### UXR-MODEL-003 One meaning per colour in history { #uxr-model-003 }

Colours in the history repeat the app's general colour roles, so a red step and a red sketch mean the same thing: something disagrees.

| | Statement |
|---|---|
| C1 | Orange fill MUST mean "changed by this step" and nothing else in history pictures and Split view. |
| C2 | Amber MUST mark the step being edited and warnings; red MUST mark failure; grey MUST mark steps that are not built or suppressed. |
| C3 | Pictures of one part MUST share direction and scale. |
| V1 | A part with one step in each state shows each colour with only its own meaning, in the light and the dark theme. |
