"""No helper of ours takes a name that a system owns, and no call reaches past our names with a leading :: unless it
is listed below with its reason (#185).

What it guards against: a helper named `write` called as `::write(...)` compiles on the Mac and not on Linux, where
<unistd.h> is always there (#28); `near`, `small` and `ERROR` are macros once <windows.h> is read. The prelude of
#179 makes the Mac's compiler refuse some of these; this scan also sees files that are built on one system only.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PROBES = Path(__file__).resolve().parent / "probes"

# Functions of POSIX or Windows that a free function of ours must not be named after.
FUNCTIONS = {"write", "read", "open", "close", "link", "index", "time", "signal", "min", "max"}
# Macros that windows.h (with rpcndr.h and wingdi.h) defines for every file: no name of ours, of any kind.
# min and max are macros too, but CMakeLists.txt defines NOMINMAX for every file, so only functions are refused.
MACROS = {"near", "far", "small", "interface", "ERROR"}

# A call with a leading :: that is meant: the file, the name, and why.
GLOBAL_CALLS = {
    ("src/core/disk.cpp", "open"): "POSIX open(2) for the lock file; the class beside it has its own open",
    ("src/core/disk.cpp", "close"): "POSIX close(2) of that lock file",
    ("tests/core/process.cpp", "kill"): "POSIX kill(2) of a child process that hangs",
    ("tests/shell/member_profile_test.cpp", "close"): "POSIX close(2) of one end of a pipe",
    ("src/shell/sketch_values.cpp", "askForNames"): "our own free function, hidden by the member of the same name",
    ("tests/shell/dimension_fixture.h", "point"): "our own free function, hidden by the member of the same name",
}

SOURCES = ("*.cpp", "*.h", "*.mm", "*.c")


def strip(text):
    """The code without comments, strings and characters, with the same lines."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append("\n" * text.count("\n", i, j))
            i = j
        elif c == "R" and text.startswith('R"', i) and (i == 0 or not (text[i - 1].isalnum() or text[i - 1] == "_")):
            open_ = text.find("(", i)
            delimiter = text[i + 2:open_]
            j = text.find(")" + delimiter + '"', open_)
            j = n if j < 0 else j + len(delimiter) + 2
            out.append('""' + "\n" * text.count("\n", i, j))
            i = j
        elif c in "\"'" and not (c == "'" and i > 0 and text[i - 1].isalnum()):  # 1'000 is a number
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            out.append(c + c)
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


DECLARED_AFTER = re.compile(r"[\w>*&]\s*$")  # a type, a pointer or a reference before the name
NOT_A_TYPE = {"return", "else", "case", "throw", "co_return", "co_await", "new", "delete", "sizeof", "decltype"}


def findings(path, text, relative):
    """(line, what) for every name of the system defined by us, and every call with :: that is not listed."""
    code = strip(text)
    found = []

    def line(at):
        return code.count("\n", 0, at) + 1

    # Which braces are open, and of what kind: namespaces and extern "C" count as the outside.
    scopes, starts, last = [], [], 0
    for m in re.finditer(r"[{};]", code):
        if m.group() == "{":
            head = code[last:m.start()]
            # A named namespace keeps its functions apart from the system's; an unnamed one or extern "C" does not.
            kind = "global" if re.search(r"\bnamespace\s*$|\bextern\s*\"\"\s*$", head) else "other"
            scopes.append(kind)
        elif m.group() == "}" and scopes:
            scopes.pop()
        starts.append((m.end(), all(s == "global" for s in scopes)))
        last = m.end()

    def outside(at):
        result = True
        for end, out in starts:
            if end > at:
                break
            result = out
        return result

    for m in re.finditer(r"(?<![\w.:>])(?<!->)\b(%s)\s*\(" % "|".join(sorted(FUNCTIONS)), code):
        before = code[:m.start()]
        previous = re.search(r"(\w+)\s*$", before)
        if not DECLARED_AFTER.search(before) or (previous and previous.group(1) in NOT_A_TYPE):
            continue
        if before.rstrip().endswith("::") or not outside(m.start()):
            continue
        found.append((line(m.start()), f"a function of ours named {m.group(1)}, like the system's"))

    for m in re.finditer(r"(?<![\w@])(%s)\b" % "|".join(sorted(MACROS)), code):
        if path.suffix == ".mm" and m.group(1) == "interface":
            continue
        found.append((line(m.start()), f"{m.group(1)} is a macro of windows.h"))

    for m in re.finditer(r"(?<![\w>:])::\s*([A-Za-z_]\w*)\s*\(", code):
        if (relative, m.group(1)) not in GLOBAL_CALLS:
            found.append((line(m.start()), f"::{m.group(1)}( is not in the list of GLOBAL_CALLS"))
    return found


def scan(path, relative):
    return findings(path, path.read_text(encoding="utf-8"), relative)


class PortableNames(unittest.TestCase):
    def test_our_code_has_none(self):
        problems = []
        for folder in ("src", "include", "tests"):
            for pattern in SOURCES:
                for path in sorted((ROOT / folder).rglob(pattern)):
                    if PROBES in path.parents or "fixtures" in path.parts:
                        continue
                    relative = path.relative_to(ROOT).as_posix()
                    problems += [f"{relative}:{n}: {what}" for n, what in scan(path, relative)]
        self.assertEqual(problems, [], "\n".join(problems))

    def test_every_listed_call_is_still_there(self):
        for (relative, name), reason in GLOBAL_CALLS.items():
            self.assertTrue(reason)
            self.assertRegex(strip((ROOT / relative).read_text(encoding="utf-8")), r"(?<![\w>:])::\s*%s\s*\(" % name,
                             f"{relative} no longer calls ::{name}: take it out of GLOBAL_CALLS")

    def test_probe_of_a_helper_named_write_fails(self):
        text = scan(PROBES / "system_name.cpp", "tests/buildsystem/probes/system_name.cpp")
        self.assertIn("a function of ours named write, like the system's", [what for _, what in text])
        self.assertIn("::write( is not in the list of GLOBAL_CALLS", [what for _, what in text])

    def test_probe_of_a_windows_macro_fails(self):
        text = scan(PROBES / "windows_name.cpp", "tests/buildsystem/probes/windows_name.cpp")
        self.assertIn("near is a macro of windows.h", [what for _, what in text])

    def test_members_calls_and_comments_pass(self):
        code = """
            // write(this) is a comment, and "close(" a string
            struct File { bool open(int how); void close(); int read(char *to) const; };
            bool File::open(int how) { return how > 0; }
            int least(int a, int b) { const int m = std::min(a, b); file.close(); other->read(nullptr); return m; }
            const auto when = time(nullptr);
            namespace io { struct Pipe { void write(int); }; }
        """
        self.assertEqual(findings(Path("a.cpp"), code, "a.cpp"), [])

    def test_free_functions_fail_outside_a_named_namespace(self):
        code = "namespace {\nint read(int file) { return file; }\n}\nstatic void signal() {}\nnamespace io { int write(); }\n"
        self.assertEqual([n for n, _ in findings(Path("a.cpp"), code, "a.cpp")], [2, 4])


if __name__ == "__main__":
    unittest.main()
