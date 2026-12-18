#include "bottom_view.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "repair_card.h"
#include "sketch_clash_card.h"
#include "view_corner.h"
#include "viewport.h"

#include <QAccessible>
#include <QFontMetricsF>
#include <QImage>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QThread>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <utility>
#include <vector>

namespace {

constexpr double STRAIGHT = 1;                            // degrees that the view may be off
constexpr double EDGE = 8, APART = 4;                     // from the border of the view, and between a text and what is beside it
constexpr double DASH = 5, DASH_GAP = 4;                  // of a pocket: shorter than construction lines, and closer
constexpr double DOT = 1.5, DOT_GAP = 3.5;                // of an outline
// Of their lines. A dash is wide enough that one row of pixels has all of its colour wherever it falls; a dot stays narrower, as
// the ends of a wider line close the gaps between dots where a unit has few pixels.
constexpr double DASH_WIDTH = 2, DOT_WIDTH = 1.5;
constexpr float DASH_STRENGTH = 0.8F, DOT_STRENGTH = 0.6F; // how much of the colour of an edge they have

render::Colour colour(const QColor &c, float strength) { return {c.redF(), c.greenF(), c.blueF(), strength}; }

/** A label that only screen readers and tests meet: the picture has the text. */
class SilentLabel : public QLabel {
public:
    SilentLabel(const QString &text, QWidget *parent) : QLabel(text, parent) {}
    QSize sizeHint() const override { return size(); } // as large as the text in the picture, whose letters are others

protected:
    void paintEvent(QPaintEvent *) override {}
};

/** The first place, the best one first, that is in the view and free of the others. */
std::optional<QRectF> firstFree(const std::vector<QRectF> &places, const QRectF &room, const std::vector<QRectF> &taken) {
    const auto found = std::find_if(places.begin(), places.end(), [&](const QRectF &place) {
        return room.contains(place) && std::none_of(taken.begin(), taken.end(), [&](const QRectF &other) { return other.intersects(place); });
    });
    return found == places.end() ? std::nullopt : std::optional(*found);
}

} // namespace

BottomView::BottomView(Viewport &view)
    : QObject(&view), m_view(view),
      m_job(&BottomView::look, [this](const Wanted &wanted) { return wanted.scene.bodies() == m_view.scene().bodies(); },
            [this](const Wanted &wanted, Found result) { found(wanted, std::move(result)); }, QThread::LowPriority) {
    const auto silent = [](QWidget &widget) {
        widget.setAttribute(Qt::WA_TransparentForMouseEvents);
        widget.hide();
    };
    m_label = new SilentLabel(tr("Bottom (flipped on X)"), &view);
    nameScreenPart(*m_label, QLatin1StringView("SCR-SHELL-06.E4"), m_label->text());
    silent(*m_label);
    m_marks = new QWidget(&view);
    nameScreenPart(*m_marks, QLatin1StringView("SCR-SHELL-06.E5"), tr("Front and back of the model"));
    silent(*m_marks);
    m_front = new SilentLabel(tr("FRONT"), m_marks);
    m_back = new SilentLabel(tr("BACK"), m_marks);

    view.addLayer(*this, Rank::BottomView);
    view.keep(*this);
    // What lies over the view, such as the card of a sketch, finds its place after the picture: then the texts may have to make way.
    connect(&view, &Viewport::drawn, this, [this] {
        if (m_shows)
            QMetaObject::invokeMethod(this, &BottomView::follow, Qt::QueuedConnection);
    });
}

BottomView::~BottomView() = default; // m_job waits for its thread

bool BottomView::isFlipped(const render::Camera &camera) {
    return camera.is_upright() && camera.elevation <= -90 + STRAIGHT && std::abs(std::remainder(camera.azimuth, 360)) <= STRAIGHT;
}

bool BottomView::isCurrent() const { return m_ghosts && m_bodies == m_view.scene().bodies(); }

void BottomView::draw(render::View &view, const ViewColours &colours) {
    const bool shows = isFlipped(view.camera) && !m_view.scene().bodies().empty();
    if (shows != m_shows && !m_follows) {
        m_follows = true; // the widgets are not touched while the view paints
        QMetaObject::invokeMethod(this, &BottomView::follow, Qt::QueuedConnection);
    }
    m_shows = shows;
    if (!isCurrent()) { // nor is the memory of bodies kept that are gone
        m_bodies.clear();
        m_ghosts.reset();
        m_outlines.reset();
        m_pockets.reset();
    }
    m_job.cancelIfOutdated(); // so that it stops early
    if (!shows)
        return;
    drawGhosts(view, colours);

    paintTexts(colours);
    m_places = arrange(view);
    const double pixels = m_view.devicePixelRatio();
    const auto put = [&](const std::optional<QRectF> &place, Words words) {
        if (place)
            view.labels.push_back({{std::round(place->x() * pixels), std::round(place->y() * pixels)}, m_texts[words].image});
    };
    put(m_places.front, Front);
    put(m_places.back, Back);
    put(m_places.label, m_places.twoLines ? TwoLines : OneLine);
}

void BottomView::drawGhosts(render::View &view, const ViewColours &colours) {
    const auto bounds = m_view.scene().bounds();
    // In steps, so that the dashes keep their length on the screen without being cut again for every step of a zoom.
    const double unit = view.camera.pixel((bounds->low + bounds->high) * 0.5, view.size) * view.scale;
    if (unit > 0 && std::isfinite(unit))
        find(std::exp2(std::round(std::log2(unit) * 3) / 3));
    for (const bool pockets : {false, true}) {
        if (const auto &lines = pockets ? m_pockets : m_outlines)
            view.layers.push_back({.body = lines, .fill = {0, 0, 0, 0}, .line = colour(colours.edge, pockets ? DASH_STRENGTH : DOT_STRENGTH),
                                   .width = pockets ? DASH_WIDTH : DOT_WIDTH, .over = true});
    }
}

/** Looks for the ghosts of the bodies in the view, or cuts those there are into other dashes; one thing after the other. */
void BottomView::find(double unit) {
    if (m_job.isRunning())
        return; // found() asks for another picture, which comes here again
    const bool isKnown = isCurrent();
    if (isKnown && unit == m_unit)
        return;
    m_job.start({.scene = m_view.scene(), .unit = unit, .ghosts = isKnown ? m_ghosts : nullptr});
}

/** On the thread of the job: the ghosts, unless they are known, and their dashes. */
BottomView::Found BottomView::look(const Wanted &wanted, const JobToken &token) {
    Found found{.ghosts = wanted.ghosts, .outlines = nullptr, .pockets = nullptr};
    try {
        if (!found.ghosts)
            found.ghosts = std::make_shared<const render::Ghosts>(render::find_ghosts(wanted.scene, token.flag()));
        if (token.isCancelled())
            return found;
        found.outlines = render::dashes(found.ghosts->outlines, DOT * wanted.unit, DOT_GAP * wanted.unit);
        found.pockets = render::dashes(found.ghosts->pockets, DASH * wanted.unit, DASH_GAP * wanted.unit);
    } catch (const std::bad_alloc &) { // a model that large is shown without ghosts
        found.ghosts = std::make_shared<const render::Ghosts>();
    }
    return found;
}

/** Keeps what was found in the bodies that the view still has. */
void BottomView::found(const Wanted &wanted, Found result) {
    m_bodies = wanted.scene.bodies();
    m_ghosts = std::move(result.ghosts);
    m_outlines = std::move(result.outlines);
    m_pockets = std::move(result.pockets);
    m_unit = wanted.unit;
    m_view.update();
}

/** Paints the texts again when the theme, the letters or the size of a pixel are others. */
void BottomView::paintTexts(const ViewColours &colours) {
    QFont font = smallFont(m_view.font());
    font.setBold(true);
    const Look look{font, m_view.palette().color(QPalette::WindowText), colours.background, colours.accent, m_view.devicePixelRatio(), interfaceScale()};
    if (look == m_look)
        return;
    m_look = look;
    for (const auto words : {OneLine, TwoLines, Front, Back})
        m_texts[words] = paint(words);
}

/** Paints one: the label in a box, a mark with a rim that keeps it readable over the model. */
BottomView::Text BottomView::paint(Words words) const {
    const bool isMark = words == Front || words == Back;
    QFont font = m_look.font;
    if (isMark)
        font.setLetterSpacing(QFont::AbsoluteSpacing, scaled(1.0));
    QString text = words == Front ? m_front->text() : words == Back ? m_back->text() : m_label->text();
    if (words == TwoLines)
        if (const auto space = text.indexOf(u' '); space > 0)
            text[space] = u'\n';
    const QFontMetricsF metrics(font);
    const QSizeF letters = metrics.size(0, text);
    const double around = isMark ? scaled(2.0) : scaled(4.0), beside = isMark ? scaled(2.0) : scaled(6.0);
    const QSizeF size(std::ceil(letters.width() + 2 * beside), std::ceil(letters.height() + 2 * around));

    QImage picture((size * m_look.pixels).toSize(), QImage::Format_RGBA8888_Premultiplied);
    picture.setDevicePixelRatio(m_look.pixels);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    if (isMark) {
        QPainterPath path;
        path.setFillRule(Qt::WindingFill); // the strokes of some letters overlap
        path.addText(QPointF(beside, around + metrics.ascent()), font, text);
        painter.strokePath(path, QPen(m_look.ground, 2 * around, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.fillPath(path, m_look.accent);
    } else {
        const double line = scaled(1.0);
        painter.setPen(QPen(m_look.accent, line));
        painter.setBrush(m_look.ground);
        painter.drawRoundedRect(QRectF(QPointF(), size).adjusted(line / 2, line / 2, -line / 2, -line / 2), scaled(3.0), scaled(3.0));
        painter.setPen(m_look.text);
        painter.setFont(font);
        painter.drawText(QRectF(QPointF(), size), Qt::AlignCenter, text);
    }
    painter.end();

    auto image = std::make_shared<render::Image>();
    image->width = std::uint32_t(picture.width());
    image->height = std::uint32_t(picture.height());
    for (int y = 0; y < picture.height(); ++y)
        image->pixels.insert(image->pixels.end(), picture.constScanLine(y), picture.constScanLine(y) + picture.width() * 4);
    return {std::move(image), size};
}

/** Finds places that cover neither the cube or the widget with its buttons nor the card of a sketch, nor each other. */
BottomView::Places BottomView::arrange(const render::View &view) const {
    const double pixels = m_view.devicePixelRatio(), apart = scaled(APART), edge = scaled(EDGE);
    const QRectF all(m_view.rect()), room = all.adjusted(apart, apart, -apart, -apart);
    const auto wider = [apart](const QRectF &box) { return box.adjusted(-apart, -apart, apart, apart); };
    std::vector<QRectF> taken;
    double right = all.right();
    if (m_view.corner().isVisibleTo(&m_view)) {
        taken.push_back(wider(m_view.corner().geometry()));
        right = taken.back().left();
    }
    const auto cards = [&]<typename Card>(const QList<Card *> &all) {
        for (const auto *card : all)
            if (card->isVisibleTo(&m_view))
                taken.push_back(wider(card->geometry()));
    };
    cards(m_view.findChildren<SketchClashCard *>());
    cards(m_view.findChildren<RepairCard *>());

    Places places;
    for (const bool two : {false, true}) {
        const QSizeF size = m_texts[two ? TwoLines : OneLine].size;
        const double middle = all.center().x() - size.width() / 2, left = (right - size.width()) / 2, low = all.bottom() - edge - size.height();
        places.label = firstFree({QRectF({middle, edge}, size), QRectF({left, edge}, size), QRectF({middle, low}, size), QRectF({edge, low}, size)},
                                 room, taken);
        places.twoLines = two;
        if (places.label)
            break;
    }
    if (places.label)
        taken.push_back(wider(*places.label));

    // The box of the model in the picture: its front is at the upper side, its back at the lower one.
    const auto bounds = *m_view.scene().bounds();
    double top = std::numeric_limits<double>::infinity(), bottom = -top, from = top, to = -top;
    for (int i = 0; i < 8; ++i) {
        const auto seen = view.camera.project({i & 1 ? bounds.high.x : bounds.low.x, i & 2 ? bounds.high.y : bounds.low.y,
                                               i & 4 ? bounds.high.z : bounds.low.z}, view.size);
        if (view.camera.perspective && seen.depth <= 0)
            return places; // the eye is in the model
        top = std::min(top, seen.at.y / pixels);
        bottom = std::max(bottom, seen.at.y / pixels);
        from = std::min(from, seen.at.x / pixels);
        to = std::max(to, seen.at.x / pixels);
    }
    if (bottom < room.top() || top > room.bottom() || to < room.left() || from > room.right())
        return places; // the model is out of sight
    from = std::max(from, room.left());
    to = std::min(to, room.right());
    for (const bool isFront : {true, false}) {
        const QSizeF size = m_texts[isFront ? Front : Back].size;
        // Outside of the edge, else inside of it, else as near to it as the view has room; in the middle, else to a side.
        std::vector<double> rows;
        const double away = isFront ? 1 : -1, outside = isFront ? top - size.height() : bottom, inside = isFront ? top : bottom - size.height();
        rows = {outside, inside};
        const double first = std::clamp(inside, room.top(), std::max(room.top(), room.bottom() - size.height()));
        for (int step = 0; step < 6; ++step)
            rows.push_back(first + away * step * size.height() / 2);
        std::vector<QRectF> candidates;
        for (const double row : rows)
            for (const double part : {0.5, 0.3, 0.7, 0.1, 0.9})
                candidates.push_back({{std::clamp(from + (to - from) * part - size.width() / 2, room.left(), std::max(room.left(), room.right() - size.width())), row}, size});
        auto &place = isFront ? places.front : places.back;
        place = firstFree(candidates, room, taken);
        if (place)
            taken.push_back(wider(*place));
    }
    return places;
}

/** Lets screen readers know what the picture shows, and draws it again when something has come into the way of a text. */
void BottomView::follow() {
    m_follows = false;
    const bool appears = m_shows && m_label->isHidden();
    const auto show = [](QWidget &widget, const std::optional<QRectF> &place, bool shows) {
        if (place && shows)
            widget.setGeometry(place->toAlignedRect());
        widget.setVisible(place && shows);
    };
    if (m_shows) {
        auto view = m_places; // what is drawn
        if (isFlipped(m_view.camera())) {
            render::View now;
            now.camera = m_view.camera();
            now.size = m_view.pixelSize();
            view = arrange(now);
        }
        if (view != m_places)
            m_view.update();
    }
    m_marks->setGeometry(m_view.rect());
    show(*m_label, m_places.label, m_shows);
    show(*m_front, m_places.front, m_shows);
    show(*m_back, m_places.back, m_shows);
    m_marks->setVisible(m_shows && (m_places.front || m_places.back));
    if (appears && QAccessible::isActive()) {
        QAccessibleAnnouncementEvent event(&m_view, m_label->text());
        QAccessible::updateAccessibility(&event);
    }
}
