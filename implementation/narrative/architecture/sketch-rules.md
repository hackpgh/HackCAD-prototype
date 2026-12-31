---
title: Rules of a sketch
---

# Rules of a sketch

How a sketch says what is still free, how its rules are read out in words and marked in the view, and how a member adds and removes them. It realizes part of A-SOLV-1,
A-DOC-1 and A-UI-1, implements R-SKT-015 to R-SKT-025 (R-SKT-015 together with [Sketches on planes and faces](sketches.md)), R-SKT-046 and R-SKT-050, and builds SCR-SKETCH-02, DLG-SKETCH-02, DLG-SKETCH-03 and E5 to E8, E14, S9, S11 and I6 of SCR-SKETCH-01.
The rules that a shape gets while it is drawn are on [Drawing in a sketch](sketch-drawing.md#rules-that-are-added-by-themselves).

## Everything goes through SketchRules

```mermaid
flowchart TD
  core["hc_query: sketch_rules<br/><small>names, sentences, states, what is free</small>"] -->|"once after each change"| rules["SketchRules<br/><small>the rows, the lit one, the chosen one</small>"]
  rules --> canvas["SketchCanvas<br/><small>colour, dashes, handles</small>"]
  rules --> arrows["SketchArrows<br/><small>how the selection can move</small>"]
  rules -->|"SketchMode: status(), hint()"| bars["Status bar, hint bar"]
  rules <--> marks["SketchMarks<br/><small>signs in the view</small>"]
  rules <--> list["RuleList<br/><small>SCR-SKETCH-02</small>"]
  picks["SketchPicks<br/><small>what is selected</small>"] --> constrain["SketchConstrain<br/><small>Space, right-click, menu, keys</small>"]
  constrain -->|"sketch_fits, on demand"| picker["RulePicker<br/><small>DLG-SKETCH-02</small>"]
  constrain --> rules
  rules <-->|"the question, the answer"| clash["SketchClash<br/><small>DLG-SKETCH-03</small>"]
  rules -->|"sketch_clash, when a rule is refused"| why["hc_query"]
  rules -->|"add_rule, change_rule, remove_rules, hide_rules, lock_position"| document["Document"]
```

The marks and the list do not know each other. Both light and choose a row in `SketchRules`, and both are told when it is another one. So what is pointed at in one is lit in the other.

| File | What it does |
|---|---|
| `src/core/sketch/words.h` | `Names` of the shapes, `rows()` of the list, and the sentence of every rule, from a table of templates |
| `src/core/sketch/fits.h` | `fits()`: the rules for a selection, the likeliest first. `add_rule()`, `remove_rules()` |
| `src/core/sketch/clash.h` | `explained()`: the fewest rules that a new one fights, the sentence about them, and each way to make room. `fight_nearby()`: the quick look before a large sketch is solved |
| `src/core/sketch/measure.h` | `measured()`: the size that a dimension has now; `measure()` brings those that only measure up to date |
| `src/core/sketch/part.h` | `hanging_on()`: the part of a sketch that a change concerns |
| `src/core/sketch/outlines.h`, `figures.h` | `rectangles()`, and `figures()`: the shapes as a member sees them, so a rectangle is one thing and not four lines |
| `src/core/sketch/missing.h` | What of each figure is free. Inside the solver only, called by `analyse(sketch, figures)` |
| `src/core/sketch/standing.h` | `standing()`: the sentence of the status bar |
| `src/core/sketch/lock_position.h` | `lock_position()` |
| `src/shell/sketch_rules.h` | `SketchRules`: the rules of the open sketch in the shell, with the sentence and the directions |
| `src/shell/sketch_targets.h` | What is selected: whole shapes or single edges, how each can move, and how that is said |
| `src/shell/sketch_arrows.h` | `SketchArrows`: the arrows in the 3D view |
| `src/shell/sketch_marks.h` | `SketchMarks`: their marks in the 3D view |
| `src/shell/sketch_sizes.h` | `SketchSizes`: [what can be done with the sizes](#sizes-with-names) in the view. The tool that makes them is on [Dimensions of a sketch](dimensions.md) |
| `src/shell/rule_list.h` | `RuleList`: the list in the Properties panel |
| `src/shell/sketch_constrain.h`, `rule_picker.h` | The ways to a new rule, and the list that Space opens |
| `src/shell/sketch_clash.h` | `SketchClash`: shows the card while a rule waits, finds its place, keeps the pointer off the shapes, draws where they would go |
| `src/shell/sketch_clash_card.h` | `SketchClashCard`: the card itself, DLG-SKETCH-03. What it shares with the card of [positioned parts](assembly-positions.md) is `ClashCard` in `clash_card.h` |
| `src/shell/sentence_button.h` | `SentenceButton`: a button with as many lines of text as it needs, on this card, the repair card and the library rail |
| `src/shell/place_beside.h` | `placeBeside()`: where a frame over the view covers nothing. For the card and for the fields of `SketchValues` |
| `src/shell/sketch_rule_kinds.h` | The table of rules for menu, picker, keys and hints |
| `src/shell/mark_toggle.h` | Show all, Show dimensions, Show none; `HiddenMarks`, the count of marks left out at this zoom (E14) |
| `src/shell/mark_room.h` | `markRoom`: the thresholds of R-SKT-046; `MarkRoom`, which remembers what is out; how long a rule's curves and a dimension's span are on screen |

## A rule under the pointer

While the pointer rests on a glyph or on a row of the list, that rule is `SketchRules::lit()`, and `hovered()` gives its row; it is null otherwise (R-SKT-050, SCR-SKETCH-01.S11, SCR-SKETCH-02.E3). The view is drawn again at once, so the highlight comes and goes with the pointer (C5).

| What | Where | How |
|---|---|---|
| The shapes that the rule ties (C1) | `SketchMarks::draw()` | Their outlines in one body, drawn twice: 12 px in the hover edge colour at 35 %, then 4 px at full strength |
| The points that it ties (C2) | `pointsOf()` in `sketch_marks.cpp` | The points it names, and the ends and corners of the shapes it ties as a whole (not their centres): one line of length 0 each, which the renderer draws round, 12 px in the background colour under 9 px in the hover edge colour, so a 1.5 px ring |
| The rest of the sketch (C3) | `SketchCanvas::draw(…, dimmed)` from `SketchMode::draw()` | Shapes, handles and region fills at `DIMMED` (35 %) of their opacity, but for shapes in conflict; the grid, the [axes](sketches.md#the-axes) and the origin stay |
| Glyphs and size labels (C3) | `SketchMarks::giveWay()` | Plain marks get `SketchSign::faded` and are painted at `DIMMED`; lit marks and those of rules that fight (`wrong`) stay. Plain size lines go from 70 % to 70 % × 35 % in `drawSizes()` |
| Row and glyph together (C4) | `RuleList` rows, `SketchMarks::hover()` | Both set `light()`; the row takes the AlternateBase background and the glyph the lit tone |

`DIMMED` is in `sketch_glyphs.h`, which the canvas and the marks share. A hovered rule adds four layers to the view (halo, line, ring, dot); a chosen rule keeps its 3.5 px line. The hover edge colours of the three themes have a contrast of at least 3:1 with the canvas (C6).

## Sizes with names

A size in the view is a place of a [parameter](parameters.md) like a field. `SketchSizes` is the layer for it.

| What a member does | What happens |
|---|---|
| Looks at it | `wall = 2 mm` in purple, or `wall * 2 = 4 mm`; a long formula is cut on the mark and whole in the popup |
| Rests on it | After half a second the other unit and the other places that use the parameter; a click on one goes there |
| Double-clicks | [The field on the label](dimensions.md#typing-on-the-label). For a size that is only a name it changes the parameter, and says in how many places |
| Drags the label | It stays [where it is put](dimensions.md#drawing) |
| Shift and click | Chooses several sizes |
| Right-clicks | Make parameter, Use one parameter, Change ‹name›, Change only this size, Show uses, Flip to, Switch R / Ø, Make reference or Make driving, Remove. What cannot be done is disabled and says why, such as `These sizes aren't equal: 8 and 10` |

A row of the view `sketch_rules` has the formula as `written` beside the size it comes to. All changes go through `SketchRules`, so a size that cannot hold opens the card, with a formula as with a number.

## What a shape looks like

Colour never says it alone (R-SKT-016).

| State | Colour | What else differs |
|---|---|---|
| Can still move | Blue | Its handles are rings |
| Fully defined | The colour of text | Its handles are filled |
| Rules disagree | Red | A triangle stands beside the mark of each of these rules, and the hint bar names them |
| [Projected](projected-edges.md) | Blue | Long dashes, and the mark of a link |
| Source lost | Grey | Long dashes, and the mark of a broken link |
| Construction | As its state | Thin, with short dashes |

The states come from `analyse()`, as in the view `sketch_state`. During a drag, which changes no rule, they are not read again.

## What is still free

`analyse(sketch, figures)` reads the free motions of the solver once and answers three things from them:

| Answer | Where it shows |
|---|---|
| Each entity's directions | The arrows of a single edge |
| How each figure moves as a whole: two moves, one or none, and a turn | The arrows of a shape, and the words in the hint bar |
| The quantities that are missing, in the order of R-SKT-021.C1. One counts only when fixing it, after those before it, takes a freedom | The sentence in the status bar |

- **Two texts.** The status bar counts and names for the whole sketch: `2 things free: height, position`. The hint bar says it of the one selected shape in plain words: `Circle 1 can still move left and right`. With several selected, it keeps its usual words.
- **A click on the status bar** selects everything that is free. The text is underlined only then; `Fully defined` and `Two rules disagree` are no links.
- **Rebuilt in …** stands after the sentence and not in its place, since each change of a sketch is a rebuild too and would hide the sentence for seconds.

### Arrows

One arrow with two heads stands for each direction, a curved one for a turn (R-SKT-020). Sizes have no arrow, as they have no one direction; the hint bar names them.

- **Place.** Each arrow takes the first free place of a list that starts beside the shape: in sight, off the view cube, clear of marks, size labels and other arrows, and not over other geometry if that can be had. If marks take every place, the arrow is left out.
- **Number.** At most 12, those of the last selected shapes first. A shape gets all of its arrows or none.
- **No handles.** The layer takes no press, so a click or a drag on an arrow is for what lies under it. They have the size and colour of free geometry and no dots, unlike the handles of a point.
- **Drag.** The directions are not read again during a drag. The arrows go along with the shape, a curved one with the point it turns about, and are exact again at the release.
- All arrows are one body in one renderer layer, however many there are.

### Lock position

`lock_position` adds what is missing to hold shapes where they are: a Lock on the anchor, a distance where only one way is free, and an angle when the shape can still turn. The anchor is the centre of a centred shape, or its lowest left point.
It measures from the [origin of the sketch](sketches.md#the-origin) and keeps that point when the origin is set anew. With a projected point selected too, it measures from that. With nothing selected, it means every shape. Sizes stay free.

These rules are one undo step and one row, `Position is locked to the origin` or, for example, `Position is locked to Motor hole 1`. Each carries the ID of the first in its field `position`, and removing the row removes them all. An ID is never given out twice, so the field stays right when an edit takes some of them away.

## Words

- **Names.** Four edges in a square arrangement are the top, bottom, left and right edge, also with rounded corners. Everything else is called by its kind and order, `Line 2` or `Circle 1`.
  A projected edge is called by its part, `projected edge 2 of Motor`, and a round hole `Motor hole 1`.
  With several rectangles in a sketch, each edge also says by number which one it belongs to. The core makes the names, so list, messages and hints agree.
- **Sentences.** `english()` is a map from a key to a template such as `{A} is horizontal`. Another language needs another map and no code. The core's own message texts use the same templates.
- **Rows.** The rules of an equal set are one row with one letter, `=A`. So are the radii of corners that are rounded alike. The radius and the equal rules of a group of corners set in the Corners panel are one row of their own, `Corners A (top) equal · R = r_corner`; its bin opens the group in the panel instead of removing anything ([Corners of a shape](corners.md#in-the-window)). A dimension that only measures has its value in brackets.

## Adding a rule

`add_rule` tries the rule on the part of the sketch that hangs together with it. There are three answers:

| Answer | What happens |
|---|---|
| It holds and takes a freedom | One undo step |
| The others say it already | Refused with "… already, so this rule wasn't added". No undo step |
| It cannot hold beside the others | [The card](#when-a-rule-clashes). The sketch stays exactly as it was until a member chooses |

- **A result that is no solution.** The solver can meet a rule by shrinking a line to a point. `add_rule()` refuses that.
- **Exactly upright lines.** From a start that is equally far from both solutions the solver finds no direction. If the first try fails, the same is solved from a start that is a little off.
- **Lock** with nothing selected holds whatever can still move in the whole sketch. With points selected it holds those.
- **Order.** `fits()` puts the rule first that the geometry is nearest to: two lines that are almost parallel offer Parallel first. Lock and Construction fit always and come last.

## When a rule clashes

A rule that cannot hold waits in `SketchRules::question()`, and nothing in the document has changed. This is the only answer to a clash: there is no refusal beside it.

```mermaid
flowchart TD
  add["SketchRules::add() or change()"] --> tried{"add_rule, change_rule"}
  tried -->|"holds"| step["One undo step"]
  tried -->|"said already"| note["A note in the hint bar, for 4 s"]
  tried -->|"cannot hold"| view["hc_query: sketch_clash<br/><small>the same arguments</small>"]
  view --> card["The card<br/><small>its rules turn red, its row waits in the list</small>"]
  card -->|"Keep new"| new["The same command with remove<br/><small>one undo step</small>"]
  card -->|"Make reference"| reference["The same command with measure<br/><small>one undo step</small>"]
  card -->|"Keep old, Esc, the close button"| nothing["Nothing has changed"]
```

| In the core | What it does |
|---|---|
| `add_rule`, with `value` for a dimension | Adds it |
| `change_rule` | Gives a dimension that is there another size |
| `remove: [IDs]` in either | Takes those rules out in the same step. This is Keep new |
| `measure: true` in either | The dimension only measures. This is Make reference. Such a size follows the geometry after every change |
| The view `sketch_rule`, and `add_rule` of the command line when it refuses | Only why, and the rules that clash: no ways out are looked for, which takes the longest |
| The view `sketch_clash`, with the same arguments | `{}` when it fits; `problem` for another reason; else the sentence in pieces (`said`), `rules`, the waiting row (`added`), the first of the `ways` with what it removes and where the shapes would go, `more` if others may follow, the size that stays (`old`), and `measure` if it can be a reference |
| The view `sketch_clash_ways`, read apart (#177) | The same answer with all the `ways`, in the order of the card. The shell reads it with `hc_query_apart` and `hc_read_apart` on a thread of its own, on a copy of the model; `hc_stop` or the stop flag ends it with `HC_STOPPED` |

- **The fewest rules.** `explained()` uses QuickXplain: it halves the rules until no smaller set still clashes. If several sets clash, it names one of them. The sentence names up to three rules, then counts the rest.
- **A way out** is one line of the list that goes, so an equal set goes as one. If no single line makes room, the fewest that were found go together, and the button names each. The rule added last comes first; the others are behind `Remove another rule instead`. At most 12 are tried. Each way is solved before it is offered, so none can fail when it is chosen. For a line that does not make room alone, `room()` keeps all other lines from the oldest to the newest that hold beside the new rule and those kept before, finding by halving the first one that does not; it goes, and so on, at most four. Where that finds nothing new, the rules that still fight are taken away one at a time, the newest first, as before #177. What the search learnt of which lines hold and which fight is remembered for the whole card, but not by that last search: the solver may answer a little differently for a few more lines than for a few less, and the answers before would make it find fewer ways. Each of these tries asks `add_rule` with the rules taken out and `single` set, which solves a large part only with the quick solver. Where all of that finds no way, each line is tried once more alone with `patient` set as well (#220): a large part that the quick solver leaves is then judged as a new rule is, with `solve_patiently()`. That way out of wish 3/24, a side of a triangle made 2 mm long beside sides of 30 and 22.4 mm, leaves a triangle far from the one drawn, in a part of more than 50 shapes, and the quick solver does not reach it from there. Only a clash without any way goes there, so no other clash's ways or their order change; 3/24's card took 1,407 ms with it, 1,398 ms before.
- **Blame in a large sketch.** A large sketch is first judged by what lies near the new rule, then by the rest. Among more than a few rules, `contradicting()` names those that its [sparse equations](sketch-solver.md#which-rules-contradict) blame. That is a guess, so those rules alone are solved. If they cannot hold, QuickXplain searches only them; if they can, it searches all. When neither the blame nor `solve_patiently()` makes sure that the rule clashes, the search runs first, and its result counts only if the part of the fewest rules, shrunk to at most 100 entities, cannot hold in a thorough solve; else the whole part is solved, and a solution adds the rule after all ([Sketch solver](sketch-solver.md#which-rules-contradict)).
- **The first way at once, the others beside** (#177). `sketch_clash` stops after the first way that holds and says `more` when the list may go on. `SketchRules` then starts the search for all ways on a `LatestJob` ([State and threads](window.md#state-and-threads)): its input is the number of the question and the apart view, which holds its own copy of the model, so the window's model is never read from the other thread. The card shows "Looking for other ways…" in small grey letters where `Remove another rule instead` comes, and when the ways come it fills that menu and keeps the focus where it was; if there was only one, it says "No other rule can go instead". An answer, Esc, or any change of the sketch cancels the search: the next way tried looks at the stop flag. What `explained()` does before the first way (the whole solve and QuickXplain) does not look at it, so closing the window during the slowest clash may wait up to its 4.7 s. The ways a card ends with are the ones it had before #177, in the same order: `sketch_clash_wishes` compares them for all 440 wishes.
- **Projected edges** are fixed in this search as in every solve. A clash names the rules that tie a drawn shape to them, and no way out moves them.
- **Time.** With 200 shapes, in a release build on an Apple M-series Mac, the answer took 7 ms for a size, 50 ms for a rule without one, and 51 ms for a size that reaches through half of the sketch. `sketch_clash.quick_with_200_shapes` fails above 1 s, when more solves are needed than now, and when more than 50 entities are solved thoroughly at once.
- **Random rules in almost fully defined sketches** (#177). `tests/core/clash_wishes.h` asks 40 rules or sizes at random in each of 11 sketches of 200 shapes: seven chains of rectangles, a random fixture, plates, holes and a frame of 544 rules. The numbers come from SplitMix64, so the wishes are the same on every system. `sketch_clash_wishes` runs all 440 one after the other and prints each; in a release build on an Apple M-series Mac:

  | | Before #177 | Faster search | The card with the first way |
  |---|---|---|---|
  | Clashes | 262 | 261 | 261 |
  | Time of all clashes, to the card | 285 s | 44 s | 22 s (83 ms on average, median 20 ms) |
  | Over 0.5 s, 1 s, 3 s, to the card | 65, 47, 32 | 21, 7, 1 | 8, 2, 1 |
  | The slowest, to the card | 22.3 s, 18,037 solves | 4.7 s, 1,576 solves | 4.7 s |
  | All the ways after the clash | the same as the card | the same as the card | median 85 ms, the slowest 9.5 s |
  | Solves in all | 216,282 | 32,164 | |
  | Ways out | 1,366 | 1,541 | 1,541, the same |

  No clash offers fewer ways than before. One wish was refused before although it fits: the whole `solve()` had given up on a far start, and `solve_patiently()` finds its solution. The slowest left are the frame, whose whole `solve()` takes 3 s by itself, and clashes of 80 rules, where QuickXplain needs many halvings. The card waits for the first way only; of the 8 clashes that still take over 0.5 s, most of the time goes before any way is looked for, and the frame's whole solve cannot yet be cut short, so C8 of R-SKT-023 is met on average and not for the slowest.
- **What the tests hold to** (#191). The same wishes are judged in ctest. `clash_wishes.cards_in_time` takes the first four wishes of each sketch (27 clashes, mean 68 ms): in an optimised build the mean must stay under 0.2 s, and a card over 1 s fails unless it is on `wishes::SLOW`, the 8 clashes that took over 0.5 s at #191, each named by sketch and wish and printed with its time then and now (10/14, the frame, is printed as over the 3 s of C8). The list was taken from the run of all 440 before the test was written; the slowest card not on it took 452 ms, so the bar of 1 s leaves room for a busy moment without letting a new slow one through. A card on the list fails over 3 s unless it was over them already (10/14). The mean counts every card, the known slow ones too, as F-SKT-5 AC5 does; leaving 10/0 out would make it 41 ms instead of 68 ms here, so that a core would have to become five times slower instead of three to fail it.
- **Slower computers** (#191). The limits were measured on a recent Mac; GitHub's Mac took three times as long for the same cards (mean 217 ms, 10/0 2.4 s, 2/0 1.1 s), so the mean failed there and in the iPadOS simulator and under Node on GitHub. Each limit is therefore multiplied by `timing::slower()` (`tests/core/timing.h`): the median of 9 runs of `timing::calibration_ms()`, Gaussian elimination of a dense 200 x 200 matrix and 60,000 small allocations in a map, over the 4.0 ms it takes on that Mac, and at least 1. It is taken before the cards and after them, and the larger is used; the test prints it with the limits it used. The work uses no code of HackCAD, so a slower core still fails: made three times slower (each card asked three times), the mean of 233 ms fails 212 ms on the Mac; four times slower, on the Mac's efficiency cores (`taskpolicy -c background`, where the cards take 2.9 times as long and the calibration 2.9 to 3.9 times), the mean of 786 ms fails 719 ms. Under Node on the Mac the cards take 1.2 to 1.9 times as long, the calibration 1.2 times. The simulator prints the times without judging them, as other timed tests do (`timing::SIMULATOR`); sanitizer and unoptimised builds are not judged either. `sketch_clash_wishes` judges all 440 the same way. `clash_wishes.every_way_out_holds` chooses every way of the same clashes (139): the sketch the way shows, and the rule added again with that way's rules taken out, must hold every driving rule within 1e-6, measured by the tests' own `fixtures::miss`, which #191 taught to read an angle between two points, a height from the origin and a mirror as the solver sorts its shapes. The test sketches are drawn, not solved, and `add_rule` solves only the part that hangs on the new rule, so a rule that misses by exactly as much as before is left out. A clash that names its rules must have a way, unless it is listed in `wishes::NO_WAY`, which is printed: 3/24, a clash of 2 rules, was there until #220 found its two ways, and the list is empty. `clash_wishes.all_440` does both for all 440 wishes (261 clashes, 1,543 ways, mean 83 ms) in about 150 s; ctest skips it unless `HACKCAD_LONG_TESTS=1` is set, because every core test runs in one ctest label.
- **Place.** `placeBeside()` keeps the card off controls first, then off the shapes and marks that it talks about, as near to them as it can. If no place is free, it takes the one that covers least. At 200 % in a window of 1280 x 800 no place is free.
- **Keyboard.** The focus goes to Keep old, so Enter by mistake changes nothing. Tab stays in the card. Esc keeps the old. When the card goes, the focus goes to the view, where the tools and the selection are.
- **Pointer.** The camera stays free. A click beside the card does nothing to the drawing and does not close the card. Pointing at a way, or having the focus on Keep new, draws the shapes where they would go.
- **What ends the question.** An answer, or any other change of the sketch, such as an undo or a removal in the list.

## Ways to a rule

| Way | What it does |
|---|---|
| Space with a selection | Lists what fits, the first one ready for Enter. Pointing at one shows where the shapes would go |
| Space with nothing selected | Repeats the last tool |
| Shift and a letter | Gives the rule at once, or says what it needs |
| Constrain in the toolbar | All rules; those that do not fit are greyed and say what to select |
| Right-click on a shape | Selects it and offers the same, with Lock position. On a projected edge also Break link, and Pick a new source when it lost its own |
| Right-click on an empty place | Lock position for the whole sketch |
| The [command search](window.md) | All rules by name, while a sketch is open |

Shift+T is Tangent. Trim with Shift therefore needs T first, then Shift.

## Marks

- One mark for each rule, at its shape. An equal set has its letter at each member, a dimension its value. Marks at the same place stand beside each other.
- **The filter** (Show all, Show dimensions, Show none) is kept for the member, not in the project. **The eye** of a row is kept in the sketch, as `hidden` of the rule, and is one undo step. Neither touches the rule.
- The marks of rules that disagree are shown whatever the filter and the eye say.
- A click on a mark takes the selection away, so that the list has all rules and scrolls to this one.

### When the sketch is small on screen

Zoomed out, the marks give way instead of piling up (R-SKT-046, SCR-SKETCH-01 S9). `SketchMarks::layOut()` decides it each time it lays the marks
out, after the filter and the eye: what they leave out is neither drawn nor counted.

- **The thresholds** are in one place, `markRoom` in `src/shell/mark_room.h`, in pixels at 100 % and grown with the interface scale (`scaled()`):
  a glyph goes below 36 px (`GLYPH_GOES`) and comes back at 40 px (`GLYPH_COMES`); a dimension, with its lines and arrows, goes below 24 px
  (`SIZE_GOES`) and comes back at 28 px (`SIZE_COMES`); a glyph stands at most `REACH` = 2 glyph boxes (2 × 18 px) from its place. The developer
  may tune them there; nothing else has these numbers.
- **What is measured.** For a glyph, the shortest curve its rule ties (`shortestCurve()`): an open curve by its length on screen, a closed one
  (circle, ellipse, closed outline) by its widest extent, a named point by its own curve, a point shape by the shortest open curve that ends there.
  A rule that ties no curve never goes by length. The mark of a shape taken over from elsewhere counts by that shape. For a dimension, the span it
  measures (`measuredOnScreen()`): a distance along its direction, a radius or diameter by the diameter, an angle by its shorter line (a side
  without a line, as the level an angle is measured from, does not count), an arc by its length.
- **Between the two thresholds** a mark stays as it was: `MarkRoom` keeps the keys that are out (`g:` rule, `s:` dimension, `l:` linked shape)
  and forgets those not asked in a layout (filtered out) and all of them when another sketch opens.
- **No glyph over another** (C4): `placeSigns()` in `sketch_glyphs.cpp` places the marks that stay first, as before (they slide right past
  others without a limit), then tries each glyph that may give way right and left of its place, above and below, sliding away from it while it
  is within reach; one that finds no free place is left out. A centred mark that may give way (the letter of an equal set) is left out where it
  would cover another.
- **What always stays** (C5): marks of rules in conflict and lit ones (`toneOf()` not plain), a mark being dragged, warnings and broken links,
  the size the Dimension tool asks for, and the marks of rules on a shape that is selected or under the pointer: `SketchHelpers` gives
  `SketchMarks::setHeld()` a function that asks `SketchPicks` (`hovered()`, `items()`).
- **The count** is `hidden()`; `SketchMarks` sends `hiddenChanged(count)` after a picture in which it changed, and `SketchPart` passes it, queued,
  to `HiddenMarks`, a `ShortLabel` left of the mark filter in the hint bar: "1 mark hidden at this zoom" or "N marks hidden at this zoom", tooltip
  "Zoom in to see them, or select a shape to see its marks", its accessible name its text. Where the hint bar has no room for the words (at
  175 % in the smallest window the mark filter lost room to them) it says "N hidden" (`shownWords()`; `minimumSizeHint()` is that width) and the
  tooltip starts with the words (SCR-SKETCH-01 E14 as built, design 0.10.4). It is hidden while nothing is left out and outside a sketch.
- **The mark filter gives way next** (SCR-SKETCH-01 E6 as built, design 0.10.5): with Linux's wider letters at 200 % in the smallest window the
  count, the filter, Guided · Standard and the bodies switch did not fit even with the count short, and "Show dimensions" lost room. `MarkToggle`
  watches the hint bar (an event filter on its parent, `Resize` and `LayoutRequest`) and, from the bar's width alone, gives its three
  `ChoiceButton`s their shorter words "All", "Dimensions" and "None" (`setCompact()`) where the bar has no room for the full words beside every
  other part at its smallest, so the count has said "N hidden" first. Compact, a button's tooltip starts with its words ("Show dimensions: shows
  only the sizes. …") and its accessible name stays its words; its smallest width is always that of the words it shows.
  Nothing of the project or of the member's settings changes (C7).
- **Older tests whose shapes are small** were changed as built, since their marks now give way at the zoom they used: `viewport_rules_test`
  oneMarkPerRule draws its second equal set as circles of 10 mm (40 px at its 4 px/mm) instead of 8 mm; `viewport_dimension_test`
  aSlotWhileItIsDrawn zooms in by 1.5 before it reads the sizes (the 3/4 in width of the slot is 17 px on the whole sheet);
  `viewport_names_test` oneParameterForSeveral looks at its 3.4 mm holes at 8 px/mm (14 px across at 4 px/mm). `appearance_test` leaves the count,
  and the width of the hint beside it, out of the comparison of a window whose scale changed with one opened at that scale: whether marks
  give way goes with the camera and with the sizes before.

With the five rectangles of `viewport_marks_zoom_test` (40 rules, 186 mm long, shortest side 8 mm), measured on the Mac: at 5 px/mm all 38 glyphs
and 2 sizes are drawn; 4 and 3 px/mm leave out 6; 2 px/mm 14; 1.5 px/mm 22; 1.2 px/mm 27; 1 px/mm 29; at 150 px across (0.81 px/mm) 37 of 40,
with 2 glyphs and one size still drawn.

## Large sketches

With 200 shapes, `rows()` takes under a millisecond and the states with sentence and directions about 42 ms on an Apple M-series Mac in a release build, and Lock position of everything 0.2 to 0.6 s. A drag step of the whole window took 8.5 to 8.7 ms (median), with and without arrows. Therefore the rules are read once after a change and never while the pointer moves, and `sketch_fits` runs only
when it is asked for. `RuleList` gives 60 lines their widgets and makes more when somebody scrolls to them. Widgets of rows that stay are kept, with the focus.

A row (`RuleRow`) takes its colours again after a theme change, once and when the window has its own. It ignores the `PaletteChange` that its own
`mark()` causes: `QWidget::setBackgroundRole()` sends one even when the role stays, so a row that answered it marked itself without end and kept a
processor core busy (#303). `idle_test` watches for this.

## To add a kind of rule

1. The solver: [Adding a kind of constraint](sketch-solver.md#adding-a-kind-of-constraint). `every_type_reaches_the_solver` fails when `types()` and the solver disagree.
2. Its sentence in `words.cpp`; `a_sentence_for_each_rule` fails without one.
3. If a member can give it: what it needs in `fits.cpp`, its name in `member_rules()`, and a row in `sketch_rule_kinds.cpp`. Its sign is in `sketch_glyphs.cpp`.

## Tests

| Test | What it checks |
|---|---|
| `sketch_clash.*` in `tests/core/sketch_clash_test.cpp` | The fewest rules, the sentence, every way out, references, one undo, the time with 200 shapes; `ways_read_apart`: the ways read apart on another thread are those of the card, and a stop ends with nothing |
| `clash_wishes.*` in `tests/core/sketch_clash_wishes_test.cpp` | The first four random wishes of ten sketches, and the two slowest before #177: fits or clash, no fewer ways than before, solves, and generous limits in ms. The same card twice, without ways for a refusal, and `solve_patiently()`. About 7 s; `first_way_at_once_the_others_beside`: one way and `more` first, then the same ways read apart. `cards_in_time` and `every_way_out_holds` (#191, about 5 s and 14 s): the mean time to the card, no new card over 1 s, and every way out held, see above. `a_side_too_short_has_a_way_out` (#220, about 5 s): the two ways of 3/24, the newest rule first, held, and the first of them at once. All 440 with `all_440` when `HACKCAD_LONG_TESTS=1` is set (about 150 s), or with the program `sketch_clash_wishes`, which prints the time to the card and to all ways for each wish, compares them and chooses every way |
| `viewport_clash_test`, also at 200 % | The card in the window: the three choices, Esc, focus and Tab, its place, the note of a repeated rule and how long it stays; `theOtherWaysComeBeside`: the note while it looks, the ways that come later with the focus kept, and Keep new and Esc during the search. Needs a graphics device, no display |
| `sketch_rules.*` in `tests/core/sketch_rules_test.cpp` | Names, sentences, sets, what fits and in which order, clashes, locking, undo, the time with 200 shapes |
| `viewport_rules_test` | All of it in the window: states and contrast in each theme, the list, the marks, the filters, the keys, the menu, the picker. Needs a graphics device, no display |
| `sketch_free.*`, `sketch_lock_position.*` in `tests/core/sketch_free_test.cpp` | The sentence from free to defined, several shapes, directions as a whole, Lock position with each kind of shape, undo, the saved form, the time with 200 shapes |
| `viewport_rule_hover_test`, also at 200 % | R-SKT-050: a hovered row (TC-1) and a hovered glyph (TC-2) give the 12 px halo, the 4 px line and the 9 px dots in the hover edge colour, the rest at 35 %, the row lit and nothing chosen, and the layers as before once the pointer leaves; in each theme (TC-3) the contrast, rules in conflict at full strength, and the tied edges apart from the dimmed ones in grey, measured over a 16 px band. Needs a graphics device, no display |
| `viewport_freedom_test` | Arrows, sentence, hint and Lock position in the window: marks, sides of the view, 200 %, a drag, the cap, keys, one undo, the time. Needs a graphics device, no display |
| `viewport_marks_zoom_test`, also at 200 % | R-SKT-046: glyphs of short curves and short dimensions give way and come back later (TC-1 also at 200 % interface scale), no glyph over another or far from its place from 5 px/mm out to 150 px across, conflicts, selection and hover stay, the filter goes first, the count in the hint bar and its short form, nothing saved changes. Needs a graphics device, no display |
| `viewport_sketch_test` | Entering and leaving, also from Pan, Orbit and a tilted view; an empty sketch |
| `screens_test`, `appearance_test` | SCR-SKETCH-02, DLG-SKETCH-02 and DLG-SKETCH-03 in all their states, at every scale and in every theme |
| `idle_test` | `theRulesFollowTheAppearance`: each row marks itself once per theme, looks as in a window opened so, also at 150 %, and then rests |

## Known limits

- **A sketch that disagrees already**, for example one from a file: its rules are red and named, but a click on a red row does not open the card (SCR-SKETCH-02.S3). Removing one of them in the list makes peace.
- **The fewest rules** are the fewest of the set that was found. Another set of the same clash can be smaller.
- **Rules that follow from others** (SCR-SKETCH-02.S4) are not listed, as they are never added.
- **Dimensions** can be read, marked and removed. [The Dimension tool](dimensions.md) makes them with `SketchRules::add()`; a double-click or the menu changes them with `change()`, both with the card. An offset cannot become a reference, as nothing measures it.
- **Features of a free sketch** (R-SKT-021.C7): a free sketch has its regions and finishes without a question, but no feature can use a region yet (issue 29).
- **Renamed shapes:** shapes have no names that a member can give, so R-SKT-017.C2 is met for the automatic ones.
- The sentence of an offset names the first pair of its curves.
