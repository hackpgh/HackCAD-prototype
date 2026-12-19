/**
 * @file
 * A field that renames a part, a sketch or a step: in place over a row of a list (R-APP-028), or in the Properties panel (R-APP-029).
 */
#pragma once

#include <QFrame>
#include <QString>

#include <functional>

class Project;
class QLabel;
class QLineEdit;

/**
 * A name field, with the reason under it when a name is refused (SCR-MODEL-01.I6, S6). Enter hands the name to `keep`, which says
 * why not, or nothing when it took it.
 *
 * Over a row it closes once a name is taken: Esc, a click elsewhere or the focus leaving close it and keep the old name, and it
 * deletes itself when it closes. In the Properties panel it stays: leaving it keeps a changed name as Enter does, and Esc, or
 * leaving it with a name that is refused, puts the old name back (R-APP-029 C3).
 */
class NameField : public QFrame {
    Q_OBJECT
public:
    /** Says why a name was not taken; empty when it was. */
    using Keep = std::function<QString(const QString &name)>;

    /** A field with `name` selected, over `row` of `parent`, which it is a child of. */
    NameField(const QString &name, const QRect &row, Keep keep, QWidget *parent);
    /** A field labelled "Name" that stays, for the Properties panel; it shows a name with showName(). */
    explicit NameField(Keep keep, QWidget *parent = nullptr);

    /** Puts the field over the row, which moved. */
    void place(const QRect &row);
    /**
     * Shows the name of what the panel field renames. For something else (`another`), what was typed and the reason go; for the same
     * thing, a name changed elsewhere, what was typed stays while the field has the focus (C4).
     */
    void showName(const QString &name, bool another);
    /** The reason under the field; empty while there is none. */
    QString reason() const;
    /** Closes it and keeps the old name. */
    void cancel();

signals:
    /** It closed, with or without a new name. */
    void closed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void build();
    bool enter();
    void leave();
    void say(const QString &why);

    QLineEdit *m_edit;
    QLabel *m_reason;
    QString m_old;
    Keep m_keep;
    bool m_stays = false; ///< In the Properties panel.
    bool m_closing = false;
};

/**
 * Renames a part or a feature of the project as one step of undo, with the commands rename_part and rename_feature (R-APP-028 C7);
 * says why not when the core refuses the name (C5).
 */
QString renameIn(Project &project, const QString &id, const QString &name);
