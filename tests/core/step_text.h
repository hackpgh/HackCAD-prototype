// STEP files for tests: written by the adapter, then changed as text.
#pragma once

#include "core/kernel/step.h"

#include <cstdio>
#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

namespace step_text {

inline kernel::Shape made(const kernel::Result<kernel::Shape> &result) {
    if (!result)
        throw std::runtime_error(result.failure().reason);
    return *result;
}
inline kernel::Shape cylinder(double radius, double height) {
    return made(kernel::extrude({.outer = {kernel::Circle{{0, 0}, radius}}, .holes = {}, .plane = {}}, {0, 0, 1}, height));
}
inline kernel::Shape moved(const kernel::Shape &shape, const kernel::Motion &motion) {
    const auto result = kernel::placed(shape, motion);
    if (!result)
        throw std::runtime_error(result.failure().reason);
    return result->shape;
}
inline kernel::StepOut alone(const kernel::Shape &shape) {
    return {.part = "Block", .name = "Block", .colour = {}, .shape = shape, .source = {}, .at = {}};
}
inline std::string written(const std::vector<kernel::StepOut> &bodies, kernel::StepForm form = kernel::StepForm::ap242,
                           const std::string &assembly = "Block") {
    const auto bytes = kernel::write_step(bodies, assembly, form);
    if (!bytes)
        throw std::runtime_error(bytes.failure().reason);
    return *bytes;
}

// The text with the first match of a pattern replaced; a pattern that is not there is a mistake of the test.
inline std::string replaced(const std::string &text, const std::string &pattern, const std::string &by) {
    const std::regex search(pattern);
    if (!std::regex_search(text, search))
        throw std::runtime_error("no " + pattern + " in\n" + text.substr(0, 4000));
    return std::regex_replace(text, search, by, std::regex_constants::format_first_only);
}

// With more lines in its data.
inline std::string added(const std::string &text, const std::string &lines) {
    const auto at = text.rfind("ENDSEC;");
    return text.substr(0, at) + lines + text.substr(at);
}

// The same numbers, said to be inches.
inline std::string in_inches(const std::string &text) {
    return added(replaced(text, R"(\( LENGTH_UNIT\(\) NAMED_UNIT\(\*\) SI_UNIT\(\.MILLI\.,\.METRE\.\) \))",
                          "( CONVERSION_BASED_UNIT('INCH',#900001) LENGTH_UNIT() NAMED_UNIT(#900003) )"),
                 "#900001=LENGTH_MEASURE_WITH_UNIT(LENGTH_MEASURE(25.4),#900002);\n"
                 "#900002=( LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI.,.METRE.) );\n"
                 "#900003=DIMENSIONAL_EXPONENTS(1.,0.,0.,0.,0.,0.,0.);\n");
}

// The first face on a surface of a kind that nothing knows.
inline std::string with_unknown_surface(const std::string &text) { return replaced(text, R"(= PLANE\()", "= PLAIN_FOLDED_SURFACE("); }

// The first face left out of the shell.
inline std::string without_a_face(const std::string &text) { return replaced(text, R"((CLOSED_SHELL\('',\()#[0-9]+,)", "$1"); }

// A part that is in another file, as AP214 writes it.
inline std::string with_external_part(const std::string &text) {
    std::smatch product;
    if (!std::regex_search(text, product, std::regex(R"((#[0-9]+) = PRODUCT_DEFINITION\()")))
        throw std::runtime_error("no product");
    return added(text, "#900001=DOCUMENT_FILE('/etc/passwd','','',#900002,'','');\n"
                       "#900002=DOCUMENT_TYPE('geometry');\n"
                       "#900003=APPLIED_DOCUMENT_REFERENCE(#900001,'',(" +
                           product.str(1) +
                           "));\n"
                           "#900004=APPLIED_EXTERNAL_IDENTIFICATION_ASSIGNMENT('/etc/passwd',#900005,#900006,(#900001));\n"
                           "#900005=IDENTIFICATION_ROLE('external document id and location',$);\n"
                           "#900006=EXTERNAL_SOURCE(IDENTIFIER(''));\n"
                           "#900007=PROPERTY_DEFINITION('external definition','',#900001);\n"
                           "#900008=DOCUMENT_REPRESENTATION_TYPE('digital',#900001);\n");
}

inline const char *const HEAD = "ISO-10303-21;\nHEADER;\nFILE_DESCRIPTION((''),'2;1');\nFILE_NAME('','',(''),(''),'','','');\n"
                                "FILE_SCHEMA(('AUTOMOTIVE_DESIGN { 1 0 10303 214 1 1 1 1 }'));\nENDSEC;\nDATA;\n";
inline const char *const TAIL = "ENDSEC;\nEND-ISO-10303-21;\n";

// Products, numbered from 0, that all stand in one context.
inline std::string products(int count) {
    std::string text = "#1=APPLICATION_CONTEXT('');\n#2=PRODUCT_CONTEXT('',#1,'mechanical');\n#3=PRODUCT_DEFINITION_CONTEXT('part definition',#1,'design');\n"
                       "#4=(LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI.,.METRE.));\n#5=(NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.));\n"
                       "#6=(NAMED_UNIT(*) SI_UNIT($,.STERADIAN.) SOLID_ANGLE_UNIT());\n"
                       "#7=(GEOMETRIC_REPRESENTATION_CONTEXT(3) GLOBAL_UNIT_ASSIGNED_CONTEXT((#4,#5,#6)) REPRESENTATION_CONTEXT('',''));\n"
                       "#8=CARTESIAN_POINT('',(0.,0.,0.));\n#9=DIRECTION('',(0.,0.,1.));\n#10=DIRECTION('',(1.,0.,0.));\n#11=AXIS2_PLACEMENT_3D('',#8,#9,#10);\n";
    for (int i = 0; i < count; ++i) {
        const int at = 100 + 10 * i;
        const auto n = [&](int more) { return "#" + std::to_string(at + more); };
        const auto name = "'P" + std::to_string(i) + "'";
        text += n(0) + "=PRODUCT(" + name + "," + name + ",'',(#2));\n" + n(1) + "=PRODUCT_DEFINITION_FORMATION('',''," + n(0) + ");\n" + n(2) +
                "=PRODUCT_DEFINITION('design',''," + n(1) + ",#3);\n" + n(3) + "=PRODUCT_DEFINITION_SHAPE('',''," + n(2) + ");\n" + n(4) +
                "=SHAPE_REPRESENTATION('',(#11),#7);\n" + n(5) + "=SHAPE_DEFINITION_REPRESENTATION(" + n(3) + "," + n(4) + ");\n";
    }
    return text;
}

// Product `part` in product `whole`; `number` names the place.
inline std::string stands_in(int part, int whole, int number) {
    const int at = 500000 + 10 * number;
    const auto n = [&](int more) { return "#" + std::to_string(at + more); };
    const auto of = [](int product, int more) { return "#" + std::to_string(100 + 10 * product + more); };
    return n(0) + "=NEXT_ASSEMBLY_USAGE_OCCURRENCE('" + std::to_string(number) + "','',''," + of(whole, 2) + "," + of(part, 2) + ",$);\n" + n(1) +
           "=PRODUCT_DEFINITION_SHAPE('',''," + n(0) + ");\n" + n(2) + "=ITEM_DEFINED_TRANSFORMATION('','',#11,#11);\n" + n(3) +
           "=(REPRESENTATION_RELATIONSHIP('',''," + of(part, 4) + "," + of(whole, 4) + ") REPRESENTATION_RELATIONSHIP_WITH_TRANSFORMATION(" + n(2) +
           ") SHAPE_REPRESENTATION_RELATIONSHIP());\n" + n(4) + "=CONTEXT_DEPENDENT_SHAPE_REPRESENTATION(" + n(3) + "," + n(1) + ");\n";
}

inline std::string assembly_in_itself() { return HEAD + products(2) + stands_in(0, 1, 1) + stands_in(1, 0, 2) + TAIL; }

// Each product stands twice in the next: 2^depth places from a small file. The first is a cube.
inline std::string doubling_assembly(int depth) {
    std::string text = HEAD + products(depth + 1);
    for (int i = 0; i < depth; ++i)
        text += stands_in(i, i + 1, 2 * i) + stands_in(i, i + 1, 2 * i + 1);
    return text + TAIL;
}

// A cube of 10 mm as six faces that share nothing, in one open shell; the top one stands `gap` too high.
inline std::string faces_text(double gap) {
    std::string text = HEAD + products(1), faces;
    int next = 1000;
    const auto add = [&](const std::string &what) {
        text += "#" + std::to_string(next) + "=" + what + ";\n";
        return "#" + std::to_string(next++);
    };
    const auto numbers = [](double x, double y, double z) {
        char buffer[100];
        std::snprintf(buffer, sizeof buffer, "(%.6f,%.6f,%.6f)", x, y, z);
        return std::string(buffer);
    };
    struct P {
        double x, y, z;
    };
    const auto face = [&](const std::vector<P> &corners, const P &normal) {
        std::vector<std::string> points, vertices;
        for (const auto &c : corners) {
            points.push_back(add("CARTESIAN_POINT(''," + numbers(c.x, c.y, c.z) + ")"));
            vertices.push_back(add("VERTEX_POINT(''," + points.back() + ")"));
        }
        std::string edges;
        for (std::size_t i = 0; i < 4; ++i) {
            const auto &a = corners[i], &b = corners[(i + 1) % 4];
            const auto way = add("DIRECTION(''," + numbers((b.x - a.x) / 10, (b.y - a.y) / 10, (b.z - a.z) / 10) + ")");
            const auto line = add("LINE(''," + points[i] + "," + add("VECTOR(''," + way + ",1.)") + ")");
            const auto edge = add("EDGE_CURVE(''," + vertices[i] + "," + vertices[(i + 1) % 4] + "," + line + ",.T.)");
            edges += (i ? "," : "") + add("ORIENTED_EDGE('',*,*," + edge + ",.T.)");
        }
        const auto bound = add("FACE_OUTER_BOUND(''," + add("EDGE_LOOP('',(" + edges + "))") + ",.T.)");
        const auto &a = corners[0], &b = corners[1];
        const auto place = add("AXIS2_PLACEMENT_3D(''," + points[0] + "," + add("DIRECTION(''," + numbers(normal.x, normal.y, normal.z) + ")") + "," +
                               add("DIRECTION(''," + numbers((b.x - a.x) / 10, (b.y - a.y) / 10, (b.z - a.z) / 10) + ")") + ")");
        faces += (faces.empty() ? "" : ",") + add("ADVANCED_FACE('',(" + bound + ")," + add("PLANE(''," + place + ")") + ",.T.)");
    };
    face({{0, 0, 0}, {0, 10, 0}, {10, 10, 0}, {10, 0, 0}}, {0, 0, -1});
    face({{0, 0, 10 + gap}, {10, 0, 10 + gap}, {10, 10, 10 + gap}, {0, 10, 10 + gap}}, {0, 0, 1});
    face({{0, 0, 0}, {10, 0, 0}, {10, 0, 10}, {0, 0, 10}}, {0, -1, 0});
    face({{10, 0, 0}, {10, 10, 0}, {10, 10, 10}, {10, 0, 10}}, {1, 0, 0});
    face({{10, 10, 0}, {0, 10, 0}, {0, 10, 10}, {10, 10, 10}}, {0, 1, 0});
    face({{0, 10, 0}, {0, 0, 0}, {0, 0, 10}, {0, 10, 10}}, {-1, 0, 0});
    const auto model = add("SHELL_BASED_SURFACE_MODEL('',(" + add("OPEN_SHELL('',(" + faces + "))") + "))");
    const auto shape = add("MANIFOLD_SURFACE_SHAPE_REPRESENTATION('',(#11," + model + "),#7)");
    add("SHAPE_REPRESENTATION_RELATIONSHIP('',''," "#104," + shape + ")");
    return text + TAIL;
}

} // namespace step_text
