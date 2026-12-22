#include "translations.h"

#include "hackcad/hc_api.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QLocale>
#include <QWidget>
#include <QXmlStreamReader>

#include <algorithm>
#include <initializer_list>
#include <memory>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

QString keyOf(const QString &context, const QString &source, const QString &disambiguation) {
    return context + u'\x1f' + source + u'\x1f' + disambiguation;
}

/** One <message> of a .ts file. */
struct Entry {
    QString source, comment;
    QStringList forms;
    bool finished = false, counts = true; ///< counts: not vanished or obsolete, so a part of the file's share.
};

Entry readMessage(QXmlStreamReader &xml) {
    Entry entry;
    while (xml.readNextStartElement()) {
        const auto name = xml.name();
        if (name == "source"_L1)
            entry.source = xml.readElementText();
        else if (name == "comment"_L1)
            entry.comment = xml.readElementText();
        else if (name == "translation"_L1) {
            const auto type = xml.attributes().value("type"_L1);
            entry.counts = type != "vanished"_L1 && type != "obsolete"_L1;
            entry.finished = type.isEmpty();
            bool plural = false;
            QString text;
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isStartElement() && xml.name() == "numerusform"_L1) {
                    plural = true;
                    entry.forms << xml.readElementText();
                } else if (xml.isCharacters())
                    text += xml.text();
                else if (xml.isEndElement() && xml.name() == "translation"_L1)
                    break;
            }
            if (!plural)
                entry.forms = {text};
            entry.finished = entry.finished && std::any_of(entry.forms.begin(), entry.forms.end(), [](const QString &form) { return !form.isEmpty(); });
        } else
            xml.skipCurrentElement();
    }
    return entry;
}

/** A language's name in itself, starting with a capital: "Deutsch", "Português". */
QString nameOf(const QString &code) {
    auto name = QLocale(code).nativeLanguageName();
    if (name.isEmpty())
        return code;
    name[0] = name[0].toUpper();
    return name;
}

} // namespace

bool Catalogue::read(const QString &file) {
    QFile in(file);
    if (!in.open(QIODevice::ReadOnly))
        return false;
    QXmlStreamReader xml(&in);
    if (!xml.readNextStartElement() || xml.name() != "TS"_L1)
        return false;
    m_language = xml.attributes().value("language"_L1).toString();
    m_entries.clear();
    m_all = 0;
    while (xml.readNextStartElement()) {
        if (xml.name() != "context"_L1) {
            xml.skipCurrentElement();
            continue;
        }
        QString context;
        while (xml.readNextStartElement()) {
            if (xml.name() == "name"_L1)
                context = xml.readElementText();
            else if (xml.name() == "message"_L1) {
                const auto entry = readMessage(xml);
                m_all += entry.counts ? 1 : 0;
                if (entry.counts && entry.finished)
                    m_entries.insert(keyOf(context, entry.source, entry.comment), entry.forms);
            } else
                xml.skipCurrentElement();
        }
    }
    return !xml.hasError();
}

QString Catalogue::translate(const char *context, const char *source, const char *disambiguation, int n) const {
    const auto found = m_entries.constFind(keyOf(QString::fromUtf8(context), QString::fromUtf8(source), QString::fromUtf8(disambiguation)));
    if (found == m_entries.constEnd())
        return {}; // English then (C3)
    const auto &forms = *found;
    const auto form = n < 0 ? 0 : std::clamp<qsizetype>(pluralForm(m_language, n), 0, forms.size() - 1);
    return forms[form].isEmpty() ? QString() : forms[form];
}

int Catalogue::percentTranslated() const { return m_all == 0 ? 0 : int(m_entries.size() * 100 / m_all); }

int pluralForm(const QString &language, int n) {
    const auto code = language.section(u'_', 0, 0);
    const auto in = [&](std::initializer_list<const char *> codes) {
        return std::any_of(codes.begin(), codes.end(), [&](const char *one) { return code == QLatin1StringView(one); });
    };
    const int last = n % 10, lastTwo = n % 100;
    const bool few = last >= 2 && last <= 4 && (lastTwo < 12 || lastTwo > 14);
    if (in({"ja", "zh", "ko", "vi", "th", "id", "ms"}))
        return 0;
    if (code == "fr"_L1 || language == "pt_BR"_L1)
        return n > 1 ? 1 : 0;
    if (in({"ru", "uk", "be", "sr", "hr", "bs"}))
        return last == 1 && lastTwo != 11 ? 0 : few ? 1 : 2;
    if (code == "pl"_L1)
        return n == 1 ? 0 : few ? 1 : 2;
    if (in({"cs", "sk"}))
        return n == 1 ? 0 : n >= 2 && n <= 4 ? 1 : 2;
    return n == 1 ? 0 : 1;
}

QStringList translationFolders(const QString &memberFolder) {
    const auto app = QCoreApplication::applicationDirPath();
    QStringList folders{app + u"/translations"_s};
#ifdef Q_OS_MACOS
    folders << QDir::cleanPath(app + u"/../Resources/translations"_s);
#endif
    if (!memberFolder.isEmpty())
        folders << QDir(memberFolder).filePath(u"translations"_s);
    return folders;
}

QList<Language> languagesIn(const QStringList &folders) {
    QHash<QString, QString> files; // by code: the last folder's
    for (const auto &folder : folders)
        for (const auto &file : QDir(folder).entryInfoList({u"hackcad_*.ts"_s}, QDir::Files))
            if (const auto code = file.completeBaseName().mid(8); !code.isEmpty() && code != "en"_L1)
                files.insert(code, file.absoluteFilePath());
    QList<Language> found;
    for (auto it = files.cbegin(); it != files.cend(); ++it) {
        Catalogue catalogue;
        if (catalogue.read(it.value()))
            found << Language{.code = it.key(), .name = nameOf(it.key()), .file = it.value(), .percent = catalogue.percentTranslated()};
    }
    std::sort(found.begin(), found.end(), [](const Language &a, const Language &b) { return a.name.localeAwareCompare(b.name) < 0; });
    found.prepend(Language{.code = {}, .name = u"English"_s, .file = {}, .percent = 100});
    return found;
}

namespace {
std::optional<QString> atStart;
}

QString languageAtStart() { return atStart.value_or(QString()); }

QString useLanguage(const QString &code, const QStringList &folders) {
    static std::unique_ptr<Catalogue> used;
    if (used)
        QCoreApplication::removeTranslator(used.get());
    used.reset();
    const auto languages = languagesIn(folders);
    if (!atStart)
        atStart = code;
    const auto found = std::find_if(languages.begin(), languages.end(), [&](const Language &one) { return one.code == code; });
    if (code.isEmpty() || found == languages.end())
        return languages.first().name;
    auto catalogue = std::make_unique<Catalogue>();
    if (!catalogue->read(found->file))
        return languages.first().name;
    QCoreApplication::installTranslator(catalogue.get());
    used = std::move(catalogue);
    return found->name;
}

QString coreWords(const QString &english) {
    return english.isEmpty() ? english : QCoreApplication::translate("CoreWords", english.toUtf8().constData());
}

QHash<QString, std::pair<QString, QString>> coreMessages() {
    QHash<QString, std::pair<QString, QString>> messages;
    for (const auto &value : QJsonDocument::fromJson(hc_messages()).object()["messages"_L1].toArray()) {
        const auto message = value.toObject();
        messages.insert(message["id"_L1].toString(), {message["one"_L1].toString(), message["other"_L1].toString()});
    }
    return messages;
}

QString sayMessage(const QJsonObject &message) {
    static const auto english = coreMessages();
    const auto id = message["id"_L1].toString();
    const auto values = message["values"_L1].toObject();
    const auto forms = english.value(id, {id, id});
    const int count = values.contains("count"_L1) ? values["count"_L1].toInt() : -1;
    // The source is the English for several; the ID tells apart two messages with the same English.
    auto text = QCoreApplication::translate("CoreMessage", forms.second.toUtf8().constData(), id.toUtf8().constData(), count);
    if (text == forms.second)
        text = count == 1 ? forms.first : forms.second; // not translated: English, in its own form for one
    for (auto it = values.begin(); it != values.end(); ++it)
        text.replace(u'{' + it.key() + u'}', it->isDouble() ? QLocale().toString(it->toDouble()) : it->toString());
    return text;
}

void showsWordsFrom(QWidget &part, WordsFrom from) {
    part.setProperty("wordsFrom", from == WordsFrom::data ? u"data"_s : u"core"_s);
}
