/**
 * @file
 * The column of a panel that begins with its title in bold.
 */
#pragma once

#include "interface_scale.h"

#include <QLabel>
#include <QString>
#include <QVBoxLayout>

/** Gives `panel` a column without margins, its parts 6 points apart, with `title` in bold at the top under this object name. */
inline QVBoxLayout *titledColumn(QWidget &panel, QLabel &title, const QString &objectName) {
    auto *layout = new QVBoxLayout(&panel);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    auto bold = title.font();
    bold.setBold(true);
    title.setFont(bold);
    title.setObjectName(objectName);
    layout->addWidget(&title);
    return layout;
}
