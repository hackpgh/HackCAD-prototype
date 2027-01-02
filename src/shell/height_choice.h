/**
 * @file
 * Whether the isolation cuts of a setup follow the measured copper, in the panel of an isolation (SCR-CAM-05 E6, R-CAM-037).
 */
#pragma once

#include "widget_forwards.h"

#include <QJsonObject>
#include <QWidget>

class WrappedLabel;

/** Off or On, with the points measured so far, and the way to the dialog that measures them. */
class HeightChoice : public QWidget {
    Q_OBJECT
public:
    explicit HeightChoice(QWidget *parent = nullptr);

    /** Shows a view `height_map` of the core; an empty one while it is not known. */
    void showMap(const QJsonObject &map);

signals:
    /** The height map is to be on, or off. */
    void switched(bool isOn);
    /** The heights are to be measured or looked at. */
    void opened();

private:
    QRadioButton *m_off, *m_on;
    WrappedLabel *m_words;
    QPushButton *m_open;
};
