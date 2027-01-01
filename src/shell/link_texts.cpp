#include "link_texts.h"

#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QRegularExpression>
#include <QStringList>

using namespace Qt::StringLiterals;

namespace link_texts {
namespace {

struct Words {
    Q_DECLARE_TR_FUNCTIONS(LinkTexts)
};

/** When the file was saved: the time when that was today, else the day. */
QString whenText(const QString &saved, const QDateTime &now) {
    const auto when = QDateTime::fromString(saved, Qt::ISODate);
    if (!when.isValid())
        return {};
    const QLocale locale;
    if (when.date() == now.date())
        return locale.toString(when.time(), QLocale::ShortFormat);
    const bool isThisYear = when.date().year() == now.date().year();
    return locale.toString(when.date(), isThisYear ? Words::tr("d MMM", "a day of this year") : Words::tr("d MMM yyyy", "a day of another year"));
}

QString shownVersion(const LinkedBoard &board, const QDateTime &now) {
    const auto when = whenText(board.saved, now);
    return when.isEmpty() ? Words::tr("Showing the last version.") : Words::tr("Showing the version from %1.").arg(when);
}

} // namespace

QString countsText(const QJsonArray &changes) {
    const auto count = [&changes](bool isHole, QLatin1StringView how) {
        int found = 0;
        for (const auto &one : changes) {
            const auto what = one[u"what"].toString();
            found += (isHole ? what == "hole"_L1 : what == "part"_L1 || what == "connector"_L1) && one[u"how"].toString() == how ? 1 : 0;
        }
        return found;
    };
    QStringList all;
    if (const int number = count(false, "moved"_L1))
        all << (number == 1 ? Words::tr("1 part moved") : Words::tr("%n parts moved", nullptr, number));
    if (const int number = count(false, "added"_L1))
        all << (number == 1 ? Words::tr("1 part added") : Words::tr("%n parts added", nullptr, number));
    if (const int number = count(false, "removed"_L1))
        all << (number == 1 ? Words::tr("1 part removed") : Words::tr("%n parts removed", nullptr, number));
    if (const int number = count(false, "height"_L1))
        all << (number == 1 ? Words::tr("1 part with another height") : Words::tr("%n parts with another height", nullptr, number));
    if (const int number = count(true, "moved"_L1))
        all << (number == 1 ? Words::tr("1 hole moved") : Words::tr("%n holes moved", nullptr, number));
    if (const int number = count(true, "added"_L1))
        all << (number == 1 ? Words::tr("1 hole added") : Words::tr("%n holes added", nullptr, number));
    if (const int number = count(true, "removed"_L1))
        all << (number == 1 ? Words::tr("1 hole removed") : Words::tr("%n holes removed", nullptr, number));
    if (const int number = count(true, "changed"_L1))
        all << (number == 1 ? Words::tr("1 hole with another size") : Words::tr("%n holes with another size", nullptr, number));
    bool isOutline = false, isThickness = false;
    for (const auto &one : changes) {
        if (one[u"what"].toString() != "outline"_L1)
            continue;
        (one[u"how"].toString() == "height"_L1 ? isThickness : isOutline) = true;
    }
    if (isOutline)
        all << Words::tr("another outline");
    if (isThickness)
        all << Words::tr("another thickness");
    return all.join(u", "_s);
}

// trace: SCR-ELEC-04.E2, R-ELEC-021.C5, C8
QString reloadText(const LinkedBoard &board) {
    const auto counts = countsText(board.changes);
    return counts.isEmpty() ? Words::tr("%1 reloaded from KiCad: no part and no hole changed.").arg(board.name)
                            : Words::tr("%1 reloaded from KiCad: %2.").arg(board.name, counts);
}

// trace: SCR-ELEC-04.E3
QString changeText(const QJsonObject &change) {
    const auto what = change[u"what"].toString(), how = change[u"how"].toString(), name = change[u"name"].toString();
    if (what == "outline"_L1)
        return how == "height"_L1 ? Words::tr("Changed · thickness of the board") : Words::tr("Changed · outline of the board");
    const bool isPlainHole = what == "hole"_L1 && !name.startsWith("Hole "_L1); // named by KiCad, such as H5
    const auto named = what == "connector"_L1 ? Words::tr("connector %1").arg(name) : isPlainHole ? Words::tr("hole %1").arg(name) : name;
    if (how == "added"_L1)
        return Words::tr("Added · %1").arg(named);
    if (how == "removed"_L1)
        return Words::tr("Removed · %1").arg(named);
    if (how == "moved"_L1)
        return Words::tr("Moved · %1").arg(named);
    return how == "height"_L1 ? Words::tr("Another height · %1").arg(named) : Words::tr("Another size · %1").arg(named);
}

// trace: SCR-ELEC-04.S4, R-ELEC-021.C6
QString lostText(const QList<StepToFix> &steps, const QString &file) {
    const QRegularExpression pattern(u"^(.+?) (?:is|are) no longer in %1\\."_s.arg(QRegularExpression::escape(file)), QRegularExpression::MultilineOption);
    QStringList lost;
    for (const auto &step : steps)
        if (const auto match = pattern.match(step.reason); step.failed && match.hasMatch())
            lost << Words::tr("%1 (%2)", "a step and what it lost").arg(step.name, match.captured(1));
    if (lost.isEmpty())
        return {};
    return (lost.size() == 1 ? Words::tr("1 step lost what it used: %1.") : Words::tr("%n steps lost what they used: %1.", nullptr, static_cast<int>(lost.size()))).arg(lost.join(u", "_s));
}

// trace: SCR-ELEC-04.S1, S2, S3
QString stateText(const LinkedBoard &board, const QDateTime &now) {
    switch (board.state) {
    case LinkState::Reading:
        return Words::tr("Reading %1…").arg(board.file);
    case LinkState::UpToDate: {
        const auto when = whenText(board.saved, now);
        return when.isEmpty() ? Words::tr("Up to date") : Words::tr("Up to date · saved %1").arg(when);
    }
    case LinkState::Newer:
        return Words::tr("The KiCad file is not the one shown, as a reload was undone.");
    default:
        return troubleText(board, now);
    }
}

QString troubleText(const LinkedBoard &board, const QDateTime &now) {
    switch (board.state) {
    case LinkState::Missing:
        return Words::tr("Can't find %1. %2").arg(board.file, shownVersion(board, now));
    case LinkState::Unreadable:
        return Words::tr("The KiCad file changed but can't be read. Still showing the last good version.");
    case LinkState::Away:
        return Words::tr("%1 is on another computer, which is asked only when you click Reload. %2").arg(board.file, shownVersion(board, now));
    default:
        return {};
    }
}

QString chipTip(const LinkedBoard &board, const QDateTime &now) {
    const auto counts = countsText(board.changes), when = whenText(board.saved, now);
    QStringList lines{QDir::toNativeSeparators(board.path)};
    if (!when.isEmpty())
        lines << Words::tr("Saved %1").arg(when);
    lines << (counts.isEmpty() ? Words::tr("Nothing has changed since it was linked") : Words::tr("Last change: %1").arg(counts));
    return lines.join(u'\n');
}

// trace: SCR-ELEC-04.I2
QString readOnlyText() { return Words::tr("This board comes from KiCad. Change it there, or click Make a copy."); }

} // namespace link_texts
