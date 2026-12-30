---
title: "Requirements: Machining and casting"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.MACH
---

# Requirements: Machining and casting

### R-MACH-001 — Metal stock library

**Requires:** R-WOOD-001, R-WOOD-002

**Requirement.** Metal stock works like lumber. There are six shapes: flat bar, plate, round, square, tube (round or square) and angle, in inch and in metric sizes. Pick a size and an alloy, give a length, and a solid with exactly that section appears; tubes are hollow. A plate is cut to a width as well. The part remembers the stock and the alloy, for its drawing and for the CNC job. `stock.thickness` and `stock.width` work as they do for wood; a tube also has `stock.wall`, and a plate has no width of its own. A space or a member can add sizes. A length of zero or an impossible tube wall is refused.

**Rationale.** MC-1 asks for inch and metric sizes of these shapes (SRC-15#p20). It gives none, so they come from what two dealers sell, read on 2026-12-28: the inch sizes from the product pages of Speedy Metals (https://www.speedymetals.com), the metric ones from the 2026 Metric Metals Reference Guide of Parker Steel (https://www.metricmetal.com). Not every size is sold in every alloy: inch plate of plain steel is A-36 and not 1018, square aluminium tube is 6063-T52, metric aluminium bar is mostly 6060-T6, and some brass is 260, 272, 378 or 385. The library says what the dealer says, and leaves out a size that neither lists.

The sizes are the ones that metal is sold by, and those that the part is made with. Metal has no difference between a name and a real size as lumber has, but it does have tolerances, which are not in the library: hot rolled steel in particular is a little off. Real angle and square tube have rounded corners; square ones are a simplification. The wall of a tube is given as a measure and not as a gauge, because a gauge number means another thickness for steel than for aluminium.

**Verification.** GoogleTest on section areas; Qt Test for the shelf.

---

### R-MACH-002 — Tolerances on dimensions

**Requires:** R-DRW-004

**Requirement.** A length or an angle can have no tolerance, a ± value, separate plus and minus values, two limits, or a fit code. HackCAD always shows the smallest and largest size that result. The model itself keeps the plain size. If that size changes later, the plus and minus values stay; limits typed as two sizes are kept as their distance from the plain size. An upper limit below the lower one is refused. On drawings a tolerance looks like 22 ±0.05, or 22 with +0.02 above −0.01, or 22.05 above 21.95. It comes along when a dimension is imported, and can also be put on a dimension made on the sheet. A dimension that was imported takes its tolerance from the model only, so that the sheet and the model never say two things.

Some sizes take none: a count, the size of a thread, a dimension that only measures, and a hole that follows the part put into it, whose fit is set with the hole. The refusal says which it is.

**Rationale.** Keeping the geometry at its plain size is usual: the machinist aims within the limits (SRC-22#p15). Keeping the deviations when the size changes is assumed.

**As built (#85).** The tolerance of a size in the model is kept as deviations in the feature that has the size (M-FEAT-1.F11), with the formulas of ± and of plus and minus values, which follow their parameters. If a parameter changes so that the values become impossible, such as an upper one below the lower, the change of the parameter is accepted and the tolerance keeps its last possible values without a message. The tolerance of a dimension made on the sheet is kept there (M-DRW-1.F6); a formula typed for it is worked out once and does not follow later. A dimension placed by hand on an edge of a view measures the drawing, so it does not show the tolerance of the model size behind that edge; import the dimension for that.

**Verification.** GoogleTest for limits and texts, Qt Test for the panel.

---

### R-MACH-003 — ISO 286 fits

**Requires:** R-MACH-002

**Requirement.** For a hole or a shaft up to 120 mm, the member picks a purpose or a code:

| Purpose | Code | Use |
|---|---|---|
| Loose running | H11/c11 | dirty or rough machinery |
| Free running | H9/d9 | turns fast, precision not needed |
| Running | H8/f7 | turns and stays centred |
| Sliding | H7/g6 | slides by hand, almost no play |
| Locating | H7/h6 | fits together by hand, comes apart |
| Locating, light tap | H7/k6 | needs a tap, comes apart |
| Locating, tight | H7/n6 | needs a press, can come apart |
| Press | H7/p6 | pressed, stays |
| Heavy press | H7/s6 | pressed or shrunk on, permanent |

The limits appear at once: a 22 mm bore with H7 may measure 22.000 to 22.021 mm. For a pair the smallest and largest gap is shown; for 22 mm H7/g6 that is 0.007 to 0.041 mm. Inch sizes are converted and shown with four decimals. Fits are offered only on round features, and only for sizes in the table.

Check values in micrometres, from ISO 286-2 (upper / lower):

| Size | H7 | g6 | h6 |
|---|---|---|---|
| 3–6 | +12 / 0 | −4 / −12 | 0 / −8 |
| 6–10 | +15 / 0 | −5 / −14 | 0 / −9 |
| 10–18 | +18 / 0 | −6 / −17 | 0 / −11 |
| 18–30 | +21 / 0 | −7 / −20 | 0 / −13 |
| 30–50 | +25 / 0 | −9 / −25 | 0 / −16 |

A fit can be typed over: the panel then says "Your own values" with what the code would give, and one press takes the fit back. If a size grows out of the table later, its code stays, without limits, and the panel says why.

**Where the values come from.** They are in `data/fits/iso-286.json`, typed in from IS 919 (Part 2):1993, the Indian edition that is identical with ISO 286-2:1988, read on 2026-12-28 at https://law.resource.org/pub/in/bis/S01/is.919.2.1993.pdf. They were compared with the tables of ANSI B4.2-1978 (R1994) at https://faculty.ksu.edu.sa/sites/default/files/fits_si_tables_ansi_b4.2-1978_r1994_1.pdf. Of 1188 values two differ, and both are misprints of that copy, as its own fit columns and the rows beside them show: d9 at 1 mm (0.995 for 0.955) and d9 at 12 mm (11.956 for 11.950). Every zone is also exactly as wide as its grade allows. The edition of 2010 calls itself technically revised and was not read, so TC-M1 stays open.

**Rationale.** The first value, Ø22 H7 = 22.000 to 22.021, is in SRC-22#p15. The choice of codes and the limit of 120 mm are assumed. Holes K, M, N and P need a further rule (delta) and are left out, as are all other codes.

**Verification.** GoogleTest on the check values; a manual check on the full table.

---

### R-MACH-004 — Threads and tap drills

**Requires:** R-DRW-008, R-DRW-009

**Requirement.** Pick Metric, UNC or UNF and a size, and the tap drill is filled in. Covered are M2 to M12 coarse, and #4 to 1/2 in in UNC and UNF. A blind hole is drilled three pitches deeper than its thread, so the tap has room: M5, 10 mm deep, gets a 4.2 mm hole 12.4 mm deep. The hole keeps its thread's name for the hole table, the callout and the CNC job. Changing the thread changes every hole of the group. Members can type their own drill size, between the thread's inner and outer diameter; it is marked as theirs, and a new thread it does not suit is refused. If the drill would come through the other side, or leave less than 1 mm, the panel says so and offers a through hole.

Check values:

| Thread | Pitch | Tap drill |
|---|---|---|
| M3 | 0.5 mm | 2.5 mm |
| M4 | 0.7 mm | 3.3 mm |
| M5 | 0.8 mm | 4.2 mm |
| M6 | 1 mm | 5.0 mm |
| M8 | 1.25 mm | 6.8 mm |
| #10-24 UNC | 24 per inch | 0.1495 in (#25) |
| 1/4-20 UNC | 20 per inch | 0.201 in (#7) |
| 1/4-28 UNF | 28 per inch | 0.213 in (#3) |
| 3/8-16 UNC | 16 per inch | 0.3125 in (5/16) |

**Rationale.** Diameters and pitches were checked on 2026-12-28: metric ones against ISO 262:1998 and ISO 724:1993, read as the Indian Standards IS 4218-4 and IS 4218-3 that adopt them; UNC and UNF against the US handbook NBS H28 (1969), Part I, table A3.1. The edition of ASME B1.1 in force was not read. The metric tap drills are those of a published chart after ISO 2306:1972 (the standard itself was not read); a second chart agrees but for M12, 10.3 mm instead of 10.2. H28 names several drills for each inch thread; the one that the Unbrako guide and a second shop chart both give is used. They leave from 68 to 80 % of the thread and are recommendations. In steel a larger drill, about 50 %, is easier on the tap: type it as an own size. A drill point adds to the depth, so the warning counts the 118° point too. The range of sizes, three pitches and 1 mm are assumed. Metric fine threads are not in the list.

**Verification.** GoogleTest on the check values; Qt Test for the panel.

---

### R-MACH-005 — Clearance holes, counterbores and countersinks

**Requires:** R-MACH-004

**Requirement.** Choose the screw, and the hole for it follows. A clearance hole comes as Close, Normal or Loose; Normal is the usual one. A counterbore for a socket head screw is as deep as the head is high. A countersink for a flat head is 90° for metric screws and 82° for inch ones, as wide as the head would be with a sharp edge, so a real head, whose edge is a little rounded, is flush or slightly below the face. Change the screw and all sizes change. Any of them can be typed over and is then marked as the member's own; the choice of Close, Normal or Loose and the own sizes are kept with the hole, and choosing another screw brings its standard sizes back. A head recess that would leave less than 1 mm of material is refused.

Check values for ISO 273 clearance holes:

| Screw | Close | Normal | Loose |
|---|---|---|---|
| M3 | 3.2 | 3.4 | 3.6 |
| M4 | 4.3 | 4.5 | 4.8 |
| M5 | 5.3 | 5.5 | 5.8 |
| M6 | 6.4 | 6.6 | 7 |
| M8 | 8.4 | 9 | 10 |

**Rationale.** SRC-20#p21 says that #10 flat heads are made for 82°. The sizes were checked on 2026-12-28, each against a second source where there is one:

- Metric clearance holes: ISO 273:1979, read as IS 1821:1987; no differences.
- Inch clearance holes: ASME B18.2.8 as a published chart gives it; the standard was not read. Two other tables agree. Older charts have smaller holes.
- Metric socket heads: ISO 4762:2004, read as IS 2269:2006, the plain head. Knurled heads are up to 0.27 mm wider.
- Metric counterbores: IS 3406-2:1986, for example 11 mm for M6. DIN 974-1 was not read. The Unbrako guide has other widths, from 0.75 mm less to 0.5 mm more.
- Metric flat heads: socket flat heads of the Unbrako guide (ISO 10642) from M3; M2 and M2.5 from ISO 2009, read as IS 1365:2005.
- Inch socket and flat heads: ASME B18.3 as the Unbrako guide gives it; the standard was not read. The inch counterbores are from this guide alone.

The flat heads are those of socket screws. Slotted and cross-recess screws can have other heads, for example 0.385 in instead of 0.411 in for #10; no open source confirmed those, so the member types that size over. The 1 mm limit is assumed.

**Verification.** GoogleTest on the check values and on geometry.

---

### R-MACH-006 — Mark faces as machined

**Requirement.** Select faces and mark them as machined, with how smooth they must be: Ra 0.8, 1.6, 3.2 (the default) or 6.3 µm, or another value. All selected faces are marked in one step. Marked faces get a pale green tint and a small finish symbol, which can be turned off in the view menu. The mark changes no geometry and stays on its face when the part is edited; if a cut divides the face, both pieces keep it. A list shows the marked faces. The casting tools, the CNC job and the drawing read the marks.

**Rationale.** Marking once drives three later steps (SRC-22#p22). The four finish values are the common ones for milling and turning; only 3.2 is in the source.

**Verification.** GoogleTest for storage, Qt Test for the view.

---

### R-MACH-007 — Pattern linked to the finished part, in three states

**Requires:** R-MACH-006, R-FAB-001

**Requirement.** Make pattern takes the finished part, the metal, the kind of mould and a flat parting face, the plane where the mould opens. The pattern is worked out from the finished part, always in the same order: small holes are filled, machined faces get extra metal, walls get their draft, and everything is enlarged for shrinkage. The as-cast part is the same without the enlargement; it is what comes out of the sand, and it is used as stock for machining. Both are recomputed whenever the finished part changes, and the finished part is never touched. The pattern is marked print and the part cast. A switch, Finished · Pattern · As-cast, shows one state at a time, each with its own colour, name and hatching. Trying to edit the pattern or the as-cast part is refused with "Change the finished part; the pattern follows" and a button that goes there.

**Rationale.** The three linked states are the main idea of the tutorial, and confusing them its main risk (SRC-22#p20). The order follows from the steps on SRC-22#p10–p12; the allowance is applied before draft so that the draft is the final shape of every wall.

**Verification.** GoogleTest for bodies and refusals, Qt Test for the switch.

---

### R-MACH-008 — Shrink from a sourced list

**Requires:** R-MACH-007

**Requirement.** Metal shrinks as it cools, so the pattern is made larger. The amount comes from a list of metals, each with its source. Version 1 ships A356 aluminium with 1.3 %: a length of 200 mm becomes 202.6 mm on the pattern. The space can store the value it measured itself; that one is used first and is shown with its date. A metal without a sourced value asks for a number. From 0 to 5 % is accepted. The enlargement starts from the middle of the parting face, which therefore stays flat on its plane.

**Rationale.** 1.3 % for A356 is from SRC-22#p12. Values vary by alloy and foundry (UF-40), so other metals are added only with a source. The 5 % limit is assumed.

**Verification.** GoogleTest.

---

### R-MACH-009 — Mirror warning and casting title block

**Requires:** R-MACH-007, R-DRW-010

**Requirement.** Mirroring a cast part makes a different part, which needs a second pattern. HackCAD says so before it makes the copy and offers to turn a copy round instead. If the member keeps the mirror, the copy is marked "needs its own pattern". A part that is its own mirror image gives no warning, nor does a copy that is only moved or turned. Drawings of castings have their own template: the title block gives the alloy, such as A356-T6, and two general tolerances, machined ±0.1 mm and as-cast ±1 mm, which can be changed.

**Rationale.** One pattern makes both side plates only because the second is turned and not mirrored (SRC-22#p16, UF-44). The tolerances are from SRC-22#p19 (UF-46).

**Verification.** GoogleTest for the rule, Qt Test for the message.

---

### R-MACH-010 — Draft check and draft

**Requires:** R-MACH-007

**Requirement.** A pattern is pulled out of the sand, and walls that run straight along the pull tear the mould. Draft check colours every face of the pattern: green, at least 1° of taper, comes out cleanly; amber, between 0.1° and 1°, might drag; red, less than that or an undercut, will tear the sand. Each colour also has its own hatching, and hovering it shows the words with a short animation of a pattern lifting out. "Add draft to red faces" tapers them by 2°, or another angle from 0.5° to 10°, keeping each wall's size at its end nearest the parting plane. A face that cannot be tapered stays red with the reason. Only the pattern and the as-cast part change, never the finished part.

**Rationale.** A taper of 1–3° releases cleanly, and 2° is the tutorial's value (SRC-22#p10). The limits between the colours and the accepted range are assumed.

**Verification.** GoogleTest on faces of known angle, Qt Test for colours.

---

### R-MACH-011 — Machining allowance and core check

**Requires:** R-MACH-007

**Requirement.** Faces marked as machined get extra metal, 2 mm unless changed (0 to 10 mm), so there is something to cut. A bore gets smaller by twice that: Ø22 becomes Ø18. Holes along the pull direction under Ø12 are cast solid and drilled later, because small holes cast badly; the limit can be changed, and single holes kept. A hole that the allowance would close is filled too. Holes at an angle to the pull would need a separate sand core. The core check finds them; those under Ø20 are set to Drill after casting, larger ones to Sand core, and the member can change each. The reason is given in one line. Holes to drill later are put on a list for the machining job. A hole made with a core is solid on the pattern, open in the as-cast part, and listed as "needs a sand core".

**Rationale.** The 2 mm, Ø12 and Ø20 are from SRC-22#p11 and p12 and UF-41. The two limits are for different holes: Ø12 for holes along the pull, Ø20 for holes across it. The 5° and the 10 mm limit are assumed. HackCAD does not model the core or its prints.

**Verification.** GoogleTest on the side plate.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#86): the clearance, counterbore and head sizes are checked against named sources; a flat head is measured to its sharp edge; as built (#85): tolerances are kept as deviations beside the settings of a feature; which sizes take none; the table of fits names its source; own values, unknown side and sizes that leave the table; as built (#85): a parameter that makes a tolerance impossible is accepted and the tolerance keeps its last values; a formula on a sheet dimension is worked out once; as built (#86): the thread and tap drill sizes are checked against named sources, with their differences; as built (#84): metal sizes from two dealers' lists with the alloys they name, the length in the properties of the tool Metal bar, metal kept out of the lists for wood |
| 0.2.0 | 2026-12-14 | Page created |
| 0.2.0 | 2026-12-14 | Page created |
