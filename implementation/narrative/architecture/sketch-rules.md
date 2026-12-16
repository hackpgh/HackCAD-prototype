---
title: Rules of a sketch
---

# Rules of a sketch

How a sketch says what is still free, how its rules are read out in words and marked in the view, and how a member adds and removes them. It realizes part of A-SOLV-1,
A-DOC-1 and A-UI-1, implements R-SKT-015 to R-SKT-019 (R-SKT-015 together with [Sketches on planes and faces](sketches.md)), and builds SCR-SKETCH-02, DLG-SKETCH-02 and E5, E6 of SCR-SKETCH-01.
The rules that a shape gets while it is drawn are on [Drawing in a sketch](sketch-drawing.md#rules-that-are-added-by-themselves).

## Everything goes through SketchRules

```mermaid
flowchart TD
  core["hc_query: sketch_rules<br/><small>names, sentences, states</small>"] -->|"once after each change"| rules["SketchRules<br/><small>the rows, the lit one, the chosen one</small>"]
  rules --> canvas["SketchCanvas<br/><small>colour, dashes, handles</small>"]
  rules <--> marks["SketchMarks<br/><small>signs in the view</small>"]
  rules <--> list["RuleList<br/><small>SCR-SKETCH-02</small>"]
  picks["SketchPicks<br/><small>what is selected</small>"] --> constrain["SketchConstrain<br/><small>Space, right-click, menu, keys</small>"]
  constrain -->|"sketch_fits, on demand"| picker["RulePicker<br/><small>DLG-SKETCH-02</small>"]
  constrain --> rules
  rules -->|"add_rule, remove_rules, hide_rules"| document["Document"]
```

The marks and the list do not know each other. Both light and choose a row in `SketchRules`, and both are told when it is another one. So what is pointed at in one is lit in the other.

| File | What it does |
|---|---|
| `src/core/sketch/words.h` | `Names` of the shapes, `rows()` of the list, and the sentence of every rule, from a table of templates |
| `src/core/sketch/fits.h` | `fits()`: the rules for a selection, the likeliest first. `add_rule()`, `remove_rules()` |
| `src/core/sketch/part.h` | `hanging_on()`: the part of a sketch that a change concerns |
| `src/shell/sketch_rules.h` | `SketchRules`: the rules of the open sketch in the shell |
| `src/shell/sketch_marks.h` | `SketchMarks`: their marks in the 3D view |
| `src/shell/rule_list.h` | `RuleList`: the list in the Properties panel |
| `src/shell/sketch_constrain.h`, `rule_picker.h` | The ways to a new rule, and the list that Space opens |
| `src/shell/sketch_rule_kinds.h` | The table of rules for menu, picker, keys and hints |
| `src/shell/mark_toggle.h` | Show all, Show dimensions, Show none |

## What a shape looks like

Colour never says it alone (R-SKT-016).

| State | Colour | What else differs |
|---|---|---|
| Can still move | Blue | Its handles are rings |
| Fully defined | The colour of text | Its handles are filled |
| Rules disagree | Red | A triangle stands beside the mark of each of these rules, and the hint bar names them |
| Projected | Blue | Long dashes. Nothing makes such geometry yet |
| Construction | As its state | Thin, with short dashes |

The states come from `analyse()`, as in the view `sketch_state`. During a drag, which changes no rule, they are not read again.

## Words

- **Names.** Four edges in a square arrangement are the top, bottom, left and right edge, also with rounded corners. Everything else is called by its kind and order, `Line 2` or `Circle 1`.
  With several rectangles in a sketch, each edge also says by number which one it belongs to. The core makes the names, so list, messages and hints agree.
- **Sentences.** `english()` is a map from a key to a template such as `{A} is horizontal`. Another language needs another map and no code. The core's own message texts use the same templates.
- **Rows.** The rules of an equal set are one row with one letter, `=A`. So are the radii of corners that are rounded alike. A dimension that only measures has its value in brackets.

## Adding a rule

`add_rule` tries the rule on the part of the sketch that hangs together with it. There are three answers:

| Answer | What happens |
|---|---|
| It holds and takes a freedom | One undo step |
| The others say it already | Refused with "… already, so this rule wasn't added". No undo step |
| It cannot hold beside the others | Refused. The sketch stays exactly as it was; the rules that it would fight turn red until the next change, selection or Esc, and the hint bar names them |

- **Which rules fight** is found by trying: those that cannot hold beside the new one even alone, else those of which each one gone makes room. At most a fixed number of the nearest is tried.
- **A result that is no solution.** The solver can meet a rule by shrinking a line to a point. `add_rule()` refuses that.
- **Exactly upright lines.** From a start that is equally far from both solutions the solver finds no direction. If the first try fails, the same is solved from a start that is a little off.
- **Lock** with nothing selected holds whatever can still move in the whole sketch. With points selected it holds those.
- **Order.** `fits()` puts the rule first that the geometry is nearest to: two lines that are almost parallel offer Parallel first. Lock and Construction fit always and come last.

The conflict card with its choices (R-SKT-023, R-SKT-024) will take the place of the refusal. `sketch_rule` already gives the rules that fight, as `rules`.

## Ways to a rule

| Way | What it does |
|---|---|
| Space with a selection | Lists what fits, the first one ready for Enter. Pointing at one shows where the shapes would go |
| Space with nothing selected | Repeats the last tool |
| Shift and a letter | Gives the rule at once, or says what it needs |
| Constrain in the toolbar | All rules; those that do not fit are greyed and say what to select |
| Right-click on a shape | Selects it and offers the same |
| The [command search](window.md) | All rules by name, while a sketch is open |

Shift+T is Tangent. Trim with Shift therefore needs T first, then Shift.

## Marks

- One mark for each rule, at its shape. An equal set has its letter at each member, a dimension its value. Marks at the same place stand beside each other.
- **The filter** (Show all, Show dimensions, Show none) is kept for the member, not in the project. **The eye** of a row is kept in the sketch, as `hidden` of the rule, and is one undo step. Neither touches the rule.
- The marks of rules that disagree are shown whatever the filter and the eye say.
- A click on a mark takes the selection away, so that the list has all rules and scrolls to this one.

## Large sketches

With 200 shapes, `rows()` takes under a millisecond and the states about 60 ms on an Apple M-series Mac in a release build. Therefore the rules are read once after a change and never while the pointer moves, and `sketch_fits` runs only
when it is asked for. `RuleList` gives 60 lines their widgets and makes more when somebody scrolls to them. Widgets of rows that stay are kept, with the focus.

## To add a kind of rule

1. The solver: [Adding a kind of constraint](sketch-solver.md#adding-a-kind-of-constraint). `every_type_reaches_the_solver` fails when `types()` and the solver disagree.
2. Its sentence in `words.cpp`; `a_sentence_for_each_rule` fails without one.
3. If a member can give it: what it needs in `fits.cpp`, its name in `member_rules()`, and a row in `sketch_rule_kinds.cpp`. Its sign is in `sketch_glyphs.cpp`.

## Tests

| Test | What it checks |
|---|---|
| `sketch_rules.*` in `tests/core/sketch_rules_test.cpp` | Names, sentences, sets, what fits and in which order, clashes, locking, undo, the time with 200 shapes |
| `viewport_rules_test` | All of it in the window: states and contrast in each theme, the list, the marks, the filters, the keys, the menu, the picker. Needs a graphics device, no display |
| `viewport_sketch_test` | Entering and leaving, also from Pan, Orbit and a tilted view; an empty sketch |
| `screens_test`, `appearance_test` | SCR-SKETCH-02 and DLG-SKETCH-02 in all their states, at every scale and in every theme |

## Known limits

- **No card for a clash** (DLG-SKETCH-03): the new rule is refused, so the choice between the old and the new one is the member's to make by removing one.
- **Rules that follow from others** (SCR-SKETCH-02.S4) are not listed, as they are never added.
- **Dimensions** can be read, marked and removed, not made or changed. Rows of reference dimensions work, and no tool makes one yet (issue 24).
- **The count of what is free**, the arrows and Lock position come with issue 18.
- **Renamed shapes:** shapes have no names that a member can give, so R-SKT-017.C2 is met for the automatic ones.
- The sentence of an offset names the first pair of its curves.
