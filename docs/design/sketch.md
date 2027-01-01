# Sketch mode, constraints, corners, dimensions

## Use cases

### UC-SKETCH-01 Sketch on a face or plane and finish { #uc-sketch-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-01](#scr-sketch-01), [DLG-SKETCH-01](#dlg-sketch-01) | [FL-SKETCH-01](#fl-sketch-01) |

**Serves.** [F-SKT-1](../definition/features/skt.md#f-skt-1-sketch-on-any-face-or-plane), [F-SKT-2](../definition/features/skt.md#f-skt-2-sketch-tools) · **Satisfies.** F-SKT-1.AC1, F-SKT-1.AC3, F-SKT-1.AC5, F-SKT-1.AC6, F-SKT-2.AC1, F-SKT-2.AC2, F-SKT-2.AC6

**Goal.** Draw a closed outline where it belongs on the model and leave it ready to be made solid.

**Preconditions.**

1. A project is open in the Model workspace.

**Trigger.** The member hovers a face or plane, which highlights, and clicks it.

**Main success scenario.**

1. Press S, or click Sketch. The camera turns to look straight at the face, a grid appears in project units, and the sketch toolbar replaces the Model toolbar (SCR-SKETCH-01).
2. Click a drawing tool and place the shape. Its sizes appear as it is drawn; type a value and press Tab for the next one.
3. Obvious rules are added while drawing, each with a small glyph. The closed region shades.
4. Click Finish sketch, or press Enter. The camera returns to the 3D view.

**Alternatives and exceptions.**

- **1a** the face is too small or faces away → DLG-SKETCH-01 offers Sketch on a plane through this.
- **1b** the face is curved → DLG-SKETCH-01 offers a tangent plane at the clicked point, or a projected sketch.
- **3a** the outline crosses itself → no region shades and the hint bar names the crossing.
- **2a** Alt is held while drawing → the shape is drawn without automatic rules.
- **2b** a polygon stands the wrong way → select it and type its Angle, or click Turn, in Properties (SCR-SKETCH-02.E8, I7).
- **2c** several equal shapes are needed → draw one, then Sketch pattern repeats it in a row, a grid or a circle, and the copies follow it (SCR-SKETCH-01.I24, SCR-SKETCH-02.E10).

**Postconditions and record.** The sketch is in the history, attached to the face, with its regions ready for a feature. A sketch that is not fully defined carries a blue dot.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-02 Make a sketch fully defined { #uc-sketch-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-01](#scr-sketch-01), [SCR-SKETCH-02](#scr-sketch-02), [DLG-SKETCH-02](#dlg-sketch-02) | [FL-SKETCH-02](#fl-sketch-02) |

**Serves.** [F-SKT-3](../definition/features/skt.md#f-skt-3-constraints-in-plain-words), [F-SKT-4](../definition/features/skt.md#f-skt-4-degrees-of-freedom-shown) · **Satisfies.** F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC4, F-SKT-4.AC1, F-SKT-4.AC2, F-SKT-4.AC3

**Goal.** See what can still move and add just what is needed to stop it.

**Preconditions.**

1. A sketch is open and some of its lines are blue.

**Trigger.** The status bar reads "2 things free: height, position".

**Main success scenario.**

1. Click the status bar text. The free items are highlighted, and arrows show how each can move.
2. Select an item and press Space. A short list shows only the rules that fit, most likely first (DLG-SKETCH-02).
3. Pick a rule, or add a dimension with D. The status bar counts down.
4. Right-click the sketch and choose Lock position. The sketch is pinned to the origin.
5. Read the rules in the Constraints list on the right; hide a glyph with the eye or remove a rule with the bin (SCR-SKETCH-02).

**Alternatives and exceptions.**

- **3a** the new rule clashes with another → UC-SKETCH-03.
- **3b** the rule is already implied → it is dropped with a brief note in the hint bar.
- **4a** the member leaves the sketch partly free → Finish sketch works, and the sketch's history step shows a blue dot.

**Postconditions and record.** The sketch is black with solid handles and the status bar reads "Fully defined".

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-03 Settle a clash between two rules { #uc-sketch-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-01](#scr-sketch-01), [DLG-SKETCH-03](#dlg-sketch-03) | [FL-SKETCH-02](#fl-sketch-02) |

**Serves.** [F-SKT-5](../definition/features/skt.md#f-skt-5-conflict-card) · **Satisfies.** F-SKT-5.AC1, F-SKT-5.AC2, F-SKT-5.AC4

**Goal.** Understand which rules disagree and choose which one wins.

**Preconditions.**

1. A sketch is open whose two halves are each dimensioned 30.

**Trigger.** The member dimensions the whole width and types 50.

**Main success scenario.**

1. The dimensions involved turn red with a warning triangle and the conflict card opens: "Width is 50, but the two halves are 30 + 30 = 60" (DLG-SKETCH-03).
2. Hover a choice. The viewport previews what it would leave.
3. Click Keep new, Keep old or Make it a reference.

**Alternatives and exceptions.**

- **3a** Esc or a click on the card's close button → the same as Keep old.
- **3b** the member continues with another tool → the card stays and the new rule stays pending.
- **1a** the sketch is large and the clash is one of the few that take over half a second to look into → the window waits and the card opens when the ways out are known; nothing in the sketch moves meanwhile.

**Postconditions and record.** The sketch holds the chosen rules. One undo returns to the state before the choice.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-04 Take outlines and holes from another part { #uc-sketch-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-01](#scr-sketch-01), [DLG-SKETCH-04](#dlg-sketch-04) | [FL-SKETCH-05](#fl-sketch-05) |

**Serves.** [F-SKT-6](../definition/features/skt.md#f-skt-6-project-model-edges-and-part-features) · **Satisfies.** F-SKT-6.AC1, F-SKT-6.AC2, F-SKT-6.AC3, F-SKT-6.AC4

**Goal.** Put a bought part's real outline and holes into the open sketch.

**Preconditions.**

1. A sketch is open and the other part is in the project.

**Trigger.** The member clicks Project on the sketch toolbar.

**Main success scenario.**

1. Hover the other part. Edges and faces that can be projected highlight; click the ones needed.
2. Each clicked edge appears in the sketch in dashed blue with a link mark.
3. Or choose Project ▸ From part, click the part, and tick features by name (DLG-SKETCH-04).
4. Dimension or constrain new geometry to the projected lines. Press Esc to end Project.

**Alternatives and exceptions.**

- **3a** the part has no named features → the list says so and points back to clicking edges.
- **2a** the source is later deleted → the projected lines stay, drawn grey with a broken-link mark, and the hint bar names them.

**Postconditions and record.** The sketch holds linked reference geometry that follows the source part.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-05 Round corners in groups { #uc-sketch-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-03](#scr-sketch-03) | [FL-SKETCH-06](#fl-sketch-06) |

**Serves.** [F-SKT-7](../definition/features/skt.md#f-skt-7-corners-panel) · **Satisfies.** F-SKT-7.AC1, F-SKT-7.AC2, F-SKT-7.AC3, F-SKT-7.AC4, F-SKT-7.AC6

**Goal.** Give a handheld case outline 12 mm top corners, 30 mm grip corners and one tighter corner.

**Preconditions.**

1. A 240 × 105 rectangle is drawn and locked to the origin.

**Trigger.** The member selects the rectangle; the Corners panel opens on the right (SCR-SKETCH-03).

**Main success scenario.**

1. Choose All the same and type =r_corner; give it 12 when asked. All four corners round and show A.
2. Choose Top / bottom. The bottom pair becomes group B at the same value.
3. In group B's field type =r_grip and give it 30. The bottom corners grow; the top ones do not move.
4. Click the top-right corner's button and choose Own value, or Alt-click it. It becomes group C; type 4.
5. To link corners again, Shift-click two corner buttons and choose Make equal, or drag a button onto another group's letter.

**Alternatives and exceptions.**

- **3a** the value is too large for its side → the corners and the side turn red and the card offers "Largest that fits: 52.5".

**Postconditions and record.** Three groups exist: A r_corner = 12, B r_grip = 30, C 4. The constraint list shows one line per group.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-06 Dimension a bracket with a set angle { #uc-sketch-06 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-04](#scr-sketch-04), [SCR-SKETCH-01](#scr-sketch-01) | [FL-SKETCH-04](#fl-sketch-04) |

**Serves.** [F-SKT-8](../definition/features/skt.md#f-skt-8-dimensions-and-dimension-styles) · **Satisfies.** F-SKT-8.AC1, F-SKT-8.AC2, F-SKT-8.AC3, F-SKT-8.AC4, F-SKT-8.AC6

**Goal.** Place the intended angle and lengths, and read the sketch like a drawing.

**Preconditions.**

1. The bracket's outline is drawn.

**Trigger.** The member presses D, or clicks Dimension.

**Main success scenario.**

1. Click the two lines that meet at the bend. Four ghost labels appear: 105° inside, 255° outside and 75° on either side.
2. Move the mouse into the wanted angle. Its label turns bold; click to place it.
3. Type =bend_angle and give it 105, or type a number. Press Enter.
4. Click a line for a length, two points for a distance, or a circle for a diameter; type each value.
5. Click Guided or Standard on the Dimensions switch at the bottom left to change how labels read (SCR-SKETCH-04).

**Alternatives and exceptions.**

- **2a** one line and then A → the angle to the horizontal.
- **3a** the wrong angle was placed → right-click it and choose Flip to 75° or Flip to 255°; nothing moves.
- **4a** the value is already fixed by the others → the conflict card offers to make it a reference, shown as (4.96).
- **4b** one of the two items is a slot → the distance goes to its centre line; click an edge of the slot to measure to that edge.

**Postconditions and record.** The dimensions drive the sketch and are drawn outside it without overlaps.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-07 Put words on a panel { #uc-sketch-07 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-05](#scr-sketch-05) | [FL-SKETCH-07](#fl-sketch-07) |

**Serves.** [F-SKT-9](../definition/features/skt.md#f-skt-9-sketch-text) · **Satisfies.** F-SKT-9.AC1, F-SKT-9.AC2

**Goal.** Put readable labels on a face as outlines.

**Preconditions.**

1. A sketch is open on the panel's face.

**Trigger.** The member clicks Text on the sketch toolbar.

**Main success scenario.**

1. Click where the text starts and type STOP (SCR-SKETCH-05).
2. Pick a font and type a height. The outlines update as each is changed.
3. Click OK. The text can be dimensioned and aligned by its anchor point.

**Alternatives and exceptions.**

- **1a** the field is empty → OK is disabled; the hint bar reads "Type the text · Click moves it · Enter writes it · Esc cancels".
- **2a** the font lacks a letter → that letter is drawn in the built-in font and named under the field.

**Postconditions and record.** The letters are closed regions. Double-clicking the text opens the same panel again.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-08 Reuse a sketch, as a copy or as a reference { #uc-sketch-08 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-06](#scr-sketch-06), [DLG-SKETCH-05](#dlg-sketch-05), [SCR-SKETCH-01](#scr-sketch-01) | [FL-SKETCH-03](#fl-sketch-03) |

**Serves.** [F-SKT-10](../definition/features/skt.md#f-skt-10-sketch-reuse-sketches-panel-copy-reference-overlays) · **Satisfies.** F-SKT-10.AC1, F-SKT-10.AC2, F-SKT-10.AC3, F-SKT-10.AC4, F-SKT-10.AC5

**Goal.** Find an earlier sketch and either copy it to a new place or line up with it.

**Preconditions.**

1. The project has at least two sketches.

**Trigger.** The member opens the Sketches panel beside the model tree (SCR-SKETCH-06).

**Main success scenario.**

1. Filter by part or tag, and pick the card by its picture.
2. With no sketch open, choose Use here ▸ Copy and click a face. The copy follows the pointer by its anchor: the centre of the outline, a circle's centre, a point or the origin, chosen in the hint row.
3. Turn the copy in 90° steps or mirror it, and click where it goes, or press Enter.
4. With a sketch open, drag the card onto the canvas. A chooser shows Add to this sketch and Show as reference, with a preview of each (DLG-SKETCH-05).
5. Choose Show as reference. The lines appear in violet dashes with REF labels, and new geometry snaps and constrains to them.

**Alternatives and exceptions.**

- **4a** Esc on the chooser → nothing is added.
- **5a** the reference is needed as real lines → right-click it and choose Copy into sketch.
- **4b** the member chooses Add to this sketch → the lines become ordinary lines of the open sketch.

**Postconditions and record.** Either an independent copy is on the chosen face, or the open sketch is constrained to a reference that is not part of it.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-09 Share a shape between parts { #uc-sketch-09 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-06](#scr-sketch-06), [SCR-SKETCH-07](#scr-sketch-07), [SCR-SKETCH-08](#scr-sketch-08) | [FL-SKETCH-03](#fl-sketch-03) |

**Serves.** [F-SKT-11](../definition/features/skt.md#f-skt-11-linked-and-interface-sketches) · **Satisfies.** F-SKT-11.AC1, F-SKT-11.AC2, F-SKT-11.AC3, F-SKT-11.AC4, F-SKT-11.AC5

**Goal.** Keep one shape in step across parts, or make two parts that fit each other.

**Preconditions.**

1. The shape exists in one part, or a joint connects two parts.

**Trigger.** The member selects a sketch in the Sketches panel, or selects a joint.

**Main success scenario.**

1. Choose Use here ▸ Linked and place the instance on the other part's face. A chain chip shows its source (SCR-SKETCH-07).
2. Double-click the instance to change it. The source opens with the banner "Changes affect 3 parts".
3. Finish sketch. Every linked part rebuilds.
4. For a join, select the joint ▸ Interface sketch, draw the shape once, and set which part adds it, which one cuts it, and the Fit (SCR-SKETCH-08).

**Alternatives and exceptions.**

- **1a** the link would loop → the card is grey and its hover text gives the reason.
- **2a** one part must differ → select its instance and choose Unlink; it becomes a normal copy.
- **1b** a sketch that others link to is deleted → the app asks, and offers Unlink all and delete.

**Postconditions and record.** Linked parts follow the source. Two joined parts match, with the clearance on each side.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-10 Measure a sketch from a point of my own { #uc-sketch-10 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-01](#scr-sketch-01), [DLG-SKETCH-06](#dlg-sketch-06) | [FL-SKETCH-08](#fl-sketch-08) |

**Serves.** [F-SKT-12](../definition/features/skt.md#f-skt-12-sketch-rulers-and-origin), [F-SKT-1](../definition/features/skt.md#f-skt-1-sketch-on-any-face-or-plane) (S1) · **Satisfies.** F-SKT-12.AC1, F-SKT-12.AC2, F-SKT-12.AC3, F-SKT-12.AC4, F-SKT-12.AC5, F-SKT-12.AC6, F-SKT-1.AC11

**Goal.** Read and place things in a sketch from the point where the plan puts zero.

**Preconditions.**

1. A sketch is open, with a shape drawn.

**Trigger.** The member wants the corner of the plan to be zero.

**Main success scenario.**

1. Read the labels along the bottom and left edges; they give the coordinate of the grid lines from the plane's 0,0, and the axes stay in view (SCR-SKETCH-01).
2. Right-click the corner ▸ Set origin here. The mark moves to the corner, the labels read 0 there, and nothing in the sketch moves.
3. To type the place instead, right-click ▸ Set origin…, type X and Y, press Enter (DLG-SKETCH-06).
4. Take Dimension, click a point and then the origin mark, and place the label; it reads the distance from the corner.
5. To go back, right-click the mark ▸ Reset origin.

**Alternatives and exceptions.**

- **3a** a field holds something that is not a number → the field says why and the origin stays.
- **2a** the sketch has rules made to the old origin, such as Lock position → they keep their point and the sketch does not move.

**Postconditions and record.** The sketch counts from the chosen point, and keeps it when the project is saved, opened or rebuilt.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SKETCH-11 Use a library part's shape for a cutout { #uc-sketch-11 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SKETCH-01](#scr-sketch-01), [SCR-LIB-01](lib.md#scr-lib-01), [DLG-SKETCH-05](#dlg-sketch-05), [SCR-SKETCH-02](#scr-sketch-02) | [FL-SKETCH-09](#fl-sketch-09) |

**Serves.** [F-SKT-13](../definition/features/skt.md#f-skt-13-library-part-shapes-in-a-sketch) · **Satisfies.** F-SKT-13.AC1, F-SKT-13.AC2, F-SKT-13.AC3, F-SKT-13.AC5, F-SKT-13.AC6, F-SKT-13.AC7

**Goal.** Cut a pocket that fits a library part without looking up its dimensions.

**Preconditions.**

1. A sketch is open on the face that gets the pocket.

**Trigger.** The member needs the outline of a nut and opens the library rail.

**Main success scenario.**

1. Search "hex nut", open its details and choose M3 (SCR-LIB-01).
2. Under Seen from, pick Top for a nut that lies flat, or Side for one that stands on edge.
3. Click Add to this sketch. The hexagon follows the pointer; click where its centre goes.
4. Dimension its centre from an edge. In the Polygon section, press Turn to have a flat side on top (SCR-SKETCH-02).
5. Finish the sketch and cut the shaded region.

**Alternatives and exceptions.**

- **1a** the card is dragged onto the canvas → DLG-SKETCH-05 asks for the side and for copy or reference.
- **3a** the shape is only wanted to line up with → Show as reference; it comes in violet dashes with REF.
- **2a** the holes of a motor are needed too → tick With inner edges.
- **3b** Esc while the shape follows the pointer → nothing is added.

**Postconditions and record.** The sketch holds the outline at the part's true size, defined but for its place and angle until the member sets them. The project has no additional part.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-SKETCH-01 Which plane a new sketch gets { #fl-sketch-01 }

Use case [UC-SKETCH-01](#uc-sketch-01) · screens [SCR-SKETCH-01](#scr-sketch-01), [DLG-SKETCH-01](#dlg-sketch-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Sketch with a face or plane selected"])
  N2{"Is the selection flat?"}
  N3{"Is it large enough and facing the member?"}
  N4["Attach to the face, origin at its centroid"]
  N5["Offer Sketch on a plane through this"]
  N6["Offer a tangent plane or a projected sketch"]
  N7{"What does the member choose?"}
  N8["Attach to the chosen plane"]
  N9(["Sketch mode is open"]):::done
  N10(["No sketch is made"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N6
  N3 -- "yes" --> N4
  N3 -- "no" --> N5
  N4 --> N9
  N5 --> N7
  N6 --> N7
  N7 -- "a plane" --> N8
  N7 -- "use the face anyway" --> N4
  N7 -- "cancel" --> N10
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** "Use the face anyway" is offered only for a flat face.

### FL-SKETCH-02 What happens when a rule or size is added { #fl-sketch-02 }

Use case [UC-SKETCH-02](#uc-sketch-02), [UC-SKETCH-03](#uc-sketch-03) · screens [SCR-SKETCH-01](#scr-sketch-01), [SCR-SKETCH-02](#scr-sketch-02), [DLG-SKETCH-02](#dlg-sketch-02), [DLG-SKETCH-03](#dlg-sketch-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["A rule or a size is added"])
  N2{"Is it already implied?"}
  N3["Drop it and show a brief note"]
  N4{"Does it clash with other rules?"}
  N5["Mark the items red and explain; change nothing"]
  N6{"Which one wins?"}
  N7["Remove the clashing rule and add the new one"]
  N8["Show the measured value in grey brackets"]
  N9["Add it and solve"]
  N10(["The sketch is consistent"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N4
  N3 --> N10
  N4 -- "yes" --> N5
  N4 -- "no" --> N9
  N5 --> N6
  N6 -- "keep new" --> N7
  N6 -- "keep old" --> N10
  N6 -- "make it a reference" --> N8
  N7 --> N10
  N8 --> N10
  N9 --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** A redundant size, unlike a redundant geometric rule, is kept as a reference so that the member still sees the number they asked for.

### FL-SKETCH-03 Bringing a sketch in from the Sketches panel { #fl-sketch-03 }

Use case [UC-SKETCH-08](#uc-sketch-08), [UC-SKETCH-09](#uc-sketch-09) · screens [SCR-SKETCH-06](#scr-sketch-06), [DLG-SKETCH-05](#dlg-sketch-05), [SCR-SKETCH-01](#scr-sketch-01), [SCR-SKETCH-07](#scr-sketch-07), [SCR-SKETCH-08](#scr-sketch-08)

**Flow chart.**

```mermaid
flowchart TD
  N1(["A sketch card is picked"])
  N2{"Is a sketch open?"}
  N3{"Add to this sketch or Show as reference?"}
  N4["Copy its lines into the open sketch"]
  N5["Show it in violet dashes, REF"]
  N6{"Copy or Linked?"}
  N7{"Would the link loop?"}
  N8["Pick a face"]
  N9["Move the pointer, choose the anchor, turn in 90° steps or mirror; click or Enter"]
  N10(["The sketch is in use"]):::done
  N11(["Nothing is added"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N6
  N3 -- "add" --> N4
  N3 -- "reference" --> N5
  N3 -- "Esc" --> N11
  N4 --> N10
  N5 --> N10
  N6 -- "copy" --> N8
  N6 -- "linked" --> N7
  N7 -- "yes" --> N11
  N7 -- "no" --> N8
  N8 --> N9
  N9 --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** With Linked, a card that would loop is already grey in the panel, so the refusal is seen before it is clicked.

### FL-SKETCH-04 A size is added with the Dimension tool { #fl-sketch-04 }

Use case [UC-SKETCH-06](#uc-sketch-06) · screens [SCR-SKETCH-04](#scr-sketch-04), [SCR-SKETCH-01](#scr-sketch-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["D or Dimension is chosen"])
  N2["One or two items are clicked; the ghost dimension follows the mouse and the hint bar names its kind"]
  N3{"Can the items be dimensioned?"}
  N4["A click places the label; the value field opens on it"]
  N5["The hint bar says what to click instead"]
  N6{"Is a number, a name or a formula typed and accepted?"}
  N7{"Does it clash with the other rules?"}
  N8[["The conflict card opens; one choice settles it"]]:::gate
  N9(["The dimension drives the sketch"]):::done
  N10(["Nothing is added; Esc goes back one step at a time"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N4
  N3 -- "no" --> N5
  N4 --> N6
  N5 --> N2
  N6 -- "yes" --> N7
  N6 -- "Esc" --> N10
  N7 -- "yes" --> N8
  N7 -- "no" --> N9
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The Dimension tool reads the kind of the size from what is clicked and where the pointer is: a line gives its length, two points a distance, a circle a diameter, two lines an angle with four candidates. The chart shows the path as it is built. Esc goes back one step at a time, as I5 of SCR-SKETCH-04 says, and a value that cannot hold beside the others opens the conflict card instead of being refused.

### FL-SKETCH-05 An edge of a part is projected into a sketch { #fl-sketch-05 }

Use case [UC-SKETCH-04](#uc-sketch-04) · screens [SCR-SKETCH-01](#scr-sketch-01), [DLG-SKETCH-04](#dlg-sketch-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Project is chosen on the sketch toolbar"])
  N2{"Edges of the part, or a part with named features?"}
  N3["Hover and click edges, or a face for all its edges"]
  N4["Click the part and tick its features by name"]
  N5["Each edge appears in dashed blue with a link mark"]
  N6{"Is the source later lost?"}
  N7["The lines stay, grey with a broken-link mark; the hint bar names them"]
  N8(["The sketch holds linked reference geometry"]):::done
  N1 --> N2
  N2 -- "edges" --> N3
  N2 -- "from part" --> N4
  N3 --> N5
  N4 --> N5
  N5 --> N6
  N6 -- "yes" --> N7
  N6 -- "no" --> N8
  N7 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Projected edges follow their source part. When the source is lost the lines are kept where they were, so that what was dimensioned to them is not lost with them.

### FL-SKETCH-06 Round corners in groups { #fl-sketch-06 }

Use case [UC-SKETCH-05](#uc-sketch-05) · screens [SCR-SKETCH-03](#scr-sketch-03)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member selects the rectangle; the Corners panel opens on the right…"])
  N2["Choose All the same and type =r_corner; give it 12 when asked. All four…"]
  N3["Choose Top / bottom. The bottom pair becomes group B at the same value"]
  N4["In group B's field type =r_grip and give it 30. The bottom corners grow; the…"]
  N5{"the value is too large for its side?"}
  N6["Click the top-right corner's button and choose Own value, or Alt-click it. It…"]
  N7["To link corners again, Shift-click two corner buttons and choose Make equal…"]
  N8(["Three groups exist: A r_corner = 12, B r_grip = 30, C 4. The constraint list…"]):::done
  N9(["the corners and the side turn red and the card offers 'Largest that fits…"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 --> N5
  N5 -- "yes" --> N9
  N5 -- "no" --> N6
  N6 --> N7
  N7 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-SKETCH-07 Put words on a panel { #fl-sketch-07 }

Use case [UC-SKETCH-07](#uc-sketch-07) · screens [SCR-SKETCH-05](#scr-sketch-05)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member clicks Text on the sketch toolbar"])
  N2["Click where the text starts and type STOP (SCR-SKETCH-05)"]
  N3{"the field is empty?"}
  N4["Pick a font and type a height. The outlines update as each is changed"]
  N5{"the font lacks a letter?"}
  N6["Click OK. The text can be dimensioned and aligned by its anchor point"]
  N7(["The letters are closed regions. Double-clicking the text opens the same panel…"]):::done
  N8(["OK is disabled until a letter is typed"]):::done
  N9(["that letter is drawn in the built-in font and named under the field"]):::done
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

### FL-SKETCH-08 Measure a sketch from a point of my own { #fl-sketch-08 }

Use case [UC-SKETCH-10](#uc-sketch-10) · screens [SCR-SKETCH-01](#scr-sketch-01), [DLG-SKETCH-06](#dlg-sketch-06)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member wants the corner of the plan to be zero"])
  N2["Read the labels along the bottom and left edges; they give the coordinate of…"]
  N3["Right-click the corner ▸ Set origin here. The mark moves to the corner, the…"]
  N4{"the sketch has rules made to the old origin, such as Lock position?"}
  N5["To type the place instead, right-click ▸ Set origin…, type X and Y, press…"]
  N6{"a field holds something that is not a number?"}
  N7["Take Dimension, click a point and then the origin mark, and place the label…"]
  N8["To go back, right-click the mark ▸ Reset origin"]
  N9(["The sketch counts from the chosen point, and keeps it when the project is…"]):::done
  N10(["they keep their point and the sketch does not move"]):::done
  N11(["the field says why and the origin stays"]):::done
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N10
  N4 -- "no" --> N5
  N5 --> N6
  N6 -- "yes" --> N11
  N6 -- "no" --> N7
  N7 --> N8
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

### FL-SKETCH-09 Use a library part's shape for a cutout { #fl-sketch-09 }

Use case [UC-SKETCH-11](#uc-sketch-11) · screens [SCR-SKETCH-01](#scr-sketch-01), [SCR-LIB-01](lib.md#scr-lib-01), [DLG-SKETCH-05](#dlg-sketch-05), [SCR-SKETCH-02](#scr-sketch-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Open a library part's details while a sketch is open"])
  N2["Pick the size and the side it is seen from; tick With inner edges for holes"]
  N3{"Added how?"}
  N4["Put its lines on the pointer; they come with their rules"]
  N5["Put a violet dashed reference on the pointer"]
  N6{"Placed?"}
  N7{"Choose the side, and copy or reference"}
  N8(["The shape is in the sketch; the project has no new part"]):::done
  N9(["Nothing is added"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "Add to this sketch" --> N4
  N3 -- "Show as reference" --> N5
  N3 -- "card dragged onto the canvas" --> N7
  N4 --> N6
  N5 --> N6
  N6 -- "click or Enter" --> N8
  N6 -- "Esc" --> N9
  N7 -- "add" --> N4
  N7 -- "reference" --> N5
  N7 -- "Esc" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** _Timing, concurrency, what happens when the app is closed mid-task._

## Screens

### DLG-SKETCH-01 Sketch on a plane through this { #dlg-sketch-01 }

**Kind:** — · **Use cases:** [UC-SKETCH-01](#uc-sketch-01) · **Status:** draft

**Purpose.** The offer replaces a refusal. The member never has to learn what a datum plane is to get past a narrow strip.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "mill stand — HackCAD", id: "DLG-SKETCH-01", device: .wide)

SketchWindow(type: "Woodworking", tabs: ["Model", "Assembly", "Drawing", "CAM"], units: "in · 1/32") tools: {
  HBoxLayout(spacing: 4) { ToolButton("Sketch", checked: true); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part") }
} left: {
  TreePanel(shelves: ["Lumber", "Sheet goods", "Hardware"]) {
    TreeWidgetItem("Cabinet") { ProcessChip(process: "cut", on: true) }.selected()
    TreeWidgetItem("Drawers × 3") { ProcessChip(process: "cut") }
    TreeWidgetItem("Mill tray") { ProcessChip(process: "cut") }
  }
} viewport: {
  CanvasStage(picture: "DLG-SKETCH-01/canvas.svg", cube: "shared/cube-iso.svg") {
    HStack(alignment: .top, spacing: 6) {
      Popup(width: 270) {
        HStack(spacing: 6) { Text("This face is too narrow to sketch on").bold().id("E1"); Callout(1) }
        HStack(spacing: 6) {
          VStack(spacing: 5) { PushButton("Front plane", default: true).state(.focused).frame(maxWidth: .infinity); PushButton("Top plane").frame(maxWidth: .infinity); PushButton("Right plane").frame(maxWidth: .infinity) }.frame(maxWidth: .infinity).id("E2")
          Callout(2)
        }
        HStack(spacing: 6) { PushButton("Use this face anyway").frame(maxWidth: .infinity).id("E5"); Callout(5) }
      }
    }
    .position(x: 366, y: 334)
    OtherState(caption: "The same pop-over on a curved face", width: 430) {
      HStack(alignment: .top, spacing: 8) {
        Image("DLG-SKETCH-01/curved.svg").frame(width: 130, height: 150)
        Popup(width: 270) {
          Text("This face is curved").bold()
          HStack(spacing: 6) { PushButton("Tangent plane here", default: true).state(.focused).frame(maxWidth: .infinity).id("E3"); Callout(3) }
          HStack(spacing: 6) { PushButton("Projected sketch").frame(maxWidth: .infinity).id("E4"); Callout(4) }
          PushButton("Front plane").frame(maxWidth: .infinity)
          PushButton("Top plane").frame(maxWidth: .infinity)
          PushButton("Right plane").frame(maxWidth: .infinity)
        }
      }
    }
    .position(x: 675, y: 552)
  }
} hint: {
  Label("")
} right: {
  Label("Properties").bold()
  Spacer()
} history: {
  Step(label: "Cabinet"); Step(label: "Drawers"); Step(label: "Mill tray"); RollbackBar()
} status: {
  Label("1 face selected")
}
```

**States.**

- state flat: the face is too small or faces away → E1, E2, E5
- state curved: the face is not flat → E1, E3, E4, E2

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Reason line | "This face is too narrow to sketch on", "This face points away from you" or "This face is curved" | one line at the top of the pop-over, beside the clicked point |
| Plane choices | Top plane, Front plane, Right plane, each moved to pass through the clicked point | hovering a choice shows the plane as a ghost; a click starts the sketch there; the plane closest to facing the member is first |
| Tangent plane here | shown for a curved face | starts the sketch on the plane that touches the face at the clicked point |
| Projected sketch | shown for a curved face | starts a flat sketch whose shapes are projected onto the curved face by the feature that uses it |
| Use this face anyway | shown for a flat face | starts the sketch on the face itself |

</div>

**Entry and exit.**

- entry: Sketch on a face that is narrow, turned away or curved
- Esc or a click elsewhere closes the pop-over; no sketch is made

### DLG-SKETCH-02 Constraints that fit the selection { #dlg-sketch-02 }

**Kind:** — · **Use cases:** [UC-SKETCH-02](#uc-sketch-02) · **Status:** draft

**Purpose.** A short list at the pointer for members who know what they want but not what it is called.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "phone stand — HackCAD", id: "DLG-SKETCH-02", device: .wide)

SketchWindow() tools: {
  SketchTools(); Spacer(); FinishSketch()
} left: {
  TreePanel {
    TreeWidgetItem("Sketch: stand side").selected()
  }
} viewport: {
  CanvasStage(picture: "DLG-SKETCH-02/canvas.svg") {
    HStack(alignment: .top, spacing: 6) {
      VStack(spacing: 0) {
        MenuRow(text: "⊥  Perpendicular · Shift+L · Keeps them at 90°", on: true)
        MenuRow(text: "‖  Parallel · Shift+P · Keeps them pointing the same way")
        MenuRow(text: "=  Equal · Shift+E · Same length")
        MenuRow(text: "—  Horizontal · Shift+H · Makes it level")
        MenuRow(text: "|  Vertical · Shift+V · Makes it upright")
        MenuRow(text: "═  Collinear · On the same infinite line")
        MenuRow(text: "┄  Construction · Shift+X · Turns it into a helper line")
      }
      .frame(width: 330).background(.surface).border(.separator).shadow(radius: 4).id("E1")
      Callout(1)
    }
    .position(x: 448, y: 320)
    OtherState(caption: "The Constrain ▾ menu of the toolbar, same selection", width: 220) {
      HStack(alignment: .top, spacing: 6) {
        VStack(spacing: 0) {
          MenuRow(text: "Coincident", off: true)
          MenuRow(text: "Horizontal")
          MenuRow(text: "Vertical")
          MenuRow(text: "Parallel")
          MenuRow(text: "Perpendicular")
          MenuRow(text: "Tangent", off: true)
          MenuRow(text: "Equal")
          MenuRow(text: "Symmetric", off: true)
          MenuRow(text: "Midpoint", off: true)
          MenuRow(text: "Concentric", off: true)
          MenuRow(text: "Collinear")
          MenuRow(text: "On curve", off: true)
          MenuRow(text: "Lock", off: true)
          MenuRow(text: "Construction")
        }
        .frame(width: 164).background(.surface).border(.separator).id("E2")
        Callout(2)
      }
    }
    .position(x: 772, y: 420)
  }
} hint: {
  Label("")
  Spacer()
  ShowToggle()
} right: {
  RulesPanel(count: 2) {
    Text("Base").bold(); RuleRow(glyph: "—", rule: "Base is horizontal"); RuleRow(glyph: "↔", rule: "Base is 80")
    Text("Back").bold(); Text("Nothing holds this yet").foregroundStyle(.secondary); PushButton("Show valid constraints")
  }
} history: {
  Step(label: "Sketch: stand side", state: "active"); RollbackBar()
} status: {
  Label("2 things free: length, angle")
}
```

**States.**

- state nothing selected: Space → Space repeats the last tool instead, and the list does not open
- state no fit: the selection takes no rule → "Nothing fits these items · Select two lines, or a point and a line" above Construction, which fits anything; when every rule that fits is in force already → "These items keep to every rule that fits"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Constraint list | only those valid for the selection, most likely first | each row shows the glyph, the name, its key and a few words, such as "⊥ Perpendicular · Shift+L · Keeps them at 90°" |
| Constrain ▾ menu | all constraints in the order of the reference guide | those that do not fit the selection are grey, and their hover text says what to select |

</div>

**Entry and exit.**

- entry: Space with sketch geometry selected, or a right-click ▸ Constrain
- keys: Shift plus C Coincident, H Horizontal, V Vertical, P Parallel, L Perpendicular, T Tangent, E Equal, S Symmetric, M Midpoint, O Concentric, K Lock, X Construction
- hovering a row previews the result as a ghost; Enter or a click applies it

### DLG-SKETCH-03 Conflict card { #dlg-sketch-03 }

**Kind:** — · **Use cases:** [UC-SKETCH-03](#uc-sketch-03) · **Status:** draft

**Purpose.**

The card is a small panel beside the red items, not a window in the middle of the screen. The member can still turn, zoom and read the sketch before choosing.

It keeps clear of the red items and of the buttons over the canvas as far as there is room, follows them when the view moves, and stays inside the canvas. The rule in question stands in red in the rule list, without an eye or a bin, and is not counted.

The card opens as soon as the first way out is found; the other ways are looked for beside the window, and a small grey line says so where "Remove another rule instead" comes when they are there. Nothing in the sketch changes meanwhile, and a choice made before the search ends stops it. The search leaves out what an earlier one remembered, so the card ends with the same ways in the same order whatever was done before. In a large sketch a few clashes still take longer than half a second before the first way is found, and the window waits for those.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "battery box — HackCAD", id: "DLG-SKETCH-03", device: .wide)

SketchWindow() tools: {
  SketchTools(active: "Dimension"); Spacer(); FinishSketch()
} left: {
  TreePanel {
    TreeWidgetItem("Sketch: box base").selected()
  }
} viewport: {
  CanvasStage(picture: "DLG-SKETCH-03/canvas.svg") {
    Popup(width: 350, tint: .red) {
      HStack(spacing: 6) { Text("⚠ These rules disagree").bold().foregroundStyle(.red).id("E1"); Callout(1) }
      HStack(spacing: 6) { Text("Width is 50, but the two halves are 30 + 30 = 60").id("E2"); Callout(2) }
      HStack(spacing: 6) { PushButton("Keep 50 · removes: right half is 30").frame(maxWidth: .infinity).id("E3"); Callout(3) }
      HStack(spacing: 6) { PushButton("Remove another rule instead ▾").frame(maxWidth: .infinity).id("E6"); Callout(6) }
      HStack(spacing: 6) { Text("Looking for other ways…").font(.caption).foregroundStyle(.secondary).id("E7"); Callout(7) }
      HStack(spacing: 6) { PushButton("Keep 60").frame(maxWidth: .infinity).id("E4"); Callout(4) }
      HStack(spacing: 6) { PushButton("Show (60), don't enforce it").frame(maxWidth: .infinity).id("E5"); Callout(5) }
    }
    .position(x: 694, y: 256)
  }
} hint: {
  Label("")
  Spacer()
  ShowToggle()
} right: {
  RulesPanel(count: 4) {
    Text("Top edge").bold()
    Text("⚠ Width is 50").foregroundStyle(.red).padding(5).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.red).cornerRadius(3)
    Text("⚠ Left half is 30").foregroundStyle(.red).padding(5).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.red).cornerRadius(3)
    Text("⚠ Right half is 30").foregroundStyle(.red).padding(5).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.red).cornerRadius(3)
    RuleRow(glyph: "—", rule: "Top edge is horizontal")
  }
} history: {
  Step(label: "Sketch: box base", state: "active"); RollbackBar()
} status: {
  Label("Two rules disagree").foregroundStyle(.red)
}
```

**States.**

- state open: a clash exists → the items are red and the geometry has not moved
- state several ways out: more than one old rule could go → Keep new proposes the most recent rule whose removal settles it, and the menu of E6 has the others, the most recent first; pointing at one previews it
- state looking for other ways: the card opens with its first way out as soon as that is found, and E7 says that the others are looked for beside the window, which does not wait; the geometry does not move meanwhile, a choice or Esc ends the search, and the ways that come are added without moving the focus; in a large sketch a few clashes take longer than half a second before even the first way is found

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Title | "These rules disagree" with a warning triangle | fixed |
| Explanation | the rules and values in words: "Width is 50, but the two halves are 30 + 30 = 60" | hovering a named rule highlights it in the canvas |
| Keep new button | "Keep 50 · removes: right half is 30" | names every rule it would remove; for a rule without a size "Keep the new rule · removes: ‹rules›" |
| Keep old button | "Keep 60" | discards the new rule; has the focus when the card opens, so that Enter changes nothing; "Keep the drawing as it is" for a rule without a size |
| Make it a reference button | "Show (60), don't enforce it" | shown when the new rule is a dimension |
| Another rule button | "Remove another rule instead" with a menu arrow | opens a menu of the other ways to make room; shown when there are any; where the card has no room for the sentence it goes on in a second line, as E3 to E5 do |
| Search note | "Looking for other ways…" in small grey letters, where E6 comes | stands there while the ways after the first are looked for; when they are all found, E6 takes its place, or it says "No other rule can go instead" when there are none; it takes no focus |

</div>

**Entry and exit.**

- hovering a button previews its result in the canvas
- Esc is the same as Keep old; a click in the canvas and Delete do nothing while the card is open, and turning, moving and zooming the view still work
- undo after a choice restores the sketch and does not reopen the card

### DLG-SKETCH-04 Project from part { #dlg-sketch-04 }

**Kind:** — · **Use cases:** [UC-SKETCH-04](#uc-sketch-04) · **Status:** draft

**Purpose.** A list for choosing a part's slots and holes by name when they are hard to click.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "cast side plate — HackCAD", id: "DLG-SKETCH-04", device: .wide)

SketchWindow(type: "Machining", tabs: ["Model", "Assembly", "Drawing", "CAM"]) tools: {
  SketchTools(active: "Project"); Spacer(); FinishSketch()
} left: {
  TreePanel(shelves: ["Hardware", "Motion"]) {
    TreeWidgetItem("Y rails, C-beam × 2") { ProcessChip(process: "bought") }
    TreeWidgetItem("X beam, C-beam") { ProcessChip(process: "bought") }
    TreeWidgetItem("Lead screws × 2") { ProcessChip(process: "bought") }
    TreeWidgetItem("Sketch: plate").selected()
  }
} viewport: {
  CanvasStage(picture: "DLG-SKETCH-04/canvas.svg") {
    Popup(width: 270) {
      HStack(spacing: 6) { ComboBox(items: ["Y rail, C-beam"], currentText: "Y rail, C-beam").frame(maxWidth: .infinity).id("E1"); Callout(1) }
      HStack(spacing: 6) { LineEdit(placeholderText: "Find a feature").frame(maxWidth: .infinity).id("E3"); Callout(3) }
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 5) {
          CheckBox("Outer V-slot, left", checked: true)
          CheckBox("Outer V-slot, right", checked: true)
          CheckBox("Inner V-slot, left")
          CheckBox("Inner V-slot, right")
          CheckBox("Top V-slot")
          CheckBox("Bottom V-slot")
          CheckBox("End holes")
          CheckBox("Mounting holes (4)", checked: true).padding(3).frame(maxWidth: .infinity, alignment: .leading).border(.blue).cornerRadius(2)
          CheckBox("Centre bore")
          CheckBox("Left end")
          CheckBox("Right end")
        }
        .padding(6).frame(maxWidth: .infinity, alignment: .leading).border(.separator).id("E2")
        Callout(2)
      }
      HStack(spacing: 6) { Spacer(); Callout(4); PushButton("Done", default: true).id("E4") }
    }
    .position(x: 748, y: 350)
  }
} hint: {
  Label("Click edges of other parts to project them · dashed blue = projected")
  Spacer()
  ShowToggle()
} right: {
  RulesPanel(count: 3) {
    Text("Plate outline").bold(); RuleRow(glyph: "—", rule: "Top edge is horizontal"); RuleRow(glyph: "|", rule: "Right edge is vertical"); RuleRow(glyph: "↔", rule: "Width is 200")
  }
} history: {
  Step(label: "Rails"); Step(label: "Beam"); Step(label: "Screws"); Step(label: "Sketch: plate", state: "active"); RollbackBar()
} status: {
  Label("Fully defined")
}
```

**States.**

- state empty: the part has no named features → "This part has no named features · Click its edges or faces instead"
- state already projected: the feature is in the sketch → its row is ticked, tooltip "Ticked: all edges of it are in the sketch"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Part name | the clicked part | a drop-down changes to another part |
| Feature list | the part's named features: its holes, slots and patterns, and any step the maker gave a name of its own, such as "Outer V-slot, left", "End holes", "Mounting holes (4)" (the number is how many shapes it has) | a tick brings all edges of the feature into the sketch at once, as one step to undo; unticking takes them out; a feature of a switched-off step, of a step after the rollback bar or of a step built from this sketch is not listed |
| Search field | "Find a feature" | filters by name; shown when the list has more than 10 rows |
| Done button | fixed label | closes the menu and keeps what is ticked |

</div>

**Entry and exit.**

- entry: the arrow beside Project ▸ From part (also "Project from part" in the command search); the hint bar says "Click a part to list its named features · Esc ends the tool"; a click on a part opens the card beside the point clicked, inside the view and clear of the cube and its buttons; picking the part in the model tree is not built yet; library parts are not listed yet
- the row under the pointer or with the focus outlines its feature on the part in the accent colour, over everything, also when it is hidden behind other geometry

### DLG-SKETCH-05 Add or reference chooser { #dlg-sketch-05 }

**Kind:** — · **Use cases:** [UC-SKETCH-08](#uc-sketch-08), [UC-SKETCH-11](#uc-sketch-11) · **Status:** draft

**Purpose.**

Neither choice is the default, because a wrong guess silently changes the part.

The card has the question as its title and no Cancel button: leaving it is what Cancel would do. The preview lies where the sketch would come in, which is where it lies in the project and not where the card was dropped, so hovering is also how that place is seen before choosing.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "pocket arcade — HackCAD", id: "DLG-SKETCH-05", device: .wide)

SketchWindow() tools: {
  SketchTools(); Spacer(); FinishSketch()
} left: {
  Label("Model tree")
  TabWidget(selection: "Sketches") {
    Tab("Parts") { Label("") }
    Tab("Sketches") {
      VStack(alignment: .leading, spacing: 8) {
        SketchCard(picture: "SCR-SKETCH-06/openings.svg", name: "Case openings", part: "Case", used: "Used 3 times", selected: true)
        SketchCard(picture: "SCR-SKETCH-06/board.svg", name: "Board outline", part: "Main board", used: "Used 2 times")
        SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times")
        Spacer()
      }
    }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
} viewport: {
  CanvasStage(picture: "DLG-SKETCH-05/canvas.svg") {
    Popup(width: 408) {
      Text("How do you want to use this sketch?").bold()
      VStack(alignment: .leading, spacing: 4) {
        HStack(spacing: 6) { Text("Only for a library part, for which the question names the part:").font(.caption).foregroundStyle(.secondary); Callout(3) }
        Label("Seen from:")
        HStack(alignment: .top, spacing: 6) {
          VStack(spacing: 3) { Image("DLG-SKETCH-05/seen-top.svg").resizable().frame(width: 64, height: 44); PushButton("Top", checked: true).frame(width: 70) }
          VStack(spacing: 3) { Image("DLG-SKETCH-05/seen-front.svg").resizable().frame(width: 64, height: 44); PushButton("Front").frame(width: 70) }
          VStack(spacing: 3) { Image("DLG-SKETCH-05/seen-side.svg").resizable().frame(width: 64, height: 44); PushButton("Side").frame(width: 70) }
        }
        CheckBox("With inner edges")
      }
      .id("E3")
      HStack(alignment: .top, spacing: 10) {
        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 6) { Image("DLG-SKETCH-05/add.svg").resizable().frame(width: 140, height: 78); Callout(1) }
          Text("Add to this sketch").bold(); Text("Copy the lines here to edit").font(.caption)
        }
        .padding(8).frame(width: 188, height: 156, alignment: .topLeading).border(.separator).cornerRadius(3).id("E1")
        VStack(alignment: .leading, spacing: 6) {
          HStack(spacing: 6) { Image("DLG-SKETCH-05/ref.svg").resizable().frame(width: 140, height: 78); Callout(2) }
          Text("Show as reference").bold(); Text("Line up with it, never part of this sketch").font(.caption)
        }
        .padding(8).frame(width: 188, height: 156, alignment: .topLeading).border(.separator).cornerRadius(3).id("E2")
      }
    }
    .position(x: 684, y: 440)
  }
} hint: {
  Label("")
  Spacer()
  ShowToggle()
} right: {
  RulesPanel(count: 4) {
    Text("Board outline").bold(); RuleRow(glyph: "—", rule: "Top edge is horizontal"); RuleRow(glyph: "|", rule: "Right edge is vertical"); RuleRow(glyph: "↔", rule: "Width is 120"); RuleRow(glyph: "↕", rule: "Height is 65")
  }
} history: {
  Step(label: "Case shell"); Step(label: "Sketch: board outline", state: "active"); RollbackBar()
} status: {
  Label("Fully defined")
}
```

**States.**

- state open: a sketch card was dropped on the canvas of an open sketch → both choices at the drop point, neither preselected; the buttons of SCR-SKETCH-06.E4 are the same two choices and do not open this dialog
- state reference refused: the dropped sketch cannot be shown as a reference (SCR-SKETCH-06.S5) → E2 is grey and its line says why, such as "Case openings is built from this sketch"; E1 stays
- state library part: a card of the library rail (SCR-LIB-01) was dropped on the canvas of an open sketch → the question reads "How do you want to use the shape of Hex nut (metric) M3?", E3 is shown with the side chosen last, and E1 and E2 are the same two choices, grey until the shape is made; where the view is too low for the whole card, as at 200 % in a small window, the previews of E1 and E2 are left out and their names and lines stay

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Add to this sketch | "Copy the lines here to edit" with a preview in the sketch's own line style | adds ordinary lines |
| Show as reference | "Line up with it, never part of this sketch" with a preview in violet dashes | adds a reference overlay |
| Seen from | Top, Front, Side, with a picture of the outline each, and the tick "With inner edges" | above the two choices, only for a library part (S3) |

</div>

**Entry and exit.**

- hovering a choice shows it in place
- Esc or a click elsewhere closes it and adds nothing, and that click does nothing else in the canvas; it also closes when the open sketch changes, by undo for example
- changing E3 changes both previews at once; choosing E1 or E2 for a library part puts the shape on the pointer to be placed (SCR-LIB-01.I5), starting at the drop point

### DLG-SKETCH-06 Sketch origin { #dlg-sketch-06 }

**Kind:** — · **Use cases:** [UC-SKETCH-10](#uc-sketch-10) · **Status:** draft

**Purpose.** Type where the sketch's zero should be. The numbers are in the sketch's own axes and the project's units, counted from the plane's own 0,0 (the centre of the face for a sketch on a face). Nothing you drew moves; only what the rulers, typed coordinates and dimensions to the origin count from.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "pocket arcade — HackCAD", id: "DLG-SKETCH-06", device: .wide)

SketchWindow() tools: {
  SketchTools(); Spacer(); FinishSketch()
} left: {
  Label("Model tree")
  TabWidget(selection: "Sketches") {
    Tab("Parts") { Label("") }
    Tab("Sketches") {
      VStack(alignment: .leading, spacing: 8) {
        SketchCard(picture: "SCR-SKETCH-06/openings.svg", name: "Case openings", part: "Case", used: "Used 3 times", selected: true)
        SketchCard(picture: "SCR-SKETCH-06/board.svg", name: "Board outline", part: "Main board", used: "Used 2 times")
        SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times")
        Spacer()
      }
    }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
} viewport: {
  CanvasStage(picture: "DLG-SKETCH-06/canvas.svg") {
    Popup(width: 300) {
      Text("Sketch origin").bold()
      Text("Counts from the plane's 0,0 until you set one").font(.caption)
      HStack(spacing: 8) { Label("X"); LineEdit("40").frame(width: 230).id("E1"); Callout(1) }
      HStack(spacing: 8) { Label("Y"); LineEdit("25").frame(width: 230).id("E2") }
      HStack(spacing: 8) { PushButton("Reset").id("E3"); Spacer(); PushButton("Done").id("E4") }
    }
    .position(x: 684, y: 510)
  }
} hint: {
  Label("")
  Spacer()
  ShowToggle()
} right: {
  RulesPanel(count: 4) {
    Text("Board outline").bold(); RuleRow(glyph: "—", rule: "Top edge is horizontal"); RuleRow(glyph: "|", rule: "Right edge is vertical"); RuleRow(glyph: "↔", rule: "Width is 120"); RuleRow(glyph: "↕", rule: "Height is 65")
  }
} history: {
  Step(label: "Case shell"); Step(label: "Sketch: board outline", state: "active"); RollbackBar()
} status: {
  Label("Fully defined")
}
```

**States.**

- state refused: a field holds something that is not a number, a parameter or a formula → the field is red with its reason under it, the focus goes back to it, and the origin stays as it was; a name that the project does not have is asked about and made, as SCR-PARAM-02 does, in the same undo step
- state unchanged: the fields equal the origin now in force → Done only closes

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| X field | the origin's x in the sketch's own axes, in the project's units | the letter of the axis stands left of it, the same as at the end of the bottom ruler (SCR-SKETCH-01.E17); a number, a parameter or a formula as SCR-PARAM-02 takes it, with what a formula comes to below the field; shows the plane's 0,0 as 0 until an origin is set |
| Y field | the origin's y in the sketch's own axes, in the project's units | below E1 and as E1; its letter is that at the top of the left ruler, so Z on the Front plane, and Y and Z on the Right plane, and x and y on a face or a plane beside the project's origin |
| Reset button | fixed label | at the left; puts the origin back at the plane's 0,0 and closes the dialog; disabled while no origin is set |
| Done button | fixed label | at the right, the default button; keeps the origin as typed and closes the dialog |

</div>

**Entry and exit.**

- entry: Set origin… in the right-click menu of the origin mark, a point or an empty place of the sketch (SCR-SKETCH-01.I21); a small window with a title bar, at least 300 px wide, beside the point clicked and wholly on the screen, with the fields holding the origin in force; it grows when a result or a reason appears below a field
- Enter or Done sets the origin as one undo step and moves no shape; the rulers count from it at once; a formula is worked out once, so the origin does not follow its parameters later; Esc, a click elsewhere, or a change of the origin or the sketch from elsewhere closes the dialog and changes nothing

### SCR-SKETCH-01 Sketch mode { #scr-sketch-01 }

**Kind:** — · **Use cases:** [UC-SKETCH-01](#uc-sketch-01), [UC-SKETCH-02](#uc-sketch-02), [UC-SKETCH-03](#uc-sketch-03), [UC-SKETCH-04](#uc-sketch-04), [UC-SKETCH-06](#uc-sketch-06), [UC-SKETCH-08](#uc-sketch-08), [UC-SKETCH-10](#uc-sketch-10), [UC-SKETCH-11](#uc-sketch-11) · **Status:** draft

**Purpose.**

Sketch mode is a mode of the Model workspace, not a separate window. It keeps the shell's regions and changes their contents: the toolbar holds drawing tools, the right panel holds the rules and corners, and the status bar says what is still free.

SRC-18 names R for Rectangle while SRC-16 and SRC-20 name Q; both keys work. Esc and Enter both finish a sketch, as the sources say, once no tool is active.

With nothing selected, the tool asks instead of refusing: what lies under the pointer lights up, and the hint bar says what to click. While a sketch is open the tools of the Model toolbar are unavailable and say "Finish the sketch first". Choosing another workspace finishes the sketch.

Every region is shaded, also one inside a circle or a slot, which the mockup leaves plain. The crossing's message is shown to everybody, with or without guidance, because it is a fact about the sketch and no instruction.

The tools that change a drawing mark under the pointer what a click would take and show the result before it is made. One that cannot do what is asked says why in the hint bar or below the field, and changes nothing. Trim and Fillet say how many rules they had to remove.

A projected edge carries no label beside it, which the mockup shows: the hint bar, the rule list and the conflict card name it instead, so many projected edges do not cover the drawing.

Zoomed far out, the marks of a busy sketch would pile up on each other. They give way instead (S9): a mark whose geometry is too short on screen to read beside it is left out, and no mark is drawn over another. The thresholds come back a little higher than they go, so a mark at the edge does not flicker while zooming. What still matters stays: the marks of rules that fight, and those of the shapes the member is pointing at or has selected. The hint bar counts what was left out, so nothing seems lost.

The bodies switch (E13) is for drawing without the solid model in the way. It sits in the hint bar with the other sketch display switches, the mark filter and Guided · Standard, rather than under the view cube, because it means something only while a sketch is open; the row under the cube holds the view controls that work everywhere and keeps its size budget (R-VIEW-015). It is a small picture without words, like those buttons. The model keeps following the sketch while it is hidden, so it is current when it comes back. It has no key: in a sketch plain letters start tools.

A hovered rule must be seen at a glance (S11, SRC-38). The thin highlight that was there lay blue on blue free geometry and was hardly seen; now the geometry of the rule is thick, haloed and dotted at its points, and everything else steps back to a third of its strength, so the difference is one of width and brightness as well as colour.

**A base plane without a selection (SRC-38).** The origin planes were drawn 100 mm across and a face was taken before a plane, so in a woodworking project the boards hid them, and with a body selected Sketch was greyed. Now Sketch always starts, the planes reach around the model, and the hint bar names them (E15), so a plane can be chosen even when it cannot be clicked.

**Fields that look like fields (SRC-41).** That the sizes beside the pointer take typing was not obvious to testers. The fields now have frames and labels, a short line under them says what to do until the member has used them a few times, and a polygon's number of sides can be stepped with Up and Down or small − and + buttons. A double-click on a sketch's name in the lists now renames it, so the lists open a sketch with Enter or Edit sketch instead.

**Axes and rulers (SRC-43).** While a sketch is open the axes stay in the view: the sketch's own x and y, and the red, green and blue lines of the origin where they lie in its plane. Only the grey reference planes are left out. Small labels along the bottom and left edges give the coordinate of the grid lines, in the project's units and the sketch's own axes, so a size or a place can be read without dimensioning it. A sketch has an origin point, at first the plane's own 0,0; a right-click on the origin mark, a point or an empty place sets a local one, and the labels count from it. Nothing in the sketch moves when it is set, and Reset origin brings back the plane's 0,0.

**The model is a background (SRC-44).** A click beside a shape used to select the face behind it, although nothing in a sketch works on a selected face. Now the model cannot be picked while a sketch is open, unless a tool asks for one of its edges or faces. The face the sketch lies on has a light tint (E20) in the colour that planes have everywhere, which none of the sketch's own marks use, so it reads as the paper and not as a region.

**Sketch pattern.** The tool makes a useful row at once instead of asking for every number first, as a newcomer sees what a pattern is from three copies more quickly than from an empty form. Everything else is a property of the pattern and stays changeable in the panel. The label "× n" stands beside the last copy, so the count can be read without selecting anything.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "pocket arcade — HackCAD", id: "SCR-SKETCH-01", device: .wide)

SketchWindow() tools: {
  HBoxLayout(spacing: 6) { SketchTools(active: "Ellipse").id("E1"); Callout(1) }
  Spacer()
  Callout(2); FinishSketch().id("E2")
} left: {
  TreePanel {
    TreeWidgetItem("Case") { ProcessChip(process: "print") }
    TreeWidgetItem("Main board") { ProcessChip(process: "bought") }
    TreeWidgetItem("Sketch: mount plate").selected()
  }
} viewport: {
  CanvasStage(picture: "SCR-SKETCH-01/canvas.svg") {
    Area(width: 520, height: 350).position(x: 422, y: 338).id("E10")
    Area(width: 740, height: 20).position(x: 455, y: 666).id("E17")
    Area(width: 20, height: 590).position(x: 62, y: 350)
    Area(width: 28, height: 28).position(x: 170, y: 500).id("E18")
    Area(width: 740, height: 4).position(x: 455, y: 500).id("E19")
    Area(width: 190, height: 124).position(x: 305, y: 412).id("E9")
    Area(width: 60, height: 26).position(x: 434, y: 186).id("E5")
    Area(width: 200, height: 150).position(x: 545, y: 262).id("E7")
    HStack(spacing: 6) {
      LineEdit("20").frame(width: 64).state(.focused); LineEdit("10").frame(width: 64)
    }
    .position(x: 704, y: 470).id("E4")
    Callout(4).position(x: 794, y: 470)
    Label("14 marks hidden at this zoom").id("E14").position(x: 700, y: 24)
    Label("Top (XY)").id("E15").position(x: 830, y: 644)
    Text("A sketch on a face: the whole face is tinted").font(.caption).padding(6).background(.surface).border(.blue).id("E20").position(x: 420, y: 24)
    Label("Type a value · Tab for the next · Enter to place").position(x: 704, y: 500).id("E16")
  }
  .id("E3")
} hint: {
  Label("Click the centre, then drag the long axis").id("E11"); Callout(11)
  Label("From the centre").id("E12")
  Spacer()
  Callout(6); ShowToggle().id("E6")
  ToolButton("◼").id("E13"); Callout(13)
} right: {
  Label("Constraints (1)").bold()
  VStack(alignment: .leading, spacing: 5) {
    Text("Slot").bold()
    RuleRow(glyph: "—", rule: "Slot is horizontal")
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Case shell"); Step(label: "Sketch: mount plate", state: "active"); RollbackBar()
} status: {
  Callout(8); Label("2 things free: height, position").id("E8")
}
```

**States.**

- state empty: the sketch has no geometry → grid and origin only; the hint bar reads "Pick a tool and draw your first shape"
- state free or defined: while editing → free geometry is blue with open handles, fully defined geometry is ink with solid handles
- state fully defined: nothing can move → all geometry is ink and the status bar reads "Fully defined"
- state conflict: rules disagree → the items involved are red with a warning triangle, the hint bar reads "Remove one of the rules in red, they fight: ‹rules›", and DLG-SKETCH-03 is open
- state crossing: an outline crosses itself → no shading, the crossing is circled, and the hint bar reads "This outline crosses itself here" once no shape is being drawn
- state source lost: a projected edge's source is gone → the edge is grey dashed with a broken-link mark; the hint bar reads "1 projected edge lost its source", or the number of edges, and that a right-click repairs it
- state face lost: the sketch's face is gone → banner "This sketch lost its face" with the button Pick a new face; the sketch stays editable
- state solving failed: the solver finds no solution → the last good geometry stays, and the hint bar reads "That move isn't possible with the rules you have"
- state small on screen: the sketch is zoomed out until its marks would crowd → a glyph whose shortest curve is under 36 px on screen, and a size label whose measured length is under 24 px, are left out, and no mark is drawn over another; the marks of rules that fight and of the selected or hovered shapes stay; E14 shows the count; zooming in brings them back at 40 px and 28 px, so they do not flicker at the edge
- state bodies hidden: E13 is off → the bodies of every part are gone from the view; the sketch, its grid, its projected geometry and its marks stay; every edit still rebuilds the model behind it; while Project, From part, Pick a new source or the picking of a new face for a lost face is on the bodies show, and they go again when it ends
- state rule hovered: the pointer rests on a glyph (E5) or a row of SCR-SKETCH-02 → the geometry the rule ties together is drawn 4 px wide in the hover colour over a 12 px halo of the hover colour at 35 % opacity, each point it ties is a 9 px dot of the hover colour ringed in the background colour, and the rest of the sketch, its glyphs and its size labels are drawn at 35 % opacity, except the marks of rules that fight; the rule's glyph and its row are lit together; it ends when the pointer leaves
- state final result: the sketch feeds later steps → the view shows the finished part, not the sketch alone, with the Result / At this step switch of SCR-MODEL-04 in the banner; a drag runs each move at once and the rebuild waits until the pointer rests (about 150 ms) or is released, and after a rebuild of over 1 s only on release, with the hint "Large part: it rebuilds when you let go"
- state local origin: the member set an origin other than the plane's 0,0 → E18 sits there with the letter O, E17 reads 0 at it, the grid and the axes of E19 go through it, the project's own lines in the plane stay where they are, and the plane's own 0,0 keeps a smaller cross in the grid colour; the status bar says nothing more
- state rulers crowded: the zoom puts neighbouring grid lines less than 48 px apart → E17 labels every second, fifth or tenth line and so on, whichever first gives at least 48 px, and always the line through the origin; zooming in brings the others back at 56 px (more for wide labels, which always keep 12 px between them), so they do not flicker at the edge

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Sketch toolbar | fixed order: Line, Rectangle, Circle, Arc, Slot, Polygon, Ellipse, Spline, Text, then Project, Offset, Trim, Fillet, Mirror, Sketch pattern, Construction, then Dimension and Constrain ▾ | replaces the Model toolbar while a sketch is open; the active tool is highlighted; every tool has a tooltip with its name, its key and what it does |
| Finish sketch button | fixed label with a check mark and a green border | at the right end of the toolbar, apart from the tools; ends the sketch |
| Sketch canvas | the open sketch, seen straight on, with a grid in project units, its axes (E19) and its origin marked (E18) | click selects, drag moves geometry within its rules, Shift-click adds to the selection |
| Value field at the cursor | the sizes of the shape being drawn | typing replaces the value, and digits go into the first field that nothing was typed into; Tab moves to the next; Enter accepts; the reason a value cannot be is shown below the fields; they stay clear of the buttons over the canvas; each field is drawn as a field, with a frame, its label before it ("Width", "Sides") and its value selected while the pointer sets it, so that it plainly takes typing; a count such as Sides has small − and + buttons after it, and Up and Down step it by one while the pointer draws (I20) |
| Constraint glyphs | one per rule, beside its geometry, with the reference guide's symbols, such as — for horizontal, ⊥ for perpendicular and = for equal | hover highlights everything the rule ties together (S11); click selects the rule; while the sketch is small on screen some give way (S9) |
| Show all / Show dimensions / Show none | three-way toggle in the hint bar, the chosen one with a bar at its foot | filters glyphs and dimension labels in the canvas, never the rules themselves; the marks of rules that fight stay; where the hint bar has no room for these words beside its other parts at their smallest, once E14 has its short form, the buttons say All / Dimensions / None and their tooltips start with their words, which screen readers still hear |
| Free-motion arrows | the remaining directions of the selected item, one arrow with two heads for each and a curved one for a turn, and none for a size | appear on selecting blue geometry, at most 12 at once with the last selected first; they are not handles and stand clear of marks and size labels |
| Status bar text | "2 things free: height, position", "Fully defined" or "Two rules disagree" | underlined while something is free; click selects and highlights the free items |
| Projected geometry | copied edges | long blue dashes with a link mark; takes rules and can be snapped to, cannot be dragged; the hint bar names a selected one with its part, for example "Projected edge 3 of Motor follows the part" |
| Region shading | closed regions | light fill; hovering one thickens its outline |
| Hint bar | one sentence for the active tool, or how the one selected shape can still move and what of it is not set yet | for example "Click the centre, then drag the long axis" |
| From the centre | checkbox in the upper left corner of the canvas, beside the ruler (E17), only while Rectangle or Arc is active | the first click is the centre; holding Ctrl does the same |
| Bodies switch, a small solid box | the member's setting | a 24 × 24 px icon button at the right end of the hint bar, after E6 and the Guided · Standard switch; framed and filled while the bodies are shown, with neither while hidden, also under the pointer (a press fills it); tooltip "Hide bodies: see only the sketch" or "Show bodies: see the sketch on the model"; no key, as plain letters start tools in a sketch |
| Plane buttons "Top (XY)", "Front (XZ)", "Right (YZ)" | the origin planes | three small buttons in the hint bar after its sentence, only while Sketch waits for a face or plane (I9); hovering or focusing one lights that plane in the view as a face does under the pointer; a click or Enter starts the sketch on it; tooltips "Sketch on the Top plane (XY)" and so on |
| Hidden marks count | how many marks the zoom leaves out | in the hint bar left of E6, only in S9: "14 marks hidden at this zoom"; tooltip "Zoom in to see them, or select a shape to see its marks"; where the hint bar has no room for the words it says "14 hidden" and the tooltip starts with the words, so it never takes the room of E6 |
| Typing hint | how to use E4 | one line in the small font, the last line of E4 under its fields and the reason line: "Type a value · Tab for the next · Enter to place"; shown whenever E4 shows, until the member has placed three shapes with a typed value, and again after Reset hints (DLG-SHELL-03.E3); in guided mode always |
| Rulers | the coordinate of the grid lines | small labels, along the bottom edge of the canvas for the vertical grid lines and along the left edge for the horizontal ones, in the project's units and measured from the sketch's origin (E18), each at its line with a short tick; the sketch's axes are named at the ends, such as X at the right end of the bottom ruler and Y at the top of the left ruler, or X and Z on the Front plane and Y and Z on the Right plane; the names are bold, a capital only where the axis is the project's own line; no unit is written, each text lies on a plate of the canvas colour, and the label of the origin moves in from the end of an edge so that zero is always found; they follow zoom and pan, are drawn over the grid and under the shapes, never take a click, and are away while the view does not look straight at the sketch |
| Origin mark | the sketch's origin | a small circle with a cross on the origin, drawn in the same way for the plane's own 0,0 and for a local origin, which also carries the letter O, bold, at its lower right, clear of the rule badge that a rectangle's corner has at its lower left; right-click it for I21 and I22; with Dimension on, a click takes it as the second point, or as the first (a point of a shape at the same place comes first) |
| Axis lines | the sketch's own x and y, and the X, Y and Z lines of the project's origin that lie in the sketch's plane | thin lines through the whole canvas, 70 % opaque, over the grid and under the shapes: an axis that lies on a line of the project's origin takes that line's colour (X red, Y green, Z blue), and any other axis of the sketch is red for its x and green for its y, as SCR-MODEL-01 draws a selected sketch's arrows; no grey origin plane is drawn while a sketch is open |
| Sketch face tint | the face the open sketch lies on | the whole face filled in the plane colour at 12 % with a 1 px border along its edges, as a selected sketch's plane is drawn outside the sketch; under the grid, whose lines stay visible on it in every look, the axes, the regions and the shapes; cut with the body in a section view; it never lights up under the pointer and takes no click; none on an origin plane or a datum plane, and none while the bodies are hidden (S10) or the face is lost (S7) |

</div>

**Entry and exit.**

- entry: S, or Sketch, whatever is selected: with one face selected the sketch starts there or offers a plane (DLG-SKETCH-01), otherwise a selection Sketch cannot use (a body, an edge, a corner, a sketch, several faces) is dropped and I9 follows; or double-click a sketch step in the history bar or a sketch drawn in place in the 3D view, or press Enter on a sketch's row, or choose Edit sketch in its right-click menu, in the model tree or the Sketches tab (a double-click on a name there renames it, SCR-MODEL-01.I6)
- exit: Finish sketch, or Enter when no tool or field is active; Esc undoes one thing at a time: the typed value, the unfinished shape, the tool, the selection, and then it finishes the sketch; Enter ends a chain of lines, accepts an unfinished shape where the pointer is, or ends the tool, before it finishes the sketch
- drawing keys: L Line, R or Q Rectangle, C Circle, A Arc, O Offset, hold T Trim, X Construction, D Dimension
- Line: click point to point, and stop with a double-click, Enter, Esc or a click on the first point; drag from the end of a line or arc for a tangent arc
- hold Alt while drawing to add no automatic rules; a faint glyph shows each one as it is added
- right-click a shape, or an empty place for the whole sketch ▸ Lock position: pins it to the origin, or to a selected projected point; grey with "Already in place" when nothing there can move
- rectangle: two corners, or hold Ctrl for centre then corner; selecting the finished rectangle opens SCR-SKETCH-03
- hold T and click a piece or drag across several to remove them, with any tool, or use the Trim tool; press Shift after T to extend instead, as Shift and T together are the rule Tangent; what would go is marked first; while something is begun, T says to end it with Esc first
- S or Sketch with nothing selected: the three planes are shown, each reaching 10 % beyond the bodies on every side and at least 100 mm across, with E15 in the hint bar; the next click on a flat face or a plane, or a click on E15, starts the sketch there; a face in front of or behind a plane is taken before the plane, so E15 reaches a plane the bodies hide; Esc ends picking
- the next point is placed by a click, or where a drag from the last one ends
- panning, orbiting, zooming and scrolling keep the unfinished shape, also in Pan and Orbit mode; another tool drops it and keeps what is finished
- undo in a chain of lines takes back its last line, and the chain goes on from the end that is left
- Spline: click point after point and end with a double-click or Enter, or close it with a click on the first point; without a tool, a double-click on a spline adds a point, and Delete or Backspace takes the selected points away, with anything else selected it says to hold T
- Fillet: click a corner, then click how round it becomes or type the radius; the new corner is shown before the click, and the largest radius that fits stands below the field when the typed one does not
- Offset: click a line, an arc or a circle, which takes the whole chain, or begin with a selection; then click where the copy goes or type the distance, where a minus turns it to the other side
- Mirror: begin with a selection, or click the shapes and press Enter; then click the line to mirror across
- Project: click an edge, or a face for all its edges, of any part; what would come is shown first, and what cannot be projected says why; the tool stays on until Esc
- right-click a projected edge ▸ Break link: makes it an ordinary shape that is locked in place; for one that lost its source also ▸ Pick a new source, then click the edge it follows from now on
- click E13 → hides or shows the bodies at once (S10), keeping the camera, the tool and the selection; the choice is saved for the member and holds for every sketch and project, starting at shown; the Model workspace always shows the bodies
- Polygon: click the centre, then a corner; while the corner follows the pointer, Up and Down, or the − and + buttons of E4, change the number of sides by one within 3 to 64 without moving the pointer, and the tool keeps the last count for the next polygon of the same open sketch; after drawing, the number of sides and the width stay changeable in the Polygon section of the panel (SCR-SKETCH-02.E8)
- right-click the origin mark, a point of the sketch or an empty place ▸ Set origin here (the point, or the nearest grid crossing for an empty place), or ▸ Set origin… which opens DLG-SKETCH-06; the origin changes at once as one undo step, and no shape moves; Set origin here is disabled with its reason where the origin is already ("It is here already") and while the plane is seen from the side ("Turn the view to the sketch first"); a line or a curve has neither, as it is no point
- right-click the origin mark when it is local ▸ Reset origin, or the Reset button of DLG-SKETCH-06: the origin goes back to the plane's own 0,0 as one undo step
- only the sketch can be picked: with no tool on, the faces, edges, corners and bodies of the model neither light up nor are selected; a click, a double-click or a box drag on them does what it does on an empty place of the canvas; a box drawn to the right selects the shapes of the sketch that lie in it as a whole, one drawn to the left also those that it crosses, and none while a tool is on; while Project, From part, Pick a new source or the picking of a new face is on, what the tool can take lights up and is picked, and this ends with the tool; Measure reads the model as outside a sketch
- Sketch pattern: begin with a selection, or click the shapes and press Enter; it makes 3 in a row at once, with "× 3" beside the last copy, and selects the shapes, so that the Pattern section of the panel (SCR-SKETCH-02.E10) opens for the count, the spacing, a second direction or a circle; copies follow their originals and cannot be dragged, and the hint bar of a selected copy says so; right-click a copy ▸ Break link to the pattern makes it a shape of its own and leaves the other copies linked, ▸ Select the originals selects what it repeats; Text, and a copy itself, cannot be repeated, and the hint bar says why

### SCR-SKETCH-02 Constraints list { #scr-sketch-02 }

**Kind:** — · **Use cases:** [UC-MODEL-13](model.md#uc-model-13), [UC-SKETCH-02](#uc-sketch-02), [UC-SKETCH-11](#uc-sketch-11) · **Status:** draft

**Purpose.**

The list in the right panel that says, in sentences, which rules hold the sketch together. It is where a rule is read, hidden or removed.

**Name and shape sections (SRC-41).** Testers looked for the sketch's name in its properties, beside its rules, so the panel now starts with a Name field. A polygon also keeps its number of sides and width there: selecting it shows a small Polygon section, so a count typed wrong while drawing is fixed without drawing again.

**References.** A sketch shown as a reference is not one of the open sketch's own shapes, so it has no group among the rules. It is listed above them by name, because a hidden reference has nothing left in the canvas to click, and a reference whose source was deleted has to say so somewhere.

**The angle of a polygon (SRC-44).** Which way a polygon points could be chosen only with the click that drew it. The Polygon section now has the angle too, and a button for the change that is wanted most: from a corner on top to a flat side on top. Where a rule already holds the direction, the section says which one, instead of making two rules that fight.

**Patterns.** A pattern has no rules in the list: its copies follow their originals by construction, so a long pattern does not fill the list with rules that nobody made. The Pattern section takes their place, and it opens from an original as well as from a copy.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "mill stand — HackCAD", id: "SCR-SKETCH-02", device: .wide)

SketchWindow(type: "Woodworking", tabs: ["Model", "Assembly", "Drawing", "CAM"], units: "in · 1/32") tools: {
  SketchTools(); Spacer(); FinishSketch()
} left: {
  TreePanel(shelves: ["Lumber", "Sheet goods", "Hardware"]) {
    TreeWidgetItem("Cabinet") { ProcessChip(process: "cut") }
    TreeWidgetItem("Drawers × 3") { ProcessChip(process: "cut") }
    TreeWidgetItem("Mill") { ProcessChip(process: "bought") }
    TreeWidgetItem("Sketch: pod side").selected()
  }
} viewport: {
  CanvasStage(picture: "SCR-SKETCH-02/canvas.svg") { Label("") }
} hint: {
  Label("")
  Spacer()
  ShowToggle()
} right: {
  HStack(spacing: 6) { Label("Name").frame(width: 50); LineEdit("Sketch: pod side").id("E7"); Callout(7) }
  VStack(alignment: .leading, spacing: 5) {
    HStack(spacing: 6) { Text("Polygon").bold(); Callout(8) }
    HStack(spacing: 6) { Label("Sides").frame(width: 50); PushButton("−"); LineEdit("6").frame(width: 50); PushButton("+") }
    HStack(spacing: 6) { Label("Width").frame(width: 50); LineEdit("40").frame(width: 80) }
    HStack(spacing: 6) { Label("Angle").frame(width: 50); LineEdit("30°").frame(width: 80); PushButton("Turn") }
  }
  .padding(5).background(.surface).border(.separator).cornerRadius(3).id("E8")
  VStack(alignment: .leading, spacing: 5) {
    HStack(spacing: 6) { Text("Pattern 1 · × 12").bold(); Callout(10) }
    HStack(spacing: 6) { Label("Kind").frame(width: 50); ComboBox(items: ["Linear"], currentText: "Linear") }
    HStack(spacing: 6) { Label("Along").frame(width: 50); ComboBox(items: ["Horizontal"], currentText: "Horizontal") }
    HStack(spacing: 6) { Label("Count").frame(width: 50); LineEdit("slats").frame(width: 80) }
    HStack(spacing: 6) { Label("Spacing").frame(width: 50); LineEdit("1 1/2").frame(width: 80) }
    Toggle("Second direction", isOn: false)
    HStack(spacing: 4) { PushButton("Break all links"); PushButton("Remove copies") }
  }
  .padding(5).background(.surface).border(.separator).cornerRadius(3).id("E10")
  VStack(alignment: .leading, spacing: 5) {
    HStack(spacing: 6) { Text("References").bold(); Callout(9) }
    HStack(spacing: 4) { Text("Case openings").font(.caption); Spacer(); PushButton("Hide").frame(width: 50); PushButton("⋯").frame(width: 30) }
  }
  .padding(5).background(.surface).border(.separator).cornerRadius(3).id("E9")
  HStack(spacing: 6) { Label("Constraints (10)").bold().id("E1"); Callout(1) }
  VStack(alignment: .leading, spacing: 5) {
    HStack(spacing: 6) { Text("Pod outline").bold().id("E2"); Callout(2) }
    RuleRow(glyph: "—", rule: "Bottom edge is horizontal", selected: true).id("E3")
    HStack(spacing: 6) { Callout(3); Spacer(); Callout(4); Callout(5) }
    HStack(spacing: 5) {
      Text("|").foregroundStyle(.blue).frame(width: 16); Text("Front edge is vertical").font(.caption); Spacer()
      Image(systemName: "eye").foregroundStyle(.secondary).id("E4"); Image(systemName: "trash").foregroundStyle(.secondary).id("E5")
    }
    .padding(5).frame(maxWidth: .infinity).background(.surface).border(.separator).cornerRadius(3)
    RuleRow(glyph: "|", rule: "Rear edge is vertical", hidden: true)
    RuleRow(glyph: "↔", rule: "Depth is 6")
    RuleRow(glyph: "↕", rule: "Front height is 1 1/2")
    RuleRow(glyph: "∠", rule: "Sloping edge is at 30°")
    RuleRow(glyph: "⌖", rule: "Locked to origin")
    HStack(spacing: 6) {
      HStack { Text("Rear height (4.96)").font(.caption).foregroundStyle(.secondary); Spacer() }.padding(5).background(.surface).border(.separator).cornerRadius(3).id("E6")
      Callout(6)
    }
    Text("Cable hole").bold().padding(.top, 6)
    RuleRow(glyph: "Ø", rule: "Diameter is 1/2")
    RuleRow(glyph: "↔", rule: "Centre is 1 9/16 from the rear edge")
    RuleRow(glyph: "↕", rule: "Centre is 1 5/8 above the bottom edge")
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Cabinet"); Step(label: "Drawers"); Step(label: "Sketch: pod side", state: "active"); RollbackBar()
} status: {
  Label("Fully defined")
}
```

**States.**

- state empty: the sketch has no rules → "No rules yet · Draw a shape and obvious rules are added for you"
- state no rules for the selection: → "Nothing holds this yet" and the button Show valid constraints, which opens DLG-SKETCH-02
- state conflict: a row clashes → the row is red with a warning triangle and opens DLG-SKETCH-03 on click
- state derived: an automatic or corner rule → the row names its source, such as "Corners A (top) equal · R = r_corner", and its bin asks in the Corners panel instead
- state sides refused: a number of sides outside 3 to 64, or not whole → "A polygon has 3 to 64 sides" under the field; the polygon does not change
- state rules dropped: a smaller number of sides took away sides that had rules → a line under the fields says "2 rules on the removed sides were removed" until the next selection
- state source lost: the sketch that a reference shows was deleted → its row in E9 reads "Case openings · source lost", its lines stay as they were last seen, still violet and dashed, and of its menu Move, Turn and Mirror are grey
- state angle held: a rule such as "Line 1 is horizontal" already sets which way the polygon points → Angle shows the angle in grey and takes no typing, Turn is grey, and a line under them names the rule in the words of its row in E3: "Held by: Line 1 is horizontal"; removing that rule makes both available; a corner that only lies on a locked point leaves both available, and an angle that would take it off the point is refused (S9)
- state angle refused: an angle outside 0° to less than 360°, or one the other rules do not allow → the reason under Angle, such as "The polygon can't turn to 20° around its centre", with the rule in the way; the polygon does not change
- state pattern value refused: a count that is not a whole number from 1 to 1000, a spacing of 0, or a value that puts copies exactly on their originals → the reason under the field or the section, and the pattern does not change; when a parameter comes to such a value, the pattern keeps the last count it had, the section shows the reason, and "× n" in the canvas takes the colour of a conflict

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Panel title | "Constraints" with the number of rules | in the right panel while a sketch is open |
| Group heading | the selected item in plain words, such as "Top edge" | with nothing selected, groups follow the sketch's shapes |
| Rule row | a sentence such as "Top edge is horizontal" or "Corners A are equal" with the rule's glyph | hover highlights the geometry it ties together as SCR-SKETCH-01.S11 shows it, and the row takes the hover background; click selects the rule |
| Eye button | per row | hides or shows the rule's glyph; the rule stays in force |
| Bin button | per row | removes the rule; the freed geometry turns blue |
| Reference row | a measured value in grey brackets, such as "Rear height (4.96)" | listed last in its group |
| Name field | the open sketch's name | at the top of the right panel, above E1 and any shape section (E8), labelled "Name"; renames the sketch as SCR-MODEL-01.I6 does (I3) |
| Polygon section | the selected polygon's number of sides, width and angle | between E7 and E1, only while one polygon is selected (a side, or all of its sides) and no tool is on: heading "Polygon", then "Sides" (3 to 64, with − and + buttons) "Width" (corner to corner, a number, a parameter or a formula as SCR-PARAM-02 takes it) and "Angle" (of its first corner, from the sketch's x axis, anticlockwise, taken in the same way), with the button "Turn" after it (I4, I7) |
| References section | the heading "References" and a row for each sketch shown as a reference in the open one: its name, a Hide or Show button and a "⋯" button | above E1, below E8; only while the open sketch shows a reference; "⋯" opens the menu of I5 |
| Pattern section | the pattern of the selected shapes | below E8 and above E9, only while shapes of one pattern are selected, an original or a copy, and no tool is on: heading "Pattern 1 · × 12", then "Kind" (Linear or Circular); for Linear "Along" (Horizontal, Vertical, a line of the sketch or Pick a line…), "Count" and "Spacing", the checkbox "Second direction" and, while it is on, the same three again; for Circular "Around" (Origin of the sketch, a point of the sketch or Pick a point…), "Count" and "Angle", 360° at first; below them the buttons "Break all links" and "Remove copies"; the count includes the original, and Count, Spacing and Angle take a number, a parameter or a formula as SCR-PARAM-02 does |

</div>

**Entry and exit.**

- selecting geometry in the canvas filters the list; clicking a row selects in the canvas
- Delete removes the selected rule; undo brings it back
- in E7, Enter or leaving the field keeps a valid name as one undo step, Esc puts the old name back; an empty or taken name shows its reason under the field (SCR-MODEL-01.S6)
- in E8, Enter, leaving the field or a − or + click redraws the polygon at once with the new number of sides or width, around the same centre and with its first corner at the same angle, as one undo step; rules on the sides that remain stay (S6)
- "⋯" in E9, or a right-click on a line of the reference in the canvas, opens Copy into sketch, Move reference, Turn reference 90°, Mirror reference, Hide reference (or Show reference) and Remove reference; with some of its lines selected in the canvas also Copy the selected lines into sketch; each is one undo step
- Move reference lets the pointer carry the reference by its point nearest to the click; it snaps to points of the sketch's own shapes and to the origin; R turns it by 90°, M mirrors it, a click or Enter places it and Esc leaves it where it was; the hint row reads "Click where the reference goes · R turns it, M mirrors it · Esc leaves it where it was"
- in E8, Enter or leaving Angle turns the polygon at once about its centre to the angle typed, keeping its centre, width and sides, as one undo step, and the angle is then a size that holds it, listed among its rules; Enter on the angle shown holds it there, leaving the field unchanged does not; Turn turns it by half the angle between two corners, 30° for a hexagon, which changes a corner at the top into a flat side; Turn polygon… in the right-click menu of a polygon's side selects the polygon and puts the cursor in Angle
- in E10, Enter, leaving a field or a choice changes the pattern at once as one undo step; Pick a line… and Pick a point… wait for one click in the canvas and Esc keeps what the pattern has; a copy that remains after a change of the count stays the same shape for the rules and features that use it; Break all links makes every copy a shape of its own, and Remove copies takes the copies away and leaves the originals

### SCR-SKETCH-03 Corners panel { #scr-sketch-03 }

**Kind:** — · **Use cases:** [UC-SKETCH-05](#uc-sketch-05) · **Status:** draft

**Purpose.** The right panel for a selected closed shape. It groups the corners, and gives each group a type and a value. It stands in the Properties above the rules of the selection.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "pocket arcade — HackCAD", id: "SCR-SKETCH-03", device: .wide)

SketchWindow() tools: {
  SketchTools(); Spacer(); FinishSketch()
} left: {
  TreePanel {
    TreeWidgetItem("Case") { ProcessChip(process: "print") }
    TreeWidgetItem("Main board") { ProcessChip(process: "bought") }
    TreeWidgetItem("Sketch: case outline").selected()
  }
} viewport: {
  CanvasStage(picture: "SCR-SKETCH-03/canvas.svg") {
    Area(width: 480, height: 130).position(x: 478, y: 308).id("E6")
  }
} hint: {
  Label("Click a corner to select it · Alt-click: own value · Shift-click two: make equal")
  Spacer()
  ShowToggle()
} right: {
  Label("Corners").bold()
  VStack(alignment: .leading, spacing: 8) {
    HStack(spacing: 4) { Image("SCR-SKETCH-03/map.svg").resizable().frame(width: 222, height: 96).id("E1"); Callout(1) }
    HStack(spacing: 6) { PushButton("Make equal").id("E7"); Callout(7); Spacer() }
    HStack(alignment: .top, spacing: 4) {
      VStack(alignment: .leading, spacing: 4) {
        HStack(spacing: 4) { PushButton("All the same"); PushButton("Top / bottom", checked: true) }
        HStack(spacing: 4) { PushButton("Left / right"); PushButton("Diagonals") }
        PushButton("Each its own")
      }
      .id("E2")
      Callout(2)
    }
    VStack(alignment: .leading, spacing: 5) {
      HStack(spacing: 6) { HStack(spacing: 6) { Image("SCR-SKETCH-03/A.svg").frame(width: 22, height: 22); Text("Top left, Top right").font(.caption); Spacer() }.id("E3"); Callout(3) }
      HStack(spacing: 4) { HStack(spacing: 0) { PushButton("Round", checked: true); PushButton("Chamfer"); PushButton("Sharp") }.id("E4"); Callout(4) }
      HStack(spacing: 6) { ParamField(text: "r_corner = 12").id("E5"); Callout(5) }
    }
    .padding(6).frame(maxWidth: .infinity, alignment: .leading).border(.separator).cornerRadius(3)
    VStack(alignment: .leading, spacing: 5) {
      HStack(spacing: 6) { HStack(spacing: 6) { Image("SCR-SKETCH-03/B.svg").frame(width: 22, height: 22); Text("Bottom left, Bottom right").font(.caption); Spacer() } }
      HStack(spacing: 4) { HStack(spacing: 0) { PushButton("Round", checked: true); PushButton("Chamfer"); PushButton("Sharp") } }
      HStack(spacing: 6) { ParamField(text: "r_grip = 30") }
    }
    .padding(6).frame(maxWidth: .infinity, alignment: .leading).border(.separator).cornerRadius(3)
    Spacer()
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Sketch: case outline", state: "active"); RollbackBar()
} status: {
  Label("Fully defined")
}
```

**States.**

- state rectangle or other closed shape with four corners: → all five chips
- state other shapes: not four corners → only All the same and Each its own
- state too large: the value does not fit its side → the field says "Too large: the corners take more than their side", the corners and the side are red, and "Largest that fits: 52.5" is a button under the field
- state no corners: a circle, ellipse or slot is selected → the panel is not shown
- state open shape: the outline is not closed → "Close this outline to set its corners"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Corner map | a small copy of the shape with one button per corner, showing its group letter and colour | click chooses the corner and offers Own value beside Make equal while its group has more than one corner; drag a button onto another group's letter to join that group |
| Grouping chips | All the same · Top / bottom · Left / right · Diagonals · Each its own | one click regroups every corner; the chip that matches the present grouping is highlighted |
| Group row | letter and colour (A blue, B green), then the corner names in the group | one row per group |
| Corner type | Round, Chamfer, Sharp | per group; Sharp hides the value field |
| Value field | a number, a parameter or a formula (SCR-PARAM-02) | updates every corner of the group |
| Corner badges in the canvas | the same letters as the map, small discs just outside each corner, while the shape is selected and no tool is active | same clicks and drags as the map |
| Make equal | shown with two or more corners selected | joins them into the first one's group |

</div>

**Entry and exit.**

- entry: select a closed sketch shape
- Alt-click a corner: it gets a group of its own at its present value
- Shift-click two corners, then Make equal
- clicking "Largest that fits" puts that value in the field

### SCR-SKETCH-04 Dimension tool and labels { #scr-sketch-04 }

**Kind:** — · **Use cases:** [UC-SKETCH-06](#uc-sketch-06), [UC-PARAM-02](param.md#uc-param-02) · **Status:** draft

**Purpose.**

Both styles use the same lines, arrows and places. Only the words change, so switching never moves anything.

Built (#22, #24, #25): the tool with its ghost, the four angles, the value field on the label, the lines and arrows, moving a label, and the whole menu. Since #25 both styles: Guided with pills, the letter of an equal group in a ring at its arc's centre and the = A tags (E5); Standard as on a drawing, with a count such as "2X R12" and the parameter on hover. The switch (E6) is two small buttons in the hint bar under the view rather than a box over its bottom left corner, so it covers nothing of the sketch; until the member chooses, it follows guided mode (I4).

A field that opens after placing holds the present value with its unit, so Enter alone keeps it. One that opens on a double-click holds what was typed before. "Make parameter" and "Use one parameter" still ask in their own dialogs (DLG-PARAM-01), as a new name needs more than a value.

A size is never placed twice (SRC-38). Before the click the tool knows whether the picked items already carry that size (S6), and whether the other sizes already decide it (S7): the first offers the size that is there to change, the second places a reference that only measures, as AC4 of F-SKT-8 needs for a rear height. So placing a size never opens the conflict card; it is left for the clashes a pick cannot foresee.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "camera bracket — HackCAD", id: "SCR-SKETCH-04", device: .wide)

SketchWindow() tools: {
  SketchTools(active: "Dimension"); Spacer(); FinishSketch()
} left: {
  TreePanel {
    TreeWidgetItem("Sketch: bracket side").selected()
  }
} viewport: {
  CanvasStage(picture: "SCR-SKETCH-04/canvas.svg") {
    Area(width: 190, height: 150).position(x: 325, y: 335).id("E1")
    Area(width: 190, height: 130).position(x: 250, y: 415).id("E2")
    Area(width: 100, height: 26).position(x: 660, y: 322).id("E4")
    Area(width: 42, height: 26).position(x: 284, y: 142).id("E5")
    OtherState(caption: "Next: after the click", width: 232) {
      HStack(spacing: 6) { LineEdit("=bend_angle").state(.focused).id("E3"); Callout(3) }
    }
    .position(x: 772, y: 170)
    OtherState(caption: "Right-click on the placed 105° label", width: 232) {
      HStack(alignment: .top, spacing: 6) {
        VStack(alignment: .leading, spacing: 0) {
          MenuRow(text: "Make parameter…", on: true); MenuRow(text: "Use one parameter ▸"); Divider(); MenuRow(text: "Change size…"); MenuRow(text: "Show uses ▸"); Divider(); MenuRow(text: "Flip to 75°"); MenuRow(text: "Flip to 255°"); MenuRow(text: "Make reference"); MenuRow(text: "Remove")
        }
        .background(.surface).border(.separator).frame(width: 174).id("E7")
        Callout(7)
      }
    }
    .position(x: 772, y: 548)
  }
} hint: {
  Label("Angle 105°: move into the corner that you mean, and click")
  Spacer()
  ShowToggle()
  HStack(spacing: 2) { PushButton("Guided", checked: true); PushButton("Standard") }.id("E6")
  Callout(6)
} right: {
  RulesPanel(count: 5) {
    Text("Base").bold(); RuleRow(glyph: "—", rule: "Base is horizontal"); RuleRow(glyph: "↔", rule: "Base is 40"); RuleRow(glyph: "↕", rule: "Thickness is 4")
    Text("Back leg").bold(); RuleRow(glyph: "↔", rule: "Back leg is 30"); RuleRow(glyph: "=", rule: "Corners A are equal")
  }
} history: {
  Step(label: "Sketch: bracket side", state: "active"); RollbackBar()
} status: {
  Label("1 thing free: angle")
}
```

**States.**

- state driving: a typed number → ink text, without a unit: "105"
- state parameter or formula: → purple "height = 105 mm", or purple "width / 2 = 52.5 mm"
- state reference: → grey value in brackets, "(42.5)"; not editable
- state conflict: → red with a warning triangle and DLG-SKETCH-03
- state invalid pick: the two items have no dimension → the hint bar says what to click instead
- state already sized: the picked items already have a size of the kind the mouse points at (the same length, distance, diameter or radius of the same circle, or the angle between the same two lines), driving or reference → no ghost; that size's label is lit as on hover and the hint bar says "Width already has a size, 105. Click to change it"
- state already given: the other sizes and rules already decide the value the ghost would set → the ghost is grey with its value in brackets, "(105)", and the hint bar says "The other sizes give 105 already, so this one would only measure"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Ghost dimension | follows the mouse after the first click | dashed lines, arrows and label of the kind it would place, with its present value; the hint bar names the kind and what else can be clicked |
| Four angle labels | the four candidate angles between two lines | the one under the mouse is bold; a click places it |
| Value field | opens on the placed label (SCR-PARAM-02) | accepts a number, a name or a formula |
| Dimension label | Guided: a pill such as "r_corner = R12 mm"; Standard: plain text "R12" on a white halo, "2X R12" for an equal group | double-click edits; drag moves the label, also away from its line; its place beside the dimension is saved in the project |
| = A tag | on the other members of an equal group, Guided only | hovering it highlights the group's dimension and all its tags, and the other way round |
| Dimensions switch | Guided · Standard, two small buttons in the hint bar after the switch of the marks, while a sketch is open | changes every label at once, and the sketches opened afterwards; saved for this member |
| Context menu on a label | Make parameter…, Use one parameter ▸, Change r_corner…, Change size…, Show uses ▸, Flip to 75°, Flip to 255°, Switch R / Ø, Make reference or Make driving, Remove | Flip, Switch and Change r_corner only where they apply; another entry that cannot be used is greyed and says why; each is one undo step |

</div>

**Entry and exit.**

- entry: D or Dimension; click one or two items, move the mouse to choose the kind, click to place, type the value
- while placing: A after one line measures the angle to the horizontal; L after an arc measures its length; a right-click switches R and Ø
- a distance to a slot goes to its centre line; Ctrl and a click on an edge of the slot, or an edge selected before the tool starts, measures to that edge (⌘ on a Mac)
- first use: Guided when guided mode is on, Standard when it is off
- Esc goes back one step at a time: the value field, what was clicked, the tool; a press elsewhere uses what is typed as Enter does, and a wrong value keeps the field open
- by keyboard: Tab goes from label to label, F2 types, Alt with an arrow key moves the label, the menu key opens its menu, Delete removes the dimension
- a click in S6 opens E3 on the size that is there and adds none, or says "This size is measured, so it can't be typed" when that size is a reference; a click in S7 places a reference, S3, with no value field; neither opens DLG-SKETCH-03, which stays for a typed value the shape cannot take, a rule added later, Make driving and a changed parameter

### SCR-SKETCH-05 Text panel { #scr-sketch-05 }

**Kind:** — · **Use cases:** [UC-SKETCH-07](#uc-sketch-07) · **Status:** draft

**Purpose.** The panel of the Text tool, also used to edit words that were placed earlier. As built (#80) a text keeps a dashed line under it, from its anchor along the letters: dimensions, rules and the angle go to that line. In a narrow window the panel comes over the view.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "pocket arcade — HackCAD", id: "SCR-SKETCH-05", device: .wide)

SketchWindow() tools: {
  SketchTools(active: "Text"); Spacer(); FinishSketch()
} left: {
  TreePanel {
    TreeWidgetItem("Case") { ProcessChip(process: "print") }
    TreeWidgetItem("Main board") { ProcessChip(process: "bought") }
    TreeWidgetItem("Sketch: label").selected()
  }
} viewport: {
  CanvasStage(picture: "SCR-SKETCH-05/canvas.svg") { Label("") }
} hint: {
  Label("")
  Spacer()
  ShowToggle()
} right: {
  Label("Text").bold()
  VStack(alignment: .leading, spacing: 10) {
    FormLayout {
      FormRow("Words:") { LineEdit("POCKET").state(.focused).id("E1"); Callout(1) }
      FormRow("Font:") { ComboBox(items: ["Inter Bold"], currentText: "Inter Bold").bold().id("E2"); Callout(2) }
      FormRow("Height:") { LineEdit("10 mm").id("E3"); Callout(3) }
    }
    HStack(spacing: 6) { Label("Align:"); HStack(spacing: 0) { PushButton("Left"); PushButton("Centre", checked: true); PushButton("Right") }.id("E4"); Callout(4) }
    Spacer()
    HStack(spacing: 8) { Spacer(); Callout(5); HStack(spacing: 8) { PushButton("Cancel"); PushButton("OK", default: true) }.id("E5") }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Case shell"); Step(label: "Openings"); Step(label: "Sketch: label", state: "active"); RollbackBar()
} status: {
  Label("Fully defined")
}
```

**States.**

- state empty: no words → OK is disabled; the canvas shows a blinking insertion mark
- state missing letter: the font lacks a character → its name under the field: "ß isn't in this font; shown in the built-in font"
- state font not installed: an existing text whose font is missing → the outlines stay as saved, with "This computer doesn't have Futura. Pick another font to change the words."

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Words field | "Type your text" | one line of up to 200 characters; the canvas shows the outlines as they are typed |
| Font | the built-in fonts, then the fonts installed on this computer, each shown in itself | remembers the last choice |
| Height field | the height of a capital letter (SCR-PARAM-02) | accepts a parameter |
| Align | Left · Centre · Right | which part of the line sits on the anchor point |
| OK and Cancel | fixed labels, at the bottom of the panel | OK places the text and ends the tool; Cancel leaves the sketch as it was; the list of rules is hidden while the panel is open |

</div>

**Entry and exit.**

- entry: Text, then click in the canvas, where another click moves the new text; or double-click existing text
- Enter is OK, Esc is Cancel
- a click on a finished text picks it: dragging moves it, Delete removes it with its line; it is turned by the angle of its line, which takes dimensions and rules like any other

### SCR-SKETCH-06 Sketches panel { #scr-sketch-06 }

**Kind:** — · **Use cases:** [UC-MODEL-13](model.md#uc-model-13), [UC-SKETCH-08](#uc-sketch-08), [UC-SKETCH-09](#uc-sketch-09) · **Status:** draft

**Purpose.**

A picture list of every sketch in the project, and the starting point for using one again.

With a sketch open, the tab is where another sketch is brought in: with the two buttons under the list, or by dragging its card onto the canvas. The buttons stand under the list, like the ones for a sketch that is not open, because the cards are rows of a list. They are themselves the question that the chooser asks, so choosing one there asks nothing more.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "pocket arcade — HackCAD", id: "SCR-SKETCH-06", device: .wide)

SketchWindow() tools: {
  ModelTools()
} left: {
  HStack(spacing: 6) { Label("Model tree"); Spacer(); Callout(1) }
  TabWidget(selection: "Sketches") {
    Tab("Parts") { Label("") }
    Tab("Sketches") {
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 4) {
          VStack(alignment: .leading, spacing: 4) {
            HStack(spacing: 4) { ComboBox(items: ["Part"], currentText: "Part").frame(width: 76); ComboBox(items: ["Tag"], currentText: "Tag").frame(width: 76) }
            HStack(spacing: 0) { PushButton("Used").frame(width: 78); PushButton("Not used").frame(width: 78) }
          }
          .id("E2")
          Callout(2)
        }
        SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times", selected: true)
        HStack(spacing: 4) { SketchCard(picture: "SCR-SKETCH-06/openings.svg", name: "Case openings", part: "Case", used: "Used 3 times").id("E3"); Callout(3) }
        SketchCard(picture: "SCR-SKETCH-06/board.svg", name: "Board outline", part: "Main board", used: "Used 2 times")
        SketchCard(picture: "SCR-SKETCH-06/holes.svg", name: "Speaker holes", part: "Case", used: "Not used")
        Spacer()
        HStack(spacing: 4) { VStack(spacing: 4) { PushButton("Use here ▸ Copy").frame(width: 130); PushButton("Use here ▸ Linked").frame(width: 130).disabled() }.id("E5"); Callout(5); Spacer() }
      }
    }
  }
  .frame(maxHeight: .infinity).id("E1")
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Printer parts"); ListWidgetItem("Storage") }
} viewport: {
  CanvasStage(picture: "SCR-SKETCH-06/canvas.svg") {
    OtherState(caption: "The selected card with a sketch open", width: 250) {
      SketchCard(picture: "SCR-SKETCH-06/grid.svg", name: "Button grid 2×2", part: "Main board", used: "Used 2 times", selected: true)
      HStack(spacing: 4) { VStack(spacing: 4) { PushButton("Add to this sketch").frame(width: 130); PushButton("Show as reference").frame(width: 130) }.id("E4"); Callout(4); Spacer() }
    }
    .position(x: 150, y: 586)
    HStack(spacing: 4) { Label("Anchor"); ComboBox(items: ["Centre of the outline"], currentText: "Centre of the outline").frame(width: 190); PushButton("Rotate 90°"); PushButton("Mirror"); PushButton("OK", default: true); Callout(6) }.padding(6).background(.surface).border(.separator).id("E6").position(x: 600, y: 650)
  }
} hint: {
  Label("Click or Enter places it · R turns, M mirrors, A next anchor · Esc ends it")
} right: {
  Label("Properties").bold()
  Label("Select something to see its settings").foregroundStyle(.secondary)
  Spacer()
} history: {
  Step(label: "Case shell"); Step(label: "Case openings"); Step(label: "Fillet 1"); RollbackBar()
} status: {
  Label("Nothing selected")
}
```

**States.**

- state empty: no sketches → "No sketches yet · Click a face and press S to draw one"
- state no match: filters hide everything → "No sketch matches" and the button Clear filters
- state would loop: the sketch is built, through any chain, from the step where it would go → Linked is grey for this card, with the hover text "This would make a loop: Sketch 4 is built from Extrude 1 in Plate"; Copy stays
- state linked elsewhere: deleting a sketch that others link to → "3 parts link to this sketch" with the names of the parts and what else is not built without it, and the buttons Unlink all and delete, and Cancel; when the sketch goes with its part or its joint → "3 parts link to a sketch that is deleted with Plate", with the same names and buttons
- state reference refused: the selected sketch is built from the open one, or shows it as a reference already and that has not been moved → Show as reference is grey with the reason, such as "Case openings is built from this sketch"; Add to this sketch stays

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Sketches tab | beside the Model tree tab | shows every sketch in the project |
| Filter row | part, tag, and Used / Not used | filters combine |
| Sketch card | a thumbnail (the sketch seen straight on, drawn at 160 × 110 and shown at half that size), the name, the part and "Used 3 times", "Used once" or "Not used" | a row of a list; a click selects it |
| Choices with a sketch open | Add to this sketch, Show as reference | under the list, for the selected card, while a sketch is open; not for the open sketch itself; hovering one shows in the canvas what it would do; a choice that cannot be made is grey with the reason as its hover text (S5) |
| Choices with no sketch open | Use here ▸ Copy, Use here ▸ Linked | under the list while a card is selected and no sketch is open; both ask for a face in the hint row, then place the sketch as E6 says; Linked keeps following its source (SCR-SKETCH-07) |
| Placement handles | the list Anchor (Centre of the outline, Centre of circle n, Point n, Origin), a Rotate 90° button, a Mirror button, OK | in the hint row while the copy is placed; the ghost follows the pointer by its anchor and snaps to the face's edges, their ends, its centre and its origin; a linked sketch that is placed again keeps its anchor, and the list is hidden |

</div>

**Entry and exit.**

- entry: the Sketches tab; Tags… in a sketch's right-click menu (SCR-MODEL-01.E2) gives it tags, separated by commas, which E2 offers
- double-click the name on a card to rename the sketch in place, as SCR-MODEL-01.I6 says; F2 or Rename in the card's right-click menu (SCR-MODEL-01.E2) does the same
- Enter on the selected card, or Edit sketch in its right-click menu, opens the sketch for editing
- during placement R rotates by 90°, M mirrors, A takes the next anchor, a click or Enter accepts and Esc cancels; the hint row reads "Click or Enter places it · R turns, M mirrors, A next anchor · Esc ends it"
- dragging a card onto the canvas of an open sketch opens DLG-SKETCH-05 at the drop point; the open sketch's own card, and any card while no sketch is open, is not accepted there

### SCR-SKETCH-07 Linked sketch chip and banner { #scr-sketch-07 }

**Kind:** — · **Use cases:** [UC-SKETCH-09](#uc-sketch-09) · **Status:** draft

**Purpose.** The signs that tell a linked sketch from an ordinary one, and the warning before its source is changed.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "camera slider — HackCAD", id: "SCR-SKETCH-07", device: .wide)

SketchWindow() tools: {
  SketchTools(); Spacer(); FinishSketch()
} left: {
  TreePanel {
    TreeWidgetItem("Plate") { ProcessChip(process: "CNC") }
    TreeWidgetItem("Hole pattern").selected()
    TreeWidgetItem("Motor mount") { ProcessChip(process: "print") }
    HStack { LinkChip(); Spacer() }.padding(.leading, 20).padding(.vertical, 2)
    TreeWidgetItem("Idler end") { ProcessChip(process: "print") }
    HStack { LinkChip(); Spacer() }.padding(.leading, 20).padding(.vertical, 2)
    TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
    HStack { LinkChip(); Spacer() }.padding(.leading, 20).padding(.vertical, 2)
  }
} viewport: {
  CanvasStage(picture: "SCR-SKETCH-07/canvas.svg") {
    HStack(spacing: 8) {
      HStack(spacing: 6) { Image(systemName: "link"); Text("Changes affect 3 parts").bold() }.foregroundStyle(.black).padding(.horizontal, 12).padding(.vertical, 6).background(.yellow).border(.orange).cornerRadius(3).id("E3")
      Callout(3)
    }
    .position(x: 380, y: 34)
    HStack(spacing: 6) { LinkChip().id("E1"); Callout(1) }.position(x: 660, y: 180)
    HStack(spacing: 6) {
      VStack(spacing: 0) { MenuRow(text: "Go to its source"); MenuRow(text: "Place again…"); MenuRow(text: "Unlink", on: true) }.frame(width: 150).background(.surface).border(.separator).shadow(radius: 3).id("E2")
      Callout(2)
    }
    .position(x: 654, y: 236)
  }
} hint: {
  Label("")
  Spacer()
  ShowToggle()
} right: {
  RulesPanel(count: 5) {
    Text("Centre hole").bold(); RuleRow(glyph: "Ø", rule: "Diameter is 22"); RuleRow(glyph: "⌖", rule: "Locked to origin")
    Text("Corner holes").bold(); RuleRow(glyph: "=", rule: "Corner holes are equal"); RuleRow(glyph: "↔", rule: "Spacing is 31"); RuleRow(glyph: "↕", rule: "Spacing is 31")
  }
} history: {
  Step(label: "Plate"); Step(label: "Hole pattern", state: "active"); Step(label: "Holes"); LinkChip(); Step(label: "Motor mount"); RollbackBar()
} status: {
  Label("Fully defined")
}
```

**States.**

- state in step: → the instance draws in the part's normal sketch style with a small chain icon and no handles
- state source broken: the source cannot be solved → the instance keeps its last shape; the chip and the chains turn red, with the reason after the words

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Chain chip | "Linked · Hole pattern in Plate" | beside the drawing of the selected instance in the view; in the tree and in the history a small chain on its row and its step, with the same words on hover; a click goes to the source |
| Unlink | Unlink, Go to its source, Place again… | on the right-click menu of the instance in the tree, in the history and in the view; Unlink turns the instance into a normal copy, Place again… moves, turns or mirrors it |
| Source banner | "Changes affect 3 parts" with the part names on hover | above the canvas while a linked-to sketch is being edited |

</div>

**Entry and exit.**

- double-clicking an instance opens the source, not the instance

### SCR-SKETCH-08 Interface sketch panel { #scr-sketch-08 }

**Kind:** — · **Use cases:** [UC-SKETCH-09](#uc-sketch-09) · **Status:** draft

**Purpose.** One panel for both sides of a join: which part gains the shape, which one loses it, and how much room is left between them.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/sketch"
@Screen(title: "flying toaster — HackCAD", id: "SCR-SKETCH-08", device: .wide)

SketchWindow() tools: {
  SketchTools(); Spacer(); FinishSketch()
} left: {
  TreePanel {
    TreeWidgetItem("Front half") { ProcessChip(process: "print") }
    TreeWidgetItem("Back half") { ProcessChip(process: "print") }
    TreeWidgetItem("Wings × 2") { ProcessChip(process: "print") }
    TreeWidgetItem("Sketch: body join").selected()
  }
} viewport: {
  CanvasStage(picture: "SCR-SKETCH-08/canvas.svg") {
    OtherState(caption: "How it opens: right-click the selected joint", width: 270) {
      HStack(spacing: 6) {
        VStack(spacing: 0) { MenuRow(text: "Interface sketch", on: true) }.frame(width: 190).background(.surface).border(.separator).id("E1")
        Callout(1)
      }
    }
    .position(x: 156, y: 620)
  }
} hint: {
  Label("Draw the shape of the join")
  Spacer()
  ShowToggle()
} right: {
  Label("Interface sketch").bold()
  VStack(alignment: .leading, spacing: 10) {
    HStack(spacing: 6) { Label("Adds it:").frame(width: 56); ComboBox(items: ["Front half", "Back half"], currentText: "Front half").frame(maxWidth: .infinity).id("E2"); Callout(2) }
    HStack(spacing: 6) { Label("Cuts it:").frame(width: 56); HStack(spacing: 6) { Label("Back half"); Spacer(); PushButton("⇅") }.frame(maxWidth: .infinity).id("E3"); Callout(3) }
    Divider()
    HStack(alignment: .top, spacing: 6) {
      VStack(alignment: .leading, spacing: 6) {
        HStack(spacing: 6) { Label("Fit:").frame(width: 56); ComboBox(items: ["Clearance", "Running", "Slip", "Press"], currentText: "Slip").frame(maxWidth: .infinity) }
        HStack(spacing: 6) { Label("Per side:").frame(width: 56); LineEdit("0.25 mm").frame(maxWidth: .infinity) }
        Image("SCR-SKETCH-08/gap.svg").resizable().frame(width: 222, height: 108)
      }
      .id("E4")
      Callout(4)
    }
    HStack(spacing: 6) { Label("Depth:").frame(width: 56); LineEdit("4 mm").frame(maxWidth: .infinity).id("E5"); Callout(5) }
    Spacer()
    HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Body"); Step(label: "Split"); Step(label: "Sketch: body join", state: "active"); RollbackBar()
} status: {
  Label("Fully defined")
}
```

**States.**

- state no shape: nothing closed is drawn → OK is disabled; "Draw the shape of the join"
- state does not fit: a side cannot be built, or the cut would break through the part → red ghost with the reason, such as "The cut goes through Lid, which is only 2 mm thick."; OK is disabled

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Interface sketch command | on a selected joint's right-click menu in the list of joints | opens a sketch on the face of the still part where the parts meet; for a joint that has one, opens that again |
| Adds it | the part that gets the shape added | a dropdown of the joint's two parts |
| Cuts it | the other part | a text that follows E2; a swap arrow beside it exchanges the two |
| Fit | Clearance, Running, Slip or Press | under it the field Per side with the number of the fit, which can be typed over, the profile that the number comes from, and a magnified section that shows the gap |
| Depth | how far the shape stands out of one part and into the other (SCR-PARAM-02) | one value for both |

</div>

**Entry and exit.**

- entry: right-click a joint ▸ Interface sketch; editing the step in the history of either part opens the same panel
- the panel stays open beside the sketch; Finish sketch applies both sides together as one undo step, as OK does; Cancel takes a new sketch back; leaving for another tab closes the panel and keeps the sketch

## UX requirements

### UXR-SKETCH-001 Sketch states never rely on colour { #uxr-sketch-001 }

Sketch colours tell a member what can move and what is wrong. Printed pages and colour-blind members need the same information from shapes and marks.

| | Statement |
|---|---|
| C1 | Every colour state in a sketch MUST carry a second cue: free has open handles, defined has solid handles, conflict has a warning triangle, projected has dashes and a link mark, and a reference overlay has dashes and a REF label. |
| C2 | Violet MUST be used in sketches only for reference overlays; parameter values are purple text, never a line. |
| C3 | Sketch lines MUST keep a contrast of at least 3:1 against the canvas, and labels at least 4.5:1, in the light, dark and high-contrast themes. |
| V1 | A greyscale capture of a sketch holding all five states lets a reader name each one. |

### UXR-SKETCH-002 Keys inside sketch mode { #uxr-sketch-002 }

The reference guide and the UX design give some letters different meanings. Inside a sketch the reference guide wins; outside it the UX design's keyboard map applies.

| | Statement |
|---|---|
| C1 | In sketch mode a plain letter MUST start a drawing tool and Shift with a letter MUST apply a constraint. |
| C2 | Sketch keys MUST take precedence over the workspace keys they share, such as C (Circle, not Chamfer), O (Offset, not orthographic) and R (Rectangle, not Revolve), only while a sketch is open. |
| C3 | Letter keys MUST do nothing to the sketch while a value field is being typed in. |
| C4 | Every tool and constraint MUST show its key in its tooltip and in the command search. |
| V1 | With a sketch open, C starts Circle; with a value field focused, C types a letter; after Finish sketch, C starts Chamfer. |

### UXR-SKETCH-003 Nothing in a sketch changes silently { #uxr-sketch-003 }

The 4 seconds are assumed; the sources say only "a brief note".

| | Statement |
|---|---|
| C1 | A rule added, dropped or refused by HackCAD MUST be shown: a glyph when added, a note in the hint bar when dropped, a card when it clashes. |
| C2 | A note in the hint bar MUST stay for at least 4 seconds or until the next action, whichever is later. |
| C3 | A sketch MUST NOT change while a question about it is open. |
| V1 | Adding a redundant horizontal rule shows the note "Line 1 is horizontal already, so this rule wasn't added" and leaves the rule count unchanged. |

### UXR-SKETCH-004 Plain names for sketch items and rules { #uxr-sketch-004 }

The words are the feature here: SRC-18 says members give up because they cannot see which rules exist.

| | Statement |
|---|---|
| C1 | Text about a sketch MUST name items as a person sees them ("Top edge", "Left circle", "Corners A"), never by an internal number. |
| C2 | Constraint names MUST be those of the reference guide: Coincident, Horizontal, Vertical, Parallel, Perpendicular, Tangent, Equal, Symmetric, Midpoint, Concentric, Collinear, On curve, Lock, Construction. |
| C3 | Text MUST say "rule" or "size" to a member, and MUST NOT say "over-constrained", "degrees of freedom" or "solver". |
| V1 | A search of the sketch strings finds none of the three banned terms, and every rule row is a sentence. |

### UXR-SKETCH-005 Linked values light up together { #uxr-sketch-005 }

The 100 ms are assumed.

As built (#25): the highlight is shared with the list of rules, so hovering a row lights the group as well; in a test it appears within a few milliseconds.

| | Statement |
|---|---|
| C1 | Hovering an = A tag, its group's dimension, its map button or its list row MUST highlight the dimension and every tag of that group. |
| C2 | The highlight MUST appear within 100 ms and end when the pointer leaves. |
| V1 | Hovering any = A tag on a rectangle with r_side = R8 lights the R8 dimension and all three tags. |
