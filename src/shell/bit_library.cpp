#include "bit_library.h"

#include <hackcad/hc_api.h>
#include <hackcad/hc_library.h>

#include <QJsonDocument>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>

using namespace Qt::StringLiterals;

namespace {

/** What hc_load_bits() gives for a `stock_reading`; empty when it refuses, with the reason in hc_last_error() of this thread. */
QJsonObject load(const QJsonObject &reading) {
    const std::unique_ptr<hc_bits, decltype(&hc_free_bits)> bits(hc_load_bits(QJsonDocument(reading).toJson(QJsonDocument::Compact).constData()), &hc_free_bits);
    return bits ? QJsonDocument::fromJson(hc_bits_text(bits.get())).object() : QJsonObject();
}

} // namespace

BitLibrary::BitLibrary(const Settings &settings, QObject *parent)
    : LibraryShelf(settings, parent), m_jobs(*this, u"cache/space-bits.json"_s, &readShelf, &hc_change_bit_library) {}

void BitLibrary::readAgain() { m_jobs.readAgain(); }

BitLibrary::Shelf BitLibrary::readShelf(const Reading &reading) {
    const auto read = load({{u"space"_s, reading.space}, {u"member"_s, reading.member}, {u"cache"_s, reading.cache}, {u"trySpace"_s, reading.trySpace}});
    Shelf shelf;
    if (read.isEmpty()) {
        shelf.problems << QString::fromUtf8(hc_last_error());
        return shelf;
    }
    shelf.bits = read["bits"_L1].toArray();
    shelf.state = read["state"_L1].toString();
    shelf.copied = read["copied"_L1].toString();
    shelf.refused = read["refused"_L1].toString();
    for (const auto &problem : read["problems"_L1].toArray())
        shelf.problems << tr("%1: %2").arg(problem["file"_L1].toString(), problem["reason"_L1].toString());
    return shelf;
}

QJsonObject BitLibrary::find(const QString &id) const {
    for (const auto &bit : bits())
        if (bit["id"_L1].toString() == id)
            return bit.toObject();
    return {};
}

void BitLibrary::save(Whose whose, const QJsonObject &bit) { m_jobs.start(whose, {{u"do"_s, u"save"_s}, {u"bit"_s, bit}}); }

void BitLibrary::remove(Whose whose, const QString &id) { m_jobs.start(whose, {{u"do"_s, u"remove"_s}, {u"id"_s, id}}); }

QStringList starterFlatWidths() {
    std::map<double, QString, std::greater<>> widths;
    for (const auto &bit : load({})["bits"_L1].toArray())
        if (bit["type"_L1].toString() == "flat"_L1)
            widths.emplace(bit["width"_L1].toDouble(), bit["size"_L1].toString());
    QStringList texts;
    for (const auto &[width, text] : widths)
        texts << text;
    return texts;
}
