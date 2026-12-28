#include "drawing_file.h"

#include "hackcad/hc_api.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QJsonDocument>
#include <QUrl>

#include <functional>
#include <memory>
#include <utility>

namespace {

struct Texts {
    Q_DECLARE_TR_FUNCTIONS(DrawingFile)
};

DrawingRead readFile(const QString &path) {
    DrawingRead read{.name = QFileInfo(path).fileName(), .kept = {}, .report = {}, .problem = {}};
    hc_drawing *made = nullptr;
    const auto status = hc_read_drawing(path.toUtf8().constData(), &made);
    const std::shared_ptr<hc_drawing> drawing(made, &hc_free_drawing);
    if (status != HC_OK) {
        read.problem = QString::fromUtf8(hc_last_error());
        return read;
    }
    const char *kept = nullptr, *report = nullptr;
    hc_get_drawing(drawing.get(), &kept, &report);
    read.kept = QString::fromUtf8(kept);
    read.report = QJsonDocument::fromJson(report).object();
    return read;
}

} // namespace

DrawingFile::DrawingFile(std::function<void(const DrawingRead &)> done)
    : m_job([](const QString &path, const JobToken & /*token*/) { return readFile(path); }, [](const QString & /*path*/) { return true; },
            [done = std::move(done)](const QString & /*path*/, const DrawingRead &read) { done(read); }) {}

void DrawingFile::read(const QString &path) { m_job.start(path); }

void DrawingFile::cancel() { m_job.cancel(); }

bool DrawingFile::isReading() const { return m_job.isRunning(); }

bool DrawingFile::canRead(const QString &path) {
    const auto ending = QFileInfo(path).suffix().toLower();
    return ending == QLatin1StringView("svg") || ending == QLatin1StringView("dxf");
}

QStringList DrawingFile::filesIn(const QMimeData &data) {
    QStringList files;
    for (const auto &url : data.urls())
        if (url.isLocalFile() && canRead(url.toLocalFile()))
            files << url.toLocalFile();
    return files;
}

QString DrawingFile::filter() { return Texts::tr("Drawings (*.svg *.dxf)"); }
