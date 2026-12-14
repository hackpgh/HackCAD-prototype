Shows and checks a whole job before any G-code leaves the app. The stock is a height field; each move lowers it by the shape of the tool. Playing the job back shows material coming off at 60 frames per second on the space's PCs (SRC-15#p43, SRC-15#p56).

The checks are what make posting safe: cutting into the model, material left behind, a rapid move through stock, a tool that is too short, a move outside the machine's travel. They are computed in the core from the moves and the height field, so the same job gives the same warnings on every computer and in CI, where there may be no graphics card. The graphics card is used only for playback (assumed split: the sources ask for a GPU height field and do not say where the checks run).

The warnings are the gate: the G-code post refuses a job while any of them is an error.
