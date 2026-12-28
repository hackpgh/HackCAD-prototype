/**
 * @file
 * The rows for where something lies on a face, and how it is turned: numbers that a drag in the view changes too.
 */
#pragma once

#include <QJsonObject>
#include <QObject>
#include <QPointF>

class LengthField;
class Project;
class QDoubleSpinBox;
class QFormLayout;
class QToolButton;
class QWidget;

/** How far to the right and up from the middle, with a cross that puts it back there, and the angle (SCR-MODEL-14 E5). */
class PlaceFields : public QObject {
    Q_OBJECT
public:
    PlaceFields(Project &project, QObject *parent);

    /** Adds the rows to a form. */
    void addTo(QFormLayout &form);
    /** Shows or hides the position and the angle. */
    void show(bool position, bool angle);
    /** Shows the place of the arguments of a command; the middle, not turned, for none. */
    void load(const QJsonObject &settings);
    /** Adds `x`, `y` and `angle`, those that are not 0. */
    void addArguments(QJsonObject &args) const;
    /** In mm to the right and up. */
    QPointF position() const;
    /** Puts it somewhere else; edited() follows. */
    void setPosition(const QPointF &at);
    /** Takes what is being typed. */
    void read();

    LengthField &right() const { return *m_right; }
    LengthField &up() const { return *m_up; }
    QDoubleSpinBox &angle() const { return *m_angle; }

signals:
    void edited();

private:
    void changed();

    LengthField *m_right, *m_up;
    QToolButton *m_middle;
    QDoubleSpinBox *m_angle;
    QFormLayout *m_form = nullptr;
    QWidget *m_row = nullptr;
    bool m_filling = false;
};
