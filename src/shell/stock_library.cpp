#include "stock_library.h"

#include <hackcad/hc_api.h>

#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <memory>

StockLibrary::StockLibrary(const Settings &settings, QObject *parent)
    : LibraryShelf(settings, parent), m_jobs(*this, QStringLiteral("cache/space-stock.json"), &readShelf, &hc_change_stock_library) {}

void StockLibrary::readAgain() { m_jobs.readAgain(); }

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
    const auto at = std::ranges::find_if(stocks(), [&](const LibraryStock &stock) { return stock.isKnownAs(id); });
    return at == stocks().end() ? nullptr : &*at;
}

void StockLibrary::saveSizes(Whose whose, const StockFacts &stock, const StockSize &actual) {
    m_jobs.start(whose, {{QStringLiteral("do"), QStringLiteral("save")},
                  {QStringLiteral("id"), stock.id},
                  {QStringLiteral("like"), stock.stock},
                  {QStringLiteral("actual"), stock.wish(actual)}});
}

void StockLibrary::add(Whose whose, const QString &name, const StockFacts &like, const StockSize &actual, bool inInches) {
    m_jobs.start(whose, {{QStringLiteral("do"), QStringLiteral("save")},
                  {QStringLiteral("name"), name},
                  {QStringLiteral("like"), like.stock},
                  {QStringLiteral("unit"), inInches ? QStringLiteral("in") : QStringLiteral("mm")},
                  {QStringLiteral("actual"), like.wish(actual)}});
}

void StockLibrary::remove(Whose whose, const QString &id) {
    m_jobs.start(whose, {{QStringLiteral("do"), QStringLiteral("remove")}, {QStringLiteral("id"), id}});
}
