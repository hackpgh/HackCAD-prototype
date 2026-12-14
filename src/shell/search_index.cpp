#include "search_index.h"

#include <algorithm>
#include <array>
#include <tuple>
#include <utility>

namespace {

/** How well an entry fits, the best first. */
enum Match { SameName, NameBegins, SameOtherName, WordsBegin, OtherWordsBegin, Inside, None };

/** The words of a text in small letters, with one space between them; accents do not count. */
QString plain(const QString &text) {
    QString letters;
    for (const auto letter : text.normalized(QString::NormalizationForm_D).toCaseFolded())
        if (!letter.isMark())
            letters += letter.isLetterOrNumber() || letter.isSurrogate() ? letter : QLatin1Char(' ');
    return letters.simplified();
}

Match match(const SearchEntry &entry, const QString &text) {
    const auto name = plain(entry.name);
    if (name == text)
        return SameName;
    if (name.startsWith(text))
        return NameBegins;
    QString others;
    for (const auto &other : entry.otherNames) {
        const auto letters = plain(other);
        if (letters == text)
            return SameOtherName;
        others += QLatin1Char(' ') + letters;
    }
    const auto words = text.split(QLatin1Char(' '));
    const auto all = [&words](const QString &in, bool atStart) {
        return std::all_of(words.begin(), words.end(), [&](const QString &word) {
            return (QLatin1Char(' ') + in).contains(atStart ? QLatin1Char(' ') + word : word);
        });
    };
    if (all(name, true))
        return WordsBegin;
    const auto names = name + others;
    if (all(names, true))
        return OtherWordsBegin;
    return all(names + QLatin1Char(' ') + plain(entry.line), false) ? Inside : None;
}

} // namespace

QList<SearchEntry> search(const QList<SearchEntry> &entries, const QString &text) {
    const auto wanted = plain(text);
    if (wanted.isEmpty())
        return {};
    struct Found {
        const SearchEntry *entry;
        Match match;
    };
    QList<Found> found;
    std::array<int, 4> best;
    best.fill(None);
    for (const auto &entry : entries) {
        const auto fits = match(entry, wanted);
        if (fits == None)
            continue;
        found << Found{&entry, fits};
        best[entry.kind] = std::min<int>(best[entry.kind], fits);
    }
    const auto order = [&best](const Found &one) {
        return std::make_tuple(best[one.entry->kind], int(one.entry->kind), int(one.match), !one.entry->reason.isEmpty(), !one.entry->isHere);
    };
    std::stable_sort(found.begin(), found.end(), [&](const Found &one, const Found &other) { return order(one) < order(other); });
    QList<SearchEntry> result;
    for (const auto &one : std::as_const(found))
        result << *one.entry;
    return result;
}
