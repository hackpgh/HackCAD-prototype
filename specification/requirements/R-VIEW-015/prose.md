**Requirement.** Four small pictures stand in one row directly under the view cube or the axis widget: the other widget, a hand, turning arrows, and a floor grid whose lines run together or stay parallel (SRC-36). They have no words and no frame until a member points at them, reaches them with Tab or turns one on. A tooltip says what each does and names the key or gesture that does the same. It stands just under the row, so that the other pictures stay in sight, and goes when what it says is no longer true.

**Rationale.** The first build had buttons with words in three rows. The developer found them overly large and distracting (SRC-35). The view belongs to the model; the words are only needed until a member knows the pictures.

C9 is there because buttons without a background may have the model behind them: a thin outline in the background's colour around the picture is one way to meet it. The display mode button of R-VIEW-007 joins the row when it is built.

C11 is the size of the row as built: four buttons of 24 px with 2 px between them are 102 × 24 px at 100 %. Below 1440 px the side panels become rails, so the 3D view of a 1280 × 800 window is about 1200 px wide and the row takes about 8.5 % of it; its height is a little over 3 % of the view.

**Verification.** Qt Test reads positions, sizes, names and tooltips, and the contrast from a rendered picture.
