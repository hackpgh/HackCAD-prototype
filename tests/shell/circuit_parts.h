// Puts parts of the library into the model of a test project.
#pragma once

#include "joinery_table.h"
#include "project.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

namespace circuit_parts {

/** Puts a library part into the model, this far along x and y. */
inline bool insert(Project &project, const QString &library, double x = 0, double y = 0) {
    using Qt::StringLiterals::operator""_s;
    QFile file(QStringLiteral(HACKCAD_DATA "/library/%1.json").arg(library));
    return file.open(QIODevice::ReadOnly) &&
           joinery_table::run(project, u"insert_part"_s,
                              {{u"file"_s, QString::fromUtf8(file.readAll())}, {u"at"_s, QJsonArray{1, 0, 0, 0, 1, 0, 0, 0, 1, x, y, 0}}});
}

} // namespace circuit_parts
