# Libraries HackCAD uses

Every library in [`vcpkg.json`](../vcpkg.json) has an entry here, written before it was added. The test
`dependency_record` (`tools/check_dependencies.py`) compares the two files and fails when an entry or a field
is missing, when a licence is not allowed, or when an LGPL library would be built as a static library.

**Allowed licences:** MIT, BSD-2-Clause, BSD-3-Clause, BSL-1.0, Apache-2.0, Zlib and MPL-2.0. LGPL is allowed
for a shared library. GPL and AGPL never are. A font, which is data and not code, may also be under OFL-1.1: that licence
allows shipping it inside a program of any licence, as long as its text comes along and the font is not sold by itself.

**To add a library:** copy an entry, fill in every field from the library's own release page, licence file and
repository, put the licence first, in backticks, as an SPDX identifier, and only then add the library to
`vcpkg.json`. The versions below are those of the manifest's `builtin-baseline`, vcpkg commit
[`d07e37a`](https://github.com/microsoft/vcpkg/commit/d07e37a8b507a250a09696253b41e1a82df0240e) of
12 December 2026. Moving the baseline means checking every version here again.

The check reads the libraries named in the manifest, not what those pull in; that is written by hand under
"Own dependencies". All facts were looked up on 14 December 2026.

The GitHub actions that the automatic builds run are at the end, under their names. They run with read access to
this public repository, and nothing of them is shipped. The check wants an entry for each of them as well, and a full commit
hash in the workflow, because the owner of an action can move a tag to other code.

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
  `opengl-registry`). The optional parts FreeType, FreeImage, RapidJSON, TBB and VTK are off. FreeType is not
  needed: the program reads the outlines of its own font itself (`src/core/artwork/font.cpp`, #80).
- **Share used:** The modelling toolkits for solids (`TKPrim`, `TKTopAlgo`), booleans (`TKBO`, `TKBool`), rounded
  edges (`TKFillet`), pushed faces and tapers (`TKFeat`, `TKOffset`, since #29) and meshes (`TKMesh`); since #53 also those
  for STEP files (`TKDESTEP`, `TKXSBase`), their names, colours and assemblies (`TKXCAF`, `TKLCAF`) and the repair of read
  shapes (`TKShHealing`); since #67 the hidden-line removal of drawings (`TKHLR`), which `TKV3d` loaded already, so the count stays. With what these load it is 27 libraries (counted with `otool -L` on the app), 16 before STEP. All are in
  the port as it is; the manifest did not change. **Three modules of its viewer are loaded and not used:** `TKDESTEP` itself
  links `TKVCAF`, `TKV3d` and `TKService` for the colours and views of an assembly. HackCAD calls nothing of them, and
  the part that draws (`TKOpenGl`) and the Draw test shell are neither loaded nor used. On Linux `TKService` also loads the
  system's `libX11`, which Qt's X11 platform needs as well (from the kernel's build files, not yet seen on a Linux machine).
- **Licence:** `LGPL-2.1-only` with the
  [Open CASCADE exception 1.0](https://github.com/Open-Cascade-SAS/OCCT/blob/V8_0_1/OCCT_LGPL_EXCEPTION.txt),
  which lets code compiled from its headers be distributed on our terms if the documentation says that Open
  CASCADE is used. Must be a shared library.
- **Version:** 8.0.1, vcpkg port version 1.
  8.0.2, which improves fillets, lofts and meshing, was not in vcpkg yet;
  take it when the baseline next moves.
- **Patched for WebAssembly:** two files of 8.0.1 use `std::mutex` and `std::lock_guard` without `#include <mutex>`. The
  other systems' standard libraries bring it in by accident; Emscripten's does not. `cmake/ports-wasm/opencascade` is the
  port of the pinned vcpkg commit plus `0006-include-mutex.patch`, which adds the two lines. Only the preset `wasm` uses it,
  so the libraries of the other systems and their caches stay as they are. When the baseline moves: delete the folder
  and its line in `CMakePresets.json` if the new version compiles, else copy the new port and add the patch again.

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

## planegcs

- **Purpose:** The sketch solver (A-SOLV-1, R-SKT-001 to R-SKT-004): moves the points of a sketch until its
  constraints hold, counts the degrees of freedom and finds conflicting constraints. PlaneGCS is the solver of FreeCAD's
  Sketcher. Genuinely hard: a solver that converges reliably while a member drags, and that tells which constraint
  conflicts, took FreeCAD's developers more than a decade of fixes. No other open 2D constraint solver of that quality
  has a licence we may use.
- **Stability:** Written by Konstantinos Poulios in 2011 and maintained since as part of FreeCAD
  ([folder](https://github.com/FreeCAD/FreeCAD/tree/26.3/src/Mod/Sketcher/App/planegcs)); its last changes before
  this entry were on 18 November 2026. FreeCAD 26.3 was tagged on 3 December 2026. There are no releases of the solver
  on its own, and its interface is FreeCAD's internal one: an update may change it. Main risk: few people know the
  code, and it follows the needs of FreeCAD. Only `src/core/sketch/solver.cpp` may include its headers (A-SOLV-1 K4).
- **Own dependencies:** Eigen (above). Upstream it also includes three FreeCAD headers of its `Base` library (logging
  only) and Boost.Graph (a graph and `connected_components`, to split a sketch into independent parts). Boost was
  evaluated and is not taken: Boost.Graph pulls in some forty Boost libraries for about ten lines of use. The overlay port
  `ports/planegcs` instead builds the eleven files with small replacements of our own (MIT, in
  `ports/planegcs/standalone/`): logging that does nothing and a graph whose connected parts are found with a
  union-find. No other FreeCAD code is taken; none of the GPL parts of FreeCAD.
- **Share used:** The solver `GCS::System` with points, lines, circles, arcs and ellipses, its constraints between
  them, solving with DogLeg and the diagnosis of degrees of freedom and conflicts. B-splines, hyperbolas and parabolas
  are built but not used.
- **Licence:** `LGPL-2.1-or-later` (the SPDX line of each file; FreeCAD's
  [LICENSE](https://github.com/FreeCAD/FreeCAD/blob/26.3/LICENSE)). Built as its own shared library on the desktop
  (A-BLD-1 K3, A-SOLV-1 K4), so that it can be replaced: `libplanegcs.dylib`, `libplanegcs.so`, `planegcs.dll`. The
  smoke builds for iPadOS and WebAssembly link it statically, like Open CASCADE (their triplets build static libraries),
  but as a library of its own: the iPadOS pack holds it in `planegcs.xcframework`, not in the core's library;
  nothing of them is shipped. The
  port downloads the upstream files unchanged except for one line: `Geo.h` includes a Boost header for `<cmath>`,
  and includes `<cmath>` itself instead, which the port says in the installed copyright file.
- **Version:** 26.3, FreeCAD commit `bdfd04f951df2520c80ef7229a83e37b1d89d4a2`, each file checked by its SHA-512 in
  `ports/planegcs/portfile.cmake`. Updating means a new commit and new hashes there.

## qtbase

- **Purpose:** The desktop app's windows, menus, docking panels, trees, tables, text input and accessibility on
  Windows, macOS and Linux, and Qt Test for testing them. Writing these for three systems would be far more work than
  the rest of the app. Since issue 11 also Qt Network, for the one request the app makes on its own behalf: a tester's
  problem report to GitHub (R-APP-013). HTTPS with certificate checks on three systems is genuinely hard to get right;
  Qt Network hands it to each system's own TLS, so no TLS code of ours and none of a further library.
  Since issue 70 also the PDF writer in Qt Gui, for drawing sheets (R-XCH-009): it embeds the fonts, which is the hard part of a
  PDF, and needs no further library.
  Since issue 79 also Qt Print Support, for turning templates (R-WOOD-014): each system's own print window and its
  printers. It is part of qtbase, takes the same drawing as the PDF writer and needs no further library: on macOS it uses the
  CUPS that belongs to the system (the `cups` feature of the vcpkg port, macOS only), on Windows the system's printing. On Linux
  the vcpkg build has no CUPS, so its print window offers a PDF file only.
- **Stability:** Developed by The Qt Company and the Qt Project, with a new minor version about every six
  months. 6.12 is a long-term version, released on 30 September 2026
  ([announcement](https://www.qt.io/blog/qt-6.12-released)); 6.12.1 followed on 23 November
  ([files](https://download.qt.io/official_releases/qt/6.12/)). Main risk: fixes for long-term versions reach paying
  customers first, so open-source users should move to each new minor version
  ([release policy](https://doc.qt.io/qt-6/qt-releases.html)). Security patches published after 6.12.1 cover
  `QXmlStreamReader` (CVE-2026-131915), so do not read untrusted XML with it before 6.12.2.
- **Own dependencies:** From vcpkg: zlib, PCRE2, double-conversion, md4c, libb2, libpng, FreeType (with brotli and
  bzip2) and HarfBuzz; on Linux also D-Bus, fontconfig, expat, libmount and libsystemd, and OpenSSL for HTTPS (below).
  HTTPS comes from a TLS plugin of Qt Network, one per system, chosen in `vcpkg.json` and by the app at its first
  request (`src/shell/github_sink.cpp`):
  - macOS: Secure Transport (`securetransport` feature), Apple's TLS in the Security framework, part of the system.
    Apple calls it deprecated in favour of the Network framework, for which Qt 6.12 has no plugin; it still ships
    and is updated with the system. The Qt 6.12.1 installed on the developer's Mac has the same plugin, beside an
    OpenSSL one that finds no OpenSSL there; the app asks for Secure Transport by name.
  - Windows: Schannel, Windows' own TLS, which Qt builds on Windows without a feature.
  - Linux: OpenSSL 3.5 from vcpkg (`openssl` feature, `Apache-2.0`), as a shared library beside Qt, with the
    system's certificate folders. Linux has no system TLS that Qt could use instead.

  No backend means no reports: the app never falls back to Qt's `cert-only` plugin, which cannot make a connection,
  nor to plain HTTP. What the automatic builds get is the same: vcpkg builds Qt with these features there. FreeType, D-Bus and libcap
  offer a choice of licence; we take FTL, AFL-2.1 and BSD-3-Clause, not the GPL. libmount and libsystemd are LGPL and
  shared. An installed Qt brings its own copies.
- **Share used:** Core, Gui, Widgets, Network and Test. Of Network only `QNetworkAccessManager` for HTTPS requests
  to one host; its proxies, cookies, caches, Brotli, DNS lookups and servers are not used (Qt Test runs a fake
  server written in Python, `tests/shell/fake_github.py`). SQL and ICU are left out of the manifest, and OpenSSL on
  macOS and Windows. Qt D-Bus is not linked: the credential store on Linux is reached through libsecret (below).
  Other Qt modules are separate libraries and need their own entry; some are GPL only.
  Translations (#142): the app reads Qt Linguist `.ts` files itself, so no `.qm` and no Linguist tools at build or run
  time. Where Qt's Linguist tools are installed (the Qt installer has them, vcpkg's qtbase not), the optional target
  `hackcad_translations` runs `lupdate` to write the English source `translations/hackcad_en.ts`; a tool, never linked.
- **Licence:** `LGPL-3.0-only`, the choice we take from Qt's
  [licences](https://doc.qt.io/qt-6/licensing.html); the bill of materials shipped with 6.12.1 offers it for Core, Gui,
  Widgets, Network, Print Support and Test. Must be a shared library. Used by the desktop app only, never by the core.
- **Version:** 6.12.1
  from vcpkg. A Qt found on the computer is used instead when there is one (6.8 or newer).

## dawn

- **Purpose:** Draws the 3D view. Dawn implements WebGPU on top of Metal, Direct3D 12 and Vulkan, so that one renderer serves
  all systems and, later, the web (ADR-4). Genuinely hard: the alternative is the same renderer written three times, or a
  translation of shaders and resource handling that took Google's team years.
- **Stability:** The WebGPU implementation of Chrome, developed in the open by Google since 2017, with commits on the day this was written. There are no
  stable versions: a [release](https://github.com/google/dawn/releases) is cut on most days and named after its date, and the C++ interface may
  still change between them. vcpkg pins one, and only `src/render/renderer.cpp`, `renderer_pen.cpp` and `renderer_inside.h` use it. Main risk: Google leads it
  ([contributors](https://github.com/google/dawn/graphs/contributors)) for the needs of Chrome. The C header follows the shared
  [webgpu-headers](https://github.com/webgpu-native/webgpu-headers), which another implementation, wgpu, uses too, so Dawn could be replaced.
- **Own dependencies:** Abseil (Apache-2.0). Built into it: SPIRV-Tools and SPIRV-Headers on Linux (Apache-2.0, MIT). On Linux also Vulkan-Headers and
  Vulkan-Utility-Libraries (Apache-2.0, headers); on Windows Microsoft's shader compiler DXC, which vcpkg downloads ready-made:
  `dxcompiler.dll` (University of Illinois/NCSA licence) and `dxil.dll`. The latter is under Microsoft's own terms, which ask for terms between us and
  every user. HackCAD uses neither: the renderer tells Dawn to use `d3dcompiler_47.dll`, which is part of Windows, and to look for it
  in the system folder. No installer should contain the two (issue 138). From the system: Metal, Direct3D 12, or a Vulkan
  driver with its loader `libvulkan.so.1`. Building it needs Python, and Jinja2 and MarkupSafe, which the port fetches.
- **Share used:** One backend per system: Metal, Direct3D 12 or Vulkan with X11. Direct3D 11, OpenGL and Wayland are left out, as are
  compute shaders and most of the interface. The library is 10 MB on macOS.
- **Licence:** `BSD-3-Clause` ([LICENSE](https://github.com/google/dawn/blob/v20261203.214319/LICENSE)), with parts under Apache-2.0. Used by the desktop app only,
  never by the core.
- **Version:** 20261203.214319, the vcpkg port. Building both its debug and its release form takes about 25 minutes of processor time,
  2 to 3 minutes on a fast Mac; after that it comes from vcpkg's cache.

## Inter

- **Purpose:** The font that comes with HackCAD ("Inter Bold"), for lettering on parts and in sketches (R-SKT-042 C1): a project
  then has the same letters on every computer. Drawing a typeface ourselves is not realistic. Only its file is used; no code comes with it.
- **Stability:** Drawn by Rasmus Andersson since 2016 and developed in the open ([repository](https://github.com/rsms/inter)); 4.1 came
  out in November 2024. A project keeps the outlines of its letters, so a later version of the font changes no part.
- **Own dependencies:** None.
- **Share used:** One file, `data/fonts/Inter-Bold.ttf` (420,428 bytes, unchanged, from `extras/ttf` of the release), built into the core.
  `src/core/artwork/font.cpp` reads its outlines and widths. On screen it also shows itself in the list of fonts.
- **Licence:** `OFL-1.1`, "Copyright (c) 2016 The Inter Project Authors"; the text is `data/fonts/Inter-LICENSE.txt`, and every
  package has it as `licenses/inter.txt`. The release names no reserved font name.
- **Version:** 4.1, from [the release's zip](https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip), SHA-256
  `9883fdd4a49d4fb66bd8177ba6625ef9a64aa45899767dde3d36aa425756b11e`, looked up on 27 December 2026.

## Libraries of the systems, not in the manifest

Not built by vcpkg and not shipped with HackCAD; each system brings its own. Written here because the app depends on
them, and the check of the manifest does not see them.

### The credential stores (R-APP-014)

A tester's GitHub token is kept only in the system's credential store, never in a file of ours: lab computers are
shared, and a token in a file would be open to anyone who uses the computer. `src/shell/credential_store*.cpp`
implement one small interface (has, read, store, remove), and the tests use a fake of it, so that no test reaches the
real store. The token is read from the store only when a report is sent; whether one is stored is asked without
reading it, so that macOS does not ask the member's permission each time the app starts.

- **macOS:** the Keychain, through the Security framework of the system (`SecItemAdd`, `SecItemCopyMatching`,
  `SecItemDelete`), a generic password of service "HackCAD tester reports". Part of macOS; Apple's terms.
- **Windows:** the Credential Manager, through `CredWriteW`, `CredReadW` and `CredDeleteW` of `advapi32.dll`, a generic
  credential of this user on this computer (`CRED_PERSIST_LOCAL_MACHINE`, so not copied to other computers). Part of
  Windows.
- **Linux:** the Secret Service (GNOME Keyring, KWallet and others), through libsecret, below. When no secret service
  runs, as on many lab computers and in a desktop session without one, the token is not stored, the page says
  "This computer has no safe place for the token, so reports are off", and Help has no "Report a problem". There is
  no fallback to a file.

### Signature checks of library packages (R-APP-019)

A library package is accepted only with a valid ECDSA P-256 signature over SHA-256 by a key the space trusts. The check
is the system's own cryptography, through one small function (`src/shell/package_signature*.cpp`); no cryptography is
written in HackCAD and nothing is added to the manifest. Making the signature is `tools/sign_package.py`, which runs the
`openssl` command on the computer of whoever publishes a package.

- **macOS:** the Security framework (`SecKeyCreateWithData`, `SecKeyVerifySignature` with
  `kSecKeyAlgorithmECDSASignatureMessageX962SHA256`). Part of macOS; Apple's terms.
- **Windows:** CNG of `bcrypt.dll` (`BCryptImportKeyPair`, `BCryptHash`, `BCryptVerifySignature`). Part of Windows.
- **Linux:** `libcrypto.so.3` of OpenSSL 3 (`d2i_PUBKEY`, `EVP_DigestVerifyInit`, `EVP_DigestVerify`), opened with
  `dlopen` as libsecret is: the one the package brings in `lib/` (openssl, below) or the system's. Without it the app
  says it cannot check signatures and installs no package.

### Photos (R-ELEC-039)

A member opens a photo of a board to trace it. `src/shell/photo_file.cpp` looks at the first bytes, refuses what is no
picture or too large, and reads the rest at a limited size. Nothing was added to the manifest for it:

- **PNG:** the reader inside Qt, on every system.
- **JPEG:** Qt's `imageformats` plugin where the Qt beside HackCAD has one, otherwise Image I/O of macOS.
- **HEIC:** Image I/O of macOS (`src/shell/photo_system_mac.mm`; ImageIO, CoreGraphics and CoreFoundation, part of
  macOS; Apple's terms).
- **Windows and Linux packages open PNG only.** The port `qtbase` is built without its feature `jpeg`, which would bring
  libjpeg-turbo, a library that is not on this list. The app says so and asks for a PNG. Adding libjpeg-turbo, or using
  the Windows Imaging Component on Windows, is undecided.

### Depth pictures for reliefs (R-CAM-031)

Reliefs need all 16 bits of a picture, and the same values on every computer. Nothing was added to the manifest:

- **PNG and TIFF:** readers of our own in `src/core/carving/` (`png_read.cpp`, `tiff_read.cpp`), on the Deflate code of `src/core/zip.cpp`.
  Qt converts some 16-bit pictures to other forms, and its TIFF reader (libtiff) is not in our packages. TIFF is read plain, or packed with
  LZW or Deflate; the other kinds are refused by name.
- **JPEG:** the pixels come from the same places as for photos (above), without a conversion of colours. The packages for Windows and Linux
  refuse it and ask for a PNG.

## libsecret

- **Purpose:** Reaches the Secret Service on Linux. Speaking its D-Bus protocol ourselves would mean sessions,
  prompts for locked collections and the encoding of secrets: more code than the four calls we need.
- **Stability:** Part of GNOME since 2012, in every desktop distribution; the simple password calls used here
  (`secret_password_store_sync`, `secret_password_lookup_sync`, `secret_password_clear_sync`, `secret_password_free`)
  have kept their form since version 0.18 (2014) ([reference](https://gnome.pages.gitlab.gnome.org/libsecret/)).
- **Own dependencies:** GLib, from the system, of which `g_error_free` is called.
- **Share used:** Four functions and the layout of `SecretSchema`.
- **Licence:** `LGPL-2.1-or-later`. Never linked, neither statically nor at build time: the app opens
  `libsecret-1.so.0` and `libglib-2.0.so.0` with `dlopen` when a token is saved or used, and without them the store
  counts as missing. Not shipped.
- **Version:** Not pinned: that of the distribution, 0.18 or newer.

## openssl

- **Purpose:** TLS for Qt Network on Linux, where the system has no TLS of its own that Qt can use (see qtbase).
- **Stability:** The OpenSSL Project; 3.5 is a long-term version with support until April 2030
  ([release strategy](https://openssl-library.org/policies/releasestrat/)).
- **Own dependencies:** None.
- **Share used:** TLS clients with the system's certificate folders. Pulled in by the `openssl` feature of qtbase on
  Linux only; not used on macOS and Windows.
- **Licence:** `Apache-2.0` ([LICENSE](https://github.com/openssl/openssl/blob/openssl-3.5.0/LICENSE.txt)).
- **Version:** 3.5.10, the vcpkg port.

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

## actions/checkout

- **Purpose:** Puts the pushed commit on the build computer. `git` commands could do it, but would have to handle pull
  requests and access themselves.
- **Stability:** Written and maintained by GitHub, who also run the build computers
  ([releases](https://github.com/actions/checkout/releases)); 7.0.1 came out on 20 July 2026.
- **Own dependencies:** npm packages, compiled into the action's `dist/` folder, so the commit hash fixes them too.
- **Share used:** One checkout without history. The access token is not kept (`persist-credentials: false`).
- **Licence:** `MIT`. Never shipped.
- **Version:** 7.0.1, commit `3d3c42e5aac5ba805825da76410c181273ba90b1`.

## actions/cache/restore

- **Purpose:** Fetches the built libraries of an earlier run. Building Open CASCADE and Qt takes far longer than building
  HackCAD. GitHub documents no command that reaches its cache without an action.
- **Stability:** Part of `actions/cache`, written and maintained by GitHub
  ([releases](https://github.com/actions/cache/releases)); 6.1.0 came out on 26 June 2026.
- **Own dependencies:** npm packages, compiled into the action's `dist/` folder, so the commit hash fixes them too.
- **Share used:** Restoring one folder by key. vcpkg itself decides whether a stored library fits.
- **Licence:** `MIT`. Never shipped.
- **Version:** 6.1.0, commit `55cc8345863c7cc4c66a329aec7e433d2d1c52a9`.

## actions/cache/save

- **Purpose:** Stores the built libraries for later runs. Separate from restoring, so that they are kept when a
  later step fails.
- **Stability:** Part of `actions/cache`, as above.
- **Own dependencies:** As above.
- **Share used:** Storing one folder under a key.
- **Licence:** `MIT`. Never shipped.
- **Version:** 6.1.0, commit `55cc8345863c7cc4c66a329aec7e433d2d1c52a9`.

## actions/upload-artifact

- **Purpose:** Keeps test results and reports with the run, where they can be downloaded for 14 days.
- **Stability:** Written and maintained by GitHub ([releases](https://github.com/actions/upload-artifact/releases));
  7.0.2 came out on 7 October 2026.
- **Own dependencies:** npm packages, compiled into the action's `dist/` folder, so the commit hash fixes them too.
- **Share used:** Uploading a few files.
- **Licence:** `MIT`. Never shipped.
- **Version:** 7.0.2, commit `cf430e030ddbb5b0abf93d22962f4752f3646cd9`.

## doxygen

- **Purpose:** Reads the code for the report of missing comments (`tools/comment_report.py`). Recognising every C++
  declaration and its comment ourselves would be unreliable.
- **Stability:** In development since 1997 ([project](https://www.doxygen.nl)); its repository had commits the day before
  this was written.
- **Own dependencies:** Those of Ubuntu's package.
- **Share used:** Its XML output only.
- **Licence:** `GPL-2.0-only`. A separate program, like the compiler's tools: it is run on the build computer, never linked
  with HackCAD and never shipped. It must stay that way.
- **Version:** Not pinned: whatever Ubuntu 26.04 installs, 1.15.0 on 14 December 2026.

## emscripten

- **Purpose:** The compiler for the WebAssembly smoke build of the core (`wasm` preset, R-APP-908): clang for
  WebAssembly, its C and C++ libraries, and Node to run the core's tests. No other toolchain builds C++ with threads and
  exceptions for the browser. Fetched by `tools/ci/get_emsdk.sh` as the Emscripten SDK.
- **Stability:** Developed in the open since 2010 ([emsdk releases](https://github.com/emscripten-core/emsdk/tags));
  7.0.5 was tagged on 11 December 2026, and releases come every few weeks.
- **Own dependencies:** The SDK brings its own LLVM (`Apache-2.0 WITH LLVM-exception`), Binaryen (`Apache-2.0`) and
  Node (`MIT`).
- **Share used:** `emcc` and `em++` through CMake's toolchain file, with threads (`-pthread`) and WebAssembly
  exceptions; Node runs the tests. No browser code, no window.
- **Licence:** `MIT` (the SDK; the compiler is `MIT OR NCSA`). A tool of the build computer, like the compiler: its C
  and C++ libraries go into the module under the same licences. The smoke builds of iPadOS and WebAssembly link Open
  CASCADE statically; nothing of them is shipped, and an app built from them (S17, S18) must settle this first.
- **Version:** 7.0.5, emsdk commit `5ae2b4675db7bf3f066f9b2c74f6e45837e2c0dd`, in `tools/ci/get_emsdk.sh`.

## Inno Setup

- **Purpose:** Compiles the Windows installer (`HackCAD-<version>-windows-x64-setup.exe`, R-APP-018) from the script
  `tools/pack/installers.py` writes: installs for one user without an administrator, for all users when an
  administrator chooses so, registers `.hackcad` and removes only its own files. Writing an installer that does this
  ourselves (the registry, Windows' list of installed programs, an uninstaller) would be far more work than a script.
- **Stability:** Developed since 1997 by Jordan Russell and Martijn Laan ([jrsoftware.org](https://jrsoftware.org/isinfo.php));
  version 6 has been current since 2019.
- **Own dependencies:** None.
- **Share used:** The script's `[Setup]`, `[Files]`, `[Icons]`, `[Registry]` and `[Run]` sections, run by `ISCC.exe`.
- **Licence:** Inno Setup's own licence, permissive (use and distribution of the installers it makes are free;
  [license](https://jrsoftware.org/files/is/license.txt)). A tool of the build computer; the installer it makes
  carries its small setup program, under that licence.
- **Version:** Not pinned: Inno Setup 6, as GitHub's Windows runner has it. Not on the Mac: the release build on
  GitHub is the first to run it.

## clang-tidy

- **Purpose:** Reads the code for the test `lint` (`tests/buildsystem/test_lint.py`, #185): a variable read after it was
  moved, and a name of the standard library used without its header. Both pass on one compiler and fail on another;
  telling them apart needs the compiler's own reading of C++.
- **Stability:** Part of LLVM, developed in the open since 2013 ([LLVM releases](https://github.com/llvm/llvm-project/releases));
  a major release every six months.
- **Own dependencies:** Those of LLVM's package (Homebrew's `llvm` on the Mac, Ubuntu's `clang-tidy-<version>`).
- **Share used:** Two checks, `bugprone-use-after-move` and `misc-include-cleaner`, named in `.clang-tidy`.
- **Licence:** `Apache-2.0 WITH LLVM-exception`. A tool of the build computer, never linked with HackCAD and never shipped.
- **Version:** Not pinned, 18 or later: found by CMake on the PATH, then in Homebrew's `llvm` (23.1.7 on 16 December
  2026); in CI, Ubuntu's package of the compiler's version. Where it is missing the test is skipped, except on GitHub's
  Linux job, where it must run.
