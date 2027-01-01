/**
 * @file
 * One value of a machine in the machine setup (DLG-CAM-04): what is typed or chosen, the other unit, where it is from and what to measure.
 */
#pragma once

#include <QJsonObject>
#include <QString>
#include <QWidget>

class QBoxLayout;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;

/** A field for a value that is typed, or one round button for each choice. It is empty while nobody said the value. */
class SetupField : public QWidget {
    Q_OBJECT
public:
    /** The way that the value is given. */
    enum Kind { Typed, ChosenInRow, ChosenInColumn };

    /** @param field a name of `fields` of `machine_setup` in the schema, also the object name of the control after `setup-` */
    SetupField(Kind kind, const QString &field, const QString &label, QWidget *parent = nullptr);

    const QString &field() const { return m_field; }
    /** Shows the value as the core has it, but not over what somebody typed and the core did not take. */
    void show(const QJsonObject &value);
    /** Why the core did not take what is in the field; empty when it did. */
    void refuse(const QString &problem);
    /** Shows what to measure in the colour of what is wrong, because the step cannot be left without the value (S1). */
    void setMarked(bool isMarked);
    /** Whether something was typed that commit() has not given away yet. */
    bool isPending() const;
    bool isRefused() const { return !m_problem.isEmpty(); }
    /** Gives away what was typed, if it is not what the core has. */
    void commit();
    void takeFocus();
    /** Shows in the empty field which value counts when nobody types one. */
    void setUsual(const QString &value);

signals:
    /** Somebody gave another value. */
    void changed(const QString &field, const QString &text);
    /** Something is being typed. */
    void typing();

private:
    void showChoices(const QJsonArray &choices, const QString &chosen);
    void showWords();

    QString m_field, m_label, m_known, m_measure, m_note, m_problem;
    bool m_isMarked = false;
    QBoxLayout *m_row;
    QLineEdit *m_edit = nullptr;
    QButtonGroup *m_buttons = nullptr;
    QLabel *m_other = nullptr;
    QLabel *m_words;
};

/** What the pages of the machine setup are made of. */
namespace setup_parts {

/** Words over several lines, never read as marked up. */
QLabel *lines(const QString &name, const QString &text = {});
/** Shows the words, and nothing at all for none. */
void say(QLabel &label, const QString &words);
/** A button that Enter in a field does not press. */
QPushButton *plainButton(const QString &text, const QString &name);

} // namespace setup_parts
