Turns a model into paper. It places projected, section and detail views of a part on a sheet, works out hidden lines through the kernel, lays out dimensions by drafting rules, and fills the title block, hole tables and thread callouts from the model (SRC-15#p11, SRC-15#p18).

The result is a flat list of lines, arcs, text and fills in millimetres, which the viewport draws and the exporters write; the two can therefore never differ. The same dimension layout (extension lines, stacked tiers, equal features dimensioned once) is used for sketches in the viewport and for sheets (SRC-15#p41). Sheets and exports always use the Standard style, whatever the user has chosen on screen.

Sheets hold no copies of geometry. When the model changes, views are recomputed; hidden-line results are cached per view (SRC-15#p52). The 0.01 mm limit on paper is assumed.
