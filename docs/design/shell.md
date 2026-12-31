# Start screen, application shell, tabs, toolbar, search

## Use cases

### UC-SHELL-01 Start a project for my craft { #uc-shell-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | member | — | [SCR-SHELL-01](#scr-shell-01), [SCR-SHELL-02](#scr-shell-02) | [FL-SHELL-02](#fl-shell-02) |

**Serves.** [F-TYPE-1](../definition/features/type.md#f-type-1-project-type-at-creation-switchable-show-all-tools), [F-APP-1](../definition/features/app.md#f-app-1-projects-and-hackcad-documents) · **Satisfies.** F-TYPE-1.AC1, F-TYPE-1.AC2, F-TYPE-1.AC5, F-APP-1.AC6

**Goal.** Open an empty project with the right units, tools and shelves, or return to recent work.

**Preconditions.**

1. HackCAD is running with no project open.

**Trigger.** The member starts HackCAD or closes a project.

**Main success scenario.**

1. On SCR-SHELL-01 the member clicks a type card, such as "3D print".
2. Under "Add tool sets" the member turns on what else the project needs, such as "+ Motion" and "+ Electronics".
3. The member types the project name and leaves or changes the units.
4. The member clicks "Create"; SCR-SHELL-02 opens on the Model workspace.

**Alternatives and exceptions.**

- **1a** the member clicks a recent project → it opens as it was saved
- **1b** the member clicks a template → the project opens with that model, in the chosen units
- **1c** the recent file is missing → "Locate…" finds it or "Remove from list" drops it
- **3a** the name has a character files cannot use → the field says which, and Create waits

**Postconditions and record.** An unsaved project of that type is open. The toolbar and library show the type's tools and shelves, plus those of the added sets.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-02 Get work back after a crash { #uc-shell-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-01](#scr-shell-01), [DLG-SHELL-02](#dlg-shell-02), [SCR-SHELL-02](#scr-shell-02) | [FL-SHELL-02](#fl-shell-02) |

**Serves.** [F-APP-2](../definition/features/app.md#f-app-2-undo-autosave-and-crash-recovery) · **Satisfies.** F-APP-2.AC2, F-APP-2.AC3

**Goal.** Carry on from the last finished change.

**Preconditions.**

1. The app or computer stopped while a project was open.

**Trigger.** The member starts HackCAD again.

**Main success scenario.**

1. DLG-SHELL-02 names the project, the time of the last change and the number of unsaved changes.
2. The member clicks "Restore"; the changes are replayed.
3. SCR-SHELL-02 opens with the recovered project, and the status bar says "Unsaved changes".

**Alternatives and exceptions.**

- **2a** the member chooses "Open last saved version" → the file opens as saved and the recovery data is deleted
- **2b** one change cannot be replayed → the project opens at the point before it, with a message
- **2c** the member clicks "Decide later" → the same question is asked at the next start
- T1 — a project file is damaged and work saved automatically is there → Open last autosave opens that work, and the damaged file stays as it is (SCR-SHELL-01.S5).

**Postconditions and record.** The recovered project is open, can be saved, and can be undone back through the replayed changes.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-03 Find a tool, switch workspace or change the type { #uc-shell-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-03](#scr-shell-03), [SCR-SHELL-04](#scr-shell-04), [SCR-SHELL-05](#scr-shell-05), [DLG-SHELL-01](#dlg-shell-01) | [FL-SHELL-03](#fl-shell-03) |

**Serves.** [F-TYPE-3](../definition/features/type.md#f-type-3-workspace-tabs-and-tool-sets), [F-TYPE-1](../definition/features/type.md#f-type-1-project-type-at-creation-switchable-show-all-tools) · **Satisfies.** F-TYPE-3.AC1, F-TYPE-3.AC2, F-TYPE-3.AC3, F-TYPE-3.AC5, F-TYPE-1.AC3, F-TYPE-1.AC4

**Goal.** Reach the right tools without losing the place in the work.

**Preconditions.**

1. A project is open.

**Trigger.** The tool the member wants is not on the toolbar.

**Main success scenario.**

1. The member looks at the switcher in SCR-SHELL-05 and clicks "Electronics"; the tools and shelves change. The common modelling tools stay first in every workspace of the Model set, the type's own after them.
2. For a tool in another workspace, the member clicks its tab or presses Ctrl/Cmd+1 to 5; the selection stays.
3. For a tool by name, the member presses Ctrl/Cmd+K, types "gear" in SCR-SHELL-03 and presses Enter.
4. If the project has changed character, the member opens DLG-SHELL-01 from the type chip and changes the type or the sets.

**Alternatives and exceptions.**

- **3a** the tool needs a selection → the hint bar asks for it
- **3b** nothing matches → "Browse all tools" lists every tool by craft
- **4a** a set in use is turned off → its tools are hidden and what was made with them stays

**Postconditions and record.** The wanted tool is active and nothing in the model has changed.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-04 Look around and inside a model { #uc-shell-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-06](#scr-shell-06), [SCR-SHELL-07](#scr-shell-07) | [FL-SHELL-04](#fl-shell-04) |

**Serves.** [F-VIEW-1](../definition/features/view.md#f-view-1-3d-viewport-view-cube-standard-views), [F-VIEW-2](../definition/features/view.md#f-view-2-display-modes), [F-VIEW-3](../definition/features/view.md#f-view-3-section-view) · **Satisfies.** F-VIEW-1.AC1, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC7, F-VIEW-1.AC16, F-VIEW-2.AC1, F-VIEW-3.AC2

**Goal.** See and select the right place, outside, underneath or inside.

**Preconditions.**

1. A project with at least one body is open.

**Trigger.** The member needs a face, an edge or a measurement that is not in view.

**Main success scenario.**

1. The member drags to orbit, or clicks a face of the view cube in SCR-SHELL-06.
2. For the underside, the member clicks "Bottom"; the label, marker and ghosts appear.
3. For a hidden part, the member chooses "X-ray" in the display menu.
4. For a wall or gap, the member chooses View ▸ Section and drags the plane in SCR-SHELL-07.
5. The member points at the wanted face until it lights up, and clicks it.

**Alternatives and exceptions.**

- **4a** the plane misses the model → the panel says so and the model stays whole
- **4b** the picked face is curved → the panel asks for a flat one
- **1a** the part has features on many sides → the member shows the axis widget with the switch under the cube, drags it to turn the part over or tilt it, and clicks an axis ball to go back to an upright view (SCR-SHELL-06.I10, SCR-SHELL-06.I11)
- **1b** no middle button, such as on a trackpad → the member drags to orbit and drags with Option (Alt) to pan, moves two fingers sideways to pan and up or down to zoom, scrolls with Option (Alt) to orbit, or turns on "Orbit" or "Pan" and drags (SCR-SHELL-06.I8, SCR-SHELL-06.I9, SCR-SHELL-06.I13, SCR-SHELL-06.I16)
- **5a** the grid on the ground plane is in the way → View ▸ Show grid turns it off (SCR-SHELL-06.E13, SCR-SHELL-06.I15); its step in the project's units shows in the status bar (SCR-SHELL-04.E2).

**Postconditions and record.** The wanted geometry is selected or has been inspected; the model and its history are unchanged.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-05 Keep the working part visible in an assembly { #uc-shell-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-08](#scr-shell-08) | [FL-SHELL-05](#fl-shell-05) |

**Serves.** [F-VIEW-4](../definition/features/view.md#f-view-4-see-through-occluders), [F-VIEW-5](../definition/features/view.md#f-view-5-status-block) · **Satisfies.** F-VIEW-4.AC1, F-VIEW-4.AC2, F-VIEW-5.AC1, F-VIEW-5.AC2

**Goal.** See a part behind others, and know why the view looks the way it does.

**Preconditions.**

1. An assembly or a sketch with references is open.

**Trigger.** The member selects a part that other parts hide.

**Main success scenario.**

1. In SCR-SHELL-02 the member selects the lift panel; the parts in front of it fade and keep dashed edges.
2. The member drags the panel, and its mechanism stays visible.
3. The member clicks the pill in SCR-SHELL-08; it lists references, free parts and "Parts in front are see-through: 1" with the names of these parts.
4. With a sketch open that shows a reference, the member hides it with its eye button.
5. The member clicks empty space; the selection clears and every part is solid again.

**Alternatives and exceptions.**

- **3a** there is nothing to report → there is no pill

**Postconditions and record.** The part was visible throughout; no part was hidden by hand.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-06 Learn the toolbar from its pictures { #uc-shell-06 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-05](#scr-shell-05) | [FL-SHELL-06](#fl-shell-06) |

**Serves.** [F-TYPE-5](../definition/features/type.md#f-type-5-picture-toolbar) · **Satisfies.** F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3, F-TYPE-5.AC4

**Goal.** Choose the right tool from its picture, and later take the space back.

**Preconditions.**

1. Guided mode is on and pictures are showing.

**Trigger.** The member knows the shape they want but not the tool's name.

**Main success scenario.**

1. The member reads the cards in SCR-SHELL-05 and clicks the one whose "after" picture matches.
2. After each tool on the bar has been used 20 times, the strip offers to hide the pictures.
3. The member clicks "Hide pictures"; the toolbar becomes compact.
4. Later the member pauses on a button for half a second and sees the same picture.

**Alternatives and exceptions.**

- **2a** the member clicks "Keep them" → the pictures stay and the offer is not made again
- **2b** the member clicks "Hide tool pictures" at the end of the toolbar before any offer → the toolbar is compact from then on

**Postconditions and record.** The choice is stored for the member and used on every computer that shares their profile folder.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-07 Preview a finish { #uc-shell-07 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-09](#scr-shell-09), [SCR-SHELL-06](#scr-shell-06) | [FL-SHELL-07](#fl-shell-07) |

**Serves.** [F-VIEW-6](../definition/features/view.md#f-view-6-appearance-materials) · **Satisfies.** F-VIEW-6.AC1, F-VIEW-6.AC2, F-VIEW-6.AC3

**Goal.** Judge materials before buying or printing.

**Preconditions.**

1. The model has the bodies to compare.

**Trigger.** The member wants to see how the piece will look.

**Main success scenario.**

1. The member selects the top and aprons and clicks "Appearance".
2. In SCR-SHELL-09 the member clicks "Walnut", then selects the legs and clicks "Maple".
3. The member clicks a board and drags its grain arrow to run lengthwise.
4. The member turns on View ▸ "Realistic".
5. For a print, the member chooses "Show print colours" in SCR-SHELL-06, then "Show materials" to return.

**Alternatives and exceptions.**

- **1a** nothing is selected → the panel asks for a body

**Postconditions and record.** The looks are stored with the bodies; sizes and exports are unchanged.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-08 Set HackCAD up for the way I work { #uc-shell-08 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-SHELL-03](#dlg-shell-03), [SCR-SHELL-02](#scr-shell-02) | [FL-SHELL-08](#fl-shell-08) |

**Serves.** [F-APP-5](../definition/features/app.md#f-app-5-installers-offline-use-accessibility-localisation), [F-TYPE-4](../definition/features/type.md#f-type-4-guided-mode) · **Satisfies.** F-APP-5.AC4, F-APP-5.AC5, F-TYPE-4.AC3

**Goal.** Make the app readable and usable for this member only.

**Preconditions.**

1. HackCAD is open, perhaps on a shared computer.

**Trigger.** Text is too small, the guidance is not wanted, or a mouse is not used.

**Main success scenario.**

1. The member presses Ctrl/Cmd+K, types "scale" and presses Enter; DLG-SHELL-03 opens at "Interface scale".
2. The member chooses 200 %, then "High contrast"; the app changes at once.
3. The member turns guided mode off, here or with G.
4. In SCR-SHELL-02 the member moves between regions and runs tools from the keyboard.

**Alternatives and exceptions.**

- **3a** the profile folder cannot be reached → the change is kept on this computer until it can be

**Postconditions and record.** The settings are stored in the member's profile folder; other members' settings are unchanged.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-09 Undo an experiment { #uc-shell-09 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-04](#scr-shell-04) | [FL-SHELL-01](#fl-shell-01) |

**Serves.** [F-APP-2](../definition/features/app.md#f-app-2-undo-autosave-and-crash-recovery) · **Satisfies.** F-APP-2.AC1

**Goal.** Try an idea and return to how things were.

**Preconditions.**

1. The project has several changes, some made in a sketch and some on the model.

**Trigger.** The member does not like the result.

**Main success scenario.**

1. The member presses Ctrl/Cmd+Z; the last change is undone in SCR-SHELL-02, and the Edit menu names the next one ("Undo Fillet 2").
2. The member keeps pressing until the model is right, including back into sketch changes.
3. The member presses Shift+Ctrl/Cmd+Z to bring a change back.

**Alternatives and exceptions.**

- **3a** the member made a new change after undoing → there is nothing to redo and the command is grey

**Postconditions and record.** The project is at the chosen state, and the status bar shows whether it differs from the saved file.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-10 Save a project and open it elsewhere { #uc-shell-10 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-04](#scr-shell-04), [SCR-SHELL-01](#scr-shell-01) | [FL-SHELL-02](#fl-shell-02) |

**Serves.** [F-APP-1](../definition/features/app.md#f-app-1-projects-and-hackcad-documents) · **Satisfies.** F-APP-1.AC1, F-APP-1.AC2, F-APP-1.AC3, F-APP-1.AC5

**Goal.** Carry on with the same project on another computer.

**Preconditions.**

1. A project is open.

**Trigger.** The member is leaving this computer.

**Main success scenario.**

1. The member presses Ctrl/Cmd+S in SCR-SHELL-02; the first time, the system dialog suggests the project name.
2. SCR-SHELL-04 says "Saved".
3. On the other computer the member clicks "Open…" on SCR-SHELL-01 and picks the file.
4. The member changes the units in SCR-SHELL-04 to the ones they prefer there; no size changes.

**Alternatives and exceptions.**

- **1a** the disk is full or the file is locked → "Can't save: ‹reason›" with "Save as…"; the file on disk is untouched
- **3a** the file is older → it opens, and the first save upgrades it after keeping a copy of the original
- **3b** the file is newer → a notice says so, and unknown data is kept

**Postconditions and record.** The project is open with the same history, sizes and library parts.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-SHELL-11 Measure something in the model { #uc-shell-11 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-10](#scr-shell-10) | [FL-SHELL-09](#fl-shell-09) |

**Serves.** [F-VIEW-7](../definition/features/view.md#f-view-7-measure) · **Satisfies.** F-VIEW-7.AC1, F-VIEW-7.AC3, F-VIEW-7.AC4

**Goal.** Read a size from the model without changing it.

**Preconditions.**

1. A project with a visible body or sketch is open.

**Trigger.** The member wants to know a size, an angle or a gap.

**Main success scenario.**

1. The member starts Measure from the toolbar, View ▸ Measure, command search or Shift+M; SCR-SHELL-10 opens.
2. The member clicks a point, edge or face; its own size appears at once.
3. The member clicks a second thing; the distance or angle between the two appears in the viewport and the panel.
4. The member copies the value, or clicks something else to start the next measurement.
5. The member presses Esc to finish.

**Alternatives and exceptions.**

- **2a** the wanted face is hidden → the member orbits or turns on a section or X-ray; the measurement stays on.
- **3a** the two picks touch or overlap → the panel says "Touching" or "Overlapping", with distance 0.

**Postconditions and record.** The member has read the value; the project is unchanged.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-SHELL-01 Every tool: select, preview, commit { #fl-shell-01 }

Use case [UC-SHELL-09](#uc-shell-09) · screens [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-04](#scr-shell-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Nothing selected"])
  N2["Click geometry or choose a tool"]
  N3{"Does the tool have what it needs?"}
  N4["Hint bar asks for the pick"]
  N5["Dashed preview follows every drag and keystroke"]
  N6{"Is the input valid?"}
  N7["Preview turns red with a one-line reason"]
  N8{"Commit or cancel?"}
  N9["Change joins the history and stays selected"]
  N10["Tool ends; a second Esc clears the selection"]
  N11{"Keep it?"}
  N12["Ctrl/Cmd+Z returns to the state before"]
  N13(["Ready for the next tool"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N5
  N3 -- "no" --> N4
  N4 --> N3
  N5 --> N6
  N6 -- "yes" --> N8
  N6 -- "no" --> N7
  N7 --> N5
  N8 -- "Enter or OK" --> N9
  N8 -- "Esc" --> N10
  N9 --> N11
  N10 --> N1
  N11 -- "yes" --> N13
  N11 -- "undo" --> N12
  N12 --> N1
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The one cycle that every tool follows, from push-pull to a CAM pocket. Clicking empty space never commits.

### FL-SHELL-02 Open or start a project { #fl-shell-02 }

Use case [UC-SHELL-01](#uc-shell-01), [UC-SHELL-02](#uc-shell-02), [UC-SHELL-10](#uc-shell-10) · screens [SCR-SHELL-01](#scr-shell-01), [SCR-SHELL-02](#scr-shell-02), [DLG-SHELL-02](#dlg-shell-02), [SCR-SHELL-04](#scr-shell-04)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Start HackCAD"])
  N2{"Did the last session crash?"}
  N3{"Restore the work?"}
  N4["Replay the recorded changes"]
  N5["Open the saved file"]
  N6{"New or existing?"}
  N7["Choose type, tool sets, name and units"]
  N8{"Can the file be read?"}
  N9["Say why; offer the last autosave"]
  N10{"Which version wrote it?"}
  N11["Upgrade it in memory"]
  N12["Say it is newer; keep unknown data"]
  N13(["Project open"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N6
  N3 -- "Restore" --> N4
  N3 -- "Last saved version" --> N5
  N4 --> N13
  N5 --> N13
  N6 -- "new" --> N7
  N6 -- "existing" --> N8
  N7 --> N13
  N8 -- "yes" --> N10
  N8 -- "no" --> N9
  N9 --> N6
  N10 -- "same" --> N13
  N10 -- "older" --> N11
  N10 -- "newer" --> N12
  N11 --> N13
  N12 --> N13
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** "Decide later" in the restore dialog also leads to the start screen; the recovery data is kept for the next start.

### FL-SHELL-03 Reach a tool that is not showing { #fl-shell-03 }

Use case [UC-SHELL-03](#uc-shell-03) · screens [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-03](#scr-shell-03), [SCR-SHELL-04](#scr-shell-04), [SCR-SHELL-05](#scr-shell-05), [DLG-SHELL-01](#dlg-shell-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Wanted tool is not on the toolbar"])
  N2{"Is the tool's name known?"}
  N3["Ctrl/Cmd+K, type the name"]
  N4{"Does it need a selection?"}
  N5{"Is its tool set on?"}
  N6["Choose the set in the switcher"]
  N7["Turn the set on, or Show all tools"]
  N8["Hint bar asks for the pick"]
  N9(["Tool active"]):::done
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N5
  N3 --> N4
  N4 -- "yes" --> N8
  N4 -- "no" --> N9
  N5 -- "yes" --> N6
  N5 -- "no" --> N7
  N6 --> N9
  N7 --> N6
  N8 --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** A tool that belongs to another workspace opens that workspace when it is chosen in command search.

### FL-SHELL-04 Choose a way to look { #fl-shell-04 }

Use case [UC-SHELL-04](#uc-shell-04) · screens [SCR-SHELL-06](#scr-shell-06), [SCR-SHELL-07](#scr-shell-07)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Something is not in view"])
  N2{"Where is it?"}
  N3["Orbit, view cube or keys 1 to 7"]
  N4["Display mode X-ray"]
  N5["View ▸ Section, pick a plane"]
  N6{"Does the plane cut the model?"}
  N7["Drag the plane to the right depth"]
  N8(["In view and selectable"]):::done
  N1 --> N2
  N2 -- "another side" --> N3
  N2 -- "inside, whole part" --> N4
  N2 -- "inside, at one depth" --> N5
  N3 --> N8
  N4 --> N8
  N5 --> N6
  N6 -- "yes" --> N7
  N6 -- "no" --> N5
  N7 --> N8
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The ways can be combined: a section also works in x-ray.

### FL-SHELL-05 See-through and the status block { #fl-shell-05 }

Use case [UC-SHELL-05](#uc-shell-05) · screens [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-08](#scr-shell-08)

**Flow chart.**

```mermaid
flowchart TD
  N1(["A part is selected or moving"])
  N2{"Are other parts in front of it?"}
  N3["Fade them; keep dashed edges"]
  N4{"References, free or faded parts to report?"}
  N5["Show the pill with counts"]
  N6{"Pill clicked or B pressed?"}
  N7(["View continues"]):::done
  N8["List references, free parts and see-through state"]
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N4
  N3 --> N4
  N4 -- "yes" --> N5
  N4 -- "no" --> N7
  N5 --> N6
  N6 -- "yes" --> N8
  N6 -- "no" --> N7
  N8 --> N7
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Both checks are repeated whenever the camera, the selection or the model changes.

### FL-SHELL-06 Pictures or compact { #fl-shell-06 }

Use case [UC-SHELL-06](#uc-shell-06) · screens [SCR-SHELL-05](#scr-shell-05)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Toolbar appears"])
  N2{"Has the member chosen before?"}
  N3(["Use the member's choice"]):::done
  N4{"Is guided mode on?"}
  N5["Show picture cards"]
  N6{"Every tool on the bar used 20 times, offer not made yet?"}
  N7{"Hide the pictures?"}
  N8["Store the choice"]
  N9(["Compact buttons with hover pictures"]):::done
  N10(["Pictures stay"]):::done
  N11["Store that the offer was made"]
  N1 --> N2
  N2 -- "yes" --> N3
  N2 -- "no" --> N4
  N4 -- "yes" --> N5
  N4 -- "no" --> N9
  N5 --> N6
  N6 -- "yes" --> N7
  N6 -- "no" --> N10
  N7 -- "Hide pictures" --> N8
  N7 -- "Keep them" --> N11
  N8 --> N9
  N11 --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The offer is made once per member, not once per toolbar.

### FL-SHELL-07 Choose a look { #fl-shell-07 }

Use case [UC-SHELL-07](#uc-shell-07) · screens [SCR-SHELL-09](#scr-shell-09), [SCR-SHELL-06](#scr-shell-06)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Open Appearance"])
  N2{"Is a body selected?"}
  N3["Panel asks for a body"]
  N4["Click a swatch"]
  N5{"Is it wood?"}
  N6["Turn the grain arrow"]
  N7{"Print colours or materials?"}
  N8(["Realistic preview"]):::done
  N9(["Filament colours"]):::done
  N1 --> N2
  N2 -- "yes" --> N4
  N2 -- "no" --> N3
  N3 --> N2
  N4 --> N5
  N5 -- "yes" --> N6
  N5 -- "no" --> N7
  N6 --> N7
  N7 -- "materials" --> N8
  N7 -- "print colours" --> N9
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Glowing and translucent looks follow the same path as metals.

### FL-SHELL-08 Change a personal setting { #fl-shell-08 }

Use case [UC-SHELL-08](#uc-shell-08) · screens [DLG-SHELL-03](#dlg-shell-03), [SCR-SHELL-02](#scr-shell-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Something does not suit me"])
  N2["Find the setting"]
  N3["Change it; it applies at once"]
  N4{"Can the profile folder be reached?"}
  N5(["Stored for the member everywhere"]):::done
  N6["Store on this computer and copy when it is back"]
  N1 --> N2
  N2 --> N3
  N3 --> N4
  N4 -- "yes" --> N5
  N4 -- "no" --> N6
  N6 --> N5
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Settings on the "Files" page belong to the computer instead and are stored there.

### FL-SHELL-09 Measure something in the model { #fl-shell-09 }

Use case [UC-SHELL-11](#uc-shell-11) · screens [SCR-SHELL-02](#scr-shell-02), [SCR-SHELL-10](#scr-shell-10)

**Flow chart.**

```mermaid
flowchart TD
  N1(["The member wants to know a size, an angle or a gap"])
  N2["The member starts Measure from the toolbar, View ▸ Measure, command search or…"]
  N3["The member clicks a point, edge or face; its own size appears at once"]
  N4{"the wanted face is hidden?"}
  N5["The member clicks a second thing; the distance or angle between the two…"]
  N6{"the two picks touch or overlap?"}
  N7["The member copies the value, or clicks something else to start the next…"]
  N8["The member presses Esc to finish"]
  N9(["The member has read the value; the project is unchanged"]):::done
  N10(["the member orbits or turns on a section or X-ray; the measurement stays on"]):::done
  N11(["the panel says 'Touching' or 'Overlapping', with distance 0"]):::done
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

## Screens

### DLG-SHELL-01 Project type and tool sets { #dlg-shell-01 }

**Kind:** — · **Use cases:** [UC-SHELL-03](#uc-shell-03) · **Status:** draft

**Purpose.** Changes the starting choices of a project later. The line in E3 answers the worry that a change of type could damage the model.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "Project type and tool sets", id: "DLG-SHELL-01", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(alignment: .leading, spacing: 12) {
  HStack(spacing: 8) { Text("Project type").font(.headline); Callout(1) }
  HStack(spacing: 10) {
    SmallType(picture: "shared/type-wood.svg", name: "Woodworking")
    SmallType(picture: "shared/type-print.svg", name: "3D print", selected: true)
    SmallType(picture: "shared/type-elec.svg", name: "Electronics")
    SmallType(picture: "shared/type-metal.svg", name: "Machining")
  }
  .id("E1").ref("F-TYPE-1.AC3")
  HStack(spacing: 8) { Text("Tool sets").font(.headline); Callout(2) }
  VStack(spacing: 0) {
    SetRow(name: "3D print", adds: "printers, plates, print checks", on: true, locked: "Part of 3D print")
    Separator()
    SetRow(name: "Motion", adds: "linkages, drives, motion studies", on: true)
    Separator()
    SetRow(name: "Electronics", adds: "modules, wiring, enclosures", on: true)
    Separator()
    SetRow(name: "CNC toolpaths", adds: "the CAM tools, tool library, machine profiles")
    Separator()
    SetRow(name: "Casting", adds: "patterns, shrink, draft and core checks")
  }
  .frame(width: 734).background(.surface).border(.separator).id("E2").ref("F-TYPE-1.AC5")
  HStack(spacing: 8) {
    Text("Your model and units stay as they are").id("E3"); Callout(3)
    Spacer()
    Callout(4); HStack(spacing: 8) { PushButton("Cancel"); PushButton("Apply", default: true) }.id("E4")
  }
}
.padding(16).frame(width: 766)
```

**States.**

- state set turned off: a tool set that the project has is turned off, whether or not anything was made with it → "Its tools will be hidden; what you made with them stays"
- state type needs no set: a set the type includes is on and cannot be turned off → its switch is locked with "Part of ‹type›"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| "Project type" cards | the type profiles | the current type is selected |
| "Tool sets" switches | the project | one per set with a line on what it adds, such as "Motion: linkages, drives, motion studies" |
| Line "Your model and units stay as they are" | — | always shown |
| "Apply" and "Cancel" buttons | — | — |

</div>

**Entry and exit.**

- entry: Project ▸ Tool sets, Project ▸ Project type, or "Tool sets…" on the type chip
- "Apply" changes the toolbar, shelves and tabs at once; it can be undone

### DLG-SHELL-02 Restore your work { #dlg-shell-02 }

**Kind:** — · **Use cases:** [UC-SHELL-02](#uc-shell-02) · **Status:** draft

**Purpose.** Shown once after a crash. Restore is the primary choice because losing work is the worse mistake. Deciding later loses nothing. One window holds one project, so after one is opened the others are asked about at the next start. The picture of the model in the mockup is missing in the app until projects have thumbnails.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "Restore your work", id: "DLG-SHELL-02", device: .fit, chrome: "windows", window: "dialog")

VBoxLayout(spacing: 14) {
  HStack(alignment: .top, spacing: 14) {
    Image("shared/part-shelf.svg").resizable().frame(width: 84, height: 54)
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { Text("HackCAD closed unexpectedly. Your work on bookshelf was kept").bold().id("E1").ref("F-APP-2.AC2"); Callout(1) }
      HStack(spacing: 8) { Text("Last change 14:32 · 7 changes since you last saved").foregroundStyle(.secondary).id("E2"); Callout(2) }
    }
  }
  HStack(spacing: 8) {
    Link("Decide later", destination: "#").id("E5"); Callout(5)
    Spacer()
    PushButton("Open last saved version").id("E4"); Callout(4)
    PushButton("Restore", default: true).state(.focused).id("E3").ref("F-APP-2.AC3"); Callout(3)
  }
}
.padding(16).frame(width: 580)
```

**States.**

- state never saved: the project has no file → E4 reads "Discard" and asks "Discard work on ‹name›? This can't be undone"
- state partly recovered: a change could not be replayed → "Restored up to ‹time›. The last ‹n› changes couldn't be replayed"
- state restoring: → nothing is shown: 10,000 changes take well under a second
- state cannot restore: neither the saved file nor a recovery copy is there → "‹name› can't be restored. ‹reason›" with "Close"; the recovery data is kept

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Text "HackCAD closed unexpectedly. Your work on ‹name› was kept" | the recovery data | one project at a time, the last one changed first; "untitled" when it has no name |
| Details "Last change ‹time› · ‹n› changes since you last saved" | the recovery data | — |
| "Restore" button | — | primary |
| "Open last saved version" button | — | — |
| "Decide later" link | — | keeps the recovery data |

</div>

**Entry and exit.**

- entry: shown by itself at the first start after a crash
- "Restore" opens the project with the changes unsaved, and undo goes back through them

### DLG-SHELL-03 Settings { #dlg-shell-03 }

**Kind:** — · **Use cases:** [UC-SHELL-08](#uc-shell-08), [UC-MODEL-14](model.md#uc-model-14) · **Status:** draft

**Purpose.**

One place for choices that follow the member (appearance, navigation, learning) or the computer (folders, network). A command search result for a setting opens its page with the control focused.

The Navigation page also tells members what scrolling does with each modifier, because the modifiers cannot be discovered by looking at the viewport, and warns Mac users about the one system setting that can take Control + scroll away from the app (SRC-34).

**Bring a chosen step into view (SRC-42).** E7 switches off the glide of SCR-SHELL-06.I17 for members who prefer the view to stay exactly where they left it. It is on at first, as the other newcomer aids are, and the line under it names Shift+F, which works either way.

**Language (as built, #142).** A language is a translation file in the folder `translations` beside HackCAD or in the member's profile folder; the list shows those found at start. Qt cannot turn every open window into another language at once without each window rebuilding its words, so a change reaches the dialogs and panels opened afterwards, and all of the app at the next start; the line under the field says so, beside S2.

**Ask for approval (as built, #341).** The space folder is asked in the background, so the dialog opens and closes at once even when the network drive is slow; after 5 seconds without an answer the tip of E8 says that it can't be reached, and an answer that comes later is still used. A choice made just before the dialog closes is stored all the same.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "Settings", id: "DLG-SHELL-03", device: .fit, chrome: "windows", window: "dialog")

VStack(alignment: .leading, spacing: 10) {
  HStack(alignment: .top, spacing: 16) {
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 6) { PageRow(name: "Appearance", current: true) }
      HStack(spacing: 6) { PageRow(name: "Navigation").id("E2"); Callout(2) }
      HStack(spacing: 6) { PageRow(name: "Learning").id("E3").ref("F-TYPE-4.AC3"); Callout(3) }
      HStack(spacing: 6) { PageRow(name: "Files").id("E4"); Callout(4) }
      HStack(spacing: 6) { PageRow(name: "Tester reports").id("E5"); Callout(5) }
      HStack(spacing: 6) { PageRow(name: "Network").id("E6"); Callout(6) }
      HStack(spacing: 6) { PageRow(name: "Tool library").id("E9"); Callout(9) }
      Spacer()
    }
    .padding(8).frame(width: 186, height: 280).background(.surface).border(.separator)
    VStack(alignment: .leading, spacing: 14) {
      HStack(spacing: 8) { Text("Appearance").font(.headline); Callout(1) }
      FormLayout {
        FormRow("Theme:") { HStack(spacing: 12) { RadioButton("System", checked: true); RadioButton("Light"); RadioButton("Dark"); RadioButton("High contrast") } }
        FormRow("Interface scale:") { ComboBox(items: ["100 %", "125 %", "150 %", "175 %", "200 %"], currentText: "100 %").frame(width: 160) }
        FormRow("Language:") { ComboBox(items: ["English"], currentText: "English").frame(width: 220) }
      }
      Spacer()
    }
    .frame(width: 440, height: 280).id("E1").ref("F-APP-5.AC5")
  }
  .padding(16).frame(width: 680)
  VStack(alignment: .leading, spacing: 6) {
    Text("Page Navigation, under the table Mouse and trackpad").font(.caption).foregroundStyle(.secondary)
    HStack(spacing: 6) { CheckBox("Bring a chosen step into view", checked: true).id("E7"); Callout(7) }
    Text("When you choose a step, the view moves to it without zooming in. Shift+F does it any time.").font(.caption).foregroundStyle(.secondary)
  }
  .padding(8).background(.surface).border(.separator)
  VStack(alignment: .leading, spacing: 6) {
    Text("Page Files, under Space folder").font(.caption).foregroundStyle(.secondary)
    HStack(spacing: 6) { CheckBox("Ask for approval").id("E8"); Callout(8) }
    Text("New parts, templates and samples wait until an admin approves them. This applies to everyone who uses this space folder.").font(.caption).foregroundStyle(.secondary)
  }
  .padding(8).background(.surface).border(.separator)
  VStack(alignment: .leading, spacing: 6) {
    Text("Page Tool library").font(.caption).foregroundStyle(.secondary)
    Text("The bits for machining: which ones are in the drawers, their sizes, and how fast they cut.")
    PushButton("Open the tool library")
  }
  .padding(8).background(.surface).border(.separator)
}
```

**States.**

- state folder unreachable: → amber "Can't reach ‹folder›. Using this computer's copy until it's back"
- state language incomplete: → "‹language› is ‹n› % translated; the rest shows in English"
- state space folder unreachable, on page "Files": → amber "Can't reach ‹folder›. Using the built-in project types"
- state faulty project type file, on page "Files": → amber "‹file› is not used. ‹reason›", one line for each file
- state newer version found, on page "Network": → "HackCAD ‹version› is out" and a button "Open the release page", which opens the release page in the system's browser only when clicked

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Page "Appearance": "Theme" (System, Light, Dark, High contrast), "Interface scale" (100 % to 200 % in steps of 25 %), "Language" (English and each language that has a file, each by its own name; enabled with English alone, its tip saying where translation files go) | the member's settings | theme and scale show at once; a language shows in what opens from then on, and the windows open now change at the next start, which the line under it says |
| Page "Navigation": "SketchUp style" / "Fusion style" | the member's settings | a picture shows the mouse buttons for each; below them, a table "Mouse and trackpad" lists, the same in both styles, what a left drag (Orbit), Option (Alt) + left drag (Pan), Shift + left drag (Select with a box), scrolling up and down (Zoom at the pointer), scrolling sideways (Pan), Option (Alt) + scrolling (Orbit), Control + scrolling (Pan) and a pinch (Zoom at the pointer) do (SCR-SHELL-06.I5, SCR-SHELL-06.I8, SCR-SHELL-06.I9, SCR-SHELL-06.I16); on macOS a last line says "If macOS Zoom is set to use Control with scrolling, macOS takes that gesture first. Change it in System Settings › Accessibility › Zoom, or pan with the Pan button." |
| Page "Learning": "Guided mode" switch, "Show pictures on the toolbar" switch, "Reset hints" button | the member's settings | — |
| Page "Files": "Space folder", "Member profile folder" with "Choose…" | the computer's settings | where shared profiles, libraries and member settings live |
| Page "Tester reports" | DLG-HELP-02 | — |
| Page "Network": "Check for updates" switch | the member's settings | off at first; under it "When HackCAD starts, it asks GitHub for the newest version. It sends only its own version and the kind of system"; a line says "HackCAD sends nothing unless you ask it to" |
| Checkbox "Bring a chosen step into view" on page "Navigation", under the table "Mouse and trackpad" | the member's setting | checked at first; below it the line "When you choose a step, the view moves to it without zooming in. Shift+F does it any time."; unchecked, choosing a step leaves the view where it is |
| Checkbox "Ask for approval" on page "Files", under "Space folder" | the space library's setting, the same for everyone in the space | not checked at first; below it the line "New parts, templates and samples wait until an admin approves them. This applies to everyone who uses this space folder."; for who may not change it, shown as it is set and disabled, its tip saying "Only an admin of the space library can change this"; disabled without a space folder, its tip saying "Choose a space folder first", until the folder has answered ("The space folder has not answered yet") and while it cannot be reached ("The space folder can't be reached"); a change that is refused is taken back, with the reason in a line below; command search leads to it, or to "Space folder" while it is disabled |
| Page "Tool library" | the space library and the member's own | the line "The bits for machining: which ones are in the drawers, their sizes, and how fast they cut." and the button "Open the tool library", which opens SCR-CAM-06; command search leads to it |

</div>

**Entry and exit.**

- entry: the app menu ▸ Settings on macOS, File ▸ Settings elsewhere, or a setting found with command search
- changes apply at once; there is no Save button

### SCR-SHELL-01 Start screen { #scr-shell-01 }

**Kind:** — · **Use cases:** [UC-SHELL-01](#uc-shell-01), [UC-SHELL-02](#uc-shell-02), [UC-SHELL-10](#uc-shell-10), [UC-HELP-02](help.md#uc-help-02) · **Status:** draft

**Purpose.**

The first screen a member sees. It asks what they are making rather than which tools they want, so a newcomer can start a project with two clicks and a name. Recent projects, templates, samples and the tutorial share the same screen.

The "3D print" and "Casting" tool sets come from the mill stand and cast-frame tutorials (SRC-23#p3, SRC-22#p3). The design document lists only Motion, Electronics and CNC toolpaths.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "HackCAD", id: "SCR-SHELL-01", device: .wide)

MainWindow {
  MenuBar { Menu("File"); Menu("Edit").disabled(); Menu("View"); Menu("Insert").disabled(); Menu("Project").disabled(); Menu("Help") }
  VBoxLayout(alignment: .leading, spacing: 14) {
    VStack(alignment: .leading, spacing: 10) {
      HStack(spacing: 10) { Text("What are you making?").font(.title); Callout(1) }
      HStack(spacing: 18) {
        TypeCard(picture: "shared/type-wood.svg", name: "Woodworking", line: "Boards, joinery and cut lists, in inches")
        TypeCard(picture: "shared/type-print.svg", name: "3D print", line: "Walls, fits and print checks, in mm", selected: true)
        TypeCard(picture: "shared/type-elec.svg", name: "Electronics", line: "Boards, wiring and enclosures, in mm")
        TypeCard(picture: "shared/type-metal.svg", name: "Machining", line: "Cut, drilled and cast parts, in inches")
      }
    }
    .id("E1").ref("F-TYPE-1.AC1")
    HStack(spacing: 12) {
      Label("Project name"); LineEdit("phone stand").frame(width: 240).state(.focused).id("E2"); Callout(2)
      Spacer()
      HStack(spacing: 10) { Label("Units"); RadioButton("Millimetres", checked: true); RadioButton("Inches") }.id("E3"); Callout(3)
      Spacer()
      HStack(spacing: 6) { Label("Add tool sets"); PushButton("✓ Motion", checked: true); PushButton("+ Electronics"); PushButton("+ CNC toolpaths"); PushButton("+ Casting") }.id("E4"); Callout(4)
      Spacer()
      PushButton("Create", default: true).frame(width: 110).id("E5").ref("F-TYPE-1.AC2"); Callout(5)
    }
    Separator()
    HStack(alignment: .top, spacing: 24) {
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("Recent").font(.headline); Callout(6); Spacer(); PushButton("Open…").id("E7"); Callout(7) }
        VStack(spacing: 0) {
          RecentRow(picture: "shared/part-shelf.svg", name: "bookshelf", folder: "Documents/HackCAD", opened: "Today 14:05")
          RecentRow(picture: "shared/part-bin.svg", name: "drawer bins", folder: "Documents/HackCAD", opened: "Yesterday")
          RecentRow(picture: "shared/part-enclosure.svg", name: "night light case", folder: "Documents/HackCAD/lamps", opened: "12 Dec")
          RecentRow(picture: "shared/part-bracket.svg", name: "camera bracket", folder: "Desktop", opened: "9 Dec")
          RecentRow(picture: "shared/part-slider.svg", name: "camera slider", folder: "Documents/HackCAD", opened: "2 Dec")
          RecentRow(picture: "shared/part-toaster.svg", name: "flying toaster", folder: "Documents/HackCAD/toys", opened: "28 Nov")
          RecentRow(picture: "shared/part-box.svg", name: "battery box", folder: "Documents/HackCAD", opened: "21 Nov")
          Spacer()
        }
        .frame(width: 560, height: 420).background(.surface).border(.separator).id("E6").ref("F-APP-1.AC6")
      }
      .frame(width: 560)
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("Templates").font(.headline); Callout(8) }
        HStack(spacing: 10) {
          PictureCard(picture: "shared/part-box.svg", name: "Box")
          PictureCard(picture: "shared/part-enclosure.svg", name: "Enclosure")
          PictureCard(picture: "shared/part-bracket.svg", name: "Bracket")
          PictureCard(picture: "shared/part-bin.svg", name: "Storage bin")
        }
        .id("E8")
        HStack(spacing: 8) { Text("Samples").font(.headline); Callout(9) }.padding(.top, 8)
        HStack(spacing: 10) {
          PictureCard(picture: "shared/part-toaster.svg", name: "Flying toaster", note: "3D print, motion", width: 150)
          PictureCard(picture: "shared/part-slider.svg", name: "Camera slider", note: "3D print, motion", width: 150)
          PictureCard(picture: "shared/part-bin.svg", name: "Gridfinity bins", note: "3D print", width: 150)
        }
        .id("E9")
      }
      .frame(width: 510)
      VStack(alignment: .leading, spacing: 8) {
        HStack(spacing: 8) { Text("New here?").font(.headline); Callout(10) }
        VStack(alignment: .leading, spacing: 8) {
          Image("shared/part-stand.svg").resizable().frame(width: 196, height: 126)
          Text("10-minute tutorial").bold()
          Text("Make a phone stand").foregroundStyle(.secondary)
          PushButton("Start")
        }
        .padding(10).frame(width: 218).background(.surface).border(.separator).cornerRadius(4).id("E10")
      }
    }
    Spacer()
  }
  .padding(24).frame(maxHeight: .infinity)
}
```

**States.**

- state first run: no recent projects → "Recent" shows "No projects yet · Choose what you're making to start one"
- state nothing chosen: no card selected → "Create" is disabled and its tooltip says "Choose what you're making first"
- state invalid name: the name contains \ / : * ? " < > or | → red outline and a message naming the character, such as "A name can't contain :"; "Create" is disabled
- state missing project: a recent file is not found → its row is grey with a warning triangle and "File not found"; its actions are "Locate…" and "Remove from list"
- state cannot open: the chosen file is damaged → a message above the list says "‹name› can't be opened: ‹reason›"; "Open last autosave" is offered when there is one, with its date and time in the tip; it opens as a project without a file name, and the hint bar says "Opened from the autosave of ‹date and time› · Save it under a new name"
- state newer file: the file was saved by a newer HackCAD → "Made with HackCAD ‹version›. You can open it; parts this version doesn't know are kept but not shown" with "Open" and "Cancel"
- state samples unavailable: the space library cannot be reached, or does not answer within 5 seconds → "Samples" shows HackCAD's own samples, the member's own and "Space samples are offline"; the rest of the screen works

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Heading "What are you making?" with four cards: "Woodworking", "3D print", "Electronics", "Machining" | the type profiles | each card shows a picture and one line on what it sets; exactly one can be selected |
| "Project name" field | typed by the member | placeholder "untitled"; used as the window title and the suggested file name |
| "Units" choice: "Millimetres" / "Inches" | the selected type's default | changes when the type changes, until the member sets it |
| "Add tool sets" chips: "+ Motion", "+ Electronics", "+ CNC toolpaths", "+ 3D print", "+ Casting" | the type profiles | any number can be on; an active chip shows a check mark; a set the type already includes is not listed |
| "Create" button | — | primary button; enabled once a card is selected |
| "Recent" list | the member's last ten projects | newest first; thumbnail, name, folder and last-opened date; a folder too long for its row loses its middle ("…"), and hovering the row shows the whole path; one file is listed once, however its path is written; a click opens the project |
| "Open…" button | — | opens the system file dialog for `.hackcad` files |
| "Templates" row: "Box", "Enclosure", "Bracket" and the selected type's own, such as "Bookshelf" | the selected type profile | a click creates a new, unsaved project from the template with the name and units shown above; the template stays as it is |
| "Samples" gallery | the samples of HackCAD, of the space library and the member's own | a card per published sample project; its content belongs to the library design (SCR-LIB-03) |
| "10-minute tutorial" card | the selected type's tutorial | names the project it builds, such as "Make a phone stand", and changes with the type; "Start" starts SCR-HELP-04; the card is as wide as its picture, and a line too long for it goes on in a second line |

</div>

**Entry and exit.**

- entry: app launch, or File ▸ Close project
- click a type card → E3 and E8 change to that type and the name field takes focus
- Enter in the name field, or "Create" → the project opens in SCR-SHELL-02 in the Model workspace
- drop a `.hackcad` file on the window → opens it, as E7 does; File ▸ Open recent lists the same projects as E6
- double-click a type card → creates the project with the values shown

### SCR-SHELL-02 Main window { #scr-shell-02 }

**Kind:** — · **Use cases:** [UC-SHELL-01](#uc-shell-01), [UC-SHELL-02](#uc-shell-02), [UC-SHELL-03](#uc-shell-03), [UC-SHELL-05](#uc-shell-05), [UC-SHELL-08](#uc-shell-08), [UC-SHELL-09](#uc-shell-09), [UC-SHELL-10](#uc-shell-10), [UC-SHELL-11](#uc-shell-11), [UC-HELP-01](help.md#uc-help-01), [UC-HELP-03](help.md#uc-help-03) · **Status:** draft

**Purpose.**

The one window every workspace shares. The twelve regions are numbered as in the UX design (E1 to E12), and E13 adds the menu bar. What to do is on top, what exists is on the left, what you see is in the middle, what you are changing is on the right, and what happened is along the bottom.

Regions stay in place in every workspace; only their contents change. The minimum window is 1280 × 800.

The top row fits that window at 200 % with letters up to twice their usual width. While there is room it is laid out as always; when there is not, the search field gives way first and becomes a magnifier icon, and only then are tab names shortened (S11). The view's own controls never grow for this.

F6 for moving between regions is an assumption; the sources fix only the focus order.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
@Screen(title: "bookshelf — HackCAD", id: "SCR-SHELL-02", device: .wide)

// The shared window of AppWindow, written out so that every region carries its clause (E1-E13).
MainWindow {
  MenuBar {
    Menu("File"); Menu("Edit"); Menu("View"); Menu("Insert"); Menu("Project"); Menu("Help")
    Callout(13)
  }
  .id("E13")
  ToolBar {
    TabBar(items: ["Model", "Assembly", "Drawing", "CAM"], selection: "Model").id("E1")
    Callout(1)
    ToolButton("Woodworking ▾").id("E2")
    Callout(2)
    Spacer()
    LineEdit(placeholderText: "Search tools, parts, settings, help   Ctrl+K").frame(width: 330).id("E3")
    Callout(3)
    Spacer()
  }
  ToolBar {
    HBoxLayout(spacing: 4) {
      ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock")
      ToolButton("Joinery", checked: true)
      ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
    }
    .id("E4")
    Callout(4)
  }
  HBoxLayout(spacing: 4) {
    VBoxLayout(spacing: 4) {
      HBoxLayout { Callout(5); Label("Model tree") }
      TabWidget(selection: "Parts") {
        Tab("Parts") {
          TreeWidget {
            TreeWidgetItem("Side panel L") { ProcessChip(process: "cut") }
            TreeWidgetItem("Side panel R") { ProcessChip(process: "cut") }
            TreeWidgetItem("Shelf × 3") { ProcessChip(process: "cut", on: true) }.selected()
            TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
            TreeWidgetItem("Shelf pins × 12") { ProcessChip(process: "bought") }
          }
        }
        Tab("Sketches") { Label("") }
      }
      .id("E5").frame(maxHeight: .infinity)
      HBoxLayout { Callout(6); Label("Library") }
      ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }.id("E6")
    }
    .frame(width: 250)
    VBoxLayout(spacing: 0) {
      ZStack(alignment: .topTrailing) {
        Image("SCR-SHELL-02/viewport.svg").resizable().frame(width: 904, height: 682).id("E7")
        HStack(spacing: 6) {
          Callout(8)
          Image("shared/cube.svg").frame(width: 64, height: 64).id("E8")
        }
        .padding(10)
      }
      .frame(maxWidth: .infinity, maxHeight: .infinity)
      HBoxLayout(spacing: 6) {
        Label("Type the dado depth, then press Enter")
        Callout(10)
      }
      .padding(6).frame(maxWidth: .infinity, alignment: .leading).id("E10")
    }
    .frame(maxWidth: .infinity, maxHeight: .infinity)
    VBoxLayout(spacing: 4) {
      HBoxLayout { Callout(9); Label("Properties") }
      VBoxLayout(spacing: 10) {
        StepCard(title: "Dado joint", done: ["1 Pick the joint", "2 Pick the side panel", "3 Pick the shelf"], now: "4 Set the depth")
        FormLayout {
          FormRow("Depth:") { LineEdit("1/4 in").state(.focused) }
          FormRow("Width:") { LineEdit("23/32 in") }
          FormRow("Fit:") { ComboBox(items: ["Snug", "Loose"], currentText: "Snug") }
        }
        Spacer()
        HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
      }
      .padding(6).frame(maxHeight: .infinity).id("E9")
    }
    .frame(width: 270)
  }
  .frame(maxHeight: .infinity)
  ToolBar {
    Label("History").bold()
    HBoxLayout(spacing: 4) {
      Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1 · preview", state: "active")
      RollbackBar()
    }
    Callout(11)
  }
  .id("E11")
  StatusBar {
    Label("Saved")
    Spacer()
    Label("in · 1/32")
    Spacer()
    Label("2 parts selected")
    Callout(12)
  }
  .id("E12")
}
```

**States.**

- state empty project: no bodies → the tree shows "No parts yet · Click a plane and press S to sketch, or drag a part from the library"; the three origin planes are visible
- state nothing selected: → the toolbar shows the type's starting tools; the properties panel shows "Select something to see its settings"
- state tool active: → its button is highlighted, its fields fill the properties panel, and its result is previewed in the viewport
- state narrow window: less than 1440 px wide → the left and right panels collapse to icon rails; a click on an icon opens the panel over the viewport
- state feature failed: → the timeline item is red with a warning triangle, the viewport keeps the last good model, and the error coach opens (SCR-HELP-03)
- state unsaved changes on close: → "Save changes to ‹name›?" with "Save", "Don't save" and "Cancel"
- state read-only file: the file cannot be written → the title shows "Read-only" and Save opens "Save as…"
- state graphics unavailable: no Direct3D 12, Metal or Vulkan device → the viewport shows "HackCAD can't use this computer's graphics" with the reason and "Copy details"; menus and Save still work
- state saving failed: the project could not be written → "Can't save: ‹reason›" and "Your changes are still here" with "Save as…" and "Cancel"
- state unknown project type: this computer lacks the type that a space added → a notice says "‹name› opens as ‹type›" and that the project keeps its own type; it waits for nothing
- state narrow top row: the tabs, the type chip and the search field do not fit side by side (wide letters at a large interface scale) → the search field becomes a magnifier icon after the type chip, which opens SCR-SHELL-03 as the field does and names the search and its shortcut in its tooltip; if the row is still too narrow, the tab names are shortened with "…" and each shortened tab shows its whole name and shortcut in its tooltip; every tab, the chip and the icon stay visible, clickable and in the focus order

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Workspace tabs "Model", "Assembly", "Drawing", "CAM" and, by rule, "Print" | the project type and body processes | top left; the current tab is underlined and bold |
| Project type chip, such as "3D print ▾" | the project | beside the tabs; opens a menu with the four types, "Show all tools" and "Tool sets…" (DLG-SHELL-01) |
| Command search field "Search tools, parts, settings, help" with its shortcut | — | top centre; opens SCR-SHELL-03 |
| Context toolbar | the selection, the type profile and the tool-set switcher | below the tabs; only tools that apply, in profile order; the active tool is highlighted; detailed in SCR-SHELL-05 |
| Model tree | parts, bodies and features | left panel; each body has a process chip; drag to reorder, right-click for actions; a "Sketches" tab sits beside it |
| Library rail | shelves of the type profile and tool sets | left, below the tree; drag an item into the viewport or onto a face |
| Viewport | the model | centre; hover highlights, click selects, drag manipulates; dimensions are edited in place |
| View cube, or the axis widget by the member's choice, with one row of small icon buttons under it | the camera | upper right of the viewport; detailed in SCR-SHELL-06 |
| Properties panel | the active tool or the selection | right; step card (SCR-HELP-02) above the fields; "OK" and "Cancel" always at the bottom |
| Hint bar | the active tool and selection | bottom of the viewport; detailed in SCR-HELP-01 |
| History timeline | the features in order | below the hint bar; rollback bar; failed features red with a link to the error coach |
| Status bar | project and selection | bottom edge; detailed in SCR-SHELL-04 |
| Menu bar "File", "Edit", "View", "Insert", "Project", "Help" | — | the system menu bar on macOS, the top of the window elsewhere; every menu item shows its shortcut |

</div>

**Entry and exit.**

- entry: "Create", a template, or opening a project from SCR-SHELL-01
- Ctrl/Cmd+1 to 5 → Model, Assembly, Drawing, CAM, Print; an absent tab's shortcut does nothing
- changing the tab keeps the selection, the undo history and unsaved work
- "Show all tools" in E2 → the toolbar shows every tool, grouped by craft, until it is turned off; it belongs to the member and not to the project, so it stays on when another project opens
- Ctrl/Cmd+K → SCR-SHELL-03; Ctrl/Cmd+E → DLG-EXPORT-01; F1 → help for the active tool; G → guided mode on or off
- Ctrl/Cmd+S saves, Ctrl/Cmd+Z undoes, Shift+Ctrl/Cmd+Z redoes
- dragging the edge of a side panel resizes it; the width is remembered per member

### SCR-SHELL-03 Command search { #scr-shell-03 }

**Kind:** — · **Use cases:** [UC-SHELL-03](#uc-shell-03) · **Status:** draft

**Purpose.** The way to reach any tool from any project type. Members who know what they want, but not where it lives, type its name; the result also teaches the shortcut. Matching names from other programs is an assumption that helps members arriving from SketchUp or Fusion.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "bookshelf — HackCAD", id: "SCR-SHELL-03", device: .wide)

ZStack(alignment: .topLeading) {
  AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", hint: "Click a plane or a face to start") tools: {
    ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
  } left: {
    Label("Model tree")
    TabWidget(selection: "Parts") {
      Tab("Parts") {
        TreeWidget {
          TreeWidgetItem("Side panel L") { ProcessChip(process: "cut") }
          TreeWidgetItem("Side panel R") { ProcessChip(process: "cut") }
          TreeWidgetItem("Shelf × 3") { ProcessChip(process: "cut") }
          TreeWidgetItem("Back panel") { ProcessChip(process: "CNC") }
          TreeWidgetItem("Shelf pins × 12") { ProcessChip(process: "bought") }
        }
      }
      Tab("Sketches") { Label("") }
    }
    .frame(maxHeight: .infinity)
    Label("Library")
    ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }
  } viewport: {
    Viewport(picture: "SCR-SHELL-03/viewport.svg")
  } right: {
    Label("Properties")
    Label("Select something to see its settings").padding(6)
    Spacer()
  } history: {
    Step(label: "Stock: plywood"); Step(label: "Sides"); Step(label: "Shelves"); Step(label: "Dado 1"); RollbackBar()
  }
  .frame(height: 866)
  At(x: 628, y: 24) {
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { LineEdit("fi", placeholderText: "Search tools, parts, settings, help").state(.focused).frame(width: 468).id("E1").ref("F-TYPE-3.AC5"); Callout(1) }
      VStack(alignment: .leading, spacing: 4) {
        HStack(spacing: 8) { Text("Tools").font(.headline); Callout(2) }
        VStack(alignment: .leading, spacing: 0) {
          ResultRow(picture: "SCR-SHELL-05/tool-fillet.svg", name: "Fillet", line: "Round an edge", key: "F")
          HStack(spacing: 8) { Text("Select an edge first").id("E3"); Callout(3) }.padding(.leading, 58).padding(.bottom, 5)
        }
        .frame(maxWidth: .infinity, alignment: .leading).border(.blue, width: 2).cornerRadius(3)
        ResultRow(picture: "SCR-SHELL-05/tool-testfit.svg", name: "Test fit", line: "Check it fits", kind: "3D print")
        ResultRow(picture: "SCR-SHELL-05/tool-fit.svg", name: "Fit (ISO 286)", line: "Set shaft and hole sizes", kind: "Machining")
        Separator()
        Text("Library").font(.headline)
        HStack { Text("Finish nail, 2 in"); Spacer(); Text("Hardware").foregroundStyle(.secondary) }.padding(5)
        Separator()
        Text("Settings").font(.headline)
        HStack { Text("Member profile folder"); Spacer(); Text("Files").foregroundStyle(.secondary) }.padding(5)
        Separator()
        Text("Help").font(.headline)
        HStack { Text("Fillet: rounding an edge"); Spacer() }.padding(5)
      }
      .frame(width: 504).id("E2").ref("F-TYPE-1.AC4")
    }
    .padding(10).frame(width: 526).background(.surface).border(.separator).cornerRadius(4).shadow(radius: 8)
  }
}
```

**States.**

- state nothing typed: → the last five tools the member used, under "Recent"
- state no match: → "Nothing matches “‹text›”" and "Browse all tools", which lists every tool by craft
- state tool needs a selection: → choosing it starts the tool, and the hint bar asks for the pick

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Search field | typed by the member | has the focus; placeholder "Search tools, parts, settings, help" |
| Results in the groups "Tools", "Library", "Settings", "Help" | every tool of every type, library shelves and items, settings, help topics | each tool shows its picture, name, few-word description and shortcut; tools of another type also show that type's name, and tools of another workspace that workspace's |
| Reason line on a tool that cannot run now | the tool's selection rule | such as "Select an edge first" |

</div>

**Entry and exit.**

- entry: Ctrl/Cmd+K, or a click on SCR-SHELL-02.E3
- Up and Down move through results; Enter runs the highlighted one; Esc closes and returns the focus
- results update with each character, and have every word that was typed; common names from other programs also match, such as "round" for Fillet and "push" for Extrude

### SCR-SHELL-04 Status bar { #scr-shell-04 }

**Kind:** — · **Use cases:** [UC-SHELL-03](#uc-shell-03), [UC-SHELL-09](#uc-shell-09), [UC-SHELL-10](#uc-shell-10) · **Status:** draft

**Purpose.** One line that answers "is my work safe, what units am I in, what have I selected?". Other areas add their own message to E4: the sketcher names what is still free, and the print tools show the bed check in E5.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "Status bar", id: "SCR-SHELL-04", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 0) {
  At(x: 372, y: 8) {
    VStack(alignment: .leading, spacing: 8) {
      MenuRow(name: "Millimetres", checked: true); MenuRow(name: "Inches (fractions)"); MenuRow(name: "Inches (decimals)")
    }
    .padding(10).frame(width: 190).background(.surface).border(.separator)
  }
  StatusBar {
    HStack(spacing: 8) { Label("Unsaved changes · recovery copy 14:32").id("E1").ref("F-APP-2.AC4"); Callout(1) }.frame(width: 350, alignment: .leading)
    Separator()
    HStack(spacing: 8) { Label("mm · 0.01 ▾").id("E2").ref("F-APP-1.AC2"); Callout(2) }.frame(width: 200, alignment: .leading)
    Separator()
    HStack(spacing: 8) { Label("1 face · 1,600 mm²").id("E3"); Callout(3) }.frame(width: 230, alignment: .leading)
    Separator()
    HStack(spacing: 8) { Label("2 things free: height, position").id("E4"); Callout(4) }
    Spacer()
    Separator()
    HStack(spacing: 8) { Label("✓ fits the Prusa MK4 (250 × 210)").foregroundStyle(.green).id("E5"); Callout(5) }
  }
  .frame(maxWidth: .infinity)
}
.frame(width: 1330)
```

**States.**

- state autosaved: an autosave has finished → E1 adds "recovery copy 14:32"
- state autosave failed: the recovery copy cannot be written → E1 turns amber with an exclamation mark: "Can't autosave: ‹reason›"
- state narrow window: → E4 shortens first, then E3; E1 and E2 always show
- state nothing to say: E3 or E4 is empty → the line before it is hidden too

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Save state | the document | "Saved", "Unsaved changes" or "Saving…" |
| Units and precision, such as "mm · 0.01" or "in · 1/32", followed while the ground grid shows by its step, such as "mm · 0.01 · grid 10 mm" or "in · 1/32 · grid 1 in" (SCR-SHELL-06.E12) | the document and the camera | the step changes with the zoom; a click opens a menu: "Millimetres", "Inches (fractions)", "Inches (decimals)" |
| Selection summary | the selection | such as "1 face · 1,600 mm²", "3 bodies", counting solid bodies only; blank with no selection and with only sketches selected |
| Message area | the active workspace | what is still free in a sketch ("2 things free: height, position"), and for a few seconds the time of the last rebuild, after it or alone; where a click does something the text is underlined and its tooltip says what |
| Printer and bed check | the bed check of the project's printer (SCR-PRINT-01.E6) | "fits the Prusa MK4 (250 × 210)" in green with a check mark, "Baseplate is 44 mm too wide" in red with a warning sign and the buttons "Split for printing" and "Orient", or "Pick a printer to check the bed"; clicking the text opens DLG-PRINT-01; only in 3D print projects, on the Model and Print tabs |

</div>

**Entry and exit.**

- entry: always visible in SCR-SHELL-02
- hovering any shortened text shows it in full

### SCR-SHELL-05 Toolbar: tool-set switcher and pictures { #scr-shell-05 }

**Kind:** — · **Use cases:** [UC-SHELL-03](#uc-shell-03), [UC-SHELL-06](#uc-shell-06) · **Status:** draft

**Purpose.**

The toolbar changes with the selection and the tool set, so it must always say which group is showing. The switcher sits before the first tool for that reason. Print is never a segment: it is a workspace tab, with its own plates and exports.

The same picture is used here, in command search, on hover cards and in right-click menus. The History timeline follows the same setting, which its own button names "Show step pictures" / "Hide step pictures".

**Shrinking groups (SRC-34).** With tool sets on, the switcher (E1) already shows one set at a time, so the bar only overflows by set when "Show all tools" puts every group side by side. There each group's title becomes a header (E7) that shrinks the group to its name and the number of its tools, so a member keeps the group they work with in full and the rest take a few words each. Shrunk groups are not put into "More ▾": the menu is for open tools that did not fit, and a shrunk group opens with one click on its header. Option + click is the shortcut for "only this group". The choice belongs to the member, not the project, because "Show all tools" itself is the member's (SCR-SHELL-02.I4) and the crafts a person cares about follow them from project to project; a per-project choice would make every new project overflow again.

The headers of open groups also stay on the bar when none of their tools fits, because that is where such a group is shrunk. The app has eight groups, more than the mockup shows, so their headers fill most of a 1280 px window; the names of shrunk groups give way before the tools of an open one do.

**Readable tool names (SRC-34).** The tool names were too small and too pale: macOS gives tool buttons a font of 10 pt, not the standard 13 pt of other controls, and most names showed in the pale grey of disabled buttons when nothing was selected, which is hard to read on a laptop. A4 holds them to the sizes and the contrast of UXR-SHELL-004.

**Pictures of the tools.** Each tool has its picture in this folder, drawn on the 56 x 40 sheet that the app draws them from (`tool-extrude.svg` and so on). Revolve (a turned leg with an arrow round its axis), Sweep (a bent pipe along its path) and Loft (a circle blended into a square) were added as built (#30).

**Common tools first (SRC-38).** The developer found Extrude, Sketch, Fillet and Pattern behind Show all tools in a Woodworking project: Revolve, Sweep and Loft were in no woodworking list, and the woodworking tools came first, so in a narrow window the basic ones went into More. The basic modelling tools are now one common list ahead of every type's own tools, and they are the last to go into More.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "Toolbar: tool-set switcher and pictures", id: "SCR-SHELL-05", device: .fit, chrome: "none")

VStack(alignment: .leading, spacing: 8) {
  Text("Tool pictures hidden: pausing on a tool shows its picture").bold()
  ToolBar {
    HStack(spacing: 2) { PushButton("Model", checked: true); PushButton("Motion"); PushButton("Electronics") }.id("E1").ref("F-TYPE-3.AC2"); Callout(1)
    Separator()
    HStack(spacing: 4) {
      ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude")
      ToolButton("Fillet").state(.hover).id("E4").ref("F-TYPE-5.AC2"); Callout(4)
      ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror")
      Separator()
      ToolButton("Insert part"); ToolButton("Gear"); ToolButton("Test fit")
    }
    .id("E2").ref("F-TYPE-3.AC4"); Callout(2)
    Spacer()
    PushButton("Show tool pictures").id("E5"); Callout(5)
  }
  .frame(maxWidth: .infinity)
  At(x: 520, y: 0) {
    HStack(spacing: 10) {
      HStack(alignment: .top, spacing: 12) {
        Image("SCR-SHELL-05/tool-fillet.svg").resizable().frame(width: 112, height: 80)
        VStack(alignment: .leading, spacing: 5) { Text("Fillet").font(.headline); Text("Round an edge").foregroundStyle(.secondary); Kbd("F") }
        Spacer()
      }
      .padding(10).frame(width: 270).background(.surface).border(.separator).cornerRadius(4).shadow(radius: 4).id("E3").ref("F-TYPE-5.AC1")
      Callout(3)
    }
  }
  Separator()
  Text("Tool pictures shown: every tool shows what it does").bold()
  ToolBar {
    HStack(spacing: 2) { PushButton("Model", checked: true); PushButton("Motion"); PushButton("Electronics") }
    Separator()
    ToolCard(picture: "SCR-SHELL-05/tool-parameters.svg", name: "Parameters", line: "Named sizes")
    ToolCard(picture: "SCR-SHELL-05/tool-sketch.svg", name: "Sketch", line: "Draw on a face")
    ToolCard(picture: "SCR-SHELL-05/tool-extrude.svg", name: "Extrude", line: "Sketch to solid")
    ToolCard(picture: "SCR-SHELL-05/tool-fillet.svg", name: "Fillet", line: "Round an edge", active: true)
    ToolCard(picture: "SCR-SHELL-05/tool-hole.svg", name: "Hole", line: "Drill a hole")
    ToolCard(picture: "SCR-SHELL-05/tool-pattern.svg", name: "Pattern", line: "Repeat copies")
    ToolCard(picture: "SCR-SHELL-05/tool-mirror.svg", name: "Mirror", line: "Copy across a plane", width: 124)
    Separator()
    ToolCard(picture: "SCR-SHELL-05/tool-insert.svg", name: "Insert part", line: "From the library")
    ToolCard(picture: "SCR-SHELL-05/tool-gear.svg", name: "Gear", line: "Gear pair")
    ToolCard(picture: "SCR-SHELL-05/tool-testfit.svg", name: "Test fit", line: "Check it fits")
    Spacer()
    PushButton("Hide tool pictures")
  }
  .frame(maxWidth: .infinity)
  Separator()
  Text("Show all tools: Woodworking and Motion shrunk to their headers, Electronics kept open").bold()
  ToolBar {
    ToolButton("▾ All crafts").id("E7").ref("F-TYPE-3.AC6"); Callout(7)
    HStack(spacing: 4) { ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole") }
    Separator()
    ToolButton("▸ Woodworking · 6")
    Separator()
    ToolButton("▾ Electronics")
    HStack(spacing: 4) { ToolButton("Board"); ToolButton("Cutout"); ToolButton("Wire"); ToolButton("Jumper"); ToolButton("Connector"); ToolButton("Design check") }
    Separator()
    ToolButton("▸ Motion · 5")
    Spacer()
  }
  .frame(maxWidth: .infinity)
  HStack(spacing: 10) {
    Text("You know these tools now. Hide the pictures to see more of your model?"); PushButton("Hide pictures"); PushButton("Keep them"); Callout(6); Spacer()
  }
  .padding(8).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E6").ref("F-TYPE-5.AC3")
}
.padding(12).frame(width: 1440)
```

**States.**

- state no tool sets: → E1 is not shown
- state guided mode on and no choice made: → pictures are shown
- state offer due: every tool on the bar has been used 20 times and the offer was never made → E6 shows once
- state too many tools for the width: → the tools of open groups that do not fit move into a "More ▾" menu at the right, last group first, and in the Model set the type's own tools before any common tool, in a submenu per group; the names of shrunk groups get shorter first, with "…" and the number kept; no header and no active tool ever moves into it
- state group shrunk: → only its E7 shows, with the count; its tools are neither on the bar nor in "More ▾", except an active tool, which shows right after the header until it ends

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Tool-set switcher, such as "Model · Motion · Electronics" | the tool sets turned on | at the left of the Model toolbar, before the first tool; one segment per set; the current one is filled |
| Tools of the current set | the selection, the common tools and the type profile | only those that apply; in the Model set first the common tools, Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine, Measure, then the type's own, such as Cut from stock, Joinery, Turning profile, Engrave, Inlay, Arrange, Test fit and Text in Woodworking (Text also in 3D print), then those the app adds, such as Parameters, each once and without a separator; with Show all tools on, each group under its header (E7) |
| Picture card | the tool's picture, name and description | a 56 × 40 px picture, the name ("Fillet") and three to five words ("Round an edge") in two lines at most; the toolbar is 65 px taller (34 to 99 px at 100 %; 70 px, 34 to 104 px, in the macOS window); a tool that cannot be used keeps its picture and has a grey name |
| Compact button | the tool's name | used when pictures are hidden, and always on the sketch toolbar |
| "Show tool pictures" / "Hide tool pictures" toggle | the member's setting | a small flat button at the right end of the Model toolbar; hidden in a window lower than 640 px at 100 %, where the toolbar shows compact buttons without changing the setting; where the row has no room for every tool beside its words, a 24 px wide picture of a card whose words lead its tooltip and name it for screen readers |
| Offer "You know these tools now. Hide the pictures to see more of your model?" with "Hide pictures" and "Keep them" | the member's tool use | a strip under the toolbar, not a dialog |
| Group header, such as "▾ Electronics" | a group of the toolbar while "Show all tools" is on (SCR-SHELL-02.I4) | before the group's first tool, where the grey group title was; "▾ ‹group›" while the group is open, "▸ ‹group› · ‹n›" with the number of its tools while it is shrunk; the same text size as the tool names; the tooltip has the whole name, the number and what a click does |

</div>

**Entry and exit.**

- entry: always visible in SCR-SHELL-02
- clicking a segment of E1 swaps the tools and the library shelves; the workspace tab does not change
- a change of selection changes E2; an active tool stays visible until it ends
- pausing for half a second on E4 shows E3 as a larger card (112 × 80 px picture) under the button, or above it where there is no room, with the shortcut and why the tool cannot be used; it replaces the tooltip and goes when the pointer leaves or presses
- "Keep them" ends the offer for good; E5 still works at any time
- with "Show all tools" on, the first group, All crafts, begins with the common tools in the order of E2
- clicking E7 shrinks or opens its group; a group opened so shows its tools on the bar, the open groups before it shrinking too, the nearest first, while one of its tools would be under "More ▾"; the choice is saved for the member at once and holds in every project they open, and when "Show all tools" is next turned on
- Option (Alt) + click on E7 opens that group and shrinks every other; doing it again on the same header opens them all; Option (Alt) + Enter does the same
- a tool of Model that starts in another workspace, such as when a step of the History bar is opened on the CAM tab, shows the Model workspace first; Measure works in the workspace where it is started

### SCR-SHELL-06 View controls { #scr-shell-06 }

**Kind:** — · **Use cases:** [UC-SHELL-04](#uc-shell-04), [UC-SHELL-07](#uc-shell-07), [UC-MODEL-14](model.md#uc-model-14) · **Status:** draft

**Purpose.**

Everything that changes how the model is seen, without changing the model. The bottom view gets special care, because members otherwise mirror a recess by mistake.

The sources give 1 to 7 for "front, top, right, iso…" and leave the rest open; the order 5 back, 6 bottom, 7 left is assumed. So is Shift+Z for "Zoom to fit": no source names a key for it. Mouse navigation is an open UX question (SRC-16#p35). SketchUp-style is assumed as the default, with Fusion-style as a setting.

**Free rotation, scrolling and navigation without a middle button (SRC-34).** The view cube and the axis widget are two pictures of the same camera, and one shows at a time (the developer's choice): the cube for members who think in named views, the axes for members who think in X, Y and Z, as in Blender. Only a drag on the axis widget rotates freely, with the horizon tilting and the model turning over, because a complex part sometimes has to be looked at that way; every other orbit keeps the model upright, as before, and the first one after a free rotation turns it upright again, so nobody is left lost upside down.

Scrolling zooms, as in nearly every other application; Option (Alt) turns scrolling into orbiting and Control into panning, on a wheel and on a trackpad alike. On 14 December 2026 we looked at Fusion: on a Mac trackpad it pans with a two-finger drag, orbits with Shift and two fingers, and zooms with Control and two fingers or a pinch; with a mouse it pans with the middle button, orbits with Shift and the middle button, and zooms with the wheel. Its users ask on the Autodesk forum for one default plus modifier keys, because every trackpad gesture is a two-finger one, which is what this design does with zoom as the default. Shift is left out of the scroll mapping because macOS turns Shift + wheel into a sideways scroll and because Shift already means "add to the selection".

macOS has no middle click on a trackpad, and many mice have none either. Two ways replace it. The Pan and Orbit buttons are always in view and their tooltips explain them: while one is on, a left drag pans or orbits, so selection and box selection never clash with them, and Esc ends it. Option + left drag is the fast way, as Blender's "Emulate 3 Button Mouse" does with Alt: it behaves exactly like the middle button, so both navigation styles carry over. Control + click was not used because macOS treats it as a right click, and Shift + drag already adds to a box selection. On some Linux desktops the window manager takes Alt + drag to move windows; there the Pan and Orbit buttons still work.

If macOS Accessibility zoom is set to use Control with scroll (it is off by default), macOS takes that gesture before HackCAD sees it; the Navigation page in Settings says so, and the Pan button, or Option + left drag in its panning form, still pans.

**One row of icons (SRC-35).** The first build had buttons with words in three rows under the cube: "Show axes", "Pan" and "Orbit", "Perspective". The developer found them overly large and distracting, over the very thing a member looks at. Now small pictures, four at first and five with the display mode (#107), stand in one row directly under the widget, quiet until they are pointed at, and the words moved into the tooltips. A tooltip says what the button does and names the faster way, so it also teaches the gestures. 24 px is the smallest hit target the accessibility rules allow. The display mode button is the fifth picture instead of a wide button with the mode's name; that is assumed, not asked.

**The projection icon (SRC-36).** The first picture was a box, seen from the front for perspective and at an angle for orthographic. The developer doubted that members would see what it is for, and the box was easily taken for the view cube's picture on the switch. Of two drawn ideas, a floor grid and one box with two kinds of edges, the developer chose the grid, because the two boxes looked too similar. No picture explains this to a beginner, so the tooltip says in plain words what the member sees now and what a click brings.

**The ground grid (SRC-38).** A grid on the Top plane gives a newcomer the size of things at a glance; the status bar names its step, so a square reads as an inch or ten millimetres. It is on at first, like the other newcomer aids, and is turned off in the View menu rather than with another button in the view, which keeps the controls inside the view few and small. Its lines are thin and fade at the edge and when the view looks along the ground, so it never competes with the model.

**Drag to orbit (SRC-41).** After testing, the developer found Option + drag as orbit backwards: members expect a plain drag on the view to turn it, and Option + drag to move it, as in other 3D tools, and a sideways two-finger drag on a trackpad to move the view while up and down zooms. A plain left drag now orbits, Option (Alt) + drag pans in both styles, and the selection box, which a plain drag drew before, moves to Shift + drag. The developer chose to try this and decide further with testers, so the box gesture is provisional. A two-finger drag is one or the other by the way it begins, mostly up and down or mostly sideways, so a slightly slanted zoom does not drift. The middle button, the Fusion style setting and scrolling with keys are unchanged.

**The chosen step comes to the middle (SRC-42).** Choosing a step changes the shape in the view; before, the camera stayed where it was, and the step could end up at the edge of the view. Now the view glides to what the step drew or changed (S8, I17), keeping the member's angle. It never zooms in by itself, since a sudden zoom loses the member as much as an off-centre part does, and it holds still when the step is already near the middle, so that small steps do not make the view twitch. The thresholds (15 % of the width and height from the middle; a margin of 7.5 % of the smaller side, the same room Zoom to fit leaves) are recommended defaults that testers' feedback may tune. Shift+F asks for the same at any time (F is Fillet); there is no new button in the view, since controls inside it stay few and small. The automatic move is a newcomer aid, so it is on at first, with a switch in Settings.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "router table top — HackCAD", id: "SCR-SHELL-06", device: .wide)

ZStack(alignment: .topLeading) {
  AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", hint: "Click a plane or a face to start") tools: {
    ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
  } left: {
    Label("Model tree")
    TabWidget(selection: "Parts") {
      Tab("Parts") {
        TreeWidget {
          TreeWidgetItem("Table top", expanded: true) { ProcessChip(process: "cut")
            TreeWidgetItem("Pocket: slots"); TreeWidgetItem("Hole: opening"); TreeWidgetItem("Holes: screws"); TreeWidgetItem("Engrave: fence scale"); TreeWidgetItem("Pocket: recess")
          }
        }
      }
      Tab("Sketches") { Label("") }
    }
    .frame(maxHeight: .infinity)
    Label("Library")
    ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }
  } viewport: {
    ZStack(alignment: .topLeading) {
      ZStack { Image("SCR-SHELL-06/viewport.svg").resizable().frame(width: 904, height: 682).id("E5").ref("F-VIEW-1.AC2") }.id("E12")
      At(x: 20, y: 520) {
        VStack(alignment: .leading, spacing: 6) {
          Text("Axes chosen (S4): drag the ring to turn freely").font(.caption)
          HStack(spacing: 8) { Image("SCR-SHELL-06/axes.svg").resizable().frame(width: 84, height: 84).id("E7").ref("F-VIEW-1.AC5"); Callout(7) }
          HStack(spacing: 2) { ToolButton("◧"); ToolButton("✋"); ToolButton("⟳"); Image("SCR-SHELL-06/floor.svg").resizable().frame(width: 24, height: 24) }
        }
        .padding(8).background(.surface).border(.separator).cornerRadius(4)
      }
      At(x: 356, y: 14) {
        HStack(spacing: 8) { Text("Bottom (flipped on X)").bold().padding(5).background(.surface).border(.blue).cornerRadius(3).id("E4").ref("F-VIEW-1.AC3"); Callout(4) }
      }
      At(x: 716, y: 12) {
        VStack(alignment: .trailing, spacing: 8) {
          HStack(spacing: 8) { Callout(1); Image("SCR-SHELL-06/cube.svg").resizable().frame(width: 78, height: 73).id("E1").ref("F-VIEW-1.AC1") }
          HStack(spacing: 2) { ToolButton("✛").id("E8").ref("F-VIEW-1.AC8"); ToolButton("✋").id("E9").ref("F-VIEW-1.AC7"); ToolButton("⟳").id("E10"); Image("SCR-SHELL-06/floor.svg").resizable().frame(width: 24, height: 24).id("E2"); ToolButton("◪").id("E3").ref("F-VIEW-2.AC2") }.id("E11")
          HStack(spacing: 10) { Callout(8); Callout(9); Callout(10); Callout(2); Callout(3) }
          Text("Pan: drag to move the view (Control + scroll)").font(.caption).padding(5).background(.surface).border(.separator).cornerRadius(3)
        }
        .frame(width: 176, alignment: .trailing)
      }
    }
    .frame(maxWidth: .infinity, maxHeight: .infinity)
  } right: {
    Label("Properties")
    Label("Select something to see its settings").padding(6)
    Spacer()
  } history: {
    Step(label: "Stock: MDF"); Step(label: "Table top"); Step(label: "Slots"); Step(label: "Opening"); Step(label: "Screw holes"); Step(label: "Fence scale"); Step(label: "Recess"); RollbackBar()
  }
  .frame(height: 866)
  At(x: 78, y: 24) {
    HStack(alignment: .top, spacing: 8) {
      VStack(alignment: .leading, spacing: 9) {
        MenuRow(name: "Realistic"); MenuRow(name: "Show print colours"); MenuRow(name: "Show materials", checked: true)
      }
      .frame(width: 150).id("E6").ref("F-VIEW-6.AC3")
      Callout(6)
      VStack(alignment: .leading, spacing: 9) {
        MenuRow(name: "Show grid", checked: true).id("E13")
        MenuRow(name: "Bring into view   Shift+F").id("E14")
      }
      .frame(width: 170)
      VStack(spacing: 9) { Callout(13); Callout(14) }
    }
    .padding(10).frame(width: 420).background(.surface).border(.separator).shadow(radius: 4)
  }
  .zIndex(20)
}
```

**States.**

- state bottom view: → E4 and E5 show, the outlines of the top's features are faint dotted ghosts, and slots hidden below the surface are dashed; a view turned, tilted or rolled by more than 1° has none of them
- state empty project: → the origin planes and E12 show; "Zoom to fit" frames the planes
- state reduced motion: the system asks for less motion → the view cuts to the new direction instead of turning
- state axes chosen: → E7 shows in place of E1, and E8 shows the cube's picture
- state tilted: a drag on E7 left the model's up direction off the vertical of the screen, or turned the model over → E7 shows the tilt; a standard view, a ball or cube click, or the next orbit of any other kind (I2, I8, I9, E10) first turns the model upright again
- state grid off: E13 unchecked → E12 is not drawn and the status bar shows no grid step; while a sketch is open E12 is not drawn either, as the sketch has its own grid
- state bringing into view: what the chosen step drew or changed is off the middle of the viewport, or does not fit in it with room around it → the camera glides for about 200 ms (cuts at once in S3) until the middle of that area is at the middle of the viewport, looking from the same direction, with the same tilt and projection; it moves back only as far as the area needs to fit with a margin of 7.5 % of the viewport's smaller side on every edge, and never comes closer
- state Pan or Orbit on: E9 or E10 is checked → the pointer over the viewport is an open hand or turning arrows; a left drag pans or orbits; a left click selects nothing; the hint bar says "Drag to pan · Esc to stop" or "Drag to orbit · Esc to stop"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| View cube with faces "Front", "Back", "Left", "Right", "Top", "Bottom" and clickable corners | the camera | upper right of the viewport; turns with the model; a click on a face or corner turns the view to it; shown when the member chose the cube, which is the first choice |
| Projection button, a floor grid whose lines run together in the distance while the view is in perspective, or a flat, even grid while it is orthographic | the camera | fourth in E11; tooltip "Perspective: far things look smaller. Click for a flat view (O)" or "Flat view (orthographic): parallel edges stay parallel. Click for perspective (O)" |
| Display mode button, a box drawn in the current mode | the view | fifth and last in E11; tooltip with the current mode's name and what it shows; its menu, right under the button, lists "Shaded", "Shaded with edges", "Wireframe", "X-ray", the current one checked; View ▸ Display has the same list; "Shaded with edges" at first; each workspace keeps its own choice while the project is open, and the choice is not saved with the project |
| View label "Bottom (flipped on X)" | the camera | top centre of the viewport, beside the corner widget or at the bottom where there is no room, only in the bottom view |
| Front/back marker | the model's front direction | "FRONT" and "BACK" at the matching edges of the part, small letters without a box, only in the bottom view |
| Axis widget: a ring about 80 px across with balls on the axes, X red, Y green and Z blue, larger and lettered on the positive ends, smaller and paler on the negative ends | the camera, including any tilt | in place of E1 when the member chose it; turns with the model, the balls nearer the member drawn over the others |
| Corner widget switch, showing the other widget's picture | the member's setting | first in E11; tooltip "Show axes: drag them to turn the model freely" or "Show view cube: click a side to look at it"; one of E1 and E7 shows at a time; the choice follows the member to every project |
| Pan button, a hand | the navigation mode | second in E11; checked while on; tooltip "Pan: drag to move the view (Option + drag, Control + scroll)", with Alt and Ctrl on Windows and Linux |
| Orbit button, turning arrows | the navigation mode | third in E11; checked while on; tooltip "Orbit: drag to turn the view, also over the model; clicks select nothing (Option + scroll)", with Alt on Windows and Linux |
| Icon row: E8, E9, E10, E2 and E3 side by side in one row, pictures without words | - | directly under E1 or E7 and centred on it; each button 24 × 24 px at 100 % (larger with the interface scale); no frame or background until it is pointed at, focused or on |
| Ground grid | the camera and the project's units | on the Top plane (XY) behind the bodies, 1 px lines in the grid colour, the lines through the origin in the axis red (X) and green (Y) at half strength; the step is the smallest of the project's unit steps that keeps lines at least 20 px apart where the view looks at the plane, as the sketch grid does; it fades out over the outer quarter of its extent and while the view looks within 10° of along the plane |
| View menu item "Show grid" | the member's setting | checked at first; no button in the viewport |
| View menu items "Realistic", "Show print colours", "Show materials" | the body appearances | one look at a time; the current one is checked |
| View menu item "Bring into view", key Shift+F | the chosen steps, else the selection, else the whole model | right after "Zoom to fit"; no button in the viewport |

</div>

**Entry and exit.**

- entry: always visible in the viewport
- middle-drag orbits, Shift+middle-drag pans; "Navigation" in DLG-SHELL-03 offers Fusion style instead, where middle-drag pans and Shift+middle-drag orbits
- 1 front, 2 top, 3 right, 4 isometric, 5 back, 6 bottom, 7 left
- O switches perspective and orthographic; in a sketch O is the Offset tool
- hovering highlights in light blue with a thin outline; a click selects with a blue, thicker outline; Shift adds; double-click takes the tangent chain or the whole body; Shift + drag draws the selection box (I16): left to right it selects what is inside the box, right to left also what it crosses, replacing the selection; the box gesture is provisional, to be decided again with testers (SRC-41)
- choosing a display mode or look keeps the camera and the selection; in "Wireframe" and "X-ray" a click takes what is in front, the next click at the same place what is behind it, and after the last one the first again
- Shift+Z, or "Zoom to fit" in the "View" menu → frames the selection, for a chosen step what it drew or changed (I17), or the whole model when nothing is selected, filling the viewport; the menu also lists the seven views, "Perspective" and "Bring into view" (E14)
- scrolling, the same in both styles: a plain wheel notch up or down, or a two-finger drag that begins mostly up or down, zooms at the pointer; a two-finger drag that begins mostly sideways pans, following the fingers in both directions until it and its momentum end, and a sideways wheel notch (a tilt wheel, or Shift + wheel on macOS) pans sideways; with Option (Alt on Windows and Linux) held it orbits, keeping the model upright; with Control held it pans; a pinch zooms at the pointer
- Option (Alt) + left-drag pans, in both styles, also with Shift held and while E9 or E10 is on, keeping the point under the pointer under it; Option + left click without a drag selects as a plain click does
- dragging E7 turns the model freely like a ball in the hand, about the point in the middle of the view: any direction, the horizon may tilt and the model may turn over (S5); along the ring only the horizon tilts; a drag that begins on a ball turns the model too, once the pointer has moved 4 px, so a shaking hand still clicks (I11)
- clicking a ball of E7 turns to the view from that side, upright, as the cube faces do: X right, −X left, −Y front, Y back, Z top, −Z bottom
- clicking E8 swaps E1 and E7; the choice is saved for the member at once
- clicking E9 or E10 turns its mode on and the other off (S6); clicking it again, Esc, or starting a tool ends it
- resting the pointer on a button of E11, or reaching it with Tab, shows its tooltip: what it does and its key or gesture; a key that means something else at the moment, as O in a sketch, is left out
- View ▸ Show grid turns E12 off and on at once; the choice is saved for the member and holds in every project they open
- a left drag with no key held turns the view as the orbit of I2 does, in both styles, once the pointer has moved the system's drag distance; a press that moves less is a click (I5); it starts wherever the pointer is, over the model or empty space, except on what takes the press first: the corner widget and E11, a tool's handle, and in an open sketch its shapes, which a drag moves; in a project that has at least one step, with nothing selected and no tool on, the hint bar says "Click to select · Drag to turn the view · Option + drag to move it · Shift + drag for a box", with Alt on Windows and Linux
- choosing a step — a click or the arrow keys in the history bar (SCR-MODEL-02.I1), Roll back to here in its menu, its row in the model tree (SCR-MODEL-01.I2), or dragging the rollback bar to just after it — brings what the step drew or changed into view (S8) once its shape shows: a sketch's curves, the faces a feature made or changed; the part's bodies when the step has none (failed, not built, suppressed); all of them for several steps chosen together, the part for a part's row, the finished part after Roll to end; nothing moves when the middle of that area is already within 15 % of the viewport's width and height of the middle and the area fits with the margin; hovering a step, or a click that only changes the Split view's left side, moves nothing; a drag, scroll or key that moves the view stops the glide where it is; "Bring a chosen step into view" in Settings (DLG-SHELL-03.E7), on at first, turns it off
- Shift+F, or View ▸ Bring into view (E14) → S8 for the chosen steps, else for the selection, else for the whole model, even when the area is already near the middle

### SCR-SHELL-07 Section view panel { #scr-shell-07 }

**Kind:** — · **Use cases:** [UC-SHELL-04](#uc-shell-04) · **Status:** draft

**Purpose.** A slice through the view for checking walls, lips and clearances. It is a way of looking, not a feature: nothing joins the history, and exports and the picture of the project are unaffected. The hatching means colour is not the only cue for cut material. Arrow-key steps are assumed. The picture shows the chip E6 together with the panel so that both can be seen; in the app the chip is there only while the panel is closed. Only bodies are cut: sketches, grids and previews of a tool are drawn whole.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "Gridfinity bins — HackCAD", id: "SCR-SHELL-07", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Saved", units: "mm · 0.01", hint: "Drag the arrow, or type an offset") tools: {
  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Shell"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Baseplate") { ProcessChip(process: "print") }
        TreeWidgetItem("Bin 2 × 1") { ProcessChip(process: "print") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Gridfinity") }
} viewport: {
  ZStack(alignment: .top) {
    VStack { Viewport(picture: "SCR-SHELL-07/viewport.svg", cube: "shared/cube-iso.svg") }.id("E2").ref("F-VIEW-3.AC1")
    HStack(spacing: 6) { Text("Section on").bold().padding(5).background(.surface).border(.blue).cornerRadius(10).id("E6"); Callout(6) }.padding(10)
  }
} right: {
  Label("Section view").bold()
  VBoxLayout(spacing: 12) {
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { Label("Plane"); Callout(1) }
      GridLayout(columns: 2, spacing: 6) { PushButton("Front", checked: true); PushButton("Top"); PushButton("Right"); PushButton("Pick a face") }
    }
    .id("E1")
    HStack(spacing: 8) { Label("Offset"); LineEdit("20.75 mm").state(.focused).id("E3").ref("F-VIEW-3.AC2"); Callout(3) }
    HStack(spacing: 8) { PushButton("Flip").id("E4"); Callout(4); Spacer() }
    Spacer()
    HStack(spacing: 8) { Spacer(); Callout(5); HStack(spacing: 8) { PushButton("Close section"); PushButton("Done", default: true) }.id("E5").ref("F-VIEW-3.AC3") }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Sketch: profile"); Step(label: "Bin body"); Step(label: "Shell 1"); Step(label: "Divider"); RollbackBar()
}
```

**States.**

- state cutting: → cut faces are filled in the body's colour with diagonal hatching; everything in front of the plane is hidden, and cannot be pointed at or clicked
- state plane misses the model: → the panel says "The plane doesn't touch the model" and the model stays whole; not while the plane lies in the picked face
- state curved face picked: → the panel says "Pick a flat face"; the plane does not change

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| "Plane" choices "Front", "Top", "Right", "Pick a face" | origin planes or a flat face | starts on the plane most square to the view, through the middle of the model; after "Pick a face" the panel asks "Click a flat face of the model", and the plane stays where that face was, also when the model changes |
| Section plane in the viewport with an arrow | the offset | a translucent rectangle with a dashed outline, a little larger than the model; dragging the arrow moves it, and its label shows the offset; hidden while the panel is closed |
| "Offset" field | the plane's distance from its start | follows the drag; accepts typed values and units; a positive offset goes away from the eye, and into the body from a picked face |
| "Flip" button | — | shows the other half |
| "Done" and "Close section" buttons | — | "Done" keeps the slice and closes the panel; "Close section" restores the whole view |
| "Section on" chip at the top of the viewport | the view state | shown while a slice is active and the panel is closed; a click reopens the panel, where "Close section" is |

</div>

**Entry and exit.**

- entry: View ▸ Section, or "Section" in command search; not available without a body, with the reason "There is no body to cut yet"
- dragging E2 updates the slice continuously
- Esc closes the panel and removes the slice, as "Close section" does; opening a project does too
- starting a tool or changing to another workspace closes the panel and keeps the slice, as "Done" does

### SCR-SHELL-08 Status block { #scr-shell-08 }

**Kind:** — · **Use cases:** [UC-SHELL-05](#uc-shell-05) · **Status:** draft

**Purpose.**

The one home for anything unusual about the view. It sits in the lower-right corner, where other overlays (the history preview, a tool's picture) stack above it, so the toolbar and the middle of the model stay free. Later areas add their own counts, such as unmade connections on a proto board.

**As built.** E1 to E3 and E5 are built. E4 and the "2 free" in E1 are not counted yet (#105), so the mockup shows more than the app does today. The dashed line of the pill is whole while the pointer or the keys are on it.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "retro handheld — HackCAD", id: "SCR-SHELL-08", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "Electronics", saved: "Saved", units: "mm · 0.01", hint: "Click the first corner") tools: {
  ToolButton("Line"); ToolButton("Rectangle", checked: true); ToolButton("Circle"); ToolButton("Arc"); ToolButton("Slot"); ToolButton("Polygon"); ToolButton("Ellipse"); ToolButton("Spline"); ToolButton("Text")
  Separator()
  ToolButton("Project"); ToolButton("Offset"); ToolButton("Trim"); ToolButton("Fillet"); ToolButton("Mirror"); ToolButton("Sketch pattern"); ToolButton("Construction")
  Separator()
  ToolButton("Dimension"); ToolButton("Constrain ▾")
  Spacer()
  PushButton("✓ Finish sketch").border(.green)
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Case, front shell") { ProcessChip(process: "print") }
        TreeWidgetItem("Case, back shell") { ProcessChip(process: "print") }
        TreeWidgetItem("Main board", expanded: true) { TreeWidgetItem("Board outline").selected() }
        TreeWidgetItem("Display") { ProcessChip(process: "bought") }
        TreeWidgetItem("Pi Zero") { ProcessChip(process: "bought") }
        TreeWidgetItem("LiPo") { ProcessChip(process: "bought") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Modules"); ListWidgetItem("Connectors"); ListWidgetItem("Hardware") }
} viewport: {
  ZStack(alignment: .topLeading) {
    Viewport(picture: "SCR-SHELL-08/viewport.svg")
    At(x: 452, y: 424) {
      VStack(alignment: .trailing, spacing: 8) {
        VStack(alignment: .leading, spacing: 7) {
          VStack(alignment: .leading, spacing: 5) {
            HStack(spacing: 8) { Text("References").bold(); Callout(2) }
            HStack(spacing: 6) {
              VStack(alignment: .leading, spacing: 1) { Text("Case openings"); Text("Case, front shell · linked").font(.caption).foregroundStyle(.secondary) }
              Spacer()
              HStack(spacing: 4) { PushButton("", systemImage: "eye"); PushButton("Copy into sketch"); PushButton("Remove") }.id("E3"); Callout(3)
            }
            HStack(spacing: 6) {
              VStack(alignment: .leading, spacing: 1) { Text("Button grid"); Text("Case, front shell · linked").font(.caption).foregroundStyle(.secondary) }
              Spacer()
              HStack(spacing: 4) { PushButton("", systemImage: "eye"); PushButton("Copy into sketch"); PushButton("Remove") }.padding(.trailing, 30)
            }
          }
          .id("E2").ref("F-VIEW-5.AC2")
          Separator()
          HStack(spacing: 8) { Text("Free parts").bold(); Link("Pi Zero", destination: "#"); Link("LiPo", destination: "#"); Callout(4) }.id("E4").ref("F-VIEW-5.AC3")
          Separator()
          HStack(spacing: 8) { VStack(alignment: .leading, spacing: 1) { Text("See-through").bold(); Text("Parts in front are see-through: 1"); Text("Case, front shell").font(.caption).foregroundStyle(.secondary) }.id("E5").ref("F-VIEW-4.AC1"); Callout(5) }
        }
        .padding(8).frame(width: 440).background(.surface).border(.separator).cornerRadius(4)
        HStack(spacing: 8) { Callout(1); Image("SCR-SHELL-08/pill.svg").resizable().frame(width: 112, height: 28).id("E1").ref("F-VIEW-5.AC1") }
      }
    }
  }
  .frame(maxWidth: .infinity, maxHeight: .infinity)
} right: {
  Label("Properties")
  VBoxLayout(spacing: 10) {
    FormLayout { FormRow("Width:") { LineEdit("") }; FormRow("Height:") { LineEdit("") } }
    Spacer()
    HBoxLayout(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("OK", default: true) }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Front shell"); Step(label: "Back shell"); Step(label: "Board outline", state: "active"); RollbackBar()
}
```

**States.**

- state nothing to report: all counts are zero and nothing is see-through → no block
- state collapsed: → only E1
- state expanded: → E2 to E5 above E1; empty lists are left out
- state hidden reference: → its row is grey with a closed eye and it still counts in E1

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Pill, such as "2 REF · 2 free" | counts from the view | dashed outline; lower-right corner of the viewport; parts with a count of zero are left out |
| "References" list | the reference overlays | name, source and "linked" per row, "Source lost" when its source is gone, or "Library part" for the shape of a part, which is linked to nothing; a list too long for the room above E1 scrolls |
| Row actions: an eye that hides or shows it, "Copy into sketch", "Remove" | — | references are listed only while their sketch is open, so all three can always be used |
| "Free parts" list | parts not fully placed | a click selects the part. Free parts are not counted yet, so the list and "free" in E1 are not there (#105) |
| "See-through" line | the view | "Parts in front are see-through: 1" with their number, and under it their names, at most 12 and then "3 more", while that is active; E1 says "1 see-through" |

</div>

**Entry and exit.**

- entry: a click on E1, B, or View ▸ View status; without a list there is nothing to open and the menu item is grey
- B, a click on E1, a change of tool, or the pointer leaving the block for 150 ms collapses it
- the state the member last chose with I1 or B is used when a project opens; a collapse by I2's pointer or tool does not change it
- "Remove" acts at once and can be undone
- a click on a see-through part picks the selected part when that lies behind it, else the see-through part; parts turn see-through in Model and Assembly, in the two shaded display modes only

### SCR-SHELL-09 Appearance panel { #scr-shell-09 }

**Kind:** — · **Use cases:** [UC-SHELL-07](#uc-shell-07) · **Status:** draft

**Purpose.** Where a member gives bodies a realistic look. The grain arrow is the same one the woodworking tools record on the part, so turning it here also changes the direction in the cut list.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "coffee table — HackCAD", id: "SCR-SHELL-09", device: .wide)

AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", selected: "5 parts selected", hint: "Drag a board's grain arrow to turn the grain") tools: {
  ToolButton("Appearance", checked: true); ToolButton("Cut list"); ToolButton("Lumber order"); ToolButton("Plans"); ToolButton("BOM")
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Leg × 4") { ProcessChip(process: "cut") }
        TreeWidgetItem("Apron × 4") { ProcessChip(process: "cut", on: true) }.selected()
        TreeWidgetItem("Top") { ProcessChip(process: "cut", on: true) }.selected()
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Lumber"); ListWidgetItem("Sheet goods"); ListWidgetItem("Hardware") }
} viewport: {
  VStack { Viewport(picture: "SCR-SHELL-09/viewport.svg", cube: "shared/cube-iso.svg") }.id("E3").ref("F-VIEW-6.AC1")
} right: {
  Label("Appearance").bold()
  VBoxLayout(alignment: .leading, spacing: 10) {
    HStack(spacing: 8) { Label("Applies to"); Text("Top and 4 aprons").bold().id("E2"); Callout(2) }
    VStack(alignment: .leading, spacing: 8) {
      HStack(spacing: 8) { Text("Wood").font(.headline); Callout(1) }
      HStack(spacing: 4) { Swatch(color: "#75482a", name: "Walnut", current: true); Swatch(color: "#e0c48c", name: "Maple"); Swatch(color: "#c69a5e", name: "Oak") }
      Text("Metal").font(.headline)
      HStack(spacing: 4) { Swatch(color: "#c9ced3", name: "Aluminium"); Swatch(color: "#8b9299", name: "Steel"); Swatch(color: "#d1a93f", name: "Brass") }
      Text("Translucent").font(.headline)
      HStack(spacing: 4) { Swatch(color: "#dfeef5", name: "PETG translucent", width: 124) }
      Text("Glowing").font(.headline)
      HStack(spacing: 4) { Swatch(color: "#ffe9a8", name: "Warm white", current: true); Swatch(color: "#ff6b5e", name: "Red") }
      HStack(spacing: 8) { Label("Brightness"); LineEdit("60 %"); Label("Colour"); LineEdit("Warm white"); Callout(4) }.id("E4")
    }
    .id("E1")
    Spacer()
  }
  .padding(4).frame(maxHeight: .infinity)
} history: {
  Step(label: "Top"); Step(label: "Aprons"); Step(label: "Legs"); Step(label: "Mortise and tenon"); RollbackBar()
}
```

**States.**

- state nothing selected: → "Select one or more bodies to change how they look"
- state mixed selection: the bodies have different looks → "Mixed"; choosing a swatch sets all of them
- state print colours showing: → "You're seeing print colours" with "Show materials"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Swatch groups "Wood", "Metal", "Translucent", "Glowing" | the built-in appearances | such as "Walnut", "Maple", "PETG translucent"; a swatch and a name each |
| "Applies to" line | the selection | such as "Top and 4 aprons" |
| Grain arrow on the selected board | the part's grain direction | drag an end to turn it; snaps to the board's edges |
| "Brightness" and "Colour" fields | a glowing appearance | shown only for "Glowing" |

</div>

**Entry and exit.**

- entry: "Appearance" on the toolbar, or a body's right-click menu
- a click on a swatch applies it at once; it can be undone

### SCR-SHELL-10 Measure panel { #scr-shell-10 }

**Kind:** — · **Use cases:** [UC-SHELL-11](#uc-shell-11) · **Status:** draft

**Purpose.** A small panel that reads sizes from the model. Values look like reference dimensions, so they are not mistaken for numbers that drive the model. The exact strings, the Copy button and the Shift+M key are assumed; the reference guide gives the key as M, which is already Joint.

**Mockup.**

```mockitdown
import QtWidgets
import "hackcad/shell"
import "hackcad/help"
@Screen(title: "camera slider — HackCAD", id: "SCR-SHELL-10", device: .wide)

AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], type: "3D print", saved: "Saved", units: "mm · 0.01", selected: "2 edges", hint: "Click a point, edge or face") tools: {
  ToolButton("Parameters"); ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Mirror"); ToolButton("Insert part")
  Separator()
  ToolButton("Section"); ToolButton("Measure", checked: true)
} left: {
  Label("Model tree")
  TabWidget(selection: "Parts") {
    Tab("Parts") {
      TreeWidget {
        TreeWidgetItem("Base") { ProcessChip(process: "print") }
        TreeWidgetItem("Carriage") { ProcessChip(process: "print") }
        TreeWidgetItem("Rail") { ProcessChip(process: "bought") }
      }
    }
    Tab("Sketches") { Label("") }
  }
  .frame(maxHeight: .infinity)
  Label("Library")
  ListWidget { ListWidgetItem("Hardware"); ListWidgetItem("Motion") }
} viewport: {
  VStack { Viewport(picture: "SCR-SHELL-10/viewport.svg", cube: "shared/cube-iso.svg") }.id("E5").ref("F-VIEW-7.AC3")
} right: {
  Label("Measure").bold()
  VBoxLayout(alignment: .leading, spacing: 10) {
    VStack(alignment: .leading, spacing: 5) {
      HStack(spacing: 8) { Text("Picks").foregroundStyle(.secondary); Callout(1) }
      HStack { Text("1  Edge of Base"); Spacer(); ToolButton("✕") }.padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
      HStack { Text("2  Edge of Base"); Spacer(); ToolButton("✕") }.padding(4).frame(maxWidth: .infinity).background(.surface).border(.separator)
    }
    .frame(maxWidth: .infinity, alignment: .leading).id("E1")
    VStack(alignment: .leading, spacing: 2) {
      HStack(spacing: 8) { Text("Distance").foregroundStyle(.secondary); Callout(2) }
      HStack(spacing: 8) { Text("52.00 mm").font(.title); Spacer(); Callout(4); PushButton("Copy").id("E4").ref("F-VIEW-7.AC5") }
    }
    .frame(maxWidth: .infinity, alignment: .leading).id("E2")
    Separator()
    VStack(alignment: .leading, spacing: 6) {
      HStack(spacing: 8) { Text("More values").foregroundStyle(.secondary); Callout(3) }
      ValueRow(name: "Centre to centre", value: "60.00 mm")
      ValueRow(name: "Along X", value: "52.00 mm")
      ValueRow(name: "Along Y", value: "0.00 mm")
      ValueRow(name: "Along Z", value: "0.00 mm")
    }
    .frame(maxWidth: .infinity, alignment: .leading).id("E3").ref("F-VIEW-7.AC1")
    Spacer()
    HStack(spacing: 8) { Spacer(); Callout(6); HStack(spacing: 8) { PushButton("Clear"); PushButton("Done", default: true) }.id("E6") }
  }
  .padding(6).frame(maxHeight: .infinity)
} history: {
  Step(label: "Sketch: base"); Step(label: "Extrude 1"); Step(label: "Hole: bearing"); Step(label: "Holes: M8"); Step(label: "Holes: corners"); RollbackBar()
}
```

**States.**

- state empty: nothing picked → "Click a point, edge or face"
- state one pick: → its own size, and "Click a second thing to measure between them"
- state two picks: → the value between them
- state touching: the distance is 0 → "Touching", or "Overlapping" when the bodies share space
- state geometry gone: the model changed and a pick no longer exists → that pick is cleared and the panel says "The picked edge is gone"

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Pick list | the first and second pick, by name, such as "Edge of Base" | each has a clear button; the next click fills the first empty place |
| Main value | distance, angle, length or diameter, in the project's units | large; names what it is, such as "Distance" or "Diameter" |
| More values | along X, Y and Z; centre to centre; radius; the angle's other side | only those that apply to the picks |
| "Copy" button beside each value | the value with its unit | puts it on the clipboard |
| Measurement line in the viewport | the two nearest points, or the arc of the angle, with the value on a label | grey like a reference dimension; always drawn in front of the model |
| "Clear" and "Done" buttons | — | Clear empties both picks; Done closes the tool |

</div>

**Entry and exit.**

- entry: Measure in the toolbar's Check group, View ▸ Measure, "Measure" in command search, or Shift+M outside a sketch (in a sketch Shift+M is Midpoint)
- pointing at geometry highlights it; points are preferred to edges and edges to faces
- a click after two picks starts a new measurement with that pick
- clicking a picked thing again removes it
- Esc clears the picks; a second Esc closes the tool; in a narrow window, where the panel covers the view, the first Esc closes the panel, as everywhere in the window
- orbit, pan, zoom, section and display modes work while measuring

## UX requirements

### UXR-SHELL-001 One cycle for every tool { #uxr-shell-001 }

Members learn one cycle and it holds everywhere, from push-pull to a CAM pocket. Screens in other areas do not repeat these rules.

| | Statement |
|---|---|
| C1 | Every tool MUST follow select, preview, commit, with "OK" and "Cancel" in the same place in the properties panel. |
| C2 | A tool chosen with nothing selected MUST ask for the pick in the hint bar, not open an empty dialog. |
| C3 | A dashed, translucent preview MUST appear at the first input and follow every drag and keystroke. |
| C4 | Every drag MUST show its value beside the pointer; typing replaces it, Tab moves to the next field, and units and expressions are accepted. |
| C5 | Enter or "OK" MUST commit; Esc MUST cancel the tool, and a second Esc MUST clear the selection; a click on empty space MUST NOT commit. |
| C6 | Invalid input MUST turn the preview red with a one-line reason and MUST NOT open a dialog. |
| V1 | Each tool's acceptance script runs the cycle: no selection, preview, invalid value, Esc, then commit. |

### UXR-SHELL-002 Colour roles, never colour alone { #uxr-shell-002 }

Colour-blind members and printed screenshots must read the same as the colour screen. Purple text is always a parameter value; violet dashed lines are always a reference. An empty box or field is only its edge, so that edge is drawn stronger than the frames around groups of controls.

| | Statement |
|---|---|
| C1 | Colours MUST keep one meaning: blue accent for selection and active tool, light blue for hover, red for errors, amber for warnings and for editing an earlier step, green for valid, violet only for reference overlays, orange for what a step changed, neutral grey for reference objects. |
| C2 | Every colour state MUST also have its paired cue: thicker outline (selected), thin outline (hover), dashed edges (preview), warning triangle (error), exclamation circle (warning), check mark (valid), "REF" label and dashes (reference overlay), lock icon (reference object). |
| C3 | Text MUST have a contrast of at least 4.5:1 and geometry outlines at least 3:1 in every theme. |
| C4 | A value that comes from a parameter MUST be purple and show its name. |
| C5 | The edge of an enabled tick box, radio button or field MUST have a contrast of at least 3:1 to the ground it stands on, in every theme, with and without the keyboard focus. |
| V1 | Screenshots of each state in greyscale are still told apart; contrast is measured per theme. |

### UXR-SHELL-003 Keyboard map { #uxr-shell-003 }

The sources give some letters two meanings: M is Joint in the UX design and Measure in the reference guide, and Space, O, R and C differ inside a sketch. This map follows the UX design outside sketches and leaves the letters inside a sketch to the sketch design. M stays with Joint, and Measure gets Shift+M (assumed), so that no key has two meanings outside a sketch.

| | Statement |
|---|---|
| C1 | Single-letter keys MUST work whenever the viewport has the focus and MUST NOT act while a value field is being typed in. |
| C2 | Outside a sketch the keys MUST be: S sketch, E extrude or push-pull, R revolve, F fillet, C chamfer, H hole, P pattern, I insert part, M joint, D dimension, V split view, B status block, G guided mode, O projection, Shift+M measure, 1 to 7 standard views, W wire and J make jumper (Electronics). |
| C3 | Space MUST repeat the last tool, except that in a sketch with a selection it lists the valid constraints, in Test fit it plays or pauses the build order, and in the exploded view of an assembly it plays or reverses the explosion. |
| C4 | The app-wide keys MUST be: Enter commit, Esc cancel then clear, Tab next value field, Ctrl/Cmd+Z undo, Shift+Ctrl/Cmd+Z redo, Ctrl/Cmd+S save, Ctrl/Cmd+K command search, Ctrl/Cmd+E export, Ctrl/Cmd+1 to 5 workspaces, F1 help. |
| C5 | In a sketch, the sketch tools' own letters MUST take precedence over C2. |
| C6 | Every shortcut MUST show beside its command in menus, hover cards and command search. |
| V1 | A script presses each key in the model, in a sketch and in a value field and checks the command that runs. |

### UXR-SHELL-004 Size, density and motion { #uxr-shell-004 }

These sizes apply to every screen in every area.

Sizes are in points, relative to the system's own fonts, so that 13 pt on a Retina laptop is the same physical size as every other Mac app's buttons; device pixels would make the text shrink on dense screens. The interface scale (DLG-SHELL-03.E1) only ever enlarges from here. A tool that cannot be used yet is not faded to a pale grey that is hard to read (SRC-34): it uses the theme's secondary grey, has no hover, and says why on a pause.

| | Statement |
|---|---|
| C1 | The app MUST use the system font, with tabular figures for numbers, at these sizes at 100 % scale, given in points and never in device pixels so that they hold at any display density: body text and the names on buttons and tools at the system's standard control size (13 pt on macOS, the desktop's default on Windows and Linux) and never smaller; secondary text, such as a tool's description, 1.5 pt smaller than body text and never smaller than 11 pt on macOS or 8 pt on Windows and Linux; panel titles 2 pt larger than body text. |
| C2 | Viewport dimensions MUST be 12 px text on a halo. |
| C3 | The smallest supported window MUST be 1280 × 800, and side panels MUST collapse to icon rails below 1440 px at 100 % scale, and at a larger scale below as many times that width. |
| C4 | Hit targets MUST be at least 24 × 24 px. |
| C5 | Every focused control MUST show a visible focus ring. |
| C6 | When the system asks for reduced motion, camera moves MUST cut and playback MUST step. |
| C7 | The name of a tool or control that cannot be used at the moment MUST keep a text contrast of at least 4.5:1, the secondary grey of the theme, and MUST be told apart by more than its colour: it has no hover highlight and pausing on it gives the reason. |
| V1 | Layout tests at 1280 × 800, at 100 % and 200 %, in each theme, find nothing cut off or overlapping, and font checks at device pixel ratio 1 and 2 find the same point sizes. |

### UXR-SHELL-005 Units and values in fields { #uxr-shell-005 }

A fraction without spaces, such as 1-3/8, is a mixed number; with spaces, as in 1 - 3/8, it is a subtraction. The sources show only the first form, so the second half of this rule is assumed.

| | Statement |
|---|---|
| C1 | Values MUST show in the project's units: fractional inches to 1/32 (woodworking), millimetres (3D print, electronics), three decimals (machining). |
| C2 | Any unit typed MUST be accepted and converted, such as 25mm, 1-3/8, 1 3/8in and 0.75". |
| C3 | Hovering a value MUST show it in the other unit system. |
| C4 | Rounding for display MUST NOT change the stored value. |
| V1 | A 25 mm value in an inch project shows as 31/32, hovers as 25 mm, and is still 25 mm after a switch of units. |

### UXR-SHELL-006 Empty panels and recommendations explain themselves { #uxr-shell-006 }

These rules come from the patterns found in the tutorial reviews. Designs in other areas follow them without repeating them.

| | Statement |
|---|---|
| C1 | Every panel, tree and list MUST say what it is for when it is empty and offer the first action, such as "No parts yet · Drag stock from the library". |
| C2 | Every recommended value MUST have a one-line reason under it. |
| C3 | A craft or engineering term MUST have a one-line explanation on hover, with a picture where one helps. |
| C4 | Presets MUST lead with plain words, such as "Fine · Medium · Coarse", with the numbers still on screen. |
| C5 | A view, state or tool group that differs from the usual MUST be named by a visible control or label. |
| V1 | A walk through every panel of a new project finds no blank panel and no unexplained term. |

### UXR-SHELL-007 The lower-right corner holds overlays { #uxr-shell-007 }

One known place for overlays means members never hunt for them and the model stays visible.

| | Statement |
|---|---|
| C1 | Interactive overlays MUST sit in the viewport's lower-right corner and stack upwards: the status block at the bottom, then any preview. |
| C2 | Overlays MUST NOT cover the centre of the viewport, and the toolbar and sketch header MUST stay free of them. |
| V1 | With the status block open and a history preview showing at 1280 × 800, neither covers the viewport's centre or the other. |
