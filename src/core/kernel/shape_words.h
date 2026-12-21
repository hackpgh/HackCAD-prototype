/**
 * @file
 * The words and numbers of a kept shape, and the points, curves and surfaces that they describe, each checked while it is
 * read (see shape_read.h). For the kernel adapter only.
 */
#pragma once

#include <Geom2d_Curve.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Surface.hxx>
#include <gp_Pnt.hxx>

#include <cstddef>
#include <exception>
#include <string>
#include <string_view>

namespace kernel {

/** What is thrown where a text is not one that shape_text() writes. */
struct Damaged : std::exception {
    const char *what() const noexcept override { return "The kept shape is damaged."; }
};

/** Throws Damaged when something is not so. */
inline void need(bool so) {
    if (!so)
        throw Damaged();
}

/** A whole number, with nothing else in the word. */
int whole(std::string_view word, int low, int high);

/** The words of a text, which are apart by white space. All of its functions throw Damaged. */
class Words {
  public:
    /** The text has to outlive it. */
    explicit Words(const std::string &text) : text_(text) {}

    /** The next word; there has to be one. */
    std::string_view next();
    int integer(int low, int high) { return whole(next(), low, high); }
    /** A number that is not infinite, also not for the kernel. */
    double real();
    /** 0 or 1. */
    bool flag() { return integer(0, 1) == 1; }
    /** How many things follow, which take at least two characters each: a text never has more than fit in it. */
    int count(int low = 0);
    /** How many could still follow. */
    int count_left() const;
    /** The heading of a table, and how many it has. */
    int table(std::string_view name);
    /** A line of its own before anything else. */
    void line(std::string_view expected);
    /** That nothing follows. */
    void end();

  private:
    const std::string &text_;
    std::size_t at_ = 0;
};

gp_Pnt point(Words &words);
Handle(Geom2d_Curve) flat_curve(Words &words);
Handle(Geom_Curve) curve(Words &words);
Handle(Geom_Surface) surface(Words &words);

} // namespace kernel
