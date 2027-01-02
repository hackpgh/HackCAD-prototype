**Requirement.** A board can be traced from a phone photo taken from straight above with a ruler beside it. The member draws a line on the ruler and types its length, which sets the scale. Then the outline, holes and ports are traced over the photo. Edges that are nearly level or upright are straightened.

At the end the member types the board's true length. Everything is scaled to it: a board traced as 98.6 mm and typed as 100 mm becomes exactly 100 mm, with holes and ports in proportion. If ruler and typed length differ by more than 3%, the photo was probably tilted; a warning says so, and the typed length is used.

The result is a normal reference board whose numbers can still be changed. The photo is not kept in the project unless the member wants it. A kept photo is a new, smaller picture: the place where it was taken, the date and the camera, which phones write into every photo, are left out, and so are the name and the path of the file. What can be seen on the photo stays on it.

Photos come from phones and from strangers, so a file that is broken, far too large or no photo at all is refused with a sentence, while the window stays usable. HEIC photos of phones are opened on a Mac, which reads them by itself; elsewhere the member saves them as JPEG.

**What is not done.** HackCAD does not find outlines or holes by itself. A board has four corners; other shapes are traced as the rectangle around them. A tilted photo is not straightened, only noticed. The heights of ports cannot be seen from above and are typed.

**Rationale.** Not everyone has callipers at hand, and a photo is good enough for a first case when one true length corrects it (UF-07). The 2° and 3% limits are assumed, and so are the limits for files.

**Verification.** Core tests scale a traced board. Shell tests trace pictures that they draw themselves, and open broken, cut off, wrongly named and far too large files. No board was traced from a real photo.
