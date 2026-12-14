# Library rail, templates, gallery

## Use cases

### UC-LIB-01 Publish a part as a template { #uc-lib-01 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-LIB-01](#dlg-lib-01), [DLG-LIB-04](#dlg-lib-04), [SCR-LIB-01](#scr-lib-01) | [FL-LIB-02](#fl-lib-02) |

**Serves.** [F-LIB-3](../definition/features/lib.md#f-lib-3-publishing-sample-gallery-space-library) · **Satisfies.** F-LIB-3.AC1, F-LIB-3.AC2, F-LIB-3.AC3

**Goal.** Let others use a part at their own sizes without breaking it.

**Preconditions.**

1. The project is saved and the part has at least one parameter.

**Trigger.** The member clicks Library ▸ Publish as template.

**Main success scenario.**

1. The member picks the library and the shelf (DLG-LIB-01).
2. The member ticks the settings that others may change; the rest show a lock.
3. The member adds named sizes if wanted, and checks the snap points.
4. The member clicks Publish.
5. The admin opens the request, tries the part and approves it (DLG-LIB-04).
6. The part appears on the shelf with its picture and owner (SCR-LIB-01).

**Alternatives and exceptions.**

- **1a** My library is chosen → no approval: the part is available to the member at once.
- **3a** one of the sizes cannot be built → that row is red and Publish is off until it is corrected or removed.
- **4a** the network drive cannot be reached → "The space library is not reachable", with "Save to My library" and "Try again".
- **5a** the admin does not approve → the owner sees the reason on the part in My library.

**Postconditions and record.** The template is on the shelf with the open settings, the locked values, its owner and its version.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-LIB-02 Insert a part and join it { #uc-lib-02 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-LIB-01](#scr-lib-01), [SCR-LIB-02](#scr-lib-02) | [FL-LIB-01](#fl-lib-01) |

**Serves.** [F-LIB-1](../definition/features/lib.md#f-lib-1-built-in-library-and-templates), [F-LIB-2](../definition/features/lib.md#f-lib-2-insert-as-reference-part-or-footprint) · **Satisfies.** F-LIB-1.AC1, F-LIB-1.AC2, F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC3, F-LIB-2.AC5, F-LIB-2.AC6

**Goal.** A real part in the right place, with its holes cut where they are needed.

**Preconditions.**

1. A project is open in the Model or Assembly tab.

**Trigger.** The member opens the Library rail or presses I (SCR-LIB-01).

**Main success scenario.**

1. The member searches "NEMA 17" or opens a shelf.
2. The member picks a size and how to insert it: Reference, Part or Footprint (SCR-LIB-02).
3. The member drags the part onto a face; matching holes and faces light up, and with Footprint the cut shows as a ghost.
4. The member drops it; the most likely way to join is shown.
5. The member presses Enter; missing holes are cut and the part joins the project.

**Alternatives and exceptions.**

- **1a** nothing is found → "No match · Try Import STEP, or Reference box".
- **3a** nothing matches → the part lies on the face at the pointer.
- **4a** another way is wanted → Tab shows the next option, for example rotated by 90°.
- **4b** the part should not be joined → Esc keeps it where it was dropped, not joined.
- **5a** the host is too thin or has no material there → amber note "Two holes miss the part"; the part is still inserted.

**Postconditions and record.** The part is in the tree with its mode chip; a footprint's cut is a step in the history of the host.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-LIB-03 Publish and use a sample project { #uc-lib-03 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [DLG-LIB-02](#dlg-lib-02), [SCR-LIB-03](#scr-lib-03) | — |

**Serves.** [F-LIB-3](../definition/features/lib.md#f-lib-3-publishing-sample-gallery-space-library) · **Satisfies.** F-LIB-3.AC4

**Goal.** Give others a whole project to start from, or start from one.

**Preconditions.**

1. The project is saved.

**Trigger.** The member clicks Library ▸ Publish as sample project, or opens the start screen.

**Main success scenario.**

1. The member picks the gallery and ticks what goes along, such as the motion study and the pin map (DLG-LIB-02).
2. The member clicks Publish; the card appears in the gallery.
3. Another member clicks the card on the start screen (SCR-LIB-03) and then "Start from this".
4. A new project opens with a name based on the sample.

**Alternatives and exceptions.**

- **2a** the network drive cannot be reached → Publish is refused and nothing is written.
- **3a** the sample was made with a newer HackCAD → "Made with a newer version", and opening it follows the normal rules for newer files.

**Postconditions and record.** The sample is never changed by those who use it.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-LIB-04 Suggest a change to a shared part { #uc-lib-04 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-LIB-01](#scr-lib-01), [DLG-LIB-04](#dlg-lib-04) | — |

**Serves.** [F-LIB-3](../definition/features/lib.md#f-lib-3-publishing-sample-gallery-space-library) · **Satisfies.** F-LIB-3.AC6

**Goal.** Tell the owner about a better size or a mistake.

**Preconditions.**

1. The part is on a space shelf and has another owner.

**Trigger.** The member opens the part's card (SCR-LIB-01) and clicks Suggest change.

**Main success scenario.**

1. The member writes what should change, and attaches a changed copy if there is one.
2. The member clicks Send.
3. The owner sees the suggestion on the card and opens it (DLG-LIB-04).
4. The owner takes it over as a new version, or closes it with a reply.

**Alternatives and exceptions.**

- **1a** no text → Send is off.

**Postconditions and record.** The suggestion is kept with the part; the part itself changes only when its owner publishes a new version.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

### UC-LIB-05 Use a router base or measure a plate { #uc-lib-05 }

| Primary persona | Other actors | Release | Screens | Flow |
|---|---|---|---|---|
| All personas | — | — | [SCR-LIB-01](#scr-lib-01), [DLG-LIB-03](#dlg-lib-03) | — |

**Serves.** [F-LIB-1](../definition/features/lib.md#f-lib-1-built-in-library-and-templates) · **Satisfies.** F-LIB-1.AC4, F-LIB-1.AC5

**Goal.** The right holes for a router.

**Preconditions.**

1. A table top is being modelled.

**Trigger.** The member opens the Hardware shelf ▸ Router bases.

**Main success scenario.**

1. The member picks the model; its hole pattern and plate size are shown (SCR-LIB-01).
2. The member uses the pattern in the Hole tool or inserts the plate as a footprint.

**Alternatives and exceptions.**

- **1a** the model is not listed → "Measure from my plate" opens DLG-LIB-03.

**Postconditions and record.** The holes match the base; a measured plate is kept in My library.

**Gate.** _None, or: who decides, the evidence required first, what is recorded._

**Without the app.** _The equivalent `sio` command, skill or agent._

**UX requirements.** _To link._ · **Sources.** _To cite._

## Flows

### FL-LIB-01 Insert, snap and join { #fl-lib-01 }

Use case [UC-LIB-02](#uc-lib-02) · screens [SCR-LIB-01](#scr-lib-01), [SCR-LIB-02](#scr-lib-02)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Part picked from the library"])
  N2{"How is it inserted?"}
  N3["Drag the part; matching geometry lights up"]
  N4["Drag the part; the cut shows as a ghost"]
  N5{"Does something match?"}
  N6["Show the most likely way to join"]
  N7{"Accept?"}
  N8{"Footprint?"}
  N9["Cut the missing holes into the host"]
  N10["Leave the part where it was dropped, not joined"]
  N11(["Part in the tree with its mode chip"]):::done
  N1 --> N2
  N2 -- "Reference or Part" --> N3
  N2 -- "Footprint" --> N4
  N3 --> N5
  N4 --> N5
  N5 -- "yes" --> N6
  N5 -- "no" --> N10
  N6 --> N7
  N7 -- "Enter" --> N8
  N7 -- "Tab: next option" --> N6
  N7 -- "Esc" --> N10
  N8 -- "yes" --> N9
  N8 -- "no" --> N11
  N9 --> N11
  N10 --> N11
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** The proposal appears only after the drop, so it never gets in the way of the drag.

### FL-LIB-02 Publish and approve { #fl-lib-02 }

Use case [UC-LIB-01](#uc-lib-01) · screens [DLG-LIB-01](#dlg-lib-01), [DLG-LIB-04](#dlg-lib-04), [SCR-LIB-01](#scr-lib-01)

**Flow chart.**

```mermaid
flowchart TD
  N1(["Publish as template"])
  N2["Tick the open settings, add sizes, check snap points"]
  N3{"Do all sizes build?"}
  N4{"Which library?"}
  N5(["Available to the member at once"]):::done
  N6{"Does the space ask for approval?"}
  N7["The admin tries the part"]
  N8{"Approved?"}
  N9(["On the shelf for everyone, with picture and owner"]):::done
  N10(["Back to the owner with the reason"]):::done
  N1 --> N2
  N2 --> N3
  N3 -- "yes" --> N4
  N3 -- "no: correct the red rows" --> N2
  N4 -- "My library" --> N5
  N4 -- "Space library" --> N6
  N6 -- "yes" --> N7
  N6 -- "no" --> N9
  N7 --> N8
  N8 -- "yes" --> N9
  N8 -- "no" --> N10
  classDef gate fill:#1d1d1f,color:#fff,stroke:#1d1d1f
  classDef agent fill:#fff3d6,stroke:#f0c46b,color:#7a4b00
  classDef done fill:#ddf3e4,stroke:#1a7f37,color:#1a7f37
```

**Sequence.** _To draw, if the task crosses the app boundary._

**Notes.** Approval is on by default and is a setting of the space library.

## Screens

### DLG-LIB-01 Publish as template { #dlg-lib-01 }

**Kind:** — · **Use cases:** [UC-LIB-01](#uc-lib-01) · **Status:** draft

**Purpose.** The dialog asks what others may change; everything else is locked. All named sizes are built before anything is published.

**Mockup.** _To draw._

**States.**

- no parameters: "Add at least one parameter to let others change the size", with a link to Parameters; publishing with everything locked is possible.
- a size fails: the row is red with the failing step; Publish is off.
- the name exists on the shelf: the owner can publish a new version; other members must pick another name.
- library not writable: "You can't write to the space library · Save to My library".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Name, shelf and tags | fields | the shelf list comes from the chosen library. |
| Library | My library or the space's library | the space's name is shown. |
| Settings others can change | one row per parameter with a tick, a label, and an optional smallest and largest value | unticked ones show a lock. |
| Sizes | table of named rows | one column per ticked setting; each row is built in the background and gets a tick or a red mark. |
| Snap points | list with names | click a hole, axis or face in the viewport to add one. |
| Cuts into its host | steps picked as the footprint | optional. |
| Dimension source | field | "Measured by me" or a link. |
| Picture | taken from the current view | "Take again". |
| Publish | button | "Send for approval" when the space asks for approval. |

</div>

**Entry and exit.**

- entry: Library ▸ Publish as template, or Make template in the Parameters panel.

### DLG-LIB-02 Publish as sample project { #dlg-lib-02 }

**Kind:** — · **Use cases:** [UC-LIB-03](#uc-lib-03) · **Status:** draft

**Purpose.** Unlike a template, a sample takes the whole project, with its studies and pin map.

**Mockup.** _To draw._

**States.**

- unsaved changes: "Save the project first", with Save and continue.
- linked files outside the project: a list of the files; "A copy is included".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Title and description | fields | filled from the project. |
| Gallery | the space's gallery or My samples | — |
| Include | Motion study, Print plates, Pin map | only what the project has; ticked by default. |
| Picture | from the current view, or moving if the motion study is included | — |
| Publish | button | — |

</div>

**Entry and exit.**

- entry: Library ▸ Publish as sample project.

### DLG-LIB-03 Measure from my plate { #dlg-lib-03 }

**Kind:** — · **Use cases:** [UC-LIB-05](#uc-lib-05) · **Status:** draft

**Purpose.** A short guided form: which shape, which sizes, where the holes are. The result goes to My library as a normal part.

**Mockup.** _To draw._

**States.**

- incomplete: Save is off and the missing measure is named.
- holes outside the plate: the holes are red, "This hole is outside the plate".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Shape | Round or Rectangular | picture with numbered places to measure. |
| Size | diameter, or width, height and corner radius | — |
| Thickness | value | — |
| Holes | number, bolt-circle diameter or X and Y of each, hole size | "Measure from edge to edge of opposite holes" helps with the bolt circle. |
| Centre opening | diameter | optional. |
| Name | field | "My router plate". |
| Live picture | plate drawn to scale | the place to measure next is highlighted. |

</div>

**Entry and exit.**

- entry: Measure from my plate on the Router bases shelf.
- Tab moves through the measures in the order of the numbers in the picture.
- "Edge to edge" accepts the outer distance of two opposite holes and works out the bolt circle.

### DLG-LIB-04 Review a request or a suggestion { #dlg-lib-04 }

**Kind:** — · **Use cases:** [UC-LIB-01](#uc-lib-01), [UC-LIB-04](#uc-lib-04) · **Status:** draft

**Purpose.** The same dialog serves the admin of the space library and the owner of a part.

**Mockup.** _To draw._

**States.**

- empty: "Nothing to review".
- the part cannot be built here: red mark, and Approve is off.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Request list | parts waiting for approval (admin), suggestions on one's own parts (owner) | name, author, date. |
| Preview | the part with its open settings | can be turned and its settings tried. |
| What changed | for a new version | changed settings, sizes and values, old and new. |
| Approve, Return with reason | for the admin | the reason is required when returning. |
| Take over, Close with reply | for the owner of a suggestion | Take over opens the attached copy for editing. |

</div>

**Entry and exit.**

- entry: the badge on the Space chip in SCR-LIB-01.

### SCR-LIB-01 Library rail { #scr-lib-01 }

**Kind:** — · **Use cases:** [UC-LIB-01](#uc-lib-01), [UC-LIB-02](#uc-lib-02), [UC-LIB-04](#uc-lib-04), [UC-LIB-05](#uc-lib-05) · **Status:** draft

**Purpose.** The rail on the left holds every ready-made part. What is shown first depends on the project type, and nothing is out of reach: the search always covers all shelves.

**Mockup.** _To draw._

**States.**

- no results: "No match for 'nema 99' · Show all shelves · Import STEP · Reference box".
- shelf empty: "Nothing here yet · Publish a part to this shelf".
- search shows parts of other shelves: each result names its shelf.
- space library not reachable: a grey line "Space library offline · parts already used in projects still work" and Retry.
- waiting for approval: the owner's card says "Waiting for approval"; other members do not see it.

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Search box | top of the rail | finds names, sizes, tags and standards on all shelves; results from the project type's shelves come first. |
| Shelves | from the project type and the tool sets that are on | for 3D print: Hardware, Printer parts, Storage; Motion and Electronics with their tool sets; "All shelves" at the end. |
| Part card | picture, name, most used size | drag it into the viewport, or click it to open its details. |
| Details | size list, settings, "Dimensions from …" with a link, and the insert choice | — |
| Check note | under the source | "Check against the maker's datasheet before you cut." |
| Owner line | on shared parts | "Shared by Ana", with Suggest change. |
| Measure from my plate | button on the Router bases shelf | opens DLG-LIB-03. |
| My library / Space / Built-in | filter chips | all on by default. |

</div>

**Entry and exit.**

- entry: I, or a click on the rail; below 1440 px window width the rail is an icon strip that opens over the viewport.
- typing filters after each key; Enter opens the first result.
- drag a card into the viewport or onto a face → SCR-LIB-02.
- double-click a card → the part is placed at the origin, or on the selected face.

### SCR-LIB-02 Insert and join panel { #scr-lib-02 }

**Kind:** — · **Use cases:** [UC-LIB-02](#uc-lib-02) · **Status:** draft

**Purpose.** The panel appears while a library part is being placed and again when an inserted part is selected. The mode chip keeps the choice visible in the tree.

**Mockup.** _To draw._

**States.**

- dragging over nothing: the part follows the pointer on the ground plane.
- matched: part and target light up in the same colour, with a line between them.
- nothing to cut: "Two holes miss the part"; amber, and Enter still works.
- reference: the part is grey and see-through with a lock icon.
- not joined: the part's row says "free".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Size | list from the part's size table | the most used size in the space is preselected. |
| Settings | the part's open settings | "Length = rail_len"; locked ones are shown with a lock. |
| Insert as | Reference, Part, Footprint | one line explains the choice: "Footprint: cuts its holes into the part it sits on". |
| Snap marks | in the viewport | small frames on the part's connectors, and highlights on matching holes, axes and faces. |
| Ghost cut | Footprint only | red-tinted ghost of the material that will be removed, follows the drag. |
| Join proposal | chip beside the part after the drop | "Fixed: flange on this face, shaft in this hole · Enter · Tab for next". |
| Holes in | list of hosts | Footprint only; the touched body is ticked. |
| Mode chip | on the part's row in the tree | Footprint, Part or Reference; click to change it. |
| Travel envelope | switch on machine references | shows the space in which the machine moves. |

</div>

**Entry and exit.**

- entry: dragging a card from SCR-LIB-01.
- Enter accepts, Tab shows the next option, Shift+Tab the one before, Esc leaves the part where it is, and a second Esc removes it.
- changing the mode later adds or removes the cut and the parts-list entry.
- moving the part moves its cut.

### SCR-LIB-03 Sample gallery on the start screen { #scr-lib-03 }

**Kind:** — · **Use cases:** [UC-LIB-03](#uc-lib-03) · **Status:** draft

**Purpose.** The gallery is one part of the start screen. It shows whole projects to learn from.

**Mockup.** _To draw._

**States.**

- no samples: "No samples yet · Publish a project from Library ▸ Publish as sample project".
- space library offline: only the built-in samples, with "Space samples are offline".

**Elements.**

<div class="hp-elements" markdown>

| Element | Content source | Behaviour |
|---|---|---|
| Sample cards | samples of the space and of HackCAD | picture (moving for a project with a motion study), title, owner, project type. |
| Type filter | All, Woodworking, 3D print, Electronics, Machining | All by default. |
| Sample details | after a click on a card | what is included, size, owner, and "Start from this". |

</div>

**Entry and exit.**

- "Start from this" creates a new, unsaved project; the sample stays as it is.
- with reduced motion switched on in the operating system, moving pictures stand still.

## UX requirements

### UXR-LIB-001 Sizes always name their source { #uxr-lib-001 }

A wrong hole pattern is noticed only after cutting. Naming the source is cheaper than a ruined panel.

| | Statement |
|---|---|
| C1 | Every library part MUST show where its dimensions come from before it is inserted. |
| C2 | The reminder to check the maker's datasheet MUST be visible on the details of every bought part. |
| C3 | A part without a stated source MUST say "Source not stated" and MUST NOT look like a checked one. |
| V1 | A script opens the details of every built-in part and finds a source and the reminder. |

### UXR-LIB-002 The insert mode is always visible { #uxr-lib-002 }

Members could not tell why a part was missing from the parts list. The chip answers that where they look first.

| | Statement |
|---|---|
| C1 | Every inserted part MUST show its mode (Footprint, Part or Reference) as a chip on its tree row. |
| C2 | References MUST be drawn grey and see-through with a lock icon, in every workspace. |
| C3 | The explanation of a mode MUST say whether the part appears in the parts list and in exports. |
| V1 | The same part inserted in the three modes can be told apart in the tree and in a greyscale screenshot. |
