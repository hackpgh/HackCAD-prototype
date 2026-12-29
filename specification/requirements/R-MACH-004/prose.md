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
