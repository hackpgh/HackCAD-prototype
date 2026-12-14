/**
 * @file
 * Which names a project may have.
 */
#pragma once

#include <QString>

/**
 * Says what is wrong with the name of a new project, or nothing when it can be used. A name becomes the name of a file,
 * and has to work on Windows too, wherever it was given. An empty one is fine: the project is then "untitled".
 */
QString nameProblem(const QString &name);

/** What to call a project: its name, or "untitled" when it has none. */
QString nameOr(const QString &name);
