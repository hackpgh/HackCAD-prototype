#pragma once
// The languages of the words (R-APP-027): English is the source, written in the code with tr(); a translation is a Qt Linguist
// file, hackcad_<language>.ts, read when the app starts from a folder beside the app or from the member's folder, so a
// community translation needs no new build (C4). An entry it lacks shows in English (C3). Project data never passes through
// here: names, formulas and numbers in files stay as they are in every language (C6).

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <QTranslator>

#include <utility>

class QWidget;

/** A catalogue read from a .ts file: its finished entries, with the forms of each plural (C5). */
class Catalogue : public QTranslator {
public:
    /** Reads a .ts file; false when it can't be read or is not one. */
    bool read(const QString &file);
    QString translate(const char *context, const char *source, const char *disambiguation, int n) const override;
    bool isEmpty() const override { return m_entries.isEmpty(); }
    QString languageCode() const { return m_language; }
    /** The share of the entries in the file that are translated, 0 to 100. */
    int percentTranslated() const;

private:
    QString m_language;
    QHash<QString, QStringList> m_entries; ///< By context, source and disambiguation: one form, or one for each plural form.
    int m_all = 0;
};

/** Which of a language's plural forms is used for n: 0 for the first, as the forms are ordered in a .ts file. */
int pluralForm(const QString &language, int n);

/** A language that HackCAD can show. */
struct Language {
    QString code; ///< Such as "de" or "pt_BR"; empty for English.
    QString name; ///< In that language, such as "Deutsch".
    QString file; ///< Empty for English.
    int percent = 100;
};

/** The folders that translations are read from, the member's last: hers is used for a language that both have. */
QStringList translationFolders(const QString &memberFolder);
/** English, then the languages that have a file in the folders, by name. */
QList<Language> languagesIn(const QStringList &folders);
/** Shows the words in a language from now on; English for an empty code or a language without a file. Its name, or English. */
QString useLanguage(const QString &code, const QStringList &folders);
/** The language that the first useLanguage() chose, in which the windows that were made since show; empty for English. */
QString languageAtStart();

/** A fixed text that the core's data gives in English, such as the name of a tool or a project type, in the member's language. */
QString coreWords(const QString &english);

/** A message from the core, {"id": …, "values": {…}}, as a sentence in the member's language (R-APP-027 C2, C5). */
QString sayMessage(const QJsonObject &message);
/** The core's register of messages, from hc_messages(): by ID, the English forms for one and for several. */
QHash<QString, std::pair<QString, QString>> coreMessages();

/** Where the words that a part shows come from, when the shell did not write them: the member's or a library's data, which is
 *  never translated, or a sentence that the core finished in English, which a later version sends as a message (C2). The
 *  test of every screen in a marked language (TC-1) checks the rest. */
enum class WordsFrom { data, core };
void showsWordsFrom(QWidget &part, WordsFrom from);
