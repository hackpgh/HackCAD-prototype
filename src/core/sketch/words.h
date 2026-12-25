/**
 * @file
 * What people read about a sketch: the names of its items and a sentence for every rule (R-SKT-017). The words are templates,
 * so that another language replaces a table and no code.
 */
#pragma once

#include "core/sketch/sketch.h"

#include <functional>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace sketch {

/**
 * Templates by key. `{a}`, `{b}` and `{c}` stand for names, `{A}`, `{B}` and `{C}` for the same with a capital letter,
 * `{n}` for a number, `{size}` for a size with its unit and `{letter}` for the letter of an equal set.
 */
using Words = std::map<std::string, std::string, std::less<>>;

/** The English templates. */
const Words &english();

/** Writes a length in mm as people read it, with its unit. */
using Length = std::function<std::string(double)>;

/**
 * The names of everything in a sketch, as it is now: the edges of a rectangle by where they are, all others by kind and
 * order, such as `Line 2`.
 */
class Names {
  public:
    explicit Names(const Sketch &sketch, const Words &words = english());

    /** Such as `top edge` or `Circle 1`; the ID when there is no such entity. */
    std::string of(const std::string &entity) const;
    /** The same for a reference, such as `the centre of Circle 1`. */
    std::string of(const Ref &ref) const;
    /** Whether an arc rounds a corner of a rectangle. */
    bool is_corner(const std::string &entity) const { return corners_.count(entity) > 0; }
    /** The spline that goes through a point; empty when none does. */
    std::string spline_of(const std::string &point) const;

  private:
    void find_rectangles(const Sketch &sketch);
    void name_projected(const Sketch &sketch);
    void name_overlaid(const Sketch &sketch);

    const Words &words_;
    std::map<std::string, std::string, std::less<>> names_, splines_;
    std::set<std::string, std::less<>> corners_;
};

/** One line of the list of rules. The equal rules of one set make one line together, and so do the rules of one Lock position. */
struct Row {
    std::vector<std::string> rules; ///< IDs.
    std::string type;
    std::string text;
    std::vector<Ref> items;          ///< What the rule ties together, each once.
    std::vector<std::string> groups; ///< The entities under which the row is listed; a point of a spline stands under that.
    std::string letter;              ///< Of an equal set, such as `A`.
    std::string size;                ///< Of a dimension, as it stands beside the shape: `Ø10 mm`, or in brackets when it only measures.
    bool hidden = false;             ///< Whether its mark is hidden.
    bool driving = true;
};

/** The list of rules, in the order in which they were added. */
std::vector<Row> rows(const Sketch &sketch, const Names &names, const Length &length, const Words &words = english());

/** What the dimensions of a sketch are the sizes of, by the IDs of the rules. */
struct Label {
    std::string what; ///< Such as `width`, `corner radius` or `diameter`.
    std::string said; ///< The same, with its item when another dimension is called so too: `diameter of Circle 2`.
};
std::map<std::string, Label, std::less<>> labels(const Sketch &sketch, const Words &words = english());

/** An angle in radians as people read it, such as `45°`. */
std::string degrees(double radians);

/** Where a sentence stands: by itself, or after the beginning of another one, where it has no capital. */
enum class Place { alone, inside };

/** The sentence of one rule. */
std::string sentence(const Constraint &rule, const Sketch &sketch, const Names &names, const Length &length, const Words &words = english(),
                     Place place = Place::alone);

/** Puts values in the places of a template; the key itself when there is none. */
std::string fill(const Words &words, std::string_view key, const std::map<std::string, std::string, std::less<>> &values,
                 Place place = Place::alone);

} // namespace sketch
