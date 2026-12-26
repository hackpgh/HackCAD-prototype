**Problem.** With an STL, colours and plate layouts have to be set again by hand in the slicer every time the part changes.

**Change.** A 3MF file carries everything together: the bodies, the colour and filament slot of each body or face, and the position of each body on its plate. Bambu Studio gets one file with every plate, PrusaSlicer one file for each plate. It works with PrusaSlicer and Bambu Studio, the slicers members already use. Exporting can open the file in the chosen slicer straight away. If that slicer is not found, the file is still saved and the member is told where.

**Done when.** The flying toaster opens in Bambu Studio with two plates and four slots assigned; the handheld opens in either slicer with bodies, layout and colours in place; and an embossed word keeps its own colour without being a separate part.
