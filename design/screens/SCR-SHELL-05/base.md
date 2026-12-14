---
id: SCR-SHELL-05
title: "Toolbar: tool-set switcher and pictures"
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-TYPE-3 (E1 E2 I2 I3), F-TYPE-5 (E3 E4 E5 E6 S2 S3 I4 I5)]
satisfies: [F-TYPE-3.AC2, F-TYPE-3.AC4, F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3]
over: SCR-SHELL-02
source: [SRC-16#p33, SRC-16#p8, SRC-28#p21, SRC-28#p22, SRC-15#p23, SRC-15#p33]
hash: e1f992dd67f4
pins: [definition@0.2.0]
---

E1: Tool-set switcher, such as "Model · Motion · Electronics" | the tool sets turned on | at the left of the Model toolbar, before the first tool; one segment per set; the current one is filled
E2: Tools of the current set | the selection and the type profile | only those that apply; a separator between groups
E3: Picture card | the tool's picture, name and description | before-and-after picture, name ("Fillet") and three to five words ("Round an edge"); the toolbar is about 76 px taller
E4: Compact button | the tool's icon and name | used when pictures are hidden
E5: "Show pictures" / "Hide pictures" toggle | the member's setting | at the right end of the toolbar, left of "Finish sketch" in a sketch
E6: Offer "You know these tools now. Hide the pictures to see more of your model?" with "Hide pictures" and "Keep them" | the member's tool use | a strip under the toolbar, not a dialog
S1: state no tool sets: → E1 is not shown
S2: state guided mode on and no choice made: → pictures are shown
S3: state offer due: every tool on the bar has been used 20 times and the offer was never made → E6 shows once
S4: state too many tools for the width: → the last group moves into a "More ▾" menu at the right
I1: entry: always visible in SCR-SHELL-02
I2: clicking a segment of E1 swaps the tools and the library shelves; the workspace tab does not change
I3: a change of selection changes E2; an active tool stays visible until it ends
I4: pausing for half a second on E4 shows E3 as a card beside the button, with the shortcut
I5: "Keep them" ends the offer for good; E5 still works at any time
A1: the switcher is a radio group; each tool is announced with its name, description and shortcut
A2: hit targets are at least 24 × 24 px
<!-- file: prose.md -->
The toolbar changes with the selection and the tool set, so it must always say which group is showing. The switcher sits before the first tool for that reason. Print is never a segment: it is a workspace tab, with its own plates and exports.

The same picture is used here, in command search, on hover cards and in right-click menus. The History timeline follows the same Show pictures setting.
