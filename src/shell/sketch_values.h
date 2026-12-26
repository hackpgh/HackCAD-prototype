/**
 * @file
 * The sizes of the shape that is being drawn.
 */
#pragma once

#include "floating_card.h"
#include "parameters.h"
#include "project.h"
#include "sketch_shape.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QLatin1StringView>
#include <QLineEdit>
#include <QList>
#include <QPointF>
#include <QPointer>
#include <QString>

#include <functional>
#include <optional>
#include <vector>

class QFormLayout;
class QLabel;
class NameList;

/** Shows a size until somebody types another one: a number, or a formula with the names that it offers. */
class SizeField : public QLineEdit {
    Q_OBJECT
public:
    /** @param names gives the names that a formula in it can use */
    SizeField(std::function<QList<NameShown>()> names, QWidget *parent);

    /** Shows the size that the mouse gives; what was typed stays. */
    void measure(const QString &text);
    /** Whether somebody typed it. */
    bool isTyped() const { return m_typed; }
    /** The size that the mouse gives. */
    const QString &measured() const { return m_measured; }
    /** Shows the size that the mouse gives instead of what was typed. */
    void forget();
    /** Types a character, as if it were the first one. */
    void start(const QString &character);
    /** Shows a text as if somebody had typed it, without the focus. */
    void fill(const QString &text);
    /** Makes Up and Down step the number in it, for a count. */
    void setStepped(bool stepped) { m_stepped = stepped; }

signals:
    /** The text that was typed, or whether it was, is different. */
    void typed();
    /** Enter. */
    void accepted();
    /** A key went down or up, and these are down now. */
    void held(Qt::KeyboardModifiers modifiers);
    /** Up (1) or Down (-1) in a field for a count. */
    void stepped(int by);

protected:
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_measured;
    bool m_typed = false;
    bool m_stepped = false;
    NameList *m_names;
};

/**
 * The fields at the pointer while a shape is drawn, SCR-SKETCH-01.E4: typing replaces the size that the mouse gives, Tab goes to the
 * next one and Enter accepts. Why a size cannot be is said under them, and else what a formula comes to. Each field has a frame and
 * its name before it; a count has − and + after it, which Up and Down press. The line SCR-SKETCH-01.E16 under them says how they are
 * used, while setTeaching() asks for it (R-SKT-053).
 */
class SketchValues : public FloatingCard {
    Q_OBJECT
public:
    /** Fields over a view, for a project. Both must live as long. */
    SketchValues(Project &project, QWidget &view, bool needsWindow);

    /** Names the card, and what is in it, for a tool that has one of its own: no two parts of a window have the same name. */
    void nameFor(QLatin1StringView clause, const QString &title, const QString &tool);
    /** Keeps off a panel that lies over the view in a narrow window; `inside` is anything in that panel. */
    void keepOff(QWidget &inside);
    /** The ID of the sketch that the sizes are for, whose names count in formulas. */
    void setOwner(const QString &sketch) { m_owner = sketch; }
    /** Offers these sizes; nothing that was typed stays, unless they are the same as before. */
    void offer(const QList<SketchShape::Size> &sizes);
    /** Forgets what was typed. */
    void forget();
    /** Forgets what was typed into one field. */
    void forget(int field);
    /** Shows a formula in a field as if somebody had typed it, as for a step that is opened again. */
    void fill(int field, const QString &text);
    /** Shows the line that says how the fields are used, or hides it (R-SKT-053 C2). */
    void setTeaching(bool teaching);
    /** Shows what the sizes are by the mouse. Those that it does not know yet are empty. */
    void measure(const std::vector<double> &sizes);
    /** The whole number that was typed into a field for one; nothing when that was nothing or cannot be read. */
    std::optional<int> count(int field) const;
    /** What was typed into a field, for a command: millimetres, or a formula; null when that was nothing or cannot be read. */
    QJsonValue size(int field) const;
    /** The new parameters that the sizes need, as the argument `create` of the command that uses them. */
    QJsonArray created() const { return createArgument(m_create); }
    /**
     * Asks for the values of names that nobody has made yet (R-PRM-006 C4). To be called before typed sizes are used.
     * @return false when somebody cancelled; the text is still there then, and nothing may be drawn
     */
    bool askForNames();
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
    bool isEntered() const override;
    /** Moves beside the pointer, inside the view; stays where it is while somebody types in it. */
    void follow(const QPointF &pointer);
    /** Moves beside a point, also while somebody types in it: the view under it moved. */
    void moveBeside(const QPointF &point);

signals:
    /** Something else was typed. */
    void changed();
    /** Enter in a field. */
    void accepted();
    /** A key went down or up in a field, and these are down now. */
    void held(Qt::KeyboardModifiers modifiers);
    /** Up, Down, − or + made a count one more or one less: this is the number now, within its limits (R-SKT-053 C4). */
    void stepped(int field, int count);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    bool focusNextPrevChild(bool next) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    /** What was typed into a field. */
    struct Typed {
        QJsonValue value; ///< As size() gives it, or a whole number.
        QStringList unknown;
    };

    void read();
    QString readSize(int field);
    void stepCount(int field, int by);
    QWidget *withSteps(int field);
    void place();
    void placeLater();

    Project &m_project;
    QList<SketchShape::Size> m_sizes;
    QList<SizeField *> m_fields;
    QList<QWidget *> m_rows; ///< What stands beside the name of each size: the field, or the field with its − and +.
    std::vector<Typed> m_typed;
    QList<NewParameter> m_create; ///< What somebody gave for new names in the fields.
    QString m_owner;
    QFormLayout *m_form;
    QLabel *m_reason;
    QLabel *m_how; ///< SCR-SKETCH-01.E16.
    bool m_teaching = true;
    QString m_problem;
    QString m_results; ///< What the formulas come to.
    QPointF m_pointer;
    QPointer<QWidget> m_panel; ///< What keepOff() was told, beside the view in the window.
};
