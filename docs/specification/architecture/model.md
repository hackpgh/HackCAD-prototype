---
title: "Data model"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: ARCH.2
---

# Data model

What a HackCAD document holds.

```mermaid
erDiagram
  Componentinstance {
    string id PK
    SourceRef source
    string size
    enum mode
    Transform transform
    bool grounded
    list_PartConstraint_ placement
    bool hidden
    string name
    bool loose
  }
  Joint {
    string id PK
    enum type
    End still
    End moving
    Transform offset
    map limits
    map values
    bool automatic
  }
  Body {
    string id PK
    string name
    string colour
    int filamentSlot
    list faceSlots
    string appearance
    bool visible
    int quantity
    string process
    direction down
  }
  Machineprofile {
    string id PK
    string name
    Size travel
    map maxFeed
    map spindle
    enum fileMode
    bool bitsetter
    bool probe
    map template
    enum owner
    enum spindle_control
    bool tapping
    map axes
    enum zRemeasure
    enum units
    map origins
    enum airCut
  }
  Jobsetupandoperation {
    string id PK
    string name
    map blank
    list_Setup_ setups
    enum setup_flip
    map zero
    list_Pin_ setup_pins
    list_Operation_ setup_operations
    enum operation_type
    list_PersistentRef_ operation_geometry
    map operation_settings
    bool operation_on
    string operation_tool
    enum material
    list_map_ tools
    map operation_need
    map heightField
  }
  Cuttingtool {
    string id PK
    string name
    enum type
    decimal diameter
    map geometry
    enum flute
    map cutting
    bool inDrawer
    int number
    string drawer
    map source
  }
  Document {
    string id PK
    int formatVersion
    string appVersion
    string name
    string projectType
    list_enum_ toolSets
    enum units
    map properties
    string printerProfile
    list_LinkedFile_ linkedFiles
    string basedOn
    int namingVersion
    map_string geometry
    map machine
    map print
    map stock
    map nextStock
    map laidStock
    list_id_ buildOrder
    map cutList
    map planSet
    list_map_ faceMarks
  }
  Drawingsheet {
    string id PK
    enum size
    enum projection
    enum template
    list_View_ views
    list_Dimension_ dimensions
    string name
    bool portrait
    number scale
    list_HoleTable_ holeTables
    map cells
    string drawnBy
    date changed
    bool depthHintOff
    list_PartID_ parts
    list_map_ frames
  }
  Electronicpartandnet {
    string id PK
    string value
    list_Pin_ pins
    map ratings
    list_Net_ nets
    string body
    list_Wire_ wires
    Placement schematic
    string prefix
    string library
    map names
  }
  Boardandbreadboardlayout {
    string id PK
    enum type
    OutlineRef outline
    int layers
    list_Placement_ placements
    list_Trace_ traces
    list_BoardWire_ wires
    list_HolePair_ bridges
    list_Hole_ cuts
    map rules
    map link
    map size
    string netlist
    number thickness
    list_Hole_ holes
    list_Area_ keepOuts
    map rails
  }
  Feature {
    string id PK
    string type
    string name
    list_PersistentRef_ inputs
    map params
    bool suppressed
    object condition
    MachiningIntent machining
    id group
    id of
    map tolerances
  }
  Librarycomponent {
    string id PK
    string version
    string shelf
    enum origin
    list_string_ exposed
    list_Row_ sizes
    list_Connector_ connectors
    list_Cut_ footprint
    map metadata
    map electronic
    integer format
    string name
    map machine
    map counts
    enum top
    map mount
  }
  Spacelibraryrecords {
    askForApproval setting
    Request request
    list_Part_ earlier
    Suggestion suggestion
    Sample sample
    Sample sampleRequest
  }
  Motionlinkandstudy {
    string id PK
    enum kind
    enum linkType
    map sizes
    number speed
    enum study_kind
    list_map_ study_plots
    boolean study_references
    boolean reverse
    list_number_ offsets
    map motor
    boolean study_collisions
    string study_mate
    list_map_ study_rows
  }
  Part {
    string id PK
    string name
    enum process
    enum grain
    int historyMarker
    int quantity
  }
  Parameter {
    string name PK
    string expression
    enum kind
    enum scope
    string note
    boolean exposed
  }
  Parametersetandvariant {
    list_ParameterID_ columns
    list_Row_ rows
  }
  Printerprofileandplate {
    string id PK
    string name
    Size buildVolume
    int slots
    decimal nozzle
    map clearances
    decimal overhangLimit
    enum slicer
    Packing packing
    map sources
    enum owner
  }
  Sketch {
    string id PK
    Attachment attachment
    list_SketchEntity_ entities
    list_Constraint_ constraints
    enum use_mode
    Placement use_placement
    list_Overlay_ overlays
    Plane lastPlane
    FaceReference onto
    int lastEntity
    int lastConstraint
    Point2 origin
    list_Polygon_ polygons
    int lastOverlay
    list_Pattern_ patterns
    int lastPattern
  }
  Stockmaterial {
    string id PK
    string material
    enum form
    Size nominal
    Size actual
    bool grain
    string grade
    decimal unitCost
    enum owner
    string source
    string note
    string sold
    object milled
    Size library
    list alloys
    enum unit
  }
  Componentinstance ||--|o Componentinstance : "parent"
  Joint ||--|| Componentinstance : "still"
  Joint ||--|| Componentinstance : "moving"
  Joint ||--|o Sketch : "interfaceSketch"
  Joint ||--|o Componentinstance : "parent"
  Jobsetupandoperation ||--|| Machineprofile : "machine"
  Jobsetupandoperation ||--|o Stockmaterial : "stock"
  Jobsetupandoperation ||--o{ Cuttingtool : "tools"
  Jobsetupandoperation ||--|| Part : "body"
  Jobsetupandoperation ||--|o Boardandbreadboardlayout : "board"
  Document ||--o{ Parameter : "parameters"
  Document ||--|o Parametersetandvariant : "variants"
  Document ||--o{ Part : "parts"
  Document ||--o{ Componentinstance : "instances"
  Document ||--o{ Joint : "joints"
  Document ||--o{ Motionlinkandstudy : "motion"
  Document ||--o{ Drawingsheet : "drawings"
  Document ||--o{ Jobsetupandoperation : "jobs"
  Document ||--o{ Librarycomponent : "librarySnapshots"
  Document ||--o{ Electronicpartandnet : "netlist"
  Document ||--o{ Boardandbreadboardlayout : "boards"
  Drawingsheet ||--o{ Part : "parts"
  Drawingsheet ||--o{ Componentinstance : "instances"
  Electronicpartandnet ||--|| Librarycomponent : "part"
  Boardandbreadboardlayout ||--o{ Electronicpartandnet : "parts"
  Boardandbreadboardlayout ||--|o Part : "body"
  Boardandbreadboardlayout ||--|o Boardandbreadboardlayout : "promotedFrom"
  Feature ||--o{ Sketch : "sketches"
  Librarycomponent ||--|| Part : "part"
  Spacelibraryrecords ||--o{ Librarycomponent : "part"
  Motionlinkandstudy ||--|{ Joint : "driver"
  Motionlinkandstudy ||--|o Joint : "driven"
  Part ||--o{ Feature : "features"
  Part ||--o{ Body : "bodies"
  Part ||--o{ Parameter : "parameters"
  Part ||--|o Stockmaterial : "stock"
  Parametersetandvariant ||--o{ Parameter : "parameters"
  Printerprofileandplate ||--o{ Body : "bodies"
  Sketch ||--|o Sketch : "source"
  Sketch ||--|o Joint : "ownerJoint"
```

#### M-DOC-1 — Document

One project, stored as one `.hackcad` file. It holds intent only: parameters, parts with their feature lists, assemblies, drawings, jobs and electronics. Shapes are rebuilt from it and are not part of it (SRC-15#p46), except the shapes that came from imported files, which have no recipe to rebuild them from and are kept as text. The project type is a starting point and can be changed later without changing the model.

**Level.** entity · **Realizes.** F-APP-1, F-TYPE-1, F-TYPE-3

| | Statement |
|---|---|
| F1 | id: string · key — stable for the life of the project |
| F2 | formatVersion: int — version of the file format, 2 in this HackCAD; older files are migrated on open and a newer one opens only after the member agrees |
| F3 | appVersion: string — HackCAD version that last saved the file |
| F4 | name: string · optional — what a project without a file is called, kept with its recovery data; once it has a file, the file name without its ending is the name everywhere |
| F5 | projectType: string — woodworking, print3d, electronics, machining, or the ID of a type a space added |
| F6 | toolSets: list<enum> · optional — extra groups turned on: motion, electronics, cnc, print3d, casting |
| F7 | units: enum — mm, in_fractions or in_decimals, the default for typing and display |
| F8 | properties: map · optional — author, material note, revision and other title-block fields |
| F9 | printerProfile: string · optional — the printer whose values fill the printer scope; its ID and name with a copy of the values, so that the project opens alike elsewhere |
| F10 | linkedFiles: list<LinkedFile> · optional — path, format (kicad_pcb or step), content hash and mapped IDs of each linked file; kept with the layout of the board it belongs to (M-ELEC-2.F11), not in a list of its own |
| F11 | basedOn: string — the built-in type that projectType is based on, used when this computer does not know projectType |
| F12 | namingVersion: int — the version of the rules by which faces and edges are named (`naming` in the manifest); stored names of an older rule are upgraded on open |
| F13 | geometry: map<string, string> · optional — the shapes and meshes that came from files, each as text under the SHA-256 of its content and kept once however many steps use it; only those a step still names are saved, and a step that names one that is not there or cannot be read says so (R-XCH-006 C8) |
| F14 | machine: map · optional — the machine that parts of a machining project are made on, with a copy of its values |
| F15 | print: map · optional — the filament of each slot, per body its slot, face slots, quantity, process and orientation, and the packed plates |
| F16 | stock: map · optional — the stock of the project, a copy with its ID, name and values (M-STOCK-1), from which new parts are made |
| F17 | nextStock: map · optional — what the parts drawn next are made from instead of the stock of the project |
| F18 | laidStock: map · optional — the sheet or board that lies at the origin and is no part |
| F19 | buildOrder: list<id> · optional — the bodies in the order in which they are put together, once a member changed it; an ID of a deleted body is passed over |
| F20 | cutList: map · optional — the waste in percent, the kerf in mm and whether the grain is kept, for the cut list, the order and the layout, once a member changed them |
| F21 | planSet: map · optional — the paper of the printed plans, the order of their sheets and those left out, once a member changed them |
| F22 | faceMarks: list<map> · optional — per face, by persistent name, its finish as Ra in micrometres when it is marked as machined and its datum letter when it is a datum |
| R1 | parameters: → M-PRM-1 (0..*) — project-scope named values |
| R2 | variants: → M-PRM-2 (0..1) — the table of variants |
| R3 | parts: → M-PART-1 (0..*) — every part made in the project |
| R4 | instances: → M-ASM-1 (0..*) — placed parts and sub-assemblies |
| R5 | joints: → M-ASM-2 (0..*) — how instances are held together |
| R6 | motion: → M-MOT-1 (0..*) — links, drives and studies |
| R7 | drawings: → M-DRW-1 (0..*) — sheets |
| R8 | jobs: → M-CAM-2 (0..*) — machining jobs |
| R9 | librarySnapshots: → M-LIB-1 (0..*) — copies of the templates used, so the file opens offline |
| R10 | netlist: → M-ELEC-1 (0..*) — the electronic parts and nets of the one project netlist |
| R11 | boards: → M-ELEC-2 (0..*) — boards, breadboards and other layouts of that netlist |
| I1 | Changing the project type MUST NOT change parts, features or parameters |
| I2 | IDs MUST be unique in the document and MUST NOT be reused |
| I3 | Fields unknown to the running version MUST be kept and saved back |

---

#### M-PART-1 — Part

Something that gets made or bought: a plate, a drawer front, a printed bracket. It is an ordered list of features that produces one or more bodies. Its fabrication process, not the project type, decides which tools, checks and exporters fit it, which is how one project can mix wood, laser-cut and printed parts (SRC-15#p46).

**Level.** entity · **Realizes.** F-FAB-1, F-FEAT-6, F-WOOD-2

| | Statement |
|---|---|
| F1 | id: string · key — for example part-3 |
| F2 | name: string — shown in the tree, cut list and BOM |
| F3 | process: enum — print, cut, laser, cnc, cast, bought or ref |
| F4 | grain: enum · optional — length or width, for a part cut from a stock; kept on the step `stock_cut` that the part starts with, when nobody picks one it is made with that of the stock, and a material without grain gets none |
| F5 | historyMarker: int · optional — how many features are active when the history is rolled back |
| F6 | quantity: int — copies to make, when not given by instances |
| R1 | features: → M-FEAT-1 (0..*) — in timeline order |
| R2 | bodies: → M-BODY-1 (0..*) — the solids the features produce |
| R3 | parameters: → M-PRM-1 (0..*) — part-scope values |
| R4 | stock: → M-STOCK-1 (0..1) — what it is cut from |
| I1 | A part with process ref MUST NOT appear in the BOM, cut list or exports |
| I2 | Feature order MUST respect references: a feature can only use results of earlier features |

---

#### M-BODY-1 — Body

One solid piece of a part. The document stores only what the user decided about it (name, colour, filament slot, material); its shape is computed. Colour and slot go into 3MF files and material into the BOM (SRC-15#p46).

**Level.** entity · **Realizes.** F-PRT-2, F-VIEW-6, F-FEAT-6

| | Statement |
|---|---|
| F1 | id: string · key — given by the feature that first made the body |
| F2 | name: string — for example Back shell |
| F3 | colour: string · optional — sRGB hex value |
| F4 | filamentSlot: int · optional — slot on the printer, starting at 1; kept with the project's print settings, not with the shape |
| F5 | faceSlots: list · optional — persistent face names with their slot, kept as F4 |
| F6 | appearance: string · optional — display material such as walnut, brushed aluminium or translucent white |
| F7 | visible: bool — shown in the viewport |
| F8 | quantity: int · optional — copies to print, 1 when absent |
| F9 | process: string · optional — how the body is made, when the member chose it at the chip of the body or a change of the project type kept it; absent when it is the one the body starts with (R-FAB-001) |
| F10 | down: direction · optional — the side chosen to lie on the bed |
| I1 | The shape of a body MUST NOT be stored in document.json |
| I2 | A filament slot MUST be between 1 and the number of slots of the chosen printer, or be reported |

---

#### M-FEAT-1 — Feature

One step in the history: a sketch, an extrude, a fillet, a joint cut. It stores its type, what it refers to and its settings. A tolerance of a size stands beside the settings and not in them, because no step computes with it. The ordered list of features is the timeline the user sees (SRC-15#p46). Modules add their own types, so the settings are checked against the schema of the type.

**Level.** entity · **Realizes.** F-HIST-1, F-HIST-2, F-HIST-4, F-FEAT-1, F-PRM-4

| | Statement |
|---|---|
| F1 | id: string · key — type and number, such as extrude-7; used in persistent names |
| F2 | type: string — a registered feature type |
| F3 | name: string — label in the history, editable |
| F4 | inputs: list<PersistentRef> — faces, edges, regions or bodies it uses; each is a generator path plus a tag, and the fingerprint `seen` of what the part looked like (geometry type, centre, direction, size, neighbour names, the diagonal of the bounding box and how many parts had the name), with which a lost or likely reference is told from a found one |
| F5 | params: map — each setting as a number, choice or expression |
| F6 | suppressed: bool — switched off by the user |
| F7 | condition: object · optional — the ID of a yes/no parameter and the wanted value, yes or no; the feature runs only while the parameter has that value, and a parameter with no value does not meet it |
| F8 | machining: MachiningIntent · optional — operation, tool, depth and side; also the marked-as-machined flag |
| F9 | group: id · optional — in `params` of a `joint`, the ID of the first of the joints that were made together and change together |
| F10 | of: id and role or drawer — in `params` of a `panel` or `slides`, the cabinet or drawers that the step belongs to and which part of them it is |
| F11 | tolerances: map · optional — by the name of a setting, or the ID of a rule of a sketch, how far that size may be off: the type (plusMinus, deviations, limits or fit), the upper and lower deviation as a value in mm or degrees with its formula, and the code of a fit; the geometry never reads it |
| R1 | sketches: → M-SKT-1 (0..*) — profiles it consumes |
| I1 | A suppressed feature, or one whose condition is not met, MUST pass its input through unchanged |
| I2 | An input MUST be stored as a persistent reference, never as an index into a shape |
| I3 | A failed feature MUST keep its settings and inputs so it can be repaired |

---

#### M-SKT-1 — Sketch

Flat geometry on a plane or face, held by constraints and dimensions. It is a feature type of its own (SRC-15#p47). A constraint carries its type, what it refers to, an optional value and whether it drives or only measures; its plain-words label is generated and not stored.

A sketch can be used again elsewhere in three ways: as a Copy, which is independent; Linked, which follows its source and cannot be edited there; or as a Reference overlay, which can be snapped to but is never exported. An interface sketch belongs to a joint and shapes both parts (SRC-15#p46, SRC-15#p48).

The attachment says what the sketch lies on, never where that is. While its face is lost, the sketch also keeps the plane it lay on last, so that it can be shown and found again. A projected sketch keeps the curved face it is meant for; the features that wrap or project the drawing use it.

The highest numbers ever given to an entity and to a constraint are saved when they are higher than any that is left, so that a number that was freed by a deletion is never given out again, also after the file is opened.

**Level.** entity · **Realizes.** F-SKT-12, F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-7, F-SKT-10, F-SKT-11

| | Statement |
|---|---|
| F1 | id: string · key — for example sketch-2 |
| F2 | attachment: Attachment — an origin plane with an optional offset, a datum plane, or the feature and persistent name of a face, with the touching point on a curved one; origin and axes follow from it and are not stored |
| F3 | entities: list<SketchEntity> — points, lines, arcs, circles, ellipses, splines and text, each with an ID; a copy in a pattern also has `pattern` — the ID of its pattern, the entity it is `of`, and its `place` as two step numbers; a projected entity also has `reference: true` and `source` — the step, the path of the two faces that meet in the edge, `hole` for a hole's name, and while the source is lost `lost: true` with `part`, and the fingerprint `seen` of what the edge looked like |
| F4 | constraints: list<Constraint> — id, type, entity references, value, driving or reference (`driving: false`, only measures), hidden mark, and where it applies: `locked` (the position that Lock position holds), `position` (the ID of the first rule of one Lock position action, which a member sees as one rule), `turned` (which of the four angles between two lines), `label` (where the label of a dimension stands, in mm from what it measures) and `from` (of a distance from the origin and of a lock: the origin at the time of making, in the sketch's axes and mm; absent for the plane's 0,0); the formula of a value stays in the formulas of the feature, by the ID of the rule; a corner group is stored as in I4 |
| F5 | use.mode: enum · optional — copy, linked or reference, when it comes from another sketch |
| F6 | use.placement: Placement · optional — face, anchor, rotation and mirror of that use |
| F7 | overlays: list<Overlay> · optional — references shown as violet lines: another sketch, or the shape of a library part with the part, its version, size, settings, side and whether with inner edges; each with its quarter turns, mirror, shift, whether hidden or lost, the shapes copied out of it, and the name once there is no source |
| F8 | lastPlane: Plane · optional — where the sketch lay last; present only while its face is lost |
| F9 | onto: FaceReference · optional — the curved face a projected sketch is meant for |
| F10 | lastEntity: int · optional — the highest number of an entity ever given in this sketch, kept only when it is higher than the highest number present, so that the number of a removed entity is not given out again |
| F11 | lastConstraint: int · optional — the same for constraints |
| F12 | origin: Point2 · optional — the sketch's local origin, in its own axes and millimetres; present only when the member set one, and none means the 0,0 of the plane; it moves no entity and changes no constraint, and a rule made to the origin counts from the origin at the time of making |
| F13 | polygons: list<Polygon> · optional — the shapes that keep their number of sides |
| F14 | lastOverlay: int · optional — the highest number ever given to an overlay, as F10 |
| F15 | patterns: list<Pattern> · optional — each with its originals, one or two directions (angle or the line it follows, count, spacing) or a centre with count and total angle, and the places that were broken out; the formulas of the numbers stay in the formulas of the feature |
| F16 | lastPattern: int · optional — the highest number ever given to a pattern, as F10 |
| R1 | source: → M-SKT-1 (0..1) — the sketch a linked or reference use follows |
| R2 | ownerJoint: → M-ASM-2 (0..1) — set on an interface sketch |
| I1 | When the attached face moves the sketch MUST follow it; when the face is gone the sketch MUST be flagged, not deleted |
| I2 | Reference geometry and overlays MUST NOT form regions or be exported |
| I3 | Links between sketches MUST NOT form a cycle |
| I4 | A corner group MUST be stored as equal constraints plus one radius dimension |
| I5 | The ID of a removed entity or constraint MUST NOT be given to another one, also after saving and opening |

---

#### M-PRM-1 — Parameter

A named value such as `wall = 2 mm` that can be used in any number field. Its formula is kept exactly as typed; the result is computed. The scope says where the name is known and who may change it (SRC-15#p39).

**Level.** entity · **Realizes.** F-PRM-1, F-PRM-2

| | Statement |
|---|---|
| F1 | name: string · key — letters, digits and _, starting with a letter; unique in its scope |
| F2 | expression: string — for example travel + 100 or 3 in + 5 mm |
| F3 | kind: enum — length, angle, count or yesno |
| F4 | scope: enum — project or part; printer, material and template values are looked up, not stored here |
| F5 | note: string · optional — what the value is for |
| F6 | exposed: boolean · optional — a part value that other parts read as rail.length |
| I1 | Names MUST be unique within one scope; a part value hides a project value of the same name |
| I2 | The expressions of a document MUST NOT form a cycle |
| I3 | A parameter that is in use MUST NOT be deleted without a replacement |

---

#### M-PRM-2 — Parameter set and variant

The versions of one design, one row each, for switching and batch export (SRC-15#p17, SRC-15#p29). The row the model shows is the one whose values it has at present, so no active row is stored.

A set of parameters that goes from one project to another, such as a Gridfinity set with `grid = 42`, travels as text (R-PRM-011) and becomes ordinary parameters in a group; the project stores no set.

**Level.** entity · **Realizes.** F-PRM-2, F-PRM-3

| | Statement |
|---|---|
| F4 | columns: list<ParameterID> — the parameters the table varies; a project has at most one table |
| F5 | rows: list<Row> — each with an id, a name, a quantity of 0 or more and one formula per varied parameter |
| R1 | parameters: → M-PRM-1 (0..*) — the parameters it sets |
| I1 | Every row MUST have a value for every column |
| I2 | Row names MUST be unique in a table |

---

#### M-LIB-1 — Library component

A reusable part with adjustable settings: a screw, a stepper motor, an ESP32 board, a drawer slide, or a template published by a member. It is a HackCAD part with exposed parameters, a size table, connectors for snapping and a footprint for what it cuts into its host (SRC-15#p47, SRC-15#p50-51).

**Level.** entity · **Realizes.** F-LIB-1, F-LIB-2, F-LIB-3

| | Statement |
|---|---|
| F1 | id: string · key — stable across library versions |
| F2 | version: string — changes when dimensions change |
| F3 | shelf: string — the ID of a shelf of the catalogue, such as hardware or motion |
| F4 | origin: enum — builtin, space, user, or project for the copy a project keeps |
| F5 | exposed: list<string> — parameters a user may set; the rest are locked |
| F6 | sizes: list<Row> · optional — named sizes such as M3 × 8, each a formula for some of the open settings; a part that comes in one size has none |
| F7 | connectors: list<Connector> — named frames of kind axis or seat, each with a point and a direction in the part's frame; the point is numbers, or formulas of the settings for one that moves with a length, except for a seat |
| F8 | footprint: list<Cut> · optional — cylinders, cones and rounded recesses (width, length, corner radius), in formulas of the settings, cut into the host, each once or as many times as a setting says, one step after the other |
| F9 | metadata: map — dimension source, standard, tags, BOM name, supplier part, owner, licence, whether it is bought, its process: print or cut, and the screw of a router base |
| F10 | electronic: map · optional — of a part of a circuit: its designator's letters, pins with number, name and role, ratings, pads with their size, shape and hole, the outline and marks of its silkscreen, holes without copper, height above the board, ports (openings with a place, direction and size), the edge that a connector puts on the board's outline, and whether it runs warm; in mm, in the part's frame, seen from above. Not the footprint of F8, which cuts a host |
| F11 | format: integer — the file format, 1; a newer one is refused |
| F12 | name: string — what the rail shows |
| F13 | machine: map · optional — of a machine, which is inserted as a Reference only: its travel box from the smallest to the largest position of each axis, and its feet, in the part's frame |
| F14 | counts: map · optional — settings that are worked out as whole numbers: how many fit on a length, one every so far, and at least one |
| F15 | top: enum · optional — below, for a part whose working side points down in its own frame, such as a motor with its shaft; the shape from the top (R-LIB-018) is then seen from below |
| F16 | mount: map · optional — what holds the part on a host: the name of the step, the bodies that it adds and what is cut from these again, in formulas of the settings (R-ASM-007); the holes in the host come from the footprint |
| R1 | part: → M-PART-1 (1) — the parametric part itself |
| I1 | A template MUST hold data only |
| I2 | Metadata MUST name where the dimensions come from |

---

#### M-ASM-1 — Component instance

One placed copy of something: a part, a library item, a board, a linked file or a sub-assembly. It stores where it sits and how it was inserted, never the geometry (SRC-15#p45, SRC-15#p47).

A sub-assembly has an ID and a name of its own, and its members name it as their parent. Placing it again adds one instance, and what is changed in it changes at every place. A part in it is then seen more than once, and each of these is told by its way there, such as `inst-4/inst-2`; a face on it is that way and the name that the face has in the part.

 Flat positioning rules such as "centre on the case window" are kept here too, with the direction they act in: the case drives the part, or the part drives the case (SRC-15#p48).

**Level.** entity · **Realizes.** F-ASM-1, F-ASM-4, F-LIB-2

| | Statement |
|---|---|
| F1 | id: string · key — for example inst-12 |
| F2 | source: SourceRef — a part of the project, also one that came from the library, or a sub-assembly, by ID; a board or a linked file is kept and shown as missing until these can be placed |
| F3 | size: string · optional — not used so far: an instance has the size of its part, and another size is another part |
| F4 | mode: enum — part, reference or footprint; footprint is kept but not offered for a placed part yet |
| F5 | transform: Transform — position and rotation in its parent, as twelve numbers: the three rows of the turn, then the shift in mm |
| F6 | grounded: bool — the part of its sub-assembly that joints leave where it is; without one it is the first |
| F7 | placement: list<PartConstraint> · optional — centre on, concentric, distance, align, equal spacing, symmetric, angle or lock, with value and drive direction |
| F8 | hidden: bool — not drawn, but still exported |
| F9 | name: string — for example "Y rail" |
| F10 | loose: bool — a member deleted its automatic joint, so it gets none again |
| R1 | parent: → M-ASM-1 (0..1) — the sub-assembly it belongs to, by the ID of the sub-assembly and not of one of its placings; none for the assembly of the project |
| I1 | A sub-assembly MUST NOT contain itself, directly or through others |
| I2 | An instance in reference mode MUST be left out of the BOM and exports |
| I3 | The transform MUST agree with the solved joints and placement rules |

---

#### M-ASM-2 — Joint

Says how two instances are connected and how they can still move. It joins a named frame on one instance to a named frame on the other (SRC-15#p17). The frames are kept in the joint, so a joint holds its parts before their shapes are worked out and when a source is missing; they are read again from the faces and edges after a change of the shape.

The code says `mate`, because a joint in the code is one that cuts wood; members read "Joint" for both. Limits accept parameters, so a slider can run from 0 to `travel`.

**Level.** entity · **Realizes.** F-ASM-2, F-SKT-11

| | Statement |
|---|---|
| F1 | id: string · key — for example mate-4; the joints of woodwork have the IDs joint-n |
| F2 | type: enum — fastened, revolute, slider, cylindrical, planar or ball |
| F3 | still: End — the part that stays: the way to it through the sub-assemblies, what was picked on it (the whole part, a face, an edge or a corner, by its lasting name), whether that is a line, a flat face or a point, and its frame in the axes of the source part |
| F4 | moving: End — the same for the part that moves |
| F5 | offset: Transform — where the frame of the moving end is in that of the other with all values at 0: as the parts stood when they were joined, or brought together, or turned round |
| F6 | limits: map · optional — lowest and highest value per free movement (travel, turn, x, y, tilt_x, tilt_y), each a number or a formula with its last value |
| F7 | values: map — current position of each free movement, in mm or degrees |
| F8 | automatic: bool — made by HackCAD because two parts touch |
| R1 | still: → M-ASM-1 (1) — the part that stays |
| R2 | moving: → M-ASM-1 (1) — the part that moves |
| R3 | interfaceSketch: → M-SKT-1 (0..1) — a shared shape one part adds and the other cuts, with a clearance per side; not built yet |
| R4 | parent: → M-ASM-1 (0..1) — the sub-assembly it belongs to; none for the assembly of the project |
| I1 | The two frames MUST be on different instances |
| I2 | The value of a movement MUST stay within its limits |

---

#### M-MOT-1 — Motion link and study

Motion added on top of joints. A link makes one joint follow another by a ratio, as gears and belts do, and works in both directions; a drive turns a joint; a study says which joint to run, over what range and what to plot (SRC-15#p17, SRC-15#p22). Plots and collisions are results and are not saved. Links and drives are built (#108), and studies (#111).

**Level.** entity · **Realizes.** F-MOT-1, F-MOT-2, F-MOT-3

| | Statement |
|---|---|
| F1 | id: string · key — for example link-2, drive-1 or study-1 |
| F2 | kind: enum — link, drive or study, kept in a list of its own for each |
| F3 | linkType: enum · optional — gears, belt, screw or rack |
| F4 | sizes: map · optional — teeth, driven teeth, pitch, lead and module as numbers, from which the ratio is worked out; each is read from the parts until it is typed |
| F5 | speed: number · optional — of a drive, in rpm or mm/s; read from the motor part until it is typed |
| F6 | study.kind: enum · of a study — turn for one turn of a motor, travel for every joint to its limits, press for every switch with a button, or custom for values over time |
| F7 | study.plots: list<map> · optional — the joints with their free movement that are shown as curves, at most 6; none for the one that HackCAD picks |
| F8 | study.references: boolean · of a study — whether reference bodies, such as a camera, count as obstacles; true unless turned off |
| F9 | reverse: boolean · optional — of a link: the other direction than the parts themselves would turn |
| F10 | offsets: list<number> · optional — of a link: how far apart the two movements were when the link took hold, one for each driver |
| F11 | motor: map · optional — of a link, for the firmware numbers: steps per turn, 200 by default, and microsteps, 16 by default |
| F12 | study.collisions: boolean · of a study — whether it looks for parts that hit each other; true unless turned off |
| F13 | study.mate: string · optional — of one turn: the joint whose motor turns |
| F14 | study.rows: list<map> · optional — of a custom study: for each joint its values in mm or degrees at times in seconds; between two of them it moves evenly |
| R1 | driver: → M-ASM-2 (1..*) — of a link or a drive: the joints that lead; more than one only for lead screws that go together |
| R2 | driven: → M-ASM-2 (0..1) — the joint that follows; none for a drive |
| I1 | Links MUST NOT form a loop with disagreeing ratios |
| I2 | A ratio MUST NOT be zero |

---

#### M-DRW-1 — Drawing sheet

One sheet of paper: its size, the views placed on it, and the notes and dimensions added to them. Views point at the model and are redrawn when it changes; nothing here is a copy of geometry (SRC-15#p47).

The lines of a view are never stored: they are computed from the bodies. A dimension that comes from the model takes its tolerance from there each time. Notes, datum labels and tolerance frames are not stored yet.

**Level.** entity · **Realizes.** F-DRW-1, F-DRW-2, F-DRW-3, F-DRW-4

| | Statement |
|---|---|
| F1 | id: string · key — for example sheet-1 |
| F2 | size: enum — A4, A3, Letter or Tabloid |
| F3 | projection: enum — first or third angle |
| F4 | template: enum — plain, shop, woodworking or casting |
| F5 | views: list<View> — kind (front, top, right, bottom, iso, section-A, detail-B), position, own scale, whether hidden lines, smooth edges and reference bodies are drawn, whether it was dragged out of line, and of a section or a detail where it is taken |
| F6 | dimensions: list<Dimension> — each in one view, with anchors on persistent names of edges and corners, the model dimensions it came from, its turn, where its label stands, the value it measured last, and the tolerance it was given when it exists only on the sheet |
| F7 | name: string — such as Sheet 1 |
| F8 | portrait: bool — otherwise the sheet is landscape |
| F9 | scale: number — paper per model, as the title block gives it |
| F10 | holeTables: list<HoleTable> — at most one per view: its place, the point picked as 0,0 and the tags given to holes, also to ones that are gone |
| F11 | cells: map · optional — the title-block cells the member typed |
| F12 | drawnBy: string — the member who made the sheet |
| F13 | changed: date — the day the sheet was last changed |
| F14 | depthHintOff: bool · optional — the hint about hidden depths was closed on this sheet |
| F15 | parts: list<PartID> — what the views show; a deleted part stays named |
| F16 | frames: list<map> · optional — the geometric tolerances: characteristic, value in mm, the face by persistent name, the letters of its datums in order, the view and the place of the frame on the paper |
| R1 | parts: → M-PART-1 (0..*) — what the views show |
| R2 | instances: → M-ASM-1 (0..*) — assemblies the views show |
| I1 | A dimension MUST measure the model, and its value MUST NOT be typed over |
| I2 | An annotation whose reference is lost MUST stay on the sheet, marked |

---

#### M-STOCK-1 — Stock material

Material as you buy it: a 2×4, a sheet of 3/4 in plywood, a flat bar, a copper-clad blank. It records both the name size and the real size (a 2×4 is 1.5 × 3.5 in; 3/4 in plywood is 23/32 in), because parts are cut from the real one (SRC-15#p6, SRC-15#p47). Members can correct sizes to match their supplier.

The library keeps the entries in `data/stock` and in the folder `stock` of a space and of a member, one JSON file per change. A project keeps its own copy of each stock it uses. A metal is one entry for each size with the list of its alloys; the copy of a project is of one alloy, and is called after both. `grade` and `unitCost`, and blanks, come with the issues that need them.

**Level.** entity · **Realizes.** F-WOOD-1, F-WOOD-2, F-MACH-1, F-CAM-1

| | Statement |
|---|---|
| F1 | id: string · key — for example plywood-3-4 |
| F2 | material: string — for example birch plywood, FR4 copper-clad, or of metal the alloy, such as Steel 1018 |
| F3 | form: enum — board, rough (a rough board), sheet, bar (a flat one), plate, round, square, round_tube, square_tube or angle; blanks come with F-CAM-1 |
| F4 | nominal: Size — the thickness and width it is sold as |
| F5 | actual: Size — real thickness, width and length; a tube has a wall too, metal has no length and a plate no width |
| F6 | grain: bool — whether the direction it lies in matters; it runs along the length |
| F7 | grade: string · optional — lumber grade, as information; the waste factor is one setting of the project (M-DOC-1 F20) |
| F8 | unitCost: decimal · optional — cost per piece, board foot or length |
| F9 | owner: enum — builtIn, space or mine: whose word counts for the sizes in the library |
| F10 | source: string — where the sizes come from, with an optional link to the standard |
| F11 | note: string · optional — what to know before relying on the sizes, such as that they are not confirmed |
| F12 | sold: string — what the shop calls its size, such as 3/4 in, 2×4 or 4/4 |
| F13 | milled: object · optional — in a project, what a rough board is milled to: thickness or square, and a formula |
| F14 | library: Size · optional — in a project, the actual sizes before the first change there |
| F15 | alloys: list of string · optional — in the library, of a metal: what its source sells it in; the project's copy has the chosen one as its material |
| F16 | unit: enum · optional — in the library: in or mm, the one that it is sold by |
| I1 | Every actual size that a form has MUST be greater than zero |
| I2 | Parts MUST be sized from actual, never from nominal |

---

#### M-PRT-1 — Printer profile and plate

A printer the member uses, and the plates arranged for it. The profile part is shared data that fills the `printer.*` values; the plates belong to the project (SRC-15#p19, SRC-15#p50).

**Level.** entity · **Realizes.** F-PRT-1, F-PRT-3, F-XCH-2

| | Statement |
|---|---|
| F1 | id: string · key — for example prusa-mk4 |
| F2 | name: string — for example Bambu P1S + AMS |
| F3 | buildVolume: Size — width, depth and height in mm |
| F4 | slots: int — filaments that can be loaded at once |
| F5 | nozzle: decimal — diameter in mm |
| F6 | clearances: map — press, slip, run, hinge and clear gaps in mm, each with its origin (default, edited or test fit) and date |
| F7 | overhangLimit: decimal — steepest angle printed without support |
| F8 | slicer: enum · optional — prusaslicer or bambustudio, which sets how 3MF slots are written |
| F9 | packing: Packing · optional — kept in the project with its print settings: the plates, each with material, colour, edge distance and placed bodies, the bodies left off, and a fingerprint of what was packed |
| F10 | sources: map — where each value of the profile comes from |
| F11 | owner: enum — built-in, space or the member's own |
| R1 | bodies: → M-BODY-1 (0..*) — what is placed on the plates |
| I1 | A body on a plate MUST fit inside the build volume |
| I2 | Clearance values MUST be changed in the profile, not in a document |

---

#### M-CAM-1 — Machine profile

A CNC machine in the space: how far it travels, how fast, how it changes tools and which G-code it reads (SRC-15#p55-57). Travel can be unknown; then the machine can be chosen for planning but not posted to. Some machines change tools inside a job and re-measure Z with a bitsetter.

Whether a machine is ready is not a field: it is worked out from the others each time (R-CAM-004). All sizes are in mm and feeds in mm/min, whatever units the machine reads.

**Level.** entity · **Realizes.** F-CAM-1, F-CAM-5, F-CAM-6

| | Statement |
|---|---|
| F1 | id: string · key — for example shapeoko-3-xl |
| F2 | name: string — shown in job setup |
| F3 | travel: Size · optional — X, Y and Z in mm; empty until measured |
| F4 | maxFeed: map — highest feed in X/Y and in Z, in mm/min, for one that is known |
| F5 | spindle: map — lowest and highest speed in rpm |
| F6 | fileMode: enum — setup or bit: one file for each setup with a pause for each bit, or one file for each bit |
| F7 | bitsetter: bool — the controller re-measures Z after a tool change |
| F8 | probe: bool — can probe the stock surface for height mapping |
| F9 | template: map — the dialect: its name, the extension of its files, and the blocks start, end, spindle start, spindle stop, bit change and probe with their placeholders |
| F10 | owner: enum — builtin, space or member; worked out from where the file lies, never read from it |
| F11 | spindle.control: enum — gcode or hand: who starts and stops the spindle |
| F12 | tapping: bool — can run a tapping cycle |
| F13 | axes: map — direction and scale correction per axis, from the air-cut test |
| F14 | zRemeasure: enum — bitsetter, probe or hand: how Z is found again after a bit change |
| F15 | units: enum — output units, mm or in |
| F16 | origins: map — per value: measured, published or not set, with the source, its link and the date it was checked |
| F17 | airCut: enum · optional — outstanding or confirmed; empty for a machine that needs none |
| I1 | A machine whose profile is not Ready (R-CAM-004) MUST NOT be posted to |
| I2 | With bitsetter set, posted files MUST NOT contain a tool length or Z offset |

---

#### M-CAM-2 — Job, setup and operation

The plan for cutting something. A job picks a machine and stock; each setup is one way the stock is held (side, zero, pins); each operation is one tool doing one thing (SRC-15#p57). Toolpaths are computed and not stored. The geometry can be model features, the layers of a board, or a height field made from a depth map.

**Level.** entity · **Realizes.** F-CAM-1, F-CAM-2, F-CAM-7, F-CAM-8

| | Statement |
|---|---|
| F1 | id: string · key — for example job-1 |
| F2 | name: string — used in file names |
| F3 | blank: map — its kind and what the kind needs: a margin around the part; an item of the stock library with the length and width of the piece; or a body. Its size is worked out |
| F4 | setups: list<Setup> — in order |
| F5 | setup.flip: enum — none, x or y: about which axis the blank is turned over; the side that is up follows from it |
| F6 | zero: map — the work zero of the job: top or bottom with one of nine places, or a picked point on the surface of the stock |
| F7 | setup.pins: list<Pin> — registration pins with position and diameter; empty when there are none |
| F8 | setup.operations: list<Operation> — in cutting order |
| F9 | operation.type: enum — face, pocket, contour, drill, peck_drill, spot, bore, tap, countersink, engrave, v_carve, relief_rough, relief_finish, isolation or outline |
| F10 | operation.geometry: list<PersistentRef> — faces and edges of the body that is cut; board layers and a height field come with their operations |
| F11 | operation.settings: map — depths, stepover, tabs, side, the preset (gentle, normal or fast), and any feed, speed or depth per pass the user changed |
| F13 | operation.on: bool — an operation that is off stays in the list and is not cut |
| F14 | operation.tool: string · optional — empty while no bit is chosen |
| F15 | material: enum · optional — what is cut, as the bits name it; empty to go by the stock |
| F16 | tools: list<map> — each bit that the operations use, once, with its number and a copy of its data; numbers stay until somebody asks for new ones |
| F17 | operation.need: map — what the cut asks of its bit: the narrowest place, an inside corner, a hole, a screw head with its angle, or a line width |
| F12 | heightField: map · optional — image, size, maximum depth, base thickness, polarity and smoothing |
| R1 | machine: → M-CAM-1 (1) — where it runs, by ID, with the name kept beside it for a computer without that machine |
| R2 | stock: → M-STOCK-1 (0..1) — what is cut |
| R3 | tools: → M-CAM-3 (0..*) — tools used by the operations |
| R4 | body: → M-PART-1 (1) — the body that is cut |
| R5 | board: → M-ELEC-2 (0..1) — set for a board milling job; the job follows its edits |
| I1 | An operation MUST belong to exactly one setup and use at most one tool; one without a tool is not cut |
| I2 | Both setups of a flipped job MUST use the same pin positions, mirrored over the flip axis |
| I3 | An outline operation that frees the part MUST be the last cut of its setup |

---

#### M-CAM-3 — Cutting tool

A cutter in the tool library. It has the name members use for it, its shape, and chip loads, depths and speeds per material with the source that published them, so the app can recommend it and simulate it (SRC-15#p55-56). Bits the space owns are preferred. The starter set that comes with HackCAD does not say what a space has: a bit counts as owned only when somebody saved it in the library of the space or in their own. Nobody has cut with the numbers yet.

**Level.** entity · **Realizes.** F-CAM-3

| | Statement |
|---|---|
| F1 | id: string · key — for example carbide3d-201; it is also the name of its file |
| F2 | name: string — what the shop calls it |
| F3 | type: enum — flat, ball, bull_nose, v_bit, tapered_ball, drill, countersink, surfacing or tap |
| F4 | diameter: decimal — in the unit of the bit (inches or mm), as typed; converted without rounding |
| F5 | geometry: map — cutting length, reach below the holder, shank, flutes, and the angle of the tip or the corner radius where the type has one |
| F6 | flute: enum · optional — upcut, downcut, compression or straight |
| F7 | cutting: map — per material: chip load, depth per pass and spindle speed, each only when a source gives it, and a note; feed and plunge are worked out |
| F8 | inDrawer: bool — false for a bit that is known and not there; a bit of the starter set is never owned |
| F9 | number: int — the tool number for G-code; kept by the job (M-CAM-2.F16), not by the library |
| F10 | drawer: string · optional — where it is |
| F11 | source: map — of a starter bit: where its sizes and its speeds come from, with the link and the day they were read |
| I1 | Diameter and cutting length MUST be greater than zero |
| I3 | A cutting length MUST NOT be greater than the reach, nor an angle outside 10 to 170 degrees |
| I2 | Tool numbers MUST be unique within one job |

---

#### M-ELEC-1 — Electronic part and net

An electronic part and the nets its pins are on. All the nets together are the project's one netlist, shared by every board, breadboard and schematic (SRC-15#p47). Parts are placed on layouts, but connections exist only here.

**Level.** entity · **Realizes.** F-ELEC-3, F-ELEC-6, F-ELEC-7

| | Statement |
|---|---|
| F1 | id: string · key — reference designator, such as R1 or U1 |
| F2 | value: string · optional — for example 220 Ω |
| F3 | pins: list<Pin> — number, name and role of each pin |
| F4 | ratings: map · optional — voltage, current and polarity limits |
| F5 | nets: list<Net> — id, name, role (supply, ground or signal) and the pins on it, as designator.number; a merged net keeps the older id |
| F6 | body: string · optional — the bought part of the model that this part of the circuit is; set for a part that stands beside the boards |
| F7 | wires: list<Wire> · optional — the loose wires a member drew or gave a length: from, to and the typed length; every other row of the wiring list is worked out |
| F8 | schematic: Placement · optional — where its symbol sits in the schematic view |
| F9 | prefix: string — of the library part, such as R or LDR |
| F10 | library: string — the ID of the library part |
| F11 | names: map · optional — the names in code that a member gave to pins of a controller, by designator.number |
| R1 | part: → M-LIB-1 (1) — the library part with its footprint and pins |
| I1 | A pin MUST be on at most one net |
| I2 | Reference designators MUST be unique in the project |
| I3 | Changing a connection in any view MUST change it here |

---

#### M-ELEC-2 — Board and breadboard layout

One physical layout of the circuit: a milled board, perfboard, stripboard, bus-pattern board or breadboard, or a reference board linked from KiCad or typed from measurements. Several can exist for the same netlist (SRC-15#p47). Pads are not kept here: they follow from the library part and where it sits. It holds where parts sit and how copper, wires, bridges and cuts run. The holes of a proto board and the groups they join are not kept either: they follow from its type and size. A milled board becomes a part with component bodies, so it can be placed in an assembly and enclosed.

**Level.** entity · **Realizes.** F-ELEC-1, F-ELEC-2, F-ELEC-3, F-ELEC-4, F-ELEC-9

| | Statement |
|---|---|
| F1 | id: string · key — for example board-1 |
| F2 | type: enum — breadboard-full, breadboard-half, breadboard-mini, perfboard, stripboard, buspattern or milled; a linked board is milled with a link, a measured one is to come |
| F3 | outline: OutlineRef — of a milled board a rectangle with a corner radius around the board's centre, or the ID of a closed sketch; for others the standard size, or a linked outline |
| F4 | layers: int — 1 or 2 copper layers; one is on the bottom; a board linked from KiCad keeps the number in its file |
| F5 | placements: list<Placement> — part designator, rotation, and the hole of each pin on a proto board ("a18", "+3", "bottom-3"), or X and Y from the board's centre, the side and a typed height on a milled one |
| F6 | traces: list<Trace> · optional — net, layer, width, points and locked flag; also vias with net, place, hole and ring |
| F7 | wires: list<BoardWire> · optional — from hole to hole, with the holes it bends over, flat or flexible, colour and net |
| F8 | bridges: list<HolePair> · optional — solder bridges on perfboard |
| F9 | cuts: list<Hole> · optional — strip cuts on stripboard |
| F10 | rules: map — the milling bit (kind, angle and tip or diameter, depth) and a typed width and clearance; the values in force are worked out from them and not kept |
| F11 | link: map · optional — of a linked board: path, format (kicad_pcb or step), SHA-256 hash and major version of the file, the last loaded board (outline, holes, parts, traces, vias), what was not taken over, what the last reload changed, and the items that are gone |
| F12 | size: map — columns and rows of a proto board, or width and height of a milled one |
| F13 | netlist: string — the ID of the project's netlist |
| F14 | thickness: number · optional — of a milled board in mm, 1.6 unless typed |
| F15 | holes: list<Hole> · optional — mounting holes of a milled board: place and diameter |
| F16 | keepOuts: list<Area> · optional — corners of areas without copper |
| F17 | rails: map · optional — the net of each power rail of a proto board: + and - at the top, bottom+ and bottom-; a rail that is not listed has no net |
| R1 | parts: → M-ELEC-1 (0..*) — what is placed on it |
| R2 | body: → M-PART-1 (0..1) — its 3D form: a part with one step for the board and one for each component |
| R3 | promotedFrom: → M-ELEC-2 (0..1) — the breadboard it was promoted from |
| I1 | A layout MUST NOT store connections of its own beyond its copper, wires and bridges |
| I2 | Copper or wire that joins two nets MUST be reported as an extra connection |
| I3 | A linked board MUST NOT be edited |
| I4 | On a breadboard, perfboard, stripboard or bus-pattern board every pin MUST sit on the 0.1 in grid |

---

#### M-LIB-2 — Space library records

What a space and a member keep beside the parts themselves: the approval setting, requests, replaced versions, suggestions and samples. All are plain files in folders of the shared drive or the member's own folder; there is no server.

**Level.** entity · **Realizes.** F-LIB-3

| | Statement |
|---|---|
| F1 | setting: askForApproval · optional — in the approved folder of the space, in `approval.settings`; off when the file is not there |
| F2 | request: Request · optional — a part waiting for approval: the part file and, beside it, owner, date sent, state (waiting or returned) and reason |
| F3 | earlier: list<Part> · optional — each replaced version of a part of the space, by id and version |
| F4 | suggestion: Suggestion · optional — numbered per part: author, date, text, state (open, taken or closed), reply and an optional changed copy of the part |
| F5 | sample: Sample · optional — a folder with the project file, a picture and title, description, owner, project type, date and what it includes; in the member's folder or the space's |
| F6 | sampleRequest: Sample · optional — a sample waiting for approval in the space, with state and reason |
| R1 | part: → M-LIB-1 (0..*) — the part that a request, an earlier version or a suggestion is about |
| I1 | A file of another member MUST be read as data only, and a faulty one MUST NOT stop the others from being shown |

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#102): twelve numbers for the place, a name, the parent is the sub-assembly itself and not a placing of it, size is that of the part; grounded and placement rules not built; as built (#103): own solver in space, a set of joints of which none can be left out, one still part per sub-assembly, suggestions for library parts only and as fixed joints, limits of the automatic joints, ends and values as the project keeps them; as built (#81): field cutList for the waste, the kerf and the grain setting; audit (#402): plan set and face marks, which projects store; as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine; as built (#116): what a milled board keeps: outline around its centre, places on it, vias, holes, keep-out areas, the bit; as built (#119): a layout keeps the net of each power rail; holes and the groups they join follow from type and size; as built (#85): tolerances are kept as deviations beside the settings of a feature; which sizes take none; the table of fits names its source; own values, unknown side and sizes that leave the table; audit (#402): geometric tolerance frames, which sheets store; as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are; as built (#166): the count and place limits of a sketch pattern, how its copies behave and which are refused, and how a pattern is stored in the sketch; as built (#81): the grade is information; the waste factor is one setting of the project; as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood; as built (#83): footprint with a rounded recess, the screw of a router base, parts without sizes; as built (#116): the data of an electronic part for circuit boards; as built (#103): a library part may bring its own mount |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile; as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel; as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.21.1 | 2026-12-25 | Parts and nets as stored (#354); The document holds the machine, the print settings and one variant table (#354); New M-LIB-2: Space library records; Only the table of variants is stored; sets travel as text (#354); Layouts as stored (#354); Fields of a sheet as stored (#354); Overlays may show a library part; polygons are stored (#354); Printer profile and packed plates as stored (#354); Print settings of a body as stored (#354) |
| 0.21.0 | 2026-12-25 | as built (#65): parts are dragged into the view with a red ghost of the cut, the mode is a chip on the tree row, and a machine is a library part with its travel box; as built (#66): parts of a length with ends that move, repeated cuts, counts and the process cut; the holes of a rail; the datasheet reminder also for parts cut to length; as built (#339): a part may say that its top is below, no rule holds the shape to the axes, circles about one centre have two free motions, the middle of the extent from the front and the side |
| 0.20.11 | 2026-12-21 | as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template) |
| 0.20.9 | 2026-12-21 | as built (#307): F13 geometry, the kept shapes of imported files, was in no entity |
| 0.20.4 | 2026-12-21 | as built (#300): the origin dialog is a small window that closes on a click elsewhere, a formula is worked out once, the letter O stands at the lower right of the mark, Dimension takes the mark as a point, and rules keep the origin of their making in from |
| 0.20.0 | 2026-12-20 | origin field F12: a sketch's local origin (#300, SRC-43) |
| 0.19.16 | 2026-12-20 | as built (#292): M-FEAT-1 condition is a parameter and a wanted value (#46); A-API-1 lists hc_execute_later and hc_request_rebuild (#35); A-EVAL-1 lists the step types and modules of shell, draft, split, lip, fits, edge profile and conditions (#41, #44, #45, #46, #47) |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.10.1 | 2026-12-15 | audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8 |
| 0.9.1 | 2026-12-15 | as built (#23): the printer is kept as a copy of its values; a part value can be exposed to other parts |
| 0.8.11 | 2026-12-15 | as built (#14): what the sketch is attached to, how a lost face returns or never is replaced, faces without a name are refused, and S with nothing selected lets the next click pick |
| 0.4.5 | 2026-12-14 | as built (#8): a file's name is the name of its project |
| 0.4.4 | 2026-12-14 | as built (#7): three units, types added by a space, and the type one is based on |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile; as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel; as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.21.1 | 2026-12-25 | Parts and nets as stored (#354); The document holds the machine, the print settings and one variant table (#354); New M-LIB-2: Space library records; Only the table of variants is stored; sets travel as text (#354); Layouts as stored (#354); Fields of a sheet as stored (#354); Overlays may show a library part; polygons are stored (#354); Printer profile and packed plates as stored (#354); Print settings of a body as stored (#354) |
| 0.21.0 | 2026-12-25 | as built (#65): parts are dragged into the view with a red ghost of the cut, the mode is a chip on the tree row, and a machine is a library part with its travel box; as built (#66): parts of a length with ends that move, repeated cuts, counts and the process cut; the holes of a rail; the datasheet reminder also for parts cut to length; as built (#339): a part may say that its top is below, no rule holds the shape to the axes, circles about one centre have two free motions, the middle of the extent from the front and the side |
| 0.20.11 | 2026-12-21 | as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template) |
| 0.20.9 | 2026-12-21 | as built (#307): F13 geometry, the kept shapes of imported files, was in no entity |
| 0.20.4 | 2026-12-21 | as built (#300): the origin dialog is a small window that closes on a click elsewhere, a formula is worked out once, the letter O stands at the lower right of the mark, Dimension takes the mark as a point, and rules keep the origin of their making in from |
| 0.20.0 | 2026-12-20 | origin field F12: a sketch's local origin (#300, SRC-43) |
| 0.19.16 | 2026-12-20 | as built (#292): M-FEAT-1 condition is a parameter and a wanted value (#46); A-API-1 lists hc_execute_later and hc_request_rebuild (#35); A-EVAL-1 lists the step types and modules of shell, draft, split, lip, fits, edge profile and conditions (#41, #44, #45, #46, #47) |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.10.1 | 2026-12-15 | audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8 |
| 0.9.1 | 2026-12-15 | as built (#23): the printer is kept as a copy of its values; a part value can be exposed to other parts |
| 0.8.11 | 2026-12-15 | as built (#14): what the sketch is attached to, how a lost face returns or never is replaced, faces without a name are refused, and S with nothing selected lets the next click pick |
| 0.4.5 | 2026-12-14 | as built (#8): a file's name is the name of its project |
| 0.4.4 | 2026-12-14 | as built (#7): three units, types added by a space, and the type one is based on |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
