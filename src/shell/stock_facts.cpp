#include "stock_facts.h"

#include "project.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

QString textIn(const QJsonObject &read, QLatin1StringView field) { return read[field].toString(); }

} // namespace

StockSize StockSize::from(const QJsonObject &sizes) {
    return {.thickness = sizes[QLatin1StringView("thickness")].toDouble(),
            .width = sizes[QLatin1StringView("width")].toDouble(),
            .length = sizes[QLatin1StringView("length")].toDouble(),
            .wall = sizes[QLatin1StringView("wall")].toDouble()};
}

QJsonObject StockFacts::wish(const StockSize &sizes) const {
    QJsonObject wish{{u"thickness"_s, sizes.thickness}};
    if (hasWidth())
        wish.insert(u"width"_s, sizes.width);
    if (!isMetal())
        wish.insert(u"length"_s, sizes.length);
    if (isTube())
        wish.insert(u"wall"_s, sizes.wall);
    return wish;
}

StockTexts StockTexts::from(const QJsonObject &texts) {
    return {.cross = textIn(texts, QLatin1StringView("cross")),
            .rest = textIn(texts, QLatin1StringView("rest")),
            .exact = textIn(texts, QLatin1StringView("exact")),
            .thickness = textIn(texts, QLatin1StringView("thickness")),
            .width = textIn(texts, QLatin1StringView("width")),
            .length = textIn(texts, QLatin1StringView("length")),
            .wall = textIn(texts, QLatin1StringView("wall"))};
}

bool StockFacts::isMetal() const {
    static const QStringList FORMS{u"bar"_s, u"plate"_s, u"round"_s, u"square"_s, u"round_tube"_s, u"square_tube"_s, u"angle"_s};
    return FORMS.contains(form);
}

void StockFacts::take(const QJsonObject &read) {
    id = textIn(read, QLatin1StringView("id"));
    name = textIn(read, QLatin1StringView("name"));
    form = textIn(read, QLatin1StringView("form"));
    material = textIn(read, QLatin1StringView("material"));
    sold = textIn(read, QLatin1StringView("sold"));
    source = textIn(read, QLatin1StringView("source"));
    note = textIn(read, QLatin1StringView("note"));
    grain = read[QLatin1StringView("grain")].toBool();
    actual = StockSize::from(read[QLatin1StringView("actual")].toObject());
    stock = read[QLatin1StringView("stock")].toObject();
}

LibraryStock LibraryStock::from(const QJsonObject &read) {
    LibraryStock stock;
    stock.take(read);
    stock.link = textIn(read, QLatin1StringView("link"));
    stock.owner = textIn(read, QLatin1StringView("owner"));
    stock.mm = StockTexts::from(read[QLatin1StringView("mm")].toObject());
    stock.in = StockTexts::from(read[QLatin1StringView("in")].toObject());
    if (const auto below = read[QLatin1StringView("below")].toObject(); !below.isEmpty())
        stock.below = {.actual = StockSize::from(below[QLatin1StringView("actual")].toObject()),
                       .mm = StockTexts::from(below[QLatin1StringView("mm")].toObject()),
                       .in = StockTexts::from(below[QLatin1StringView("in")].toObject())};
    stock.isInches = textIn(read, "unit"_L1) == "in"_L1;
    for (const auto &alloy : read["alloys"_L1].toArray())
        stock.alloys.append({alloy["id"_L1].toString(), alloy["name"_L1].toString(), alloy["material"_L1].toString()});
    return stock;
}

bool LibraryStock::isKnownAs(const QString &id) const {
    return this->id == id || std::ranges::any_of(alloys, [&](const Alloy &alloy) { return alloy.id == id; });
}

QJsonObject LibraryStock::wanted(const QString &id) const {
    auto wanted = stock;
    if (const auto alloy = std::ranges::find(alloys, id, &Alloy::id); alloy != alloys.end()) {
        wanted["id"_L1] = alloy->id;
        wanted["name"_L1] = alloy->name;
        wanted["material"_L1] = alloy->material;
    }
    return wanted;
}

QString LibraryStock::shelf() const { return isMetal() ? u"metal_stock"_s : form == "sheet"_L1 ? u"sheet_goods"_s : u"lumber"_s; }

bool LibraryStock::hasWords(const QString &search, const QString &more) const {
    static const QRegularExpression TIMES(u"(?<=\\d)\\s*(?:x|\\*|×|\\bby\\b)\\s*(?=\\d)"_s, QRegularExpression::CaseInsensitiveOption);
    QStringList said{name, sold, material, more};
    for (const auto &alloy : alloys)
        said << alloy.material;
    const auto all = said.join(u' ').replace(TIMES, u"×"_s);
    const auto words = QString(search).replace(TIMES, u"×"_s).split(u' ', Qt::SkipEmptyParts);
    return std::ranges::all_of(words, [&](const auto &word) { return all.contains(word, Qt::CaseInsensitive); });
}

const StockTexts &LibraryStock::texts(const Project &project) const { return usesMillimetres(project) ? mm : in; }

ProjectStock ProjectStock::from(const QJsonObject &read) {
    ProjectStock stock;
    stock.take(read);
    stock.rough = StockTexts::from(read[QLatin1StringView("rough")].toObject());
    const auto library = read[QLatin1StringView("library")].toObject();
    stock.original = library.isEmpty() ? stock.actual : StockSize::from(library);
    if (const auto was = read[QLatin1StringView("was")].toObject(); !was.isEmpty())
        stock.was = StockTexts::from(was);
    const auto milled = read[QLatin1StringView("milled")].toObject();
    stock.milledKind = textIn(milled, QLatin1StringView("kind"));
    stock.milledFormula = textIn(milled, QLatin1StringView("formula"));
    stock.milledText = textIn(milled, QLatin1StringView("text"));
    stock.milledProblem = textIn(milled, QLatin1StringView("problem"));
    for (const auto &part : read[QLatin1StringView("parts")].toArray())
        stock.parts << part.toString();
    return stock;
}

const ProjectStock *ProjectStocks::find(const QString &id) const {
    const auto at = std::ranges::find(all, id, &ProjectStock::id);
    return at == all.end() ? nullptr : &*at;
}

ProjectStocks readStocks(const Project &project) {
    ProjectStocks stocks;
    if (project.isClosed())
        return stocks;
    const auto read = QJsonDocument::fromJson(project.query(QStringLiteral("stock")).value_or(QByteArray())).object();
    stocks.project = textIn(read, QLatin1StringView("project"));
    stocks.next = textIn(read, QLatin1StringView("next"));
    stocks.laid = textIn(read, QLatin1StringView("laid"));
    for (const auto &one : read[QLatin1StringView("stocks")].toArray())
        stocks.all << ProjectStock::from(one.toObject());
    return stocks;
}

const ProjectStock *stockFor(const ProjectStocks &stocks, bool sheet) {
    for (const auto &id : {stocks.next, stocks.project})
        if (const auto *stock = stocks.find(id); stock && !stock->isMetal() && (stock->form == "sheet"_L1) == sheet)
            return stock;
    return nullptr;
}

QString lengthWords(const Project &project, double millimetres) {
    return project.show(millimetres).text + (usesMillimetres(project) ? u" mm"_s : u" in"_s);
}

bool usesMillimetres(const Project &project) { return project.units().id == QLatin1StringView("mm"); }

QString actualLine(const StockFacts &stock, const StockTexts &texts) {
    if (stock.isMetal())
        return QCoreApplication::translate("Stock", "actual %1").arg(texts.cross);
    return QCoreApplication::translate("Stock", "actual %1 · %2").arg(texts.cross, texts.rest.isEmpty() ? QCoreApplication::translate("Stock", "rough") : texts.rest);
}

QString soldAs(const StockFacts &stock, const StockTexts &texts) {
    auto said = stock.isMetal() ? QCoreApplication::translate("Stock", "Sold as %1").arg(stock.sold)
                                : QCoreApplication::translate("Stock", "Sold as %1, really %2").arg(stock.sold, texts.cross);
    if (!texts.exact.isEmpty())
        said += u'\n' + QCoreApplication::translate("Stock", "Exactly %1").arg(texts.exact);
    return said;
}
