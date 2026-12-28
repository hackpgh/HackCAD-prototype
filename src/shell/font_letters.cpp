#include "font_letters.h"

#include "hackcad/hc_api.h"
#include "translations.h"

#include <QByteArray>
#include <QComboBox>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHash>
#include <QJsonObject>
#include <QListView>
#include <QPainterPath>
#include <QRawFont>
#include <QSet>
#include <QSignalBlocker>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr int DRAWN_AT = 1000; ///< Pixels: large enough that no outline is rounded.
constexpr QLatin1StringView BOLD(" Bold");

/** Where Qt finds a font of the list. */
struct Face {
    QString family, style;
    bool isReadable = true; ///< Whether its name can be read in itself; that of a font of symbols cannot.
};

/** The built-in font as Qt knows it, which reads its bytes from the core once. */
const Face &builtInFace() {
    static const Face face = [] {
        std::size_t size = 0;
        const auto *bytes = hc_built_in_font(&size);
        const int id = QFontDatabase::addApplicationFontFromData(QByteArray(reinterpret_cast<const char *>(bytes), qsizetype(size)));
        return Face{QFontDatabase::applicationFontFamilies(id).value(0), u"Bold"_s};
    }();
    return face;
}

/** The fonts of this computer, read again after one came or went. */
const QHash<QString, Face> &installed(QStringList *names = nullptr) {
    static QHash<QString, Face> faces;
    static QStringList sorted;
    static bool isRead = false;
    static const auto follows = QObject::connect(qGuiApp, &QGuiApplication::fontDatabaseChanged, qGuiApp, [] { isRead = false; });
    static_cast<void>(follows);
    if (!isRead) {
        const auto own = builtInFace().family; // which adds a font, and so comes before the list is read
        faces.clear();
        sorted.clear();
        for (const auto &family : QFontDatabase::families()) {
            if (QFontDatabase::isPrivateFamily(family) || !QFontDatabase::isSmoothlyScalable(family))
                continue;
            const bool isReadable = QFontDatabase::writingSystems(family).contains(QFontDatabase::Latin);
            const auto styles = QFontDatabase::styles(family);
            if (family != own || styles.size() > 1) {
                faces.insert(family, {family, {}, isReadable});
                sorted << family;
            }
            const auto bold = QString(family + BOLD);
            if (styles.size() > 1 && styles.contains(u"Bold"_s) && bold != font_letters::builtIn()) {
                faces.insert(bold, {family, u"Bold"_s, isReadable});
                sorted << bold;
            }
        }
        sorted.removeDuplicates();
        std::ranges::sort(sorted, [](const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) < 0; });
        isRead = true;
    }
    if (names)
        *names = sorted;
    return faces;
}

QFont made(const Face &face) {
    QFont font(face.family);
    if (!face.style.isEmpty()) {
        font.setStyleName(face.style);
        font.setBold(true);
    }
    font.setStyleStrategy(QFont::NoFontMerging); // or a character of another font would pass for one of this
    return font;
}

/** The pieces of each closed outline of a path, a capital H being `capital` high, upwards. */
QJsonArray outlinesOf(const QPainterPath &path, double capital) {
    QJsonArray outlines, pieces;
    QPointF first, here;
    const auto number = [&](const QPointF &at) { return std::pair{at.x() / capital, -at.y() / capital}; };
    const auto line = [&](const QPointF &to) {
        if (to == here)
            return;
        const auto [x0, y0] = number(here);
        const auto [x1, y1] = number(to);
        pieces.append(QJsonArray{x0, y0, x1, y1});
        here = to;
    };
    const auto close = [&] {
        line(first);
        if (!pieces.isEmpty())
            outlines.append(std::exchange(pieces, {}));
    };
    for (int i = 0; i < path.elementCount(); ++i) {
        const QPainterPath::Element at = path.elementAt(i);
        if (at.isMoveTo()) {
            close();
            first = here = at;
        } else if (at.isLineTo()) {
            line(at);
        } else if (i + 2 < path.elementCount()) { // a curve: two points that pull it, and its end
            QJsonArray piece;
            for (const QPointF &point : {here, QPointF(at), QPointF(path.elementAt(i + 1)), QPointF(path.elementAt(i + 2))}) {
                const auto [x, y] = number(point);
                piece.append(x);
                piece.append(y);
            }
            pieces.append(piece);
            here = path.elementAt(i + 2);
            i += 2;
        }
    }
    close();
    return outlines;
}

} // namespace

QString font_letters::builtIn() { return u"Inter Bold"_s; }

QStringList font_letters::all() {
    QStringList names;
    installed(&names);
    names.prepend(builtIn());
    return names;
}

bool font_letters::isInstalled(const QString &font) { return font == builtIn() || installed().contains(font); }

QFont font_letters::fontOf(const QString &font) {
    if (font == builtIn())
        return made(builtInFace());
    const auto &faces = installed();
    const auto found = faces.find(font);
    return found == faces.end() ? QFont() : made(*found);
}

std::optional<QJsonArray> font_letters::lettersOf(const QString &font, const QString &words) {
    if (font == builtIn() || !isInstalled(font))
        return {};
    auto wanted = fontOf(font);
    wanted.setPixelSize(DRAWN_AT);
    wanted.setHintingPreference(QFont::PreferNoHinting);
    const auto raw = QRawFont::fromFont(wanted);
    if (!raw.isValid())
        return {};
    double capital = raw.capHeight();
    if (const auto h = raw.glyphIndexesForString(u"H"_s); !h.isEmpty() && h.first() != 0)
        capital = -raw.pathForGlyph(h.first()).boundingRect().top(); // R-SKT-042 C2
    if (capital <= 0)
        capital = 0.7 * DRAWN_AT;
    QJsonArray letters;
    QSet<char32_t> seen;
    for (const auto code : words.toUcs4()) {
        const char32_t character = code;
        const auto text = QString::fromUcs4(&character, 1);
        const auto glyphs = raw.glyphIndexesForString(text);
        if (seen.contains(character) || glyphs.isEmpty() || glyphs.first() == 0)
            continue; // the core takes it from the built-in font and names it (C8)
        seen.insert(character);
        const auto advances = raw.advancesForGlyphIndexes({glyphs.first()}, QRawFont::UseDesignMetrics);
        letters.append(QJsonObject{{u"char"_s, text},
                                   {u"advance"_s, advances.value(0).x() / capital},
                                   {u"outlines"_s, outlinesOf(raw.pathForGlyph(glyphs.first()), capital)}});
    }
    return letters;
}

void font_letters::fill(QComboBox &list) {
    const QSignalBlocker quiet(list);
    const auto chosen = list.currentText();
    const auto names = all();
    if (auto *view = qobject_cast<QListView *>(list.view()))
        view->setUniformItemSizes(true); // or the size of every font would be asked for
    list.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    showsWordsFrom(list, WordsFrom::data); // the names of the fonts
    list.clear();
    const auto &faces = installed();
    for (const auto &name : names) {
        list.addItem(name);
        const auto found = faces.find(name);
        if (found != faces.end() && !found->isReadable)
            continue;
        auto font = fontOf(name);
        font.setPointSizeF(list.font().pointSizeF() > 0 ? list.font().pointSizeF() : font.pointSizeF());
        list.setItemData(list.count() - 1, font, Qt::FontRole);
    }
    choose(list, chosen.isEmpty() ? builtIn() : chosen);
}

void font_letters::choose(QComboBox &list, const QString &font) {
    int at = list.findText(font, Qt::MatchExactly | Qt::MatchCaseSensitive);
    if (at < 0 && !font.isEmpty()) {
        list.addItem(font);
        at = list.count() - 1;
    }
    list.setCurrentIndex(at);
}
