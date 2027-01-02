#include "file_saving.h"

#include "project.h"
#include "project_files.h"
#include "settings.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QSaveFile>

#include <functional>

QString FileSaving::askSystem(QWidget &over, const QString &suggested) {
    return QFileDialog::getSaveFileName(&over, tr("Save the PDF"), suggested, tr("PDF files (*.pdf)"));
}

QString FileSaving::askSystemForTable(QWidget &over, const QString &suggested) {
    return QFileDialog::getSaveFileName(&over, tr("Save the table"), suggested, tr("Tables for spreadsheets (*.csv)"));
}

QString FileSaving::askSystemForDrawing(QWidget &over, const QString &suggested) {
    return QFileDialog::getSaveFileName(&over, tr("Save the drawing"), suggested, suggested.endsWith(QLatin1StringView(".svg")) ? tr("SVG drawings (*.svg)") : tr("DXF drawings (*.dxf)"));
}

QString FileSaving::askSystemForPicture(QWidget &over, const QString &suggested) {
    return QFileDialog::getSaveFileName(&over, tr("Save the depth picture"), suggested, tr("PNG pictures (*.png)"));
}

FileSaving::Result FileSaving::save(QWidget &over, const Project &project, Settings &settings, const AskFile &ask, const QString &part,
                                  const std::function<QByteArray()> &bytes, const QString &ending) {
    const auto last = settings.lastExport(project.path()).value_or(Settings::Export{});
    const auto path = ProjectFiles::withEnding(ask(over, ProjectFiles::suggestedPath(project, settings, last.folder, part, ending)), ending);
    if (path.isEmpty())
        return {};
    const QFileInfo target(path);
    QSaveFile file(path);
    const auto all = bytes();
    if (!file.open(QIODevice::WriteOnly) || file.write(all) != all.size() || !file.commit())
        return {.path = {},
                .problem = QFileInfo(target.path()).isWritable()
                               ? tr("Close %1 in the other program, or save under another name").arg(target.fileName())
                               : tr("Nothing can be saved in %1. Choose another folder").arg(QFileInfo(target.path()).fileName())};
    settings.setLastExport(project.path(), {.format = last.format, .quality = last.quality, .folder = target.absolutePath()});
    return {.path = path, .problem = {}};
}
