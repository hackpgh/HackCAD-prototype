---
id: R-APP-904
title: Every push builds and tests on three systems
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 904
source: [A-BLD-1.K5, SRC-17#p7, SRC-17#p8, SRC-29#p7]
constrained_by: [A-BLD-1]
requires: [R-APP-901, R-APP-902]
hash: 4e5e92465a7f
---

C1: A-BLD-1 MUST run the workflow on every push and every pull request, with one job each for macOS arm64, Linux x64 and Windows x64
C2: A-BLD-1 MUST configure, build and test in each job with the preset of its system, and fail the job when any of these steps fails
C3: A-BLD-1 MUST compile HackCAD's own code with Clang, `-Wall -Wextra -Wpedantic` (or their clang-cl form) and warnings as errors, with library headers treated as system headers
C4: A-BLD-1 MUST let the other jobs finish when one job fails
C5: A-BLD-1 MUST restore built libraries from a cache whose key contains the preset, the baseline and a hash of `vcpkg.json`
C6: A-BLD-1 MUST upload the ctest log and JUnit results of each job for 14 days, also when tests fail
V1: A push shows three jobs; breaking a test on Windows only turns exactly that job red while the others finish
