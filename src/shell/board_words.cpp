#include "board_words.h"

#include "length_field.h"
#include "translations.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonValue>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace board_words {
namespace {

struct Words {
    Q_DECLARE_TR_FUNCTIONS(BoardWords)
};

QString netOf(const QJsonObject &board, const QString &item, QStringView list) {
    const auto entries = board[list].toArray();
    for (const auto &one : entries)
        if (one["id"_L1].toString() == item)
            return one["shown"_L1].toString();
    return {};
}

/** An item of a finding: "the trace of GND", "a mounting hole", "R1.1". */
QString itemText(const QJsonObject &board, const QString &item) {
    if (item.startsWith("trace-"_L1) || item == "preview"_L1) {
        const auto net = netOf(board, item, u"traces");
        return net.isEmpty() ? Words::tr("this trace") : Words::tr("the trace of %1").arg(net);
    }
    if (item.startsWith("via-"_L1)) {
        const auto net = netOf(board, item, u"vias");
        return net.isEmpty() ? Words::tr("a via") : Words::tr("a via of %1").arg(net);
    }
    if (item.startsWith("drill-"_L1))
        return Words::tr("a mounting hole");
    if (item.startsWith("keepout-"_L1))
        return Words::tr("the keep-out area");
    return item;
}

QString capital(QString text) {
    if (!text.isEmpty())
        text[0] = text[0].toUpper();
    return text;
}

} // namespace

QString withoutCode(const QString &reason) {
    static const QRegularExpression code(u"^[a-z]+(_[a-z]+)+: "_s);
    auto text = reason;
    return coreWords(text.remove(code));
}

QString findingText(const Project &project, const QJsonObject &board, const QJsonObject &finding) {
    const auto kind = finding[u"kind"].toString();
    const auto items = finding[u"items"].toArray();
    const auto one = capital(itemText(board, items.first().toString())), other = itemText(board, items.size() > 1 ? items[1].toString() : QString());
    const auto measured = exactLength(project, finding[u"measured"].toDouble()), required = exactLength(project, finding[u"required"].toDouble());
    if (kind == "clearance"_L1) {
        const auto nets = finding[u"nets"].toArray();
        const auto first = nets.first().toString(), second = nets.size() > 1 ? nets[1].toString() : QString();
        if (!first.isEmpty() && !second.isEmpty() && first != second)
            return Words::tr("%1 and %2 are %3 apart; they need %4.").arg(first, second, measured, required);
        return Words::tr("%1 and %2 are %3 apart; they need %4.").arg(one, other, measured, required);
    }
    if (kind == "trace_width"_L1)
        return Words::tr("%1 is %2 wide; the smallest is %3.").arg(one, measured, required);
    if (kind == "hole_to_edge"_L1)
        return Words::tr("The hole of %1 is %2 from the edge of the board; it needs %3.").arg(itemText(board, items.first().toString()), measured, required);
    if (kind == "hole_to_hole"_L1)
        return Words::tr("The holes of %1 and %2 are %3 apart; they need %4.").arg(itemText(board, items.first().toString()), other, measured, required);
    if (kind == "beyond_outline"_L1)
        return Words::tr("%1 is over the edge of the board.").arg(one);
    if (kind == "parts_overlap"_L1)
        return Words::tr("%1 and %2 are on top of each other.").arg(one, other);
    if (kind == "keep_out"_L1)
        return Words::tr("%1 is in the keep-out area.").arg(one);
    if (kind == "hole_in_copper"_L1)
        return Words::tr("The hole of %1 goes through %2.").arg(itemText(board, items.first().toString()), other);
    if (kind == "no_copper"_L1)
        return Words::tr("The pads of %1 are on the top, and this board has copper on the bottom only.").arg(one);
    return Words::tr("%1 needs a look.").arg(one);
}

QString airwireText(const QJsonObject &wire) { return Words::tr("%1: %2 is not joined to %3 yet.").arg(wire[u"shown"].toString(), wire[u"from"].toString(), wire[u"to"].toString()); }

// trace: R-ELEC-009.C6, C7
QString rulesText(const Project &project, const QJsonObject &rules) {
    const auto bit = rules[u"bit"].toObject();
    if (bit.isEmpty())
        return Words::tr("Not checked against a bit");
    const auto depth = exactLength(project, bit[u"depth"].toDouble());
    if (bit[u"kind"].toString() == "v"_L1)
        return Words::tr("From the %1° V-bit at %2").arg(QString::number(bit[u"angle"].toDouble()), depth);
    return Words::tr("From the %1 end mill at %2").arg(exactLength(project, bit[u"diameter"].toDouble()), depth);
}

QString resultText(qsizetype errors, qsizetype unrouted) {
    return Words::tr("%1 · %2").arg(errors == 1 ? Words::tr("1 error") : Words::tr("%1 errors").arg(errors), Words::tr("%1 unrouted").arg(unrouted));
}

} // namespace board_words
