---
id: SCR-SHELL-05
title: "Toolbar: tool-set switcher and pictures"
status: active
version: pending
rev: 16
maturity: draft
area: SHELL
serves: [F-TYPE-1 (E2 S4), F-TYPE-3 (E1 E2 E7 S4 S5 I2 I3 I6 I7 A3), F-TYPE-5 (E3 E4 E5 E6 S2 S3 I4 I5), F-APP-5 (A4)]
satisfies: [F-TYPE-1.AC6, F-TYPE-3.AC2, F-TYPE-3.AC4, F-TYPE-3.AC6, F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3, F-APP-5.AC7]
over: SCR-SHELL-02
source: [SRC-16#p33, SRC-16#p8, SRC-28#p21, SRC-28#p22, SRC-15#p23, SRC-15#p33, SRC-34, SRC-38]
hash: e61e248d742f
pins: [definition@0.12.3]
refs: [SCR-SHELL-02, UXR-SHELL-004]
---

E1: Tool-set switcher, such as "Model · Motion · Electronics" | the tool sets turned on | at the left of the Model toolbar, before the first tool; one segment per set; the current one is filled
E2: Tools of the current set | the selection, the common tools and the type profile | only those that apply; in the Model set first the common tools, Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine, Measure, then the type's own, such as Cut from stock, Joinery, Turning profile, Engrave, Inlay, Arrange, Test fit and Text in Woodworking (Text also in 3D print), then those the app adds, such as Parameters, each once and without a separator; with Show all tools on, each group under its header (E7)
E3: Picture card | the tool's picture, name and description | a 56 × 40 px picture, the name ("Fillet") and three to five words ("Round an edge") in two lines at most; the toolbar is 65 px taller (34 to 99 px at 100 %; 70 px, 34 to 104 px, in the macOS window); a tool that cannot be used keeps its picture and has a grey name
E4: Compact button | the tool's name | used when pictures are hidden, and always on the sketch toolbar
E5: "Show tool pictures" / "Hide tool pictures" toggle | the member's setting | a small flat button at the right end of the Model toolbar; hidden in a window lower than 640 px at 100 %, where the toolbar shows compact buttons without changing the setting; where the row has no room for every tool beside its words, a 24 px wide picture of a card whose words lead its tooltip and name it for screen readers
E6: Offer "You know these tools now. Hide the pictures to see more of your model?" with "Hide pictures" and "Keep them" | the member's tool use | a strip under the toolbar, not a dialog
E7: Group header, such as "▾ Electronics" | a group of the toolbar while "Show all tools" is on (SCR-SHELL-02.I4) | before the group's first tool, where the grey group title was; "▾ ‹group›" while the group is open, "▸ ‹group› · ‹n›" with the number of its tools while it is shrunk; the same text size as the tool names; the tooltip has the whole name, the number and what a click does
S1: state no tool sets: → E1 is not shown
S2: state guided mode on and no choice made: → pictures are shown
S3: state offer due: every tool on the bar has been used 20 times and the offer was never made → E6 shows once
S4: state too many tools for the width: → the tools of open groups that do not fit move into a "More ▾" menu at the right, last group first, and in the Model set the type's own tools before any common tool, in a submenu per group; the names of shrunk groups get shorter first, with "…" and the number kept; no header and no active tool ever moves into it
S5: state group shrunk: → only its E7 shows, with the count; its tools are neither on the bar nor in "More ▾", except an active tool, which shows right after the header until it ends
I1: entry: always visible in SCR-SHELL-02
I2: clicking a segment of E1 swaps the tools and the library shelves; the workspace tab does not change
I3: a change of selection changes E2; an active tool stays visible until it ends
I4: pausing for half a second on E4 shows E3 as a larger card (112 × 80 px picture) under the button, or above it where there is no room, with the shortcut and why the tool cannot be used; it replaces the tooltip and goes when the pointer leaves or presses
I5: "Keep them" ends the offer for good; E5 still works at any time
I8: with "Show all tools" on, the first group, All crafts, begins with the common tools in the order of E2
I6: clicking E7 shrinks or opens its group; a group opened so shows its tools on the bar, the open groups before it shrinking too, the nearest first, while one of its tools would be under "More ▾"; the choice is saved for the member at once and holds in every project they open, and when "Show all tools" is next turned on
I7: Option (Alt) + click on E7 opens that group and shrinks every other; doing it again on the same header opens them all; Option (Alt) + Enter does the same
I9: a tool of Model that starts in another workspace, such as when a step of the History bar is opened on the CAM tab, shows the Model workspace first; Measure works in the workspace where it is started
A1: the switcher is a radio group; each tool is announced with its name, description and shortcut
A2: hit targets are at least 24 × 24 px
A3: E7 is a button announced with the group, its state and its number of tools, such as "Electronics tools, shrunk, 8 tools"; Space or Enter toggles it
A4: tool names on E2, E4 and E7 and the names and descriptions on E3 follow the text sizes of UXR-SHELL-004.C1; the name of a tool that cannot be used with the selection follows UXR-SHELL-004.C7
