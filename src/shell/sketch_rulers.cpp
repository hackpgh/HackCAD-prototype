#include "sketch_rulers.h"

#include "project.h"
#include "render_image.h"
#include "sketch_axes.h"
#include "theme.h"

#include <QFont>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPalette>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <memory>
#include <vector>

namespace {

// In units of the desktop at 100 %.
constexpr double TYPE = 11;             ///< The height of the letters.
constexpr double TICK = 5;              ///< The length of a tick.
constexpr double GAP = 1;               ///< Between a tick and its label, and between a label and the end of an edge.
constexpr double PAD = 2;               ///< Beside a text, in its box.
constexpr double CORNER = 18;           ///< Where the edges meet, and no label is.
constexpr double APART = 48, ROOM = 12; ///< Between two labelled lines, and between them besides the widest label.
constexpr double BACK = 56, BACK_ROOM = 20; ///< The same before more lines are labelled again, so that nothing flickers.

constexpr std::array EVERY{1, 2, 5, 10, 20, 50, 100}; ///< Which lines may be labelled: all, every second one, …
constexpr double PAPER = 0.9;     ///< How much of the canvas is behind a text, which its own line would go through.
constexpr double STRAIGHT = 1e-4; ///< The sine of the angle between directions that are the same on the screen.
constexpr double SAME = 1e-6;     ///< Millimetres between points that are the same.
constexpr qsizetype MOST = 500;   ///< Pictures that are kept.

QFont typeOf(double scale, bool isName) {
    auto font = QGuiApplication::font();
    font.setPixelSize(std::max(1, qRound(TYPE * scale)));
    font.setBold(isName);
    return font;
}

/** The size of the box of a text, in whole pixels. */
render::Vec2 sizeOf(const QString &text, double scale, bool isName) {
    const QFontMetricsF metrics(typeOf(scale, isName));
    return {std::ceil(metrics.horizontalAdvance(text) + 2 * PAD * scale), std::ceil(metrics.height())};
}

/** How the sketch calls its x (0) or y (1): as the project calls the line of its origin that it is, where the two are the same. */
QString nameOf(const render::Plane &place, std::size_t axis) {
    const auto line = axesOf(place)[axis];
    const std::array<double, 3> along{line.along.x, line.along.y, line.along.z};
    const bool isProject = length(line.through) <= SAME && along[line.colour] > 1 - SAME;
    return QString(QLatin1String(isProject ? "XYZ" : "xy")[qsizetype(isProject ? line.colour : axis)]);
}

/** A length as a dimension has it, with a real minus. */
QString written(const Project::Length &length) {
    auto text = length.text;
    if (text.startsWith(QLatin1Char('-')))
        text[0] = QChar(0x2212);
    return text;
}

std::shared_ptr<const render::Image> tick(double width, double height, const QColor &ink) {
    QImage picture(std::max(1, qRound(width)), std::max(1, qRound(height)), QImage::Format_RGBA8888_Premultiplied);
    picture.fill(ink);
    return renderImage(picture);
}

} // namespace

/** Along an edge from its left or upper end. */
struct SketchRulers::Edge {
    bool isAtBottom;
    double length;
    double zero;     ///< Where the line through the origin meets it.
    double perStep;  ///< From a line of the grid to the next one; below 0 where the coordinates get smaller.
    double from, to; ///< The part that the labels may take.
    double beside;   ///< The left side of the labels at the left edge, and the upper side of those at the bottom.
};

void SketchRulers::draw(render::View &view, const ViewColours &colours, const Project &project, const render::Plane &place, double step,
                        const render::Vec2 &origin) {
    m_labels.clear();
    const std::array<render::Vec3, 2> axes{place.x, place.y()};
    const auto right = view.camera.right(), up = view.camera.up();
    const std::size_t level = std::abs(dot(right, axes[0])) > 0.5 ? 0 : 1; // a view from above may be turned by a quarter
    const auto zero = view.camera.project(place.at(origin), view.size);
    if (length(cross(right, axes[level])) > STRAIGHT || length(cross(up, axes[1 - level])) > STRAIGHT || (view.camera.perspective && zero.depth <= 0))
        return;
    const auto beside = [&](std::size_t axis) { return view.camera.project(place.at(origin) + axes[axis] * step, view.size).at - zero.at; };

    const double scale = view.scale;
    if (const Look look{QGuiApplication::palette().text().color(), colours.background, scale}; look != m_look || m_pictures.size() > MOST) {
        m_look = look;
        m_pictures.clear();
        m_ticks[0] = tick(TICK * scale, scale, look.ink);
        m_ticks[1] = tick(scale, TICK * scale, look.ink);
    }

    const QString names[]{nameOf(place, level), nameOf(place, 1 - level)};
    const auto across = sizeOf(names[0], scale, true), upward = sizeOf(names[1], scale, true);
    const double edge = std::ceil((TICK + GAP) * scale), gap = std::ceil(GAP * scale);
    const double top = view.size.height - edge - across.y; // of the labels at the bottom
    const render::Rectangle first{{view.size.width - gap - across.x, top}, {view.size.width - gap, top + across.y}};
    const render::Rectangle second{{edge, gap}, {edge + upward.x, gap + upward.y}};
    const double corner = std::ceil(CORNER * scale);
    drawEdge(view, project,
             {.isAtBottom = true, .length = view.size.width, .zero = zero.at.x, .perStep = beside(level).x, .from = corner, .to = first.from.x - gap, .beside = top},
             step, m_bottom);
    drawEdge(view, project,
             {.isAtBottom = false,
              .length = view.size.height,
              .zero = zero.at.y,
              .perStep = beside(1 - level).y,
              .from = second.to.y + gap,
              .to = std::min(view.size.height - corner, top - gap),
              .beside = edge},
             step, m_left);
    m_labels.push_back({names[0], true, true, 0, (first.from.x + first.to.x) / 2, first});
    m_labels.push_back({names[1], false, true, 0, (second.from.y + second.to.y) / 2, second});
    for (const auto &label : m_labels)
        add(view, label);
}

/** Chooses the lines of an edge that get a label (C2, C3), and places the labels (C1, C4). */
void SketchRulers::drawEdge(render::View &view, const Project &project, const Edge &edge, double step, Choice &choice) {
    struct Line {
        double value, at;
        Project::Length length;
        render::Vec2 size;
    };
    const double scale = view.scale, ends[]{-edge.zero / edge.perStep, (edge.length - edge.zero) / edge.perStep};
    const auto linesOf = [&](int every) {
        std::vector<Line> lines;
        const double last = std::floor(std::max(ends[0], ends[1]) / every);
        for (double i = std::ceil(std::min(ends[0], ends[1]) / every); i <= last; ++i) {
            const double value = i * every * step + 0.0; // no -0, which would be written so
            const auto length = project.show(value);
            lines.push_back({value, edge.zero + i * every * edge.perStep, length, sizeOf(written(length), scale, false)});
        }
        if (edge.perStep < 0)
            std::reverse(lines.begin(), lines.end());
        return lines;
    };
    const auto fits = [&](int every, double apart, double room) {
        const double between = every * std::abs(edge.perStep);
        if (between < apart * scale)
            return false;
        const auto lines = linesOf(every);
        // A label that the units cannot write exactly would say the same as the one beside it.
        return std::all_of(lines.begin(), lines.end(), [&](const Line &line) { return !line.length.rounded && between >= line.size.x + room * scale; });
    };
    const auto smallest = [&](double apart, double room) {
        const auto found = std::find_if(EVERY.begin(), EVERY.end(), [&](int every) { return fits(every, apart, room); });
        return found == EVERY.end() ? EVERY.back() : *found;
    };
    if (choice.step != step || !fits(choice.every, APART, ROOM))
        choice = {step, smallest(APART, ROOM)};
    else
        choice.every = std::min(choice.every, smallest(BACK, BACK_ROOM));

    const auto lines = linesOf(choice.every);
    const auto along = [&](const Line &line) { return edge.isAtBottom ? line.size.x : line.size.y; };
    // The one through the origin comes in from the end of the edge, so that zero is always found; others need room at their line.
    const auto zero = std::find_if(lines.begin(), lines.end(), [](const Line &line) { return line.value == 0; });
    const auto startOf = [&](const Line &line) { return std::round(line.at - along(line) / 2); };
    const double zeroFrom = zero == lines.end() ? 0 : std::max(edge.from, std::min(startOf(*zero), edge.to - along(*zero)));
    for (auto line = lines.begin(); line != lines.end(); ++line) {
        const double from = line == zero ? zeroFrom : startOf(*line), to = from + along(*line);
        const bool isOnZero = zero != lines.end() && line != zero && from < zeroFrom + along(*zero) && to > zeroFrom;
        if (from < edge.from || to > edge.to || isOnZero)
            continue;
        m_labels.push_back({.text = written(line->length),
                            .isAtBottom = edge.isAtBottom,
                            .isName = false,
                            .value = line->value,
                            .line = line->at,
                            .box = edge.isAtBottom ? render::Rectangle{{from, edge.beside}, {to, edge.beside + line->size.y}}
                                                   : render::Rectangle{{edge.beside, from}, {edge.beside + line->size.x, to}}});
    }
}

/** Adds a label with its tick to a picture. */
void SketchRulers::add(render::View &view, const RulerLabel &label) const {
    const auto under = view.layers.size();
    view.labels.push_back({label.box.from, picture(label), under});
    if (label.isName)
        return;
    const auto &tick = m_ticks[label.isAtBottom ? 1 : 0];
    const render::Vec2 size{double(tick->width), double(tick->height)};
    const auto at = label.isAtBottom ? render::Vec2{label.line - size.x / 2, view.size.height - size.y} : render::Vec2{0, label.line - size.y / 2};
    view.labels.push_back({at, tick, under});
}

std::shared_ptr<const render::Image> SketchRulers::picture(const RulerLabel &label) const {
    auto &known = m_pictures[label.isName ? label.text + QLatin1Char('*') : label.text];
    if (known)
        return known;
    const auto size = label.box.to - label.box.from;
    QImage picture(int(size.x), int(size.y), QImage::Format_RGBA8888_Premultiplied);
    auto paper = m_look.paper;
    paper.setAlphaF(float(PAPER));
    picture.fill(paper);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.setFont(typeOf(m_look.scale, label.isName));
    painter.setPen(m_look.ink);
    painter.drawText(QRectF(0, 0, size.x, size.y), Qt::AlignCenter, label.text);
    painter.end();
    known = renderImage(picture);
    return known;
}
