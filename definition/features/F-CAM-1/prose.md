**Problem.** Members name CNC software as one of their most common complaints (SRC-15#p53). "Zero" and "stock margin" are new ideas to woodworkers, and the flip axis and pins are easy to get wrong at the machine (SRC-20#p26).

**Change.** A job is described in a few plain choices. HackCAD sizes the blank, checks that it fits the machine, shows zero on the stock, and places the pins so a flipped blank goes back in exactly the same place. The same sides can be exported for other CAM programs.

**What it covers.**

- A job names a machine, a stock blank, a work zero and one or more setups, each holding an ordered list of operations (CM-1, Must).
- The stock is the part plus a margin, an item from the stock library, or another body of the part such as the as-cast body (Must; SRC-22#p14, step 12).
- Zero and stock margin each have a one-line explanation, and zero is shown as a marker on the stock (UF-26, Must).
- A flipped setup turns the blank about the X or Y axis and locates it on registration pins placed on that axis (CM-1, MX-3, Must).
- The flip is shown as a short animation, the pin holes are checked against each other, and the flip direction is printed on the setup sheet (UF-27, Must).
- Each side can be exported as DXF or SVG with one layer per cutting depth, for use in other CAM software (MX-3, Must).

**Done when.**

- With the 20 x 14 in table top and a 1/2 in margin, the job's blank is 21 x 15 in, it is reported to fit the Shapeoko 3 XL, and one setup is created with an operation for every machining feature on the model (SRC-20#p18, step 16) (UC-1).
- The zero marker is visible on the top front-left corner of the stock, and the explanation of Zero and of Stock margin can be read without leaving the job (SRC-20#p18, step 16) (UC-1).
- A blank larger than the machine's travel is refused with both sizes stated (UC-1).
- Adding a setup flipped on X drills two registration pin holes first in setup A, puts the recess pocket and then the outline with tabs in setup B, and reports that the pin holes line up (SRC-20#p22, step 20) (UC-2).
- A pin hole that would not return to the same place after the flip is reported with the size of the error, and the job cannot be posted until it is corrected (UC-2).
- Exporting a side gives one closed-contour file per side with the cutting depth in each layer's name (UC-3).

**Note.** The work zero is where the member touches off the bit on the real blank. HackCAD cannot see where the blank sits on the machine, so it checks sizes, not position.
