---
id: SCR-SHELL-01
title: Start screen
status: active
version: pending
rev: 8
maturity: draft
area: SHELL
serves: [F-TYPE-1, F-APP-1 (E2 E3 E6 E7 E8), F-TYPE-3 (E4), F-LIB-3 (E9), F-APP-4 (E10), F-APP-2 (S5)]
satisfies: [F-TYPE-1.AC1, F-TYPE-1.AC2, F-TYPE-1.AC5, F-APP-1.AC6, F-APP-1.AC7, F-LIB-3.AC7, F-APP-2.AC5]
source: [SRC-45, SRC-15#p5, SRC-15#p38, SRC-16#p2, SRC-24#p2, SRC-25#p2, SRC-27#p2]
hash: c845e5bd5f06
pins: [definition@0.12.4]
refs: [SCR-HELP-04, SCR-LIB-03, SCR-SHELL-02]
---

E1: Heading "What are you making?" with four cards: "Woodworking", "3D print", "Electronics", "Machining" | the type profiles | each card shows a picture and one line on what it sets; exactly one can be selected
E2: "Project name" field | typed by the member | placeholder "untitled"; used as the window title and the suggested file name
E3: "Units" choice: "Millimetres" / "Inches" | the selected type's default | changes when the type changes, until the member sets it
E4: "Add tool sets" chips: "+ Motion", "+ Electronics", "+ CNC toolpaths", "+ 3D print", "+ Casting" | the type profiles | any number can be on; an active chip shows a check mark; a set the type already includes is not listed
E5: "Create" button | — | primary button; enabled once a card is selected
E6: "Recent" list | the member's last ten projects | newest first; thumbnail, name, folder and last-opened date; a folder too long for its row loses its middle ("…"), and hovering the row shows the whole path; one file is listed once, however its path is written; a click opens the project
E7: "Open…" button | — | opens the system file dialog for `.hackcad` files
E8: "Templates" row: "Box", "Enclosure", "Bracket" and the selected type's own, such as "Bookshelf" | the selected type profile | a click creates a new, unsaved project from the template with the name and units shown above; the template stays as it is
E9: "Samples" gallery | the samples of HackCAD, of the space library and the member's own | a card per published sample project; its content belongs to the library design (SCR-LIB-03)
E10: "10-minute tutorial" card | the selected type's tutorial | names the project it builds, such as "Make a phone stand", and changes with the type; "Start" starts SCR-HELP-04; the card is as wide as its picture, and a line too long for it goes on in a second line
S1: state first run: no recent projects → "Recent" shows "No projects yet · Choose what you're making to start one"
S2: state nothing chosen: no card selected → "Create" is disabled and its tooltip says "Choose what you're making first"
S3: state invalid name: the name contains \ / : * ? " < > or | → red outline and a message naming the character, such as "A name can't contain :"; "Create" is disabled
S4: state missing project: a recent file is not found → its row is grey with a warning triangle and "File not found"; its actions are "Locate…" and "Remove from list"
S5: state cannot open: the chosen file is damaged → a message above the list says "‹name› can't be opened: ‹reason›"; "Open last autosave" is offered when there is one, with its date and time in the tip; it opens as a project without a file name, and the hint bar says "Opened from the autosave of ‹date and time› · Save it under a new name"
S6: state newer file: the file was saved by a newer HackCAD → "Made with HackCAD ‹version›. You can open it; parts this version doesn't know are kept but not shown" with "Open" and "Cancel"
S7: state samples unavailable: the space library cannot be reached, or does not answer within 5 seconds → "Samples" shows HackCAD's own samples, the member's own and "Space samples are offline"; the rest of the screen works
I1: entry: app launch, or File ▸ Close project
I2: click a type card → E3 and E8 change to that type and the name field takes focus
I3: Enter in the name field, or "Create" → the project opens in SCR-SHELL-02 in the Model workspace
I4: drop a `.hackcad` file on the window → opens it, as E7 does; File ▸ Open recent lists the same projects as E6
I5: double-click a type card → creates the project with the values shown
A1: focus order is type cards, name, units, tool sets, Create, Recent, Open…, Templates, Samples, tutorial; the four cards are one radio group moved through with the arrow keys
A2: each card is announced with its name, its one line and "selected" or "not selected"
A3: only the selected card has the coloured border; the card with the keyboard focus, selected or not, has a dotted line inside its border
