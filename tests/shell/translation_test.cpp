// Translations as files beside the app or in the member's folder (R-APP-027): read without a new build, English where an entry is
// missing, plurals and words in another order, and project data the same in every language.
#include "translations.h"
#include "value_form.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QLocale>
#include <QTemporaryDir>
#include <QtTest>

namespace {

/** A .ts file as Qt Linguist writes it: each entry a context, an English source and what it becomes; "~" leaves it unfinished. */
struct Entry {
    QString context, source, translation, comment;
    QStringList forms; ///< For a text with a count.
};

void writeCatalogue(const QString &file, const QString &language, const QList<Entry> &entries) {
    QFile out(file);
    QVERIFY(out.open(QIODevice::WriteOnly));
    QString text = u"<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<!DOCTYPE TS>\n<TS version=\"2.1\" language=\"%1\" sourcelanguage=\"en\">\n"_s.arg(language);
    const auto escaped = [](const QString &plain) { return plain.toHtmlEscaped(); };
    for (const auto &entry : entries) {
        text += u"<context><name>%1</name><message%2><source>%3</source>"_s.arg(entry.context, entry.forms.isEmpty() ? QString() : u" numerus=\"yes\""_s,
                                                                             escaped(entry.source));
        if (!entry.comment.isEmpty())
            text += u"<comment>%1</comment>"_s.arg(escaped(entry.comment));
        if (!entry.forms.isEmpty()) {
            text += u"<translation>"_s;
            for (const auto &form : entry.forms)
                text += u"<numerusform>%1</numerusform>"_s.arg(escaped(form));
            text += u"</translation>"_s;
        } else if (entry.translation == u"~"_s)
            text += u"<translation type=\"unfinished\"></translation>"_s;
        else
            text += u"<translation>%1</translation>"_s.arg(escaped(entry.translation));
        text += u"</message></context>\n"_s;
    }
    out.write((text + u"</TS>\n"_s).toUtf8());
}

QString say(const char *source) { return QCoreApplication::translate("TranslationTest", source); }

QJsonObject exported(int count) {
    return QJsonDocument::fromJson(R"({"id":"bodies exported","values":{"count":)" + QByteArray::number(count) + "}}").object();
}

} // namespace

class TranslationTest : public QObject {
    Q_OBJECT
private slots:
    void cleanup() {
        useLanguage({}, {});
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    }

    // C4, C3: a file put in the member's folder is a language at the next start, without a new build; what it lacks shows in English.
    void aFileIsALanguage() {
        QTemporaryDir member;
        QVERIFY(QDir(member.path()).mkpath(u"translations"_s));
        writeCatalogue(member.filePath(u"translations/hackcad_de.ts"_s), u"de_DE"_s,
                       {{.context = u"TranslationTest"_s, .source = u"Save"_s, .translation = u"Speichern"_s, .comment = {}, .forms = {}},
                        {.context = u"TranslationTest"_s, .source = u"Open"_s, .translation = u"~"_s, .comment = {}, .forms = {}}});
        const auto folders = translationFolders(member.path());
        QCOMPARE(folders.last(), QDir(member.path()).filePath(u"translations"_s));
        const auto languages = languagesIn(folders);
        QCOMPARE(languages.size(), 2);
        QCOMPARE(languages[0].name, u"English"_s);
        QCOMPARE(languages[1].code, u"de"_s);
        QCOMPARE(languages[1].name, u"Deutsch"_s);
        QCOMPARE(languages[1].percent, 50); // S2 of DLG-SHELL-03

        QCOMPARE(useLanguage(u"de"_s, folders), u"Deutsch"_s);
        QCOMPARE(say("Save"), u"Speichern"_s);
        QCOMPARE(say("Open"), u"Open"_s); // unfinished: English
        QCOMPARE(say("Close"), u"Close"_s);
        QCOMPARE(useLanguage(u"fr"_s, folders), u"English"_s); // no file for it
        QCOMPARE(say("Save"), u"Save"_s);
    }

    // C2, C5, TC-2: the core's message for 1 and for 3, in a language that puts the number first and has a form for each.
    void aMessageInTwoForms() {
        QCOMPARE(sayMessage(exported(1)), u"Exported 1 body"_s);
        QCOMPARE(sayMessage(exported(3)), u"Exported 3 bodies"_s);
        QTemporaryDir member;
        QVERIFY(QDir(member.path()).mkpath(u"translations"_s));
        writeCatalogue(member.filePath(u"translations/hackcad_de.ts"_s), u"de_DE"_s,
                       {{.context = u"CoreMessage"_s,
                         .source = u"Exported {count} bodies"_s,
                         .translation = {},
                         .comment = u"bodies exported"_s,
                         .forms = {u"{count} Körper wurde exportiert"_s, u"{count} Körper wurden exportiert"_s}}});
        useLanguage(u"de"_s, translationFolders(member.path()));
        QCOMPARE(sayMessage(exported(1)), u"1 Körper wurde exportiert"_s);
        QCOMPARE(sayMessage(exported(3)), u"3 Körper wurden exportiert"_s);
        QVERIFY(coreMessages().contains(u"bodies exported"_s));
    }

    // C5: which form a count takes, in languages with one, two and three forms.
    void pluralForms() {
        QCOMPARE(pluralForm(u"de_DE"_s, 1), 0);
        QCOMPARE(pluralForm(u"de_DE"_s, 0), 1);
        QCOMPARE(pluralForm(u"fr_FR"_s, 0), 0);
        QCOMPARE(pluralForm(u"fr_FR"_s, 2), 1);
        QCOMPARE(pluralForm(u"ja_JP"_s, 5), 0);
        QCOMPARE(pluralForm(u"ru_RU"_s, 21), 0);
        QCOMPARE(pluralForm(u"ru_RU"_s, 22), 1);
        QCOMPARE(pluralForm(u"ru_RU"_s, 12), 2);
        QCOMPARE(pluralForm(u"pl_PL"_s, 1), 0);
        QCOMPARE(pluralForm(u"pl_PL"_s, 24), 1);
        QCOMPARE(pluralForm(u"pl_PL"_s, 25), 2);
        QCOMPARE(pluralForm(u"cs_CZ"_s, 3), 1);
    }

    // C6, TC-3: a project made in a language with a decimal comma, half translated, is saved as one made in English.
    void theDataStaysTheSame() {
        const auto saved = [](const QString &file) {
            Project project;
            if (!add(project, "wall", "2.4") || !runCommand(project, "create_part", R"({"name":"Part"})")
                || !runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":40,"distance":10})") || !project.save(file))
                return QByteArray();
            QFile in(file);
            return in.open(QIODevice::ReadOnly) ? in.readAll() : QByteArray();
        };
        QTemporaryDir folder;
        const auto english = saved(folder.filePath(u"english.hackcad"_s));
        QVERIFY(!english.isEmpty());

        QVERIFY(QDir(folder.path()).mkpath(u"translations"_s));
        writeCatalogue(folder.filePath(u"translations/hackcad_de.ts"_s), u"de_DE"_s,
                       {{.context = u"TranslationTest"_s, .source = u"Save"_s, .translation = u"Speichern"_s, .comment = {}, .forms = {}},
                        {.context = u"TranslationTest"_s, .source = u"Open"_s, .translation = u"~"_s, .comment = {}, .forms = {}}});
        useLanguage(u"de"_s, translationFolders(folder.path()));
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        QCOMPARE(say("Open"), u"Open"_s); // the missing half shows in English (C3)
        const auto german = saved(folder.filePath(u"german.hackcad"_s));
        QCOMPARE(german, english);
        QVERIFY(german.contains("2.4"));
        QVERIFY(german.contains("Extrude 1"));
        Project opened;
        QVERIFY(opened.open(folder.filePath(u"german.hackcad"_s)));
        QCOMPARE(named(opened, u"wall"_s).text, u"2.4"_s);
    }
};

QTEST_MAIN(TranslationTest)
#include "translation_test.moc"
