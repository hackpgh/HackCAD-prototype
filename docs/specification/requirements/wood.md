---
title: "Requirements: Woodworking"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.WOOD
---

# Requirements: Woodworking

### R-WOOD-001 — Lumber and sheet stock with true sizes

**Requirement.** The library ships with common softwood boards (1× and 2× sizes), sheets of 48 × 96 in (plywood, birch plywood, MDF and hardboard) and rough hardwood in quarters (4/4 to 12/4) in walnut, maple, oak and cherry. Each has its name, the size it is sold as, the size it really is, and where that size comes from. Examples:

| Name | Really is | Source |
|---|---|---|
| 2×4 | 1 1/2 × 3 1/2 in | PS 20 |
| 1×4 | 3/4 × 3 1/2 in | PS 20 |
| 2×6 | 1 1/2 × 5 1/2 in | PS 20 |
| 2×8 | 1 1/2 × 7 1/4 in | PS 20 |
| 2×10 | 1 1/2 × 9 1/4 in | PS 20 |
| 3/4 in plywood | 23/32 in thick | PS 1-19 |
| 3/4 in birch plywood | 0.71 in thick | SRC-23#p5 |
| 3/4 in MDF | 0.75 in thick | ANSI A208.2 |

A space or a member can correct a size to match their supplier, or add a stock; the value below stays available, so Reset returns to it. The order is: built in, then the space, then the member's own. What is entered for the space goes in at once, unless the space has turned approval on; then only somebody who may approve can change it, and others keep the size in their own library. While the shared folder is away, the last copy of the space's sizes serves. Sizes must be above zero. Cards always show the true size under the name.

A size is written as a fraction only when it is one: 23/32 in, but 0.71 in.

**Rationale.** The sizes were checked on 2026-12-25 against the published standards, and each entry names its own:

| Stock | Checked against | Result |
|---|---|---|
| Softwood 1×2 to 2×12 | [NIST PS 20-20](https://www.nist.gov/system/files/documents/2021/10/26/PS%2020-20%20Revsion%201%20October%202021.pdf), Table 3, dry | confirmed; the length of 96 in is a choice |
| Plywood 1/2 and 3/4 in | NIST PS 1-19, Table 10 | confirmed: 15/32 and 23/32 in |
| Plywood 1/4 in | NIST PS 1-19 | **not confirmed**: 7/32 in is the common value; the standard allows 0.219 to 0.281 in |
| Birch plywood 3/4 in | ANSI/HPVA HP-1-2024 | **not confirmed by a maker**: 0.71 in (SRC-23#p5) is inside the limits, which allow 0.703 in and more |
| MDF 1/4, 1/2 and 3/4 in | ANSI A208.2-2022 | confirmed, ± 0.005 in; sheets are often sold a little larger, 49 × 97 in |
| Hardboard 1/8 and 1/4 in | ANSI A135.4-2012, Table 2 | the nominal values; the standard allows 0.115 to 0.155 and 0.210 to 0.265 in |
| Rough hardwood 4/4 to 12/4 | NHLA rules, 2023 | thickness confirmed; boards come in random widths, so 6 × 96 in is an assumption |

A size that is not confirmed says so in the panel of the stock. The four kinds of hardwood are a choice, not a standard.

**Verification.** GoogleTest reads the shipped table and the files of a space and a member; Qt Test the cards and the panel. TC-M1 needs the rack of the shop and has not been done.

---

### R-WOOD-002 — Use a stock in a project

**Requires:** R-WOOD-001

**Requirement.** Using a stock adds it to the project's own list, with a copy of its sizes, so the project opens on any computer. One stock can be the project's stock. Its thickness is then available everywhere as `stock.thickness` (and `stock.width`, `stock.name`): the milled thickness if one was given, else the actual one. Inside a part, the names mean that part's stock. Rough boards take a milled thickness, such as 3/4 for walnut 4/4, or a square, such as `leg_sq` for maple 12/4; more than the rough thickness is refused. If a thickness changes, parts and joints follow. "Use this stock", or a double-click on the card, sets the stock of the selected parts or of the next ones drawn. In an empty model it also places a sheet to cut from; that sheet is not a part.

The stock chosen for the parts drawn next stays until another is chosen; choosing the project's stock clears it, so the last choice always counts. The sizes can also be corrected for one project alone. A stock has one milled size in a project: the same board milled to two thicknesses needs a second entry in the library.

**Rationale.** Dadoes fit the first time only when they use the real thickness (SRC-23#p5).

**Verification.** GoogleTest for values, Qt Test for the cards.

---

### R-WOOD-003 — Cut a part from stock

**Requires:** R-WOOD-002, R-FAB-001

**Requirement.** Cut from stock makes a part from two sizes: drag a rectangle on the sheet and type the length and width, or type only a length on a board, whose width is known. The thickness is the stock's. The part becomes a step in the history, its sizes can be formulas, and it remembers its stock, grain and finished size even after more cuts and joints. It is marked cut. A part that is larger than the sheet or board is refused, with the size that is too large; panels glued from boards are not limited in width. Without a stock, the tool asks for one first. The step can be opened again in the history to change it.

**Rationale.** The link to the stock is what the cut list, the joints and the CNC job use later (SRC-20#p5).

**As built (#75).** The step is `stock_cut` (M-FEAT-1): `length` and `width` accept formulas, the corner and the angle are plain numbers. The thickness is not kept on it, so a stock that is measured again changes the part. The view `stock_cuts` gives the finished size, from the bounding box along the part's own directions. Panels glued from boards come with R-WOOD-010; until then every part is limited to the width of its stock. A part whose grain would run past the sheet is refused, not turned without a word.

**Verification.** GoogleTest for the feature, Qt Test for the drag. The tenon of TC-4 is a joint of R-WOOD-006.

---

### R-WOOD-004 — Grain direction and the space's saw

**Requires:** R-WOOD-003

**Requirement.** An arrow on the part shows which way the grain runs, from the moment the rectangle is drawn. The two choices are named by the part's own sides, for example "along the 20 in side" and "along the 14 in side"; for a square they are called length and width. The direction belongs to the part and turns with it. It starts as the sheet's own grain. For a material without grain the panel says so. The width of the saw's cut (kerf) and whether to keep the grain direction come from the space's saw profile. It ships as "Table saw" with 1/8 in and grain kept; each setting has a one-line explanation.

**Rationale.** "Along width" was ambiguous before the part existed (SRC-20#p27, UF-29). The 1/8 in kerf is from SRC-23#p18; a maker gives 0.126 in for a general-purpose table-saw blade (Freud P410, checked 2026-12-26). Thin-kerf blades take 0.083 to 0.106 in (Freud LU83R010 and its other sizes), so a space with one sets its own value.

**As built (#75).** The panel shows kerf and grain handling as lines, not as fields: they are changed in the space's profile. The space folder is read beside the window for at most two seconds; without it the shipped saw counts. The step keeps a copy of the saw. Only the profile with the ID `table-saw` is used.

**Verification.** Qt Test for names and arrow; GoogleTest for storage.

---

### R-WOOD-005 — Dado, rabbet and box joints

**Requires:** R-WOOD-003

**Requirement.** A joint is one step that changes two parts; undoing it restores both.

- **Dado:** a groove in one part, as wide as the other part really is thick, 1/4 in deep. The other part gets 1/4 in longer and fills it.
- **Rabbet:** a step at the end of one part, as wide as the other part is thick and half its own thickness deep. The other part gets longer to fill it.
- **Box joint:** matching fingers along a corner. There are as many equal fingers as fit, always an odd number, with none narrower than the thinner part is thick.

All these sizes can be changed. A fit gap from 0 to 1/16 in can be added for a looser joint; it starts at 0. When the stock or a part changes, the joint is worked out again. Parts must meet (within 1/64 in), and at least 1/16 in of wood must remain below a groove. Two parts have one joint between them.

**Rationale.** Width from the real thickness is from SRC-23#p6. The depths, the finger rule and the limits are assumed, from common shop practice, and can be changed in the panel.

**As built (#76).** The step is `joint` (M-FEAT-1): it names both parts, the first with the groove, and the kind. It is worked out from both parts as they were before it, so neither half waits for the other. The parts may lie in different parts of the project; the step then stands in the later one. Sizes that follow from a thickness are not kept, so a stock that is measured again changes the joint. A dado in a thin part starts shallower than 1/4 in; a depth that was typed is refused instead. At a box joint the first part keeps the outer fingers and the slots are half the gap wider on each side. The view `joint_preview` gives the wood that is added and cut before the joint is made.

**Verification.** GoogleTest on volumes and contact.

---

### R-WOOD-006 — Mortise and tenon, dowels and pocket holes

**Requires:** R-WOOD-005

**Requirement.** - **Mortise and tenon:** a tongue on one part and a matching pocket in the other. The tenon is centred, a third of the part's thickness, 1 in long, with a 1/4 in shoulder all round; the mortise is the same size and as deep as the tenon is long. The part grows by the tenon's length, so the visible length between joints stays the same. If two mortises meet inside a leg, HackCAD says which ones.
- **Dowel:** matching 3/8 in holes, 1 in deep in each part, two or more: 1 in from the edges and no more than 6 in apart.
- **Pocket hole:** holes at 15° from the back of one part into the other, spaced the same way, on the side where they are least seen: under a level part, inside a frame. The other face can be chosen. The screws are added to the project as a bought body, for the shopping list.

Every size can be changed. "Apply to all" repeats a joint on every similar pair in one step, such as all four aprons of a table. At least 1/8 in of wood must remain.

**Rationale.** The tenon of 1/4 in by 1 in with shoulders all round is from SRC-26#p10: 1/4 is a third of 3/4. A third of the thickness is also the common rule for a mortise and tenon (Wikipedia, "Mortise and tenon"), and 15° the usual angle of a pocket hole (Wikipedia, "Pocket-hole joinery"). The length of a screw follows the chart in the manuals of the maker Kreg: 1 in for 1/2 in boards, 1 1/4 in for 3/4 in, 1 1/2 in up to 1 1/2 in and 2 1/2 in for 1 1/2 in. A 3/8 in dowel is a common size (Dowelmax). All checked on 2026-12-26. Shoulder width, the depth and spacing of dowels, the sizes of the pocket and the wood that must remain are assumed.

**As built (#76).** "Apply to all" makes one step for each pair, in one undo step and with a common `group`, so a change of one can go to all. Pairs are alike when their stock, the size of their contact and the way they meet are the same, also mirrored. Mortises that meet are a warning on both joints, not a refusal, as the tenons can still be shortened or mitred. The screws have the process `bought`; the view `joints` gives their number and length. They need no hole in the first part, as pocket screws cut their own.

**Verification.** GoogleTest on the coffee table's frame and on single joints.

---

### R-WOOD-007 — Point out parts that a joint made longer

**Requires:** R-WOOD-006

**Requirement.** When a joint makes a part longer, the part is highlighted and the panel says, for example, "8 joints · 4 parts got longer". The part's row in the cut list shows the full length to cut, and a note that says why: "+1 in tenon, 2 ends" for an apron with a tenon at each end, or "+1/4 in dado".

**Rationale.** Members did not notice that tenons had changed their cut list (UF-49, SRC-26#p20). The sources write only "+1 in tenon"; the words "2 ends" are added because an apron with two tenons grows by 2 in.

**As built (#76, #81).** The note and the full length come from the core: the view `joints` gives them for every part that got longer, `stock_cuts` gives the note beside the finished size, and the cut list (R-WOOD-016) shows both in the row of the part, on the screen, on paper and in the CSV file. Where the panel at the side is folded away, the line "8 joints · 4 parts got longer" stands at the bottom of the view.

**Verification.** GoogleTest for the notes, Qt Test for the highlight.

---

### R-WOOD-008 — Cabinet from its outside size

**Requires:** R-WOOD-005

**Requirement.** Cabinet makes five panels from an outside size: two sides, a top, a bottom and a back. The sides are as deep and as high as the cabinet. The bottom sits in a dado and the top in a rabbet of the sides, each 1/4 in deep. The back, from 1/4 in plywood, sits in a groove 1/4 in deep, 1/4 in from the rear edge. For the mill stand, 21 wide, 26 deep and 27 high in 0.71 in birch plywood, this gives sides of 26 × 27, and a top and bottom 20.08 in long. Sizes can be formulas. After OK, and whenever a part of the cabinet is selected, a list in the properties shows the five panels; pointing at a row highlights the panel, and each has Edit joint and Edit panel. A panel can get another sheet, another joint, or a front edge that stands forward or back, and keeps its change when the cabinet is resized. Sizes that leave no room inside are refused.

**Rationale.** Outside size, dado and rabbet, and the back in a groove are from SRC-23#p6; the list from UF-02. The 1/4 in depths and the groove's position are assumed.

**As built (#77).** One step makes the cabinet: the part Left side carries it, the other four parts follow it, and the eight joints between them are ordinary steps of the tool Joinery, so Edit joint opens that tool. One Undo takes the whole cabinet away. The only size of a single panel that can be moved is its front edge; its length and height follow from the cabinet, or its joints would no longer meet. A cabinet needs a sheet as the project stock; the back takes the built-in 1/4 in plywood unless the project has its own. The panels are named by the sides seen from the front. If Left side is deleted, the other panels have nothing to follow and say so; Undo brings it back.

**Verification.** GoogleTest for sizes, Qt Test for the list.

---

### R-WOOD-009 — Drawers for an opening

**Requires:** R-WOOD-008

**Requirement.** Click the cabinet and say how many drawers (1 to 12). Each box is exactly the opening less the gap of the chosen slides on both sides, and as long as the slides. Heights are even, or graduated with the smallest on top; for three drawers the heights are in the proportion 3 : 4 : 5. Overlay fronts cover 3/8 in around the opening; inset fronts sit 1/8 in inside it; neighbouring fronts are 1/8 in apart. Boxes are 1/2 in plywood with rabbets and a 1/4 in bottom, and 1 in lower than their front. Boxes and fronts go to the cut list, slides to the shopping list. Slides that are too long for the cabinet are refused and a shorter one is named. Unless the member picks slides, the longest that fits are taken. Choices are shown as pictures, with a section of the opening that names each gap.

**Rationale.** For the mill stand (SRC-23#p7) the opening is 19.58 in wide, so a box is 18.58 in. The slides follow the Knape & Vogt 8400, a common full-extension side-mount slide: lengths of 8 to 28 in in steps of 2, 1/2 in of room on each side (up to 0.03 in more), and a travel about equal to the length (catalogue pages 3 and 9, https://cdn.shopify.com/s/files/1/0692/2154/8145/files/OL3289.pdf). Hinges for an overlay of 3/8 in are a standard article (https://www.barkerdoor.com/3-8-overlay-hinges-s/141.htm). For inset doors a gap of up to 1/8 in is called an industry standard (https://www.popularwoodworking.com/techniques/how-to-install-a-cabinet-door/); no source was found for drawers. A groove of 1/4 × 1/4 in for the bottom is in https://www.popularwoodworking.com/techniques/four-good-ways-to-build-drawers/. All checked on 2026-12-27. The proportion for graduated drawers, the 1/8 in between fronts, the box height, the place of the bottom's groove 1/2 in above the lower edge and the 1/2 in behind the slides are assumed.

**As built (#77).** The project keeps its own copy of the slides it uses. A pair of slides is one bought body with a solid for each side. The sheets of boxes and bottoms can be changed part by part afterwards. The screws that hold the front to its box and the slides to the wood are not modelled. When the cabinet becomes too small for its drawers, the drawers' step says why, and the cabinet stays as it was asked for.

**Verification.** GoogleTest for sizes, Qt Test for pictures.

---

### R-WOOD-010 — Panel from boards

**Requires:** R-WOOD-003

**Requirement.** A wide panel is glued from boards. The member gives its size, a lumber stock and about how wide the boards are; HackCAD uses as few equal boards as possible without going over that width. A 44 × 22 in top with boards about 5 1/2 in wide has four. Grain runs along the length, and every second board is turned over so that the growth rings alternate. The panel shows the board ends and says why: "Alternating rings keep the top flatter". Joints between boards can be dragged, down to 1 in per board. The panel behaves as one part, but the cut list shows every board. If the panel is later split, each piece is divided into boards again.

**Rationale.** SRC-26#p11 gives the size and the four boards; SRC-26#p12 says the joints are planned again after the split. The 1 in limit is assumed.

**As built (#77).** The board width is the widest a board may get. A joint is moved with the pointer; the widths cannot be typed one by one. There is no cut list yet (#81), so C4 is met only in part: the view `glue_ups` gives every board of every panel with its width, length, thickness and rings, and the cut list must take these in place of the one body. The rule about alternating rings is common shop advice and is not a matter of strength.

**Verification.** GoogleTest; Qt Test for the picture.

---

### R-WOOD-011 — Test fit

**Requires:** R-WOOD-005, R-WOOD-006

**Requirement.** Test fit compares the parts as they stand. A space of more than 0.010 in where a joint should touch is a gap (a fit gap set on purpose does not count). Two bodies that share more than 0.001 in are an overlap. The list gives the two parts and the size, largest first, for example "Gap 1/16 in · Shelf 2 in Left side". Gaps are outlined in amber, overlaps in red and hatched; a click shows the place. It runs by itself after each change of a project with joints, without holding up the window, and takes at most 2 seconds for 50 parts. Fix fit changes the length of the part that goes into the joint. If that length is set by a parameter, HackCAD names the parameter and leaves the choice to the member. When nothing is found, it says "All joints fit".

**As built (#78).** The test runs after every change of a project that has joints, because a part can lose its fit without its joint being touched. What a new or changed joint leaves open is also told beside the view, with "Fix fit", while other tools are open. Faces more than 2 in apart count as parts that are no longer joined, and that is told by the joint itself. The length is changed where it was given: in the extrusion, in a dimension of the drawing, or by moving the end face when the drawing has no such size. The panel of a cabinet takes its size from the cabinet, so the repair says to change it there. A bought screw that was put in without a hole counts as an overlap.

A project without any joint is not tested, even where parts overlap: the tool says to join two parts. Bought bodies count like any other; only the screws of a joint, and a part in the hole its footprint cuts, are meant to be inside another part.

**Rationale.** SRC-16#p20 describes the automatic check and Fix fit. The limits are assumed: 0.010 in is about the thickness of two sheets of paper, and less than most saws can hold.

**Verification.** GoogleTest with seeded faults, Qt Test for the list.

---

### R-WOOD-012 — Build order in an exploded view

**Requires:** R-WOOD-005

**Requirement.** The exploded view pulls the parts apart along the directions in which their joints come apart, and plays them back together one at a time. It starts with the part that has the most joints and adds neighbours in the order the joints were made. The member can drag the list into another order, which is kept in the project. If a part could not be put in because others already block its way, HackCAD says which ones. A slider goes from together to apart; Space plays, a second per step; the arrow keys step. With reduced motion turned on in the system, steps change without movement. None of this moves the parts in the model.

**As built (#78).** The tool keeps the name `exploded_view` in the lists of tools; on the screen it is "Test fit", because both halves are on one panel. The first order follows the joints as they were made, also when that leads to a part that cannot go in; HackCAD then says so and leaves the order to the member. A part that no joint holds leaves along the axis on which it lies farthest from the middle.

**Rationale.** Members rehearse the glue-up (SRC-15#p6). The rule for the first order and the distances are assumed.

**Verification.** GoogleTest for the order and directions, Qt Test for the controls.

---

### R-WOOD-013 — Turning profile and revolved leg

**Requires:** R-WOOD-003

**Requirement.** Turning profile opens a sketch on a plane through the middle of a square blank, with a fixed centre line. The member draws half the outline; the other half appears as a faint dashed ghost. Dimensions are diameters, measured across the full leg, and stations, measured from the top. Revolve leg turns the outline around the line and keeps only what is inside the blank. With a station in Keep square above, the blank stays square above it and is round below. A diameter larger than the blank, an outline that crosses the line, or one that is not closed is marked, and has to be repaired first. The leg remains a part cut from its blank, so the cut list shows the blank's size.

**As built (#79).** The tool stands in the woodworking toolbar and in the menu of a face of a square blank, under Sketch. Each side of the centre line may be drawn on, as long as the outline stays on one. After a diameter the field on the label asks for its distance from the top; Esc leaves that out. Before the part is turned, the station of the square top is kept with the open sketch only, not in the project. Without a square top the part begins where the outline begins, so an outline that starts 5 in down gives a shorter part. Lines and arcs can be turned, ellipses and splines not yet. A line within 3° of the centre line's direction becomes vertical, as in every sketch (R-SKT-010), so a slight taper is drawn with Alt held; the hint says so. When a turned part has later cuts, they stay in the steps after it.

**Rationale.** A turner works with callipers and stations (SRC-26#p6). Before UF-48, members had to think of an intersection themselves.

**Verification.** GoogleTest for the shape, Qt Test for the sketch.

---

### R-WOOD-014 — Full-size turning template

**Requires:** R-WOOD-013, R-DRW-001

**Requirement.** The template is the whole profile at full size, with its centre line and a numbered mark at each station, and a table with every station's distance from the top and its diameter. It is spread over Letter or Tabloid pages with a 1/2 in margin. Pages overlap by 1/2 in and have cross marks for taping them together. Every page has a square marked "This square is 1 in" (25 mm in metric projects). Before the print window opens, a reminder asks the member to choose Actual size and to measure the square afterwards. The PDF is the same drawing.

**As built (#79).** The template opens from the Drawing toolbar, which shows Turning template while the project has a turned part. The pages lie across, so that the leg runs from page to page; its length decides how many there are, and the leg of 18 1/4 in needs two on both papers. Stations are the points with a diameter, numbered from the top; the square top has no row of its own. The drawing shows the turned shape, not cuts that were made after it, such as mortises. Only Letter and Tabloid can be chosen, also in a project in millimetres. The reminder has Continue and Cancel. Letter is 8 1/2 by 11 in and Tabloid 11 by 17 in (ANSI/ASME Y14.1, sizes A and B).

**Rationale.** A leg of 18 1/4 in needs two Letter pages, as in SRC-26#p8. A printer that fits the page shrinks by a few percent, which ruins a template (UF-54). Margin and overlap are assumed.

**Verification.** GoogleTest measures the PDF; a manual check measures paper.

---

### R-WOOD-015 — Inlay pocket and insert

**Requires:** R-WOOD-002, R-FAB-001

**Requirement.** Inlay makes two things from one closed shape: a pocket, 1/8 in deep unless changed, and an insert from another wood. The insert is smaller all round by the fit: Tight (glue-in) 0.002 in, Standard 0.005 in or Loose 0.010 in. A round bit cannot cut a sharp inside corner, so corners are rounded the same way in both parts, to the radius of the bit. HackCAD uses the largest bit of 1/4, 1/8 and 1/16 in that reaches everywhere in the shape; for the compass rose that is the 1/8 in bit, which leaves corners of R1/16. Hovering the radius shows a picture of the bit and the corner. Places the bit cannot reach are marked. Both parts are marked CNC, and both change with the shape.

**As built (#80).** The insert lies in the project as a part of its own, named after its wood, such as Insert, maple. The insert stands above the pocket only in the preview; its place in the model is in the pocket. The shape may also come from a drawing file. The gap can be a number of one's own instead of a fit. A pointed tip always loses a little to a round bit; less than 3/8 in counts as a rounded corner and is not marked, which is assumed. The insert is not in the cut list yet, because it is not made by Cut from stock. The stock library has no thin maple; a member adds it as a stock first. A drawing cannot be dragged here, only placed by numbers.

**Rationale.** Standard 0.005 in and R1/16 are from SRC-26#p15. Straight cutters of 1/4, 1/8 and 1/16 in are on sale for desktop CNC routers (Carbide 3D #201, #102 and #112, https://shop.carbide3d.com/collections/cutters, checked 2026-12-27). The numbers for Tight and Loose are assumed, no published source was found; try them in scrap with the space's bits and correct the presets.

**Verification.** GoogleTest on offsets and radii; a manual check on the CNC.

---

### R-WOOD-016 — Cut list

**Requires:** R-WOOD-003, R-WOOD-007, R-FAB-002

**Requirement.** The cut list is worked out from the parts each time, so it is never out of date. Parts are grouped by stock; equal ones share a row with a quantity, such as "Leg × 4". Each row has the part, quantity, thickness, width, length (along the grain), grain and notes, with the largest parts first. "Rough sizes" adds 1/4 in of thickness and 1 in of length for milling, for rough boards only. A part that has no stock yet is listed apart with "Pick a stock". Clicking a row selects its parts in the model, and the reverse. The list can be saved as CSV, with sizes as fractions and as decimals, or only as decimals in a project in millimetres. A panel glued up from boards is listed as its boards, and a turned part as the blank it is turned from. Parts that are printed, routed on a CNC machine or made in another way are not in the list; a line below names those that have a stock, so that nobody misses one. Once parts are placed in Assembly, each counts as often as it is placed, by the same count as the parts list (R-ASM-010): a leg placed four times is four legs. A drawn part that is not placed while others are is not listed, and the line below names it. While nothing is placed, each part counts once.

**Rationale.** The extra for milling is from SRC-26#p17; it does not apply to plywood or ready boards, which is an assumption. SRC-15#p47 says the cut list is never stored.

**As built (#81).** The rows are worked out by the view `cut_list` and the file by `cut_list_csv`. Names that members type could start with a character that a spreadsheet takes for a formula, so such a text gets an apostrophe in front; this also applies to notes such as "+1 in tenon". Decimals have at most three places. A spreadsheet can still take a fraction such as 3/4 for a date; the columns with decimals are there for calculating. The insert of an inlay is made on the CNC machine and is therefore named below the list; it is listed once its process is set to cut. A row is named after its first part, even when the others have different names.

**Verification.** GoogleTest on the tutorials' parts; Qt Test for selection.

---

### R-WOOD-017 — Board feet and lumber order

**Requires:** R-WOOD-016

**Requirement.** Rough lumber is sold by the board foot: thickness × width × length in inches, divided by 144. The order takes the thickness as sold (4/4 is 1 in), the part's width, and its length plus 1 in for milling. Square blanks are counted as wide as the rough board is thick. Rough boards thinner than 1 in are counted as 1 in thick, as the trade does. Waste is then added by grade: 20 % for FAS, 30 % for #1 common, or any number the member prefers; it is one setting for the whole project. The total is rounded to the nearest board foot, at least 1. Wood thinner than 3/4 in is bought by the piece, 1 in larger on every side. Plywood is bought by the sheet, as the sheet layout counts them, and ready boards such as 2×4s by the number of lengths, usually 8 ft. For those no waste is added, and every part is taken from a board of its own width: narrow parts are not ripped side by side from one board. A part longer or wider than its stock is named. The order is for every part in its quantity in the cut list, so a part placed four times is bought four times; drawn parts that are not placed while others are count nothing and are named.

**Rationale.** With these rules the coffee table of SRC-26#p17 comes out as the tutorial says: walnut 10.15 bd ft, with 20 % waste 12.18, so 12; maple 4.81, with waste 5.78, so 6; and one piece of 8 × 8 in for the 6 in inlay. FAS at 20 % is from the source; 30 % for #1 common, the rounding and the by-the-piece limit are assumed. No published rule gives a waste factor for a grade: the grades of the National Hardwood Lumber Association (NHLA) say how much of a board is clear (83 1/3 % for FAS, 66 2/3 % for #1 common), not how much a project loses.

**As built (#81).** The board foot and the rule for thin boards are from the *Rules for the Measurement and Inspection of Hardwood and Cypress* of the NHLA (2023, rule 16: lumber thinner than 1 in is measured as 1 in), checked on 2026-12-27. Softwood is sold by its nominal sizes (American Softwood Lumber Standard PS 20-20, 2.2). The order is worked out by the view `lumber_order`; the waste is kept in the project and changed with `set_cut_list`.

**Verification.** GoogleTest on the coffee table and on ready boards.

---

### R-WOOD-018 — Sheet layout

**Requires:** R-WOOD-016, R-WOOD-004, R-DRW-001

**Requirement.** The parts, each in its quantity in the cut list, are arranged on real sheets, usually 48 × 96 in, with the width of the saw's cut between them: that of the saw chosen for the parts, or 1/8 in, or what the member types. Their grain follows the sheet's grain while "Keep grain direction" is on; otherwise they may be turned. Every layout can be cut on a table saw, with cuts that go right across the piece in hand, and the first three cuts are numbered. Parts that are not rectangular count as their surrounding rectangle. Each sheet shows how much of it is used, for example "81 % used". A part too large for a sheet is listed and the rest is laid out. The result is the same every time, takes at most 5 seconds for 60 parts, and prints one page per sheet with names, sizes and grain. A drawn part that is not placed in Assembly while others are is left out and named. If a part, how often it is placed or a setting changes, the layout is drawn paler and marked as out of date until Optimise is clicked or the tab is opened again.

**Rationale.** The result tells members how many sheets to buy and where to cut first (SRC-23#p18). The tutorial's 81 % depends on parts whose sizes it does not give, so it is an example and not a test. Straight cuts across, the time limit and the three numbered cuts are assumed.

**As built (#81).** The layout is worked out in the background by the view `sheet_layout`; meanwhile Optimise reads Cancel. It tries many orders of the parts within a fixed amount of work, not a fixed time, so that every computer finds the same layout. It is a good layout, not proven to be the best one. A page is Letter, or A4 in a project in millimetres, laid sideways. The kerf of 1/8 in agrees with a common 10 in blade (Freud P410: 0.126 in).

**Verification.** GoogleTest with exact fits; every result is checked for distance, edges, grain and cuts.

---

### R-WOOD-019 — Printed plan set

**Requires:** R-WOOD-012, R-WOOD-014, R-WOOD-016, R-WOOD-018, R-DRW-005

**Requirement.** Plan set puts everything for the shop in one PDF, on Letter or Tabloid:

1. **Overall:** front, side and top, with the outer sizes.
2. **Exploded:** parts numbered in build order.
3. **One sheet per part** that is cut, with its dimensions and how many to make, as in the cut list. Equal parts share a sheet.
4. **Joinery details:** each kind of joint, enlarged.
5. **Cut list.**
6. **Sheet layout,** when plywood or another sheet is used.

Dimensions are fractions to 1/32 in. Parts with curves can have a full-size template, spread over pages; it is ticked at first. The member can leave sheets out or change their order, and the choice is remembered. The sheets are drawn from the model each time. If Test fit still has open reports, the window says so, but the plans can be exported. A part with a failed step has no page and is not in the cut list; the window and the printed cut list name it. The same goes for a drawn part that is not placed in Assembly while others are.

What is a curved edge: an arc or curve in the outline of the part, seen on its broad side, or on a narrow side when it is longer than twice the thickness. Holes, pockets and small rounded corners are none. Bought and reference bodies have no page, no template and no line in the cut list; they can be seen in the overall and the exploded sheet. Sizes that find no room beside a part are counted in a line on its sheet.

**Rationale.** The contents combine SRC-15#p6 (overview, a page per part, cut list, templates) with the coffee table's set of four sheets (SRC-26#p18): overall, exploded, leg and joinery. The four are the full set with the rest left out.

**Verification.** GoogleTest on the pages and their texts; Qt Test for the window and for the PDF, which is read back and measured. No page was printed on paper.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#81): the list is a view of the core and so is its CSV; texts that a spreadsheet would run as a formula get an apostrophe; glue-ups by their boards, turned parts by their blank, copies counted; parts made another way are named below the list; as built (#81): the kerf is that of the widest saw of the parts, or 1/8 in, until it is set; a changed name or setting makes the layout out of date too; a fixed amount of work, so every computer finds the same layout; as built (#82): the choice, the order and the paper are kept with the project when the plans are exported (C6); a part that cannot be computed gets no page and is named (new C8, TC-4); what counts as a curved edge, templates ticked at first; as built (#81): rough boards thinner than 1 in are counted as 1 in, as the trade does; one waste for the project; ready boards without waste, one part to a width; parts larger than their stock are named; as built (#81): the cut list shows the note and the full length, on the screen, on paper and in the CSV file; audit (#402): test case for the face of pocket holes, not yet tested (#408); as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood; as built (#80): inlay pocket and insert, also from a drawing file; as built (#79): the turning profile and its 1:1 template |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile; as built (#76): joinery; as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel; as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit; as built (#77): cabinet, drawers and panel from boards |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile; as built (#76): joinery; as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel; as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit; as built (#77): cabinet, drawers and panel from boards |
| 0.2.0 | 2026-12-14 | Page created |
