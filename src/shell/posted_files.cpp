#include "posted_files.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonValue>

#include <algorithm>

using namespace Qt::StringLiterals;

bool isSamePlace(const QString &one, const QString &other) {
    const QFileInfo first(one), second(other);
    return first.exists() && second.exists() ? first == second : QDir::cleanPath(first.absoluteFilePath()) == QDir::cleanPath(second.absoluteFilePath());
}

QString PostedFile::path() const { return QDir(folder).filePath(name); }

QJsonObject PostedFiles::json() const {
    QJsonArray others;
    for (const auto &one : older)
        others.append(QJsonObject{{u"key"_s, one.key}, {u"folder"_s, one.folder}, {u"name"_s, one.name}, {u"dryRun"_s, one.isDryRun}});
    return {{u"key"_s, key}, {u"when"_s, when.toString(Qt::ISODate)}, {u"folder"_s, folder}, {u"names"_s, QJsonArray::fromStringList(names)}, {u"dryRun"_s, isDryRun}, {u"older"_s, others}};
}

PostedFiles PostedFiles::from(const QJsonObject &read) {
    PostedFiles files{.key = read["key"_L1].toString(), .when = QDateTime::fromString(read["when"_L1].toString(), Qt::ISODate), .folder = read["folder"_L1].toString(), .names = {}, .isDryRun = read["dryRun"_L1].toBool(), .older = {}};
    for (const auto &name : read["names"_L1].toArray())
        files.names << name.toString();
    for (const auto &value : read["older"_L1].toArray()) {
        const auto one = value.toObject();
        files.older.append({.key = one["key"_L1].toString(), .folder = one["folder"_L1].toString(), .name = one["name"_L1].toString(), .isDryRun = one["dryRun"_L1].toBool()});
    }
    return files;
}

// trace: R-CAM-023.C16
QList<PostedFile> PostedFiles::besides(const QString &into, const QStringList &replaced) const {
    QStringList taken;
    for (const auto &name : replaced)
        taken << QDir(into).filePath(name);
    auto all = older;
    for (const auto &name : names)
        all.append({.key = key, .folder = folder, .name = name, .isDryRun = isDryRun});
    QList<PostedFile> left;
    // The last post of a file is what is in it.
    for (auto one = all.crbegin(); one != all.crend(); ++one) {
        const auto file = one->path();
        const bool isGone = !QFileInfo::exists(file) && QDir(one->folder).exists();
        if (one->name.isEmpty() || isGone || std::ranges::any_of(taken, [&](const QString &other) { return isSamePlace(other, file); }))
            continue;
        taken << file;
        left.prepend(*one);
    }
    return left;
}
