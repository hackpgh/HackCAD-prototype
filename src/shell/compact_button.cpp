#include "compact_button.h"

#include <QCoreApplication>

QString compactTip(bool compact, const QString &words, const QString &tip) {
    if (!compact || tip.isEmpty())
        return tip;
    auto rest = tip;
    rest[0] = rest[0].toLower();
    return QCoreApplication::translate("CompactButton", "%1: %2").arg(words, rest);
}
