# Accepted pictures of the tutorial steps

One folder per system (`macos`, `linux`, `windows`), and in it for each step `<step>.png`, the accepted picture of the
window, and `<step>.json`, how it was taken: Qt version, what drew the 3D view, and the font. A step is compared only
with the picture of its own system taken the same way; otherwise it is reported as not comparable.

These files are written only by the accept command, from the output folder of a run (`build/<preset>/acceptance`, or the
`acceptance-<preset>` download of a CI run), after a person has looked at the pictures:

```sh
python3 tools/baselines.py accept S7.01 --os linux --from <folder>
```

The command refuses a step whose checks failed, and a picture taken on another system.
