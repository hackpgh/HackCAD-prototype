// Finding and starting a slicer, DLG-EXPORT-01 E8 and I5 (R-XCH-005 C3 to C6).
#include "slicers.h"

#include "settings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QStandardPaths>

namespace slicers {

namespace {

const QString BAMBU = QStringLiteral("bambustudio"), PRUSA = QStringLiteral("prusaslicer");

/** Where each slicer is installed when its installer was left as it is, on this system. */
QStringList places(const QString &id) {
    QStringList found;
#if defined(Q_OS_MACOS)
    const QStringList apps = id == BAMBU ? QStringList{QStringLiteral("BambuStudio.app")}
                                         : QStringList{QStringLiteral("PrusaSlicer.app"), QStringLiteral("Original Prusa Drivers/PrusaSlicer.app")};
    for (const auto &folder : {QStringLiteral("/Applications"), QDir::homePath() + QStringLiteral("/Applications")})
        for (const auto &app : apps)
            found << folder + QLatin1Char('/') + app;
#elif defined(Q_OS_WIN)
    const auto system = QProcessEnvironment::systemEnvironment();
    for (const auto &folder : {system.value(QStringLiteral("ProgramFiles")), system.value(QStringLiteral("ProgramW6432"))})
        if (!folder.isEmpty())
            found << QDir::fromNativeSeparators(folder) +
                         (id == BAMBU ? QStringLiteral("/Bambu Studio/bambu-studio.exe") : QStringLiteral("/Prusa3D/PrusaSlicer/prusa-slicer.exe"));
#else
    for (const auto &name : id == BAMBU ? QStringList{QStringLiteral("bambu-studio"), QStringLiteral("BambuStudio")}
                                        : QStringList{QStringLiteral("prusa-slicer"), QStringLiteral("PrusaSlicer")})
        if (const auto program = QStandardPaths::findExecutable(name); !program.isEmpty())
            found << program;
    for (const auto &flatpak : {QStringLiteral("/var/lib/flatpak/exports/bin/"), QDir::homePath() + QStringLiteral("/.local/share/flatpak/exports/bin/")})
        found << flatpak + (id == BAMBU ? QStringLiteral("com.bambulab.BambuStudio") : QStringLiteral("com.prusa3d.PrusaSlicer"));
#endif
    return found;
}

} // namespace

// The names of programs, which a language keeps as they are unless it writes them in another script.
QList<Slicer> known() {
    return {{.id = BAMBU, .name = QCoreApplication::translate("slicers", "Bambu Studio")},
            {.id = PRUSA, .name = QCoreApplication::translate("slicers", "PrusaSlicer")}};
}

QString nameOf(const QString &id) {
    for (const auto &slicer : known())
        if (slicer.id == id)
            return slicer.name;
    return id;
}

QString chosen(const Settings &settings, const QString &id) {
    const auto program = settings.slicerProgram(id);
    return !program.isEmpty() && QFileInfo::exists(program) ? program : QString();
}

QString find(const Settings &settings, const QString &id) {
    if (auto program = chosen(settings, id); !program.isEmpty())
        return program;
    for (const auto &place : places(id))
        if (QFileInfo::exists(place))
            return place;
    return {};
}

bool open(const QString &program, const QStringList &files) {
    QStringList native;
    for (const auto &file : files)
        native << QDir::toNativeSeparators(file);
#if defined(Q_OS_MACOS)
    if (program.endsWith(QLatin1String(".app"), Qt::CaseInsensitive) && QFileInfo(program).isDir())
        return QProcess::startDetached(QStringLiteral("/usr/bin/open"), QStringList{QStringLiteral("-a"), program} + native);
#endif
    return QProcess::startDetached(program, native);
}

} // namespace slicers
