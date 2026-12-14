#!/usr/bin/env python3
"""Lists the files, classes and functions in include/ and src/ without a Doxygen comment (R-APP-905).

Doxygen reads the code, this script reads Doxygen's XML. The report is Markdown on standard output; missing
comments never change the exit code.
"""
import argparse
import subprocess
import tempfile
import xml.etree.ElementTree as ElementTree
from pathlib import Path

FOLDERS = ("include", "src")
TYPES = ("class", "struct", "union")
SETTINGS = """
INPUT = {input}
OUTPUT_DIRECTORY = "{output}"
STRIP_FROM_PATH = "{root}"
FILE_PATTERNS = *.h *.hpp *.cpp
RECURSIVE = YES
EXTRACT_ALL = YES
EXTRACT_PRIVATE = YES
EXTRACT_STATIC = YES
EXTRACT_ANON_NSPACES = YES
GENERATE_XML = YES
XML_PROGRAMLISTING = NO
GENERATE_HTML = NO
GENERATE_LATEX = NO
HAVE_DOT = NO
QUIET = YES
WARNINGS = NO
"""


def has_comment(element):
    return any("".join(element.find(kind).itertext()).strip()
               for kind in ("briefdescription", "detaileddescription") if element.find(kind) is not None)


def place(element, root):
    """`path:line` of a class or function, as Doxygen gives it."""
    location = element.find("location")
    path = Path(location.get("file"))
    if path.is_absolute():
        path = path.relative_to(root)
    return "%s:%s" % (path.as_posix(), location.get("line"))


def inspect(root, xml):
    """{id: (kind, name, place, has a comment)}; Doxygen lists a function under its file and its namespace."""
    found = {}
    for path in sorted(xml.glob("*.xml")):
        for compound in ElementTree.parse(path).getroot().findall("compounddef"):
            kind, name = compound.get("kind"), compound.findtext("compoundname")
            if kind == "file":
                where = compound.find("location").get("file")
                where = Path(where).relative_to(root).as_posix() if Path(where).is_absolute() else where
                found[compound.get("id")] = ("file", name, where, has_comment(compound))
            elif kind in TYPES:
                found[compound.get("id")] = (kind, name, place(compound, root), has_comment(compound))
            for member in compound.iter("memberdef"):
                if member.get("kind") in ("function", "signal", "slot"):
                    full = member.findtext("qualifiedname") or member.findtext("name")
                    found[member.get("id")] = ("function", full, place(member, root), has_comment(member))
    return found.values()


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1], help="the source folder")
    root = parser.parse_args().root.resolve()

    with tempfile.TemporaryDirectory() as output:
        settings = SETTINGS.format(output=output, root=root,
                                   input=" ".join('"%s"' % (root / f) for f in FOLDERS if (root / f).is_dir()))
        subprocess.run(["doxygen", "-"], input=settings, text=True, check=True)
        items = list(inspect(root, Path(output) / "xml"))

    missing = sorted((i for i in items if not i[3]), key=lambda i: (i[2].partition(":")[0], i[0] != "file", i[2]))
    print("## Doxygen comments\n")
    print("%d of %d files, classes and functions in `include/` and `src/` have no comment.\n" % (len(missing), len(items)))
    if missing:
        print("| Kind | Name | Where |\n|---|---|---|")
        for kind, name, where, _ in missing:
            print("| %s | `%s` | `%s` |" % (kind, name, where))
        print()


if __name__ == "__main__":
    main()
