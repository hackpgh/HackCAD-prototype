#!/usr/bin/env python3
"""Hands the environment of a Visual Studio command prompt to the next steps of a GitHub job (Windows).

clang-cl, the linker and dumpbin find the Windows SDK and Microsoft's C++ library through it. The Clang that
comes with Visual Studio goes first on PATH: a different one may be too old for that C++ library.
"""
import os
import subprocess
from pathlib import Path

VSWHERE = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"


def main():
    studio = Path(subprocess.run([str(VSWHERE), "-latest", "-products", "*", "-property", "installationPath",
                                  "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64"],
                                 check=True, capture_output=True, text=True).stdout.strip())
    script = studio / "VC" / "Auxiliary" / "Build" / "vcvars64.bat"
    listing = subprocess.run('call "%s" >nul && set' % script, shell=True, check=True,
                             capture_output=True, text=True).stdout
    variables = dict(line.split("=", 1) for line in listing.splitlines() if "=" in line[1:])

    clang = studio / "VC" / "Tools" / "Llvm" / "x64" / "bin"
    if (clang / "clang-cl.exe").exists():
        path = next(name for name in variables if name.upper() == "PATH")
        variables[path] = str(clang) + os.pathsep + variables[path]

    with open(os.environ["GITHUB_ENV"], "a", encoding="utf-8") as file:
        for name, value in variables.items():
            # Visual Studio brings a vcpkg of its own; ours is the pinned one.
            if os.environ.get(name) != value and name.upper() != "VCPKG_ROOT":
                file.write("%s=%s\n" % (name, value))
    print("Visual Studio: %s" % studio)


if __name__ == "__main__":
    main()
