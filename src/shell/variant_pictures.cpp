#include "variant_pictures.h"

#include "interface_scale.h"
#include "render_image.h"
#include "theme.h"

#include <QApplication>
#include <QDebug>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

render::Colour colour(const QColor &c) { return {c.redF(), c.greenF(), c.blueF(), c.alphaF()}; }

} // namespace

std::optional<render::Bounds> VariantShape::bounds() const {
    std::optional<render::Bounds> box;
    for (const auto &body : bodies) {
        if (!body.mesh)
            continue;
        const auto &[low, high] = body.mesh->bounds;
        if (!box)
            box = render::Bounds{low, high};
        box->low = {std::min(box->low.x, low.x), std::min(box->low.y, low.y), std::min(box->low.z, low.z)};
        box->high = {std::max(box->high.x, high.x), std::max(box->high.y, high.y), std::max(box->high.z, high.z)};
    }
    return box;
}

QList<VariantShape> readVariantShapes(const QByteArray &view) {
    QList<VariantShape> shapes;
    for (const auto &value : QJsonDocument::fromJson(view).object().value(u"variants").toArray()) {
        const auto one = value.toObject();
        VariantShape shape{.id = one.value(u"id").toString(),
                           .name = one.value(u"name").toString(),
                           .ok = one.value(u"ok").toBool(),
                           .reason = one.value(u"reason").toString(),
                           .bodies = {}};
        for (const auto &bodyValue : one.value(u"bodies").toArray()) {
            const auto body = bodyValue.toObject();
            shape.bodies << VariantShape::Body{.id = body.value(u"body").toString(),
                                               .shape = body.value(u"shape").toString().toLatin1(),
                                               .failed = body.value(u"failed").toBool(),
                                               .mesh = nullptr};
        }
        shapes << shape;
    }
    return shapes;
}

VariantPictures::VariantPictures(Project &project, QObject *parent)
    : QObject(parent), m_project(project),
      m_job(
          [](const Input &input, const JobToken &token) {
              auto view = Project::readApart(*input.apart, token.flag());
              if (!view)
                  return QList<VariantShape>{};
              auto shapes = readVariantShapes(*view);
              auto known = input.known;
              for (auto &shape : shapes)
                  for (auto &body : shape.bodies) {
                      if (token.isCancelled())
                          return QList<VariantShape>{};
                      auto &mesh = known[body.shape];
                      if (!mesh)
                          if (const auto fetched = Project::shapeMesh(body.shape))
                              mesh = std::make_shared<render::Body>(*fetched);
                      body.mesh = mesh;
                  }
              return shapes;
          },
          [this](const Input &) { return m_wanted; }, [this](const Input &, QList<VariantShape> shapes) { take(std::move(shapes)); },
          QThread::LowPriority) {
    m_tick.setSingleShot(true);
    m_tick.setInterval(0);
    connect(&m_tick, &QTimer::timeout, this, &VariantPictures::drawNext);
    m_reader.setSingleShot(true);
    m_reader.setInterval(0);
    connect(&m_reader, &QTimer::timeout, this, &VariantPictures::read);
    connect(&project, &Project::changed, this, &VariantPictures::readSoon);
    connect(&project, &Project::opened, this, &VariantPictures::readSoon);
    connect(&project, &Project::rebuildMoved, this, [this] {
        if (m_project.rebuild().isRunning) {
            m_tick.stop(); // the model's own rebuild comes first (C5)
            return;
        }
        if (m_due)
            readSoon();
        drawSoon();
    });
}

VariantPictures::~VariantPictures() = default;

void VariantPictures::setWanted(bool wanted) {
    if (wanted == m_wanted)
        return;
    m_wanted = wanted;
    if (wanted)
        readSoon();
    else
        m_job.cancel();
}

void VariantPictures::readSoon() {
    m_due = true;
    if (m_wanted && !m_project.rebuild().isRunning && !m_project.rebuildWaits())
        m_reader.start();
}

void VariantPictures::read() {
    if (!m_wanted || m_project.rebuild().isRunning || m_project.rebuildWaits())
        return; // again when it has ended, or when it is wanted
    m_due = false;
    QString why;
    auto apart = m_project.queryApart(u"variant_shapes"_s, "{}", &why);
    if (!apart) {
        qWarning() << "No variant shapes:" << why;
        return;
    }
    Input input{.apart = std::move(apart), .known = {}};
    for (const auto &shape : std::as_const(m_shapes))
        for (const auto &body : shape.bodies)
            if (body.mesh)
                input.known.emplace(body.shape, body.mesh);
    m_job.start(std::move(input));
}

void VariantPictures::take(QList<VariantShape> shapes) {
    m_shapes = std::move(shapes);
    emit shapesChanged();
    drawSoon();
}

const VariantShape *VariantPictures::shape(const QString &id) const {
    const auto found = std::ranges::find(m_shapes, id, &VariantShape::id);
    return found == m_shapes.end() ? nullptr : &*found;
}

QSize VariantPictures::pixels() const {
    const auto ratio = qApp->devicePixelRatio() * interfaceScale();
    return {qRound(WIDTH * ratio), qRound(HEIGHT * ratio)};
}

/** Different whenever the picture would be: the shapes, which failed, the size and the colours. */
QByteArray VariantPictures::cacheKey(const VariantShape &shape) const {
    const auto colours = viewColours(qApp->palette());
    const auto size = pixels();
    QByteArray key = QByteArray::number(size.width()) + 'x' + QByteArray::number(size.height());
    for (const auto &body : shape.bodies)
        key += '/' + body.shape + (body.failed ? "!" : "");
    for (const auto &one : {colours.background, colours.face, colours.edge, colours.ghostFailed})
        key += '/' + one.name(QColor::HexArgb).toLatin1();
    return key;
}

QPixmap VariantPictures::picture(const QString &id) const {
    const auto *one = shape(id);
    if (!one)
        return {};
    const auto *drawn = m_cache.object(cacheKey(*one));
    return drawn ? *drawn : QPixmap();
}

bool VariantPictures::isPending(const QString &id) const {
    const auto *one = shape(id);
    if (!one)
        return m_wanted && m_canDraw.value_or(true); // not built yet
    return m_canDraw.value_or(true) && one->bounds() && !m_cache.contains(cacheKey(*one));
}

void VariantPictures::drawSoon() {
    if (m_wanted && !m_project.rebuild().isRunning)
        m_tick.start();
}

/** Draws one picture that is missing, and comes back for the next while there is one. */
void VariantPictures::drawNext() {
    if (!m_wanted || m_project.rebuild().isRunning || m_canDraw == false)
        return;
    const auto next = std::ranges::find_if(m_shapes, [this](const VariantShape &one) { return one.bounds() && !m_cache.contains(cacheKey(one)); });
    if (next == m_shapes.end())
        return;
    if (!m_canDraw)
        m_canDraw = m_renderer.start({});
    if (!*m_canDraw)
        return; // no device: the rows show names only
    const auto size = pixels();
    const auto ratio = qApp->devicePixelRatio() * interfaceScale();
    const auto colours = viewColours(qApp->palette());
    render::View view;
    view.size = {double(size.width()), double(size.height())};
    const auto from = render::direction(render::StandardView::isometric); // as the pictures of the history (C4)
    view.camera.azimuth = from.azimuth;
    view.camera.elevation = from.elevation;
    view.camera.perspective = false;
    view.camera.fit(cornersOf(*next->bounds()), view.size);
    view.scale = ratio;
    view.style = {colour(colours.background), colour(colours.face),  colour(colours.edge),
                  colour(colours.face),       colour(colours.edge),  colour(colours.accentFace),
                  colour(colours.accent),     colour(colours.plane), colour(colours.planeEdge)};
    render::Scene scene;
    for (const auto &body : next->bodies)
        if (body.mesh) {
            scene.set(body.id.toStdString(), body.mesh);
            if (body.failed) // its last good steps, in red (C8)
                view.colours[body.id.toStdString()] = colour(colours.ghostFailed);
        }
    const auto image = m_renderer.picture(scene, view);
    if (!image)
        return;
    auto picture = qtImage(*image);
    picture.setDevicePixelRatio(ratio);
    m_cache.insert(cacheKey(*next), new QPixmap(QPixmap::fromImage(picture)));
    ++m_drawn;
    emit pictureChanged(next->id);
    m_tick.start();
}
