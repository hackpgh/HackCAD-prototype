---
title: "Auto placement: the experiment"
---

# Auto placement: the experiment

Can HackCAD place the parts of a board well enough by itself? This page is the result of an experiment that had to answer that before auto
layout is built (#130, R-ELEC-019). Nothing of it is in the app. It is the evidence for auto layout (R-ELEC-040, #131).

!!! warning "Computed, not built"
    All boards here exist only as data. Nothing was milled, soldered or tried by hand, and the developer has not reviewed the result yet.

## The decision

**Build auto layout with the method "improved": start from where the parts are, and improve that in small steps.** It met every target on both
boards. The plain breadboard arrangement did not: on the night light parts overlap. So auto layout does not fall back on it.

One thing must be added in #131. A few placements on other boards came out with parts too close or over the edge. Auto layout therefore
has to check its own result, and take the next seed or refuse when it cannot be built.

## The targets

They were fixed in the requirement before anything ran. Each method ran with the seeds 1 to 10 on each board.

| Board | Target | As it is | Improved | Scattered |
|---|---|---|---|---|
| Night light | At least 9 of 10 connections without a jumper and at most 1 jumper, in 8 of 10 seeds | **Not met**: 0 of 10 seeds (8 connections, 1 jumper, 1 left open) | Met: 10 of 10 seeds (10 connections, no jumper) | Met: 10 of 10 seeds |
| Night light | No overlapping parts | **Not met**: 4 pairs | Met: 0 | Met: 0 |
| Night light | No fixed part moved | Met: 0 | Met: 0 | Met: 0 |
| Night light | At most 2 s for a placement | Met: under 0.01 s | Met: 0.19 s at most | Met: 0.19 s at most |
| Handheld | No overlapping parts | Met: 0 | Met: 0 | Met: 0 |
| Handheld | No fixed part moved | Met: 0 | Met: 0 | Met: 0 |
| Handheld | At most 2 s for a placement | Met: under 0.01 s | Met: 0.38 s at most | Met: 0.39 s at most |

- **As it is** keeps the breadboard arrangement. It does not depend on the seed, so its ten runs are equal.
- **Improved** starts from the same places and makes 240 000 small random changes, of which it keeps those that pay.
- **Scattered** does the same from random places. It shows what the start is worth.

The night light has no fixed parts, so "no fixed part moved" says nothing there. The requirement has no target for the connections of the handheld.

## The numbers

Middle value of the ten seeds. An airwire is the straight line of a connection that has no trace yet.

| Board | Method | Airwires | Crossings | Without a jumper | Jumpers | Left open |
|---|---|---|---|---|---|---|
| Night light | As it is | 138.2 mm | 5 | 8 of 10 | 1 | 1 |
| Night light | Improved | 74.4 mm | 0 | 10 of 10 | 0 | 0 |
| Night light | Scattered | 74.8 mm | 0 | 10 of 10 | 0 | 0 |
| Handheld | As it is | 1049.6 mm | 39 | 22 of 22 | 0 | 0 |
| Handheld | Improved | 818.2 mm | 16 | 22 of 22 | 0 | 0 |
| Handheld | Scattered | 818.2 mm | 16 | 22 of 22 | 0 | 0 |

A second run wrote the same file, apart from the times. The times are of one Mac that was busy with other work.

## Best and worst boards

Blue is copper on the bottom and red on the top, green a jumper, dashed orange a connection left open, dark dots are vias. A thick outline is a fixed part.

![Night light, best: short blue traces around the controller, no jumper](img/auto-placement/night-light-best.png)

**Night light, best:** scattered, seed 3, 73.7 mm. The best of improved is nearly the same, with 73.8 mm (seed 2).

![Night light, worst: light sensor, button and a resistor lie on the controller, with one jumper and one open connection](img/auto-placement/night-light-worst.png)

**Night light, worst:** the breadboard arrangement as it is. Light sensor, button and resistor lie on the controller, because Promote draws the
breadboard together.

![Handheld, best: the Raspberry Pi stands beside the stick on the left](img/auto-placement/handheld-best.png)

**Handheld, best:** improved. All ten seeds end in the same places.

![Handheld, worst: the Raspberry Pi lies in the middle and traces cross the board](img/auto-placement/handheld-worst.png)

**Handheld, worst:** the start as it is. It can be built too, with longer traces.

## What the two boards do not show

- **The handheld says almost nothing about the methods.** Only two of its parts are free, it has copper on both sides, and Route assist finishes every connection even without improving.
- **The night light is easy.** Random places reach 10 of 10 as well, so it does not show that the breadboard is a good start.

Six more boards were therefore made by a program, single-sided and without fixed parts, with 11 to 23 connections. They had no part in choosing the weights.

| On six other boards, 60 runs for each method | As it is | Improved | Scattered |
|---|---|---|---|
| Placements that can be built | 10 of 60 | 59 of 60 | 55 of 60 |
| Connections without a jumper | 860 of 940 | 924 of 940 | 920 of 940 |
| Jumpers / left open | 40 / 40 | 10 / 6 | 6 / 14 |
| Boards that can be built and need no jumper | 0 of 60 | 50 of 60 | 46 of 60 |

- One board of the six (made 105) needed luck: 5 of its 10 seeds gave all connections without a jumper, and one seed gave only 6 of 13 and was the one that cannot be built.
- The start from the breadboard is a little better than random places. The difference is small.
- The handheld with all its 31 connections was tried too: 31 of 31 with every method.

## The weights

The method adds up a cost in millimetres and looks for the lowest.

| Weight | Value | Meaning |
|---|---|---|
| Airwires | 1 per mm | The length of all airwires |
| Crossing | 5 mm | For each crossing of two airwires |
| Gap | 1 mm | Room asked for between two parts |
| Too close | 20 mm per mm, and no fixed price | For parts nearer than the gap, pads nearer than 0.4 mm, or parts over the edge margin of 2 mm |
| Role | 0.5 per mm | For a connector or switch away from the edge, and the controller away from the middle |
| Steps | 240 000 | Always as many, so that no clock decides |
| Allowed loss | 20 mm down to 0.2 mm | How much worse a step may be, at the start and at the end |

**How they were chosen.** Six practice boards, made by the same program as the six above but different ones, were the only ones used. The two
boards of the requirement were measured after the weights were frozen, and nothing was changed after that.

1. The first round tried 20 sets: a crossing at 0, 5, 10, 20 and 40, a gap of 1 and 2.5 mm, and role 0 and 0.5.
2. It showed a mistake. A fixed price of 100 for each overlap was a wall: the search could not push a part past another one, and ended with overlaps.
3. The second round tried 36 sets, with that price at 0, 20 and 100 and with 60 000 and 240 000 steps. Before it ran, the rule was made stricter: connections on a board that cannot be built count as none.

| On the practice boards | Can be built | Connections without a jumper, those boards only |
|---|---|---|
| As it is | 0 of 18 | 0 % |
| **Chosen**: crossing 5, gap 1, no fixed price, 240 000 steps | 57 of 60 | 93.1 % |
| The same with crossing 0 | 56 of 60 | 91.1 % |
| The same with crossing 20 | 51 of 60 | 81.8 % |
| The same with 60 000 steps | 53 of 60 | 84.5 % |
| The same with gap 2.5 | 50 of 60 | 80.2 % |
| The same with a fixed price of 100 | 47 of 60 | 75.3 % |

The best sets are so close that the order between them may be chance. That a large gap, a high price for crossings and a fixed price
are worse is clear. The allowed loss and the 20 mm per mm were set once by judgement and not varied. All 57 rows are in `results/weights.md` beside the code.

## What is still uncertain

**Switches and connectors do not reach the edge.** R-ELEC-040 wants them there. With role 0.5 the button of the night light typically ends 9.4 mm inside the edge margin.
A test with role 5 was made after the results were known, so it is a hint and not part of the verdict:

| Improved | Role 0.5 | Role 5 |
|---|---|---|
| Night light: connections without a jumper | 100 of 100 | 100 of 100 |
| Night light: airwires, middle value | 74.4 mm | 86.4 mm |
| Six other boards: switches and connectors within 1 mm of the margin | 2 of 60 runs | 58 of 60 runs |
| Six other boards: connections without a jumper | 924 of 940 | 924 of 940 |
| Six other boards: placements that can be built | 59 of 60 | 57 of 60 |

Other open points:

- The method knows nothing of what a part is for. It can put the LED beside the light sensor, or turn the USB plug of the controller away from the edge.
- "Controller in the middle" and "USB plug at the edge" can contradict each other.
- Fixed parts were tried only on the handheld, with two free parts. The weights were chosen on boards without fixed parts.
- Capacitors near their supply pin, parts on the bottom, free angles and oval pads were not tried.
- 30 parts within 2 s (R-ELEC-040) was not measured. The largest board here has 23 connections, apart from the handheld.
- Trying several seeds and keeping the best routed board would probably help on hard boards. It was not tried.
- Route assist ran net by net. Taking traces up again (R-ELEC-041) was not part of it.
- Windows and Linux were not tried. They may give other places from the same seed.

## To look at before auto layout is built

1. Look at the two best boards. Would you solder and use them as they are? Look at LED and light sensor, the USB plug of the Nano, and access to the connectors of the Pi.
2. Decide how hard switches and connectors are pulled to the edge: role 0.5 as measured here, about 5, or a fixed rule.
3. Decide whether the controller belongs in the middle or with its plug at the edge.
4. Mill one night light of the method "improved", if possible, as no board of it has been made.
5. Confirm the decision on #130, and name it in #131.

## The two stored boards

The boards of the requirement are not the samples of the app, so the experiment has its own.

| Board | Requirement | In the app | Used here |
|---|---|---|---|
| Night light | 70 × 50 mm, single-sided, 10 connections | The sample is only a case, without a circuit | The circuit that the tests of Promote use, on a half breadboard, promoted to 70 × 50 mm |
| Handheld | 220 × 88 mm, controls fixed, 22 connections | The sample is 221 × 88 mm with 31 connections, already routed. The ready game controller is 220 × 88 mm with 31 connections | The ready game controller without X, Y, Select, Start and the address wire. That leaves 22 |

- Which 22 connections the requirement means is not written anywhere. This choice is ours, made before the runs.
- Six buttons and the stick are fixed. The converter (U1) and the Raspberry Pi (U2) are free.
- A Raspberry Pi cannot stand on a breadboard, so the handheld has no breadboard arrangement. It starts with its free parts at the free places nearest the middle.
- A board in HackCAD has no lock for parts. Only the experiment holds them, and the app did not get one.

## How it was measured

- A connection counts as made without a jumper when Route assist routed it net by net, or finished it in the jumper step without one. On both boards the two counts are equal.
- Airwires, crossings, overlaps and moved parts are counted by code that is tested on tiny boards with known answers.
- After routing, a separate walk follows traces, vias and jumpers from pad to pad and compares the result with the circuit. It shares no code with the router.
- The time is that of the placement alone, without routing.
- The experiment took one working day, of three allowed.

The code is in `tests/spikes/auto_place/`, with a README and the result files. No target of the app uses it. `auto_place_tests` runs with the other tests.

| Test | What it checks |
|---|---|
| `AutoPlace.Counts…`, `AutoPlace.JoinsANet…` | R-ELEC-019 TC-1: lengths, crossings, overlaps and moved parts with known answers |
| `AutoPlace.Walk…`, `AutoPlace.Connects…` | The walk along the copper, and both boards after routing |
| `AutoPlace.FullRun…`, `AutoPlace.Judges…` | R-ELEC-019 TC-2: a row for each board, method and seed, and the verdicts. To save time it runs the night light and a made board; the handheld has a test of its own |

See also [Promote and jumpers](promote-and-jumpers.md), [Route assist](route-assist.md) and [Show as breadboard](show-as-breadboard.md).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2027-01-02 | The page: the result of the experiment (#130) |
