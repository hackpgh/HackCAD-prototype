---
title: Document store and C interface
---

# Document store and C interface

How a change gets into a project, and back out of it. It realizes A-DOC-1, M-DOC-1 and A-API-1 as far as they are built, and
implements R-APP-001, R-APP-002 and R-APP-003.

## From a click to an event

```mermaid
flowchart TD
  menu["StartWindow<br/><small>Edit menu</small>"] -->|undo, redo| project["Project<br/><small>Qt object, holds the context</small>"]
  project -->|"hc_execute(JSON), hc_undo, hc_redo"| api["hc_api.cpp<br/><small>status codes, no exceptions</small>"]
  api --> session["core::Session<br/><small>file and journal</small>"]
  session --> document["core::Document"]
  document -->|"1. check"| schema["schema::check<br/><small>hc_schema.json</small>"]
  document -->|"2. apply"| commands["core::Registry<br/><small>model in, new model out</small>"]
  document -->|"3. compare and keep"| log["Log, undo list, events"]
  log -->|hc_poll_events| project
  project -->|changed| menu
```

| File | What it does |
|---|---|
| `include/hackcad/hc_api.h` | The C functions, the only header a shell may include |
| `include/hackcad/hc_library.h` | Included by `hc_api.h`: `hc_status`, `hc_context`, `hc_mesh`, and the functions of the printer profiles, the libraries and the samples. It compiles on its own, as C and as C++; a new declaration goes to `hc_api.h` unless it belongs to one of those |
| `include/hackcad/hc_depths.h` | Included by `hc_api.h`: reads, shows and writes the depth picture of a [relief](reliefs.md), without a document and on any thread |
| `include/hackcad/hc_schema.json` | The published JSON Schema of every command, event and view |
| `src/core/document.h` | `Document`: the log, undo, redo, events, preview |
| `src/core/commands.h` | The command types and what each does |
| `src/core/modules.h` | The modules of the core, each with its commands and views, and how they are joined |
| `src/core/model.h` | What a document says: `Model`, `Part`, `Feature`; as text and back; the comparison of two models |
| `src/core/queries.h` | The views of `hc_query`, and the facts of a project that `hc_get_project` also gives |
| `src/core/hc_support.h`, `.cpp` | What the files of the C interface (`hc_api.cpp`, `hc_preview.cpp`) share: `hc_support::fail()` and `run()`, so that no exception gets out, the answer for a closed document, `preview_events()`, meshes that own their arrays, and `stock_reading()`, which reads the argument that the calls for stocks and bits take |
| `src/core/schema.h` | Checks a JSON value against the schema |
| `src/core/json.h` | Reads and writes JSON |
| `src/core/json_fields.h` | `json_fields::text_of()`, `number_of()` and the helpers that keep unknown fields: the reading of a member that may be missing or of another type, shared by the records that keep fields from newer versions of the app (sheets, [the netlist and layouts](electronics.md), the circuit export, [import](import.md)) (#67, #115) |
| `src/core/attach/` | Where [a sketch lies](sketches.md), worked out again after every command, and the views `sketch` and `sketch_face` |
| `src/core/sketch/` | [Drawing](sketch-drawing.md) and [solving](sketch-solver.md) sketches, with their commands and views |
| `src/core/sketch/args.h` | What commands and views read from their arguments: a text, a list of names, a point; the `problem` of a view; and `find_sketch()`, the sketch with an ID and its part |
| `src/core/command_support.h` | What the commands of steps and sketches share (#235): the names they take from `project_commands` and `sketch_args`, `step_type()`, `is_sketch()`, `part_id_of()` and `not_of_type()` |
| `src/core/bodies.h` | The shape of one body, from the cache or computed |
| `src/core/session.h` | `Session`: the document with its file and its [recovery data](files.md) |
| `src/core/context.h` | What is behind an `hc_context` |
| `src/shell/project.h` | `Project`: the app's side of the interface |

To show a project, the app reads `hc_get_outline()`: its name, its tool sets, and the parts with their features, as JSON. `hc_measure_face()` and
`hc_measure_edge()` say how large a selected face or edge is, with the numbers that the mesh gives them, and `hc_show_area()` writes an area in the
units of the project. `hc_new_project()` begins a project with a type, a name, units and tool sets.

## Reading the model: `hc_query`

`hc_query(context, view, arguments, &result)` reads a view of the open document as JSON and changes nothing: no log entry,
no event, no new revision (R-APP-916). The answer belongs to the context until the next `hc_query`.

| View | Arguments | Answer |
|---|---|---|
| `project` | `{}` | `name`, `type`, `usedType` (the built-in type whose settings apply, which differs from `type` only when that is unknown here), `units`, `precision`, `toolSets` |
| `outline` | `{}` | What `hc_get_outline()` gives: the name, the tool sets, the parts and their features |
| `parameters` | `{}` | All parameters in their order: formula, kind, scope, value as shown, and where each is used; and the values from [outside](parameters.md#values-from-outside) |
| `parameter_set` | `parameters`, `name` | These parameters [as text](parameters.md#sets), or why they cannot be copied |
| `parameter_paste` | The same as the command `paste_parameters` | What that command would do with each name, or why it cannot |
| `expression` | `formula`; optional `kind`, `parameter`, `owner` (whose scope counts), `create` (parameters to count as made) | What a formula that is being typed comes to, or the reason, the position of the mistake and the names that are `unknown` |
| `shared_size` | `places`: each a `feature` and a `field` | Why [one parameter cannot give these sizes](parameters.md#from-a-typed-text-to-a-body); nothing when it can |
| `sketch` | `sketch` | The sketch with its shapes, its status (`ok` or `face lost`), its plane, its `constraints`, its closed `regions`, the `crossings` of outlines and its `patterns` |
| `stock` | `{}` | The [stocks of the project](stock.md#in-a-project) with their sizes as text, the parts made of each, and what each is used for |
| `stock_cuts` | `{}` | The [parts cut from a stock](stock-cuts.md#what-is-kept-and-where): stock, finished size, grain and saw of each, and the note of a part that a [joint](joinery.md) made longer |
| `joints` | `{}` | The [joints](joinery.md#what-is-kept-and-where) with their parts, warnings and hardware, and the note and full length of each part that got longer |
| `joint_preview` | `parts`, or `first` and `second`; optional `feature` and what `add_joint` takes | What a joint of two parts [would add and cut](joinery.md#how-the-parts-fit-together), the kinds that fit, the sizes, and why it cannot be made |
| `cabinets` | `{}` | The [cabinets](cabinets.md#one-part-leads-the-others-follow) with their panels, joints and drawers |
| `cabinet_preview` | `command` (one of the five for cabinets and drawers) and its `args` | The parts and pieces that command would make, the slides on offer, or why it cannot be done |
| `glue_ups` | `{}` | The [panels from boards](cabinets.md#boards-that-are-only-numbers), each with its boards: width and rings |
| `cut_list`, `cut_list_csv` | optional `rough` | The parts to cut, by stock, and the same as text for a file; also read apart ([Cut list, lumber order and sheet layout](cut-list.md)) |
| `lumber_order` | `{}` | What to buy of each stock; also read apart ([Cut list, lumber order and sheet layout](cut-list.md)) |
| `sheet_layout` | `{}` | The parts placed on sheets, with the first cuts; it takes long with many parts and can be stopped; also read apart ([Cut list, lumber order and sheet layout](cut-list.md)) |
| `plan_set` | optional `project`, `choice`, `counted` | The sheets of the printed plans with their pages, drawn in mm on paper; with `counted` only the sheets and how many pages each has; it can be stopped; also read apart ([Printed plans](plans.md)) |
| `glue_up_preview` | `args`: what `add_glue_up` or `edit_glue_up` takes | The panel and its boards before it is made, or why it cannot be |
| `test_fit` | `{}` | The gaps and overlaps of the parts, the largest first, each with its size, place and whether it can be repaired; also read apart ([Test fit and build order](test-fit.md)) |
| `build_order` | `{}` | The parts in the order in which they go together, how each goes in and what is in its way; also read apart ([Test fit and build order](test-fit.md#the-order)) |
| `assembly` | `{}` | The placed parts and sub-assemblies, and what can be placed ([Assembly](assembly.md)) |
| `mates` | `{}` | The [joints of the assembly](assembly-joints.md): type, parts, axis, values and limits, which are not needed or cannot be held, and in how many ways each part can still move |
| `mate_pick` | `body`, `on` (`face`, `edge` or `corner`) and `number` | What the pick is for a joint: a line, a flat face or a point, and which types it suits |
| `placements` | optional `into` | The [constraints that position parts](assembly-positions.md) in words with their problems, and for each part `placed`, `partly` or `free` with its free ways, and the totals |
| `mate_preview` | `type` (`add_mate`, `edit_mate`, `move_instances`, `add_placing` or `edit_placing`) and `args` | Where the parts would stand, or why not and which joints are in the way; also read apart |
| `mate_upkeep` | `{}` | Whether joined parts have to be put together again, and which loose parts touch another; read apart |
| `mate_offers` | `instance`, `place`, `body`, `face`; optional `at`, `reach` | The joints on offer for a dropped library part, best first, each with what `accept_offer` takes; read apart |
| `links` | `{}` | The [links between joints and the motors](assembly-links.md): joints, sizes and which the parts state, ratio, steps for the firmware, and what is missing on an incomplete one; for a [pair of printed gears](gears.md) its teeth, distance and motors under `gears` |
| `gear_plan`, `mesh_check` | `type` and `args` of `add_gear_pair` or `edit_gear_pair`; `link`: the pair that these would make, or what fits instead; whether the teeth run free over a full turn ([Printed gears](gears.md)) |
| `belt_plan`, `snap_plan`, `snap_ends` | `type` and `args` of `add_belt_drive` or `edit_belt_drive`; those of `snap_motor`, or `at` for the nearest end; `into`: the belt with its lengths, checks and firmware numbers; where the motor would stand; the ends of the rails and the motors ([Belts and pulleys](belts.md)) |
| `lift_checks` | optional `instance` and `choices`, the mechanisms to suggest from | What each set of [lift mechanisms](lift-check.md) carries, its range, the result in words, what was counted and what fits better; read apart |
| `link_preview` | `type` (`add_link` or `edit_link`) and `args` | What the link would be, or why it cannot be made |
| `drive_preview` | `mate`, `value`; optional `freedom`, and `from`, the `values` of the answer before | Where the parts stand when a joint is brought to a value, and what stops it; also read apart |
| `jobs` | `machines` as `hc_machines_text` gives them; optional `simulated` and `posted`, a key by job | The [machining jobs](machining-jobs.md) with their setups and operations, the blank and whether it fits, where each setup has its zero and axes, what is left of the blank there (`box`) and what has to be known first (`notes`), why it cannot be simulated or posted, and for each setup whether [what holds the blank](toolpath-simulation.md#what-holds-the-blank) holds enough of it (`grip`). An operation names its faces as they are now, so `hc_query` answers `HC_BUSY` while a rebuild runs; the window reads it apart |
| `bit_choice` | `bits` as `hc_bits_text` gives them; optional `machine`, `job`, `operation`, `type`, `material`, `tool`, `need`, `settings`, `depthFromBlank` | Which bit is [recommended for a cut](tool-library.md) and why, which can stand in and what they change, and the numbers of the three presets |
| `toolpaths` | optional `machines` as `hc_machines_text` gives them, `job` | [Where the bit goes](toolpaths.md) in each operation of a job, also for [holes and lines](hole-and-line-toolpaths.md), how far each is, what its bit does not reach, and what the model still has to cut; read apart |
| `job_plan` | optional `machine`, `body`, `blank`, `zero` | What a job would be before it is made: the bodies it can cut, the blank, its size as text, whether it fits, and why not |
| `setup_turn` | `job`, optional `setup` and what is chosen for it: `flip`, `pins` or `diameter`, `margin` | [How the blank is turned](two-sided-jobs.md) before a setup: the sentence, the pictures, the pins, their check and what to know about them |
| `side_export` | `job`, `setup`, `format` (`dxf` or `svg`) | The text of [one side as a drawing](two-sided-jobs.md#a-side-as-a-drawing), its layers and what is not in it, or why there is none |
| `board_import` | `args`, the files as `import_board` takes them | [What the files of a circuit board hold](board-milling.md), its size, copper and holes, and what is wrong with them, before anything is made; also read apart |
| `board_milling` | `job`, `bits` as `hc_bits_text` gives them | [The isolations of a board](board-milling.md): the width of a cut, the narrow gaps, the bit or depth that would fit, and holes without a drill; also read apart |
| `height_map` | `setup`, `machines` | [The height map of a setup](height-map.md): its points and readings, whether a probe or a hand measures, the probing program, and what is wrong; also read apart |
| `text_outlines` | `words`; optional `font`, `letters`, `align` | The outlines of [words while they are typed](decoration.md) |
| `artwork` | `feature` | What a step that raises or engraves something is made of ([Decoration and inlay](decoration.md)) |
| `depths_of_relief` | `feature` | The depth picture that a [relief](reliefs.md) was made from, to change it without the file |
| `depths_of_model` | `body`; optional `direction`, `spacing` | The depth picture of a body seen from one side, its size and depth, and the share that is hidden ([Reliefs](reliefs.md)); only read apart |
| `turning` | `feature`; optional `square` | The sketch of a [turning profile](turning.md), and how much of the blank would stay square |
| `turning_template` | `body`, `paper` | The pages of the full-size [template](turning.md) of a turned part; also read apart |
| `board_check` | `layout` | What is wrong on a [circuit board](circuit-boards.md); also read apart |
| `route_assist` | `layout`; optional `net` | Traces for the open connections of a net, or for all that are not locked, and what has no way ([Route assist](route-assist.md)); also read apart |
| `trace_preview` | `layout`; a trace as `add_trace` or `change_trace` takes it | Where the trace would run, before it is made; also read apart |
| `spot_preview` | `layout`, `x`, `y`; optional `part`, `library`, `rotation`, `side` | Whether a part fits at a place of a board; also read apart |
| `proto_board` | `layout` | The holes, rails and parts of a [proto board](proto-boards.md); also read apart |
| `joined_holes` | `layout`, `hole` | The holes joined to one hole, with their parts and nets; also read apart |
| `hole_preview` | `layout`; a part as `place_in_holes` takes it | Whether the part fits in these holes, or why not; also read apart |
| `sketch_overlay` | `feature`, `sketch` | What the second sketch [would bring into the first](reference-overlays.md#commands-and-view), as lines of its own and as a reference |
| `part_shapes` | `feature`, `file`; optional `size`, `settings`, `inner` | [What a library part looks like](part-shapes.md#into-the-open-sketch) from the top, the front and the side, or why it has no shape from there |
| `sketch_shape` | The same as the command `draw_shape` | [What that command would add](sketch-drawing.md#from-a-click-to-a-shape), or why it cannot |
| `sketch_edit` | The same as the command `edit_sketch` | [What that command would change](sketch-editing.md), or why it cannot |
| `sketch_state` | `sketch` | Whether something can still move (`free`), nothing can (`defined`) or rules disagree (`conflict`); slow in a large sketch |
| `sketch_rules` | `sketch` | [The rules in words](sketch-rules.md#words), and the name and state of every shape; as slow as `sketch_state` |
| `sketch_fits` | `feature`, `items` | Which rules can be given to these shapes and points (`fitting`), and which hold `already` |
| `sketch_rule` | The same as the command `add_rule` | [Where the shapes would go](sketch-rules.md#adding-a-rule), or why it cannot and which `rules` it would fight |
| `sketch_dimension` | `feature`, `items` that were clicked, `at` the pointer; optional `other`, `want` | [Which size it would be](dimensions.md#which-size-it-is), or a `hint` what to click |
| `sketch_corners` | `feature`, `entity`; optional `group` and `value` | The `outline` (`none`, `open`, `closed`) and of a closed one its `corners`, `groups` and `presets`; with a group and a value, what would be `proposed` when it does not fit ([Corners of a shape](corners.md)) |
| `sketch_polygon` | `feature`, `entity` | The number of sides, the width and the angle of a polygon and what holds it, for its section in Properties ([A polygon after it is drawn](polygons.md)) |
| `sketch_clash` | The same as the command `add_rule` or `change_rule` | [Which rules it fights](sketch-rules.md#when-a-rule-clashes), in words, the first way out that holds, and `more` when there may be others |
| `sketch_clash_ways` | The same | The same with all the ways out, in the order of before; in a large sketch it takes seconds, so it is read [apart](#reading-apart) |
| `sketch_projection` | `feature`, `body`, and `edge` or `face`, numbered from 1 | What an edge or a face [becomes in a sketch](projected-edges.md), with the names of the edges, or why it cannot |
| `sketch_face` | `body`, `face`, `at`, `viewer` | Whether [a face can carry a sketch](sketches.md#faces-that-should-not-carry-a-sketch), and what to offer instead |
| `repair` | `feature` (a sketch) | What the sketch [is missing](naming.md), in words, with the candidates for each reference |
| `named_features` | `sketch`, and `part` or `body` | The parts of the project, the one listed, and its [named features](projected-edges.md#by-name-project-from-part) with whether the sketch has them; or `problem` |
| `feature_edges` | `feature` | The edges that feature made, per body, by their numbers from 1, to light them up |
| `sketch_faces` | `sketch`; optional `before` (a step) | The faces of the shown model that are left of the face the sketch lies on, per body, by their numbers from 1, [to tint them](sketches.md#the-model-behind-an-open-sketch); with `before`, in the model as it was before that step |
| `face_name` | `body`, `face` (its number in the mesh, from 1) | The name of the clicked face as `add_extrude` and `add_push_pull` take it, and whether it is `flat`; or a `problem` |
| `matching_regions` | `sketch`, `region` | The names of the other regions of the sketch that have the shape of that one, largest first (R-FEAT-004 C1) |
| `history` | `{}` | The steps of each part in their order, where the rollback bar stands, and what each step needs ([The history of a part](history.md)) |
| `history_move` | The same as the command `move_steps` | Whether that move would be taken, and why not |
| `step_shapes` | `part` | The shape of the part after each of its steps, also those after the rollback bar, with the faces each step made or changed and the step that made each face, for the [pictures of the steps](history.md#pictures-of-the-steps-and-split-view); it builds what is not built yet, so it is read [apart](#reading-apart) |
| `face_steps` | `body`, `face` (its number in the mesh, from 1) | The steps that made or changed the face, newest first, then the sketch it came from; for a face of a copy the pattern or mirror first ([History](history.md), R-HIST-015) |
| `step_settings` | `feature` | What a step was given, as its panel shows it when it is opened again, with the formulas of its settings (R-HIST-013) |
| `edge_pick` | `body`, `edge`; optional `chain` (Tangent chain, on when not given) | The names of the edges a click takes, as `add_fillet` and `add_chamfer` take them ([Fillets and chamfers](rounds.md)) |
| `inside_edges` | `body` | The names of every inside edge of the body, where its faces meet at more than 180 degrees through the material |
| `hole_sizes` | `{}` | The screws and heat-set inserts of the library, in mm, with thread, tap drill, the clearances close, normal and loose, heads, and the source of each number ([Holes and threads](holes.md)) |
| `hole_place` | `body`, `face`, `at` | The name of the face as `add_hole` takes it, and where the click is on it; or a `problem` for a face that is not flat |
| `threads` | `part` | The thread each tapped hole of the part records: standard, size, name, pitch, drill, hand, modelled or not, `depth` and `drilled` depth or `through` |
| `idler_offer` | `mirror` | Whether Make idler end can be used on the mirror, and why not ([Patterns, mirror and combine](patterns.md)) |
| `fit` | `holds` (the body that goes in), `fit`, `part` | Its size as `part` text, the gap with its name and source (`from`, `source`, `tested`), the `result` and the `sum` as text, how many `uses` the fit has, the four `fits`, or a `problem` ([Fits and sockets](fits.md)) |
| `measure` | `picks`: one or two | The size of each pick and, for two, what lies between them, in mm and degrees; `gone` when a picked part no longer exists ([Measure](measure.md)) |
| `bed_check` | `{}` | Whether each body fits the build volume of the chosen printer, how much too wide on each axis, and whether turning it would help ([Printers and the bed check](printers.md#the-bed-check)) |
| `export` | `{}` | The bodies that can be exported, and how exact the three qualities are ([Export](export.md)) |
| `imports` | `{}` | The bodies that came from files: file, name, colour, place, and whether each is a reference or a mesh ([Import and references](import.md)) |
| `rebuild` | `{}` | The steps and sketches of the [rebuild](rebuilding.md) that need someone: the only view that is read from the worker of the rebuild and not from the document |
| `sketches` | `{}` | Every sketch of the project in the order of the parts and their steps, with its part, tags, how many features use it and a key that changes when its shapes do ([The Sketches panel](sketch-copies.md), #61); its source or its instances, and with `into` why it cannot be linked into that part ([Linked sketches](linked-sketches.md)) |
| `interface` | `mate` or `feature` | The two parts of a joint with the clearances of the fits, its interface sketch and the settings of shape and cut ([Linked and interface sketches](linked-sketches.md)) |
| `coach` | `feature` | Why a failed step failed in plain words with the measured sizes and, when a size decides it, the largest tidy size that builds, tried within a second; read apart ([the coach](hints-and-coach.md), #64) |
| `sheets` | `{}` | The drawing sheets of the project in the order they were made, with size, orientation and parts ([Drawing sheets](drawings.md), #67) |
| `sheet_plan` | optional `parts`, `size`, `portrait`, `projection`, `layout` | Where the views of a new sheet would go, the largest scale at which they fit, and why when nothing does; read apart (#67) |
| `sheet` | `sheet` | A sheet as it is drawn: frame, title block and the lines of every view in mm on paper; read apart (#67) |
| `netlist` | `{}` | The project's parts, nets with the name shown, connections and layouts; empty until a layout or part makes one ([the netlist](electronics.md), #115) |
| `wiring_list`, `pin_map`, `presets`, `pin_list_preview`, `pin_header` | see the page | The [wiring list and the pin map](wiring.md) (#120) |
| `modules`, `design_check`, `mounting_plate_preview`, `reference_board_preview` | see the page | The finished boards of a project, their [mounting plate and their check](electronics-modules.md) (#121) |
| `schematic` | `{}` | The circuit drawn with symbols, lines and names ([the schematic](circuit-views.md)); also read apart (#128) |
| `print_feature_sizes` | `{}` | The printer's name and the nozzle, slip and hinge sizes that snap fits, hinges and springs take when none is given, each with whether the printer gave it ([print features](print-features.md), #136) |
| `variants` | `{}` | The parameters that can be varied, the columns, and the rows of the Variants tab with each value as typed and as shown ([Variants](variants.md)) |
| `variant_shapes` | optional `variants` | Each variant built with its values, or the first reason it cannot be; read apart |
| `batch_files` | `pattern`; optional `include` | The names of the files of a batch export, or the problem ([Variants and batch export](variants.md)) |
| `slot_map` | `{}` | The slots of the printer, and which slot each body and face uses ([Colours and filaments](print-colours.md)) |
| `print_processes` | `{}` | Each body with its process, and whether the Print tab is shown ([How each body is made](processes.md)) |
| `print_orient` | `body`; optional `face` | Up to six ways a body can lie, the recommended one first, with the reason |
| `print_supports` | optional `bodies` | The overhang areas of each printed body as it lies |
| `print_pack` | `{}` | The plates that packing would make, for `set_plates` |
| `print_plates` | `{}` | The plates kept in the document, and whether a packed body changed since |
| `sheet_edges` | `sheet` | What can be picked in the flat views of a sheet for a dimension; read apart ([Drawing sheets](drawings.md)) |
| `dimension_of` | `sheet`, `view`, `of` | What picked edges and corners measure, or why they cannot be dimensioned; read apart |
| `dimension_at` | `measured`, `place`, `at` | A dimension as it would be drawn with its label at a place |
| `import_plan` | `sheet` | What bringing the model's sizes into a sheet would add, and what got no place |
| `inserted_parts` | `{}` | Each `library_part` step with its part, size, mode, place and joint ([Inserting library parts](inserting-parts.md)) |
| `tolerance` | `feature`, `field`; optional `type`, `upper`, `lower`, `code` | The [tolerance of a size](tolerances.md), what typed values would come to, and the fits it can have |
| `tolerance_sizes` | `part` | The sizes of a part that can have a tolerance |
| `machined_faces` | `{}` | The [marks on faces](machined-faces.md#what-is-kept): name, finish, datum letter, whether the face is there, and its body and numbers |
| `geometric_tolerance` | `face`, or `sheet` and `tolerance` | The face in words, its datum letter, the characteristics with meaning, picture and why one does not fit, and the datums there are |
| `parts_list`, `parts_list_csv` | `{}` | The [bill of materials](bill-of-materials.md): what is made and bought, by process, through all placings, with what is not counted; and the same as a CSV file |
| `interference` | `positions`, `references` | Which bodies [share volume](assembly-explode.md), which of those are meant to, the tightest gap and what could not be checked |
| `interference_key` | `{}` | Differs when the result of a check is out of date |
| `studies` | `{}` | The [motion studies](motion-studies.md) as they are stored, each with its key, and the joints and motors that one can move |
| `study_key` | `study` | Differs when the result of a motion study is out of date |
| `motion_study` | `study` | Runs a study: where the parts stand and what the joints have at each moment, where it ended early, and what was left out; it can be stopped; also read apart |
| `motion_collisions` | `study`, `complete` | What hits what in a study, what comes close, and what was not checked; it can be stopped; also read apart |
| `button_presses` | `study` | For each switch whether the cap over it reaches it; it can be stopped; also read apart |
| `part_matches` | `feature`, `body`, `face`; optional `at`, `reach` | The joints an inserted part may make with a face, best first |
| `part_template` | optional `part`, `name`, `shelf`, `tags`, `source`, `settings`, `sizes` | A part of the project as a library template, or why it cannot be one ([The space library](space-library.md#the-publish-dialog)) |
| `machine_travel` | `{}` | Each machine in the project with its travel box, its feet and the bodies that reach into it |

The views `project` and `outline` are built by the same functions in `queries.h` that `hc_get_project()` and `hc_get_outline()` use, so the two ways
cannot disagree. An unknown view is `HC_NOT_FOUND`; arguments that are not JSON, or that the view does not accept, are
`HC_BAD_ARGUMENT`; each says why through `hc_last_error()`. A closed document is `HC_NO_DOCUMENT`.

### Reading apart

A view that takes seconds is read beside the window (A-API-1 P19, #177). `hc_query_apart(context, view, arguments, &apart)` takes a copy of what the view needs on the window's
thread; `hc_read_apart(apart, stop, user, &result)` reads it on any thread and does not touch the context; the `stop` callback, or `hc_stop`, ends it with `HC_STOPPED`;
`hc_free_apart` frees the copy. Only views a module lists as read apart can be read so (the fourth field of its line in `modules.cpp`, joined by `core::apart_views_of()`); `modules.cpp` shows which: the slow ones of the sketch, the step pictures, variants, print preparation, drawing sheets and the library. The shell does it with
`Project::queryApart()` and `Project::readApart()` inside a `LatestJob` ([Window and projects](window.md#state-and-threads)).

**To add a view:** describe its arguments as `query:<view>` and its answer as `view:<view>` in `hc_schema.json`, and add it to
the table `views()` of the module it belongs to (for instance `sketch_views::views()` in `sketch/views.cpp`). `core::views()` in
`queries.cpp` joins the tables of all modules; `every_view_is_in_the_schema` in `tests/core/query_test.cpp` compares that registry with
the schema and fails until both are there. A new view does not change the schema version; changing the shape of an existing one does.

### Previews

`hc_request_preview(context, command, &number)` asks for the ghost of what a command would make (R-FEAT-008) without running it: `Document::preview()` applies the
command to a copy, `eval::preview_plan()` picks the one step it adds or changes, and the `eval::Previewer` of the context computes it against the shapes the
rebuild already has, on a thread of its own. The call returns at once; the event `preview_ready` (number) says when `hc_take_preview(context, &result, &mesh)` can hand
the ghost over once, as `preview` in the schema: the step, whether it can be built and why not, and whether the mesh is what it takes away. A newer request drops an
older one that is not ready; `hc_cancel_preview` drops all when the tool ends. The document, its revision and its undo list stay as they are. How the thread works is on
[Rebuilding the model](rebuilding.md#previews); the window's side (`PreviewGhost`) is on [Extrude, Revolve, Sweep and Loft](model-tools.md). The code is in `src/core/hc_preview.cpp`
and `src/core/eval/preview.cpp`.

## Models are replaced, never changed

A `Model` holds pointers to parts, and a part to features, and none of them ever changes. A command makes a new model that
shares everything it did not touch. So:

- Undo puts the model from before back, which makes it exact. There are no reverse commands to write or to get wrong.
- A step costs the memory of what it changed plus one pointer per part, and one per feature of a part it changed. There is
  no limit on steps.
- `snapshot()` is safe to hand to another thread.
- Events come from comparing the two models, so no command can forget to mention something.

## Commands

A command is JSON with `schema`, `id`, `type`, `args` and, if it belongs to a drag or a dialog, `group`:

`{"schema":1,"id":"c2","type":"add_extrude","args":{"part":"part-1","width":40,"depth":20,"distance":10}}`

| Type | Arguments | Undo text in the Edit menu |
|---|---|---|
| `create_part` | `name` | Undo Create Box |
| `rename_part` | `part`, `name`; changes every formula that reads its settings | Undo Rename Base |
| `delete_part` | `part`; refused while other places use [a setting it exposes](parameters.md#what-a-name-means) | Undo Delete Base |
| `add_extrude` | `part`, `width`, `depth`, `distance` | Undo Extrude 1 |
| `edit_extrude` | `feature` and at least one of `width`, `depth`, `distance` | Undo Edit Extrude 1 |
| `rename_feature` | `feature`, `name` | Undo Rename Plate |
| `delete_feature` | `feature`; the rollback bar stays after the same step | Undo Delete Plate |
| `roll_back` | `part`, `at`: a step, `start` or `end` ([The history of a part](history.md)) | Undo Roll back to Extrude 1 |
| `suppress_steps` | `features`, `suppressed` | Undo Suppress Extrude 1 |
| `move_steps` | `features`, optional `before`; refused when a step would come before one it needs | Undo Move Extrude 1 |
| `add_parameter` | `name`, `formula`; optional `kind`, `group`, `part`, `exposed` ([Parameters and formulas](parameters.md)) | Undo wall |
| `edit_parameter` | `parameter` and at least one of `formula`, `kind`, `group` | Undo Edit wall |
| `rename_parameter` | `parameter`, `name`; changes every formula that uses it | Undo Rename wall |
| `delete_parameter` | `parameter`; for one in use also `replacement`: `{"value":"now"}` or `{"parameter":"parameter-2"}` | Undo Delete wall |
| `move_parameter` | `parameter`; `part`, or none for the project | Undo wall |
| `use_parameter` | `places`: each a `feature` and a `field`; `name` for a new parameter, or `parameter` | Undo wall, the name of the parameter |
| `arrange_parameters` | `parameters`, and `group`, `before` or both | Undo wall, the name of the first one |
| `paste_parameters` | `text`; optional `group`, `choices` by name | Undo Paste Fits |
| `set_printer` | `printer` with `id`, `name`, `values`; none takes it away | Undo Change Printer |
| `set_stock` | `part`, and `stock` as for a printer | Undo Change Stock |
| `use_stock` | `stock`, and one or more of `project`, `parts`, `next`, `laid`: [what it is used for](stock.md#in-a-project); without `stock` it takes it away | Undo Change Stock |
| `change_stock` | `id`, and `actual`, `reset` or `milled` | Undo Change Stock |
| `add_stock_cut` | `length`; optional `width`, `grain`, `at`, `angle`, `saw`, `name`, `create`: [a new part cut from the stock](stock-cuts.md) | Undo, the name of the part |
| `edit_stock_cut` | `feature`, and what changes of the same | Undo, the name of the step |
| `add_stock_bar` | `length`; optional `width` (a plate needs it), `at`, `stock`, `name`, `create`: [a new part from metal](metal-stock.md) | Undo, the name of the part |
| `edit_stock_bar` | `feature`, and what changes of `length`, `width`, `at` | Undo, the name of the step |
| `set_tolerance` | `feature`, `field`, `type` (`none`, `plusMinus`, `deviations`, `limits`, `fit`); `upper`, `lower` or `code`: [how far a size may be off](tolerances.md) | Undo, the name of the step |
| `set_sheet_tolerance` | `sheet`, `dimension`, `type`, and the same values, for a dimension that only the sheet has | Undo, the sheet |
| `mark_machined`, `unmark_machined` | `faces` (each a `body` and a `face`) or `marks`; optional `finish` in µm: [machined faces](machined-faces.md) | Undo, the marks |
| `set_datum`, `remove_datum` | `face`, optional `letter` and `move`; or `mark` | Undo, the mark |
| `add_geometric_tolerance`, `set_geometric_tolerance`, `move_geometric_tolerance`, `remove_geometric_tolerance` | `sheet`, `face` or `tolerance`, `characteristic`, `value`, `datums`, `at` | Undo, the sheet |
| `add_joint` | `kind`, `first`, `second`; optional `depth`, `length`, `thickness`, `shoulder`, `diameter`, `edge`, `spacing`, `screw`, `gap`, `fingers`, `otherFace`, `all`, `create`: [a joint of two parts](joinery.md), or of every pair like it | Undo, the kind of joint |
| `edit_joint` | `feature`, and what changes of the same; `all` for those made with it | Undo, the name of the step |
| `add_glue_up` | `length`, `width`; optional `board`, `moved`, `at`, `name`, `create`: [a panel from boards](cabinets.md#boards-that-are-only-numbers) | Undo, the name of the part |
| `edit_glue_up` | `feature`, and what changes of the same | Undo, the name of the step |
| `add_cabinet` | `width`, `depth`, `height`; optional `at`, `back`, `create`: [five panels with their joints](cabinets.md) | Undo, the cabinet |
| `edit_cabinet` | `feature`, and what changes of the same | Undo, the cabinet |
| `add_drawers` | `cabinet`, `count`, `heights` (`even` or `graduated`), `fronts` (`overlay` or `inset`); optional `slides`, `choices`, `box`, `bottom`, `create` | Undo, the drawers |
| `edit_drawers` | `feature`, and what changes of the same | Undo, the drawers |
| `edit_panel` | `feature`, and `stock`, `offset` or both | Undo, the name of the panel |
| `fix_fit` | `joint`: give the part that enters it [the length that closes it](test-fit.md#fix-fit-finds-the-length-by-trying) | Undo, the name of the joint |
| `set_build_order` | `parts`: the member's [order of assembly](test-fit.md#the-order) | Undo Build order |
| `insert_instance`, `set_instance`, `move_instances`, `delete_instances`, `create_assembly`, `regroup_instances`, `dissolve_assembly` | The placed parts and sub-assemblies ([Assembly](assembly.md)); `set_instance` with `grounded` chooses the one that stays still | Undo, with the name of the part or "3 parts" |
| `unlink_sketch`; `add_interface_sketch`, `add_interface`, `edit_interface` | `feature`; `mate`; `sketch`, `adds`, `depth`, `fit`, `gap` ([Linked and interface sketches](linked-sketches.md)); `copy_sketch` with `linked` makes a linked copy | Undo |
| `add_mate`, `edit_mate` | `type`, `still`, `moving`; optional `into`, `offset`, `align`, `reverse`, `limits`, `values`: a [joint of the assembly](assembly-joints.md) | Undo, such as "Slider: Carriage on Rail" |
| `repeat_mate`, `delete_mates` | `mate` and `instances`: Same as first; `mates` | Undo |
| `add_placing`, `edit_placing`, `delete_placings` | `kind` (`centre`, `concentric`, `distance`, `align`, `spacing`, `symmetric`, `angle`, `lock`) and `ends`, the part that moves first; optional `into`, `along`, `value`, `off`, and `without` for those that give way; to change it `placing` and what changes; `placings`: [Positioning parts](assembly-positions.md) | Undo, such as "Centre on: Display" |
| `accept_offer` | `instance`, `at`, `still`, optional `cut`: puts a dropped part where it was offered, joins it and cuts its holes | Undo, one step |
| `add_automatic_mates`, `settle_mates` | What the upkeep of the window sends after `mate_upkeep` | Part of the undo step before it |
| `add_link`, `edit_link`, `delete_links` | `kind`, `drivers`, `driven`; optional `name`, `sizes`, `reverse`, `steps`, `microsteps`: a [link between joints](assembly-links.md); to change it `link` and what changes, with `follow` for sizes that are read from the part again; `links` | Undo |
| `add_gear_pair`, `edit_gear_pair`, `move_gear`, `drive_gear` | A face with a place or two `shafts`, `ratio` or `teeth`, `module`, `angle`, `backlash`, `width`; to change it `link` and what changes; `link` and `direction`; `mate`, `motor`, `side`, `movement`: [Printed gears](gears.md) | Undo |
| `add_belt_drive`, `edit_belt_drive`, `snap_motor` | `pulley`, `idlers`, `clamp`, `closed`, `loop`, `slot`; to change it `link` and what changes; `motor`, `rail`, `end`, `side`, `out`, `beside`, `pulley`: [Belts and pulleys](belts.md) | Undo |
| `set_weight`, `swap_mechanisms` | `part` with `density` in kg/m³, `kg` or `clear`; `instances` and the `library` part that takes their place: [Lift mechanisms](lift-check.md) | Undo |
| `add_drive`, `edit_drive`, `delete_drives` | `mate` and optional `speed` in rpm or mm/s; `drive` with `speed`, or `follow` for the speed of the part; `drives` | Undo |
| `add_study`, `edit_study`, `delete_studies` | `kind` (`turn`, `travel`, `press`, `custom`); optional `mate`, `name`, `plots`, `collisions`, `references`, and `rows` of a custom one: what a [motion study](motion-studies.md) asks; to change it `study` and what changes; `studies` | Undo |
| `drive_joint` | `mate`, `value`, optional `freedom`: brings a joint there with all that goes with it, or as far as a limit lets it, which a notice says | Undo, one step for a whole run |
| `add_job`, `change_job` | `machine` with `id` and `name`, `body`; optional `blank`, `zero`, `name`, `material`, and `travel` of the machine for the check that the blank fits; to change it `job` and what changes ([Machining jobs](machining-jobs.md)); to make it optional `fromModel`, with the [cuts of the model](toolpaths.md#which-cuts-a-part-asks-for) | Undo, the name of the job |
| `add_setup`, `change_setup`, `delete_setup` | `job`, or `setup` for one that exists; optional `flip` (`none`, `x`, `y`) and `pins`, or `diameter` for two pins in the margin, with another `margin` in the same step ([Jobs that cut both sides](two-sided-jobs.md)). The last setup of a job stays | Undo, the setup |
| `import_board` | `outline` and `top`, `bottom` or both, each with `name`, `text` and, when the file names none, `unit`; optional `holes`, `thickness`, `copper`, `bottomFromBelow`, `name`, and `job` as `add_board_job` takes it ([Milling a circuit board](board-milling.md)) | Undo, the board as a part, with its job when asked |
| `add_board_job` | `machine`, `body` of a board; optional `bits` | Undo, the job with its setups, isolation, holes and outline |
| `change_height_map`, `set_heights`, `load_heights` | `setup` with `on`, `columns` and `rows`; the readings of points, or the `text` of a file of results ([Height map](height-map.md)) | Undo |
| `add_carved_relief`, `edit_carved_relief` | `depths` as text, `width`, `depth`; optional `height`, `base`, `high`, `smoothing`, `fade`, `stock`, `raised`, a `face` with `at`, `x`, `y` and `angle` ([Reliefs](reliefs.md)) | Undo |
| `add_model_operations` | `setup` | Undo, an [operation for each shape](toolpaths.md#which-cuts-a-part-asks-for) that has none yet |
| `add_operation`, `change_operation`, `move_operation`, `delete_operation` | `setup` and `type`, or `operation`; optional `name`, `bit` or `tool`, `need`, `settings`, `depthFromBlank` ([a typed depth](toolpaths.md#from-where-a-depth-counts)), `limits` of the machine, `geometry`, `on`; to move it `to` and another `setup` | Undo, the operation |
| `renumber_tools` | `job` | Undo; the bits of the job are T1, T2 and so on in the order of use |
| `delete_job` | `job` | Undo, the name of the job |
| `set_type` | `type`, `basedOn`, `toolSets`; all three are replaced | Undo Change Project type, or Undo Change Tool sets |
| `set_units` | `units`: `mm`, `in_fractions` or `in_decimals` | Undo Change Units |
| `add_plane` | `part`, `base` (`top`, `front` or `right`), `offset`; a datum plane | Undo Plane 1 |
| `set_origin` | `feature`, and `x` and `y` or neither, `create`: [the origin of a sketch](sketches.md#the-origin) | Undo Sketch 1 |
| `attach_sketch` | `feature`, `attachment`: [what the sketch lies on](sketches.md#what-the-file-says) | Undo Sketch 1 |
| `add_sketch` | `part`, `entities`, `constraints`; optional `attachment`, and `onto` for a projected sketch; solved before it is kept, refused when it cannot be ([Sketch solver](sketch-solver.md)) | Undo Sketch 1 |
| `drag_sketch` | `feature`, `entity`, `at` (`start`, `end` or `center`; none for a point), `to` as x and y in mm; one step of a drag | Undo Sketch 1 |
| `draw_shape` | `feature`, `shape`, `points`; optional `values`, `sides`, `clockwise`, `across`, `from`, `automatic`, `reach` ([Drawing in a sketch](sketch-drawing.md)) | Undo Sketch 1 |
| `edit_sketch` | `feature`, `tool`; as the tool needs them `entities`, `points`, `size`, `reach` ([Changing a sketch](sketch-editing.md)) | Undo Sketch 1 |
| `set_construction` | `feature`, `entities`, `construction` | Undo Sketch 1 |
| `add_rule` | `feature`, `type`, `items`: shapes, or with `at` a point of one; for a size also `value`, `turned`, `label` ([Rules of a sketch](sketch-rules.md)) | Undo Sketch 1 |
| `change_rule` | `feature`, `rule`, and `value` for another size or `measure` to only show it; optional `remove`, the rules that give way | Undo Sketch 1 |
| `place_label` | `feature`, `rule`, and `at`, the place of its label; without it the label finds its own ([Dimensions of a sketch](dimensions.md)) | Undo Sketch 1 |
| `restate_rule` | `feature`, `rule`, and `type` for radius or diameter, or `flip` for another angle; nothing moves | Undo Sketch 1 |
| `set_corners` | `feature`, `entity` (a line of the closed shape), and one of `preset`, `own`, `join`, `corner` with `to`, or `group` with `finish`; `value` with a preset or a group ([Corners of a shape](corners.md#the-command-set_corners)) | Undo Sketch 1 |
| `set_polygon_sides` | `feature`, `entity` (a side or the construction circle), `sides` ([A polygon after it is drawn](polygons.md)) | Undo Sketch 1 |
| `add_sketch_pattern` | `feature`, `entities`; optional `count`, `spacing`, `angle` or `line`, the same with `2` for a grid, or `circular` with `total` and `centre` or `about`, `create` ([Patterns in a sketch](sketch-patterns.md)) | Undo Sketch 1 |
| `change_sketch_pattern` | `feature`, `pattern`, and what changes of these | Undo Sketch 1 |
| `break_pattern_link` | `feature`, and `entity` (a copy) or `pattern` (all of its copies) | Undo Sketch 1 |
| `delete_sketch_pattern` | `feature`, `pattern`: the copies go, the originals stay | Undo Sketch 1 |
| `turn_polygon` | `feature`, `entity`; optional `angle`, which a rule then holds, and `create`; without an angle it turns by half a corner ([A polygon after it is drawn](polygons.md)) | Undo Sketch 1 |
| `remove_rules` | `feature`, `rules` | Undo Sketch 1 |
| `hide_rules` | `feature`, `rules`, `hidden`; only their marks | Undo Sketch 1 |
| `project_edges` | `feature`, `edges`: each the `feature` and the `path` of an edge ([Projected edges](projected-edges.md)) | Undo Sketch 1 |
| `relink_edge` | `feature`, `entity`, `edge`: the new source of a projected edge | Undo Sketch 1 |
| `break_link` | `feature`, `entities`: they become ordinary shapes, locked in place | Undo Sketch 1 |
| `project_feature` | `feature` (the sketch), `named` (a feature of a part), `on`: all its edges in, or out again ([Projected edges](projected-edges.md#by-name-project-from-part)) | Undo Sketch 1 |
| `add_from_sketch`, `show_overlay`, `place_overlay`, `hide_overlay`, `copy_overlay`, `remove_overlay` | [Another sketch in the open one](reference-overlays.md#commands-and-view) | Undo Sketch 1 |
| `add_part_shape`, `show_part_shape` | [The shape of a library part](part-shapes.md#into-the-open-sketch) in a sketch | Undo Sketch 1 |

- IDs are the sort and a number, `part-1` or `extrude-1`. Each sort counts on its own, and the last numbers are part of the
  document, so the ID of something deleted is not given out again. After an undo it is, because the document is then
  exactly what it was.
- `id` is the sender's choice. One that is already in the log is refused. After an undo it may be sent again.
- Commands that follow each other with the same `group` are one undo step. Any other command, an undo or a redo ends it.
- `width`, `depth` and `distance` of an extrude are millimetres as a number, or a formula as text: `"wall + 10"`. So are the sizes in `add_rule`,
  `change_rule`, `draw_shape` and `edit_sketch`, with degrees for an angle.
- Each command that takes a formula takes `create` as well: parameters that it [makes first](parameters.md#from-a-typed-text-to-a-body), in the same undo step.
- Width and depth stand in for a sketch until a feature can use one (issue 29).

## Modules: who owns a command or a view

Each module of the core owns its commands and views as tables, and `src/core/modules.cpp` lists the modules, one line each (#186):

| Module | Commands | Views | Examples for the tests |
|---|---|---|---|
| `project` | `project_commands.cpp`: parts, planes, names, type, units | `queries.cpp`: `project`, `outline` | `tests/core/examples/project.h` |
| `extrude` | `features/extrude_commands.cpp`: `add_extrude`, `edit_extrude`, `add_push_pull`, `edit_push_pull` | `features/extrude_views.cpp`: `face_name`, `matching_regions` | `tests/core/examples/extrude.h` |
| `shapes` | `features/shape_commands.cpp`: `add_`/`edit_` `revolve`, `sweep`, `loft` ([Extrude, Revolve, Sweep and Loft](model-tools.md)) | none | `tests/core/examples/shapes.h` |
| `holes` | `features/hole_commands.cpp`: `add_hole`, `edit_hole` ([Holes and threads](holes.md)) | `hole_sizes`, `threads`, `hole_place` | `tests/core/examples/holes.h` |
| `patterns` | `features/pattern_commands.cpp`: `add_`/`edit_` `pattern`, `mirror`, `combine`, `idler_end` ([Patterns, mirror and combine](patterns.md)) | `idler_offer` | `tests/core/examples/patterns.h` |
| `shells` | `features/shell_commands.cpp`: `add_`/`edit_` `shell`, `draft` ([Shell and draft](shells.md)) | none | `tests/core/examples/shells.h` |
| `splits` | `features/split_commands.cpp`: `add_`/`edit_` `split`, `lip`; `add_enclosure` ([Split and two-part enclosure](splits.md)) | none | `tests/core/examples/splits.h` |
| `fits` | `features/fit_commands.cpp`: `add_`/`edit_` `socket`, `add_fit_test`, `save_fit`, `set_machine`; the view `fit` ([Fits and sockets](fits.md)) | `fit` | `tests/core/examples/fits.h` |
| `rounds` | `features/round_commands.cpp`: `add_`/`edit_` `fillet`, `chamfer` ([Fillets and chamfers](rounds.md)) | `edge_pick`, `inside_edges` | `tests/core/examples/rounds.h` |
| `flex` | `features/flex_commands.cpp`: `add_`/`edit_` `snap_fit`, `living_hinge`, `spring`, `diffuser` ([Snap fits, living hinges and springs](print-features.md)) | `print_feature_sizes` | `tests/core/examples/flex.h` |
| `edge_profiles` | `features/edge_profile_commands.cpp`: `add_edge_profile`, `edit_edge_profile` ([Edge profile](edge-profiles.md)) | none | `tests/core/examples/edge_profiles.h` |
| `variants` | `params/variant_commands.cpp`: `vary_parameter`, `add_variant`, `change_variant`, `delete_variant`, `move_variant`, `use_variant` ([Variants and batch export](variants.md)) | `variants`, `batch_files`; `variant_shapes` (read apart) | `tests/core/examples/variants.h` |
| `attach` | `attach/commands.cpp`, `attach/projection_commands.cpp`, `attach/named_features.cpp`, `attach/overlay_commands.cpp` ([Another sketch in the open one](reference-overlays.md)), `attach/links.cpp` ([Linked sketches](linked-sketches.md)) | `attach/views.cpp`, `attach/named_features.cpp` | `tests/core/examples/attach.h` |
| `sketch` | `sketch/commands.cpp`, `sketch/dimension_commands.cpp`, `sketch/pattern_commands.cpp` | `sketch/views.cpp` | `tests/core/examples/sketch.h` |
| `params` | `params/commands.cpp` | `params/views.cpp` | `tests/core/examples/params.h` |
| `history` | `history/history.cpp`: `roll_back`, `suppress_steps`, `move_steps`, and `replace_step` (`history/replace_step.cpp`) | `history/views.cpp`: `history`, `history_move`; `history/face_steps.cpp`: `face_steps`, `step_settings`; `history/step_shapes.cpp`: `step_shapes` (also read apart) | `tests/core/examples/history.h` |
| `measure` | none | `measure_views.cpp`: `measure` ([Measure](measure.md)) | `tests/core/examples/measure.h` |
| `print` | `print/process.cpp`: `set_process`; `print/slot_commands.cpp`: `set_slot`, `set_filament`, `set_quantity`; `print/orient_views.cpp`: `set_orientation`; `print/plates.cpp`: `set_plates`, `move_on_plate` | `bed_check`, `print_processes`, `slot_map`, `print_orient`, `print_supports`, `print_pack`, `print_plates` ([Printers and the bed check](printers.md), [Colours and filaments](print-colours.md), [Orient, supports and packing](print-preparation.md)) | `tests/core/examples/print.h` |
| `exchange` | `exchange/import_commands.cpp`: `import`, `move_reference` ([Import and references](import.md)); the functions of `hc_export.cpp` ([Export](export.md)) and `hc_import.cpp` | `exchange/views.cpp`: `export`; `exchange/import_commands.cpp`: `imports` | `tests/core/examples/exchange.h` |
| `artwork` | `artwork/commands.cpp`: `add_artwork`, `edit_artwork` ([Decoration and inlay](decoration.md)); the texts of a sketch, `add_`/`edit_`/`delete_sketch_text`, are the module `sketch`'s (`sketch/text_commands.cpp`) | `artwork/views.cpp`: `artwork`, `text_outlines` | `tests/core/examples/artwork.h` |
| `inlay` | `inlay/commands.cpp`: `add_inlay`, `edit_inlay` | none | `tests/core/examples/inlay.h` |
| `turning` | `turning/commands.cpp`: `start_turning`, `add_turning`, `edit_turning` ([Turning profile and template](turning.md)) | `turning/views.cpp`: `turning`, `turning_template` | `tests/core/examples/turning.h` |
| `drawing` | `drawing/commands.cpp` with `dimension_commands.cpp`, `section_commands.cpp`, `hole_table_commands.cpp`, `geometric_tolerance_commands.cpp` ([Drawing sheets](drawings.md)) | `sheets`, `sheet_plan`, `sheet`, `sheet_edges`, `dimension_of`, `dimension_at`, `geometric_tolerance`, `import_plan` | `tests/core/examples/drawing.h` |
| `electronics` | `electronics/commands.cpp` ([The project netlist](electronics.md)), with `board_commands.cpp` ([Circuit boards](circuit-boards.md)), `route_commands.cpp` and `board_template.cpp` ([Route assist](route-assist.md)), `linked_commands.cpp`, `linked_reload.cpp` and `linked_copy.cpp` ([Boards linked from KiCad](kicad-link.md)), `proto_commands.cpp` ([Proto boards](proto-boards.md)), `wiring_commands.cpp` and `pin_commands.cpp` ([Wiring list and pin map](wiring.md)), `module_commands.cpp` ([Modules and mounting plate](electronics-modules.md)) | `netlist`; `board_check`, `trace_preview`, `spot_preview` (`board_views.cpp`); `route_assist` (`route_commands.cpp`); `linked_boards` (`linked_views.cpp`); `proto_board`, `joined_holes`, `hole_preview` (`proto_views.cpp`); `wiring_list`, `pin_map`, `presets`, `pin_list_preview`, `pin_header` (`wiring_views.cpp`); `modules`, `design_check`, `mounting_plate_preview`, `reference_board_preview` (`module_commands.cpp`) | `tests/core/examples/electronics.h` |
| `library` | `library/insert_commands.cpp`: `insert_part`, `edit_part`, `update_part`; `library/sketch_shapes.cpp`: `add_part_shape`, `show_part_shape` ([Inserting library parts](inserting-parts.md), [The shape of a library part](part-shapes.md)) | `inserted_parts`, `part_matches`, `parts_list`, `parts_list_csv`, `part_template`, `machine_travel`, `part_shapes` | `tests/core/examples/library.h` |
| `stock` | `stock/project.cpp`: `use_stock`, `change_stock`; `stock/cut.cpp`: `add_stock_cut`, `edit_stock_cut`, `add_stock_bar`, `edit_stock_bar`; `stock/glue_up.cpp`: `add_glue_up`, `edit_glue_up`; `stock/cut_list.cpp`: `set_cut_list` ([Lumber and sheet goods](stock.md), [Cutting parts from stock](stock-cuts.md), [Cut list](cut-list.md)) | `stock`, `stock_cuts`, `glue_ups`, `glue_up_preview`; `cut_list`, `cut_list_csv`, `lumber_order`, `sheet_layout` (also read apart) | `tests/core/examples/stock.h` |
| `tolerance` | `tolerance/commands.cpp`: `set_tolerance`, `set_sheet_tolerance` ([Tolerances and fits](tolerances.md)) | `tolerance/views.cpp`: `tolerance`, `tolerance_sizes` | `tests/core/examples/tolerance.h` |
| `marks` | `marks/commands.cpp`: `mark_machined`, `unmark_machined`, `set_datum`, `remove_datum` ([Machined faces](machined-faces.md)) | `marks/commands.cpp`: `machined_faces` | `tests/core/examples/marks.h` |
| `joints` | `joints/commands.cpp`: `add_joint`, `edit_joint` ([Joinery](joinery.md)) | `joints/views.cpp`: `joints`, `joint_preview` | `tests/core/examples/joints.h` |
| `cabinets` | `cabinets/commands.cpp`: `add_`/`edit_` `cabinet`, `drawers`, and `edit_panel` ([Cabinets, drawers and panels from boards](cabinets.md)) | `cabinets/views.cpp`: `cabinets`, `cabinet_preview` | `tests/core/examples/cabinets.h` |
| `assembly` | `assembly/fix_fit.cpp`: `fix_fit`; `assembly/build_order.cpp`: `set_build_order` ([Test fit and build order](test-fit.md)); `assembly/instance_commands.cpp` ([Assembly](assembly.md)); `assembly/mate_commands.cpp`, `offers.cpp` ([Joints](assembly-joints.md)); `assembly/link_commands.cpp` ([Links and motors](assembly-links.md)); `assembly/gear_commands.cpp`, `gear_motors.cpp` ([Printed gears](gears.md)); `assembly/study_commands.cpp` ([Motion studies](motion-studies.md)); `assembly/interface_commands.cpp` ([Interface sketches](linked-sketches.md)) | `assembly/views.cpp`: `test_fit`, `build_order` (both also read apart); `instance_views.cpp`: `assembly`; `mate_views.cpp`: the `mate_` views; `link_views.cpp`: `links`, `link_preview`, `drive_preview` (also read apart); `gear_views.cpp`: `gear_plan`, `mesh_check` (both also read apart); `study_views.cpp`: `studies`, `study_key`, and `motion_study`, `motion_collisions`, `button_presses`, which are read apart; `interface_views.cpp`: `interface` | `tests/core/examples/assembly.h` |
| `plans` | `plans/choice.cpp`: `set_plan_set` ([Printed plans](plans.md)) | `plans/views.cpp`: `plan_set` (also read apart) | `tests/core/examples/plans.h` |
| `cam` | `cam/commands.cpp`: `add_`/`change_`/`delete_` `job`, `setup`, `operation`, `move_operation`, `add_model_operations` and `renumber_tools` ([Machining jobs](machining-jobs.md)) | `cam/views.cpp`: `jobs`, `job_plan`; `cam/choice_view.cpp`: `bit_choice`; `cam/toolpaths_view.cpp`: `toolpaths`; `cam/turn_view.cpp`: `setup_turn`; `cam/side_export.cpp`: `side_export` | `tests/core/examples/cam.h` |
| `board_milling` | `cam/board_commands.cpp`: `import_board`, `add_board_job` ([Milling a circuit board](board-milling.md)) | `cam/board_views.cpp`: `board_import`, `board_milling` (both also read apart) | `tests/core/examples/board_milling.h` |
| `height_map` | `cam/height_commands.cpp`: `change_height_map`, `set_heights`, `load_heights` ([Height map](height-map.md)) | `cam/height_views.cpp`: `height_map` (also read apart) | `tests/core/examples/height_map.h` |
| `carving` | `carving/commands.cpp`: `add_carved_relief`, `edit_carved_relief` ([Reliefs](reliefs.md)) | `carving/views.cpp`: `depths_of_relief`, `depths_of_model` (only read apart) | `tests/core/examples/carving.h` |

A line names the module, its commands, its views and its views read apart (`sketch` and `history` have some). A command or view that reads the bodies
says so in its own row of the table: a command with a function given its arguments (`always_needs_bodies` when it always does), a view with `true`;
`hc_api.cpp` reads these and keeps no list of names, and `what_names_faces_or_edges_says_it_needs_the_bodies` in `tests/core/schema_test.cpp` fails
when one that takes or gives a face or an edge by name in the schema does not say so (#226).

`builtin_commands()`, `core::views()` and `core::apart_views()` are joined from these tables; a name that two modules use throws `std::logic_error`
when they are first joined, and `every_module_has_examples_of_its_commands` in `tests/core/schema_test.cpp` checks that too. Each examples file
returns its commands in an order in which they can run in a new document; `tests/core/examples/start.h` holds the beginnings they share (a
part with an extrude, and a sketch on it) and `examples/all.h` lists the files, one per module.

```mermaid
flowchart LR
  list["modules.cpp<br/><small>one line per module</small>"] --> registry["builtin_commands()"]
  list --> views["core::views()"]
  list --> apart["core::apart_views()"]
  project["project_commands"] --> list
  extrude["extrude_commands"] --> list
  attach["attach"] --> list
  sketch["sketch"] --> list
  params["params"] --> list
```

**To add a command:** describe it in `hc_schema.json` as `command:<type>` and name it in the list under `command`; write its
function in its module and add it to that module's table `commands()`; add an example to the module's file in `tests/core/examples/`,
and a change that makes it to the module's file in `tests/core/walks/`. The tests of the schema and the random walk fail until all of this is done.

**To add a module** (a new feature such as Hole or Fillet): write its own `commands()` (and `views()` if it has any) in its own files,
add them to `hackcad_core` in `CMakeLists.txt`, give it one line in `modules.cpp`, its examples one file in `tests/core/examples/`
and its changes for the random walk one file in `tests/core/walks/`, each with one line in its folder's `all.h`, and the files to `core_tests`
in `tests/CMakeLists.txt`. It leaves `commands.cpp`, `queries.cpp`, `schema_test.cpp`, `query_test.cpp` and the tests of the document alone.

## The tests of the document

The document store is tested in three files of `tests/core/` (#187), which share `document_work.h` (the text of a document, a command that
must succeed, the reason of a refusal, the document of R-APP-001 TC-1, the members of an event):

| File | Tests |
|---|---|
| `document_log_test.cpp` | the log replays (R-APP-001 TC-1), refused commands change nothing (TC-2), the redo list and groups (R-APP-002 TC-2), IDs after a deletion (A-DOC-1 K5), snapshots |
| `document_events_test.cpp` | events and previews (R-APP-001 TC-3), the events of undo and redo |
| `document_walk_test.cpp` | `five_hundred_mixed_changes_there_and_back` (R-APP-002 TC-1), `every_example_there_and_back` |

**The random walk** makes 500 commands from seed 1, undoes them all, redoes them all and replays the log, comparing the document after each
step, and fails when a registered command was never made, naming its module (`the walk of the module params leaves out the command move_parameter`);
`every_module_has_a_walk` in `tests/core/schema_test.cpp` fails when a module with commands has no entry in `walks/all.h`, or an entry has no module (#225). `walks::Walker` (`tests/core/walks/walk.h`) makes one command a step from what
each module offers in its file of `tests/core/walks/` (`project.h`, `extrude.h`, `attach.h`, `sketch.h`, `params.h` and one file for each of the other modules with commands, listed in `walks/all.h`):

- changes of the document as a whole, taken one step in six (the parameters);
- changes of a part on a wheel of places `0, 1, 2 …` that chance turns; a place is a change of the part (rename it, add a plane, a block, a
  sketch, set the stock), of one of its features (delete or rename it), or the change a feature makes of itself by its type (`own`: a
  sketch takes the next of its eight changes in turn, a block a new distance, a plane a new name). A new change takes the next free place;
  a gap or a place taken twice throws;
- changes at steps of their own whatever chance says (groups of parameters, sizes that share one, changes of rules and circles);
- changes that wait for their turn and then take the place of the command chance chose (after step 300, the attach module projects an
  edge into a sketch, gives it another source and sets it free).

A new feature whose commands are on features of a new type adds its `own` change and takes no place. The walk makes the same 500 commands
and the same 501 documents as the single function it replaced: compared byte for byte when it was split.

**Every example there and back** runs each module's examples in a new document, undoes them one by one to the empty document, redoes
them and replays the log, comparing the text after each. A new command is covered by undo, redo and replay as soon as it has its example,
before the random walk makes it.

**A command or view of a sketch** reads its arguments with the helpers of `src/core/sketch/args.h` (namespace `core::sketch_args`):
`text`, `names_in`, `point_of`, `pair`, `problem`, and the types `Outcome` and `Changed`; the commands of `src/core/project_commands.cpp` and the
views of `src/core/attach/` use them too, so there is one copy of each (#180). A view finds a sketch by its ID with `find_sketch()`
there, and a clicked face of a body with `attach::clicked_face()` (`attach/body.h`), which also gives the refusals "There is no body …", the
kernel's reason, "The body has no such face." and "HackCAD cannot keep track of this face yet." (#235). The commands of `features/` and
`attach/` say `using namespace command_support;` (`src/core/command_support.h`) instead of naming each helper of `project_commands` and
`sketch_args`; it also has `step_type()` (the entry of the registry), `is_sketch()`, `part_id_of()` and `not_of_type()`, the refusal of an edit
of a feature of another type. A command that changes the drawing goes through
`sketch_commands::with_sketch()`; one that takes formulas for its sizes through `with_work()` in `sketch/commands.cpp`, which works the formulas out
first and lets the change give the formulas to keep. A view of `sketch/views.cpp` that answers what a command would do (`sketch_shape`,
`sketch_edit`, `sketch_rule`, `sketch_clash`) goes through `with_sketch_view()`, which works the formulas out, reads the sketch, and answers with
the `problem` when either fails.

## The schema

CMake turns `hc_schema.json` into bytes inside the core (`cmake/HackCADData.cmake`), so the file that is published is the
one that checks. `schema::check` knows only the keywords the file uses, and throws at any other instead of ignoring it.
A JSON Schema library would have been a new dependency for about 150 lines.

The version is 1. The `add_extrude` of issue 4, without `part`, was never published and does not count as a version. Every
command and event from now on that changes shape needs version 2 and a way to read version 1.

The file also describes the text of a document, which the core checks when it opens one.

## Events

Those of the document have one type, `document_changed`. The four of a rebuild, `rebuild_started`, `rebuild_step`, `rebuild_ended` and `rebuild_cancelled`, are on
[Rebuilding the model](rebuilding.md). One of a document:

`{"schema":1,"type":"document_changed","revision":5,"cause":"undo","added":[],"changed":[{"kind":"feature","id":"extrude-1"}],"removed":[],"undo":{"command":"add_extrude","name":"Extrude 1"},"redo":{"command":"edit_extrude","name":"Extrude 1"}}`

- `kind` is `part`, `feature`, `parameter` or `setting`. The settings have the IDs `units`, `type`, `toolSets` and `printer`.
- `cause` is `opened`, `command`, `undo` or `redo`. The first event of a document is `opened` and lists all that is in it.
- `undo` and `redo` say which step comes next, or are missing. The shell puts the words around the name, so they can be
  translated.
- `revision` grows with every change, also with undo, so a number never stands for two different contents.
- The text that `hc_poll_events` gives belongs to the context and lasts until the next call.

## Opening and saving

`hc_open`, `hc_save` and everything about crashes is on [Project files and recovery](files.md). Every command, undo and redo goes
through `core::Session`, which runs it in the `Document` and then writes it to the journal.

## Known limits

- **Views.** `hc_query` reads the views of the table above. Warnings, tables and toolpaths come with the features that own them (R-APP-916.C6).
- **Commands without a tool.** The schema has 229 commands. Each tool of the window sends its own; the tests send the rest.
- **Workspaces.** The tabs and their shortcuts (Ctrl+1 and on) exist in the [window](window.md), and `workspaces_test` covers them.
  R-APP-002.C6 asks for the shortcuts in every workspace; most workspaces have no tools yet, so that is not shown.
- **Refusals** are written to the program's log, not shown.
- The check for a repeated `id` reads the whole log. With very long logs, commands get slower in proportion.
- A command that changes nothing, such as a rename to the same name, is logged and is an undo step.
- The order of parts cannot change. Features of a part can (`move_steps`), but events have no word for an order: a reader that needs it reads the view `history` or `outline` after a change.
- Not there yet: the graph of references between features (A-DOC-1 P6).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The views of artwork, turning and the boards, and the modules `artwork`, `inlay` and `turning` (audit, #402) |
| 2 | 2026-12-30 | The views of the bill of materials and of the check for interference (#104) |
| 3 | 2026-12-30 | The view `toolpaths` and the command `add_model_operations` (#92) |
| 4 | 2026-12-30 | The views of the wiring list and the pin map (#120) |
| 5 | 2026-12-30 | A typed depth in `bit_choice`, `add_operation` and `change_operation` (#423) |
| 6 | 2026-12-30 | `box` and `notes` of a setup in `jobs`, `first` in the depth of `bit_choice` (#425) |
| 7 | 2026-12-30 | The views and commands of printed gears (#109) |
| 8 | 2026-12-30 | The view `schematic` (#128) |
| 9 | 2026-12-30 | The views and commands of belts and of the motor at a rail (#110) |
| 10 | 2026-12-30 | The views and commands of modules, mounting plates and typed boards (#121) |
| 11 | 2026-12-31 | The views `setup_turn` and `side_export`, and pins by diameter in `add_setup` and `change_setup` (#94) |
| 12 | 2026-12-31 | The view and the commands of positioning (#105) |
| 13 | 2026-12-31 | The commands and views of a board that is milled (#100) |
| 14 | 2027-01-01 | The view and the commands of lift mechanisms (#114) |
| 15 | 2027-01-01 | The views and the commands of motion studies (#111) |
| 16 | 2027-01-01 | The views and the commands of reliefs, `hc_depths.h` (#98) |
