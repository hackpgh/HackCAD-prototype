#include "project_name.h"

#include <QCoreApplication>
#include <QRegularExpression>

QString nameProblem(const QString &name) {
    const auto tr = [](const char *text) { return QCoreApplication::translate("ProjectName", text); };
    for (const auto letter : name) {
        if (QStringLiteral("\\/:*?\"<>|").contains(letter))
            return tr("A name can't contain %1").arg(letter);
        if (letter < QChar(0x20) || letter == QChar(0x7f))
            return tr("A name can't contain a line break or a tab");
    }
    if (name.endsWith(QLatin1Char(' ')))
        return tr("A name can't end in a space");
    if (name.endsWith(QLatin1Char('.')))
        return tr("A name can't end in a point");
    // Windows keeps these for devices, also with an ending behind them.
    static const QRegularExpression reserved(QStringLiteral("^(CON|PRN|AUX|NUL|(COM|LPT)[1-9¹²³])( *\\..*)?$"),
                                             QRegularExpression::CaseInsensitiveOption);
    if (reserved.match(name).hasMatch())
        return tr("Windows keeps the name %1 for itself").arg(name);
    return {};
}

QString nameOr(const QString &name) {
    return name.isEmpty() ? QCoreApplication::translate("ProjectName", "untitled") : name;
}
