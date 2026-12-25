**Requirement.** "Add view" on the toolbar of Drawing lists the six sides and the isometric view. The outline follows the pointer and lines itself up with the view it belongs beside: in third angle a left view goes to the left of the front view, in first angle to its right. Alt places it anywhere. The new view has the sheet's scale, follows the part like the others, takes dimensions, and one undo removes it. A view that was deleted comes back this way.

**Rationale.** A new sheet starts with four views. A part with something on its back or underside needs more, and until now a deleted view could only be brought back with undo (SRC-45).

**Verification.** GoogleTest for lines and places; Qt Test for the menu and the click.
