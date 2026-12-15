/**
 * @file
 * The sizes of the shape that is being drawn.
 */
#pragma once

#include "project.h"
#include "sketch_shape.h"

#include <QFrame>
#include <QLineEdit>
#include <QList>
#include <QPointF>
#include <QRect>
#include <QString>

#include <optional>
#include <vector>

class QFormLayout;
class QLabel;

/** Shows a size until somebody types another one. */
class SizeField : public QLineEdit {
    Q_OBJECT
public:
    explicit SizeField(QWidget *parent) : QLineEdit(parent) { setObjectName(QStringLiteral("sketchValue")); }

    /** Shows the size that the mouse gives; what was typed stays. */
    void measure(const QString &text);
    /** Whether somebody typed it. */
    bool isTyped() const { return m_typed; }
    /** Shows the size that the mouse gives instead of what was typed. */
    void forget();
    /** Types a character, as if it were the first one. */
    void start(const QString &character);

signals:
    /** The text that was typed, or whether it was, is different. */
    void typed();
    /** Enter. */
    void accepted();
    /** A key went down or up, and these are down now. */
    void held(Qt::KeyboardModifiers modifiers);

protected:
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QString m_measured;
    bool m_typed = false;
};

/**
 * The fields at the pointer while a shape is drawn, SCR-SKETCH-01.E4: typing replaces the size that the mouse gives, Tab goes to the
 * next one and Enter accepts. Why a size cannot be is said under them.
 */
class SketchValues : public QFrame {
    Q_OBJECT
public:
    /** Fields over a view, for a project. Both must live as long. */
    SketchValues(Project &project, QWidget &view, bool needsWindow);

    /** Offers these sizes; nothing that was typed stays, unless they are the same as before. */
    void offer(const QList<SketchShape::Size> &sizes);
    /** Forgets what was typed. */
    void forget();
    /** Shows what the sizes are by the mouse. Those that it does not know yet are empty. */
    void measure(const std::vector<double> &sizes);
    /** What was typed into a field: millimetres, or a number; nothing when that was nothing or cannot be read. */
    std::optional<double> typed(int field) const;
    /** Whether something was typed into any field, and into all. */
    bool isTyped() const;
    bool isAllTyped() const;
    /** Why the text of a field is no size; empty when all can be read. */
    const QString &problem() const { return m_problem; }
    /** Says why this cannot be drawn, or nothing. */
    void setReason(const QString &reason);
    /** Types a character into the first field that has nothing typed in it. */
    void type(const QString &character);
    /**
     * Takes a key that came to the view while the fields are shown, before it is a shortcut: what a size begins with goes into
     * the first field, and Tab goes there. With `negative` a minus is such a key. False when it is none of these.
     */
    bool take(QKeyEvent &event, bool negative);
    /** Puts the focus into the first field. */
    void enter();
    /** Whether a field has the focus. */
    bool isEntered() const;
    /** Moves beside the pointer, inside the view; stays where it is while somebody types in it. */
    void follow(const QPointF &pointer);

signals:
    /** Something else was typed. */
    void changed();
    /** Enter in a field. */
    void accepted();
    /** A key went down or up in a field, and these are down now. */
    void held(Qt::KeyboardModifiers modifiers);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool focusNextPrevChild(bool next) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void read();
    void place();
    QList<QRect> inTheWay() const;
    void placeLater();

    Project &m_project;
    QList<SketchShape::Size> m_sizes;
    QList<SizeField *> m_fields;
    std::vector<std::optional<double>> m_typed;
    QFormLayout *m_form;
    QLabel *m_reason;
    QString m_problem;
    QPointF m_pointer;
};
