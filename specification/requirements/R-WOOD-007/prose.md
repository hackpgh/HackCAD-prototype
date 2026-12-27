**Requirement.** When a joint makes a part longer, the part is highlighted and the panel says, for example, "8 joints · 4 parts got longer". The part's row in the cut list shows the full length to cut, and a note that says why: "+1 in tenon, 2 ends" for an apron with a tenon at each end, or "+1/4 in dado".

**Rationale.** Members did not notice that tenons had changed their cut list (UF-49, SRC-26#p20). The sources write only "+1 in tenon"; the words "2 ends" are added because an apron with two tenons grows by 2 in.

**As built (#76).** The note and the full length come from the core: the view `joints` gives them for every part that got longer, and `stock_cuts` gives the note beside the finished size. The cut list itself (R-WOOD-016) does not exist yet and will show both; until then the note is written on the part in the view. Where the panel at the side is folded away, the line "8 joints · 4 parts got longer" stands at the bottom of the view.

**Verification.** GoogleTest for the notes, Qt Test for the highlight.
