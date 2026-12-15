// Stands in for FreeCAD's SketcherGlobal.h, which GCS.h, Constraints.h and Geo.h include: whether the classes marked
// SketcherExport are exported from the shared library, or imported from it. HackCAD's own file, MIT.
#pragma once

#if defined(_WIN32) && defined(PLANEGCS_SHARED)
#  ifdef PLANEGCS_BUILDING
#    define SketcherExport __declspec(dllexport)
#  else
#    define SketcherExport __declspec(dllimport)
#  endif
#elif defined(__GNUC__) || defined(__clang__)
#  define SketcherExport __attribute__((visibility("default")))
#else
#  define SketcherExport
#endif
