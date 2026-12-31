/**
 * @file
 * What the files of the kernel adapter share. It includes Open CASCADE: nothing outside this folder may include it.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <NCollection_IndexedMap.hxx>
#include <Standard_OutOfMemory.hxx>
#include <TopTools_ShapeMapHasher.hxx>
#include <TopoDS_Shape.hxx>

#include <exception>
#include <new>

namespace kernel {

/** What a Shape holds. */
struct Shape::Content {
    TopoDS_Shape shape;
};

/** The largest length and coordinate, in mm: one kilometre, where the kernel is still exact to 0.0000001 mm. */
inline constexpr double LARGEST = 1e6;

/** Whether a number can be a length or coordinate; false for infinity and for what is not a number. */
inline bool usable(double number) { return number >= -LARGEST && number <= LARGEST; }

/**
 * Makes what Open CASCADE makes on its first use without a lock, once per process, so that no two threads make it together (K5, #419).
 * `guarded` calls it, so every operation does. It runs at the first operation and not while the program loads, when the kernel's
 * own values may not be there yet.
 */
void ready();

/** Runs a function that returns a Result, and turns any exception into a Failure. */
template <typename Function> auto guarded(Function function) -> decltype(function()) {
    // Standard_Failure, the base of the kernel's exceptions, is a std::exception too.
    const auto no_memory = [] {
        return Failure{Error::out_of_memory, "There is not enough memory for this shape. Close other projects or programs."};
    };
    try {
        ready();
        return function();
    } catch (const std::bad_alloc &) {
        return no_memory();
    } catch (const Standard_OutOfMemory &) {
        return no_memory();
    } catch (const std::exception &problem) {
        return Failure{Error::kernel_failure, std::string("The geometry kernel stopped: ") + problem.what()};
    } catch (...) {
        return Failure{Error::kernel_failure, "The geometry kernel stopped for an unknown reason."};
    }
}

/** The shape, if it is valid and all its solids are closed. */
Result<Shape> checked(const TopoDS_Shape &shape);

/** The shape with a solid turned outside out where the kernel made it inside out; any other shape as it is. */
TopoDS_Shape oriented_solid(const TopoDS_Shape &shape);

/** The different faces, edges or corners of a shape, counted from 1. The numbers of a mesh are from this list. */
NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> parts(const TopoDS_Shape &shape, TopAbs_ShapeEnum kind);

} // namespace kernel
