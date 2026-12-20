#include "step_pictures.h"

#include "interface_scale.h"
#include "theme.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

constexpr float SKETCH_PLANE = 0.12F, SKETCH_FILL = 0.15F; // as a selected sketch in the model (R-SKT-047 C2)
constexpr double SKETCH_LINE = 1.5;                         // units of the desktop: its shapes in a picture

QImage toQt(const render::Image &image) {
    return QImage(image.pixels.data(), int(image.width), int(image.height), int(image.width * 4), QImage::Format_RGBX8888).copy();
}

} // namespace

StepShapes readStepShapes(const QByteArray &view) {
    const auto root = QJsonDocument::fromJson(view).object();
    StepShapes shapes{.part = root.value(u"part").toString(), .steps = {}};
    for (const auto &value : root.value(u"steps").toArray()) {
        const auto one = value.toObject();
        StepShape step{.id = one.value(u"id").toString(),
                       .name = one.value(u"name").toString(),
                       .type = one.value(u"type").toString(),
                       .state = one.value(u"state").toString(),
                       .reason = one.value(u"reason").toString(),
                       .waitsFor = one.value(u"waitsFor").toString(),
                       .key = one.value(u"key").toString().toLatin1(),
                       .bodies = {}};
        for (const auto &bodyValue : one.value(u"bodies").toArray()) {
            const auto body = bodyValue.toObject();
            StepShape::Body read{.id = body.value(u"body").toString(),
                                 .shape = body.value(u"shape").toString().toLatin1(),
                                 .changed = {},
                                 .makers = {},
                                 .mesh = nullptr};
            for (const auto &face : body.value(u"changed").toArray())
                read.changed << face.toInt();
            for (const auto &maker : body.value(u"makers").toArray())
                read.makers << maker.toString();
            step.bodies << read;
        }
        shapes.steps << step;
    }
    return shapes;
}

StepPictures::StepPictures(Project &project, QObject *parent)
    : QObject(parent), m_project(project),
      m_job(
          [](const Input &input, const JobToken &token) {
              auto view = Project::readApart(*input.apart, token.flag());
              if (!view)
                  return StepShapes{};
              auto shapes = readStepShapes(*view);
              auto known = input.known;
              for (auto &step : shapes.steps)
                  for (auto &body : step.bodies) {
                      if (token.isCancelled())
                          return StepShapes{};
                      auto &mesh = known[body.shape];
                      if (!mesh)
                          if (const auto fetched = Project::shapeMesh(body.shape))
                              mesh = std::make_shared<render::Body>(*fetched);
                      body.mesh = mesh;
                  }
              return shapes;
          },
          [this](const Input &input) { return input.part == m_part; }, [this](const Input &, StepShapes shapes) { take(std::move(shapes)); },
          QThread::LowPriority) {
    m_tick.setSingleShot(true);
    m_tick.setInterval(0);
    connect(&m_tick, &QTimer::timeout, this, &StepPictures::drawNext);
    m_reader.setSingleShot(true);
    m_reader.setInterval(0);
    connect(&m_reader, &QTimer::timeout, this, &StepPictures::read);
    connect(&project, &Project::changed, this, &StepPictures::readSoon);
    connect(&project, &Project::opened, this, &StepPictures::readSoon);
    connect(&project, &Project::bodiesChanged, this, &StepPictures::readSoon);
    connect(&project, &Project::rebuildMoved, this, [this] {
        if (m_project.rebuild().isRunning) {
            m_tick.stop(); // nothing is begun while the model is rebuilt (C5)
            return;
        }
        if (m_due)
            readSoon();
        drawSoon();
    });
}

StepPictures::~StepPictures() = default;

void StepPictures::showPart(const QString &part) {
    if (part == m_part)
        return;
    m_part = part;
    m_shapes = {.part = part, .steps = {}};
    emit shapesChanged();
    readSoon();
}

void StepPictures::setShown(bool shown) {
    m_shown = shown;
    drawSoon();
}

void StepPictures::setFirst(const QStringList &steps) {
    m_first = steps;
    drawSoon();
}

void StepPictures::readSoon() {
    m_due = true;
    if (!m_project.rebuild().isRunning && !m_project.rebuildWaits()) // a drag changes the sketch many times a second (R-HIST-016 C3)
        m_reader.start();
}

void StepPictures::read() {
    if (m_project.rebuild().isRunning || m_project.rebuildWaits())
        return; // again when it has ended
    m_due = false;
    if (m_part.isEmpty()) {
        m_job.cancel();
        return;
    }
    QString why;
    auto apart = m_project.queryApart(u"step_shapes"_s, QJsonDocument(QJsonObject{{u"part"_s, m_part}}).toJson(QJsonDocument::Compact), &why);
    if (!apart) {
        qWarning() << "No step shapes:" << why;
        return;
    }
    Input input{.part = m_part, .apart = std::move(apart), .known = {}};
    for (const auto &step : m_shapes.steps)
        for (const auto &body : step.bodies)
            if (body.mesh)
                input.known.emplace(body.shape, body.mesh);
    m_job.start(std::move(input));
}

void StepPictures::take(StepShapes shapes) {
    // The picture each step has now stays on the screen until its new one is drawn (C6).
    for (const auto &step : m_shapes.steps)
        if (const auto *shown = m_cache.object(cacheKey(step, pixels())))
            m_last.insert(step.id, *shown);
    m_shapes = std::move(shapes);
    m_shapes.part = m_part;
    readSketches();
    emit shapesChanged();
    for (const auto &step : m_shapes.steps)
        emit pictureChanged(step.id);
    drawSoon();
}

/** Reads the drawing of each sketch step; the shapes of the steps do not hold it, and their key does not change with it. */
void StepPictures::readSketches() {
    m_sketches.clear();
    for (const auto &one : std::as_const(m_shapes.steps)) {
        if (one.type != u"sketch")
            continue;
        const auto sketch = readSketch(m_project, one.id);
        if (!sketch)
            continue;
        Sketched made{.drawing = drawSketch(*sketch), .hash = {}};
        QCryptographicHash hash(QCryptographicHash::Sha1);
        for (const auto &line : made.drawing.border)
            for (const auto &point : line)
                for (const double value : {point.x, point.y, point.z})
                    hash.addData(QByteArray::number(value, 'g', 12) + ',');
        hash.addData(QJsonDocument(sketch->entities).toJson(QJsonDocument::Compact));
        for (const auto &region : sketch->regions)
            hash.addData(region.name.toUtf8() + ';');
        made.hash = hash.result().toHex().left(16);
        m_sketches.insert(one.id, std::move(made));
    }
}

bool StepPictures::drawable(const StepShape &one) const {
    return one.state != u"not_built" && (!one.bodies.isEmpty() || m_sketches.contains(one.id));
}

const StepShape *StepPictures::step(const QString &id) const {
    const auto found = std::ranges::find(m_shapes.steps, id, &StepShape::id);
    return found == m_shapes.steps.end() ? nullptr : &*found;
}

QSize StepPictures::pixels() const {
    const auto ratio = qApp->devicePixelRatio() * interfaceScale();
    return {qRound(WIDTH * ratio), qRound(HEIGHT * ratio)};
}

std::vector<render::Vec3> StepPictures::corners() const {
    if (m_shapes.steps.isEmpty())
        return {};
    std::optional<render::Bounds> box;
    for (auto step = m_shapes.steps.crbegin(); step != m_shapes.steps.crend() && !box; ++step) // the last step that has a shape
        for (const auto &body : step->bodies)
            if (body.mesh) {
                const auto &[low, high] = body.mesh->bounds;
                if (!box)
                    box = render::Bounds{low, high};
                box->low = {std::min(box->low.x, low.x), std::min(box->low.y, low.y), std::min(box->low.z, low.z)};
                box->high = {std::max(box->high.x, high.x), std::max(box->high.y, high.y), std::max(box->high.z, high.z)};
            }
    if (!box) // no body yet: the sketches
        for (const auto &sketched : m_sketches)
            for (const auto &line : sketched.drawing.border)
                for (const auto &point : line) {
                    if (!box)
                        box = render::Bounds{point, point};
                    box->low = {std::min(box->low.x, point.x), std::min(box->low.y, point.y), std::min(box->low.z, point.z)};
                    box->high = {std::max(box->high.x, point.x), std::max(box->high.y, point.y), std::max(box->high.z, point.z)};
                }
    if (!box)
        return {};
    std::vector<render::Vec3> points;
    for (const int corner : {0, 1, 2, 3, 4, 5, 6, 7})
        points.push_back({corner & 1 ? box->high.x : box->low.x, corner & 2 ? box->high.y : box->low.y, corner & 4 ? box->high.z : box->low.z});
    return points;
}

render::Camera StepPictures::camera(const render::Size &size) const {
    render::Camera camera;
    const auto from = render::direction(render::StandardView::isometric); // front, right and above
    camera.azimuth = from.azimuth;
    camera.elevation = from.elevation;
    camera.perspective = false;
    if (const auto points = corners(); !points.empty())
        camera.fit(points, size);
    return camera;
}

QByteArray StepPictures::cacheKey(const StepShape &step, const QSize &pixels) const {
    const auto colours = viewColours(qApp->palette());
    QByteArray key = step.key + '/' + QByteArray::number(pixels.width()) + 'x' + QByteArray::number(pixels.height());
    for (const auto &point : corners())
        key += '/' + QByteArray::number(point.x) + ',' + QByteArray::number(point.y) + ',' + QByteArray::number(point.z);
    for (const auto &one : {colours.background, colours.face, colours.edge, colours.changedFace, colours.changed})
        key += '/' + one.name(QColor::HexArgb).toLatin1();
    if (const auto sketched = m_sketches.constFind(step.id); sketched != m_sketches.cend()) {
        key += '/' + sketched->hash;
        for (const auto &one : {colours.accent, colours.plane, colours.planeEdge})
            key += '/' + one.name(QColor::HexArgb).toLatin1();
    }
    return key;
}

render::Scene StepPictures::sceneOf(const QString &id) const {
    render::Scene scene;
    if (const auto *one = step(id))
        for (const auto &body : one->bodies)
            if (body.mesh)
                scene.set(body.id.toStdString(), body.mesh);
    return scene;
}

std::vector<render::Item> StepPictures::changedOf(const QString &id) const {
    std::vector<render::Item> items;
    if (const auto *one = step(id))
        for (const auto &body : one->bodies)
            for (const auto face : body.changed)
                items.push_back({body.id.toStdString(), render::Kind::face, std::uint32_t(face)});
    return items;
}

QString StepPictures::makerOf(const QString &id, const render::Item &face) const {
    if (const auto *one = step(id))
        for (const auto &body : one->bodies)
            if (body.id.toStdString() == face.body && face.kind == render::Kind::face && face.number >= 1 && int(face.number) <= body.makers.size())
                return body.makers[int(face.number) - 1];
    return {};
}

std::optional<QImage> StepPictures::render(const StepShape &one, const QSize &pixels, qreal ratio) {
    if (!m_canDraw)
        m_canDraw = m_renderer.start({});
    if (!*m_canDraw)
        return std::nullopt;
    render::View view;
    view.size = {double(pixels.width()), double(pixels.height())};
    view.camera = camera(view.size);
    view.scale = ratio;
    const auto colours = viewColours(qApp->palette());
    // The faces that the step changed are "selected", in the colours of a change (C3).
    view.style = {colour(colours.background), colour(colours.face),       colour(colours.edge),
                  colour(colours.face),       colour(colours.edge),       colour(colours.changedFace),
                  colour(colours.changed),    colour(colours.plane),      colour(colours.planeEdge)};
    view.selected = changedOf(one.id);
    if (const auto sketched = m_sketches.constFind(one.id); sketched != m_sketches.cend()) {
        // Its plane lightly, its regions more lightly in the accent colour, its shapes in the accent colour, as in the model (C9).
        const auto layer = [&view](const std::shared_ptr<const render::Body> &body, render::Colour fill, render::Colour line, double width) {
            if (body)
                view.layers.push_back({.body = body, .fill = fill, .line = line, .width = width, .over = false});
        };
        const auto faint = [](QColor c, float alpha) {
            c.setAlphaF(alpha);
            return colour(c);
        };
        const render::Colour none{.red = 0, .green = 0, .blue = 0, .alpha = 0};
        const auto &drawing = sketched->drawing;
        layer(drawing.plane, faint(colours.plane, SKETCH_PLANE), colour(colours.planeEdge), 1);
        layer(drawing.fills, faint(colours.accent, SKETCH_FILL), none, 1);
        layer(drawing.curves, none, colour(colours.accent), SKETCH_LINE);
    }
    const auto image = m_renderer.picture(sceneOf(one.id), view);
    if (!image)
        return std::nullopt;
    auto picture = toQt(*image);
    picture.setDevicePixelRatio(ratio);
    return picture;
}

StepPictures::Picture StepPictures::picture(const QString &id) const {
    const auto *one = step(id);
    if (!one || one->state == u"not_built")
        return {};
    if (const auto *drawn = m_cache.object(cacheKey(*one, pixels())))
        return {.image = *drawn, .pending = false};
    return {.image = m_last.value(id), .pending = m_shown && m_canDraw.value_or(true) && drawable(*one)};
}

QPixmap StepPictures::draw(const QString &id, const QSize &size, qreal ratio) {
    const auto *one = step(id);
    if (!one || !drawable(*one))
        return {};
    const QSize pixels(qRound(size.width() * ratio), qRound(size.height() * ratio));
    const auto key = cacheKey(*one, pixels);
    if (const auto *drawn = m_cache.object(key))
        return *drawn;
    const auto image = render(*one, pixels, ratio);
    if (!image)
        return {};
    auto picture = QPixmap::fromImage(*image);
    m_cache.insert(key, new QPixmap(picture));
    return picture;
}

void StepPictures::drawSoon() {
    if (m_shown && !m_project.rebuild().isRunning)
        m_tick.start();
}

/** Draws one picture that is missing, those in sight first, and comes back for the next while there is one. */
void StepPictures::drawNext() {
    if (!m_shown || m_project.rebuild().isRunning || m_canDraw == false)
        return;
    const auto size = pixels();
    const StepShape *next = nullptr;
    const auto isMissing = [&](const StepShape *one) {
        return one && drawable(*one) && !m_cache.contains(cacheKey(*one, size));
    };
    for (const auto &id : m_first)
        if (const auto *one = step(id); isMissing(one)) {
            next = one;
            break;
        }
    for (int k = 0; !next && k < m_shapes.steps.size(); ++k)
        if (isMissing(&m_shapes.steps[k]))
            next = &m_shapes.steps[k];
    if (!next)
        return;
    const auto id = next->id;
    const auto image = render(*next, size, qApp->devicePixelRatio() * interfaceScale());
    if (!image)
        return; // no device: the timeline shows names only
    const auto key = cacheKey(*next, size);
    m_cache.insert(key, new QPixmap(QPixmap::fromImage(*image)));
    ++m_drawn;
    m_order << id;
    QStringList same; // steps whose picture is the same one
    for (const auto &one : std::as_const(m_shapes.steps))
        if (drawable(one) && cacheKey(one, size) == key)
            same << one.id;
    for (const auto &one : std::as_const(same)) {
        m_last.remove(one);
        emit pictureChanged(one);
    }
    m_tick.start();
}
