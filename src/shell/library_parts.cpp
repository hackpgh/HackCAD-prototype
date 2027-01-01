#include "library_parts.h"

#include "scene.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPointF>
#include <QPolygonF>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;

QStringList texts(const QJsonArray &array) {
    QStringList list;
    for (const auto &value : array)
        list << value.toString();
    return list;
}

QList<QPointF> points(const QJsonArray &array) {
    QList<QPointF> list;
    for (const auto &value : array)
        list << QPointF(value[0].toDouble(), value[1].toDouble());
    return list;
}

/** A point seen from the front, the right and above: across, up and towards the eye. */
struct Seen {
    double x, y, depth;
};

Seen see(const float *point) {
    const double x = point[0], y = point[1], z = point[2];
    static const double across = 1 / std::sqrt(2.0), up = 1 / std::sqrt(6.0), toward = 1 / std::sqrt(3.0);
    return {(x + y) * across, (-x + y + 2 * z) * up, (x - y + z) * toward};
}

/** The triangles of a mesh, nearest last, each in its shade of the colour. */
QImage draw(const hc_mesh &mesh, QSize pixels, const QColor &colour) {
    std::vector<Seen> seen;
    seen.reserve(mesh.point_count);
    double left = 1e300, right = -1e300, bottom = 1e300, top = -1e300;
    for (std::size_t i = 0; i < mesh.point_count; ++i) {
        seen.push_back(see(mesh.positions + 3 * i));
        left = std::min(left, seen.back().x);
        right = std::max(right, seen.back().x);
        bottom = std::min(bottom, seen.back().y);
        top = std::max(top, seen.back().y);
    }
    if (seen.empty() || right <= left || top <= bottom)
        return {};
    const double margin = 2, scale = std::min((pixels.width() - 2 * margin) / (right - left), (pixels.height() - 2 * margin) / (top - bottom));
    const double offsetX = (pixels.width() - (right - left) * scale) / 2, offsetY = (pixels.height() - (top - bottom) * scale) / 2;

    struct Face {
        std::array<std::uint32_t, 3> points;
        double depth, light;
    };
    std::vector<Face> faces;
    static const double lightX = 0.3, lightY = -0.55, lightZ = 0.78; // from the front, the right and above
    for (std::size_t t = 0; t < mesh.triangle_count; ++t) {
        const auto *corner = mesh.triangles + 3 * t;
        if (corner[0] >= mesh.point_count || corner[1] >= mesh.point_count || corner[2] >= mesh.point_count)
            continue;
        const float *a = mesh.positions + 3 * corner[0], *b = mesh.positions + 3 * corner[1], *c = mesh.positions + 3 * corner[2];
        const double ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
        const double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
        const double length = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (length <= 0 || nx - ny + nz <= 0) // flat, or facing away
            continue;
        const double lit = std::max(0.0, (nx * lightX + ny * lightY + nz * lightZ) / length);
        faces.push_back({{corner[0], corner[1], corner[2]},
                         (seen[corner[0]].depth + seen[corner[1]].depth + seen[corner[2]].depth) / 3, 0.5 + 0.5 * lit});
    }
    std::stable_sort(faces.begin(), faces.end(), [](const Face &a, const Face &b) { return a.depth < b.depth; });

    QImage image(pixels, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    for (const auto &face : faces) {
        QPolygonF corners;
        for (const auto point : face.points)
            corners << QPointF(offsetX + (seen[point].x - left) * scale, offsetY + (top - seen[point].y) * scale);
        const QColor shade = QColor::fromRgbF(static_cast<float>(colour.redF() * face.light), static_cast<float>(colour.greenF() * face.light),
                                              static_cast<float>(colour.blueF() * face.light));
        painter.setPen(QPen(shade, 0)); // closes the seams between triangles
        painter.setBrush(shade);
        painter.drawPolygon(corners);
    }
    return image;
}

} // namespace

LibraryParts::LibraryParts(const QString &spaceFolder, const QString &memberFolder)
    : LibraryParts(hc_load_library(spaceFolder.toUtf8().constData(), memberFolder.toUtf8().constData())) {}

LibraryParts::LibraryParts(const Reading &reading)
    : LibraryParts(hc_read_library(QJsonDocument(QJsonObject{{u"space"_s, reading.space},
                                                             {u"member"_s, reading.member},
                                                             {u"cache"_s, reading.cache},
                                                             {u"who"_s, reading.who},
                                                             {u"trySpace"_s, reading.trySpace},
                                                             {u"patienceMs"_s, reading.patienceMs}})
                                       .toJson(QJsonDocument::Compact)
                                       .constData())) {}

std::shared_ptr<const LibraryParts> LibraryParts::requestParts() const {
    return std::shared_ptr<const LibraryParts>(new LibraryParts(hc_request_library(m_library.get())));
}

LibraryParts::LibraryParts(hc_library *library) : m_library(library) {
    const auto json = QJsonDocument::fromJson(hc_library_text(m_library.get())).object();
    for (const auto &value : json[QLatin1String("parts")].toArray()) {
        const auto one = value.toObject();
        const auto text = [&](const char *key) { return one[QLatin1String(key)].toString(); };
        const auto router = one[QLatin1String("router")].toObject();
        m_parts << Part{.id = text("id"),
                        .name = text("name"),
                        .version = text("version"),
                        .shelf = text("shelf"),
                        .origin = text("origin"),
                        .source = text("source"),
                        .standard = text("standard"),
                        .shownSize = text("shownSize"),
                        .owner = text("owner"),
                        .mode = text("mode"),
                        .process = text("process"),
                        .tags = texts(one[QLatin1String("tags")].toArray()),
                        .sizes = texts(one[QLatin1String("sizes")].toArray()),
                        .sourceStated = one[QLatin1String("sourceStated")].toBool(),
                        .bought = one[QLatin1String("bought")].toBool(),
                        .machine = one[QLatin1String("machine")].toBool(),
                        .mount = one[QLatin1String("mount")].toBool(),
                        .foot = one.contains(QLatin1String("foot")) ? std::optional(one[QLatin1String("foot")].toDouble()) : std::nullopt,
                        .isModule = one.contains(QLatin1String("boardVersion")),
                        .boardVersion = one[QLatin1String("boardVersion")].toString(),
                        .spring = one[QLatin1String("spring")].toObject(),
                        .screw = router[QLatin1String("screw")].toString(),
                        .hole = router[QLatin1String("hole")].toDouble(),
                        .opening = router[QLatin1String("opening")].toDouble(),
                        .holes = points(router[QLatin1String("holes")].toArray())};
    }
    for (const auto &value : json[QLatin1String("problems")].toArray()) {
        const auto one = value.toObject();
        m_problems << Problem{one[QLatin1String("file")].toString(), one[QLatin1String("reason")].toString()};
    }
    if (!m_library)
        m_problems << Problem{QString(), QString::fromUtf8(hc_last_error())};
    const auto space = json[QLatin1String("space")].toObject();
    if (space.isEmpty())
        return;
    m_space.state = space[QLatin1String("state")].toString();
    m_space.admin = space[QLatin1String("admin")].toBool();
    m_space.askForApproval = space[QLatin1String("askForApproval")].toBool();
    m_space.mayPublish = space[QLatin1String("mayPublish")].toBool();
    for (const auto &value : space[QLatin1String("suggestions")].toArray()) {
        const auto one = value.toObject();
        const auto text = [&](const char *key) { return one[QLatin1String(key)].toString(); };
        m_space.suggestions << Suggestion{.part = text("part"),
                                          .number = text("number"),
                                          .author = text("author"),
                                          .date = text("date"),
                                          .text = text("text"),
                                          .copy = one[QLatin1String("copy")].toBool()};
    }
    for (const auto &value : space[QLatin1String("requests")].toArray()) {
        const auto one = value.toObject();
        const auto text = [&](const char *key) { return one[QLatin1String(key)].toString(); };
        Request request{.id = text("id"), .name = text("name"), .owner = text("owner"), .sent = text("sent"), .state = text("state"),
                        .reason = text("reason"), .fault = text("fault"), .changes = {}};
        for (const auto &row : one[QLatin1String("changes")].toArray()) {
            const auto change = row.toObject();
            request.changes << Change{change[QLatin1String("what")].toString(), change[QLatin1String("old")].toString(),
                                      change[QLatin1String("new")].toString()};
        }
        m_space.requests << request;
    }
    const auto earlier = space[QLatin1String("earlier")].toObject();
    for (auto at = earlier.begin(); at != earlier.end(); ++at)
        m_space.earlier.insert(at.key(), texts(at.value().toArray()));
}

const LibraryParts::Part *LibraryParts::part(const QString &id) const {
    const auto found = std::ranges::find(m_parts, id, &Part::id);
    return found == m_parts.end() ? nullptr : &*found;
}

QStringList LibraryParts::search(const QString &text, const QStringList &shownShelves) const {
    const char *found = nullptr;
    const auto shelves = QJsonDocument(QJsonArray::fromStringList(shownShelves)).toJson(QJsonDocument::Compact);
    if (!m_library || hc_search_library(m_library.get(), text.toUtf8().constData(), shelves.constData(), &found) != HC_OK)
        return {};
    return texts(QJsonDocument::fromJson(found).array());
}

QList<LibraryParts::Setting> LibraryParts::settings(const QString &id, const QString &size) const {
    QList<Setting> list;
    const auto details = detailsOf(id, size);
    for (const bool isLocked : {false, true})
        for (const auto &value : details[QLatin1String(isLocked ? "locked" : "settings")].toArray()) {
            const auto one = value.toObject();
            list << Setting{.name = one[QLatin1String("name")].toString(), .text = one[QLatin1String("text")].toString(), .isLocked = isLocked};
        }
    return list;
}

QString LibraryParts::file(const QString &id) const { return detailsOf(id, {})[QLatin1String("partFile")].toString(); }

QJsonObject LibraryParts::detailsOf(const QString &id, const QString &size) const {
    const char *details = nullptr;
    if (!m_library || hc_library_details(m_library.get(), id.toUtf8().constData(), size.toUtf8().constData(), &details) != HC_OK)
        return {};
    return QJsonDocument::fromJson(details).object();
}

QImage LibraryParts::picture(const QString &id, const QString &size, QSize pixels, const QColor &colour) const {
    const hc_mesh *mesh = nullptr;
    if (!m_library || hc_library_mesh(m_library.get(), id.toUtf8().constData(), size.toUtf8().constData(), 0.05, 12, &mesh) != HC_OK || !mesh)
        return {};
    auto image = draw(*mesh, pixels, colour);
    hc_free_mesh(mesh);
    return image;
}

std::shared_ptr<const render::Body> LibraryParts::body(const QString &id, const QString &size) const {
    const hc_mesh *mesh = nullptr;
    if (!m_library || hc_library_mesh(m_library.get(), id.toUtf8().constData(), size.toUtf8().constData(), 0.05, 12, &mesh) != HC_OK || !mesh)
        return nullptr;
    auto body = std::make_shared<const render::Body>(*mesh);
    hc_free_mesh(mesh);
    return body;
}
