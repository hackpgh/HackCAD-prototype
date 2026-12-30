/**
 * @file
 * A mode that reads what it shows of the project again soon after a change.
 */
#pragma once

#include "project.h"

#include <QTimer>

/**
 * Starts `soon` after every change of the project that can change what `mode` reads of it, while the mode is shown; several
 * changes in a row start it anew, so that they are read once.
 */
template <typename Mode> void readSoonAfterChanges(const Project &project, Mode &mode, QTimer &soon) {
    const auto start = [&mode, &soon] {
        if (mode.isShown())
            soon.start();
    };
    for (const auto changed : {&Project::changed, &Project::opened, &Project::unitsChanged, &Project::rebuildMoved})
        QObject::connect(&project, changed, &mode, start);
    QObject::connect(&project, &Project::bodiesChanged, &mode, start);
}
