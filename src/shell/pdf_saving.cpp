#include "pdf_saving.h"

#include "project.h"
#include "project_files.h"
#include "settings.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QSaveFile>

#include <functional>

using Qt::StringLiterals::operator""_s;

QString PdfSaving::askSystem(QWidget &over, const QString &suggested) {
    return QFileDialog::getSaveFileName(&over, tr("Save the PDF"), suggested, tr("PDF files (*.pdf)"));
}

PdfSaving::Result PdfSaving::save(QWidget &over, const Project &project, Settings &settings, const AskFile &ask, const QString &part,
                                  const std::function<QByteArray()> &bytes) {
    const auto last = settings.lastExport(project.path()).value_or(Settings::Export{});
    const auto path = ProjectFiles::withEnding(ask(over, ProjectFiles::suggestedPath(project, settings, last.folder, part, u"pdf"_s)), u"pdf"_s);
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
