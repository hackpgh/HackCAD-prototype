#!/usr/bin/env python3
"""Compares docs/dependencies.md with vcpkg.json and refuses libraries HackCAD may not use (R-APP-903).

Every library in the manifest needs an entry with all fields filled in, an allowed licence, and, when it is
LGPL, a triplet that builds shared libraries in every desktop preset. Every GitHub action that the workflows use
needs such an entry too, and a full commit hash: a tag can be moved. Run by ctest as `dependency_record`.
"""
import argparse
import json
import re
import sys
from pathlib import Path

FIELDS = ("purpose", "stability", "own dependencies", "share used", "licence", "version")
ALLOWED = {"MIT", "BSD-2-Clause", "BSD-3-Clause", "BSL-1.0", "Apache-2.0", "Zlib", "MPL-2.0"}
NOT_DESKTOP = ("ios", "android", "wasm", "emscripten")


def manifest_libraries(manifest):
    """Library names of the manifest, those of its features included, in order."""
    groups = [manifest.get("dependencies", [])]
    groups += [feature.get("dependencies", []) for feature in manifest.get("features", {}).values()]
    names = [d if isinstance(d, str) else d["name"] for group in groups for d in group]
    return list(dict.fromkeys(names))


def workflow_actions(root):
    """[(action, the version asked for)] of the workflows and our own actions; `./` is our own code."""
    files = sorted(p for p in (root / ".github").rglob("*.y*ml"))
    uses = [u for f in files for u in re.findall(r"^\s*(?:- )?uses: *([^\s#]+)", f.read_text(encoding="utf-8"), re.M)]
    return list(dict.fromkeys(tuple(u.partition("@")[::2]) for u in uses if not u.startswith("./")))


def record_entries(text):
    """Entries of the record: {library: {field: text}}, from `## name` and `- **Field:** text`."""
    entries = {}
    for section in re.split(r"^## +", text, flags=re.M)[1:]:
        heading, _, body = section.partition("\n")
        found = re.findall(r"^- \*\*(.+?):\*\*(.*?)(?=^- \*\*|^#|\Z)", body, flags=re.M | re.S)
        entries[heading.strip().strip("`")] = {name.lower(): value.strip() for name, value in found}
    return entries


def desktop_triplets(presets):
    """{preset: triplet} of the visible desktop presets, following `inherits`."""
    by_name = {p["name"]: p for p in presets.get("configurePresets", [])}

    def triplet(preset):
        own = preset.get("cacheVariables", {}).get("VCPKG_TARGET_TRIPLET")
        if own:
            return own["value"] if isinstance(own, dict) else own
        parents = preset.get("inherits", [])
        for parent in [parents] if isinstance(parents, str) else parents:
            inherited = triplet(by_name[parent])
            if inherited:
                return inherited
        return ""

    found = {name: triplet(p) for name, p in by_name.items() if not p.get("hidden")}
    return {name: t for name, t in found.items() if not any(word in t for word in NOT_DESKTOP)}


def is_shared(triplet):
    """vcpkg builds static libraries on macOS and Linux unless the triplet says `-dynamic`."""
    return triplet.endswith("-dynamic") or (triplet.endswith("-windows") and "static" not in triplet)


def problems_of(name, entry, triplets, built):
    if entry is None:
        return ["no entry in docs/dependencies.md"]
    empty = [field for field in FIELDS if not entry.get(field)]
    if empty:
        return ["empty field: " + ", ".join(empty)]
    licence = licence_of(entry)
    if re.match(r"A?GPL", licence):
        return ["licence %s: GPL code is never linked" % licence]
    if licence.startswith("LGPL"):
        static = ["preset %s uses the static triplet %s" % item for item in triplets.items() if not is_shared(item[1])]
        if built.get(name) == "STATIC_LIBRARY":
            static.append("this build found a static library")
        return ["%s library must be shared: %s" % (licence, "; ".join(static))] if static else []
    return [] if licence in ALLOWED else ["licence %s is not on the allowed list" % licence]


def licence_of(entry):
    """The SPDX identifier: the first text in backticks, else the first word."""
    match = re.match(r"`([^`]+)`|(\S+)", entry["licence"])
    return match.group(1) or match.group(2)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument("--built", action="append", default=[], metavar="LIBRARY=CMAKE_TARGET_TYPE",
                        help="what this build really links, for example opencascade=SHARED_LIBRARY")
    options = parser.parse_args()

    libraries = manifest_libraries(json.loads((options.root / "vcpkg.json").read_text(encoding="utf-8")))
    entries = record_entries((options.root / "docs" / "dependencies.md").read_text(encoding="utf-8"))
    triplets = desktop_triplets(json.loads((options.root / "CMakePresets.json").read_text(encoding="utf-8")))
    built = dict(item.split("=", 1) for item in options.built)

    checks = [(name, problems_of(name, entries.get(name), triplets, built)) for name in libraries]
    for name, version in workflow_actions(options.root):
        unpinned = [] if re.fullmatch("[0-9a-f]{40}", version) else ["%r is not a commit hash" % version]
        checks.append((name, unpinned + problems_of(name, entries.get(name), triplets, built)))

    failed = False
    for name, problems in checks:
        entry = entries.get(name)
        for problem in problems:
            print("FAIL  %s: %s" % (name, problem))
        if not problems:
            print("ok    %s: %s, %s" % (name, licence_of(entry), entry["version"].splitlines()[0]))
        failed = failed or bool(problems)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
