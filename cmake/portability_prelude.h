/* Read before every C++ file of HackCAD's own targets (cmake/HackCADWarnings.cmake), so that the Mac refuses
 * names that only Linux and Windows refused so far (#179).
 *
 * 1. The POSIX headers that glibc pulls in through the standard library, and Apple's libc++ does not: with them a
 *    helper of our own named write, read, link, index, … clashes with the system's function on the Mac as on Linux.
 * 2. The macros that windows.h and rpcndr.h define for every file that includes them: a helper or a variable named
 *    near, far, small or interface stops the build on the Mac as on Windows.
 *
 * Only on systems other than Windows: there the real headers do it. No library header is read before this one;
 * the standard headers below are read first so that their own names are not touched by the macros.
 */
#ifndef HACKCAD_PORTABILITY_PRELUDE_H
#define HACKCAD_PORTABILITY_PRELUDE_H

#if !defined(_WIN32)
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#define near
#define far
#define small char
#define interface struct
#endif

#endif
