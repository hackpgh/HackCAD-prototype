#include "viewport.h"

#include "interface_scale.h"
#include "native_window.h"
#include "screen_part.h"
#include "render_image.h"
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
#include <cstddef>
#include <iterator>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace viewport_names;

constexpr int MARGIN = 12;             // around the corner

Vec2 vec(const QPointF &p) { return {p.x(), p.y()}; }

Vec3 vec(const float *p) { return {p[0], p[1], p[2]}; }

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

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
    m_settle.setSingleShot(true);
    m_settle.setInterval(SETTLE_MS);
    connect(&m_settle, &QTimer::timeout, this, qOverload<>(&QWidget::update)); // with the full meshes
    connect(&selection, &Selection::changed, this, [this] {
        lookThrough();
        update();
    });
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
    m_settle.stop(); // it has not moved yet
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
    dress(m_scene);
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
    std::erase_if(items, [&](const Item &item) { return !framed().has(item) && !isStep(item); });
    m_selection.set(std::move(items));
    filter();
    forgetPicks();
    if (wasEmpty && !framed().bodies().empty())
        m_untouched = true;
    if (m_untouched)
        fitAtOnce();
    update();
}

std::optional<render::Vec3> Viewport::meshPointAt(const QPointF &at) const {
    std::optional<render::Vec3> best;
    double nearest = 0;
    for (const auto &id : m_snapBodies) {
        const auto point = scene().nearest_point(id, m_camera, viewSize(), vec(at), scaled(render::Scene::REACH));
        if (!point)
            continue;
        const auto seen = m_camera.project(*point, viewSize()).at;
        const double away = std::hypot(seen.x - at.x(), seen.y - at.y());
        if (best && away >= nearest)
            continue;
        best = point;
        nearest = away;
    }
    return best;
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

void Viewport::setStandIn(std::optional<render::Scene> scene) {
    m_standIn = std::move(scene);
    if (m_standIn)
        dress(*m_standIn);
    filter();
    forgetPicks();
    update();
}

void Viewport::setOwnScene(std::optional<render::Scene> scene) {
    const auto ids = [this] {
        std::vector<std::string> found;
        for (const auto &one : framed().bodies())
            found.push_back(one.first);
        return found;
    };
    const auto before = ids();
    m_ownScene = std::move(scene);
    if (m_ownScene)
        dress(*m_ownScene);
    filter();
    forgetPicks();
    if (m_untouched && ids() != before) // what only moved stays where the member sees it
        fitAtOnce();
    update();
}

void Viewport::setHidden(std::set<std::string> bodies) {
    if (bodies == m_hidden)
        return;
    m_hidden = std::move(bodies);
    filter();
    forgetPicks();
    update();
}

void Viewport::setCut(const std::optional<render::Cut> &cut) {
    if (cut == m_cut)
        return;
    m_cut = cut;
    dressAll();
    forgetPicks();
    if (std::exchange(m_hovered, std::nullopt)) // it may be on the hidden side now; the next move of the pointer says
        emit hoverChanged();
    update();
}

void Viewport::setDisplay(render::Display display) {
    if (std::exchange(m_display, display) == display)
        return;
    lookThrough();
    m_hit.reset(); // the next move of the pointer says
    if (std::exchange(m_hovered, std::nullopt))
        emit hoverChanged();
    update();
}

void Viewport::setInFront(std::set<std::string> bodies) {
    if (bodies == m_inFront)
        return;
    m_inFront = std::move(bodies);
    lookThrough();
    update();
}

/** Works out what is seen through, from the display, the selection and what is in front of it, and tells the scenes. */
void Viewport::lookThrough() {
    render::SeenThrough seen{.all = m_display == render::Display::xray || m_display == render::Display::wireframe, .faint = {}, .behind = {}};
    if (!seen.all && !m_inFront.empty()) {
        for (const auto &item : m_selection.items())
            seen.behind.insert(item.body);
        if (!seen.behind.empty())
            std::ranges::set_difference(m_inFront, seen.behind, std::inserter(seen.faint, seen.faint.end()));
    }
    if (seen == m_seen)
        return;
    m_seen = std::move(seen);
    m_clicks = {};
    dressAll();
}

/** Gives a scene the plane, and what is seen through. */
void Viewport::dress(render::Scene &scene) const {
    scene.set_cut(m_cut);
    scene.set_seen_through(m_seen);
}

/** Gives them to every scene. */
void Viewport::dressAll() {
    dress(m_scene);
    for (auto *shown : {&m_standIn, &m_ownScene})
        if (*shown)
            dress(**shown);
    filter();
}

/** Makes the scene without what is hidden again. */
void Viewport::filter() {
    m_shown.clear();
    if (m_hidden.empty())
        return;
    m_shown = unfiltered();
    for (const auto &id : m_hidden)
        m_shown.remove(id);
}

/** Forgets where the pointer was on the model, which may be gone, and what it was on when that is no longer shown. */
void Viewport::forgetPicks() {
    m_hit.reset();
    m_clicked.reset();
    if (m_hovered && !scene().has(*m_hovered)) {
        m_hovered.reset();
        emit hoverChanged();
    }
}

Vec3 Viewport::modelCentre() const {
    const auto bounds = framed().bounds().value_or(render::ORIGIN_PLANES);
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
    const auto add_body = [&](const render::Placed &body) {
        for (const auto &vertex : body->vertices)
            points.push_back(body.at.point(vec(vertex.position)));
    };
    for (const Item &item : m_selection.items()) {
        const auto found = framed().bodies().find(item.body);
        if (found == framed().bodies().end() || !framed().has(item))
            continue;
        const auto &body = found->second;
        if (item.kind == Kind::body)
            add_body(body);
        if (item.kind == Kind::vertex)
            points.push_back(body.at.point(body->corners[item.number - 1]));
        if (item.kind == Kind::face) {
            const auto range = body->faces[item.number];
            for (auto i = range.first; i < range.first + range.count; ++i)
                points.push_back(body.at.point(vec(body->vertices[body->triangles[i]].position)));
        }
        if (item.kind == Kind::edge) {
            const auto range = body->edges[item.number];
            for (auto i = range.first; i < range.first + range.count; ++i) {
                points.push_back(body.at.point(vec(body->segments[i].from)));
                points.push_back(body.at.point(vec(body->segments[i].to)));
            }
        }
    }
    if (!points.empty())
        return points;
    // Among many bodies the boxes around them tell where the model ends nearly as well, without a look at millions of points.
    constexpr std::size_t MANY = 50;
    const bool isLarge = framed().bodies().size() > MANY;
    for (const auto &[id, body] : framed().bodies()) {
        if (m_hidden.contains(id))
            continue;
        if (isLarge)
            std::ranges::copy(render::corners_of(body), std::back_inserter(points));
        else
            add_body(body);
    }
    if (points.empty()) {
        constexpr double R = render::ORIGIN_PLANES.high.x;
        for (const double a : {-R, R})
            for (const double b : {-R, R})
                points.insert(points.end(), {{0, a, b}, {a, 0, b}, {a, b, 0}});
    }
    return points;
}

void Viewport::fitAtOnce() {
    m_camera = m_turn.target(); // a turn on its way, as after a sketch, arrives instead of ending half way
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
    m_settle.start();
    update();
    emit cameraChanged();
}

void Viewport::announce(const QString &text) {
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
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
    view.moving = m_settle.isActive();
    view.size = pixelSize();
    view.scale = devicePixelRatio() * interfaceScale(); // how thick lines are
    const auto colours = viewColours(palette());
    view.style = {colour(colours.background), colour(colours.face), colour(colours.edge), colour(colours.hoverFace),
                  colour(colours.hoverEdge), colour(colours.accentFace), colour(colours.accent), colour(colours.plane), colour(colours.planeEdge)};
    view.hovered = m_hovered;
    view.selected = m_selection.items();
    view.display = m_display;
    view.in_front = m_seen.faint;
    view.origin_planes = framed().bodies().empty();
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
        auto picture = qtImage(*image);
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
    return m_renderer.draw(scene(), view(), &image) ? qtImage(image) : QImage();
}

QImage Viewport::offScreen() {
    const auto image = m_renderer.picture(scene(), view());
    return image ? qtImage(*image) : QImage();
}

QImage Viewport::wholePicture() {
    const auto cut = std::exchange(m_cut, std::nullopt);
    const auto display = std::exchange(m_display, render::Display::shaded_edges);
    const auto seen = std::exchange(m_seen, {});
    dressAll();
    auto picture = offScreen();
    m_cut = cut;
    m_display = display;
    m_seen = seen;
    dressAll();
    return picture;
}
