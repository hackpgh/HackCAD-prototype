/**
 * @file
 * A field that renames a row of a list in place (R-APP-028).
 */
#pragma once

#include <QFrame>
#include <QString>

#include <functional>

class QLabel;
class QLineEdit;

/**
 * A name field over a row, with the reason under it when a name is refused (SCR-MODEL-01.I6). Enter hands the name to `keep`, which
 * says why not, or nothing when it took it; then the field closes. Esc, a click elsewhere or the focus leaving close it and keep the
 * old name. It deletes itself when it closes.
 */
class NameField : public QFrame {
    Q_OBJECT
public:
    /** Says why a name was not taken; empty when it was. */
    using Keep = std::function<QString(const QString &name)>;

    /** A field with `name` selected, over `row` of `parent`, which it is a child of. */
    NameField(const QString &name, const QRect &row, Keep keep, QWidget *parent);

    /** Puts the field over the row, which moved. */
    void place(const QRect &row);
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
    void enter();
    void say(const QString &why);

    QLineEdit *m_edit;
    QLabel *m_reason;
    QString m_old;
    Keep m_keep;
    bool m_closing = false;
};
