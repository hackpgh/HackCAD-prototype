# Auto-placement spike (R-ELEC-019)

An experiment, not a part of HackCAD: nothing here is linked into the app. It places the parts of two stored boards in three ways, lets
Route assist connect them, counts, and holds the numbers to the targets of the requirement. The result and what follows from it are in
the implementation site, page "Auto placement: the experiment".

    cmake --build build/mac-arm64 --target auto_place_spike auto_place_tests
    build/mac-arm64/tests/auto_place_spike full OUT        # the two boards: runs.csv, summary.md and the pictures
    build/mac-arm64/tests/auto_place_spike check OUT       # other boards, which played no part in choosing the weights
    build/mac-arm64/tests/auto_place_spike edges OUT 5     # the same and the two boards, with another pull to the edge and the middle
    build/mac-arm64/tests/auto_place_spike weights OUT 0 4 # the first of four shares of the search for the weights, on practice boards

`results/` keeps what the note rests on: `runs.csv` of the two boards, `check.csv`, `edges-5.csv` and the table `weights.md`. A new run on
the same Mac gives the same files apart from the seconds.

`auto_place_tests` is in ctest: it tries the counting on boards with known answers.

| File | What is in it |
|---|---|
| `bench.*` | A board as the experiment sees it: parts, where they are, which are fixed |
| `boards.*` | The two stored boards, and the practice and check boards, which are made from a number |
| `measure.*` | Airwires, crossings, overlaps, moved parts |
| `place.*` | The methods and their weights |
| `connect.*` | Route assist net by net, then jumpers |
| `walk.*` | Follows the finished copper and compares it with the netlist, without the code that made it |
| `report.*` | The table, the targets and the verdicts |
| `picture.*` | A board as SVG |
