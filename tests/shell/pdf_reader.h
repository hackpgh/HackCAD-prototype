// What is in a PDF that Qt wrote, read back without a library: its pages with their strokes and words, in mm from the lower left
// corner. It knows only what such a file uses, and gives nothing for a file that is not in order.
#pragma once

#include <QByteArray>
#include <QHash>
#include <QLineF>
#include <QList>
#include <QMap>
#include <QRegularExpression>
#include <QSizeF>
#include <QString>
#include <QStringList>
#include <QTransform>

#include <algorithm>
#include <cmath>
#include <utility>

namespace pdf {

inline constexpr double MM = 25.4 / 72; // of the unit of a PDF

struct Stroke {
    QLineF line;
    double width = 0;
    bool dashed = false;
};

struct Page {
    QSizeF size;
    QList<Stroke> strokes; ///< The straight ones.
    QStringList words;     ///< A text each, as a search finds it.
};

class File {
public:
    explicit File(QByteArray bytes) : m_bytes(std::move(bytes)) {
        readTable();
        static const QRegularExpression kids(R"(/Kids\s*\[([^\]]*)\])"), number(R"((\d+) 0 R)");
        const auto list = kids.match(QString::fromLatin1(object(referred(object(referred(trailer(), "Root")), "Pages")))).captured(1);
        for (auto found = number.globalMatch(list); found.hasNext();)
            pages << readPage(object(found.next().captured(1).toInt()));
    }

    QList<Page> pages;
    QStringList problems; ///< Places in the table that have no such object.

    // An object of the file, as the table at its end says where it is.
    QByteArray object(int number) const {
        const auto at = m_places.value(number, -1);
        return at < 0 ? QByteArray() : m_bytes.mid(at, m_bytes.indexOf("endobj", at) - at);
    }
    QByteArray catalogue() const { return object(referred(trailer(), "Root")); }
    bool has(const QByteArray &text) const { return m_bytes.contains(text); }
    // How many fonts are used, and how many of them are in the file.
    std::pair<int, int> fonts() const {
        int used = 0, embedded = 0;
        for (const auto number : m_places.keys()) {
            const auto text = object(number);
            used += text.contains("/Type /FontDescriptor") ? 1 : 0;
            if (const auto file = referred(text, "FontFile2"); file > 0 && !stream(file).isEmpty())
                ++embedded;
        }
        return {used, embedded};
    }

private:
    // The object that a key of a dictionary names; 0 when there is none.
    static int referred(const QByteArray &dictionary, const char *key) {
        const QRegularExpression found(u'/' + QString::fromLatin1(key) + uR"(\s+(\d+) 0 R)");
        return found.match(QString::fromLatin1(dictionary)).captured(1).toInt();
    }
    QByteArray trailer() const { return m_bytes.mid(m_bytes.lastIndexOf("trailer")); }

    void readTable() {
        const auto start = m_bytes.lastIndexOf("startxref\n") + 10;
        const auto table = m_bytes.mid(start, m_bytes.indexOf('\n', start) - start).trimmed().toLongLong();
        const auto lines = m_bytes.mid(table).split('\n');
        if (lines.size() < 2 || lines[0] != "xref") {
            problems << QStringLiteral("no table at %1").arg(table);
            return;
        }
        const auto count = lines[1].split(' ').last().toInt();
        for (int i = 1; i < count && i + 2 < lines.size(); ++i) {
            const auto place = lines[i + 2].left(10).toLongLong();
            if (m_bytes.mid(place).startsWith(QByteArray::number(i) + " 0 obj"))
                m_places.insert(i, place);
            else
                problems << QStringLiteral("object %1 is not at %2").arg(i).arg(place);
        }
    }

    QByteArray stream(int number) const {
        const auto text = object(number);
        const auto at = text.indexOf("stream\n");
        if (at < 0)
            return {};
        static const QRegularExpression direct(R"(/Length (\d+)\s*(/|>>))");
        const auto elsewhere = referred(text, "Length");
        const auto length = elsewhere > 0 ? object(elsewhere).split('\n').value(1).trimmed().toInt()
                                          : direct.match(QString::fromLatin1(text.left(at))).captured(1).toInt();
        const auto packed = m_bytes.mid(m_places.value(number) + at + 7, length);
        if (!text.left(at).contains("/FlateDecode"))
            return packed;
        const auto most = quint32(packed.size() * 20 + 100000); // what qUncompress wants before the data: a guess at its size
        const char size[] = {char(most >> 24), char(most >> 16), char(most >> 8), char(most)};
        return qUncompress(QByteArray(size, 4) + packed);
    }

    // The letters of a font, "/F11" of object 11, by their number in the file.
    QHash<QString, QString> lettersOf(const QString &font) const {
        QHash<QString, QString> letters;
        static const QRegularExpression range(R"(<([0-9A-Fa-f]{4})>\s*<[0-9A-Fa-f]{4}>\s*(?:\[([^\]]*)\]|(<[0-9A-Fa-f]{4}>)))"), code("<([0-9A-Fa-f]+)>");
        const auto map = QString::fromLatin1(stream(referred(object(font.mid(2).toInt()), "ToUnicode")));
        for (auto found = range.globalMatch(map); found.hasNext();) {
            const auto one = found.next();
            int glyph = one.captured(1).toInt(nullptr, 16);
            for (auto each = code.globalMatch(one.captured(2) + one.captured(3)); each.hasNext(); ++glyph)
                letters.insert(QStringLiteral("%1").arg(glyph, 4, 16, QLatin1Char('0')), QString(QChar(each.next().captured(1).toInt(nullptr, 16))));
        }
        return letters;
    }

    Page readPage(const QByteArray &dictionary) const {
        Page page;
        static const QRegularExpression box(R"(/MediaBox \[0 0 ([\d.]+) ([\d.]+)\])");
        const auto size = box.match(QString::fromLatin1(dictionary));
        page.size = QSizeF(size.captured(1).toDouble(), size.captured(2).toDouble()) * MM;
        struct State {
            QTransform at;
            double width = 1;
            bool dashed = false;
        } now;
        QList<State> kept;
        QList<QByteArray> before;
        QPointF from;
        QList<QLineF> path;
        QString font, text;
        QMap<QString, QHash<QString, QString>> letters;
        const auto n = [&](int fromEnd) { return before.value(before.size() - fromEnd).toDouble(); };
        const auto point = [&](int fromEnd) { return QPointF(n(fromEnd), n(fromEnd - 1)); };
        for (const auto &word : stream(referred(dictionary, "Contents")).simplified().split(' ')) {
            bool isOperator = true;
            if (word == "q")
                kept << now;
            else if (word == "Q" && !kept.isEmpty())
                now = kept.takeLast();
            else if (word == "cm")
                now.at = QTransform(n(6), n(5), n(4), n(3), n(2), n(1)) * now.at;
            else if (word == "w")
                now.width = n(1);
            else if (word == "d")
                now.dashed = !before.value(before.size() - 1).startsWith("[]");
            else if (word == "m")
                from = point(2);
            else if (word == "l")
                path << QLineF(from, point(2)), from = point(2);
            else if (word == "S") {
                const auto scale = std::sqrt(std::abs(now.at.determinant()));
                for (const auto &line : std::as_const(path)) {
                    const auto placed = now.at.map(line);
                    page.strokes << Stroke{QLineF(placed.p1() * MM, placed.p2() * MM), now.width * scale * MM, now.dashed};
                }
                path.clear();
            } else if (word == "f" || word == "f*" || word == "n" || word == "B" || word == "B*" || word == "W" || word == "W*")
                path.clear();
            else if (word == "BT")
                text.clear();
            else if (word == "Tf")
                font = QString::fromLatin1(before.value(before.size() - 2));
            else if (word == "Tj") {
                if (!letters.contains(font))
                    letters.insert(font, lettersOf(font));
                const auto codes = QString::fromLatin1(before.last()).remove(u'<').remove(u'>').toLower();
                for (qsizetype i = 0; i + 4 <= codes.size(); i += 4)
                    text += letters[font].value(codes.mid(i, 4), QStringLiteral("?"));
            } else if (word == "ET")
                page.words << text;
            else
                isOperator = false;
            if (isOperator)
                before.clear();
            else
                before << word;
        }
        return page;
    }

    QByteArray m_bytes;
    QMap<int, qint64> m_places;
};

// The strokes of a page that are this long, or no more than `off` mm from it.
inline QList<Stroke> ofLength(const Page &page, double length, double off) {
    QList<Stroke> found;
    std::copy_if(page.strokes.begin(), page.strokes.end(), std::back_inserter(found),
                 [&](const Stroke &stroke) { return std::abs(stroke.line.length() - length) <= off; });
    return found;
}

} // namespace pdf
