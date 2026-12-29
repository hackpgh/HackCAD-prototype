#include "bit_library.h"

#include "settings.h"

#include <hackcad/hc_api.h>
#include <hackcad/hc_library.h>

#include <QDir>
#include <QJsonDocument>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** What hc_load_bits() gives for a `stock_reading`; empty when it refuses, with the reason in hc_last_error() of this thread. */
QJsonObject load(const QJsonObject &reading) {
    const std::unique_ptr<hc_bits, decltype(&hc_free_bits)> bits(hc_load_bits(QJsonDocument(reading).toJson(QJsonDocument::Compact).constData()), &hc_free_bits);
    return bits ? QJsonDocument::fromJson(hc_bits_text(bits.get())).object() : QJsonObject();
}

} // namespace

BitLibrary::BitLibrary(const Settings &settings, QObject *parent)
    : QObject(parent), m_settings(settings),
      m_reading([](const Reading &reading, const JobToken &) { return readShelf(reading); },
                [this](const Reading &reading) { return reading == this->reading(reading.trySpace); },
                [this](const Reading &reading, Shelf shelf) {
                    m_shelf = std::move(shelf);
                    if (!reading.trySpace && !reading.space.isEmpty())
                        m_reading.start(this->reading(true)); // the folder of the space may be slow
                    emit read();
                }),
      m_changing(
          [](const QJsonObject &change, const JobToken &) {
              const auto text = QJsonDocument(change).toJson(QJsonDocument::Compact);
              return hc_change_bit_library(text.constData()) == HC_OK ? QString() : QString::fromUtf8(hc_last_error()); // of this thread
          },
          [](const QJsonObject &) { return true; }, // a refusal is said even when another change follows
          [this](const QJsonObject &, const QString &refusal) {
              readAgain();
              emit changed(refusal);
          }) {}

BitLibrary::Reading BitLibrary::reading(bool trySpace) const {
    const auto member = m_settings.memberFolder();
    return {.space = m_settings.spaceFolder(),
            .member = member,
            .cache = member.isEmpty() ? QString() : QDir(member).filePath(u"cache/space-bits.json"_s),
            .trySpace = trySpace};
}

void BitLibrary::readAgain() { m_reading.start(reading(!m_shelf.bits.isEmpty())); }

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
    for (const auto &bit : m_shelf.bits)
        if (bit["id"_L1].toString() == id)
            return bit.toObject();
    return {};
}

QString BitLibrary::folder(Whose whose) const { return whose == Whose::space ? m_settings.spaceFolder() : m_settings.memberFolder(); }

void BitLibrary::start(Whose whose, QJsonObject change) {
    change.insert(u"to"_s, whose == Whose::space ? u"space"_s : u"mine"_s);
    change.insert(u"folder"_s, folder(whose));
    m_changing.start(std::move(change));
}

void BitLibrary::save(Whose whose, const QJsonObject &bit) { start(whose, {{u"do"_s, u"save"_s}, {u"bit"_s, bit}}); }

void BitLibrary::remove(Whose whose, const QString &id) { start(whose, {{u"do"_s, u"remove"_s}, {u"id"_s, id}}); }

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
