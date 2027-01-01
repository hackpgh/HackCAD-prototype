/**
 * @file
 * Sentences about places of a circuit board, such as what of it is not milled (SCR-CAM-05, SCR-ELEC-02).
 */
#pragma once

#include "widget_forwards.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QWidget>

class WrappedLabel;

/** A line that says what the sentences are about, and the sentences below it. It is hidden while there are none. */
class PlaceList : public QWidget {
    Q_OBJECT
public:
    /** @param spoken the name of the list for a screen reader */
    PlaceList(const QString &name, const QString &spoken, QWidget *parent = nullptr);

    /** Shows these, each with its `text` and its place `at` if it has one. They come from the core. */
    void showPlaces(const QString &line, const QJsonArray &places);

signals:
    /** Somebody went to a sentence that has a place, also with the keys; `at` is that place as it was given. */
    void chosen(const QJsonObject &at);

private:
    void choose();

    WrappedLabel *m_line;
    QListWidget *m_list;
    QJsonArray m_places;
};
