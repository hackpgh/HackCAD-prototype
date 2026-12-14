"""Finds Qt in a library's symbols or a program's dependencies."""
import os
import re
import subprocess
import sys

# Qt class names inside Itanium (7QString) and MSVC (@QString@) mangled names, and Qt's C functions.
SYMBOL = re.compile(r"\d+Q[A-Z][a-z]\w*|[@?]Q[A-Z][a-z]\w*@|\b_?_ZN1Q\w*|\b_?(?:qt_|Qt)\w+")
LIBRARY = re.compile(r"\S*\bQt6?[A-Z]\w*\S*|\S*libQt\S*")


def output_of(*command):
    return subprocess.run(command, check=True, capture_output=True, text=True).stdout


def qt_symbols(library):
    dumpbin = sys.platform == "win32"
    listing = output_of("dumpbin", "/SYMBOLS", library) if dumpbin else output_of(os.environ.get("NM") or "nm", library)
    # The symbol is the last word of a line; file names and headings are left out. dumpbin writes it after a
    # bar and adds the readable form.
    if dumpbin:
        words = [line.split("|", 1)[1].split()[0] for line in listing.splitlines() if line.partition("|")[2].strip()]
    else:
        words = [line.split()[-1] for line in listing.splitlines() if len(line.split()) > 1]
    return sorted({w for w in words if SYMBOL.search(w)})


def loaded_libraries(program):
    """The lines that name the libraries a program loads."""
    command = {"darwin": ("otool", "-L"), "win32": ("dumpbin", "/DEPENDENTS")}.get(sys.platform, ("ldd",))
    return [line.strip() for line in output_of(*command, program).splitlines() if not line.rstrip().endswith(":")]


def qt_libraries(program):
    return [line for line in loaded_libraries(program) if LIBRARY.search(line)]
