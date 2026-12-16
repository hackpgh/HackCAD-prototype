/**
 * @file
 * A field for a value over the 3D view, where the value is shown.
 */
#pragma once

#include "value_dialog.h"

#include <QFrame>
#include <QPointer>
#include <QRect>
#include <QSize>

class Project;
class QKeyEvent;
class QLabel;
class QVBoxLayout;
class ValueField;

/**
 * Asks for a value on its own label in the view, SCR-SKETCH-04.E3: one ValueField with what it is called above it. Enter and Tab use
 * what is typed, Esc leaves all as it was. A value that cannot be used keeps the field open, which says why. One is enough for a view.
 */
class ValueInPlace : public QFrame {
    Q_OBJECT
public:
    /**
     * Works over a view, hidden until ask().
     * @param needsWindow whether the graphics card draws into the view's own window
     */
    ValueInPlace(Project &project, QWidget &view, bool needsWindow);

    /**
     * Asks for a value, with the keys in the field at once. An earlier one is dropped.
     * @param place where its label is in the view
     * @param isNew when nobody typed anything, Enter puts the value to use as it is: ValueToChange::apply gets an empty formula
     */
    void ask(const ValueToChange &value, const QRect &place, bool isNew = false);
    /** Whether somebody is asked. */
    bool isOpen() const { return !m_field.isNull(); }
    /** The label is somewhere else now, because the view was moved. */
    void follow(const QRect &place);
    /** Uses what is there as Enter does; false when it has no value, and then the field stays. */
    bool finish();
    /** Drops what is typed; false when nobody was asked. */
    bool escape();
    /** Types a key into the field when the view got it instead. */
    bool take(QKeyEvent &event);

signals:
    /** Nobody is asked any more; `used` when the value was put to use. */
    void closed(bool used);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void apply(const QString &formula);
    void entered();
    void close(bool used);
    void place();
    void placeLater();

    Project &m_project;
    ValueToChange m_value;
    QVBoxLayout *m_layout;
    QLabel *m_title, *m_note;
    QPointer<ValueField> m_field;
    QRect m_place;
    bool m_isNew = false, m_isTyped = false;
};
