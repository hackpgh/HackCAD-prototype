#include "stock_library.h"

#include "settings.h"

#include <hackcad/hc_api.h>

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <memory>
#include <utility>

StockLibrary::StockLibrary(const Settings &settings, QObject *parent)
    : QObject(parent), m_settings(settings),
      m_reading([](const Reading &reading, const JobToken &) { return readShelf(reading); },
                [this](const Reading &reading) { return reading == this->reading(reading.trySpace); },
                [this](const Reading &reading, Shelf shelf) {
                    m_shelf = std::move(shelf);
                    if (!reading.trySpace && !reading.space.isEmpty())
                        m_reading.start(this->reading(true)); // the folder of the space may be slow (R-LIB-007 C4)
                    emit read();
                }),
      m_changing(
          [](const QJsonObject &change, const JobToken &) {
              const auto text = QJsonDocument(change).toJson(QJsonDocument::Compact);
              return hc_change_stock_library(text.constData()) == HC_OK ? QString() : QString::fromUtf8(hc_last_error()); // of this thread
          },
          [](const QJsonObject &) { return true; }, // a refusal is said even when another change follows
          [this](const QJsonObject &, const QString &refusal) {
              readAgain();
              emit changed(refusal);
          }) {}

StockLibrary::Reading StockLibrary::reading(bool trySpace) const {
    const auto member = m_settings.memberFolder();
    return {.space = m_settings.spaceFolder(),
            .member = member,
            .cache = member.isEmpty() ? QString() : QDir(member).filePath(QStringLiteral("cache/space-stock.json")),
            .trySpace = trySpace};
}

void StockLibrary::readAgain() { m_reading.start(reading(!m_shelf.stocks.isEmpty())); }

StockLibrary::Shelf StockLibrary::readShelf(const Reading &reading) {
    const QJsonObject asked{{QStringLiteral("space"), reading.space},
                            {QStringLiteral("member"), reading.member},
                            {QStringLiteral("cache"), reading.cache},
                            {QStringLiteral("trySpace"), reading.trySpace}};
    const std::unique_ptr<hc_stock, decltype(&hc_free_stock)> stock(hc_load_stock(QJsonDocument(asked).toJson(QJsonDocument::Compact).constData()),
                                                                   &hc_free_stock);
    Shelf shelf;
    if (!stock) {
        shelf.problems << QString::fromUtf8(hc_last_error());
        return shelf;
    }
    const auto read = QJsonDocument::fromJson(hc_stock_text(stock.get())).object();
    for (const auto &one : read[QLatin1StringView("stocks")].toArray())
        shelf.stocks << LibraryStock::from(one.toObject());
    for (const auto &problem : read[QLatin1StringView("problems")].toArray())
        shelf.problems << tr("%1: %2").arg(problem[QLatin1StringView("file")].toString(), problem[QLatin1StringView("reason")].toString());
    shelf.refused = read[QLatin1StringView("refused")].toString();
    return shelf;
}

const LibraryStock *StockLibrary::find(const QString &id) const {
    const auto at = std::ranges::find_if(m_shelf.stocks, [&](const LibraryStock &stock) { return stock.isKnownAs(id); });
    return at == m_shelf.stocks.end() ? nullptr : &*at;
}

QString StockLibrary::folder(Whose whose) const { return whose == Whose::space ? m_settings.spaceFolder() : m_settings.memberFolder(); }

void StockLibrary::start(Whose whose, QJsonObject change) {
    change.insert(QStringLiteral("to"), whose == Whose::space ? QStringLiteral("space") : QStringLiteral("mine"));
    change.insert(QStringLiteral("folder"), folder(whose));
    m_changing.start(std::move(change));
}

void StockLibrary::saveSizes(Whose whose, const StockFacts &stock, const StockSize &actual) {
    start(whose, {{QStringLiteral("do"), QStringLiteral("save")},
                  {QStringLiteral("id"), stock.id},
                  {QStringLiteral("like"), stock.stock},
                  {QStringLiteral("actual"), stock.wish(actual)}});
}

void StockLibrary::add(Whose whose, const QString &name, const StockFacts &like, const StockSize &actual, bool inInches) {
    start(whose, {{QStringLiteral("do"), QStringLiteral("save")},
                  {QStringLiteral("name"), name},
                  {QStringLiteral("like"), like.stock},
                  {QStringLiteral("unit"), inInches ? QStringLiteral("in") : QStringLiteral("mm")},
                  {QStringLiteral("actual"), like.wish(actual)}});
}

void StockLibrary::remove(Whose whose, const QString &id) {
    start(whose, {{QStringLiteral("do"), QStringLiteral("remove")}, {QStringLiteral("id"), id}});
}
