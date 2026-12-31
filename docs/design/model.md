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
- **2b** the part is slow to rebuild → the sketch still follows the pointer; the solid is rebuilt in the background and only the newest result is shown; when one rebuild takes longer than 1 s it is rebuilt when the pointer is let go and the hint bar says so (not built yet).
- **3a** another step needs changing → clicking its chip in the Used by strip finishes the sketch and opens that step's panel; the sketch opens again when the panel closes, as one tool works at a time.

**Postconditions and record.** The sketch and the part are changed; the old outline disappears when the sketch is finished.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-05 Reorder or switch off a step { #uc-model-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-02](#scr-model-02) | [FL-MODEL-05](#fl-model-05) |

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
| All personas | — | — | [SCR-MODEL-06](#scr-model-06) | [FL-MODEL-06](#fl-model-06) |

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
| All personas | — | — | [SCR-MODEL-07](#scr-model-07), [SCR-MODEL-10](#scr-model-10) | [FL-MODEL-07](#fl-model-07) |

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
| All personas | — | — | [SCR-MODEL-11](#scr-model-11) | [FL-MODEL-08](#fl-model-08) |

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
| All personas | — | — | [SCR-MODEL-12](#scr-model-12), [SCR-MODEL-13](#scr-model-13) | [FL-MODEL-09](#fl-model-09) |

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
| All personas | — | — | [SCR-MODEL-14](#scr-model-14) | [FL-MODEL-10](#fl-model-10) |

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

- **1a** the artwork has open outlines → the panel counts them, such as "14 closed outlines · 2 open", with "Show" and "Close gaps under 0.01 mm".
- **1b** the text does not fit on the face → amber outline and "Runs over the edge of the face."; Enter still works.

**Postconditions and record.** The face carries the shape as one step, and the text and size stay editable.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-12 Add a clip, hinge, spring or light window { #uc-model-12 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-15](#scr-model-15) | [FL-MODEL-11](#fl-model-11) |

**Serves.** [F-FEAT-12](../definition/features/feat.md#f-feat-12-print-features-snap-fit-living-hinge-diffuser-lip) · **Satisfies.** F-FEAT-12.AC1, F-FEAT-12.AC2, F-FEAT-12.AC3, F-FEAT-12.AC4

**Goal.** A printed mechanism or window with the right gaps.

**Preconditions.**

1. Two bodies, or a body with an opening, exist in a printed part.

**Trigger.** The member clicks the Print features tool on the 3D-print toolbar.

**Main success scenario.**

1. Under Make, the member picks Snap fit, Living hinge, Spring or Diffuser (SCR-MODEL-15).
2. The member picks the two bodies, or the edge of the opening.
3. The member checks the few values, which are filled in from the printer, and presses Enter.

**Alternatives and exceptions.**

- **3a** a section is thinner than the printer can make → red ghost and "Thinnest this printer can make is 0.4 mm".
- **3b** the gap has not been tried on this printer → Test fit beside Clearance opens the Fit tool to print test pieces (SCR-MODEL-09).

**Postconditions and record.** Both bodies have matching geometry in one step.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-13 Name a sketch or a part { #uc-model-13 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-01](#scr-model-01), [SCR-SKETCH-06](sketch.md#scr-sketch-06), [SCR-SKETCH-02](sketch.md#scr-sketch-02), [SCR-MODEL-02](#scr-model-02) | [FL-MODEL-12](#fl-model-12) |

**Serves.** [F-APP-6](../definition/features/app.md#f-app-6-names-for-parts-sketches-and-steps) · **Satisfies.** F-APP-6.AC1, F-APP-6.AC2, F-APP-6.AC3, F-APP-6.AC4, F-APP-6.AC5, F-APP-6.AC6

**Goal.** Call a sketch or a part by what it is, such as "Hinge holes" or "Lid", and find it again by that name.

**Preconditions.**

1. The project has a part or a sketch, with the name HackCAD gave it ("Part 1", "Sketch 4").

**Trigger.** The member double-clicks the name of the sketch or part in the model tree or the Sketches tab (SCR-MODEL-01.E1, SCR-SKETCH-06.E3).

**Main success scenario.**

1. The name turns into a field with the whole name selected (SCR-MODEL-01.I6).
2. The member types the new name and presses Enter; the field closes and the row shows the new name.
3. The new name stands at once in the Sketches tab, the history bar (SCR-MODEL-02.E1), the sketch's label in the 3D view (SCR-MODEL-01.E7) and the Name field of Properties.

**Alternatives and exceptions.**

- **2a** the name is empty, or another part (for a part) or another sketch or step of the project already has it → the field stays open with the reason under it, such as "Another sketch is called Hinge holes", and Enter does nothing until it is changed; Esc keeps the old name.
- **2b** the member presses Esc or clicks elsewhere → the old name stays.
- T1 — the member clicks the part's arrow instead → the part opens or closes as before, and no field appears.
- T1 — the sketch is open, or selected → the member types the name into the Name field at the top of Properties, above its constraints (SCR-SKETCH-02.E7), and Enter or leaving the field keeps it.
- **3a** the member undoes → the old name comes back everywhere in one step.
- T1 — the member wants to edit the sketch, not rename it → Enter on its row, or Edit sketch in the row's right-click menu, opens it (SCR-MODEL-01.I4).

**Postconditions and record.** The sketch or part has the member's name everywhere it is named; the rename is one undo step.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-MODEL-14 Step through a part's history { #uc-model-14 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-MODEL-02](#scr-model-02), [SCR-MODEL-01](#scr-model-01), [SCR-SHELL-06](shell.md#scr-shell-06), [DLG-SHELL-03](shell.md#dlg-shell-03) | [FL-MODEL-13](#fl-model-13) |

**Serves.** [F-VIEW-1](../definition/features/view.md#f-view-1-3d-viewport-view-cube-standard-views) · **Satisfies.** F-VIEW-1.AC17, F-VIEW-1.AC18, F-VIEW-1.AC19

**Goal.** Go from one step of a part to another and see, each time, what that step drew or changed, from the angle the member chose.

**Preconditions.**

1. A part of several steps is open in the Model workspace, and the member has turned and zoomed the 3D view to their liking.

**Trigger.** The member clicks a step in the history bar (SCR-MODEL-02.E1), or moves to it with the arrow keys there.

**Main success scenario.**

1. The history rolls back to the step and its shape shows (SCR-MODEL-02.I1).
2. The view glides, in about a fifth of a second, until what the step drew or changed is in the middle of the 3D view, seen from the same direction (SCR-SHELL-06.I17, SCR-SHELL-06.S8).
3. The member clicks the next step; its shape shows and the view glides to it in the same way.

**Alternatives and exceptions.**

- **2a** what the step drew or changed is already near the middle and inside the view with room around it → the view does not move.
- **2b** it is too large to fit with room around it → the view also moves back, just far enough; it never comes closer by itself.
- **2c** the system asks for less motion → the view jumps there at once (SCR-SHELL-06.S3).
- T1 — the member picks the step's row in the model tree instead (SCR-MODEL-01.I2), drags the rollback bar after it, or chooses Roll to end → the same glide, to the step, or to the finished part after Roll to end.
- **2d** the member starts turning or moving the view during the glide → the glide stops where it is and the member's move goes on.
- **2e** the member turned the automatic move off (DLG-SHELL-03.E7) → the view stays where it is; Shift+F brings the step into view when wanted (SCR-SHELL-06.I18).
- **3a** the step is already chosen and the member wants it centred again, or the view was moved since → Shift+F, or View ▸ Bring into view, centres it even when it is near the middle (SCR-SHELL-06.I18).

**Postconditions and record.** What the chosen step drew or changed is in the middle of the view, nothing of it is cut off by the edge, and the direction of view is the member's own; nothing is recorded in the project.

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

### FL-MODEL-05 Reorder or switch off a step { #fl-model-05 }

Use case [UC-MODEL-05](#uc-model-05) · screens [SCR-MODEL-02](#scr-model-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member right-clicks or drags a step in the History bar (SCR-MODEL-02)"])
  N2["The member chooses Suppress; the step turns grey with a strike-through and…"]
  N3{"later steps need the suppressed step?"}
  N4["The member drags another step to a new place; a bar shows where it will land"]
  N5{"the place is before something the step depends on?"}
  N6["The member releases it; the part is rebuilt in the new order"]
  N7(["The new order or the suppressed state is stored in the project and can be…"]):::done
  N8(["they turn red, and the coach offers to switch it on again"]):::done
  N9(["the bar turns red and the hint bar says 'Fillet 2 needs an edge made by…"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N8
  N3 -- "no" --> N4
  N4 --> N5
  N5 -- "yes" --> N9
  N5 -- "no" --> N6
  N6 --> N7
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MODEL-06 Round and bevel edges { #fl-model-06 }

Use case [UC-MODEL-06](#uc-model-06) · screens [SCR-MODEL-06](#scr-model-06)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member presses F (Fillet) or C (Chamfer)"])
  N2["The member clicks an edge; the whole smooth chain is picked as group A…"]
  N3{"all inside corners are wanted?"}
  N4{"only one edge of a chain is wanted?"}
  N5["The member types the radius, or =name"]
  N6{"the radius is too large?"}
  N7["The member clicks Add group and picks more edges as group B"]
  N8{"B must equal A?"}
  N9["The member presses Enter; one step appears in the history"]
  N10{"three rounds meet in a pinched corner?"}
  N11(["One step holds all groups; each value can be edited or named later"]):::done
  N12(["the member clicks 'Inside corners'"]):::done
  N13(["the member switches 'Tangent chain' off"]):::done
  N14(["red ghost and 'Too large for this edge · Try 1.5 mm'"]):::done
  N15(["the member sets 'Same as A'"]):::done
  N16(["the member sets Corners to 'Smooth blend' first"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N12
  N3 -- "no" --> N4
  N4 -- "yes" --> N13
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N14
  N6 -- "no" --> N7
  N7 --> N8
  N8 -- "yes" --> N15
  N8 -- "no" --> N9
  N9 --> N10
  N10 -- "yes" --> N16
  N10 -- "no" --> N11
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MODEL-07 Hollow a body or make a two-part case { #fl-model-07 }

Use case [UC-MODEL-07](#uc-model-07) · screens [SCR-MODEL-07](#scr-model-07), [SCR-MODEL-10](#scr-model-10)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Shell, Draft, Split or Two-part enclosure"])
  N2["For Shell, the member clicks the faces to leave open and types the wall…"]
  N3{"two layers are wanted?"}
  N4{"the wall is too thick?"}
  N5["For Draft, the member picks the walls, the angle and the pull direction"]
  N6["For Split, the member picks the body and the plane, and chooses pins…"]
  N7{"the plane misses the body?"}
  N8["For Two-part enclosure, the member types Wall, Split at and Lip clearance in…"]
  N9["For halves that are already split, the member clicks Lip and picks the two…"]
  N10(["The steps are in the history; the two-part enclosure is one group whose parts…"]):::done
  N11(["Layers '2: outer + liner' adds Gap, Liner and Ribs"]):::done
  N12(["red ghost, 'Wall too thick here · Try 2.4 mm', with the thin place marked"]):::done
  N13(["'The plane does not cross this body'"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N11
  N3 -- "no" --> N4
  N4 -- "yes" --> N12
  N4 -- "no" --> N5
  N5 --> N6
  N6 --> N7
  N7 -- "yes" --> N13
  N7 -- "no" --> N8
  N8 --> N9
  N9 --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MODEL-08 Repeat, mirror and combine { #fl-model-08 }

Use case [UC-MODEL-09](#uc-model-09) · screens [SCR-MODEL-11](#scr-model-11)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member selects it and clicks Pattern or Mirror"])
  N2["The member chooses Linear, Circular or Along path and types the counts and…"]
  N3{"the copies should fill the space?"}
  N4["The member ticks 'Merge into one body' if the copies belong together, and…"]
  N5["For Mirror, the member picks a plane or a part's 'Mid-plane'; 'Keep linked'…"]
  N6{"the copy is a motor mount that should hold an idler?"}
  N7{"the plane lies inside the body and Merge is on?"}
  N8(["One step holds the copies; changing the original changes them"]):::done
  N9(["Spacing 'Fit evenly'"]):::done
  N10(["right-click the copy ▸ 'Make this an idler end'"]):::done
  N11(["the result is one symmetrical body"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N9
  N3 -- "no" --> N4
  N4 --> N5
  N5 --> N6
  N6 -- "yes" --> N10
  N6 -- "no" --> N7
  N7 -- "yes" --> N11
  N7 -- "no" --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MODEL-09 Run a profile around edges { #fl-model-09 }

Use case [UC-MODEL-10](#uc-model-10) · screens [SCR-MODEL-12](#scr-model-12), [SCR-MODEL-13](#scr-model-13)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Edge profile, or Sweep, Revolve or Loft"])
  N2["The member picks the profile, then the edges (SCR-MODEL-12); the ghost runs…"]
  N3{"the profile does not touch the first edge?"}
  N4["The member sets Operation to Cut, Join or New body, and a Fit if the shape…"]
  N5{"an inside corner is tighter than the profile?"}
  N6["The member presses Enter"]
  N7["For a free path, an axis or a second profile, the member uses Sweep, Revolve…"]
  N8(["The edges carry the profile; redrawing it changes every place where it is used"]):::done
  N9(["HackCAD moves it to the edge and shows the point used for the alignment"]):::done
  N10(["red ghost at that corner, 'Profile too wide for this corner'"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N9
  N3 -- "no" --> N4
  N4 --> N5
  N5 -- "yes" --> N10
  N5 -- "no" --> N6
  N6 --> N7
  N7 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MODEL-10 Put lettering, artwork or a scale on a part { #fl-model-10 }

Use case [UC-MODEL-11](#uc-model-11) · screens [SCR-MODEL-14](#scr-model-14)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Text or Engrave, or drops an SVG or DXF file on a face"])
  N2["The member types the text, or the width of the artwork (SCR-MODEL-14)"]
  N3{"the artwork has an open outline?"}
  N4{"the text does not fit on the face?"}
  N5["The member picks Emboss or Engrave and the height or depth"]
  N6["For a scale, the member picks 'Scale' or 'Fence scale' and clicks the zero…"]
  N7["The member presses Enter"]
  N8(["The face carries the shape as one step, and the text and size stay editable"]):::done
  N9(["the panel counts the open outlines, with 'Show' and 'Close gaps under 0.01 mm'"]):::done
  N10(["amber outline and 'Runs over the edge of the face.'; Enter still works"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N9
  N3 -- "no" --> N4
  N4 -- "yes" --> N10
  N4 -- "no" --> N5
  N5 --> N6
  N6 --> N7
  N7 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MODEL-11 Add a clip, hinge, spring or light window { #fl-model-11 }

Use case [UC-MODEL-12](#uc-model-12) · screens [SCR-MODEL-15](#scr-model-15)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Click the Print features tool on the 3D-print toolbar"])
  N2["Under Make, pick Snap fit, Living hinge, Spring or Diffuser"]
  N3["The member picks the two bodies, or the edge of the opening"]
  N4["The member checks the few values, which are filled in from the printer, and…"]
  N5{"a section is thinner than the printer can make?"}
  N6{"no test piece has been printed for this printer?"}
  N7(["Both bodies have matching geometry in one step"]):::done
  N8(["red ghost and 'Thinnest this printer can make is 0.4 mm'"]):::done
  N9(["Test fit beside Clearance opens the Fit tool to print test pieces"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 --> N5
  N5 -- "yes" --> N8
  N5 -- "no" --> N6
  N6 -- "yes" --> N9
  N6 -- "no" --> N7
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MODEL-12 Name a sketch or a part { #fl-model-12 }

Use case [UC-MODEL-13](#uc-model-13) · screens [SCR-MODEL-01](#scr-model-01), [SCR-SKETCH-06](sketch.md#scr-sketch-06), [SCR-SKETCH-02](sketch.md#scr-sketch-02), [SCR-MODEL-02](#scr-model-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member double-clicks the name of the sketch or part in the model tree or…"])
  N2["The name turns into a field with the whole name selected (SCR-MODEL-01.I6)"]
  N3["The member types the new name and presses Enter; the field closes and the row…"]
  N4{"the name is empty, or another part (for a part) or another sketch or step of…?"}
  N5{"the member presses Esc or clicks elsewhere?"}
  N6["The new name stands at once in the Sketches tab, the history bar…"]
  N7{"the member undoes?"}
  N8(["The sketch or part has the member's name everywhere it is named; the rename…"]):::done
  N9(["the field stays open with the reason under it, such as 'Another sketch is…"]):::done
  N10(["the old name stays"]):::done
  N11(["the old name comes back everywhere in one step"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N9
  N4 -- "no" --> N5
  N5 -- "yes" --> N10
  N5 -- "no" --> N6
  N6 --> N7
  N7 -- "yes" --> N11
  N7 -- "no" --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-MODEL-13 Step through a part's history { #fl-model-13 }

Use case [UC-MODEL-14](#uc-model-14) · screens [SCR-MODEL-02](#scr-model-02), [SCR-MODEL-01](#scr-model-01), [SCR-SHELL-06](shell.md#scr-shell-06), [DLG-SHELL-03](shell.md#dlg-shell-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks a step in the history bar (SCR-MODEL-02.E1), or moves to it…"])
  N2["The history rolls back to the step and its shape shows (SCR-MODEL-02.I1)"]
  N3["The view glides, in about a fifth of a second, until what the step drew or…"]
  N4{"what the step drew or changed is already near the middle and inside the view…?"}
  N5{"it is too large to fit with room around it?"}
  N6{"the system asks for less motion?"}
  N7{"the member starts turning or moving the view during the glide?"}
  N8{"the member turned the automatic move off (DLG-SHELL-03.E7)?"}
  N9["The member clicks the next step; its shape shows and the view glides to it in…"]
  N10{"the step is already chosen and the member wants it centred again, or the view…?"}
  N11(["What the chosen step drew or changed is in the middle of the view, nothing of…"]):::done
  N12(["the view does not move"]):::done
  N13(["the view also moves back, just far enough; it never comes closer by itself"]):::done
  N14(["the view jumps there at once (SCR-SHELL-06.S3)"]):::done
  N15(["the glide stops where it is and the member's move goes on"]):::done
  N16(["the view stays where it is; Shift+F brings the step into view when wanted…"]):::done
  N17(["Shift+F, or View ▸ Bring into view, centres it even when it is near the…"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N12
  N4 -- "no" --> N5
  N5 -- "yes" --> N13
  N5 -- "no" --> N6
  N6 -- "yes" --> N14
  N6 -- "no" --> N7
  N7 -- "yes" --> N15
  N7 -- "no" --> N8
  N8 -- "yes" --> N16
  N8 -- "no" --> N9
  N9 --> N10
  N10 -- "yes" --> N17
  N10 -- "no" --> N11
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-MODEL-01 Error coach for a step { #dlg-model-01 }

**Kind:** — · **Use cases:** [UC-MODEL-02](#uc-model-02) · **Status:** draft

**Purpose.**

The error coach explains one failed or doubtful step at a time. It always offers a way out: a value that works or the closest match, Edit, Suppress, and Undo. A suggested value has been tried in the background before it is shown.

When a step lost a face or edge, the card says in plain words which one and which step made it, and points at the closest match. While the member picks, the viewport shows the part as it is just before the failed step, because only those faces and edges can be used. When HackCAD already used a likely match, the card asks the member to confirm it. A sketch, or a shape that follows an edge, is not moved to a match before that: it can stay where it was.

An item is shown alone, not in a list, so that the card stays small and the view shows one old place and its candidates at a time.

As built, the card stays clear of the widget in the view's corner and of its buttons, long texts wrap or are shortened with the whole text in the tooltip and for the screen reader, and below the title the card scrolls when nothing else fits (S7).

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Error coach for a step", id: "DLG-MODEL-01", device: .fit, chrome: "none")

WindowWithStates(title: "parts-tray — HackCAD") window: {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Fillet 2", hint: "") tools: {
    ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Revolve"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Shell"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert")
  } left: {
    LeftPanel {
      TreeWidgetItem("⚠ Tray", expanded: true) {
        TreeWidgetItem("Tray body") { ProcessChip(process: "print"); Image(systemName: "eye") }
        TreeWidgetItem("Sketch 1") { Image(systemName: "eye.slash") }
      }
    }
  } viewport: {
    ViewBanner(kind: "red") {
      Text("⚠").foregroundStyle(.red)
      Text("Showing the last good model · Fillet 2 needs attention").bold()
      PushButton("Fix")
      Spacer()
    }
    ZStack(alignment: .bottomLeading) {
      ModelView(picture: "DLG-MODEL-01/viewport.svg", cube: "shared/cube-iso.svg", height: 648).id("E8")
      VStack { FloatCard(width: 480) {
        HStack(spacing: 8) { Text("⚠ Fillet 2 could not be built").font(.headline).foregroundStyle(.red); Spacer(); Text("✕") }
        Text("The edge this step rounds is gone after Sketch 1 changed.")
        VStack(alignment: .leading, spacing: 8) {
          HStack(spacing: 8) { Text("Edge between Top face and Side 3 · was made by Extrude 1").bold(); Spacer(); Text("‹ 1 of 2 ›") }
          Text("Closest match: Edge between Top face and Side 4 · 92 % alike")
          HStack(spacing: 8) { PushButton("Use this one", default: true); PushButton("Pick another"); Callout(7); Spacer() }
        }
        .padding(8).background(.orange.opacity(0.15)).border(.orange).cornerRadius(3).id("E7")
        HStack(spacing: 8) { PushButton("Edit"); PushButton("Suppress"); PushButton("Undo last change"); Spacer() }
      }
      }.padding(.leading, 140).padding(.bottom, 8)
    }
  } right: {
    ToolPanel(title: "Properties") fields: { Text("Select something to see its settings").foregroundStyle(.secondary) } buttons: { Label("") }
  } history: {
    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1"); Step(label: "Fillet 2", state: "failed"); Link("Fix", destination: "#")
    Text("Shell 1").foregroundStyle(.secondary).padding(.horizontal, 6); Text("Hole 1").foregroundStyle(.secondary).padding(.horizontal, 6)
    RollbackBar()
  }
} states: {
  StatePanel(caption: "The card when a value works", width: 470) {
    HStack(spacing: 8) { Text("⚠ Fillet 2 could not be built").font(.headline).foregroundStyle(.red).id("E1"); Callout(1) }
    HStack(spacing: 8) { Text("The radius 5 mm is larger than the 3 mm wall beside this edge.").id("E2"); Callout(2) }
    HStack(spacing: 8) { PushButton("Try 1.5 mm", default: true).id("E3"); Callout(3); PushButton("Edit").id("E4"); Callout(4); PushButton("Suppress").id("E5"); Callout(5) }
    HStack(spacing: 8) { PushButton("Undo last change").id("E6"); Callout(6) }
  }
  StatePanel(caption: "The card after a likely match", width: 470) {
    HStack(spacing: 8) { Image(systemName: "exclamationmark.circle").foregroundStyle(.orange); Text("Check Fillet 2").font(.headline).foregroundStyle(.orange) }
    Text("The edge this step rounds is not there any more.")
    Text("Closest match: Edge between Top face and Side 4 · 92 % alike")
    HStack(spacing: 8) { HStack(spacing: 8) { PushButton("Looks right", default: true); PushButton("Pick another") }.id("E9"); Callout(9) }
  }
}
```

**States.**

- cannot be built: E1 to E6.
- missing face or edge: E1, E2, E7, E8, E4, E5 and E6; E3 is hidden.
- nothing similar: E7 says "Nothing similar was found · click an edge in the model" (or "a flat face"), "Use this one" is hidden, the button reads "Pick an edge", and picking has already started.
- likely match: title "Check Fillet 2", E2 says what was not found, E7 has the match and E9; a sketch stays where it was until the match is accepted.
- the maker is switched off: cause "Extrude 1, which made this edge, is suppressed", first fix "Switch Extrude 1 on".
- no value works: E3 is replaced by the alternative, for example "Use a chamfer instead", or is hidden when there is none.
- state narrow card: the card has to scroll because the view is small or the letters are wide → the buttons stand below each other, and the pager ("‹ 1 of 2 ›") of each text in E7 stands below its text, at the start of the line, with its own width, so the card needs less width and keeps clear of the widget in the corner of the view; nothing is smaller, and where the card does not scroll nothing changes

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Title | the step and what is wrong | "Fillet 2 could not be built"; for a sketch, which keeps its last place, "Check Sketch 1" in amber. |
| Cause | one or two sentences with the measured reason and what to do | "The radius 5 mm is larger than the 3 mm wall beside this edge." |
| First fix | a value that was tested and builds | "Try 1.5 mm". |
| Edit | button | opens the step's panel with the failing field selected, or the sketch; while a step has no panel yet, it is disabled and its tooltip says so. |
| Suppress | button | switches the step off and builds the later ones, as Suppress on the step in the history bar (SCR-MODEL-02.E4); its tooltip names the step: Skips Extrude 1 and builds the later steps. |
| Undo last change | button | takes back the last change; its tooltip names it. |
| Missing item | a box with one lost face or edge at a time, with arrows and "1 of 3" when there are more | "Edge between Top face and Side 3 · was made by Extrude 1", under it "Closest match: Edge between Top face and Side 4 · 92 % alike", with "Use this one" and "Pick another", and for a shape that follows an edge "Keep its shape". |
| Closest match | the best candidate, outlined in amber in the viewport with a dashed line from where the old one was, which is marked with a cross; further candidates have a thin outline | shown for the item in E7. |
| Looks right / Pick another | in E7, for an item that was matched by likeness | "Looks right" accepts the match, "Pick another" replaces it. |

</div>

**Entry and exit.**

- entry: Fix in the banner of SCR-MODEL-01, its "1 step to check" in the status bar, or "Fix Fillet 2" and "Check Sketch 1" in the command search. The coach is a card at the lower left of the viewport, half as wide as that and at most 480, not a modal window; the viewport stays usable.
- picking: the viewport shows the part as it is just before this step, and only faces or only edges, whichever the step needs, can be picked; after the pick or Esc the last good model returns.
- choosing a fix closes the card when the step builds; if another step then fails, the card moves to it.
- Esc ends picking, and otherwise closes the card, as its ✕ does; the step keeps its mark.

### SCR-MODEL-01 Model workspace { #scr-model-01 }

**Kind:** — · **Use cases:** [UC-MODEL-02](#uc-model-02), [UC-MODEL-13](#uc-model-13), [UC-MODEL-14](#uc-model-14) · **Status:** draft

**Purpose.**

The Model workspace is the everyday view: tree on the left, viewport in the middle, properties on the right, history below. This item covers only what modelling adds to the common window frame.

The banner takes its own strip instead of covering the model, because the view is a native window that other controls cannot lie over. It speaks for every part of the project, not only an active one, so that no failure goes unseen.

A sketch is flat and has no body, so nothing in the view used to show where it is. Selecting one now draws it in place (E7): its plane around its shapes, its shapes, its axes, and an arrow for the side an extrude goes, so the member sees where the next step will happen before choosing it. The camera stays where it is, so the member sees the sketch in the model as they were looking at it.

The drawn sketch answers the pointer (I5, SRC-38): a click on it used to fall through to the empty space behind and deselect it, which confused the developer. It takes only its own lines, fills and label, and the rest of its plane only where no body is, so the faces of the model can still be picked around and in front of it. A click or a box on empty space no longer ends the selection either (SRC-40): the developer found losing the sketch on a stray click confusing and expected it to happen often. Only Esc, picking something else, Shift+click on it or the lists let it go.

Leaving a sketch selects it again (#256): the developer finished a sketch and found the first sketch of the list selected instead of the one just edited, so the view showed the wrong sketch in place. The sketch just left is the one the member is thinking of, so it is the one marked in both lists and drawn.

**Renaming in place (SRC-41).** A double-click on a name in the model tree or the Sketches tab renames it, as testers expected; the arrow still opens and closes a part with one click, and a sketch is opened from the lists with Enter or Edit sketch in the row's menu. The Properties panel has a Name field for the selected part, sketch or step.

As built (#269): the row menu offers only what works today. A part has Rename and Delete; Hide, Make a copy, Combine and Split are left out rather than greyed until they exist, and deleting a part asks nothing because one undo brings it back. Pressing Enter on an unchanged name just closes the field, so the history gains no empty step. The Name field of E6 belongs to R-APP-029 and is not built yet.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "parts-tray — HackCAD", id: "SCR-MODEL-01", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Fillet 1", hint: "Click the edges to round") tools: {
  HBoxLayout(spacing: 4) {
    ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Revolve"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Shell"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
  }
  .id("E3")
  Callout(3)
} left: {
  HBoxLayout { Callout(1); Label("Model tree") }
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("⚠ Tray", expanded: true) {
          TreeWidgetItem("Tray body") { ProcessChip(process: "print", on: true); Image(systemName: "eye") }.selected()
          TreeWidgetItem("Sketch 1") { Image(systemName: "eye.slash") }
          TreeWidgetItem("Sketch 2") { Image(systemName: "eye.slash") }
        }
        TreeWidgetItem("Lid", expanded: true) {
          TreeWidgetItem("Lid body") { ProcessChip(process: "print"); Image(systemName: "eye") }
          TreeWidgetItem("Sketch 3") { Image(systemName: "eye.slash") }
        }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .id("E1").frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
} viewport: {
  ViewBanner(kind: "red") {
    Text("⚠").foregroundStyle(.red)
    Text("Showing the last good model · Shell 1 needs attention").bold()
    PushButton("Fix")
    Callout(5)
    Spacer()
  }
  .id("E5")
  ZStack(alignment: .topLeading) {
    ModelView(picture: "SCR-MODEL-01/viewport.svg", cube: "shared/cube-iso.svg", height: 648).id("E4")
    At(x: 470, y: 520) {
      HStack(spacing: 6) { Text("Sketch 1 · on Side 1 of Extrude 1").font(.caption).padding(4).background(.surface).border(.separator).cornerRadius(8).id("E7"); Callout(7) }
    }
    HStack(alignment: .top, spacing: 6) {
      FloatCard(width: 130) {
        Text("Rename    F2"); Divider(); Text("Delete")
      }
      .id("E2")
      Callout(2)
    }
    .padding(.top, 66).padding(.leading, 8)
  }
} right: {
  HBoxLayout { Callout(6); Label("Fillet 1").bold() }
  VBoxLayout(spacing: 10) {
    FormLayout {
      FormRow("A · 1 edge:") { LineEdit("r_top = 8").state(.focused) }
      FormRow("Corners:") { ComboBox(items: ["Standard", "Smooth blend"], currentText: "Standard") }
    }
    Toggle("Tangent chain", isOn: true)
    Spacer()
    OkCancel()
  }
  .padding(6).frame(maxHeight: .infinity).id("E6")
} history: {
  Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1", state: "active"); Step(label: "Shell 1", state: "failed")
  Text("Hole 1").foregroundStyle(.secondary).padding(.horizontal, 6)
  RollbackBar()
}
```

**States.**

- empty part: the viewport shows the three origin planes and "Click a plane and press S to sketch, or drag in a part from the library".
- rebuilding: a thin progress line at the lower edge of the toolbar after 300 ms, filled by the steps that are done; the model stays usable; a tool whose step is being built stays open with "Building the step…" until it is done, so that a step that fails can be put right.
- a step failed: E5; the tree marks the part and the step with a warning triangle, and the steps that wait for it with a dashed circle; the tooltips give the reason.
- a step was matched by likeness: no banner; the tree marks the part with an amber exclamation circle and the status bar says "1 step to check", which opens DLG-MODEL-01; while another step has failed it is not said.
- a sketch selected: a sketch row in E1 or a card in the Sketches tab is selected → E7 shows; the camera does not move.
- renaming: a name field over the row of E1 or the Sketches tab, the whole name selected → while the name is empty, or another part (for a part) or another sketch or step of the project has it, a line under the field says why, such as "A name can't be empty" or "Another sketch is called Hinge holes", and Enter keeps the field open

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Model tree | the project's parts, bodies and sketches | each body row has its name, process chip, and show/hide; a part row has the usual arrow that opens and closes it on a single click; a double-click on a row's name renames it in place (I6); a reference has a lock icon, its file's name in the tooltip, and grey letters while it is hidden. |
| Row menu | right-click a row of E1 or of the Sketches tab | for a sketch: Edit sketch, Tags…, Rename (F2), Delete; for a part: Rename (F2), Delete; for a step: Edit, Rename (F2), Delete; for a reference: Move… (DLG-EXPORT-05), Hide or Show, Rename (F2), Delete, where Hide is for the view only: it is not saved and no undo step; Edit and Delete of a step and of a sketch do what they do in the history bar's menu, and Delete of a part takes it away at once as one undo step, or shows why not. |
| Toolbar | tools that fit the selection: the common tools, then the project type's own (SCR-SHELL-05.E2) | with nothing selected it shows Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine, Measure, then the type's own tools. |
| Viewport | the active part | hover highlights, click selects, double-click takes the smooth chain or the whole body, Shift adds. |
| Last good model banner | a strip above the viewport, which gets that much lower, while a step of any part is not built | "Showing the last good model · Shell 1 needs attention", under it the reason and what to do, with Fix; for several failed steps "Shell 1 and 2 more need attention"; without a last good model only "Shell 1 needs attention". |
| Properties panel | the active tool, or the selected part, sketch or step | for the active tool its fields, then OK and Cancel, with the keyboard in the first field once what the tool works on is picked or a step is opened; for one selected part, sketch or step a "Name" field at the top, which renames it as I6 does when Enter is pressed or the field is left, and Esc puts the old name back; with several selected the field is not shown. |
| Sketch in place | the selected sketch, while no sketch is open | its plane as a rectangle in the plane colour, filled at 12 % with a 1 px border, reaching beyond the sketch's shapes by 15 % of their larger side on every side (an empty sketch: the size of the origin planes, about its origin); its shapes in the accent colour, closed regions lightly filled; at its origin a red X and a green Y arrow and a blue arrow along its normal, on the side a positive extrude goes, each 40 px long; under the rectangle's corner nearest the bottom of the screen (above it where there is no room), centred, the label in the small font on a rounded box of the background colour, such as "Sketch 1 · on Side 1 of Extrude 1", in the words the core gives the face; what a body hides of it is drawn dashed at half strength. |

</div>

**Entry and exit.**

- entry: the Model tab, or Ctrl/Cmd+1.
- selecting a face, a body or a step selects it everywhere: tree, viewport and History bar.
- Fix in E5 opens DLG-MODEL-01 for the first failed step.
- a click on a sketch row of E1 or a sketch card of the Sketches tab selects that sketch (S5), and Shift+click adds another or takes a selected one out again, each with its own E7, in the model tree or the Sketches tab; at most two selected sketches are drawn at a time, a third is left out; it ends only on Esc, on another selection (a click on a part, or a box that encloses or crosses one), on Shift+click on it, or from E1 and the Sketches tab; a click or a box on empty space or on anything that is not a part keeps it, including a click or a box on E7 itself (I5); in E1 and the Sketches tab a double-click on the name renames it (I6), and Enter on the row or Edit sketch in E2 opens the sketch, which ends it; a double-click on E7 opens it (I5); leaving a sketch (Finish sketch, Esc, another workspace) selects that sketch again, so it is marked in E1 and the Sketches tab and drawn as E7.
- in the viewport, E7 of a selected sketch takes the pointer: its curves within 6 px, its filled regions and its label everywhere, its plane rectangle only where no body is under the pointer; hovering them draws the sketch's curves 3 px wide in the hover colour; a click selects that sketch alone and keeps it drawn, Shift+click takes it out of the selection, a double-click opens it; a body face that hides them (drawn dashed) takes the pointer first.
- a double-click on the name of a row of E1 or the Sketches tab, F2 on the selected row, or Rename in E2 → S6; Enter keeps a valid new name as one undo step, and the same name closes the field with no undo step; Esc, a click elsewhere or the focus leaving the field keeps the old one; the new name shows at once in E1, the Sketches tab, the history bar, E7's label and E6; a single click on a part's arrow only opens or closes it

### SCR-MODEL-02 History bar { #scr-model-02 }

**Kind:** — · **Use cases:** [UC-MODEL-01](#uc-model-01), [UC-MODEL-02](#uc-model-02), [UC-MODEL-03](#uc-model-03), [UC-MODEL-04](#uc-model-04), [UC-MODEL-05](#uc-model-05), [UC-MODEL-13](#uc-model-13), [UC-MODEL-14](#uc-model-14) · **Status:** draft

**Purpose.**

The History bar runs along the bottom of the window and lists every step that built the active part. With pictures shown, each step is a card with a small view of the part just after it. State is always shown by colour and a second cue: triangle and cross for failed, dashed border for not built, exclamation circle for a likely match, strike-through for suppressed.

A single click rolls back and a double-click edits, as in Fusion. Hovering only looks.

As built, a step opened again by a double-click or Edit fills its tool's panel; the model changes when OK or Back to latest is clicked, not while the values are typed. The fillet's edges show without the letter badges they have while being picked.

**The view follows the chosen step (SRC-42).** A click on a step rolls the history back and, once the shape shows, the 3D view glides to what the step drew or changed (SCR-SHELL-06.I17), so stepping through a part never leaves it at the edge of the view.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "parts-tray — HackCAD", id: "SCR-MODEL-02", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", hint: "Click the step to roll back to it") tools: {
  ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Revolve"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Shell"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
} left: {
  LeftPanel {
    TreeWidgetItem("⚠ Tray", expanded: true) {
      TreeWidgetItem("Tray body") { ProcessChip(process: "print"); Image(systemName: "eye") }
      TreeWidgetItem("Sketch 1") { Image(systemName: "eye.slash") }
    }
  }
} viewport: {
  ZStack(alignment: .bottomLeading) {
    ZStack(alignment: .bottomTrailing) {
      ModelView(picture: "SCR-MODEL-02/viewport.svg", cube: "shared/cube-iso.svg", height: 548)
      VStack(alignment: .trailing, spacing: 8) {
        HStack(alignment: .top, spacing: 6) {
          Callout(6)
          FloatCard(width: 222) {
            Image("SCR-MODEL-02/preview.svg").resizable().frame(width: 200, height: 138)
            Text("Step 4 of 7 · Shell 1").bold()
            Text("wall 2 mm").foregroundStyle(.secondary)
            PushButton("Split view (V)")
            Text("Click the step to roll back to it").font(.caption).foregroundStyle(.secondary)
          }
          .id("E6")
        }
        Text("1 free").font(.caption).padding(.horizontal, 10).padding(.vertical, 3).background(.surface).border(.separator).cornerRadius(9)
      }
      .padding(10)
    }
    HStack(alignment: .top, spacing: 6) {
      FloatCard(width: 142) {
        Text("Edit"); Text("Rename"); Text("Switch on"); Text("Only when"); Text("Roll back to here"); Divider(); Text("Delete")
      }
      .id("E9")
      Callout(9)
    }
    .padding(.leading, 112).padding(.bottom, 4)
  }
} right: {
  ToolPanel(title: "Properties") fields: { Text("Select something to see its settings").foregroundStyle(.secondary) } buttons: { Label("") }
} history: {
  StepPicture(name: "Sketch 1", value: "outline 60 × 40") picture: { Image("SCR-MODEL-02/sketch.svg").resizable().frame(width: 130, height: 86).id("E2") } mark: { Callout(2); Circle().fill(.blue).frame(width: 9, height: 9).id("E5"); Callout(5) }
  StepPicture(name: "Extrude 1", value: "height = 30") picture: { Image("SCR-MODEL-02/extrude.svg").resizable().frame(width: 130, height: 86) } mark: { Callout(1) }.id("E1")
  StepPicture(name: "Fillet 1", value: "r_top = 8", state: "off") picture: { Image("SCR-MODEL-02/fillet.svg").resizable().frame(width: 130, height: 86) } mark: { Callout(4) }.id("E4")
  StepPicture(name: "Shell 1", value: "wall = 2", state: "hover") picture: { Image("SCR-MODEL-02/shell.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
  StepPicture(name: "Hole 1", value: "M3, side") picture: { Image("SCR-MODEL-02/hole.svg").resizable().frame(width: 130, height: 86) } mark: { Image(systemName: "link").id("E8"); Callout(8) }
  StepPicture(name: "Pattern 1", value: "spacing = 8", state: "failed") picture: { Image("SCR-MODEL-02/pattern.svg").resizable().frame(width: 130, height: 86) } mark: { Image(systemName: "link"); Link("Fix", destination: "#") }
  ZStack {
    StepPicture(name: "Chamfer 1", value: "1 mm", state: "pending") picture: { Image("SCR-MODEL-02/chamfer.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
    Image("SCR-MODEL-02/notbuilt.svg").resizable().frame(width: 142, height: 144)
  }
  VStack(spacing: 4) { Callout(3); VStack(spacing: 0) { Text("▶").foregroundStyle(.blue); Rectangle().fill(.blue).frame(width: 4, height: 96) }.id("E3") }.padding(.horizontal, 6)
  Spacer()
  VStack(spacing: 6) { ToolButton("Hide step pictures", checked: true).id("E7"); Callout(7) }
}
```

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
| Step item | one per step of the active part, left to right in build order | shows the tool icon, the name ("Fillet 2") and the key value ("r_top = 12"); Rename in its menu (E9) puts a field over the name, where Enter keeps the new name, and Esc or a click elsewhere keeps the old one. |
| Step picture | off-screen render of the part just after the step, drawn at 160 × 110 px and shown at 128 × 88 px, 3/4 view from front-right-top | above the name when pictures are shown; the step's change is orange. A sketch step shows its drawing as a selected sketch shows in the model (its plane's light rectangle, its regions lightly filled, its shapes in the accent colour) over the part before it; an empty sketch shows its plane as large as the origin planes, and while the part has no body yet the picture fits the sketches. The hover card of E6 draws sketch steps the same way. |
| Rollback bar | vertical handle after the last built step | a narrow handle, 4 × 22 px; drag it between steps; Roll to end is a small arrow button (⇥) just after it, shown only while the history is rolled back. |
| Suppressed item | step with Suppress on | grey, name struck through, tooltip "Suppressed · right-click to switch on". |
| Partly free dot | blue dot at the corner of a step whose sketch still has free directions | tooltip "Sketch 1 is partly free". |
| Hover preview | enlarged picture of the hovered step in the viewport's lower-right corner, above the status pill | shows the step's place ("Step 2 of 7 · Sketch 1") and key value, a "Split view (V)" button and the line "Click the step to roll back to it". |
| "Show step pictures" / "Hide step pictures" | small flat button at the right end of the bar; a setting of the member, on in guided mode until it is chosen; hidden in a window lower than 640 px at 100 %, where the steps show name and value only, without changing the setting | expanded cards or compact chips. |
| Dependency marks | small link icon on steps that depend on the hovered one | shown only while hovering. |
| Context menu | on a step | Edit, Rename, Suppress / Switch on, Only when (SCR-PARAM-04), Roll back to here, Delete. |

</div>

**Entry and exit.**

- click a step → the history rolls back to it, and the 3D view brings what the step drew or changed to its middle (SCR-SHELL-06.I17); click Roll to end → the finished part, brought into view the same way.
- hover a step for half a second → E6; moving away hides it; the model in the viewport does not change.
- double-click a step → its panel or sketch opens for editing (SCR-MODEL-04); a step no tool's panel can show (an extrude of a box without a sketch, a pattern of steps, a mirror no longer linked, an idler end) is selected and shown.
- right-click a face in the viewport ▸ Edit → a list of the steps that made the face, newest first, each with its key value ("Fillet 2 — r_top", "Extrude 1 — height", "Sketch 1"); a click opens one.
- drag a step → an insertion bar follows; it is red where the step cannot go, and releasing there does nothing; the hint bar names the dependency.
- V with a step hovered or selected → Split view (SCR-MODEL-03).
- Delete on a step that others use → "Fillet 2 uses Extrude 1. Delete it anyway?" with Delete, Suppress instead, Cancel.

### SCR-MODEL-03 Split view { #scr-model-03 }

**Kind:** — · **Use cases:** [UC-MODEL-03](#uc-model-03) · **Status:** draft

**Purpose.** Split view compares one step with the finished part. The left side can be looked at and measured but not changed: changing history always goes through the editing banner, so there is one way to do it.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "parts-tray — HackCAD", id: "SCR-MODEL-03", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Shell 1", hint: "") tools: {
  ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Revolve"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Shell"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
} left: {
  LeftPanel {
    TreeWidgetItem("Tray", expanded: true) {
      TreeWidgetItem("Tray body") { ProcessChip(process: "print"); Image(systemName: "eye") }
      TreeWidgetItem("Sketch 1") { Image(systemName: "eye.slash") }
    }
  }
} viewport: {
  ZStack(alignment: .bottom) {
    HStack(spacing: 4) {
      VStack(spacing: 0) {
        HBoxLayout(spacing: 8) { Text("Step 4 of 7 · Shell 1").bold(); Callout(1); Spacer() }.padding(.horizontal, 8).frame(width: 450, height: 34).background(.blue.opacity(0.14))
        ModelView(picture: "SCR-MODEL-03/left.svg", cube: "shared/cube-iso.svg", width: 450, height: 516)
      }
      .id("E1")
      VStack(spacing: 0) {
        HBoxLayout(spacing: 8) { Text("Finished part").bold(); Callout(2); Spacer(); Callout(4); PushButton("Close split (V)").id("E4") }.padding(.horizontal, 8).frame(width: 450, height: 34).background(.surface)
        ModelView(picture: "SCR-MODEL-03/right.svg", cube: "shared/cube-iso.svg", width: 450, height: 516)
      }
      .id("E2")
    }
    VStack(spacing: 4) {
      Callout(3)
      HStack(spacing: 5) { Image(systemName: "link").foregroundStyle(.blue); Text("Cameras linked").foregroundStyle(.blue) }
        .padding(.horizontal, 12).padding(.vertical, 5).background(.surface).border(.blue).cornerRadius(13).id("E3")
    }
    .padding(.bottom, 12)
  }
} right: {
  ToolPanel(title: "Shell 1") fields: {
    FormLayout {
      FormRow("Wall:") { LineEdit("wall = 2") }
      FormRow("Faces to open:") { LineEdit("1 face") }
      FormRow("Side:") { ComboBox(items: ["Inside", "Outside"], currentText: "Inside") }
      FormRow("Layers:") { ComboBox(items: ["1", "2: outer + liner"], currentText: "1") }
    }
    .disabled()
  } buttons: { Label("") }
} history: {
  StepPicture(name: "Sketch 1", value: "outline 60 × 40") picture: { Image("SCR-MODEL-03/sketch.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
  StepPicture(name: "Extrude 1", value: "height = 30") picture: { Image("SCR-MODEL-03/extrude.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
  StepPicture(name: "Fillet 1", value: "r_top = 8") picture: { Image("SCR-MODEL-03/fillet.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
  StepPicture(name: "Shell 1", value: "wall = 2", state: "hover") picture: { Image("SCR-MODEL-03/shell.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
  StepPicture(name: "Hole 1", value: "M3, side") picture: { Image("SCR-MODEL-03/hole.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
  StepPicture(name: "Pattern 1", value: "3 holes, spacing 8") picture: { Image("SCR-MODEL-03/pattern.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
  StepPicture(name: "Chamfer 1", value: "1 mm") picture: { Image("SCR-MODEL-03/chamfer.svg").resizable().frame(width: 130, height: 86) } mark: { Label("") }
  VStack(spacing: 0) { Text("▶").foregroundStyle(.blue); Rectangle().fill(.blue).frame(width: 4, height: 110) }.padding(.horizontal, 6)
  Spacer()
  ToolButton("Hide step pictures", checked: true)
}
```

**States.**

- opened: the panes are equal in width and start with the camera of the single view.
- step not built: the left pane shows the last built state before it and the line "Shell 1 could not be built".
- last step chosen: both panes show the same model; the left one still marks its change in orange.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Left pane | the part after the chosen step, with that step's change in orange | label "Step 4 of 7 · Shell 1" at the left of the row above the panes; read-only. |
| Right pane | the 3D view itself, which shows the part at the end of the history, or as rolled back while the history is rolled back | label "Finished part", or "Part as rolled back", at the right of the row above the panes. |
| "Cameras linked" chip | in the middle of the row above the panes | click to unlink; then it reads "Cameras separate". |
| "Close split (V)" button | at the right end of the row above the panes | returns to the single view. |

</div>

**Entry and exit.**

- entry: V, or Split view on the hover preview; the same key closes it.
- orbit, pan, zoom, section and measure work in both panes; while the cameras are linked, moving one moves the other.
- click another step in the History bar → the left pane changes to it; the history is not rolled back.
- click a face in the left pane → Split view closes and the step that made it opens for editing through the normal banner.
- Esc closes the split view when no tool is active.

### SCR-MODEL-04 Editing banner and Used by strip { #scr-model-04 }

**Kind:** — · **Use cases:** [UC-MODEL-03](#uc-model-03), [UC-MODEL-04](#uc-model-04) · **Status:** draft

**Purpose.**

The amber banner is the one sign that the member is in the past. The strip under the toolbar shows what is built on the open sketch, so that no one has to search the history for it.

As built, the strip stands above the banner, and a chip finishes the sketch before the step's panel opens, because one tool works at a time; the sketch opens again when the panel closes. A red chip gives the reason beside the chips and in its tooltip, without Fix yet (I4).

As built (#35), the switch is two small buttons, Result and At this step, in the banner before Back to latest, named "Which part shows" for screen readers; each button explains itself in a tooltip. It shows only while the open sketch has steps built on it, and each opening starts at Result. At this step shows the bodies after the step just before the first one built on the sketch, from the pictures of the history, and hides the old outline; the history itself does not move. The old outline is drawn through the part in the colour of the edges and is hidden with the bodies. The spinner on the chips being rebuilt (S3) came with the step editing of #34.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "parts-tray — HackCAD", id: "SCR-MODEL-04", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Fully defined", hint: "") tools: {
  ToolButton("Line"); ToolButton("Rectangle"); ToolButton("Circle"); ToolButton("Arc"); ToolButton("Slot"); ToolButton("Polygon"); ToolButton("Ellipse"); ToolButton("Spline"); ToolButton("Text"); Separator()
  ToolButton("Project"); ToolButton("Offset"); ToolButton("Trim"); ToolButton("Fillet"); ToolButton("Mirror"); ToolButton("Sketch pattern"); ToolButton("Construction"); Separator()
  ToolButton("Dimension"); ToolButton("Constrain ▾")
  Spacer()
  PushButton("✓ Finish sketch").border(.green, width: 2)
} left: {
  LeftPanel {
    TreeWidgetItem("Tray", expanded: true) {
      TreeWidgetItem("Tray body") { ProcessChip(process: "print"); Image(systemName: "eye") }
      TreeWidgetItem("Sketch 1") { Image(systemName: "eye") }.selected()
      TreeWidgetItem("Sketch 2") { Image(systemName: "eye.slash") }
    }
  }
} viewport: {
  HBoxLayout(spacing: 8) {
    HBoxLayout(spacing: 8) {
      Label("Used by").bold()
      PushButton("Extrude 1").id("E5"); Callout(5)
      Text("›"); PushButton("Fillet 2"); Text("›"); PushButton("Shell 1")
    }
    .id("E4")
    Callout(4)
    Spacer()
  }
  .padding(.horizontal, 8).frame(width: 904, height: 36)
  ViewBanner(kind: "amber") {
    Text("Editing step 3 of 9 · Sketch 1").bold(); Callout(1)
    Spacer()
    SegmentedControl(items: ["Result", "At this step"], selection: "Result").frame(width: 190).id("E3"); Callout(3)
    PushButton("Back to latest").id("E2"); Callout(2)
  }
  .id("E1")
  ModelView(picture: "SCR-MODEL-04/viewport.svg", cube: "shared/cube-iso.svg", height: 610).id("E6")
} right: {
  ToolPanel(title: "Sketch 1") fields: { Text("Select something to see its settings").foregroundStyle(.secondary) } buttons: { Label("") }
} history: {
  Step(label: "Plane 1"); Step(label: "Plane 2")
  ToolButton("Sketch 1").border(.orange, width: 2)
  Step(label: "Extrude 1"); Step(label: "Fillet 1"); Step(label: "Fillet 2"); Step(label: "Shell 1"); Step(label: "Sketch 2"); Step(label: "Hole 1")
  RollbackBar()
}
```

**States.**

- nothing after it: the last step is edited → no banner and no strip.
- broken step: its chip is red with a warning triangle and the reason beside it ("wall thicker than the part"); steps after it are grey.
- rebuilding: a small spinner on the chips being rebuilt; the last good solid stays visible.
- on release: after a rebuild of more than about 1 s → the hint bar says "Large part: it rebuilds when you let go".
- At this step: the part as it was before the later steps; E6 is hidden.
- more chips than fit: the strip ends in "+3", which opens the full list.
- narrow window or wide letters: the banner text, with Result / At this step and Back to latest beside it, ends in an ellipsis where there is no room, and its tooltip has all of it.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Amber banner | above the viewport while a step before the end is edited | "Editing step 3 of 9 · Sketch 1". |
| Back to latest | button in the banner | finishes the edit and returns to the end of the history, wherever the rollback bar stood. |
| Result / At this step | two-way switch in the banner, only for a sketch that feeds later steps | Result is the default. |
| Used by strip | under the toolbar while such a sketch is open | chips of the steps built on the sketch, in build order: "Extrude 1 › Fillet 2 › Shell 1". |
| Chip | one step | its name; a click finishes the sketch, opens the step's panel and opens the sketch again when the panel closes. |
| Old outline | dashed lines of the edges the part had when the sketch was opened and no longer has | visible until the sketch is finished. |

</div>

**Entry and exit.**

- entry: double-click a step (SCR-MODEL-02), right-click a face ▸ Edit, or a face in Split view.
- exit: Back to latest, or Finish sketch when the sketch was opened from the end; the banner disappears.
- dragging in the sketch never waits for the solid.
- hover a red chip → the full reason and "Fix", which opens DLG-MODEL-01.

### SCR-MODEL-05 Extrude and Push-pull { #scr-model-05 }

**Kind:** — · **Use cases:** [UC-MODEL-01](#uc-model-01) · **Status:** draft

**Purpose.**

One panel serves Extrude and Push-pull. On a sketch region it makes a new solid; on a face of a body it moves that face. All tools of the Model tab share its frame: fields in the right panel, the main value floating in the viewport, OK and Cancel in the same place.

**As built (#29).** The panel stands in the properties; in a window narrower than 1440 px it opens over the view once something is picked, and the first Esc closes it. Regions are picked after E, or a face is selected before it; a face shows only the distance. The operation is a drop-down, small beside the other fields, and the taper a field of degrees. A step that cannot be built is taken back and its reason stands under the distance (S3, S6), without a red ghost and without the action "Turn the direction round"; a minus in the distance turns it round. The arrow and the floating value in the view (E8), the ghost (E9, S2, S4), the socket (E7) and the switch from Join to Cut by dragging (I3) are not built yet.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "cam-slider — HackCAD", id: "SCR-MODEL-05", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "1 region selected", hint: "Drag the arrow or type a distance; Enter commits") tools: {
  PrintTools(active: "Extrude")
} left: {
  LeftPanel(shelves: ["Hardware", "Printer parts", "Motion"]) {
    TreeWidgetItem("Rail · 2040 × rail_len") { ProcessChip(process: "cut") }
    TreeWidgetItem("NEMA 17 motor") { ProcessChip(process: "bought") }
    TreeWidgetItem("GT2 pulley 20T") { ProcessChip(process: "bought") }
    TreeWidgetItem("Sketch: end").selected()
  }
} viewport: {
  Viewport(picture: "SCR-MODEL-05/viewport.svg", cube: "shared/cube-iso.svg").id("E9")
} right: {
  Label("Extrude").bold().padding(.horizontal, 6)
  VBoxLayout(spacing: 9) {
    FormLayout {
      FormRow("Profile:") { LineEdit("1 region", clearButtonEnabled: true); Callout(1) }.id("E1")
      FormRow("Distance:") { LineEdit("8 mm").state(.focused).id("E8"); PushButton("To face"); Callout(2) }.id("E2")
      FormRow("Direction:") { ComboBox(items: ["One side", "Symmetric", "Two distances"], currentText: "One side"); Callout(3) }.id("E3")
      FormRow("Start:") { ComboBox(items: ["On the sketch", "Offset"], currentText: "On the sketch"); Callout(4) }.id("E4")
      FormRow("Taper:") { LineEdit("0°"); Callout(5) }.id("E5")
    }
    FormLayout {
      FormRow("Operation:") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "New body"); Callout(6) }.id("E6")
    }
    FormLayout {
      FormRow("Part it holds:") { ComboBox(items: ["None", "Pin · Rail"], currentText: "None"); Callout(7) }.id("E7")
    }
    Spacer()
    HBoxLayout(spacing: 8) { Callout(10); Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }.id("E10")
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Rail"); Step(label: "Motor + pulley"); Step(label: "Sketch: end"); Step(label: "Extrude 1 · preview", state: "active")
  RollbackBar()
}
```

**States.**

- nothing picked: the hint bar asks "Click a closed region or a flat face"; the panel shows no fields.
- cut: the ghost is the removed volume and the value has a cut icon (a red disc with a white minus).
- cannot be built: the ghost turns red, keeping the shape of the last one that could be built, the reason with what to do stands under the distance, for example "The sides meet before the end. Make the taper smaller, or the distance shorter.", and Enter does nothing; a step added before its ghost was ready is taken back after its rebuild with the same reason.
- ghost pending: the last ghost stays until the next is ready.
- matching regions: a card beside the pointer, "Select the matching one too?", with Yes and No.
- cut without contact: as S3, the panel says "Nothing to cut here." and "Turn the direction round, or move it onto the body."; a minus in the distance turns the direction round, there is no button for it.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Profile | picked regions or faces | "2 regions", with a cross to clear. |
| Distance | value field; "To face" beside it | accepts numbers, units, expressions and =name. |
| Direction | One side, Symmetric, Two distances | Two distances adds a second field. |
| Start | On the sketch, or Offset with a value | offset from the sketch plane or the picked face. |
| Taper | angle, default 0° | + leans the sides in, − leans them out. |
| Operation | New body, Join, Cut, Intersect, in a drop-down | on a sketch that lies on a face of a body, preselected from the side the extrude goes to (Join out of the body, Cut into it), whether it is dragged or typed, until one is chosen in the list; a cut shows its icon on the value. |
| Part it holds | drop-down: None, or a body of the project ("Extrude 2 · Pin") | shown only when one flat face is picked; when a body is chosen a Fit row (Clearance, Running, Slip, Press; Slip by default) appears and Distance reads Depth: OK makes a socket of that part in the face, sized with the printer's gap for the fit (SCR-MODEL-09). |
| Arrow and floating value | a small arrow at the middle of the picked regions, along the normal of their sketch, with the distance in a small box beside its tip | drag the arrow, or type to replace the value; none on picked faces, and an arrow seen end on cannot be grabbed, so a click there picks. |
| Ghost | translucent blue faces with dashed edges: the faces the step makes, and those it takes away whole | follows every input from the first valid one; also shown by Revolve, Sweep and Loft. |
| OK and Cancel | at the bottom of the panel, always in the same place | Enter and Esc. |

</div>

**Entry and exit.**

- entry: E, or Push-pull or Extrude on the toolbar, with a region or face selected.
- Tab moves to the next field; typing replaces the value; clicking empty space never commits.
- dragging into the body, or typing a distance with a minus, switches Join to Cut; dragging out or typing without it switches back; an operation picked by hand is not changed by either. A drag moves in steps that fit the zoom (0.1, 0.5, 1 or 5 mm; 1/32, 1/16, 1/8 or 1/4 in) and puts the focus in the distance, so typing replaces the dragged value.
- Enter or OK commits and selects the new step, and the toolbar then still offers the tools for its body; the panel stays until the step is built, with "Building the step…" in it after 300 ms; Esc cancels the tool, after it has closed the properties where they lie over the view in a narrow window.

### SCR-MODEL-06 Fillet and Chamfer { #scr-model-06 }

**Kind:** — · **Use cases:** [UC-MODEL-06](#uc-model-06) · **Status:** draft

**Purpose.** One panel for rounds and bevels. Edges are gathered in lettered groups, and each group has one value.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Fillet and Chamfer", id: "SCR-MODEL-06", device: .fit, chrome: "none")

WindowWithStates(title: "flying-toaster — HackCAD") window: {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "12 edges selected", hint: "Click the edges to round") tools: {
    PrintTools(active: "Fillet")
  } left: {
    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion", "Electronics"]) { TreeWidgetItem("Body") { ProcessChip(process: "print", on: true) }.selected() }
  } viewport: {
    Viewport(picture: "SCR-MODEL-06/viewport.svg", cube: "shared/cube-iso.svg").id("E9")
  } right: {
    Label("Fillet").bold().padding(.horizontal, 6)
    VBoxLayout(spacing: 10) {
      HStack(spacing: 6) {
        VStack(alignment: .leading, spacing: 7) {
          HStack(spacing: 6) { Circle().fill(.blue).frame(width: 10, height: 10); Text("A · 8 edges ·").bold().frame(width: 78); LineEdit("r_top = 12").state(.focused).frame(width: 104) }
          HStack(spacing: 6) { Text("Same as:").frame(width: 94); ComboBox(items: ["—", "B"], currentText: "—").frame(width: 104) }
        }
        .padding(7).border(.blue, width: 2).cornerRadius(3).id("E1")
        Callout(1)
      }
      HStack(spacing: 6) {
        VStack(alignment: .leading, spacing: 7) {
          HStack(spacing: 6) { Circle().fill(.green).frame(width: 10, height: 10); Text("B · 4 edges ·").frame(width: 78); LineEdit("= A").disabled().frame(width: 104) }
          HStack(spacing: 6) { Text("Same as:").frame(width: 94); ComboBox(items: ["—", "A"], currentText: "A").frame(width: 104) }.id("E3")
        }
        .padding(7).border(.separator).cornerRadius(3)
        Callout(3)
      }
      HBoxLayout(spacing: 6) { PushButton("Add group").id("E2"); Callout(2); Spacer() }
      HBoxLayout(spacing: 6) { PushButton("Inside corners").id("E5"); Callout(5); Spacer() }
      HBoxLayout(spacing: 6) { Toggle("Tangent chain", isOn: true).id("E4"); Callout(4); Spacer() }
      FormLayout { FormRow("Corners:") { ComboBox(items: ["Standard", "Smooth blend"], currentText: "Smooth blend"); Callout(6) }.id("E6") }
      Spacer()
      OkCancel()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1 · preview", state: "active")
    RollbackBar()
  }
} states: {
  StatePanel(caption: "The same panel for Chamfer, with the same edges and groups", width: 420) {
    Label("Chamfer").bold()
    FormLayout {
      FormRow("Type:") { ComboBox(items: ["Equal distance", "Two distances", "Distance + angle"], currentText: "Distance + angle"); Callout(7) }.id("E7")
      FormRow("A · 1 edge:") { LineEdit("11 mm"); LineEdit("45°") }
    }
    HBoxLayout(spacing: 6) { PushButton("Flip side").id("E8"); Callout(8); Spacer() }
    OkCancel()
  }
  StatePanel(caption: "A value that does not fit: the edge is red", width: 420) {
    HStack(spacing: 6) { Text("⚠").foregroundStyle(.red); Text("Too large for this edge · Try 1.5 mm").foregroundStyle(.red) }
  }
}
```

**States.**

- empty: "Click the edges to round".
- too large: the picked edges and the ghost are red and the card reads "Too large for this edge: 5 mm on <edge>, which has room for 3 mm beside it. Try 1.5 mm."; Enter does nothing.
- cannot be built at any size: "This edge cannot be rounded · Use a chamfer instead".
- last edge of a group removed: the group disappears and the letters of the others stay.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Group row | letter badge in the group's colour, number of edges, value | "A · 8 edges ·" and the size field, "r_top = 12"; a click on the badge makes it the active group. Above the rows, Fillet and Chamfer switch the kind of the step. |
| Add group | button | starts the next letter; edges picked next go to it. |
| Same as | per group: "—" or another group | shows "= A" in place of the size field; a parameter is typed by its name in the size field. |
| Tangent chain | switch, on by default | picks edges that meet smoothly together. |
| Inside corners | button | picks every inside edge of the body into the active group. |
| Corners | Standard or Smooth blend | Fillet only. |
| Type | Equal distance, Two distances, Distance + angle | Chamfer only; the second and third add a field. |
| Flip side | button | Chamfer only; swaps which face gets the first value. |
| Edge badges | group letter beside the middle of each picked edge in the viewport, the edge drawn in the group's colour | drag a badge to move its edge to another group. |

</div>

**Entry and exit.**

- entry: F for Fillet, C for Chamfer (outside a sketch); double-click an edge to take its whole loop; Shift adds.
- clicking a picked edge again removes it from its group.
- switching between Fillet and Chamfer keeps the edges and groups.

### SCR-MODEL-07 Shell and Draft { #scr-model-07 }

**Kind:** — · **Use cases:** [UC-MODEL-07](#uc-model-07) · **Status:** draft

**Purpose.** The section opens on its own because a hollow body looks solid from outside.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Shell and Draft", id: "SCR-MODEL-07", device: .fit, chrome: "none")

WindowWithStates(title: "flying-toaster — HackCAD") window: {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "1 face selected", hint: "Click the faces to leave open") tools: {
    PrintTools(active: "Shell")
  } left: {
    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion", "Electronics"]) { TreeWidgetItem("Body") { ProcessChip(process: "print", on: true) }.selected() }
  } viewport: {
    Viewport(picture: "SCR-MODEL-07/viewport.svg").id("E5")
  } right: {
    Label("Shell").bold().padding(.horizontal, 6)
    VBoxLayout(spacing: 10) {
      FormLayout {
        FormRow("Wall:") { LineEdit("=wall").state(.focused); Callout(1) }.id("E1")
        FormRow("Faces to open:") { LineEdit("1 face", clearButtonEnabled: true); Callout(2) }.id("E2")
        FormRow("Side:") { ComboBox(items: ["Inside", "Outside"], currentText: "Inside"); Callout(3) }.id("E3")
      }
      VStack(alignment: .leading, spacing: 8) {
        FormLayout {
          FormRow("Layers:") { ComboBox(items: ["1", "2: outer + liner"], currentText: "2: outer + liner"); Callout(4) }
          FormRow("Gap:") { LineEdit("=gap") }
          FormRow("Liner:") { LineEdit("=liner") }
          FormRow("Ribs:") { SpinBox(value: 4) }
        }
      }
      .id("E4")
      Divider()
      Text("Wall 2 mm · Gap 1.5 mm · Liner 1.2 mm").foregroundStyle(.secondary)
      Spacer()
      OkCancel()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Sketch 1"); Step(label: "Extrude 1"); Step(label: "Fillet 1"); Step(label: "Shell 1 · preview", state: "active")
    RollbackBar()
  }
} states: {
  StatePanel(caption: "Draft", width: 660) {
    HStack(alignment: .top, spacing: 14) {
      Image("SCR-MODEL-07/draft.svg").resizable().frame(width: 340, height: 230).id("E8")
      VStack(alignment: .leading, spacing: 10) {
        Label("Draft").bold()
        FormLayout {
          FormRow("Faces:") { LineEdit("1 face", clearButtonEnabled: true) }.id("E6")
          FormRow("Angle:") { LineEdit("2°").state(.focused); Callout(7) }.id("E7")
          FormRow("Pull direction:") { LineEdit("Top face") }
        }
        Spacer()
        OkCancel()
      }
      .frame(width: 280, height: 230)
    }
  }
  StatePanel(caption: "Wall too thick: the ghost is red and the thinnest place is marked", width: 420) {
    HStack(spacing: 6) { Text("⚠").foregroundStyle(.red); Text("Wall too thick here · Try 2.4 mm").foregroundStyle(.red) }
  }
}
```

**States.**

- no face picked for Shell: with a body selected the ghost is a closed hollow body; the hint is "Click the faces to leave open".
- wall too thick: red ghost, the face of the thinnest place outlined in red, and the panel says why, as "Wall too thick here: 3 mm on both sides needs 6 mm, where the body is 5 mm across. Try 2.4 mm."
- draft not possible on a face: that face is outlined in red, and the panel says "This face cannot lean against the pull direction: <face>".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Wall | value | accepts =name. |
| Faces to open | picked faces | "1 face". |
| Side | Inside or Outside | Inside by default. |
| Layers | 1, or "2: outer + liner" | 2 adds Gap, Liner and Ribs (number). |
| Section preview | drawing in the panel of the body cut through its middle, seen from the front | shows the wall, the gap and the liner with their sizes; the 3D view is not changed. |
| Draft faces | picked faces | Draft only. |
| Angle | value, default 2° | Draft only. |
| Pull direction | arrow on a picked face or plane | Draft only; click it to turn it round. |

</div>

**Entry and exit.**

- entry: Shell or Draft on the toolbar with a body or faces selected.
- closing the panel leaves the view as it was: the section is drawn in the panel, not in the view.

### SCR-MODEL-08 Hole { #scr-model-08 }

**Kind:** — · **Use cases:** [UC-MODEL-08](#uc-model-08) · **Status:** draft

**Purpose.** The member chooses what goes in the hole. The numbers are always visible, so the member can check them, and a screw's can be typed over; those of an insert are locked. The threads and screw standards are described in SCR-MACH-03; both screens are one panel. Only the sizes the type uses are shown: a head for Counterbore and Countersink, its depth for Counterbore.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Hole", id: "SCR-MODEL-08", device: .fit, chrome: "none")

WindowWithStates(title: "cam-slider — HackCAD") window: {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Top face", hint: "Click a face, a sketch point or a round edge") tools: {
    PrintTools(active: "Hole")
  } left: {
    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion"]) {
      TreeWidgetItem("Rail · 2040 × rail_len") { ProcessChip(process: "cut") }
      TreeWidgetItem("Motor end plate") { ProcessChip(process: "print") }
      TreeWidgetItem("Idler end plate") { ProcessChip(process: "print") }
      TreeWidgetItem("Carriage") { ProcessChip(process: "print", on: true) }.selected()
    }
  } viewport: {
    Viewport(picture: "SCR-MODEL-08/viewport.svg", cube: "shared/cube-iso.svg")
  } right: {
    Label("Hole").bold().padding(.horizontal, 6)
    VBoxLayout(spacing: 7) {
      HStack(alignment: .top, spacing: 4) {
        HStack(alignment: .top, spacing: 3) {
          VStack(alignment: .leading, spacing: 3) {
            PictureChoice(picture: "SCR-MODEL-08/simple.svg", name: "Simple")
            PictureChoice(picture: "SCR-MODEL-08/tapped.svg", name: "Tapped")
            PictureChoice(picture: "SCR-MODEL-08/slot.svg", name: "Slot", checked: true)
          }
          VStack(alignment: .leading, spacing: 3) {
            PictureChoice(picture: "SCR-MODEL-08/bore.svg", name: "Counterbore")
            PictureChoice(picture: "SCR-MODEL-08/sink.svg", name: "Countersink")
            PictureChoice(picture: "SCR-MODEL-08/insert.svg", name: "Heat-set insert")
          }
        }
        .id("E1")
        Callout(1)
      }
      FormLayout {
        FormRow("Standard:") { ComboBox(items: ["Metric", "UNC", "UNF"], currentText: "Metric") }
        FormRow("Screw:") { ComboBox(items: ["M3 × 0.5", "M4 × 0.7", "M5 × 0.8", "Custom"], currentText: "M3 × 0.5", editable: true); Callout(2) }.id("E2")
      }
      HStack(spacing: 6) {
        FormLayout {
          FormRow("Diameter:") { LineEdit("3.4 mm") }
        }
        .id("E3")
        Callout(3)
      }
      FormLayout { FormRow("Depth:") { ComboBox(items: ["Through", "Depth"], currentText: "Through"); Callout(4) }.id("E4") }
      HStack(spacing: 6) {
        FormLayout {
          FormRow("Position:") { Text("1 hole") }
          FormRow("Position X:") { LineEdit("70 mm").state(.focused) }
          FormRow("Position Y:") { LineEdit("40 mm") }
        }
        .id("E5")
        Callout(5)
      }
      HStack(spacing: 6) {
        FormLayout {
          FormRow("Length (±):") { LineEdit("1.5 mm") }
          FormRow("Direction:") { LineEdit("0°") }
        }
        .id("E7")
        Callout(7)
      }
      FormLayout {
        FormRow("Closeness:") { VStack(alignment: .leading, spacing: 3) { RadioButton("Close · Ø3.2 mm"); RadioButton("Normal · Ø3.4 mm", checked: true); RadioButton("Loose · Ø3.6 mm") } }
        FormRow("Result:") { Text("Hole 3.4 mm") }
      }
      Spacer()
      OkCancel()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Sketch: carriage"); Step(label: "Extrude 2"); Step(label: "Holes: wheels"); Step(label: "Hole 2 · preview", state: "active")
    RollbackBar()
  }
} states: {
  StatePanel(caption: "Type Tapped: the Thread field appears", width: 640) {
    HStack(alignment: .top, spacing: 14) {
      Image("SCR-MODEL-08/tapped-big.svg").resizable().frame(width: 300, height: 150)
      FormLayout {
        FormRow("Type:") { ComboBox(items: ["Tapped"], currentText: "Tapped") }
        FormRow("Screw:") { ComboBox(items: ["M5 × 0.8"], currentText: "M5 × 0.8") }
        FormRow("Depth:") { LineEdit("10 mm") }
        FormRow("Thread:") { ComboBox(items: ["Shown only", "Modelled"], currentText: "Shown only"); Callout(6) }.id("E6")
      }
      .frame(width: 290)
    }
  }
  StatePanel(caption: "Woodworking: all holes of a router base at once", width: 640) {
    FormLayout {
      FormRow("Screw:") { ComboBox(items: ["#8"], currentText: "#8") }
      FormRow("Position:") { Text("4 holes, one step · follows the round edge") }
      FormRow("Pattern:") { ComboBox(items: ["None", "Router base Milwaukee, 5 1/2 in circle"], currentText: "Router base Milwaukee, 5 1/2 in circle"); Callout(8) }.id("E8")
    }
    .frame(width: 440)
  }
}
```

**States.**

- no position: "Click a face, a sketch point or a round edge".
- off the face: the ghost is red, "This hole misses the part"; OK is off and Enter adds nothing.
- too deep for a blind hole: the ghost and the warning are amber, "Breaks through the other side"; OK still works. A tapped hole has the warning of SCR-MACH-03 instead.
- modelled thread finer than the printer can make: amber, "This thread may not print: use a heat-set insert".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Type | Simple, Counterbore, Tapped, Countersink, Slot, Heat-set insert | picture of the section beside each, in two columns. |
| Screw or insert | list of sizes from the library, the inserts for Heat-set insert | fills in the diameters; "Custom" is for a hole without a screw. The standard above it and the closeness below it are those of SCR-MACH-03. |
| Sizes | diameter for every type; head for Counterbore and Countersink; depth of head for Counterbore | the library's values in the project's units; a screw's can be typed over and are then marked as the member's own (SCR-MACH-03), an insert's cannot. |
| Depth | a list of Through or Depth, with the depth's value beside Depth; Insert length for a Heat-set insert | Through is the default for Simple, Counterbore, Countersink and Slot, a depth of 10 mm for Tapped, the insert's length for Heat-set insert. |
| Position | how many holes are placed, with a cross that takes them away, and X and Y in mm of the last one, measured from the project's origin as seen on the face; a pattern (E8) is placed about the middle of a round edge and stays there; for a single hole sketch points and a round edge are not in the panel yet | each click on the same flat face adds a position, and several positions make one step; a click on another face starts again there. |
| Thread | Shown only, or Modelled | Tapped only; Shown only is the default. |
| Slot | Length (±), 5 mm by default, and Direction as an angle in degrees from X | Slot only; a line or an edge cannot be picked for the direction yet. |
| Pattern | None, or a router base of the library, the member's own measured plates among them | only in projects whose shelves have Router bases; places all holes of that pattern at once about the middle of the round edge, or the point, that is clicked, and fills in the hole size; it cannot be turned. |

</div>

**Entry and exit.**

- entry: H, the toolbar or command search, with or without a face selected; the holes are placed by clicking the face.
- changing the type keeps the position and, where the size exists for it, the screw.

### SCR-MODEL-09 Fit { #scr-model-09 }

**Kind:** — · **Use cases:** [UC-MODEL-08](#uc-model-08) · **Status:** draft

**Purpose.** Fits are chosen by feel. The number comes from the printer and stays visible.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "cam-slider — HackCAD", id: "SCR-MODEL-09", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Pan gear bore", hint: "Choose the fit · Test fit makes five pieces to print · pick the one that fitted") tools: {
  PrintTools(active: "Fit")
} left: {
  LeftPanel(shelves: ["Hardware", "Printer parts", "Motion"]) {
    TreeWidgetItem("Rail · 2040 × rail_len") { ProcessChip(process: "cut") }
    TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
    TreeWidgetItem("Pan gear 60T", expanded: true) {
      TreeWidgetItem("608 bearing") { ProcessChip(process: "bought", on: true) }.selected()
    }
    TreeWidgetItem("Pinion 20T") { ProcessChip(process: "print") }
  }
} viewport: {
  Viewport(picture: "SCR-MODEL-09/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  Label("Fit").bold().padding(.horizontal, 6)
  VBoxLayout(spacing: 10) {
    FormLayout {
      FormRow("Part:") { Text("Ø22"); Spacer(); Callout(1) }.id("E1")
      FormRow("Fit:") {
        VStack(alignment: .leading, spacing: 4) {
          HStack(spacing: 6) { ComboBox(items: ["Clearance · Falls in freely", "Running · Turns or slides", "Slip · Slides in by hand", "Press · Pressed in, holds"], currentText: "Press · Pressed in, holds"); Callout(2) }
          Text("printer.press = 0.05").font(.caption).foregroundStyle(.secondary)
        }
      }.id("E2")
      FormRow("Result:") { Text("Ø22 − 0.05 = Ø21.95").bold(); Spacer(); Callout(3) }.id("E3")
    }
    VStack(alignment: .leading, spacing: 5) {
      HStack(spacing: 6) { ToolButton("Gap section", checked: true); Callout(4) }
      Image("SCR-MODEL-09/gap.svg").resizable().frame(width: 250, height: 130)
      Text("gap 0.05 mm per side · drawn 100:1").foregroundStyle(.secondary)
    }
    .id("E4")
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 6) { Text("Which one fitted?").bold(); Callout(6) }
      HBoxLayout(spacing: 4) { PushButton("0.15"); PushButton("0.1"); PushButton("0.05"); PushButton("0"); PushButton("−0.05") }
    }
    .id("E6")
    FormLayout { FormRow("From:") { Text("From Prusa MK4 · tested 2026-05-03").foregroundStyle(.secondary); Callout(7) }.id("E7") }
    Spacer()
    HBoxLayout(spacing: 6) { Spacer(); PushButton("Cancel"); PushButton("Test fit").id("E5"); Callout(5) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Carriage"); Step(label: "Wheels"); Step(label: "Gear pair"); Step(label: "Post"); Step(label: "Fit 1 · preview", state: "active")
  RollbackBar()
}
```

**States.**

- no printer chosen: E7 reads "Built-in default · Choose a printer".
- no part picked: E1 reads "Click the part that goes in"; Result, the source line and E6 stay empty and Test fit is off.
- shared printer profile that the member may not change: not built (the printer is the project's own copy).

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Part that goes in | the picked part or body | its size only: "Ø8" for a round part, "40 × 20" for another. |
| Fit | drop-down: Clearance, Running, Slip, Press, each with its feel ("Slip · Slides in by hand") | under it the value: "printer.slip = 0.2", or "built-in slip = 0.2" when no printer has one. |
| Result | the size that will be made, as a sum | "Ø8 + 0.2 per side = Ø8.4"; a press fit subtracts: "Ø8 − 0.05 = Ø7.95". |
| Gap section | a toggle button in the panel and, under it, a magnified section of the part, the wall and the gap, with its size and scale ("gap 0.2 mm per side · drawn 50:1") | opens by itself when a fit is chosen; the button closes it. |
| Test fit | the panel's OK button | adds five test pieces of this fit, with gaps 0.05 mm apart around the current one, as a part of their own ("Test fit · Slip"), ready to print. |
| "Which one fitted?" | a row of five gap buttons: the gaps of the last test pieces of this fit, else the five around the current gap | the picked gap is saved to the project's printer with today's date. |
| Source line | where the value comes from | "From Prusa MK4 · tested 2026-12-20", "From Prusa MK4 · not tested on it", or "Built-in default". |

</div>

**Entry and exit.**

- entry: Fit on the toolbar (3D print), with a body or a face of it selected or picked in the view; also the Part it holds field of Extrude (SCR-MODEL-05 E7), which makes a socket; and the Fit row of Edge profile (SCR-MODEL-12 E4). No hole or inserted-part menu yet.
- saving a test result updates every use of that fit in the project, and the hint bar says how many ("Saved 0.25 mm · 6 places updated").

### SCR-MODEL-10 Split, Lip and Two-part enclosure { #scr-model-10 }

**Kind:** — · **Use cases:** [UC-MODEL-07](#uc-model-07) · **Status:** draft

**Purpose.**

Split divides a body; the enclosure runs the whole sequence for a case. Both use the same fields for joining the halves.

As built (#137): the Lip tool's Split list ends with "Two bodies you click", for halves made by hand or brought from
another tool. Its panel then shows a Bodies row, "Lip on … · groove in …", in place of Wall and Lip on.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Split, Lip and Two-part enclosure", id: "SCR-MODEL-10", device: .fit, chrome: "none")

WindowWithStates(title: "flying-toaster — HackCAD") window: {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "2 bodies selected", hint: "Shown pulled apart so you can see both layers and the pins") tools: {
    PrintTools(active: "Split")
  } left: {
    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion", "Electronics"]) {
      TreeWidgetItem("Outer") { ProcessChip(process: "print", on: true) }.selected()
      TreeWidgetItem("Liner") { ProcessChip(process: "print", on: true) }.selected()
      TreeWidgetItem("Lever + spring") { ProcessChip(process: "print") }
    }
  } viewport: {
    Viewport(picture: "SCR-MODEL-10/viewport.svg", cube: "shared/cube-iso.svg")
  } right: {
    Label("Split").bold().padding(.horizontal, 6)
    VBoxLayout(spacing: 11) {
      FormLayout {
        FormRow("Make:") { ComboBox(items: ["Split a body", "Two-part enclosure", "Lip on a split"], currentText: "Split a body") }
      }
      FormLayout {
        FormRow("Bodies:") { LineEdit("Outer + liner, both"); Callout(1) }.id("E1")
      }
      HStack(spacing: 6) {
        FormLayout {
          FormRow("Split at:") { LineEdit("Right plane", clearButtonEnabled: true) }
          FormRow("Offset:") { LineEdit("0 mm").state(.focused) }
        }
        .id("E2")
        Callout(2)
      }
      FormLayout {
        FormRow("Join with:") { ComboBox(items: ["None", "Alignment pins", "Dovetails", "Screw bosses"], currentText: "Alignment pins"); Callout(3) }.id("E3")
        FormRow("How many:") { SpinBox(value: 3).frame(width: 60); Callout(4) }.id("E4")
        FormRow("Clearance:") { LineEdit("Slip fit of the printer"); Callout(5) }.id("E5")
      }
      Spacer()
      OkCancel()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Extrude 1"); Step(label: "Fillet 1"); Step(label: "Shell 1"); Step(label: "Sweep 1"); Step(label: "Split 1 · preview", state: "active")
    RollbackBar()
  }
} states: {
  StatePanel(caption: "Two-part enclosure, on the retro handheld case", width: 690) {
    HStack(alignment: .top, spacing: 14) {
      Image("SCR-MODEL-10/enclosure.svg").resizable().frame(width: 330, height: 230)
      VStack(alignment: .leading, spacing: 10) {
        Label("Two-part enclosure").bold()
        FormLayout {
          FormRow("Wall:") { LineEdit("2 mm"); Callout(6) }.id("E6")
          FormRow("Split at height:") { LineEdit("11 mm"); Callout(7) }.id("E7")
        }
        HStack(spacing: 6) {
          FormLayout {
            FormRow("Lip on:") { ComboBox(items: ["Back half", "Front half"], currentText: "Back half") }
            FormRow("Clearance:") { LineEdit("0.2 mm") }
          }
          .id("E8")
          Callout(8)
        }
        OkCancel()
      }
      .frame(width: 310)
    }
  }
  StatePanel(caption: "Lip, for two bodies that are already split", width: 690) {
    HStack(alignment: .top, spacing: 14) {
      Image("SCR-MODEL-10/lip.svg").resizable().frame(width: 330, height: 150)
      VStack(alignment: .leading, spacing: 10) {
        Label("Lip").bold()
        HStack(spacing: 6) {
          FormLayout {
            FormRow("Split:") { ComboBox(items: ["Split 1", "Two bodies you click"], currentText: "Split 1") }
            FormRow("Wall:") { LineEdit("2 mm") }
            FormRow("Lip on:") { ComboBox(items: ["Back half", "Front half"], currentText: "Back half") }
            FormRow("Clearance:") { LineEdit("0.2 mm") }
          }
          .id("E9")
          Callout(9)
        }
        OkCancel()
      }
      .frame(width: 310)
    }
  }
}
```

**States.**

- the plane misses the body: the ghost is red and the panel says "The plane does not cross this body".
- no room for pins: the ghost is red and the panel names each pin or boss concerned, "Not enough material for pin 1 and pin 2. Move them, use smaller pins or screws, or fewer."
- enclosure preview: the upper half is lifted so that the lip can be seen.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Bodies | picked bodies | bodies that share a shell are offered together: "Outer + liner, both". |
| Split at | plane or flat face, with an offset | the plane starts in the middle of the body and can be dragged. |
| Join with | None, Alignment pins, Dovetails, Screw bosses | one of them is chosen in the panel (the core takes pins and bosses together). |
| Number and size | of pins, dovetails or bosses; screw size for bosses | defaults 3 pins and M2 bosses. |
| Clearance | value, or "Slip fit of the printer" | from the printer unless a value is set. |
| Enclosure: Wall | value | Two-part enclosure only. |
| Enclosure: Split at | height | Two-part enclosure only. |
| Enclosure: Lip | which half carries the lip, Back half or Front half, with Clearance | Two-part enclosure only; the other half gets the groove. |
| Lip tool | the split, or "Two bodies you click", its wall, which half carries the lip, Clearance | for two bodies that are already split; the other half gets the groove. With two bodies, Wall and Lip on are hidden: the first body clicked or selected gets the lip, the second the groove, and the wall is measured along the seam (R-FEAT-034); the hint bar asks for each in turn. |

</div>

**Entry and exit.**

- entry: Split on the toolbar; its panel offers Split a body, Two-part enclosure or Lip on a split.
- pins and bosses can be dragged along the cut face.
- committing the enclosure adds a group "Two-part enclosure" to the history with Shell, Split and Lip inside it.

### SCR-MODEL-11 Pattern, Mirror and Combine { #scr-model-11 }

**Kind:** — · **Use cases:** [UC-MODEL-09](#uc-model-09) · **Status:** draft

**Purpose.**

Copies are always equal to the original. Mirror says what it does in its tooltip, because members expected more from it than a mirror image.

One tool serves Pattern, Mirror and Combine: the panel shows the fields of the one that is started. Keep linked switched off is a step of its own in the undo history.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Pattern, Mirror and Combine", id: "SCR-MODEL-11", device: .fit, chrome: "none")

WindowWithStates(title: "bit-bins — HackCAD") window: {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "Cell (body)", hint: "Counts accept parameters") tools: {
    PrintTools(active: "Pattern")
  } left: {
    LeftPanel {
      TreeWidgetItem("Baseplate", expanded: true) {
        TreeWidgetItem("Cell") { ProcessChip(process: "print", on: true) }.selected()
        TreeWidgetItem("Sketch: cell")
        TreeWidgetItem("Sketch: edge profile")
      }
    }
  } viewport: {
    Viewport(picture: "SCR-MODEL-11/viewport.svg", cube: "shared/cube-iso.svg")
  } right: {
    Label("Pattern").bold().padding(.horizontal, 6)
    VBoxLayout(spacing: 11) {
      FormLayout { FormRow("Items:") { LineEdit("Cell (body)", clearButtonEnabled: true); Callout(1) }.id("E1") }
      VStack(alignment: .leading, spacing: 5) {
        HStack(spacing: 6) { Text("Kind:"); Callout(2) }
        SegmentedControl(items: ["Linear", "Circular", "Along path"], selection: "Linear")
      }
      .id("E2")
      VStack(alignment: .leading, spacing: 9) {
        HStack(spacing: 6) { Text("Direction 1").bold(); Callout(3) }
        FormLayout {
          FormRow("Count:") { LineEdit("=plate_x").state(.focused) }
          FormRow("Spacing:") { LineEdit("=grid"); CheckBox("Fit evenly"); Callout(6) }.id("E6")
        }
        CheckBox("Direction 2", checked: true)
        FormLayout {
          FormRow("Count:") { LineEdit("=plate_y") }
          FormRow("Spacing:") { LineEdit("=grid"); CheckBox("Fit evenly") }
        }
      }
      .padding(7).border(.separator).cornerRadius(3).id("E3")
      HBoxLayout(spacing: 6) { CheckBox("Merge into one body", checked: true).id("E7"); Callout(7); Spacer() }
      Text("3 by 2, 6 copies").foregroundStyle(.secondary)
      Spacer()
      OkCancel()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Sketch: cell"); Step(label: "Sketch: profile"); Step(label: "Edge profile 1"); Step(label: "Pattern 1 · preview", state: "active")
    RollbackBar()
  }
} states: {
  StatePanel(caption: "Kind Circular", width: 320) {
    Image("SCR-MODEL-11/circular.svg").resizable().frame(width: 298, height: 110)
    HStack(spacing: 6) {
      FormLayout {
        FormRow("Axis:") { LineEdit("Centre hole") }
        FormRow("Count:") { SpinBox(value: 6) }
        FormRow("Angle:") { LineEdit("360°") }
      }
      .id("E4")
      Callout(4)
    }
  }
  StatePanel(caption: "Kind Along path", width: 320) {
    Image("SCR-MODEL-11/path.svg").resizable().frame(width: 298, height: 110)
    HStack(spacing: 6) {
      VStack(alignment: .leading, spacing: 8) {
        FormLayout {
          FormRow("Path:") { LineEdit("Sketch 2 · spline") }
          FormRow("Count:") { SpinBox(value: 6) }
        }
        RadioButton("Keep upright", checked: true); RadioButton("Follow the path")
      }
      .id("E5")
      Callout(5)
    }
  }
  StatePanel(caption: "Mirror, on the camera slider's end plate", width: 420) {
    HStack(spacing: 6) {
      ToolButton("Mirror", checked: true)
      Text("Makes a matching copy on the other side").font(.caption).padding(5).background(.surface).border(.separator).id("E12")
      Callout(12)
    }
    Image("SCR-MODEL-11/mirror.svg").resizable().frame(width: 398, height: 146)
    FormLayout { FormRow("Mirror plane:") { LineEdit("Mid-plane of Rail"); Callout(8) }.id("E8") }
    HBoxLayout(spacing: 6) { Toggle("Keep linked", isOn: true).id("E9"); Callout(9); Spacer() }
    HStack(spacing: 6) {
      HStack(spacing: 8) { Text("Make this an idler end").padding(6).background(.surface).border(.separator); Text("Slot length:"); LineEdit("10 mm").frame(width: 64) }.id("E11")
      Callout(11)
    }
  }
  StatePanel(caption: "Combine", width: 320) {
    Image("SCR-MODEL-11/combine.svg").resizable().frame(width: 298, height: 110)
    HStack(spacing: 6) {
      VStack(alignment: .leading, spacing: 8) {
        FormLayout {
          FormRow("Body:") { LineEdit("Base") }
          FormRow("Other bodies:") { LineEdit("Post") }
        }
        SegmentedControl(items: ["Join", "Cut", "Intersect"], selection: "Join")
        CheckBox("Keep the other bodies")
      }
      .id("E10")
      Callout(10)
    }
  }
}
```

**States.**

- count 0: no copies and no original; the panel says "0 copies: the original goes too"; the step stays in the history, marked "0 copies".
- count 1: only the original, "1 copy".
- copies that miss the body: the step is amber, "2 copies do not touch the part."
- bodies that do not touch when merged: "These bodies do not touch, so they stay separate."
- no motor holes on the copy: E11 is grey with "Works on a copy of a motor mount".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Items | the picked body | "Cell (body)"; steps are picked through the API only. |
| Kind | Linear, Circular, Along path | changes the fields below; Along path is grey, "Along path comes in a later version; the API can do it already". |
| Linear | Direction 1 and 2, each with Count and Spacing | the second direction is off by default. |
| Circular | Axis (X, Y or Z through the origin, Z by default), Count, Angle (360° by default) | equal spacing over the angle. |
| Along path | Path, Count, Keep upright or follow the path | — |
| Spacing | a value, or Fit evenly | with Fit evenly the field becomes Over: the length, from the origin, that the copies share. |
| Merge into one body | tick box | for bodies. |
| Mirror plane | Right, Front or Top plane with an offset, Mid-plane across X, Y or Z of the body, or A flat face | Mirror only. |
| Keep linked | switch, on by default | Mirror only. |
| Combine | Body, Other bodies, Join / Cut / Intersect, Keep the other bodies | Combine only. |
| Make this an idler end… | item of the Insert menu in the Model workspace, on a mirrored copy | asks for the slot length in the panel, default 10 mm. |
| Mirror help | on the tool | the card says "Copy to the other side"; the command search says "Makes a matching copy on the other side". |

</div>

**Entry and exit.**

- entry: P for Pattern; Mirror and Combine on the toolbar.
- in the viewport each copy has a dot; a click on the dot skips that copy.

### SCR-MODEL-12 Edge profile { #scr-model-12 }

**Kind:** — · **Use cases:** [UC-MODEL-10](#uc-model-10) · **Status:** draft

**Purpose.**

Pick a profile, pick the edges. The path and the corners are worked out by the tool.

**As built (#47).** The profile is chosen from the part's sketches in a drop-down; the pictures of recent profiles and a "Sketch a new one" button that opens a sketch across the first edge are not built yet, so a new profile is drawn with the Sketch tool first. The sketch can lie on any plane: its own X runs into the face the edge bounds and its Y up the other face. While the tool is on, a new sketch appears in the list.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "bit-bins — HackCAD", id: "SCR-MODEL-12", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "8 edges selected", hint: "") tools: {
  PrintTools(active: "Edge profile")
} left: {
  LeftPanel {
    TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
    TreeWidgetItem("Bin", expanded: true) {
      TreeWidgetItem("Bin body") { ProcessChip(process: "print", on: true) }.selected()
      TreeWidgetItem("Sketch 3")
    }
  }
} viewport: {
  Viewport(picture: "SCR-MODEL-12/viewport.svg", cube: "shared/cube-iso.svg")
} right: {
  Label("Edge profile").bold().padding(.horizontal, 6)
  VBoxLayout(spacing: 11) {
    FormLayout { FormRow("Profile:") { ComboBox(items: ["Sketch 3", "Sketch 2"], currentText: "Sketch 3"); Callout(1) }.id("E1") }
    FormLayout { FormRow("Edges:") { Text("8 edges"); ToolButton("×"); Callout(2) }.id("E2") }
    VStack(alignment: .leading, spacing: 5) {
      HStack(spacing: 6) { Text("Operation:"); Callout(3) }
      SegmentedControl(items: ["Cut", "Join", "New body"], selection: "Join")
    }
    .id("E3")
    FormLayout { FormRow("Fit:") { ComboBox(items: ["None", "Clearance", "Running", "Slip", "Press"], currentText: "None"); Callout(4) }.id("E4") }
    FormLayout { FormRow("Turn:") { PushButton("Upside down", checked: true); PushButton("Other side"); Callout(5) }.id("E5") }
    FormLayout { FormRow("Inset:") { LineEdit("0 mm").state(.focused); Callout(6) }.id("E6") }
    Spacer()
    OkCancel()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Foot"); Step(label: "Pattern 2"); Step(label: "Extrude 1"); Step(label: "Shell 1"); Step(label: "Edge profile 2 · preview", state: "active")
  RollbackBar()
}
```

**States.**

- no profile yet: "Pick a profile sketch, or sketch a new one" in the status bar; with a profile and no edge, "Click the edges to run the profile along".
- open profile: "This profile is open: close it or use Sweep".
- profile too wide for a corner: the corner is red, "Profile too wide for this corner: <the corner's name>" in red in the panel, and OK is off.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Profile | drop-down of the sketches of the part, newest first, "Pick a sketch" while none is chosen | the profile is read in the sketch's own X and Y, whatever plane it lies on. |
| Edges | the number of picked edges ("8 edges"), with a cross that takes them all away | a click on an edge picks its tangent chain; a click on a picked edge takes its chain out. |
| Operation | three toggle buttons Cut, Join, New body | Cut by default. |
| Fit | None, Clearance, Running, Slip, Press, each with what it does ("Slip · Slides in by hand") | the gap makes a cut larger and a join or a new body smaller. |
| Upside down and Other side | two toggle buttons in the row Turn | turn the profile over or to the other side of the edge. |
| Inset | value, default 0 | moves the profile away from the edge. |

</div>

**Entry and exit.**

- entry: Edge profile on the Model toolbar, or the search.
- the ghost appears with the first edge and grows with each further edge.

### SCR-MODEL-13 Revolve, Sweep and Loft { #scr-model-13 }

**Kind:** — · **Use cases:** [UC-MODEL-10](#uc-model-10) · **Status:** draft

**Purpose.**

Three tools with one layout: a profile, and what guides it.

As built (#30), the panels are the plain form of the Extrude properties: one row per pick, with a cross that clears it, the Operation as a list, and the picks listed in words so that a member can follow them without the view. Picking an edge of a body (E2, E4), the angle arrow (E3), Follow face (E6), guide curves (E8), the red bend of a sweep (S3) and dragging the matching points of a loft (S4) are not built yet; the core has Follow face and guide curves. Since #254 the axis can also be the X, Y or Z line of the origin or the sketch's own x or y, drawn while Revolve is open and lit under the pointer once the profile is picked.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Revolve, Sweep and Loft", id: "SCR-MODEL-13", device: .fit, chrome: "none")

WindowWithStates(title: "flying-toaster — HackCAD") window: {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "1 spline selected", hint: "Sketch the path on the front face, then sweep") tools: {
    PrintTools(active: "Sweep")
  } left: {
    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion", "Electronics"]) {
      TreeWidgetItem("Body", expanded: true) {
        TreeWidgetItem("Outer") { ProcessChip(process: "print") }
        TreeWidgetItem("Sketch: swoosh").selected()
      }
      TreeWidgetItem("Lever + spring") { ProcessChip(process: "print") }
    }
  } viewport: {
    Viewport(picture: "SCR-MODEL-13/viewport.svg", cube: "shared/cube-iso.svg")
  } right: {
    Label("Sweep").bold().padding(.horizontal, 6)
    VBoxLayout(spacing: 11) {
      FormLayout {
        FormRow("Profile") { LineEdit("Circle (or click a region)", clearButtonEnabled: true); Callout(1) }.id("E1")
        FormRow("Path") { LineEdit("1 curve", clearButtonEnabled: true); Callout(4) }.id("E4")
      }
      VStack(alignment: .leading, spacing: 5) {
        HStack(spacing: 6) { Text("Profile along the path"); Callout(5) }
        RadioButton("Follow the path", checked: true); RadioButton("Keep upright")
      }
      .id("E5")
      FormLayout {
        FormRow("Follow face") { Text("not in the panel yet").font(.caption).foregroundStyle(.secondary); Callout(6) }.id("E6")
        FormRow("Guide curves") { Text("Loft: not in the panel yet").font(.caption).foregroundStyle(.secondary); Callout(8) }.id("E8")
        FormRow("Circle Ø") { LineEdit("2 mm").state(.focused); Callout(7) }.id("E7")
        FormRow("Operation") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "Join"); Callout(9) }.id("E9")
      }
      Spacer()
      OkCancel()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Shell 1"); Step(label: "Spring 1"); Step(label: "Sketch: swoosh"); Step(label: "Sweep 1 · preview", state: "active")
    RollbackBar()
  }
} states: {
  StatePanel(caption: "Revolve, on the coffee table's leg", width: 690) {
    HStack(alignment: .top, spacing: 14) {
      Image("SCR-MODEL-13/revolve.svg").resizable().frame(width: 330, height: 230)
      VStack(alignment: .leading, spacing: 10) {
        Label("Revolve").bold()
        FormLayout {
          FormRow("Profile") { LineEdit("1 region", clearButtonEnabled: true) }
          FormRow("Axis") { LineEdit("Centre line"); Callout(2) }.id("E2")
          FormRow("Angle") { LineEdit("360.00°").state(.focused); Callout(3) }.id("E3")
          FormRow("Operation") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "Intersect") }
        }
        OkCancel()
      }
      .frame(width: 310)
    }
  }
  StatePanel(caption: "Loft, from a circle to a square", width: 690) {
    HStack(alignment: .top, spacing: 14) {
      Image("SCR-MODEL-13/loft.svg").resizable().frame(width: 330, height: 230)
      VStack(alignment: .leading, spacing: 10) {
        Label("Loft").bold()
        FormLayout {
          FormRow("Profiles") { ListWidget { ListWidgetItem("Sketch 2").selected(); ListWidgetItem("Sketch 1") } }
          FormRow("Operation") { ComboBox(items: ["New body", "Join", "Cut", "Intersect"], currentText: "New body") }
        }
        OkCancel()
      }
      .frame(width: 310)
    }
  }
}
```

**States.**

- missing input: the hint bar asks for the next pick: "Click a closed region to turn" and "Now click the axis" (Revolve; a click on nothing: "That is not an axis. Click a line of the sketch, its x or y, or the X, Y or Z line of the origin"; on an origin line out of the profile's plane: "Z does not lie in the plane of Sketch 1. Click an axis in it"), "Click a closed region, or click the path for a round profile" and "Now click the path" (Sweep), "Click a closed region: the first profile" and "Now click the next profile" (Loft); then "Enter adds the step · Esc cancels", for Sweep and Loft "Click more to add them · Enter adds the step · Esc cancels".
- profile crosses the axis: the ghost, thin lines of the profile turned through the angle, is drawn red, and the hint bar and the panel say "The profile crosses the axis"; Enter adds nothing.
- path too tight: red at the bend, "The path bends more tightly than the profile allows"; as built only the panel says why the step could not be built, and the step is taken back.
- loft profiles out of order: a thin line through the middles of the profiles, in order, is drawn, red when it turns back on itself, and the hint bar says "The profiles are out of order · Alt+Up and Alt+Down in the list move them"; matching points are not shown and cannot be dragged yet.
- added: the panel closes, the new body is selected and "Revolve 1 added" is announced; a step the core cannot build is taken back and the panel says why.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Profile | picked region | Revolve and Sweep show how many regions are picked (1 region, 2 regions) with a cross that picks nothing; Sweep with none picked reads "Circle (or click a region)"; Loft takes two or more, each a region of its own sketch, in a list in order (named by the sketch, followed by · region 2 when it has several). |
| Axis | a line of the profile's sketch, often its construction line, the sketch's own x or y, or the X, Y or Z line of the origin in its plane | Revolve only; shows the line's name ("Line 5", "Sketch x", "Y"), "Click a line or an axis" while none is picked; while Revolve is open the origin's lines are drawn in their colours through the model and the sketch's x and y through its origin; once the profile is picked the one under the pointer lights and a click takes it; a straight edge of a body cannot be picked yet. |
| Angle | 360° by default | Revolve only; typed in a number field from 0.01° to 360° (tooltip "360° makes a whole turn"); the ghost turns as it is typed; no arrow to drag yet. |
| Path | connected lines, arcs or splines of one sketch | Sweep only; shows "2 curves" with a cross that picks no path; edges of a body cannot be picked yet. |
| Profile along the path | the words "Profile along the path" above the choices Follow the path (checked) and Keep upright | Sweep only. |
| Follow face | switch with a face picker | Sweep only; keeps the profile on a curved face; not in the panel yet (the project file and the core have it). |
| Circle Ø | quick round profile without a sketch, 10 mm by default | Sweep only; shown while no region is picked; while it is typed in, the value shows below it ("= 10 mm"). |
| Guide curves | optional | Loft only; not in the panel yet (the project file and the core have them). |
| Operation | a list of New body, Join, Cut, Intersect | as for Extrude. |

</div>

**Entry and exit.**

- entry: R for Revolve outside a sketch; Sweep and Loft on the toolbar of a machining project, and in the search and More elsewhere.

### SCR-MODEL-14 Text, artwork and scales { #scr-model-14 }

**Kind:** — · **Use cases:** [UC-MODEL-11](#uc-model-11) · **Status:** draft

**Purpose.**

One tool puts lettering, drawings and rulers on a face. The fence scale is ready-made, because members set the direction wrong when they built it themselves.

As built (#80) the panel shows only the rows that belong to the source. While a finished step is changed there is no ghost: OK shows the result. On a curved face the artwork cannot be dragged; another click moves it.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Text, artwork and scales", id: "SCR-MODEL-14", device: .fit, chrome: "none")

WindowWithStates(title: "router-table-top — HackCAD") window: {
  AppWindow(type: "Woodworking", selected: "Top face", hint: "Pick the bit opening to set zero · rules run toward the fence") tools: {
    ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole")
    ToolButton("Pattern"); ToolButton("Turning profile")
    ToolButton("Engrave", checked: true)
    ToolButton("Inlay"); ToolButton("Text")
  } left: {
    LeftPanel(shelves: ["Lumber", "Sheet goods", "Hardware"]) {
      TreeWidgetItem("Table top", expanded: true) {
        TreeWidgetItem("Top board") { ProcessChip(process: "cut", on: true) }.selected()
        TreeWidgetItem("Pocket: slots"); TreeWidgetItem("Hole: opening"); TreeWidgetItem("Holes: screws")
      }
    }
  } viewport: {
    Viewport(picture: "SCR-MODEL-14/viewport.svg", cube: "shared/cube-top.svg")
  } right: {
    Label("Engrave").bold().padding(.horizontal, 6)
    VBoxLayout(spacing: 10) {
      FormLayout {
        FormRow("Source:") { ComboBox(items: ["Text", "Drawing file", "Sketch", "Scale"], currentText: "Scale"); Callout(1) }.id("E1")
        FormRow("Preset:") { ComboBox(items: ["None", "Fence scale"], currentText: "Fence scale"); Callout(7) }.id("E7")
      }
      HStack(spacing: 6) {
        FormLayout {
          FormRow("Length:") { LineEdit("7 1/2 in") }
          FormRow("Tick every:") { LineEdit("1/4 in") }
          FormRow("Number every:") { LineEdit("1 in") }
          FormRow("Zero point:") { LineEdit("Bit opening") }
          FormRow("Direction:") { ComboBox(items: ["Front to back"], currentText: "Front to back") }
        }
        .id("E6")
        Callout(6)
      }
      HBoxLayout(spacing: 6) { CheckBox("Left-right rule").id("E8"); Callout(8); Spacer() }
      FormLayout { FormRow("Rules apart:") { LineEdit("24 in"); Callout(10) }.id("E10") }
      HStack(spacing: 6) {
        VStack(alignment: .leading, spacing: 7) {
          Text("Result:")
          SegmentedControl(items: ["Emboss (raise)", "Engrave (sink)"], selection: "Engrave (sink)")
          FormLayout { FormRow("Depth:") { LineEdit("0.02 in").state(.focused) } }
        }
        .id("E4")
        Callout(4)
      }
      HBoxLayout(spacing: 6) { CheckBox("Through").id("E11"); Callout(11); Spacer() }
      FormLayout { FormRow("Thinnest line:") { LineEdit("0.4 mm"); Callout(12) }.id("E12") }
      HStack(spacing: 6) {
        FormLayout {
          FormRow("Position:") { LineEdit("0 in"); LineEdit("0 in"); PushButton("Middle") }
          FormRow("Angle:") { LineEdit("0°") }
        }
        .id("E5")
        Callout(5)
      }
      Spacer()
      OkCancel()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Stock: MDF"); Step(label: "Cut: Table top"); Step(label: "Sketch 1"); Step(label: "Pocket: slots"); Step(label: "Hole: opening"); Step(label: "Holes: screws"); Step(label: "Engrave 1 · preview", state: "active")
    RollbackBar()
  }
} states: {
  StatePanel(caption: "Source Text, on the flying toaster", width: 690) {
    HStack(alignment: .top, spacing: 14) {
      Image("SCR-MODEL-14/text.svg").resizable().frame(width: 330, height: 130)
      HStack(spacing: 6) {
        FormLayout {
          FormRow("Text:") { LineEdit("TOAST").state(.focused) }
          FormRow("Font:") { ComboBox(items: ["Inter Bold"], currentText: "Inter Bold") }
          FormRow("Height:") { LineEdit("12 mm") }
        }
        .id("E2")
        Callout(2)
      }
      .frame(width: 310)
    }
  }
  StatePanel(caption: "Source a drawing file, after it is dropped on a face", width: 690) {
    HStack(alignment: .top, spacing: 14) {
      Image("SCR-MODEL-14/art.svg").resizable().frame(width: 330, height: 130)
      VStack(alignment: .leading, spacing: 10) {
        FormLayout {
          FormRow("Drawing file:") { LineEdit("wings.svg", clearButtonEnabled: true) }
          FormRow("Width:") { LineEdit("60 mm"); Callout(3) }.id("E3")
        }
        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 6) { Text("14 closed outlines · 2 open"); PushButton("Show"); Callout(9) }
          CheckBox("Close gaps under 0.01 mm")
        }
        .id("E9")
      }
      .frame(width: 310)
    }
  }
}
```

**States.**

- empty: "Type text, or drop an SVG or DXF file on a face".
- file cannot be read: the name of the file and the reason, such as "This file has no outlines, only text. Turn the text into paths in the program that made it."
- lettering too fine for the printer or bit: amber, "The thinnest line is 0.321 mm: lines thinner than 0.4 mm may not print."; only when a printer is chosen; with a width in E12 it ends "are too thin for this bit." instead.
- runs over the edge: amber outline, "Runs over the edge of the face."; OK stays on.
- missing font or character: "This computer doesn't have Futura. If you change the words, Inter Bold is used instead."; the outlines stay as they are until then; a character the font lacks is named and comes from the built-in font.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Source | Text, a drawing file, a sketch, or a scale | a list; a file can also be dropped on a face. |
| Text, Font, Height | fields | Text only. |
| Width | value; the height follows | drawing files only; starts at the size stored in the file; for a file without units the panel asks to check it. |
| Result | "Emboss (raise)" or "Engrave (sink)" | with Height or Depth; Text begins raised, Engrave begins sunk. |
| Position | two numbers, right and up from the middle of the face, or dragged; angle | snaps to the middle of the face; a button puts it back there; from the zero point for a scale that has one. |
| Scale | Length, Tick every, Number every, Zero point, Direction | scales only; Zero point is a round edge that was clicked, or the middle of the face. |
| Fence scale | preset | two rules front to back, one at each end of the fence, zero at the clicked bit opening, readable from the front. |
| Left-right rule | tick box, off by default | Fence scale only. |
| File report | after a drop | "14 closed outlines · 2 open", with Show for the loose ends and the tick box "Close gaps under 0.01 mm"; texts in the file are left out and counted. |
| Rules apart | the distance between the two rules | Fence scale only; at first as far as the face allows, 24 in at most. |
| Through | tick box, off by default | engraving only; without it a depth that goes through the part is refused. |
| Thinnest line | the width of the bit or line that the member will use | empty means the nozzle of the chosen printer. |

</div>

**Entry and exit.**

- entry: Text on the toolbar of Woodworking and 3D print, Engrave on that of Woodworking, or dropping a file on a face.
- a double-click on the step reopens the text for editing.

### SCR-MODEL-15 Print features { #scr-model-15 }

**Kind:** — · **Use cases:** [UC-MODEL-12](#uc-model-12) · **Status:** draft

**Purpose.**

Four small mechanisms with one layout: what is joined, how it moves, and the gap.

As built (#136, #137): one Print features tool on the 3D-print toolbar holds the four kinds (snap fit, living hinge,
spring, diffuser) behind a Make choice; dragging hooks or a spring in the viewport (I2) is not built yet. The diffuser
picks one edge, not bodies: its row names the body the edge is on ("Edge of Front shell"), its sizes come from R-FEAT-033
rather than the printer, so it has no Clearance row and no why line, and its Material is an editable list whose only
item is "Translucent white". A living hinge whose gap is less than 3.2 times its thickness fails with "The gap must be
at least … mm for the hinge to fold shut."

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/model"
@Screen(title: "Print features", id: "SCR-MODEL-15", device: .fit, chrome: "none")

WindowWithStates(title: "flying-toaster — HackCAD") window: {
  AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", units: "mm · 0.01", selected: "2 bodies selected", hint: "Body shown with the spring behind the front wall") tools: {
    PrintTools(active: "Print features")
  } left: {
    LeftPanel(shelves: ["Hardware", "Printer parts", "Motion", "Electronics"]) {
      TreeWidgetItem("Outer") { ProcessChip(process: "print") }
      TreeWidgetItem("Liner") { ProcessChip(process: "print", on: true) }.selected()
      TreeWidgetItem("Lever") { ProcessChip(process: "print", on: true) }.selected()
    }
  } viewport: {
    Viewport(picture: "SCR-MODEL-15/viewport.svg", cube: "shared/cube-iso.svg")
  } right: {
    Label("Spring").bold().padding(.horizontal, 6)
    VBoxLayout(spacing: 11) {
      HStack(spacing: 6) {
        FormLayout {
          FormRow("Moving body:") { LineEdit("Lever", clearButtonEnabled: true) }
          FormRow("Fixed body:") { LineEdit("Liner", clearButtonEnabled: true) }
          FormRow("Type:") { ComboBox(items: ["Zigzag flexure"], currentText: "Zigzag flexure") }
          FormRow("Turns:") { SpinBox(value: 4) }
          FormRow("Travel:") { LineEdit("=lever_travel") }
          FormRow("Pressed:") { ComboBox(items: ["Down (−Z)"], currentText: "Down (−Z)") }
          FormRow("Show:") { ComboBox(items: ["Released", "Compressed"], currentText: "Released") }
        }
        .id("E3")
        Callout(3)
      }
      FormLayout {
        FormRow("Clearance:") { LineEdit("0.4 mm").state(.focused).frame(width: 64); PushButton("Test fit").id("E6"); Callout(6) }
      }
      HStack(spacing: 6) { Text("0.4 mm: print-in-place gap for this printer").font(.caption).foregroundStyle(.secondary).id("E5"); Callout(5) }
      Divider()
      Text("Travel 30 mm · Clearance 0.4 mm").foregroundStyle(.secondary)
      Spacer()
      OkCancel()
    }
    .padding(6).frame(maxHeight: .infinity)
  } history: {
    Step(label: "Shell 1"); Step(label: "Lever slot"); Step(label: "Lever"); Step(label: "Spring 1 · preview", state: "active")
    RollbackBar()
  }
} states: {
  StatePanel(caption: "Snap fit", width: 450) {
    Image("SCR-MODEL-15/snap.svg").resizable().frame(width: 300, height: 120)
    HStack(spacing: 6) {
      FormLayout {
        FormRow("Body with hook:") { LineEdit("Front shell") }
        FormRow("Body with catch:") { LineEdit("Back shell") }
        FormRow("Number:") { SpinBox(value: 2) }
        FormRow("Width:") { LineEdit("8 mm") }
        FormRow("Thickness:") { LineEdit("1.6 mm") }
        FormRow("Overlap:") { LineEdit("0.6 mm") }
        FormRow("Clearance:") { LineEdit("0.2 mm"); PushButton("Test fit") }
      }
      .id("E1")
      Callout(1)
    }
  }
  StatePanel(caption: "Living hinge", width: 450) {
    Image("SCR-MODEL-15/hinge.svg").resizable().frame(width: 300, height: 120)
    HStack(spacing: 6) {
      FormLayout {
        FormRow("Body 1:") { LineEdit("Box") }
        FormRow("Body 2:") { LineEdit("Lid") }
        FormRow("Thickness:") { LineEdit("0.4 mm") }
        FormRow("Gap:") { Label("2 mm") }
      }
      .id("E2")
      Callout(2)
    }
    Text("PETG, PP or TPU last longer in a hinge than PLA.").font(.caption).foregroundStyle(.secondary)
  }
  StatePanel(caption: "Diffuser", width: 450) {
    Image("SCR-MODEL-15/diffuser.svg").resizable().frame(width: 300, height: 120)
    HStack(spacing: 6) {
      FormLayout {
        FormRow("Opening edge:") { LineEdit("Edge of Front shell", clearButtonEnabled: true) }
        FormRow("Thickness:") { LineEdit("1.2 mm") }
        FormRow("Inset:") { LineEdit("0.2 mm") }
        FormRow("Material:") { ComboBox(items: ["Translucent white"], currentText: "Translucent white") }
      }
      .id("E4")
      Callout(4)
    }
  }
}
```

**States.**

- one body picked: the hint bar says "Now click the body it moves against".
- too thin: red ghost, "Thinnest this printer can make is 0.4 mm".
- no room for the travel: red ghost, "The spring needs 12 mm more room for this travel".
- opening not closed: red ghost, "Pick the edge of a closed opening".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Snap fit | Body with hook, Body with catch, Number, Width, Thickness, Overlap, then the shared Clearance row | the hooks are spread evenly along the edge the bodies share; dragging them is not built yet (I2). |
| Living hinge | Body 1, Body 2, Thickness, Gap, and the note "PETG, PP or TPU last longer in a hinge than PLA." | the strip spans the edge the bodies share; Gap is measured between the bodies and read-only: moving a body changes it. |
| Spring | Moving body, Fixed body, Type "Zigzag flexure", Turns, Travel, Pressed (the direction), Show (Released or Compressed), then the shared Clearance row | Show draws the spring as printed or pressed by the whole travel. |
| Diffuser | Opening edge (named by the click, with a cross to clear it), Thickness, Inset, Material ("Translucent white" or a name typed in) | makes a new translucent body, named Diffuser, in the opening; until an edge is clicked the hint bar says "Click an edge round the opening to fill". |
| Why line | one sentence under each value suggested by the printer profile | "0.4 mm: print-in-place gap for this printer". |
| Test fit | button beside Clearance, in one Clearance row shared by Snap fit and Spring | opens the Fit tool (SCR-MODEL-09) on the first body. |

</div>

**Entry and exit.**

- entry: one Print features tool on the 3D-print toolbar; its Make choice picks Snap fit, Living hinge, Spring or Diffuser; started with an edge selected and no body, it is on Diffuser with that edge.
- dragging in the viewport moves hooks or the spring along the edge; not built yet.
- Add on each of the four makes one Undo step; the clearance is filled in from the printer profile, and the row names the profile it came from; a hinge strip thinner than the nozzle width is refused (S2).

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
