#include "section_mode.h"

#include "cut.h"
#include "ghosts.h"
#include "interface_scale.h"
#include "print_meshes.h"
#include "project.h"
#include "region_pick.h"
#include "renderer.h"
#include "scene.h"
#include "screen_part.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QApplication>
#include <QBoxLayout>
#include <QEvent>
#include <QJsonArray>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using Kind = SectionPanel::Plane;

const QString ENTRY = u"view:section"_s;
constexpr int MARGIN = 12; ///< Between the chip and the top of the view, at 100 %.

render::Colour colour(const QColor &c, float alpha) { return {c.redF(), c.greenF(), c.blueF(), alpha}; }

render::Vec3 axisOf(Kind kind) {
    return kind == Kind::Front ? render::Vec3{0, 1, 0} : kind == Kind::Top ? render::Vec3{0, 0, -1} : render::Vec3{-1, 0, 0};
}

/** The way a plane is entered: away from the eye, or as from the view that it is called after when it is seen edge on. */
render::Vec3 awayFrom(const render::Camera &camera, Kind kind) {
    const auto axis = axisOf(kind);
    return render::dot(axis, camera.back()) > 1e-6 ? axis * -1 : axis;
}

render::Size sizeOf(const Viewport &view) { return {double(view.width()), double(view.height())}; }

render::Bounds boundsOf(const Viewport &view) { return view.scene().bounds().value_or(render::ORIGIN_PLANES); }

} // namespace

SectionMode::SectionMode(const ModeHost &host)
    : m_host(host), m_viewport(host.viewport), m_panel(new SectionPanel(host.project)), m_action(new QAction(tr("Section"), this)),
      m_chip(new ViewPill(host.viewport, host.viewport.drawsIntoWindow(), {.line = &ViewColours::accent, .isStrong = true})) {
    setParent(&host.owner);
    host.properties.insertWidget(host.properties.count() - 1, m_panel, 1);
    m_panel->hide();
    m_action->setObjectName(u"viewSection"_s);
    m_action->setToolTip(tr("Cut the view open along a plane, to look inside. The model stays as it is"));
    connect(m_action, &QAction::triggered, this, &SectionMode::open);

    m_chip->setText(tr("Section on"));
    nameScreenPart(*m_chip, QLatin1StringView("SCR-SHELL-07.E6"), tr("Section on"));
    m_chip->setToolTip(tr("Part of the model is hidden. Click to move or close the section"));
    m_chip->hide();
    connect(m_chip, &QAbstractButton::clicked, this, &SectionMode::open);

    connect(m_panel, &SectionPanel::planeChosen, this, &SectionMode::choosePlane);
    connect(m_panel, &SectionPanel::offsetChanged, this, &SectionMode::moveTo);
    connect(m_panel, &SectionPanel::flipped, this, &SectionMode::flip);
    connect(m_panel, &SectionPanel::closed, this, &SectionMode::closeSection);
    connect(m_panel, &SectionPanel::done, this, &SectionMode::closePanel);
    connect(&host.tools, &ToolRegister::activeChanged, this, [this] {
        if (!m_host.tools.active().isEmpty()) // its fields take the place of the panel, and its clicks the view
            closePanel();
    });
    const auto follow = [this] {
        m_action->setEnabled(canStart());
        show(); // the plane may miss the model now, or meet it again
    };
    connect(&host.project, &Project::bodiesChanged, this, follow);
    connect(&host.project, &Project::opened, this, follow);
    follow();
    // The panels over the view close when the window becomes narrow or wide.
    host.onNarrowChanged([this] { m_opened = m_isPanelOpen && m_host.openProperties(true); });
    m_viewport.installEventFilter(this);
    whenScaled(*this, [this] { placeChip(); });
    m_viewport.addLayer(*this, Rank::Section);
    m_viewport.keep(*this);
    join(host.modes);
}

SectionMode::~SectionMode() { delete m_chip; }

bool SectionMode::canStart() const { return !m_viewport.bodies().bodies().empty(); }

void SectionMode::open() {
    if (m_isPanelOpen || (!isOn() && !canStart()))
        return;
    m_host.showModel();
    m_host.tools.endActive();
    m_isPanelOpen = true;
    if (!isOn()) { // the plane most square to the view (E1)
        const auto back = m_viewport.camera().back();
        const std::array sides{std::abs(back.y), std::abs(back.z), std::abs(back.x)};
        standThroughMiddle(Kind(std::ranges::max_element(sides) - sides.begin()));
    }
    m_panel->show();
    m_opened = m_host.openProperties(true);
    show();
    m_panel->startTyping();
    announce();
}

/** Closes the panel; the slice stays, and the chip says so (E5, E6). */
void SectionMode::closePanel() {
    if (!std::exchange(m_isPanelOpen, false))
        return;
    m_waits = m_isCurved = false;
    m_pressed.reset();
    m_held.reset();
    const bool hadKeys = m_panel->isAncestorOf(QApplication::focusWidget());
    m_panel->hide();
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
    if (hadKeys)
        m_viewport.setFocus();
    show();
    announce();
}

void SectionMode::closeSection() {
    m_plane.reset();
    closePanel();
    show();
}

void SectionMode::choosePlane(Kind kind) {
    m_isCurved = false;
    m_waits = kind == Kind::Face;
    if (!m_waits)
        standThroughMiddle(kind);
    show();
    announce(); // the hint
}

void SectionMode::standThroughMiddle(Kind kind) {
    const auto bounds = boundsOf(m_viewport);
    m_plane = Plane{.kind = kind, .start = (bounds.low + bounds.high) * 0.5, .into = awayFrom(m_viewport.camera(), kind)};
}

/** A click while "Pick a face" waits: a flat face becomes the plane; a curved one is refused, and the plane stays (S3). */
void SectionMode::pickFace(const QPointF &at) {
    const auto hit = faceAt(m_viewport, at);
    if (!hit)
        return;
    const auto normal = flatNormal(m_viewport.scene(), hit->item);
    m_isCurved = !normal;
    if (normal) {
        m_waits = false;
        m_plane = Plane{.kind = Kind::Face, .start = hit->point, .into = *normal * -1};
    }
    show();
    announce();
}

void SectionMode::moveTo(double offset) {
    if (!m_plane || m_plane->offset == offset)
        return;
    m_plane->offset = offset;
    show();
}

void SectionMode::flip() {
    if (!m_plane)
        return;
    m_plane->isFlipped = !m_plane->isFlipped;
    show();
}

/** Brings the view, the panel and the chip up to where the plane is. */
void SectionMode::show() {
    if (m_plane)
        m_viewport.setCut(render::Cut::through(m_plane->start + m_plane->into * m_plane->offset, m_plane->isFlipped ? m_plane->into : m_plane->into * -1));
    else
        m_viewport.setCut({});
    m_chip->setVisible(isOn() && !m_isPanelOpen);
    placeChip();
    if (m_plane && m_isPanelOpen) {
        m_arrow.place(m_plane->start, m_plane->into);
        frame();
        // A picked face starts in the plane, where there is nothing in front of it to hide yet.
        const bool isInFace = m_plane->kind == Kind::Face && std::abs(m_plane->offset) < 1e-3;
        const bool misses = !m_viewport.scene().slice() && !isInFace;
        SectionPanel::Shown shown{.plane = m_waits ? Kind::Face : m_plane->kind, .offset = m_plane->offset, .say = {}, .isWrong = m_isCurved || (misses && !m_waits)};
        shown.say = m_isCurved ? tr("Pick a flat face") : m_waits ? tr("Click a flat face of the model") : misses ? tr("The plane doesn't touch the model") : QString();
        if (!shown.say.isEmpty() && shown.say != m_panel->shown().say) {
            QAccessibleAnnouncementEvent event(&m_viewport, shown.say);
            QAccessible::updateAccessibility(&event);
        }
        m_panel->show(shown);
    }
    m_viewport.update();
}

/** Makes the rectangle that stands for the plane: a little larger than the model as the plane sees it. */
void SectionMode::frame() {
    const auto &into = m_plane->into;
    const auto across = render::normalized(render::cross(std::abs(into.z) < 0.9 ? render::Vec3{0, 0, 1} : render::Vec3{1, 0, 0}, into));
    const auto up = render::cross(into, across);
    const auto bounds = boundsOf(m_viewport);
    render::Vec2 low{1e300, 1e300}, high{-1e300, -1e300};
    for (int i = 0; i < 8; ++i) {
        const auto corner = render::Vec3{i & 1 ? bounds.high.x : bounds.low.x, i & 2 ? bounds.high.y : bounds.low.y, i & 4 ? bounds.high.z : bounds.low.z} - m_plane->start;
        const render::Vec2 at{render::dot(corner, across), render::dot(corner, up)};
        low = {std::min(low.x, at.x), std::min(low.y, at.y)};
        high = {std::max(high.x, at.x), std::max(high.y, at.y)};
    }
    const double margin = std::max({high.x - low.x, high.y - low.y, 1.0}) * 0.1;
    // It lies a little behind the plane, so that the cut faces cover it and keep the colour of their body.
    const double behind = margin * (m_plane->isFlipped ? -0.01 : 0.01);
    const auto point = [&](double x, double y, double deep) { return m_plane->start + into * (m_plane->offset + deep) + across * x + up * y; };
    const std::array corners{std::pair(low.x - margin, low.y - margin), std::pair(high.x + margin, low.y - margin), std::pair(high.x + margin, high.y + margin),
                             std::pair(low.x - margin, high.y + margin)};
    QJsonArray triangles;
    for (const int i : {0, 1, 2, 0, 2, 3}) {
        const auto at = point(corners[i].first, corners[i].second, behind);
        for (const double number : {at.x, at.y, at.z})
            triangles.append(number);
    }
    m_fill = print_meshes::surfaceOf(triangles, {}, {});
    render::Lines lines;
    for (int i = 0; i < 4; ++i) {
        const auto &from = corners[i], &to = corners[(i + 1) % 4];
        lines.push_back({point(from.first, from.second, 0), point(to.first, to.second, 0)});
    }
    m_edge = render::dashes(lines, margin * 0.4, margin * 0.25);
}

void SectionMode::draw(render::View &view, const ViewColours &colours) {
    if (!m_isPanelOpen || !m_plane || !m_viewport.cut()) // without the cut it is the picture of the project
        return;
    view.layers.push_back({.body = m_fill, .fill = colour(colours.accent, 0.1F), .line = {}, .width = 1, .over = false});
    view.layers.push_back({.body = m_edge, .fill = {}, .line = colour(colours.accent, 1), .width = 1.5, .over = true});
    const auto text = m_host.project.show(m_plane->offset).text + (m_host.project.units().id == u"mm"_s ? u" mm"_s : u" in"_s);
    m_arrow.draw(view, colours, sizeOf(m_viewport), m_viewport.devicePixelRatio(), m_plane->offset, text, false);
}

bool SectionMode::press(const QMouseEvent &event, bool) {
    if (!m_isPanelOpen || !m_plane || event.button() != Qt::LeftButton || event.modifiers().testFlag(Qt::AltModifier) || m_viewport.modes().isOn() ||
        m_viewport.isOnCorner(event.position()))
        return false;
    const auto size = sizeOf(m_viewport);
    if (m_arrow.isOn(event.position(), m_viewport.camera(), size, m_plane->offset))
        if (const auto at = m_arrow.distanceAt(event.position(), m_viewport.camera(), size)) {
            m_held = *at - m_plane->offset;
            return true;
        }
    if (!m_waits)
        return false; // the view selects what is seen (C6)
    m_pressed = event.position();
    return true;
}

/** The plane follows the arrow, in steps that suit the zoom (I2). */
bool SectionMode::move(const QMouseEvent &event) {
    if (!m_held || !m_plane)
        return m_pressed.has_value();
    const auto size = sizeOf(m_viewport);
    if (const auto at = m_arrow.distanceAt(event.position(), m_viewport.camera(), size)) {
        const double step = ExtrudeArrow::step(m_arrow.pixel(m_viewport.camera(), size), m_host.project.units().id != u"mm"_s);
        moveTo(std::round((*at - *m_held) / step) * step);
    }
    return true;
}

bool SectionMode::release(const QMouseEvent &event) {
    if (std::exchange(m_held, {}))
        return true;
    const auto pressed = std::exchange(m_pressed, {});
    if (m_waits && pressed && QLineF(*pressed, event.position()).length() < QApplication::startDragDistance())
        pickFace(event.position());
    return true;
}

/** Esc is the section's while its panel is open, before an open sketch sees it (I3). */
bool SectionMode::key(QKeyEvent &event) {
    if (!m_isPanelOpen || event.key() != Qt::Key_Escape || event.modifiers())
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress)
        escape();
    return true;
}

bool SectionMode::eventFilter(QObject *watched, QEvent *event) {
    if (watched == &m_viewport && event->type() == QEvent::Resize)
        placeChip();
    return QObject::eventFilter(watched, event);
}

void SectionMode::placeChip() {
    if (!m_chip)
        return;
    m_chip->resize(m_chip->sizeHint());
    m_chip->move((m_viewport.width() - m_chip->width()) / 2, scaled(MARGIN));
    m_chip->raise();
}

std::optional<QString> SectionMode::hint() const {
    if (!m_isPanelOpen)
        return {};
    return m_waits ? tr("Click a flat face to cut along · Esc closes the section") : tr("Drag the arrow, or type an offset");
}

std::optional<QString> SectionMode::name() const {
    if (!m_isPanelOpen)
        return {};
    return tr("Section view");
}

std::optional<QString> SectionMode::properties() const {
    if (!m_isPanelOpen)
        return {};
    return QString();
}

QList<SearchEntry> SectionMode::searchEntries() const {
    if (m_host.project.isClosed())
        return {};
    return {SearchEntry{.id = ENTRY,
                        .name = tr("Section"),
                        .line = tr("Cut the view open along a plane, to look inside"),
                        .otherNames = {tr("Section view"), tr("Cross section"), tr("Slice"), tr("Clip"), tr("Look inside")},
                        .key = {},
                        .place = tr("View"),
                        .picture = {},
                        .reason = canStart() ? QString() : tr("There is no body to cut yet")}};
}

bool SectionMode::useEntry(const QString &id) {
    if (id != ENTRY)
        return false;
    open();
    return true;
}
