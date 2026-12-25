#include "start_recent.h"

#include "cards.h"
#include "interface_scale.h"
#include "short_label.h"
#include "warning_sign.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>

namespace {

/** The size of a kept picture, twice that of the row's so that it stays sharp on a fine screen. */
constexpr QSize KEPT(224, 144);

/** The warning triangle as a picture. */
QPixmap warningPicture() {
    const double ratio = qApp->devicePixelRatio();
    const auto size = int(std::ceil(scaled(WARNING_SIGN + 2) * ratio));
    QPixmap picture(size, size);
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    drawWarningSign(painter, {scaled(1.0), scaled(WARNING_SIGN + 1)}, QGuiApplication::palette());
    return picture;
}

} // namespace

QString thumbnailFile(const QString &folder, const QString &project) {
    if (folder.isEmpty())
        return {};
    const auto key = QCryptographicHash::hash(project.toUtf8(), QCryptographicHash::Sha1).toHex();
    return QDir(folder).filePath(QString::fromLatin1(key) + QStringLiteral(".png"));
}

FileLook lookAt(const QString &path, const QString &thumbnails) {
    FileLook look;
    const QFileInfo file(path);
    look.found = file.isFile();
    // Kept under the file's own path, however the list writes it (keepThumbnail).
    if (const auto kept = look.found ? thumbnailFile(thumbnails, file.canonicalFilePath()) : QString(); look.found && !kept.isEmpty() && QFileInfo::exists(kept))
        look.thumbnail = QImage(kept);
    return look;
}

bool keepThumbnail(const QString &folder, const QString &project, const QImage &picture) {
    const auto file = thumbnailFile(folder, project);
    if (file.isEmpty() || picture.isNull() || !QDir().mkpath(folder))
        return false;
    QSaveFile out(file);
    return out.open(QIODevice::WriteOnly) && picture.scaled(KEPT, Qt::KeepAspectRatio, Qt::SmoothTransformation).save(&out, "PNG") &&
           out.commit();
}

RecentLooks::RecentLooks(const QString &thumbnails, QObject *parent)
    : QObject(parent), m_layer([thumbnails](const QString &path, const JobToken &) { return lookAt(path, thumbnails); }) {}

RecentLooks::~RecentLooks() = default;

void RecentLooks::look(const QStringList &paths) {
    m_paths = paths;
    for (const auto &path : paths) {
        auto &job = m_jobs[path];
        if (!job)
            job = std::make_unique<Job>([](const Looking &looking, const JobToken &token) { return looking.layer(looking.path, token); },
                                        [this](const Looking &looking) { return m_paths.contains(looking.path); },
                                        [this](const Looking &looking, FileLook found) { take(looking.path, std::move(found)); },
                                        QThread::LowPriority);
        job->start({.path = path, .layer = m_layer});
    }
}

void RecentLooks::take(const QString &path, FileLook found) {
    const auto before = m_found.constFind(path);
    if (before != m_found.constEnd() && *before == found)
        return;
    m_found.insert(path, std::move(found));
    emit changed();
}

std::optional<FileLook> RecentLooks::lookOf(const QString &path) const {
    const auto found = m_found.constFind(path);
    return found == m_found.constEnd() ? std::nullopt : std::optional(*found);
}

bool RecentLooks::isReading() const {
    return std::ranges::any_of(m_paths, [this](const QString &path) {
        const auto job = m_jobs.find(path);
        return job != m_jobs.end() && job->second->isRunning();
    });
}

QWidget *missingRow(const QString &name, const QString &folder, QPushButton *&locate, QPushButton *&forget) {
    auto *row = new QFrame;
    row->setAccessibleName(RecentLooks::tr("%1, File not found").arg(name));
    auto *layout = new QHBoxLayout(row);
    setScaledMargins(*layout, 6);
    setScaledSpacing(*layout, 10);
    auto *sign = new QLabel;
    sign->setPixmap(warningPicture());
    sign->setAlignment(Qt::AlignCenter);
    setScaledFixedSize(*sign, {56, 36});
    layout->addWidget(sign);
    auto *texts = new QVBoxLayout;
    setScaledSpacing(*texts, 1);
    auto *title = new ShortLabel(ShortLabel::Takes), *place = new ShortLabel(ShortLabel::Takes, Qt::ElideMiddle);
    title->showText(name);
    title->setEnabled(false); // grey
    makeQuiet(*place, true);
    place->showText(folder);
    auto *notFound = quietLabel(RecentLooks::tr("File not found"), true);
    notFound->setObjectName(QStringLiteral("fileNotFound"));
    texts->addWidget(title);
    texts->addWidget(place);
    texts->addWidget(notFound);
    layout->addLayout(texts, 1);
    locate = new QPushButton(RecentLooks::tr("Locate…"));
    locate->setObjectName(QStringLiteral("locate"));
    locate->setAccessibleDescription(name);
    forget = new QPushButton(RecentLooks::tr("Remove from list"));
    forget->setObjectName(QStringLiteral("forget"));
    forget->setAccessibleDescription(name);
    auto *actions = new QVBoxLayout; // above one another, so that a narrow list keeps room for both
    setScaledSpacing(*actions, 2);
    actions->addWidget(locate);
    actions->addWidget(forget);
    layout->addLayout(actions);
    row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return row;
}
