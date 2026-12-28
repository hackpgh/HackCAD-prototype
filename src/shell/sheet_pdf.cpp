#include "sheet_pdf.h"

#include "sheet_drawing.h"

#include <QBuffer>
#include <QByteArrayView>
#include <QCryptographicHash>
#include <QHashFunctions>
#include <QJsonObject>
#include <QMarginsF>
#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QString>
#include <QUuid>

#include <algorithm>
#include <mutex>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr int PER_MM = 100;             ///< Steps of the page's grid in a mm.
constexpr int PER_INCH = PER_MM * 254 / 10;
/** The table at the end of a PDF has the place of each object in entries of so many bytes, which begin with the place in so many digits. */
constexpr qsizetype ENTRY = 20, OFFSET_DIGITS = 10;

/** The ID of a file until its contents are known. */
constexpr QUuid UNNAMED(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11);

/** An ID as it stands in a PDF. */
QByteArray written(const QUuid &id) { return id.toByteArray(QUuid::WithoutBraces).toHex(); }

QPageSize sizeOf(const PaperPage &page) { return QPageSize(page.size, QPageSize::Millimeter, page.name, QPageSize::ExactMatch); }

/** What programs read about the file. Qt's own has the time in it. */
QByteArray describe(const QString &title) {
    return R"(<?xpacket begin="" id="W5M0MpCehiHzreSzNTczkc9d"?><x:xmpmeta xmlns:x="adobe:ns:meta/"><rdf:RDF )"
           R"(xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#"><rdf:Description rdf:about="" )"
           R"(xmlns:dc="http://purl.org/dc/elements/1.1/" xmlns:xmp="http://ns.adobe.com/xap/1.0/"><dc:title><rdf:Alt>)"
           R"(<rdf:li xml:lang="x-default">)" +
           title.toHtmlEscaped().toUtf8() +
           R"(</rdf:li></rdf:Alt></dc:title><xmp:CreatorTool>HackCAD</xmp:CreatorTool></rdf:Description></rdf:RDF></x:xmpmeta>)"
           R"(<?xpacket end="w"?>)";
}

/** Writes blanks over the times in the description of the file, so that nothing after them moves. */
void removeTimes(QByteArray &pdf) {
    const auto end = pdf.indexOf("endobj");
    for (const QByteArrayView key : {QByteArrayView("/CreationDate ("), QByteArrayView("/ModDate (")})
        if (const auto from = pdf.indexOf(key); from >= 0 && from < end)
            if (const auto to = pdf.indexOf(')', from); to >= 0)
                std::fill(pdf.begin() + from, pdf.begin() + to + 1, ' ');
}

/** Qt says that the glyph of a space means a tab, or a space that does not break; for a search it is a space. */
void nameSpaces(QByteArray &pdf) {
    for (auto from = pdf.indexOf(" beginbfrange"); from >= 0; from = pdf.indexOf(" beginbfrange", from + 1)) {
        const auto end = pdf.indexOf("endbfrange", from);
        for (auto open = pdf.indexOf('[', from); open >= 0 && open < end; open = pdf.indexOf('[', open + 1)) {
            const auto close = pdf.indexOf(']', open);
            for (const QByteArrayView blank : {QByteArrayView("<0009>"), QByteArrayView("<00A0>")})
                for (auto at = pdf.indexOf(blank, open); at >= 0 && at < close; at = pdf.indexOf(blank, at + 1))
                    std::copy_n("<0020>", blank.size(), pdf.begin() + at);
        }
    }
}

/** Asks print dialogs not to fit the page (C6), which Qt cannot; the places of all that comes after move by as much. */
void askForActualSize(QByteArray &pdf) {
    const QByteArray wish = "/ViewerPreferences << /PrintScaling /None >>\n", catalogue = "/Type /Catalog\n";
    const auto at = pdf.indexOf(catalogue) + catalogue.size();
    const auto start = pdf.lastIndexOf("startxref\n") + qsizetype(sizeof("startxref\n")) - 1;
    const auto table = pdf.mid(start, pdf.indexOf('\n', start) - start).trimmed().toLongLong();
    if (at < catalogue.size() || table <= at || !QByteArrayView(pdf).sliced(table).startsWith("xref\n"))
        return;
    const auto shifted = [&](qint64 place) { return QByteArray::number(place + (place >= at ? wish.size() : 0)); };
    pdf.replace(start, QByteArray::number(table).size(), shifted(table));
    const auto end = pdf.indexOf("trailer", table);
    for (auto entry = pdf.indexOf('\n', table + qsizetype(sizeof("xref"))) + 1; entry < end; entry += ENTRY)
        pdf.replace(entry, OFFSET_DIGITS, shifted(pdf.mid(entry, OFFSET_DIGITS).toLongLong()).rightJustified(OFFSET_DIGITS, '0'));
    pdf.insert(at, wish);
}

/** While it lives, new hashes are in the same order in every run of the app, as those of the fonts in a PDF have to be. */
struct SteadyOrder {
    SteadyOrder() { QHashSeed::setDeterministicGlobalSeed(); }
    ~SteadyOrder() { QHashSeed::resetRandomGlobalSeed(); }
    SteadyOrder(const SteadyOrder &) = delete;
    SteadyOrder &operator=(const SteadyOrder &) = delete;
};

QByteArray written(const QList<PaperPage> &pages, const QString &title) {
    static std::mutex one; // the order is that of the whole app, and files are made beside the window too
    const std::scoped_lock lock(one);
    const SteadyOrder steady;
    QBuffer file;
    file.open(QIODevice::WriteOnly);
    {
        QPdfWriter writer(&file);
        writer.setPdfVersion(QPdfWriter::PdfVersion_1_6); // the first in which a file can ask for actual size
        writer.setCreator(u"HackCAD"_s);
        writer.setTitle(title);
        writer.setDocumentXmpMetadata(describe(title));
        writer.setDocumentId(UNNAMED);
        writer.setResolution(PER_INCH);
        writer.setPageLayout(QPageLayout(sizeOf(pages.first()), QPageLayout::Portrait, QMarginsF(), QPageLayout::Millimeter));
        QPainter painter(&writer);
        for (qsizetype i = 0; i < pages.size(); ++i) {
            if (i > 0) {
                writer.setPageSize(sizeOf(pages[i]));
                writer.newPage();
            }
            painter.save();
            pages[i].draw(painter, PER_MM);
            painter.restore();
        }
    }
    auto pdf = file.data();
    removeTimes(pdf);
    return pdf;
}

} // namespace

PaperPage pageOf(const QJsonObject &sheet) {
    return {.size = paperSize(sheet), .name = sheet[u"size"].toString(), .draw = [sheet](QPainter &painter, double perMm) { drawSheet(painter, sheet, perMm); }};
}

QByteArray sheetsToPdf(const QList<QJsonObject> &sheets, const QString &title) {
    QList<PaperPage> pages;
    for (const auto &sheet : sheets)
        pages << pageOf(sheet);
    return pagesToPdf(pages, title);
}

QByteArray pagesToPdf(const QList<PaperPage> &pages, const QString &title) {
    auto pdf = written(pages, title);
    const auto hash = QCryptographicHash::hash(pdf, QCryptographicHash::Sha256);
    pdf.replace(written(UNNAMED), written(QUuid::fromRfc4122(QByteArrayView(hash).first(16))));
    nameSpaces(pdf);
    askForActualSize(pdf);
    return pdf;
}
