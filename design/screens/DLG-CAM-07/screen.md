---
id: DLG-CAM-07
title: Import copper layers
status: active
version: pending
rev: 4
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-8]
satisfies: [F-CAM-8.AC1, F-CAM-8.AC5]
hash: 60a8942e7390
pins: [definition@0.12.4]
---

E1: Files of the board | files | A row each for "Top copper", "Bottom copper", "Holes" and "Board outline" with "Choose a file…" or the file's name and a cross that leaves the layer out; "The bottom is drawn as seen from below" once a bottom is chosen; "Lines of the top" and "Lines of the bottom" below the copper when its file has nothing but closed lines, with "Traces" and "Edges of copper"; "Size of the holes" below the holes when they are drawn as rings with a line that changes their size, with "Inside the line", "Middle of the line" and "Outside the line"; "Unit of the files" when a file does not name one; "Thickness" (1.6 mm), "Copper" (0.035 mm) and "Machine"
E2: What the files hold | files | The size of the board, how many pieces of copper each side has and the holes counted by size, before anything is made
E3: Findings | files | What is wrong, by layer and place, such as an outline that is not closed, or holes drawn as wide rings, whose size has to be chosen, or copper of closed thin lines, which can be traces or edges; what is only worth knowing stands below it
E4: Make the job | - | Puts the board into the project and plans the isolation, the holes and the outline in their order; off while E3 names something wrong or files are missing
E5: Picture | files | One side of the copper as lines, with the outline and the holes, and below it "Top copper, seen from above" or "Bottom copper, seen from above through the board"; the bottom as soon as one is chosen, because that is the side that can be the wrong way round
E6: Dust | fixed text | "Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off."
S1: state no files: → "Choose the board outline, and the copper of one side or of both."
I1: entry: Import copper layers in the CAM toolbar; Escape cancels
A1: The findings are read out when they change
