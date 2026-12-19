#include "viewport.h"

#include "interface_scale.h"
#include "native_window.h"
#include "screen_part.h"
#include "theme.h"

#include <QAccessible>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QHelpEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QNativeGestureEvent>
#include <QPainter>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

using render::Camera;
using render::Item;
using render::Kind;
using render::StandardView;
using render::Vec2;
using render::Vec3;

constexpr double DEGREES = 0.4;       // per pixel of an orbit
constexpr double ZOOM_PER_STEP = 1.2; // of the mouse wheel
constexpr double TURN_PER_STEP = 15;  // degrees
constexpr double PAN_PER_STEP = 0.1;  // of the height of the view
constexpr double STILL = 4;            // pixels that a hand may shake during a click on the axis widget
constexpr int MARGIN = 12;             // around the corner

Vec2 vec(const QPointF &p) { return {p.x(), p.y()}; }

Vec3 vec(const float *p) { return {p[0], p[1], p[2]}; }

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

QImage toQt(const render::Image &image) {
    return QImage(image.pixels.data(), int(image.width), int(image.height), int(image.width * 4), QImage::Format_RGBX8888).copy();
}

/** Whether the system gives a two-finger drag as such. Elsewhere a trackpad looks like a wheel. */
bool isTwoFingerDrag(const QWheelEvent &event) { return event.phase() != Qt::NoScrollPhase; }

/** The steps of the wheel on the axis that moved: some systems turn the wheel sideways while Shift or Alt is held. */
double stepsOf(const QPointF &angle) { return (std::abs(angle.y()) >= std::abs(angle.x()) ? angle.y() : angle.x()) / 120; }

} // namespace

Viewport::Viewport(Project &project, Selection &selection, QWidget *parent, Without without)
    : QWidget(parent), m_project(project), m_selection(selection), m_renderer(without == Without::Graphics) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E7"), tr("Viewport"));
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    makeControls();
    whenScaled(*this, [this] {
        placeControls();
        update();
    });
    connect(&m_turn, &CameraTurn::moved, this, &Viewport::cameraMoved);
    connect(&selection, &Selection::changed, this, qOverload<>(&QWidget::update));
    connect(&m_project, &Project::opened, this, [this] {
        m_selection.clear(); // the other project may use the same IDs
        m_untouched = true;
    });
    if (without != Without::ProjectBodies)
        connect(&project, &Project::bodiesChanged, this, &Viewport::takeBodies);

    startGraphics(without == Without::Graphics);
    if (without != Without::ProjectBodies)
        takeBodies(QStringList(project.bodies().begin(), project.bodies().end()), {});
    m_camera.perspective = true;
    cameraMoved();
}

Viewport::~Viewport() {
    while (!m_helpers.isEmpty())
        delete m_helpers.takeLast().data(); // while all that they refer to is here
    m_renderer.on_lost({});
}

/** Makes the corner, the message for when nothing can be drawn, and the actions. */
void Viewport::makeControls() {
    struct Entry {
        StandardView view;
        QString text;
        const char *name;
    };
    const Entry entries[] = {{StandardView::front, tr("Front"), "viewFront"},   {StandardView::top, tr("Top"), "viewTop"},
                             {StandardView::right, tr("Right"), "viewRight"},   {StandardView::isometric, tr("Isometric"), "viewIsometric"},
                             {StandardView::back, tr("Back"), "viewBack"},      {StandardView::bottom, tr("Bottom"), "viewBottom"},
                             {StandardView::left, tr("Left"), "viewLeft"}};
    int key = Qt::Key_1;
    for (const auto &[view, text, name] : entries) {
        auto *action = new QAction(text, this);
        action->setObjectName(QLatin1StringView(name));
        action->setShortcut(QKeySequence(key++));
        connect(action, &QAction::triggered, this, [this, view = view] { turnTo(view); });
        m_actions << action;
    }
    auto *separator = new QAction(this);
    separator->setSeparator(true);
    m_perspective = new QAction(tr("Perspective"), this);
    m_perspective->setObjectName(QStringLiteral("viewPerspective"));
    m_perspective->setShortcut(QKeySequence(Qt::Key_O));
    m_perspective->setCheckable(true);
    m_perspective->setChecked(true);
    connect(m_perspective, &QAction::triggered, this, &Viewport::setPerspective);
    auto *fit = new QAction(tr("Zoom to fit"), this);
    fit->setObjectName(QStringLiteral("viewZoomToFit"));
    fit->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Z));
    connect(fit, &QAction::triggered, this, &Viewport::zoomToFit);
    m_actions << separator << m_perspective << fit;

    QList<QAction *> faces; // of the cube
    for (auto *action : std::as_const(m_actions).first(7)) {
        if (action != m_actions[int(StandardView::isometric)])
            faces << action;
    }
    m_corner = new ViewCorner(*this, faces);
    connect(m_corner, &ViewCorner::changed, this, qOverload<>(&QWidget::update));
    connect(&m_corner->axes(), &AxisWidget::chosen, this, qOverload<StandardView>(&Viewport::turnTo));

    const auto &row = m_corner->row();
    m_modes = new ViewModes(row.pan(), row.orbit(), this);
    connect(m_modes, &ViewModes::changed, this, &Viewport::modeChanged);
    connect(&row.projection(), &QAbstractButton::clicked, this, [this] { setPerspective(!m_camera.perspective); });

    m_message = new QWidget(this);
    m_message->setObjectName(QStringLiteral("graphicsMessage"));
    m_message->setAutoFillBackground(true);
    auto *title = new QLabel(tr("HackCAD can't use this computer's graphics"));
    title->setObjectName(QStringLiteral("graphicsTitle"));
    whenScaled(*title, [title] {
        auto large = QApplication::font(title);
        large.setPointSizeF(large.pointSizeF() * 1.4);
        large.setBold(true);
        title->setFont(large);
    });
    m_reason = new QLabel;
    m_reason->setObjectName(QStringLiteral("graphicsReason"));
    m_reason->setWordWrap(true);
    m_reason->setAlignment(Qt::AlignCenter);
    m_reason->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto *copy = new QPushButton(tr("Copy details"));
    copy->setObjectName(QStringLiteral("graphicsCopy"));
    connect(copy, &QPushButton::clicked, this, [this] {
        const auto &problem = m_renderer.problem();
        QApplication::clipboard()->setText(QString::fromStdString(problem.reason + "\n" + problem.details).trimmed());
    });
    auto *layout = new QVBoxLayout(m_message);
    layout->addStretch();
    layout->addWidget(title, 0, Qt::AlignCenter);
    layout->addWidget(m_reason);
    layout->addWidget(copy, 0, Qt::AlignCenter);
    layout->addStretch();
    m_message->hide();
}

/** Starts the renderer: in this widget's own window where there can be one. */
void Viewport::startGraphics(bool withoutDevice) {
    m_renderer.on_lost([this] { // from any thread
        QMetaObject::invokeMethod(this, qOverload<>(&QWidget::update), Qt::QueuedConnection);
    });
    if (hasNativeWindows() && !withoutDevice) {
        // The corner belongs to the picture that the renderer draws, so its own window stays unseen.
        m_corner->setAttribute(Qt::WA_DontShowOnScreen);
        for (QWidget *widget : {static_cast<QWidget *>(this), static_cast<QWidget *>(m_corner)}) {
            widget->setAttribute(Qt::WA_DontCreateNativeAncestors);
            widget->setAttribute(Qt::WA_NativeWindow);
        }
        setAttribute(Qt::WA_PaintOnScreen);
        setAttribute(Qt::WA_NoSystemBackground);
        m_window = nativeWindow(*this);
    }
    if (!m_renderer.start(m_window))
        showProblem();
}

/** Puts the message in the place of the model. Everything around it goes on working. */
void Viewport::showProblem() {
    const auto &problem = m_renderer.problem();
    qWarning().noquote() << "No 3D view:" << QString::fromStdString(problem.reason + " " + problem.details);
    if (drawsIntoWindow()) {
        releaseNativeWindow(m_window);
        m_window = {};
        setAttribute(Qt::WA_PaintOnScreen, false);
        setAttribute(Qt::WA_NoSystemBackground, false);
    }
    m_reason->setText(QString::fromStdString(problem.reason));
    m_modes->set(ViewMode::Select);
    m_corner->hide();
    m_message->setGeometry(rect());
    m_message->show();
    m_message->raise();
    update();
}

QPaintEngine *Viewport::paintEngine() const { return drawsIntoWindow() ? nullptr : QWidget::paintEngine(); }

render::Size Viewport::pixelSize() const {
    return {double(std::lround(width() * devicePixelRatio())), double(std::lround(height() * devicePixelRatio()))};
}

/** Fetches the meshes of the features that changed. */
void Viewport::takeBodies(const QStringList &changed, const QStringList &removed) {
    const bool wasEmpty = m_scene.bodies().empty();
    for (const auto &id : removed)
        m_scene.remove(id.toStdString());
    for (const auto &id : changed) {
        if (const auto mesh = m_project.mesh(id)) // none when it never had a shape
            m_scene.set(id.toStdString(), std::make_shared<render::Body>(*mesh));
    }
    bodiesChanged(wasEmpty);
}

void Viewport::setBody(const QString &id, const hc_mesh *mesh) {
    const bool wasEmpty = m_scene.bodies().empty();
    if (mesh)
        m_scene.set(id.toStdString(), std::make_shared<render::Body>(*mesh));
    else
        m_scene.remove(id.toStdString());
    bodiesChanged(wasEmpty);
}

void Viewport::setBodies(const render::Scene &scene) {
    const bool wasEmpty = m_scene.bodies().empty();
    m_scene = scene;
    bodiesChanged(wasEmpty);
}

/** Drops what is gone from the selection, and frames a first body. */
void Viewport::bodiesChanged(bool wasEmpty) {
    auto items = m_selection.items();
    // A step without a body of its own, a sketch or one joined into another's, stays selected while it exists (R-SKT-047 C1, R-VIEW-018)
    const auto isStep = [this](const Item &item) {
        return item.kind == render::Kind::body && std::ranges::any_of(m_project.parts(), [&](const Project::Part &part) {
                   return std::ranges::any_of(part.features, [&](const Project::Feature &feature) {
                       return feature.id.toStdString() == item.body;
                   });
               });
    };
    std::erase_if(items, [&](const Item &item) { return !m_scene.has(item) && !isStep(item); });
    m_selection.set(std::move(items));
    if (m_hovered && !m_scene.has(*m_hovered)) {
        m_hovered.reset();
        emit hoverChanged();
    }
    m_hit.reset(); // where it was may be gone
    m_clicked.reset();
    if (wasEmpty && !m_scene.bodies().empty())
        m_untouched = true;
    if (m_untouched)
        fitAtOnce();
    update();
}

void Viewport::setShowsBodies(bool shows) {
    if (std::exchange(m_showsBodies, shows) == shows)
        return;
    m_hit.reset();
    m_clicked.reset();
    if (std::exchange(m_hovered, std::nullopt))
        emit hoverChanged();
    update();
}

Vec3 Viewport::modelCentre() const {
    const auto bounds = m_scene.bounds().value_or(render::ORIGIN_PLANES);
    return (bounds.low + bounds.high) * 0.5;
}

/**
 * The point of the model under the pointer, which a drag keeps there or turns around; its centre when there is none. Just beside
 * the model, an edge or a corner in reach counts: who aims at it would see it slide away at the depth of the centre.
 */
Vec3 Viewport::pivotAt(const QPointF &at) const {
    if (const auto point = scene().surface(m_camera, viewSize(), vec(at)))
        return *point;
    if (const auto beside = scene().pick(m_camera, viewSize(), vec(at), scaled(render::Scene::REACH)))
        return m_camera.unproject(vec(at), beside->point, viewSize());
    return modelCentre();
}

std::vector<Vec3> Viewport::pointsToFit() const {
    std::vector<Vec3> points;
    const auto add_body = [&](const render::Body &body) {
        for (const auto &vertex : body.vertices)
            points.push_back(vec(vertex.position));
    };
    for (const Item &item : m_selection.items()) {
        const auto *body = m_scene.find(item.body);
        if (!body || !m_scene.has(item))
            continue;
        if (item.kind == Kind::body)
            add_body(*body);
        if (item.kind == Kind::vertex)
            points.push_back(body->corners[item.number - 1]);
        if (item.kind == Kind::face) {
            const auto range = body->faces[item.number];
            for (auto i = range.first; i < range.first + range.count; ++i)
                points.push_back(vec(body->vertices[body->triangles[i]].position));
        }
        if (item.kind == Kind::edge) {
            const auto range = body->edges[item.number];
            for (auto i = range.first; i < range.first + range.count; ++i) {
                points.push_back(vec(body->segments[i].from));
                points.push_back(vec(body->segments[i].to));
            }
        }
    }
    if (!points.empty())
        return points;
    for (const auto &[id, body] : m_scene.bodies())
        add_body(*body);
    if (points.empty()) {
        constexpr double R = render::ORIGIN_PLANES.high.x;
        for (const double a : {-R, R})
            for (const double b : {-R, R})
                points.insert(points.end(), {{0, a, b}, {a, 0, b}, {a, b, 0}});
    }
    return points;
}

void Viewport::fitAtOnce() {
    m_turn.stop();
    m_camera.fit(pointsToFit(), viewSize());
    cameraMoved();
}

void Viewport::zoomToFit() {
    const auto points = pointsToFrame();
    Camera to = m_turn.target();
    if (points.size() == 1) // nothing to fill the view with: only bring it to the middle
        to.centre = points.front();
    else
        to.fit(points, viewSize());
    m_untouched = false;
    m_turn.goTo(to);
}

void Viewport::setPerspective(bool on) {
    m_turn.stop();
    m_camera.set_perspective(on, modelCentre());
    m_untouched = false;
    cameraMoved();
}

void Viewport::setProjectionKey(bool on) {
    m_perspective->setShortcut(on ? QKeySequence(Qt::Key_O) : QKeySequence());
    corner().row().setProjectionKey(on);
}

void Viewport::setCamera(const Camera &camera) {
    m_turn.stop();
    m_camera = camera;
    m_untouched = false;
    cameraMoved();
}

void Viewport::setPlace(const Place &place) {
    setCamera(place.camera);
    m_untouched = place.untouched;
    if (m_untouched)
        fitAtOnce();
}

void Viewport::turnTo(StandardView view) {
    turnTo(render::direction(view));
    announce(tr("%1 view").arg(m_actions[int(view)]->text()));
}

void Viewport::turnTo(const render::Direction &direction) {
    Camera to = m_turn.target();
    to.turn_to(direction, modelCentre());
    m_untouched = false;
    m_turn.goTo(to, m_camera.is_upright() ? std::nullopt : std::optional(modelCentre()));
}

void Viewport::goTo(const Place &place) {
    m_untouched = place.untouched;
    m_turn.goTo(place.camera, m_camera.is_upright() && place.camera.is_upright() ? std::nullopt : std::optional(modelCentre()));
}

/** Brings the controls and the picture in line with the camera. */
void Viewport::cameraMoved() {
    m_corner->setCamera(m_camera);
    m_perspective->setChecked(m_camera.perspective);
    m_corner->row().showProjection(m_camera.perspective);
    update();
    emit cameraChanged();
}

void Viewport::announce(const QString &text) {
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
}

/** Whether a press at a place is for the view cube or the axis widget, or for the buttons under it. */
bool Viewport::isOnCorner(const QPointF &at) const { return m_corner->isVisibleTo(this) && m_corner->contains(m_corner->mapFromParent(at)); }

/** Highlights what is under a place, or nothing. */
void Viewport::hoverAt(const std::optional<QPointF> &at) {
    m_corner->hover(at ? std::optional(m_corner->mapFromParent(*at)) : std::nullopt);
    showPointer();
    const auto place = at && !isOnCorner(*at) && !m_modes->isOn() ? at : std::nullopt;
    m_hit = place ? scene().pick(m_camera, viewSize(), vec(*place), scaled(render::Scene::REACH)) : std::nullopt;
    m_layers.hover(place);
    const auto now = m_hit ? std::optional(m_hit->item) : std::nullopt;
    if (now == m_hovered)
        return;
    m_hovered = now;
    emit hoverChanged();
    update();
}

/** Begins or ends what a button does: a drag that is going on stops, and nothing is lit. */
void Viewport::modeChanged() {
    if (std::exchange(m_drag, Drag::None) == Drag::Box)
        update(); // without the box
    hoverAt(std::nullopt);
}

/** Shows by the pointer what a drag from here does. */
void Viewport::showPointer() {
    const bool drags = m_drag == Drag::Pan || m_drag == Drag::Orbit;
    if (!m_modes->isOn() || (!drags && m_corner->isHovered()))
        return unsetCursor();
    if (m_drag == Drag::Pan)
        setCursor(Qt::ClosedHandCursor);
    else if (m_drag == Drag::Orbit || m_modes->mode() == ViewMode::Orbit)
        setCursor(ViewModes::orbitCursor());
    else
        setCursor(Qt::OpenHandCursor);
}

/** Starts what the pointer does from the place where the button was pressed. */
void Viewport::startDrag(Drag drag) {
    m_corner->row().cancel(); // a button that another mouse button holds
    m_drag = drag;
    m_last = m_pressed;
    if (drag == Drag::Orbit || drag == Drag::Pan) {
        m_turn.stop();
        m_pivot = pivotAt(m_pressed);
    }
    hoverAt(std::nullopt);
}

/** Begins what a press on something in the corner does; false when there is nothing at that place. */
bool Viewport::pressCorner(const QPointF &at) {
    if (!isOnCorner(at))
        return false;
    hoverAt(at);
    if (m_corner->row().press(m_corner->row().mapFrom(this, at))) {
        m_drag = Drag::Button;
        return true;
    }
    m_drag = m_corner->shown() == CornerWidget::Axes ? Drag::Ball : Drag::None;
    const auto direction = m_corner->directionAt(m_corner->mapFromParent(at));
    if (!direction)
        return true;
    for (int i = 0; i < 7; ++i) {
        const auto standard = render::direction(StandardView(i));
        if (standard.azimuth == direction->azimuth && standard.elevation == direction->elevation) {
            turnTo(StandardView(i));
            return true;
        }
    }
    turnTo(*direction); // a corner
    return true;
}

void Viewport::mousePressEvent(QMouseEvent *event) {
    m_pressed = m_last = event->position();
    const auto middle = middleDragMove(event->modifiers(), m_navigation) == CameraMove::Pan ? Drag::Pan : Drag::Orbit;
    if (event->button() == Qt::MiddleButton) {
        startDrag(middle);
    } else if (event->button() == Qt::LeftButton) {
        if (pressCorner(m_pressed))
            return;
        const bool alt = event->modifiers().testFlag(Qt::AltModifier);
        if (m_modes->isOn()) // there are no clicks then, so the drag begins at once
            return startDrag(alt || m_modes->mode() == ViewMode::Pan ? Drag::Pan : Drag::Orbit);
        hoverAt(m_pressed); // so that what is selected is what is lit
        m_drag = Drag::Click; // Option pans, also with Shift; Shift draws a box; a plain drag orbits
        m_clickBecomes = alt ? Drag::Pan : event->modifiers().testFlag(Qt::ShiftModifier) ? Drag::Box : Drag::Orbit;
    } else {
        QWidget::mousePressEvent(event);
    }
}

void Viewport::mouseMoveEvent(QMouseEvent *event) {
    const auto at = event->position();
    if (m_drag == Drag::Click && (at - m_pressed).manhattanLength() >= QApplication::startDragDistance())
        startDrag(m_clickBecomes);
    if (m_drag == Drag::Ball && QLineF(m_pressed, at).length() >= STILL) {
        m_holdsRim = m_corner->axes().isRim(m_corner->axes().mapFrom(this, m_pressed));
        m_drag = Drag::Roll; // from the place of the press, so that nothing of the way is lost
        m_turn.stop();
    }
    const auto &axes = m_corner->axes();
    const auto onAxes = [&](const QPointF &place) { return axes.mapFrom(this, place); };
    switch (m_drag) {
    case Drag::None:
        hoverAt(at);
        break;
    case Drag::Orbit:
        m_untouched = false;
        m_turn.orbit(m_pivot, (m_last.x() - at.x()) * DEGREES, (at.y() - m_last.y()) * DEGREES);
        break;
    case Drag::Pan:
        m_camera.pan(m_pivot, vec(m_last), vec(at), viewSize());
        m_untouched = false;
        cameraMoved();
        break;
    case Drag::Roll:
        m_camera.roll_ball(AxisWidget::onBall(onAxes(m_last)), AxisWidget::onBall(onAxes(at)), m_holdsRim, m_camera.centre);
        m_untouched = false;
        cameraMoved();
        break;
    case Drag::Button:
        m_corner->row().drag(m_corner->row().mapFrom(this, at));
        break;
    case Drag::Click:
        break;
    case Drag::Ball:
        return; // m_last stays at the press
    case Drag::Box:
        update();
        break;
    }
    m_last = at;
}

void Viewport::mouseReleaseEvent(QMouseEvent *event) {
    const auto drag = std::exchange(m_drag, Drag::None);
    const auto at = event->position();
    const bool shift = event->modifiers().testFlag(Qt::ShiftModifier);
    const auto select = [&](const std::vector<Item> &items) {
        if (shift)
            m_selection.toggle(items);
        else
            m_selection.set(items);
    };
    if (drag == Drag::Click && !m_layers.click(m_pressed)) {
        m_clicked = m_hit;
        if (m_hovered)
            select({*m_hovered});
        else if (!shift && !m_layers.keepsSelection())
            m_selection.clear();
    }
    if (drag == Drag::Button)
        m_corner->row().release(m_corner->row().mapFrom(this, at));
    if (drag == Drag::Ball) {
        if (const auto view = m_corner->axes().ballAt(m_corner->axes().mapFrom(this, m_pressed)))
            turnTo(*view);
    }
    if (drag == Drag::Box) {
        const render::Rectangle area{{std::min(m_pressed.x(), at.x()), std::min(m_pressed.y(), at.y())},
                                     {std::max(m_pressed.x(), at.x()), std::max(m_pressed.y(), at.y())}};
        const auto items = scene().inside(m_camera, viewSize(), area, at.x() < m_pressed.x());
        if (!items.empty() || !m_layers.keepsSelection())
            m_selection.set(items); // Shift draws the box, so it replaces the selection
        update(); // without the box
    }
    hoverAt(at);
}

void Viewport::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || m_modes->isOn() || isOnCorner(event->position()))
        return mousePressEvent(event); // quick clicks in the corner all count, and so do quick drags
    m_drag = Drag::None; // the release that follows selects nothing
    hoverAt(event->position());
    if (!m_hovered)
        return;
    std::vector<Item> items{*m_hovered};
    if (m_hovered->kind == Kind::edge)
        items = scene().chain(*m_hovered);
    if (m_hovered->kind == Kind::face)
        items = {{m_hovered->body, Kind::body, 0}};
    m_selection.set(std::move(items));
}

void Viewport::leaveEvent(QEvent *) { hoverAt(std::nullopt); }

/** Zooms so that what is under a place stays there. */
void Viewport::zoomAt(const QPointF &at, double factor) {
    m_turn.stop();
    m_untouched = false;
    m_camera.zoom(scene().surface(m_camera, viewSize(), vec(at)).value_or(m_camera.unproject(vec(at), m_camera.centre, viewSize())), factor);
    cameraMoved();
}

void Viewport::wheelEvent(QWheelEvent *event) {
    event->accept();
    const bool fingers = isTwoFingerDrag(*event);
    const auto phase = event->phase();
    // One gesture does one thing until it has run out, whatever happens to the keys meanwhile. Qt may tell the end of the touch
    // before the momentum.
    if (!fingers || phase == Qt::ScrollBegin || (m_scrollEnded && phase != Qt::ScrollMomentum)) {
        m_scrollMove = scrollMove(event->modifiers());
        m_scrollPlain = m_scrollMove == CameraMove::Zoom;
        m_scrollPivot.reset();
    }
    m_scrollEnded = !fingers || phase == Qt::ScrollEnd;

    const auto at = event->position();
    const QPointF angle = event->angleDelta();
    const QPointF pixels = event->hasPixelDelta() ? QPointF(event->pixelDelta()) : angle / 2;
    if (angle.isNull() && pixels.isNull())
        return; // a gesture begins or ends
    if (m_scrollPlain) { // with no key held, up or down zooms and sideways pans: a wheel step by step, two fingers by how they begin
        m_scrollMove = plainScrollMove(angle.x(), angle.y());
        m_scrollPlain = !fingers;
    }
    if (m_scrollMove == CameraMove::Zoom) {
        zoomAt(at, std::pow(ZOOM_PER_STEP, angle.y() / 120));
        return hoverAt(at);
    }
    m_untouched = false;
    if (m_scrollMove == CameraMove::Pan)
        m_turn.stop();
    if (!m_scrollPivot)
        m_scrollPivot = pivotAt(at);
    const auto step = m_scrollPlain ? QPointF(angle.x() / 120 * PAN_PER_STEP * width(), 0) : angle / 120 * PAN_PER_STEP * height();
    if (m_scrollMove == CameraMove::Pan)
        m_camera.pan(*m_scrollPivot, vec(at), vec(at + (fingers ? pixels : step)), viewSize());
    else if (fingers)
        m_turn.orbit(*m_scrollPivot, -pixels.x() * DEGREES, pixels.y() * DEGREES);
    else
        m_turn.orbit(*m_scrollPivot, -stepsOf(angle) * TURN_PER_STEP, 0);
    cameraMoved();
    hoverAt(at);
    if (m_drag == Drag::None && event->modifiers().testFlag(Qt::AltModifier)) {
        // QMenuBar takes the keyboard when Alt is released, unless the mouse was used meanwhile; a wheel does not count for it.
        QMouseEvent used(QEvent::MouseMove, at, event->globalPosition(), Qt::NoButton, Qt::NoButton, event->modifiers());
        QApplication::sendEvent(this, &used);
    }
}

bool Viewport::event(QEvent *event) {
    if (m_layers.take(*event))
        return true;
    if (event->type() == QEvent::NativeGesture) {
        const auto &gesture = *static_cast<QNativeGestureEvent *>(event);
        if (gesture.gestureType() == Qt::ZoomNativeGesture) {
            zoomAt(gesture.position(), std::max(0.1, 1 + gesture.value()));
            return true;
        }
    }
    if (event->type() == QEvent::DevicePixelRatioChange) {
        m_corner->forgetPicture();
        if (drawsIntoWindow())
            fitNativeWindow(m_window, *this);
        update();
    }
    if (event->type() == QEvent::ToolTip) {
        const auto at = static_cast<QHelpEvent *>(event)->pos();
        if (m_corner->isVisibleTo(this) && m_corner->row().showToolTipAt(m_corner->row().mapFrom(this, QPointF(at))))
            return true;
    }
    return QWidget::event(event);
}

void Viewport::keyPressEvent(QKeyEvent *event) {
    if (event->key() != Qt::Key_Escape)
        return QWidget::keyPressEvent(event);
    if (m_modes->isOn()) {
        m_modes->set(ViewMode::Select);
    } else if (!cancelDrag()) {
        m_selection.clear();
    }
}

bool Viewport::cancelDrag() {
    if (m_drag != Drag::Box && m_drag != Drag::Click && m_drag != Drag::Ball && m_drag != Drag::Button)
        return false;
    m_corner->row().cancel();
    m_drag = Drag::None;
    update();
    return true;
}

void Viewport::changeEvent(QEvent *event) {
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        m_corner->forgetPicture();
    }
    QWidget::changeEvent(event);
}

/** Puts the corner in the upper right, and keeps the view large enough for it. */
void Viewport::placeControls() {
    const int margin = scaled(MARGIN);
    m_corner->move(width() - margin - m_corner->width(), margin);
    setMinimumSize(scaled(QSize(200, 150)).expandedTo(m_corner->size() + QSize(2 * margin, 2 * margin)));
}

void Viewport::resizeEvent(QResizeEvent *) {
    placeControls();
    m_message->setGeometry(rect());
    if (drawsIntoWindow())
        fitNativeWindow(m_window, *this);
    if (m_untouched)
        fitAtOnce();
}

/** The rectangle of a drag: with a solid line from left to right, dashed when it also takes what it crosses. */
void Viewport::addBox(render::View &view) const {
    const double pixels = devicePixelRatio(), scale = pixels * interfaceScale();
    // On whole pixels: a line between two rows would come out in half its colour on both.
    const auto whole = [pixels](const QPointF &at) { return Vec2{std::round(at.x() * pixels), std::round(at.y() * pixels)}; };
    const Vec2 from = whole(m_pressed), to = whole(m_last);
    const double line_width = std::max(1.0, std::round(scale));
    const double left = std::min(from.x, to.x), right = std::max(from.x, to.x), top = std::min(from.y, to.y),
                 bottom = std::max(from.y, to.y);
    auto line = view.style.selected_edge, fill = line;
    fill.alpha = 0.12F;
    view.areas.push_back({{{left, top}, {right, bottom}}, fill});
    const bool dashed = to.x < from.x;
    const double dash = dashed ? std::round(6 * scale) : 1e9, step = dashed ? std::round(10 * scale) : 1e9;
    for (double x = left; x < right; x += step) {
        for (const double y : {top, bottom})
            view.areas.push_back({{{x, y}, {std::min(x + dash, right), y + line_width}}, line});
    }
    for (double y = top; y < bottom; y += step) {
        for (const double x : {left, right})
            view.areas.push_back({{{x, y}, {x + line_width, std::min(y + dash, bottom)}}, line});
    }
}

render::View Viewport::view() {
    render::View view;
    view.camera = m_camera;
    view.size = pixelSize();
    view.scale = devicePixelRatio() * interfaceScale(); // how thick lines are
    const auto colours = viewColours(palette());
    view.style = {colour(colours.background), colour(colours.face), colour(colours.edge), colour(colours.hoverFace),
                  colour(colours.hoverEdge), colour(colours.accentFace), colour(colours.accent), colour(colours.plane), colour(colours.planeEdge)};
    view.hovered = m_hovered;
    view.selected = m_selection.items();
    view.origin_planes = m_scene.bodies().empty();
    m_layers.draw(view, colours);
    if (m_drag == Drag::Box)
        addBox(view);
    if (!drawsIntoWindow())
        return view; // Qt puts the corner over the picture
    view.labels.push_back({vec(QPointF(m_corner->pos())) * devicePixelRatio(), m_corner->picture()});
    return view;
}

void Viewport::paintEvent(QPaintEvent *) {
    if (m_message->isVisibleTo(this))
        return;
    const auto view = this->view();
    if (!drawsIntoWindow()) {
        const auto image = m_renderer.picture(scene(), view);
        if (!image)
            return showProblem();
        auto picture = toQt(*image);
        picture.setDevicePixelRatio(devicePixelRatio());
        QPainter(this).drawImage(QPointF(), picture);
        emit drawn();
        return;
    }

    if (m_renderer.draw(scene(), view)) {
        emit drawn();
        return;
    }
    if (m_renderer.device())
        QTimer::singleShot(50, this, qOverload<>(&QWidget::update)); // the window is not ready: try again soon
    else
        showProblem();
}

QImage Viewport::capture() {
    if (!drawsIntoWindow())
        return offScreen();
    render::Image image;
    return m_renderer.draw(scene(), view(), &image) ? toQt(image) : QImage();
}

QImage Viewport::offScreen() {
    const auto image = m_renderer.picture(scene(), view());
    return image ? toQt(*image) : QImage();
}
