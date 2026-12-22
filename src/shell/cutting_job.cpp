#include "cutting_job.h"

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>

#include <memory>

using Qt::StringLiterals::operator""_s;

namespace {

QPointF pointOf(const QJsonArray &values) { return values.size() >= 2 ? QPointF(values[0].toDouble(), values[1].toDouble()) : QPointF(); }

QPolygonF polygonOf(const QJsonArray &values) {
    QPolygonF result;
    for (qsizetype i = 0; i + 1 < values.size(); i += 2)
        result << QPointF(values[i].toDouble(), values[i + 1].toDouble());
    return result;
}

QList<QStringList> keyGroups(const QJsonArray &values) {
    QList<QStringList> result;
    for (const auto &group : values) {
        QStringList keys;
        for (const auto &key : group.toArray())
            keys << key.toString();
        result << keys;
    }
    return result;
}

QString lastError() { return QString::fromUtf8(hc_last_error()); }

} // namespace

CutProfiles loadCutProfiles(const QString &spaceFolder) {
    const std::unique_ptr<hc_cut_profiles, decltype(&hc_free_cut_profiles)> loaded(
        hc_load_cut_profiles(spaceFolder.isEmpty() ? nullptr : spaceFolder.toUtf8().constData()), &hc_free_cut_profiles);
    const auto all = QJsonDocument::fromJson(QByteArray(hc_cut_profiles_text(loaded.get()))).object();
    CutProfiles result;
    for (const auto &value : all[u"profiles"].toArray()) {
        const auto profile = value.toObject();
        result.profiles << CutProfile{.id = profile[u"id"].toString(),
                                      .name = profile[u"name"].toString(),
                                      .format = profile[u"format"].toString(),
                                      .owner = profile[u"owner"].toString(),
                                      .kerf = profile[u"kerf"].toDouble(),
                                      .layers = profile[u"layers"].toObject()};
    }
    for (const auto &value : all[u"problems"].toArray())
        result.problems << QStringLiteral("%1: %2").arg(QFileInfo(value[u"file"].toString()).fileName(), value[u"reason"].toString());
    result.reached = all[u"reached"].toBool(true);
    return result;
}

const CutContour *CutReport::contour(const QString &key) const {
    for (const auto &each : contours)
        if (each.key == key)
            return &each;
    return nullptr;
}

QByteArray CutOptions::json() const {
    QJsonObject chosen;
    for (auto each = operations.cbegin(); each != operations.cend(); ++each)
        chosen[each.key()] = each.value();
    QJsonObject result{{u"kerf"_s, kerf}, {u"operations"_s, chosen}};
    if (!path.isEmpty()) {
        result[u"format"_s] = format;
        result[u"layers"_s] = layers;
        result[u"path"_s] = path;
        result[u"openConfirmed"_s] = openConfirmed;
        if (format == QLatin1String("dxf")) {
            result[u"version"_s] = version;
            result[u"polylines"_s] = polylines;
        }
    }
    return QJsonDocument(result).toJson(QJsonDocument::Compact);
}

CutReport checkCutting(hc_cutting &taken, const CutOptions &options) {
    CutReport result;
    const char *text = nullptr;
    if (hc_check_cutting(&taken, options.json().constData(), &text) != HC_OK) {
        result.problem = lastError();
        return result;
    }
    const auto report = QJsonDocument::fromJson(QByteArray(text)).object();
    for (const auto &value : report[u"contours"].toArray()) {
        const auto contour = value.toObject();
        result.contours << CutContour{.key = contour[u"key"].toString(),
                                      .name = contour[u"name"].toString(),
                                      .role = contour[u"role"].toString(),
                                      .proposed = contour[u"proposed"].toString(),
                                      .operation = contour[u"operation"].toString(),
                                      .closed = contour[u"closed"].toBool(),
                                      .points = polygonOf(contour[u"points"].toArray()),
                                      .cut = polygonOf(contour[u"cut"].toArray())};
    }
    result.closed = report[u"closed"].toInt();
    result.open = report[u"open"].toInt();
    for (const auto &value : report[u"gaps"].toArray())
        result.gaps << CutGap{.index = value[u"index"].toInt(),
                              .size = value[u"size"].toDouble(),
                              .from = pointOf(value[u"from"].toArray()),
                              .to = pointOf(value[u"to"].toArray())};
    result.duplicates = keyGroups(report[u"duplicates"].toArray());
    result.crossings = keyGroups(report[u"crossings"].toArray());
    for (const auto &value : report[u"troubles"].toArray())
        result.troubles << CutTrouble{.contour = value[u"contour"].toString(),
                                      .reason = value[u"reason"].toString(),
                                      .width = value[u"width"].toDouble()};
    const auto box = report[u"box"].toObject();
    result.box = QRectF(box[u"left"].toDouble(), box[u"bottom"].toDouble(), box[u"width"].toDouble(), box[u"height"].toDouble());
    return result;
}

QString closeCuttingGaps(hc_cutting &taken, const QList<int> &gaps) {
    QJsonArray indices;
    for (const int gap : gaps)
        indices.append(gap);
    const auto request = QJsonDocument(QJsonObject{{u"gaps"_s, indices}}).toJson(QJsonDocument::Compact);
    return hc_close_cutting_gaps(&taken, request.constData()) == HC_OK ? QString() : lastError();
}

QString writeCutting(hc_cutting &taken, const CutOptions &options) {
    return hc_write_cutting(&taken, options.json().constData()) == HC_OK ? QString() : lastError();
}
