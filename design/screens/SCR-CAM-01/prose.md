The place where a job is built. The setup list stands in the properties panel, so that the model and its parts stay in reach on the left. It is the story of the job from first cut to last. Clicking the blank picks nothing: the part inside it can be selected as in the Model tab.

**As built (#91).** The tools of the job stand in one line below the setups (E10), so that a member can lay out the bits before starting. Since #96 the overview says when the posted files no longer match the job.

**As built (#92).** A new job already lists what the model asks to be cut, in a safe order; each cut waits for its bit. The list is narrow: the whole line of a cut, with its bit and state, is on hover and in the line below when the cut is selected. The mark for "out of date" (S4) comes with the simulation (#95).

**As built (#93).** Every cut from the top has a toolpath and a tool of its own, now also spot drilling, tapping and countersinking. There is no tool for peck drilling, because Drill lifts a deep hole's chips out by itself. Relief makes a body (DLG-CAM-05) and needs no job; it has no toolpath yet, and a job names it as uncut (#98).

**As built (#425).** A setup counts on what the setups before leave of the blank. That is an assumption, because the program does not know what was really cut. So the setup says what has to be cut first and how thick the blank is then (S8).

**As built (#427).** All cuts of the setups before count together, not only one over the whole face. Sometimes the program cannot tell how thick the blank is, for example when only a strip at one edge stands higher. Then the line says so, and asks to measure instead of naming a number that may be wrong (S8).

**As built (#94).** Pin holes have a toolpath now: they go through the blank and 6 mm into the board under it. They are the first cut of the first setup and appear with the first setup that turns the blank. Setup sheet opens a preview of the pages (SCR-CAM-04).
