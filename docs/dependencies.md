# Libraries HackCAD uses

Every library in [`vcpkg.json`](../vcpkg.json) has an entry here, written before it was added. The test
`dependency_record` (`tools/check_dependencies.py`) compares the two files and fails when an entry or a field
is missing, when a licence is not allowed, or when an LGPL library would be built as a static library.

**Allowed licences:** MIT, BSD-2-Clause, BSD-3-Clause, BSL-1.0, Apache-2.0, Zlib and MPL-2.0. LGPL is allowed
for a shared library. GPL and AGPL never are.

**To add a library:** copy an entry, fill in every field from the library's own release page, licence file and
repository, put the licence first, in backticks, as an SPDX identifier, and only then add the library to
`vcpkg.json`. The versions below are those of the manifest's `builtin-baseline`, vcpkg commit
[`d07e37a`](https://github.com/microsoft/vcpkg/commit/d07e37a8b507a250a09696253b41e1a82df0240e) of
12 December 2026. Moving the baseline means checking every version here again.

The check reads the libraries named in the manifest, not what those pull in; that is written by hand under
"Own dependencies". All facts were looked up on 14 December 2026.

## opencascade

- **Purpose:** The geometry kernel: exact solids (B-rep), booleans, fillets, shells, STEP files and meshes.
  Genuinely hard: a kernel takes a team many years, and no other open one does fillets and shells at CAD
  quality (ADR-2).
- **Stability:** Developed in the open by Open Cascade SAS. 8.0.0 came out on 7 May 2026, 8.0.1 on 30 July and 8.0.2 on
  22 November
  ([releases](https://github.com/Open-Cascade-SAS/OCCT/releases)); the repository had commits the day before
  this was written. Main risk: one company leads it, and two people made about two thirds of the commits of its ten busiest
  contributors ([contributors](https://github.com/Open-Cascade-SAS/OCCT/graphs/contributors)). The public source and licence
  would allow a fork.
- **Own dependencies:** The system's OpenGL, and only header registries from vcpkg (`opengl`, `egl-registry`,
  `opengl-registry`). The optional parts FreeType, FreeImage, RapidJSON, TBB and VTK are off. FreeType will be
  needed when text in sketches arrives.
- **Share used:** The modelling toolkits (`TKernel`, `TKMath`, `TKBRep`, `TKPrim`, `TKTopAlgo` and what they load).
  More follows with booleans, fillets, meshing and STEP. Its viewer and its Draw test shell are not used.
- **Licence:** `LGPL-2.1-only` with the
  [Open CASCADE exception 1.0](https://github.com/Open-Cascade-SAS/OCCT/blob/V8_0_1/OCCT_LGPL_EXCEPTION.txt),
  which lets code compiled from its headers be distributed on our terms if the documentation says that Open
  CASCADE is used. Must be a shared library.
- **Version:** 8.0.1, vcpkg port version 1.
  8.0.2, which improves fillets, lofts and meshing, was not in vcpkg yet;
  take it when the baseline next moves.

## eigen3

- **Purpose:** Linear algebra: vectors, matrices and solving systems of equations, for transforms and, from stage S1,
  for the sketch solver PlaneGCS, which is written on top of it. Writing a fast and numerically safe
  decomposition ourselves would be costly, and PlaneGCS needs Eigen in any case.
- **Stability:** 3.4.0 (August 2021) was followed by 3.4.1 and 5.0.0 in September
  2025 and 5.0.1 on 11 November 2025 ([releases](https://gitlab.com/libeigen/eigen/-/releases)); the version number
  jumped from 3 to 5 when it changed to semantic versioning
  ([5.0.0 notes](https://gitlab.com/libeigen/eigen/-/releases/5.0.0)). Active daily, though one person has
  made several times more commits than any other.
- **Own dependencies:** None. Headers only.
- **Share used:** Dense matrices and decompositions, a small part. Only what is used is compiled in.
- **Licence:** `MPL-2.0`, with some files under BSD and other licences that are compatible with it
  ([COPYING.README](https://gitlab.com/libeigen/eigen/-/blob/5.0.1/COPYING.README)). Changes to Eigen's own files
  would have to be published; we make none.
- **Version:** 5.0.1

## qtbase

- **Purpose:** The desktop app's windows, menus, docking panels, trees, tables, text input and accessibility on
  Windows, macOS and Linux, and Qt Test for testing them. Writing these for three systems would be far more work than
  the rest of the app.
- **Stability:** Developed by The Qt Company and the Qt Project, with a new minor version about every six
  months. 6.12 is a long-term version, released on 30 September 2026
  ([announcement](https://www.qt.io/blog/qt-6.12-released)); 6.12.1 followed on 23 November
  ([files](https://download.qt.io/official_releases/qt/6.12/)). Main risk: fixes for long-term versions reach paying
  customers first, so open-source users should move to each new minor version
  ([release policy](https://doc.qt.io/qt-6/qt-releases.html)). Security patches published after 6.12.1 cover
  `QXmlStreamReader` (CVE-2026-131915), so do not read untrusted XML with it before 6.12.2.
- **Own dependencies:** From vcpkg: zlib, PCRE2, double-conversion, md4c, libb2, libpng, FreeType (with brotli and
  bzip2) and HarfBuzz; on Linux also D-Bus, fontconfig, expat, libmount and libsystemd. FreeType, D-Bus and libcap
  offer a choice of licence; we take FTL, AFL-2.1 and BSD-3-Clause, not the GPL. libmount and libsystemd are LGPL and
  shared. An installed Qt brings its own copies.
- **Share used:** Core, Gui, Widgets and Test. Networking extras, SQL, ICU and OpenSSL are left out of the manifest.
  Other Qt modules are separate libraries and need their own entry; some are GPL only.
- **Licence:** `LGPL-3.0-only`, the choice we take from Qt's
  [licences](https://doc.qt.io/qt-6/licensing.html); the bill of materials shipped with 6.12.1 offers it for Core, Gui,
  Widgets and Test. Must be a shared library. Used by the desktop app only, never by the core.
- **Version:** 6.12.1
  from vcpkg. A Qt found on the computer is used instead when there is one (6.8 or newer).

## gtest

- **Purpose:** GoogleTest runs the tests of the core on every system, later on iPadOS and WebAssembly too, where Qt is
  absent. Not hard to write in a small form, but test discovery, clear failure messages and CMake support would cost
  time better spent on the app.
- **Stability:** Maintained by Google; its licence dates from 2008. 1.17.0 came out on 30 April 2025 and 1.18.0 on 10 August 2026
  ([releases](https://github.com/google/googletest/releases)). It needs C++17. Its maintainers plan to depend on Abseil
  ([README](https://github.com/google/googletest/blob/v1.18.0/README.md)); look at that again before updating.
- **Own dependencies:** None.
- **Share used:** Assertions, the test runner and discovery by ctest. GoogleMock comes with it and is not used.
- **Licence:** `BSD-3-Clause` ([LICENSE](https://github.com/google/googletest/blob/v1.18.0/LICENSE)). Never shipped: only
  the test programs link it.
- **Version:** 1.18.0
