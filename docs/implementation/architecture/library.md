---
title: Library parts and the Library rail
---

# Library parts and the Library rail

How ready-made parts are stored, read, searched and shown, as the code on `main` is built (#55). It implements R-LIB-001 (parts
as data only), R-LIB-002 (finding parts in the rail), R-LIB-003 (the starter set for 3D printing), R-LIB-014 (the shelves Motion
and Profiles) and R-LIB-016 (router bases, insert plates and measuring one), on the screens SCR-LIB-01 and DLG-LIB-03 and
the rule UXR-LIB-001. The library is the work of A-LIB-1; a part's file is M-LIB-1.

## From the files to the rail

```mermaid
flowchart TD
  recipes["tests/core/library/recipes*.cpp<br/><small>each part drawn with the model's commands</small>"] -->|"library_maker"| shipped["data/library/*.json<br/><small>the parts, built into the program</small>"]
  shipped --> load["library::load_library()<br/><small>part.cpp</small>"]
  space["space folder/library/*.json"] --> load
  member["member's folder/library/*.json"] --> load
  load -->|"hc_load_library, hc_library_text"| parts["LibraryParts<br/><small>src/shell/library_parts.cpp</small>"]
  parts -->|"hc_search_library"| rail["LibraryRail<br/><small>SCR-LIB-01 E1 to E3</small>"]
  parts -->|"hc_library_details, hc_library_mesh"| details["LibraryDetails<br/><small>SCR-LIB-01 E4, E5</small>"]
  load --> keep["library::keep()<br/><small>build.cpp</small>"] --> project["project file<br/><small>library/&lt;ID&gt;.json</small>"]
```

## A part is a file of data

One JSON file per part (`src/core/library/part.h` lists its fields): `format` 1, `id`, `version`, `name`, `shelf` (an ID of the
catalogue's shelves, such as `hardware` or `motion`), `exposed` (the open settings), `parameters` and `part` as `document.json` has
them, `sizes` (rows of formulas by setting), `connectors` (`axis` or `seat`, a point and a direction), `footprint` (cylinders, cones
and slots, which with a `corner` are rounded recesses, in formulas of the settings) and `metadata` (`source`, `standard`, `tags`, `bom`, `supplier`, `owner`, `licence`, `bought`, `process`,
and the `screw` of a router base). A part that comes in one size has no `sizes`.
`electronic` makes it a part for [circuit boards](circuit-boards.md): pins, pads, holes, outline, height and ports (#116), the `travel` of a switch for [Press buttons](motion-studies.md) (#111), and its `symbol` in [the schematic](circuit-views.md) (#128); its `board` makes it a [module](electronics-modules.md) with holes and ports (#121).
The part's frame: the seat on z = 0, the axis along z, what goes into the host below.

Three things let a part follow a length that people set (#66):

- a connector's point may be formulas of the settings, such as the far end of a profile at `length`; the seat is always numbers.
  `library::place_of()` works a connector out for a size and its settings;
- `counts` works out whole numbers: how many fit `every` so far `along` a length, at least one. A rail gets its holes this way, and the
  space that is left is shared by both ends (R-LIB-014 C6);
- a piece of the footprint may be cut `count` times, each `stepX` and `stepY` after the last.

`top` with the value `below` says that the part's working side points down in its own frame, as the shaft of a motor does; its
[shape from the top](part-shapes.md) is then seen from below. Any other value is refused (#339).

`spring` makes it a [mechanism with springs](lift-check.md) (#114): `kind`, the range `least` to `most` in a `unit` (`lb` or `kg`), for how many `pieces` it is stated, the `pattern` of its holes, its
mounting `rules`, and `example` when the figures are made up. Its connector `panel` is the face that carries the weight.

`process` is `cut` for a part that is sawn to length (R-LIB-014 C4) or `print`; a part without one is bought when `bought` says so.

`library::read_part()` checks a file before anything is worked out (R-LIB-001 C2 to C4):

- larger than 20 MB, more than 2,000 steps or 10,000 sizes: refused first, a large file in a folder without being read;
- not JSON, a newer `format`, no `id`, a step of an unknown type or without an ID, a size naming a setting the part does not have, an
  ID already in the library: refused with the fault and the step or size named;
- an entry it does not know, anything named like a script (`script`, `macro`, `code` and the like), or any text that looks like a
  link (`://`, `www.`, `file:`, `data:`, `javascript:`, `\\`): refused. Nothing in a file is run, loaded or followed, and the library
  code opens no connection and starts no process.

`load_library()` reads the built-in parts, then the `library` folder of the space's shared folder, then that of the member's own
folder, each in the order of the file names; hidden files are skipped. Refused files are kept with their reason and shown in the rail:
"1 library file not read: fix or remove it in the library folder.", each file and reason in its tooltip.

`library::build()` makes a size's solid by building the part as a one-part project with the size's values, so a library part is built
by the same rebuild as a member's part. `footprint()` makes what it cuts into its host.

## The built-in library

`data/library/*.json` is made by `library_maker` from the recipes in `tests/core/library/recipes.cpp` and, for Motion and
Profiles, `recipes_motion.cpp`, and `recipes_routers.cpp` for router plates (all draw with the helpers of `drawing.h`), which draw each part with the model's own commands and take its sizes from the tables of its standard; `library_part.the_built_in_files_are_those_of_the_recipes`
fails when a file is not what the recipes make, so a file is never changed by hand. The files are embedded in the program
(`cmake/HackCADData.cmake`), so the library is complete without a network (R-LIB-002 C7) and read-only (A-LIB-1 K3).

The starter set (R-LIB-003): socket, button and flat head cap screws, metric (M2 to M8) and inch (#4 to 1/4 in), each with its lengths;
hex nuts, nyloc nuts and flat washers for the same sizes; hex standoffs for M2.5 and M3; heat-set inserts for M2 to M5 and 1/4-20; a
6 × 2 mm disc magnet (Hardware); the ball bearings 625, 608 and 688 (Motion). Each names its standard as its source. The shelf Machines holds
the Shapeoko 3 XL, a [machine](inserting-parts.md) drawn from its maker's published sizes (#65).
The two lift-top mechanisms on the shelf Hardware (#114) are **examples with made-up sizes and ranges**, not products; the details and the panel say so.
The side-mount drawer slide, in eleven lengths, came with the [drawers](cabinets.md#the-slides) (#77).

### Motion and Profiles (R-LIB-014)

22 parts came with #66. Every source below was checked on 2026-12-25; the part's own `source` says the same in short, and is shown in
the details.

| Parts | Process | Where the sizes come from |
|---|---|---|
| V-slot 2020 and 2040, C-beam 40 × 80 | cut | The drawing [bd-vslot](https://github.com/keeeal/bd-vslot) of the OpenBuilds profiles (commit 607d49e852), compared with [openscad-openbuilds](https://github.com/mazerte/openscad-openbuilds) (commit 3b8cc7898a). Drawn with sharp corners |
| NEMA 14, 17 and 23 stepper motors | bought | The maker's drawings: Changzhou Songyang SY35ST28-0504A, SY42STH47-1206A and SY57STH56-2006A. The flat of the shaft (#109, checked 2026-12-30) is 0.5 mm deep: for 14 and 17 from Pololu's [product 1208](https://www.pololu.com/product/1208) and [1200](https://www.pololu.com/product/1200), which do not say how long it is, so it is drawn up to the pilot; for 23 from the drawing SY57STH76-2804A of the same series, 15 mm long. The body of the NEMA 23 is simplified |
| V-wheel kit, with plain and with eccentric spacer | bought | The maker's pages (OpenBuilds, archived 2024-06-24 and 2015-01-22); the wheel's flat from bd-vslot, the eccentric's boss and offset from openscad-openbuilds; the plain spacer of 6 mm as in the maker's plates |
| Gear motor N20, shaft of 3 mm (#103) | bought | Pololu's drawing "Micro Metal Gearmotors with precious metal brushes, NO encoder" of 3 April 2024, [page 4](https://www.pololu.com/file/0J949/micro-metal-gearmotor-dimensions.pdf) (checked 2026-12-28): 12 × 10 mm, gearbox 9 mm, motor 15 mm, boss Ø4 × 0.7 mm, shaft Ø3 reaching 10 mm, two M1.6 screws 9 mm apart. The flat of the shaft is drawn since #109 (2.5 mm across). The rear end and the threads are not drawn. **Our own:** its [mount](inserting-parts.md#a-part-with-its-mount), two walls of 2 × 10 × 8 mm with 0.2 mm play, and screw holes of 2 mm; not printed or tried |
| Anti-backlash nut block TR8 | bought | Hole spacing from the maker's page (OpenBuilds); outline from openscad-openbuilds. **Estimate:** the blocks for 2 and 4 mm lead are taken to be the same as for 8 mm |
| Ball bearings 625, 608, 688 | bought | ISO 15 |
| Lead screw TR8 with 2, 4 and 8 mm lead, smooth rod 8 mm | cut | Nominal sizes |
| Linear bearing LM8UU | bought | 8 × 15 × 24 mm from the RepRap wiki, the grooves from NopSCADlib. **No maker's document** |
| Rails MGN9 and MGN12 | cut | The usual sizes, compared with NopSCADlib. **No maker's document** |
| Carriages MGN9C, MGN9H, MGN12C and MGN12H | bought | As the rails. **No maker's document** |
| Lead screw nut TR8, flanged | bought | The usual brass nut, compared with NopSCADlib. **No maker's document**; other makers drill other holes |
| GT2 pulleys with 16, 20, 40 and 60 teeth and idlers | bought | The outside from the belt's pitch and cord; flanges, hubs and widths typical. **No maker's document**; the flanges with 40 and 60 teeth are an estimate |
| GT2 belt, 6 mm wide | cut | Typical, compared with NopSCADlib. **No maker's document** |
| GT2 closed loops in 26 lengths | bought | The lists of five shops, see [Belts and pulleys](belts.md) |
| GT2 belt clamp | printed | Drawn for HackCAD; the slot is a best guess |

[NopSCADlib](https://github.com/nophead/NopSCADlib) (commit 7db2734fb6) is a GPL library: single sizes were compared with it, no code
was taken. Threads, teeth and ball grooves are not drawn.

### Router bases and insert plates (R-LIB-016)

20 parts came with #83, on the shelf Router bases of woodworking projects. They are made by `recipes_routers.cpp`. All sources were
checked on 2026-12-28; only dimensions were taken from them, no drawings or texts.

| Parts | Screw | Where the holes and the screw come from |
|---|---|---|
| Bosch 1604, 1617EVS · Bosch 1613, 1450 · Makita 3600, 3612B · Makita 3621BR, 3621C · Ryobi RE-600 (old), 500, 501 | M4 | JessEm, Rout-R-Plate user manual 03100/03101, pages 4 to 6 |
| Hitachi M12V · Hitachi TR12 · Ryobi 180 | M5 | The same |
| Bosch 1611, 1615, Fein RT-1800 · DeWalt 624, 625, Elu 3337 to 3339 · Freud FT2000 | M6 | The same |
| DeWalt 610, Elu 2721 | #8-32 | The same |
| Milwaukee, four holes on a 5 1/2 in circle | #8-32 | The same; it names no model, and the entry says so |
| Porter-Cable 518, 520, 7518, 7519, 7538, 7539 | M5 | The same. JessEm's Mast-R-Plate manual 03110 names 1/4 in shoulder screws for the 7518; the entry says so |
| Porter-Cable 100, 536, 690 to 693, 890, 892 | #10-24 | The same; for 890 and 892 Rockler's router base diagram A, Woodhaven's sheet of 4/14/16 and the Mast-R-Plate manual |
| Triton TRA001, MOF001 | 5/16-18 | Rockler's router base diagram C and Woodhaven's sheet of 4/14/16; the screw from the Mast-R-Plate manual. **Our own value:** the holes are 11/32 in, 1/32 in wider than the screw |
| Insert plate JessEm Rout-R-Plate 03100, 03101: 9 1/4 × 11 3/4 × 3/8 in | – | Its manual |
| Insert plate Kreg PRS4038: 9 1/4 × 11 3/4 × 3/8 in | – | The maker's product page and manual |
| Insert plates Woodhaven 147 and 7 3/4 × 10 1/4 in | – | Woodhaven's sheet of 4/14/16 |

A **base** is a plate of the JessEm's size, drilled for that router, because the sources give the holes and not the outline of the
router's own base. In the table top it cuts its screw holes and the opening, `depth` deep. An **insert plate** cuts the recess it lies in,
with rounded corners and as deep as it is thick; the opening below it, with the ledge the plate rests on, is left to the member. The
opening of a plate with rings is the largest ring.

**Left out**, because no source states what the entry needs:

- no screw stated: DeWalt 616 and 618, Makita 1100 and RF1101, Hitachi M12VC, Milwaukee 5616 to 5624 and 5625-20, Ridgid 2930, Porter-Cable
  7529, 8529 and 97529, Freud FT1700E and 1702, Bosch 1619;
- sources that disagree or leave open from which side the holes are seen: DeWalt 615 and 621, Ryobi RE-600 (new), and the Craftsman (Sears) patterns;
- no drawing with dimensions found: compact routers such as Makita RT0701C, DeWalt DWP611 and Bosch Colt, and round sub-bases;
- corner radius or thickness not stated: the plates of Woodpeckers and Infinity in aluminium, JessEm Mast-R-Plate and Rockler phenolic.

**Measure from my plate** (E7 under the shelf, DLG-LIB-03) is for these. `MeasurePlateDialog` asks for the shape, size, thickness, opening
and up to 12 holes, on a bolt circle or one by one, and `PlatePicture` draws the plate to scale with the measure that comes next. All of
it is worked out by `hc_measured_plate` in the core (`library/plate.cpp`): what is still missing, a hole over the edge or into another, the
places of the holes, and the finished part. Two opposite holes may be measured from outer edge to outer edge; the diameter of a hole is
then taken off. Save writes the part to My library with the source "Measured by me" and the date, and it is offered at once in the
[Hole tool](holes.md#the-holes-of-a-router-base-r-lib-016-c2) like a listed base.

## Displays

A display is a part with `picture` in its `electronic`: the size of the picture, and how far its middle is from the middle of the
outline (R-ELEC-038 C1). Cutout makes its [window](enclosures.md) from it. All sizes were checked on 2027-01-01 and are in millimetres:

| Part | Outline | Picture | Its middle | Source |
|---|---|---|---|---|
| OLED glass 0.96 in, 128 × 64 | 26.7 × 19.26 × 1.45 | 21.744 × 10.864 | 2.098 up | [Data sheet of the Univision UG-2864HSWEG01](https://cdn-shop.adafruit.com/datasheets/UG-2864HSWEG01.pdf) |
| Display panel 5 in, 800 × 480 | 120.7 × 75.8 × 3.1 | 108 × 64.8 | 2.14 up | [Waveshare's drawing of the panel](https://files.waveshare.com/upload/4/4a/5inch_HDMI_LCD%265inch_HDMI_LCD_B_panel_dimension.pdf) |
| Raspberry Pi Touch Display, 7 in | 192.96 × 110.76 × 5.96 | 154.08 × 85.92 | 1.01 up | [Raspberry Pi's mechanical drawing](https://datasheets.raspberrypi.com/display/7-inch-display-mechanical-drawing.pdf), rev. 003 |

They are the glass or the bare panel. Boards, cables and brackets behind them are not drawn.

**Left out**, because no drawing of the maker states where the picture is: the Raspberry Pi Touch Display 2, and the small boards with four pins that carry the
0.96 in glass, which differ between makers.

### Measure my display

It is in the rail on the shelf Boards, and in Cutout when it is set to Displays (DLG-ELEC-08). `MeasureDisplayDialog` asks for seven readings,
one at a time, and `DisplayPicture` draws the display with the next one marked. `hc_measured_display` in the core (`library/display.cpp`) works out how far the picture is
off, and says what cannot be, such as a picture that reaches over the edge, and by how much. Save writes the part to My library with the source "Measured by me" and the date, and adds it
to the open project.

Measure from my plate and Measure my display share `NumberedMeasures` (the numbered fields and which comes next) and `MeasuredPart` (the name, the folder and
saving).

## Search

`library::Search` (`search.cpp`) folds every name, size, tag and standard once: small letters, no spaces or hyphens, `×` as `x`. A
text is split into words, and a part is found when every word is somewhere in its folded texts (R-LIB-002 C2). The order (C3): exact
name, then names beginning with the text, then the rest; in each, parts on the shown shelves first; ties keep the library's order.
5,000 generated parts are searched in well under 50 ms (C4).

## The rail

`LibraryRail` (`src/shell/library_rail.cpp`) sits in the left panel under the model tree:

- **Shelves** (E2): with a tool set chosen in the switcher, its shelves (R-TYPE-006 C2); in Model, those of the project type and then
  of each tool set that is on (R-LIB-002 C1); "All shelves" at the end.
- **Search** (E1) searches all shelves on every key; Enter opens the first result. A result names its shelf (S3).
- **Cards** (E3): the picture, the name and the middle one of the part's sizes (`library::shown_size()`). The pictures are drawn off
  the window's thread (`LatestJob`, low priority) from `hc_library_mesh` at 0.05 mm and 12°, and kept by part, version and size.
- **No match** (S1): "No match for '…'", Show all shelves, Import STEP (the import dialog) and Reference box (disabled: "Comes in a
  later version"). **Empty shelf** (S2): "Nothing here yet" and Publish a part to this shelf (disabled).
- **Details** (E4, E5): a second page of the rail. `LibraryDetails` shows the picture, the size list, the open settings of the chosen
  size and the locked ones with a padlock, Insert as with its line and Insert
  ([Inserting library parts](inserting-parts.md)), "Dimensions from …" with the source as plain text, or "Source not stated"
  (UXR-LIB-001 C3), "Check against the maker's datasheet before you cut." for a part that is bought or cut to length (UXR-LIB-001 C2), and Back to the parts.
  A router base also shows its screw, its holes with their size, the bolt circle and the opening.
  With a sketch open they also have Seen from, With inner edges, Add to this sketch and Show as reference (E9): [the shape of the part](part-shapes.md#into-the-open-sketch).

The library is read off the window's thread when the rail is made and when the space folder changes; until then the rail says
"Reading the library…".

## The copy a project keeps

`library::keep()` puts the part's file, as it was read, into the model as `library/<ID>.json`; a copy of another version replaces it,
and a part used twice is kept once (R-LIB-001 C6). `library::kept()` reads the copies of an opened project; a damaged one is named. The
project file keeps these entries as they are (`kept_part()`, `take_library()`, `put_library()` in `src/core/files.cpp`), so a
project opens with its parts when the library folder is gone (A-LIB-1 K2). `insert_part` calls it ([Inserting library parts](inserting-parts.md)).

## Signed library packages (R-APP-019)

A library package is a zip with `package.json` (`name`, `version`) and part files (`*.json`) at its top level, followed by one line
`HackCAD signature 1 <key> <signature>`: an ECDSA P-256 signature over SHA-256 of every byte before that line, in hex. The keys a space
trusts are those built into the app (none yet: the release key is added when one is made, its private half kept only as a secret
`LIBRARY_SIGNING_KEY` of whoever publishes packages) and the files `keys/<key>.key` of the space folder, which its admin adds. The
signature is checked by the system's own cryptography (`src/shell/package_signature*.cpp`: Security on macOS, CNG on Windows,
`libcrypto.so.3` through `dlopen` on Linux; repository `docs/dependencies.md`), never by code of ours.

`install_package()` (`src/core/library/package.h`, `.cpp`) refuses, naming the reason and leaving what is installed as it was: an
unsigned package ("not signed"), a changed one ("changed after it was signed"), an unknown key ("unknown signer", naming the key), a
file that is not part data or a link ("A package holds only part files"), and a version older than the installed one unless the admin
confirmed it. It writes the new files beside the library as `.<name>.new`, sets the old ones aside as `.<name>.old` and swaps them, so
that `recover_packages()` at the next start finishes or undoes an installation that was cut short (C4). An installed package is the
folder `library/<name>/` with `.package.json`; the library reads its parts as `<name>/<file>`.

`tools/sign_package.py` makes keys, packs and signs a package with the `openssl` command, and makes the test packages of
`tests/core/library/packages/` with throwaway keys.

## In the code

| File | What it does |
|---|---|
| `src/core/library/part.h`, `.cpp` | `read_part()`, `load_library()`, `builtin_library()`, `find_part()`, `find_size()`, `source_of()`, the limits |
| `src/core/library/build.h`, `.cpp` | `build()`, `footprint()`, `values_of()`, `place_of()`, `keep()`, `kept()` |
| `src/core/library/plate.h`, `.cpp` | `plate_file()`, `measured_plate()`: the part of a router plate, and what a measured one still lacks (R-LIB-016) |
| `src/core/library/display.h`, `.cpp` | `measured_display()`: where the picture of a measured display is, and its part (R-ELEC-038) |
| `src/core/library/search.h`, `.cpp` | `folded()`, `Search` |
| `src/core/library/view.h`, `.cpp` | `to_json()` (`library` in hc_schema.json, with each part's mode), `shown_size()`, `details_of()` (`library_details`: open and locked settings, the part's file) |
| `src/core/library/package.h`, `.cpp` | `package_keys()`, `install_package()`, `recover_packages()`, `installed_version()` (R-APP-019) |
| `include/hackcad/hc_library.h` | The declarations of these functions, and of the printer, space library and sample ones; `hc_api.h` includes it |
| `src/core/hc_library.cpp` | `hc_load_library`, `hc_library_text`, `hc_free_library`, `hc_search_library`, `hc_library_details`, `hc_library_mesh`, `hc_measured_plate` |
| `src/shell/library_parts.h`, `.cpp` | `LibraryParts`: the library as the shell uses it, its search, settings and pictures |
| `src/shell/library_rail.h`, `.cpp` | `LibraryRail`: SCR-LIB-01 E1 to E3, S1 to S3 |
| `src/shell/library_details.h`, `.cpp` | `LibraryDetails`: SCR-LIB-01 E4 to E6, with Suggest change for a shared part, and E9 with a sketch open |
| `src/shell/measure_plate_dialog.h`, `.cpp`, `plate_picture.h`, `.cpp` | DLG-LIB-03, Measure from my plate |
| `src/shell/measure_display_dialog.h`, `.cpp`, `display_picture.h`, `.cpp` | DLG-ELEC-08, Measure my display |
| `src/shell/numbered_measures.h`, `.cpp`, `measured_part.h`, `.cpp` | What both measuring dialogs share |
| `src/core/library/publish.h`, `publish.cpp`, `publish_view.cpp`, `space_suggestions.cpp` | Templates and suggestions (R-LIB-009, R-LIB-010): [The space library](space-library.md) |
| `src/shell/publish_dialog.h`, `.cpp`, `library_suggestions.h`, `.cpp` | DLG-LIB-01 and the suggestions of DLG-LIB-04 |

## Tests

| Test | What it holds |
|---|---|
| `tests/core/library/part_test.cpp` | A sound screw and one without a source (R-LIB-001 TC-1), faulty and hostile files (TC-2), the limits and a 25 MB file (C4), space and member folders, the built-in files are those of the recipes |
| `tests/core/library/shapes_test.cpp` | Every size of every built-in part builds with a source (R-LIB-001 TC-4), nominal dimensions (R-LIB-003 TC-1), connectors and footprints in a 20 mm block (TC-2) |
| `tests/core/library/motion_test.cpp` | Motion and Profiles: every size against a table, holes in a plate (R-LIB-014 TC-2), lengths, connectors and process (TC-1), the holes of a rail (TC-3), the wheels of a carriage (R-LIB-015 TC-1) |
| `tests/core/library/routers_test.cpp` | Every router entry is complete, the published patterns, the rounded recess (R-LIB-016 TC-1, TC-4) |
| `tests/core/library/plate_test.cpp` | A measured plate: edge to edge, by place, what is missing, what cannot be (R-LIB-016 TC-2, TC-3) |
| `tests/shell/measure_plate_dialog_test.cpp`, `screens/lib_measure.cpp` | DLG-LIB-03: the order of the fields, Save and its tooltip, red holes, a name that is taken, a folder that cannot be written |
| `tests/core/library/display_test.cpp` | The offset of a measured display, what is missing, what cannot be (R-ELEC-038 TC-2) |
| `tests/shell/measure_display_dialog_test.cpp`, `screens/elec_measure_display.cpp` | DLG-ELEC-08: seven readings with Enter, refusals, Save into My library |
| `tests/core/library/search_test.cpp` | Folding and every word (R-LIB-002 C2), the order (C3), 5,000 parts (TC-3) |
| `tests/core/library/kept_test.cpp` | A project without its library folder (R-APP-004 TC-2), the version it used (R-LIB-001 TC-3), a damaged copy |
| `tests/core/library/api_test.cpp` | The C interface |
| `tests/shell/library_rail_test.cpp` | The built-in NEMA 17 in a Woodworking project (R-LIB-002 TC-1), no match (TC-2), shelves of the type and tool sets, an empty shelf, details, refused files named, pictures |
| `tests/shell/library_parts_test.cpp` | `library_parts.cpp` without the rail: built-in and member parts, a refused file as a problem, the search over shelves not shown, the settings of a size, the picture |
| `tests/shell/screens/lib_rail.cpp` | SCR-LIB-01 in `screens_test`, `appearance_test` and `idle_test`: search, details, no match, empty shelf |

## Known limits

- **Packages cannot be installed from the app yet:** no screen of the design installs one, so `install_package()` is
  reached only by its tests, and the app does not call `recover_packages()` at the start. The signature check on Windows and
  Linux is built and run only by CI.

- **Double-clicking a card** (SCR-LIB-01 I4) does nothing of its own. A card can be dragged into the view
  ([Inserting library parts](inserting-parts.md)).
- **Router plates:** the holes of a base were taken from published drawings and compared with no router; nothing was cut with them.
  Check them against yours. The shelf is one flat list, not sorted by maker.
- The cards of the shelves Lumber and Sheet goods are described in
  [Lumber and sheet goods](stock.md). The owner line and Suggest change (E6), the chips (E8), the
  offline space library (S4), waiting for approval (S5) and publishing (A-LIB-1 P5) are described in
  [The space library and approval](space-library.md).
- **The card shows the middle size**, not the most used one: nothing counts uses yet.
- **Motion sizes without a maker's document** (R-LIB-014 V1): MGN rails and carriages, the TR8 brass nut, GT2 pulleys, idlers and belt, and
  LM8UU, as the table above says (#349). They are to be compared with a maker's datasheet; until then, measure the part you have.
- **Threads, teeth and ball grooves are not drawn**, and a V-wheel kit is one body without its screw.
- **Dimension tables** of M2 and M2.5 button and flat heads, nyloc nuts and inserts are from common maker tables; they are to be
  checked against the standards (R-LIB-003 V1).
- **The details scroll sideways** at 200 % in the narrowest left panel (queued, #353).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-21 | The page: library parts, the starter set, search and the Library rail (#55) |
| 2 | 2026-12-22 | Signed library packages: the format, the keys, the checks, all or nothing (#138) |
| 3 | 2026-12-23 | The details insert the part; `keep()` is called by `insert_part` (#56) |
| 4 | 2026-12-23 | Publishing a part as a template and suggestions; the files in the code (#59) |
| 5 | 2026-12-25 | Cards are dragged into the view; the shelf Machines (#65) |
| 6 | 2026-12-25 | The shelves Motion and Profiles with their sources; connectors that move with a length, counts, repeated cuts, the process (#66) |
| 7 | 2026-12-25 | `top`: a part that is seen from below for its shape from the top (#339) |
| 8 | 2026-12-25 | The details bring the shape of a part into the open sketch (#340) |
| 9 | 2026-12-25 | Site audit #354: the comparison of the motion sizes is queued (#349) |
| 10 | 2026-12-25 | The declarations of the libraries are in `hc_library.h`, which `hc_api.h` includes (#355) |
| 11 | 2026-12-26 | The shelves Lumber and Sheet goods have cards of their own (#73) |
| 12 | 2026-12-27 | The details at 200 % (audit, #371) |
| 13 | 2026-12-28 | Router bases, insert plates and Measure from my plate (#83) |
| 14 | 2026-12-28 | Electronic parts with pads and pins (#116) |
| 15 | 2026-12-30 | Two ESP32 boards, an ADC, two motor drivers, a relay and an LED strip; what the pins of controllers can do, with sources on [the wiring page](wiring.md) (#120) |
| 16 | 2026-12-30 | The flat on the shafts of the motors (#109) |
| 17 | 2026-12-30 | The symbol of an electronic part (#128) |
| 18 | 2026-12-30 | Closed GT2 loops, a belt clamp and the pulley with 40 teeth (#110) |
| 19 | 2026-12-30 | Modules with the measures of their boards; seven more of them (#121) |
| 20 | 2027-01-01 | Two lift-top mechanisms as examples, and `spring` in a part file (#114) |
| 21 | 2027-01-01 | Three displays with the place of their picture, and Measure my display (#124) |
| 22 | 2027-01-01 | The travel of a switch, in `electronic`, and that of the tactile button (#111) |
