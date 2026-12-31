/**
 * @file
 * DXF text (R-XCH-010): AutoCAD 2000 (AC1015) with handles, tables, blocks and the root dictionary that programs of that version
 * look for, or R12 (AC1009) with tables and entities only.
 */
#include "core/cutting/writers.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <numbers>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::cutting {
namespace {

constexpr double DEGREES = 180 / std::numbers::pi;
constexpr double POLYLINE_WITHIN = 0.01; ///< R-XCH-010 C4.

/** The colours of the AutoCAD index that a profile's colour is matched to, with their RGB. */
struct Indexed {
    int index;
    int rgb;
};
constexpr std::array<Indexed, 9> INDEXED{{{1, 0xFF0000},
                                          {2, 0xFFFF00},
                                          {3, 0x00FF00},
                                          {4, 0x00FFFF},
                                          {5, 0x0000FF},
                                          {6, 0xFF00FF},
                                          {7, 0x000000},
                                          {8, 0x808080},
                                          {9, 0xC0C0C0}}};

/** The line weights DXF knows, in hundredths of a millimetre. */
constexpr std::array<int, 24> WEIGHTS{0, 5, 9, 13, 15, 18, 20, 25, 30, 35, 40, 50, 53, 60, 70, 80, 90, 100, 106, 120, 140, 158, 200, 211};

int rgb_of(const std::string &colour) {
    return colour.size() == 7 ? static_cast<int>(std::strtol(colour.c_str() + 1, nullptr, 16)) : 0;
}

/** The nearest colour of the AutoCAD index; white is 7 as black is, which programs show in the colour opposite their background. */
int index_of(int rgb) {
    if (rgb == 0xFFFFFF)
        return 7;
    int best = 7;
    long nearest = -1;
    for (const auto &[index, known] : INDEXED) {
        long distance = 0;
        for (const int shift : {16, 8, 0}) {
            const long d = ((rgb >> shift) & 0xFF) - ((known >> shift) & 0xFF);
            distance += d * d;
        }
        if (nearest < 0 || distance < nearest) {
            nearest = distance;
            best = index;
        }
    }
    return best;
}

/** An angle in degrees from 0 up to 360. */
double degrees(double radians) {
    const double angle = std::fmod(radians * DEGREES, 360);
    return angle < 0 ? angle + 360 : angle;
}

int weight_of(double width) {
    const double hundredths = width * 100;
    int best = 0;
    for (const int weight : WEIGHTS)
        if (std::abs(weight - hundredths) < std::abs(best - hundredths))
            best = weight;
    return best;
}

/** Writes group codes and values, and counts out handles in 2000. */
class Writer {
public:
    explicit Writer(bool r2000) : r2000_(r2000) {}

    void put(int code, std::string_view value) {
        std::array<char, 8> text{};
        std::snprintf(text.data(), text.size(), "%3d", code);
        out_ += text.data();
        out_ += "\r\n";
        out_ += value;
        out_ += "\r\n";
    }
    void put(int code, int value) { put(code, std::to_string(value)); }
    void number(int code, double value) { put(code, decimal(value)); }
    void point(int code, Point p) {
        number(code, p.x);
        number(code + 10, p.y);
        number(code + 20, 0.0);
    }

    /** The direction the drawing is seen from: from above. */
    void normal() {
        number(210, 0);
        number(220, 0);
        number(230, 1);
    }

    std::string handle() {
        std::array<char, 16> text{};
        std::snprintf(text.data(), text.size(), "%X", next_++);
        return text.data();
    }
    int seed() const { return next_; }
    bool r2000() const { return r2000_; }

    /** The start of an object: its type, and in 2000 its handle, owner and subclasses. */
    std::string start(std::string_view type, std::string_view owner, std::initializer_list<std::string_view> classes, int handle_code = 5) {
        put(0, type);
        if (!r2000_)
            return {};
        auto own = handle();
        put(handle_code, own);
        put(330, owner);
        for (const auto name : classes)
            put(100, name);
        return own;
    }

    std::string text() && { return std::move(out_); }

private:
    bool r2000_;
    int next_ = 0x20;
    std::string out_;
};

struct Names {
    std::string model; ///< The block record of the model space.
    std::string paper;
};

/** The layers the drawing uses, each once, with layer 0 first. */
std::vector<Layer> layers_of(const Laid &laid, const CutProfile &profile) {
    std::vector<Layer> result{{.name = "0", .colour = "#000000", .width = 0}};
    for (const auto &layer : laid.own)
        if (std::ranges::find(result, layer.name, &Layer::name) == result.end())
            result.push_back(layer);
    if (!laid.own.empty())
        return result;
    for (const auto operation : {Operation::cut, Operation::score, Operation::engrave}) {
        bool used = false;
        for (const auto each : laid.operations)
            used = used || each == operation;
        const auto &layer = layer_of(profile, operation);
        bool known = false;
        for (const auto &have : result)
            known = known || have.name == layer.name;
        if (used && !known)
            result.push_back(layer);
    }
    return result;
}

void header(Writer &w, const Laid &laid, int seed) {
    w.put(0, "SECTION");
    w.put(2, "HEADER");
    w.put(9, "$ACADVER");
    w.put(1, w.r2000() ? "AC1015" : "AC1009");
    if (w.r2000()) {
        w.put(9, "$HANDSEED");
        std::array<char, 16> text{};
        std::snprintf(text.data(), text.size(), "%X", seed);
        w.put(5, text.data());
    }
    w.put(9, "$INSBASE");
    w.point(10, {});
    const Point high = laid.low + Point{laid.width, laid.height};
    w.put(9, "$EXTMIN");
    w.point(10, laid.low);
    w.put(9, "$EXTMAX");
    w.point(10, high);
    w.put(9, "$LIMMIN");
    w.number(10, laid.low.x);
    w.number(20, laid.low.y);
    w.put(9, "$LIMMAX");
    w.number(10, high.x);
    w.number(20, high.y);
    w.put(9, "$MEASUREMENT");
    w.put(70, 1);
    w.put(9, "$INSUNITS");
    w.put(70, 4);
    w.put(0, "ENDSEC");
}

/** A table with its entries, written by `entries` with the table's handle. */
template <typename Entries> void table(Writer &w, std::string_view name, int count, Entries entries, bool dimstyle = false) {
    w.put(0, "TABLE");
    w.put(2, name);
    std::string own;
    if (w.r2000()) {
        own = w.handle();
        w.put(5, own);
        w.put(330, "0");
        w.put(100, "AcDbSymbolTable");
    }
    w.put(70, count);
    if (dimstyle && w.r2000())
        w.put(100, "AcDbDimStyleTable");
    entries(own);
    w.put(0, "ENDTAB");
}

void tables(Writer &w, const Laid &laid, const std::vector<Layer> &layers, Names &names) {
    w.put(0, "SECTION");
    w.put(2, "TABLES");
    const bool r2000 = w.r2000();
    table(w, "VPORT", 1, [&](const std::string &own) {
        w.start("VPORT", own, {"AcDbSymbolTableRecord", "AcDbViewportTableRecord"});
        w.put(2, "*ACTIVE");
        w.put(70, 0);
        w.number(10, 0);
        w.number(20, 0);
        w.number(11, 1);
        w.number(21, 1);
        w.number(12, laid.low.x + laid.width / 2);
        w.number(22, laid.low.y + laid.height / 2);
        w.number(40, std::max(laid.height, laid.width) * 1.1 + 1);
        w.number(41, 1.5);
    });
    const int types = r2000 ? 3 : 1;
    table(w, "LTYPE", types, [&](const std::string &own) {
        for (const std::string_view name : {"ByBlock", "ByLayer", "Continuous"}) {
            if (!r2000 && name != "Continuous")
                continue;
            w.start("LTYPE", own, {"AcDbSymbolTableRecord", "AcDbLinetypeTableRecord"});
            w.put(2, r2000 ? name : std::string_view("CONTINUOUS"));
            w.put(70, 0);
            w.put(3, name == "Continuous" ? "Solid line" : "");
            w.put(72, 65);
            w.put(73, 0);
            w.number(40, 0);
        }
    });
    table(w, "LAYER", static_cast<int>(layers.size()), [&](const std::string &own) {
        for (const auto &layer : layers) {
            w.start("LAYER", own, {"AcDbSymbolTableRecord", "AcDbLayerTableRecord"});
            w.put(2, layer.name);
            w.put(70, 0);
            const int rgb = rgb_of(layer.colour);
            w.put(62, index_of(rgb));
            if (r2000)
                w.put(420, rgb);
            w.put(6, r2000 ? "Continuous" : "CONTINUOUS");
            if (r2000)
                w.put(370, weight_of(layer.width));
        }
    });
    table(w, "STYLE", 1, [&](const std::string &own) {
        w.start("STYLE", own, {"AcDbSymbolTableRecord", "AcDbTextStyleTableRecord"});
        w.put(2, r2000 ? "Standard" : "STANDARD");
        w.put(70, 0);
        w.number(40, 0);
        w.number(41, 1);
        w.number(50, 0);
        w.put(71, 0);
        w.number(42, 2.5);
        w.put(3, "txt");
        w.put(4, "");
    });
    table(w, "VIEW", 0, [](const std::string &) {});
    table(w, "UCS", 0, [](const std::string &) {});
    table(w, "APPID", 1, [&](const std::string &own) {
        w.start("APPID", own, {"AcDbSymbolTableRecord", "AcDbRegAppTableRecord"});
        w.put(2, "ACAD");
        w.put(70, 0);
    });
    table(
        w, "DIMSTYLE", 1,
        [&](const std::string &own) {
            w.start("DIMSTYLE", own, {"AcDbSymbolTableRecord", "AcDbDimStyleTableRecord"}, 105);
            w.put(2, r2000 ? "Standard" : "STANDARD");
            w.put(70, 0);
        },
        true);
    if (r2000)
        table(w, "BLOCK_RECORD", 2, [&](const std::string &own) {
            names.model = w.start("BLOCK_RECORD", own, {"AcDbSymbolTableRecord", "AcDbBlockTableRecord"});
            w.put(2, "*Model_Space");
            names.paper = w.start("BLOCK_RECORD", own, {"AcDbSymbolTableRecord", "AcDbBlockTableRecord"});
            w.put(2, "*Paper_Space");
        });
    w.put(0, "ENDSEC");
}

void blocks(Writer &w, const Names &names) {
    w.put(0, "SECTION");
    w.put(2, "BLOCKS");
    if (w.r2000())
        for (const auto &[name, record] : {std::pair<std::string_view, std::string>{"*Model_Space", names.model}, {"*Paper_Space", names.paper}}) {
            w.start("BLOCK", record, {"AcDbEntity"});
            if (name == "*Paper_Space")
                w.put(67, 1);
            w.put(8, "0");
            w.put(100, "AcDbBlockBegin");
            w.put(2, name);
            w.put(70, 0);
            w.point(10, {});
            w.put(3, name);
            w.put(1, "");
            w.start("ENDBLK", record, {"AcDbEntity"});
            if (name == "*Paper_Space")
                w.put(67, 1);
            w.put(8, "0");
            w.put(100, "AcDbBlockEnd");
        }
    w.put(0, "ENDSEC");
}

/** Writes the entities of the drawing, on the layer `layer`, owned by the model space. */
class Entities {
public:
    Entities(Writer &w, std::string owner, bool polylines) : w_(w), owner_(std::move(owner)), polylines_(polylines || !w.r2000()) {}

    void contour(const Contour &contour, const std::string &layer) {
        layer_ = layer;
        const auto &pieces = contour.pieces;
        for (std::size_t i = 0; i < pieces.size();) {
            const auto &piece = pieces[i];
            if (piece.form == Form::line) {
                line(piece);
                ++i;
            } else if (piece.form == Form::arc) {
                arc(piece);
                ++i;
            } else if (polylines_) {
                std::size_t end = i;
                while (end < pieces.size() && (pieces[end].form == Form::ellipse || pieces[end].form == Form::cubic))
                    ++end;
                polyline(pieces, i, end, contour.closed && i == 0 && end == pieces.size());
                i = end;
            } else if (piece.form == Form::ellipse) {
                ellipse(piece);
                ++i;
            } else {
                std::size_t end = i;
                while (end < pieces.size() && pieces[end].form == Form::cubic && pieces[end].source == piece.source)
                    ++end;
                spline(pieces, i, end);
                i = end;
            }
        }
    }

private:
    void begin(std::string_view type, std::string_view subclass) {
        w_.start(type, owner_, {"AcDbEntity"});
        w_.put(8, layer_);
        if (w_.r2000())
            w_.put(100, subclass);
    }

    void line(const Piece &piece) {
        begin("LINE", "AcDbLine");
        w_.point(10, piece.from);
        w_.point(11, piece.to);
    }

    void arc(const Piece &piece) {
        const bool circle = whole(piece);
        begin(circle ? "CIRCLE" : "ARC", "AcDbCircle");
        w_.point(10, piece.centre);
        w_.number(40, piece.radius);
        if (circle)
            return;
        if (w_.r2000())
            w_.put(100, "AcDbArc");
        // DXF arcs turn counter-clockwise: a clockwise one is the same arc from its end.
        const double from = piece.sweep > 0 ? piece.start : piece.start + piece.sweep;
        w_.number(50, degrees(from));
        w_.number(51, degrees(from + std::abs(piece.sweep)));
    }

    void ellipse(const Piece &piece) {
        begin("ELLIPSE", "AcDbEllipse");
        w_.point(10, piece.centre);
        w_.point(11, piece.major);
        w_.normal();
        w_.number(40, piece.ratio);
        const bool all = whole(piece);
        const double from = all ? 0 : piece.sweep > 0 ? piece.start : piece.start + piece.sweep;
        w_.number(41, from);
        w_.number(42, all ? TURN : from + std::abs(piece.sweep));
    }

    /** Cubic curves that follow each other as one B-spline of degree 3 with knots of three at every join. */
    void spline(const std::vector<Piece> &pieces, std::size_t first, std::size_t end) {
        begin("SPLINE", "AcDbSpline");
        w_.normal();
        const auto count = static_cast<int>(end - first);
        w_.put(70, 8);
        w_.put(71, 3);
        w_.put(72, 3 * count + 5);
        w_.put(73, 3 * count + 1);
        w_.put(74, 0);
        for (int i = 0; i < 4; ++i)
            w_.number(40, 0);
        for (int knot = 1; knot < count; ++knot)
            for (int i = 0; i < 3; ++i)
                w_.number(40, knot);
        for (int i = 0; i < 4; ++i)
            w_.number(40, count);
        w_.point(10, pieces[first].from);
        for (std::size_t i = first; i < end; ++i) {
            w_.point(10, pieces[i].c1);
            w_.point(10, pieces[i].c2);
            w_.point(10, pieces[i].to);
        }
    }

    void polyline(const std::vector<Piece> &pieces, std::size_t first, std::size_t end, bool closed) {
        std::vector<Point> all;
        for (std::size_t i = first; i < end; ++i) {
            const auto more = points(pieces[i], POLYLINE_WITHIN);
            all.insert(all.end(), all.empty() ? more.begin() : more.begin() + 1, more.end());
        }
        if (closed && all.size() > 2)
            all.pop_back();
        const auto own = w_.start("POLYLINE", owner_, {"AcDbEntity"});
        w_.put(8, layer_);
        if (w_.r2000())
            w_.put(100, "AcDb2dPolyline");
        w_.put(66, 1);
        w_.point(10, {});
        w_.put(70, closed ? 1 : 0);
        for (const auto p : all) {
            w_.start("VERTEX", own, {"AcDbEntity"});
            w_.put(8, layer_);
            if (w_.r2000()) {
                w_.put(100, "AcDbVertex");
                w_.put(100, "AcDb2dVertex");
            }
            w_.point(10, p);
        }
        w_.start("SEQEND", own, {"AcDbEntity"});
        w_.put(8, layer_);
    }

    Writer &w_;
    std::string owner_;
    bool polylines_;
    std::string layer_;
};

void objects(Writer &w) {
    w.put(0, "SECTION");
    w.put(2, "OBJECTS");
    const auto root = w.start("DICTIONARY", "0", {"AcDbDictionary"});
    w.put(281, 1);
    w.put(3, "ACAD_GROUP");
    const auto groups = w.handle();
    w.put(350, groups);
    w.put(0, "DICTIONARY");
    w.put(5, groups);
    w.put(330, root);
    w.put(100, "AcDbDictionary");
    w.put(281, 1);
    w.put(0, "ENDSEC");
}

} // namespace

std::string dxf_text(const Laid &laid, const CutProfile &profile, DxfVersion version, bool polylines) {
    // The header needs the next free handle, known only at the end: the sections after it are written first.
    Writer body(version == DxfVersion::r2000);
    Names names;
    const auto layers = layers_of(laid, profile);
    tables(body, laid, layers, names);
    blocks(body, names);
    body.put(0, "SECTION");
    body.put(2, "ENTITIES");
    Entities entities(body, names.model, polylines);
    for (std::size_t i = 0; i < laid.contours.size(); ++i)
        entities.contour(laid.contours[i], laid.own.empty() ? layer_of(profile, laid.operations[i]).name : laid.own[i].name);
    body.put(0, "ENDSEC");
    if (body.r2000())
        objects(body);
    body.put(0, "EOF");
    Writer head(body.r2000());
    header(head, laid, body.seed());
    return std::move(head).text() + std::move(body).text();
}

} // namespace core::cutting
