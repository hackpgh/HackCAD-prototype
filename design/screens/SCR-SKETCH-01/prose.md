Sketch mode is a mode of the Model workspace, not a separate window. It keeps the shell's regions and changes their contents: the toolbar holds drawing tools, the right panel holds the rules and corners, and the status bar says what is still free.

SRC-18 names R for Rectangle while SRC-16 and SRC-20 name Q; both keys work. Esc and Enter both finish a sketch, as the sources say, once no tool is active.

With nothing selected, the tool asks instead of refusing: what lies under the pointer lights up, and the hint bar says what to click. While a sketch is open the tools of the Model toolbar are unavailable and say "Finish the sketch first". Choosing another workspace finishes the sketch.

Every region is shaded, also one inside a circle or a slot, which the mockup leaves plain. The crossing's message is shown to everybody, with or without guidance, because it is a fact about the sketch and no instruction.

The tools that change a drawing mark under the pointer what a click would take and show the result before it is made. One that cannot do what is asked says why in the hint bar or below the field, and changes nothing. Trim and Fillet say how many rules they had to remove.

A projected edge carries no label beside it, which the mockup shows: the hint bar, the rule list and the conflict card name it instead, so many projected edges do not cover the drawing.

Zoomed far out, the marks of a busy sketch would pile up on each other. They give way instead (S9): a mark whose geometry is too short on screen to read beside it is left out, and no mark is drawn over another. The thresholds come back a little higher than they go, so a mark at the edge does not flicker while zooming. What still matters stays: the marks of rules that fight, and those of the shapes the member is pointing at or has selected. The hint bar counts what was left out, so nothing seems lost.

The bodies switch (E13) is for drawing without the solid model in the way. It sits in the hint bar with the other sketch display switches, the mark filter and Guided · Standard, rather than under the view cube, because it means something only while a sketch is open; the row under the cube holds the view controls that work everywhere and keeps its size budget (R-VIEW-015). It is a small picture without words, like those buttons. The model keeps following the sketch while it is hidden, so it is current when it comes back. It has no key: in a sketch plain letters start tools.

A hovered rule must be seen at a glance (S11, SRC-38). The thin highlight that was there lay blue on blue free geometry and was hardly seen; now the geometry of the rule is thick, haloed and dotted at its points, and everything else steps back to a third of its strength, so the difference is one of width and brightness as well as colour.

**A base plane without a selection (SRC-38).** The origin planes were drawn 100 mm across and a face was taken before a plane, so in a woodworking project the boards hid them, and with a body selected Sketch was greyed. Now Sketch always starts, the planes reach around the model, and the hint bar names them (E15), so a plane can be chosen even when it cannot be clicked.

**Fields that look like fields (SRC-41).** That the sizes beside the pointer take typing was not obvious to testers. The fields now have frames and labels, a short line under them says what to do until the member has used them a few times, and a polygon's number of sides can be stepped with Up and Down or small − and + buttons. A double-click on a sketch's name in the lists now renames it, so the lists open a sketch with Enter or Edit sketch instead.

**Axes and rulers (SRC-43).** While a sketch is open the axes stay in the view: the sketch's own x and y, and the red, green and blue lines of the origin where they lie in its plane. Only the grey reference planes are left out. Small labels along the bottom and left edges give the coordinate of the grid lines, in the project's units and the sketch's own axes, so a size or a place can be read without dimensioning it. A sketch has an origin point, at first the plane's own 0,0; a right-click on the origin mark, a point or an empty place sets a local one, and the labels count from it. Nothing in the sketch moves when it is set, and Reset origin brings back the plane's 0,0.

**The model is a background (SRC-44).** A click beside a shape used to select the face behind it, although nothing in a sketch works on a selected face. Now the model cannot be picked while a sketch is open, unless a tool asks for one of its edges or faces. The face the sketch lies on has a light tint (E20) in the colour that planes have everywhere, which none of the sketch's own marks use, so it reads as the paper and not as a region.

**Sketch pattern.** The tool makes a useful row at once instead of asking for every number first, as a newcomer sees what a pattern is from three copies more quickly than from an empty form. Everything else is a property of the pattern and stays changeable in the panel. The label "× n" stands beside the last copy, so the count can be read without selecting anything.
