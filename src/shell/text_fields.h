/**
 * @file
 * The words, the font and what is missing of a text, for the panels of a text on a part and of one in a sketch (R-SKT-042).
 */
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

class Project;
class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class Settings;

/**
 * The rows Text and Font, and a line under them that names the characters the font does not have, which are shown in the built-in one
 * (C8), or the font of a text that this computer does not have (C5). The font chosen last is the first one offered the next time.
 */
class TextFields : public QObject {
    Q_OBJECT
public:
    /** What happens to a text whose font is not on this computer when its words change. */
    enum class LostFont {
        Refuses,  ///< The member picks another font first (SCR-SKETCH-05 S3).
        Replaces, ///< The built-in font takes its place, and the panel says so (R-FEAT-028 TC-3).
    };
    TextFields(Project &project, Settings &settings, LostFont lost, QObject *parent);

    /** Adds the rows to a form; the one of the words is called "Text" when it gets no other name. */
    void addTo(QFormLayout &form, const QString &wordsName = {});
    /** Shows or hides them. */
    void show(bool shown);
    /** Starts again: no words, and the font used last. */
    void reset();
    /** Shows a text that is there already. */
    void load(const QString &words, const QString &font);

    QLineEdit &words() const { return *m_words; }
    QComboBox &font() const { return *m_font; }
    /** What the line under the font says; empty when there is nothing to say. */
    QString note() const;
    /** Why the text cannot be written; empty when it can. */
    QString problem() const;
    /** Adds `words`, `font` and `letters` to the arguments of a command. */
    void addArguments(QJsonObject &args) const;
    /** Points of each outline of the text for a capital H of height 1, as the view `text_outlines` gives them. @param align left, centre or right */
    QJsonArray outlines(const QString &align) const;

    /** Whether an event is Enter in one of the fields. */
    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    /** Somebody changed the words or the font. */
    void edited();
    /** Enter was pressed in a field. */
    void entered();

private:
    void changed();
    void renew();
    QString usedFont() const;

    Project &m_project;
    Settings &m_settings;
    LostFont m_lost;
    QLineEdit *m_words;
    QComboBox *m_font;
    QLabel *m_note;
    QFormLayout *m_form = nullptr;
    QWidget *m_wordsRow = nullptr, *m_fontRow = nullptr;
    QString m_keptWords, m_keptFont; ///< Of a text that is there already, whose outlines stay while neither changes.
    QJsonArray m_letters;
    bool m_hasLetters = false, m_filling = false, m_shown = true, m_isFilled = false;
};
