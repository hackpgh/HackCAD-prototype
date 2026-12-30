---
title: Variants and batch export
---

# Variants and batch export

How one project holds several sizes of the same model and writes a file for each, as the code on `main` is built (#54). It
keeps the table as M-PRM-2 and implements R-PRM-014 (the table of variants), R-PRM-015 (seeing one variant, or all of them) and R-PRM-016 (a file for each variant,
named from its values) on the screens SCR-PARAM-03 (the Variants tab of the Parameters panel) and DLG-PARAM-04 (Batch export).

A variant is a row of values for some of the project's parameters, such as the sizes of a Gridfinity bin: Screws 1 × 1 × 3, Bits
2 × 1 × 3, and so on. The project's own parameters keep their values; a variant is worked out on a copy of the model.

## From a row to a file

```mermaid
flowchart TD
  page["VariantsPage<br/><small>the Variants tab of ParametersPanel</small>"] -->|"vary_parameter · add_variant · change_variant<br/>delete_variant · move_variant"| doc["core::Document<br/><small>Model::variants</small>"]
  page -->|"a click on a row: use_variant"| doc
  doc --> table["the view variants<br/><small>columns, rows, the present row, problems</small>"]
  table --> page
  doc --> shapes["the view variant_shapes, read apart<br/><small>every variant built on a copy, through the shared cache</small>"]
  shapes --> pictures["VariantPictures<br/><small>a 160 × 110 picture per row</small>"]
  shapes --> show["VariantsShow<br/><small>Show all: side by side in the 3D view</small>"]
  doc --> files["the view batch_files<br/><small>the name of each file, or why there is none</small>"]
  files --> dialog["BatchExportDialog"]
  dialog -->|"hc_take_export with a variant"| job["runBatch on a thread<br/><small>build, then write beside the file and rename</small>"]
```

## In the document

| Field | Meaning | In the file |
|---|---|---|
| `Model::variants` | The varied parameters, by ID, in the order of their columns, and the rows | `"variant_table"` in `hc_schema.json`, left out when empty |
| a row | An ID such as `variant-1`, a name unique in the project in any capitals, a quantity of 0 or more, the formula of each varied parameter | `{"id", "name", "quantity", "values": {"parameter-3": "2"}}` |

`params/variants.cpp` reads and stores the table (`table_of`, `store`). A column whose parameter was deleted is left out, with its
values. `candidates` lists what can be a column: the parameters of the project and of its parts, never a printer's or a stock's
values (R-PRM-014 C2). `variant_model` gives the model with a row's values in place of the varied parameters, all worked out again
(C5); `variant_problem` says why a value cannot be used: another kind than its parameter, or a loop (C7).

## The commands

`params/variant_commands.cpp` holds the six commands. Each is one step of undo.

| Command | What it does |
|---|---|
| `vary_parameter` | Ticks or unticks a column; a new column takes the parameter's present value in every row; unticking removes its values (R-PRM-014 C3, C6) |
| `add_variant` | A new row with the values of the chosen one, named Variant 1, Variant 2 … until renamed |
| `change_variant` | A name, a quantity or a value; a second row of the same name, a quantity below 0 and a value that does not fit are refused (C1, C7) |
| `delete_variant`, `move_variant` | Delete removes the chosen row while no value is being typed; a row is dragged by its number at the left |
| `use_variant` | Sets the varied parameters to a row's values (R-PRM-015 C1); the model goes to the new sizes at once, without animation |

The view `variants` names the row whose values the model has at present (`current_row`, R-PRM-015 C3), which the table highlights.

## The tab

The tick boxes of Columns to vary (SCR-PARAM-03 E1) are one line that scrolls sideways when they do not all fit, so a narrow
panel or a large scale never squeezes them; the table below takes what height is left and scrolls, and never less than its headings and one whole row: where the panel is lower than that
(the smallest window at 200 %), the page scrolls as a whole (#330). While the Variants tab is
open the panel is wider, and keeps clear of the view cube and the view buttons at the right of the view (SCR-SHELL-06), which
take clicks although the corner around them does not.

## Pictures and Show all

The view `variant_shapes` is read apart from the window, as the background rebuild is, once the model's own rebuild has ended
(R-PRM-015 C5). It builds every variant through the shared cache, so a variant whose values and features did not change is not
built again (TC-5), and gives the shapes of the parts the varied parameters reach. A variant that does not build carries the first
reason, also when no body of it has a shape at all, and the row turns red with it (C7, SCR-PARAM-03 S4).

`VariantPictures` draws a picture of each variant, one at a time, in the fixed view of the history pictures, at 160 × 110 (C4), which a row shows at that size (it showed half of it until #330);
a row shows a placeholder until its picture is there (S3), and a picture is drawn again only when its shapes changed. It works
only while the Variants tab is open.

`VariantsShow` is a layer of the 3D view (rank `Variants`). Show all puts the variants in place of the model, in the order of the
table, along the X axis a tenth of the widest one apart, each with its name under it (C6); one that fails is drawn in red as far
as its last good steps (C8). The model can be changed meanwhile; the variants follow once they are built again. Leaving the tab
or switching Show all off brings the view back.

## Batch export

The dialog is opened from File ▸ Batch export…, the search ("Batch export", also found as Variants, Design table or Sizes), or the
Export ▸ Batch link on the Variants tab. The view `batch_files` resolves the name pattern for each variant while it is typed
(`resolve_name`): `{variant}` is the row's name and `{name}` the parameter's value without its unit, in project units, rounded to
two decimals without trailing zeros, yes or no for a yes/no value; the characters a file name cannot have become `-`
(R-PRM-016 C2 to C4). An unknown name, an empty result or two equal names disable Export with the reason (C6). A part that is not
varied, such as a baseplate, can be included once with a name of its own (C7).

On Export the dialog asks before files are replaced (C9), then takes an export of each variant through `hc_take_export` with
`"variant"`: the core builds that variant on a copy, and the project is left as it was (C10). `runBatch` (`shell/batch_export.cpp`)
builds and writes each file in turn on a thread of its own, so the window stays free. Each file is written beside its place and
renamed when complete, so none is left half-written. A variant that does not build is left out and named in the result (C8);
Cancel stops the batch; the files written so far stay and are listed (DLG-PARAM-04 I2). While the model is still being rebuilt,
the dialog waits for it first.

## Tests

| Test | What it checks |
|---|---|
| `tests/core/variants_test.cpp` | The four bins of SRC-25 saved, reopened and evaluated; names and quantities; columns and rows; using a row; only what changed is built again; values in names (R-PRM-014 TC-1, TC-3, R-PRM-015 TC-5, R-PRM-016 TC-2) |
| `tests/shell/variants_page_test.cpp` | Columns and cells, unticking, clicking a row, pictures, Show all, a row that fails, a row in sight on the smallest window at 200 % (R-PRM-014 TC-2, TC-4, R-PRM-015 TC-1 to TC-4; #330) |
| `tests/shell/batch_export_test.cpp` | The five files of SRC-25 step 14, names that cannot work, a variant that fails and files that exist (R-PRM-016 TC-1, TC-3, TC-4) |
| `tests/shell/screens/param_variants.cpp`, `dlg_batch_export.cpp` | The two screens and their states against their designs |

## Not built yet

- Reading a table from a CSV file.
- Packing the variants with their quantities on the Print tab (R-PRT-008 C9).
- A formula of a variant is not rewritten when a parameter it names is renamed.
- The arrow beside Export in DLG-EXPORT-01 that would list Batch…; batch export is in the File menu instead.
- A variant that builds no shape at all is missing from Show all; its row says why.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | The entity that the table is kept as (audit, #402) |
