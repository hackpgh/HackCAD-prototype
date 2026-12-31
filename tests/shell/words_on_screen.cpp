#include "words_on_screen.h"

#include "project.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QAccessible>
#include <QComboBox>
#include <QFileInfo>
#include <QGroupBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QLocale>
#include <QRegularExpression>
#include <QScrollArea>
#include <QTabBar>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QTreeView>
#include <QWidget>

#include <algorithm>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr int MOST_ROWS = 200; ///< Of a list or a tree: more show only when scrolled to.

QString describe(const QWidget &part) {
    return QLatin1StringView(part.metaObject()->className()) + u" \""_s + part.objectName() + u'"';
}

/** A label's text as it is seen, without the marks of rich text. */
QString plain(const QString &text, Qt::TextFormat format) {
    const bool rich = format == Qt::RichText || (format == Qt::AutoText && Qt::mightBeRichText(text));
    return rich ? QTextDocumentFragment::fromHtml(text).toPlainText() : text;
}

/** The rows that a list or tree shows, and those under rows that are open. */
void rowsOf(const QAbstractItemView &view, const QModelIndex &parent, QStringList &texts) {
    const auto *model = view.model();
    for (int row = 0; model && row < model->rowCount(parent) && texts.size() < MOST_ROWS; ++row)
        for (int column = 0; column < model->columnCount(parent); ++column) {
            const auto index = model->index(row, column, parent);
            texts << index.data(Qt::DisplayRole).toString();
            const auto *tree = qobject_cast<const QTreeView *>(&view);
            if (column == 0 && tree && tree->isExpanded(index))
                rowsOf(view, index, texts);
        }
}

/** Whether the shell declared where the words of a part, or of what holds it, come from: data or a finished sentence of the core. */
bool wordsFromElsewhere(const QWidget &part) {
    for (const auto *at = &part; at; at = at->isWindow() ? nullptr : at->parentWidget())
        if (at->property("wordsFrom").isValid())
            return true;
    return false;
}

/** The texts that a part shows, as they are seen. */
QStringList textsOf(const QWidget &part) {
    QStringList texts;
    if (const auto *label = qobject_cast<const QLabel *>(&part))
        texts << plain(label->text(), label->textFormat());
    else if (const auto *button = qobject_cast<const QAbstractButton *>(&part))
        texts << QString(button->text()).remove(QRegularExpression(u"&(?!&)"_s));
    else if (const auto *box = qobject_cast<const QComboBox *>(&part); box && !box->isEditable())
        texts << box->currentText();
    else if (const auto *line = qobject_cast<const QLineEdit *>(&part))
        texts << line->placeholderText();
    else if (const auto *group = qobject_cast<const QGroupBox *>(&part))
        texts << group->title();
    else if (const auto *tabs = qobject_cast<const QTabBar *>(&part))
        for (int i = 0; i < tabs->count(); ++i)
            texts << tabs->tabText(i);
    else if (const auto *view = qobject_cast<const QAbstractItemView *>(&part))
        rowsOf(*view, view->rootIndex(), texts);
    else if (const auto *page = qobject_cast<const QTextEdit *>(&part); page && page->isReadOnly())
        texts << page->toPlainText();
    else if (const auto *lines = qobject_cast<const QPlainTextEdit *>(&part); lines && lines->isReadOnly())
        texts << lines->toPlainText();
    if (part.isWindow())
        texts << part.windowTitle();
    texts.removeAll(QString());
    return texts;
}

/** What is left of a text without its marked pieces, the names in it, file names, numbers and units. */
QString unmarkedPart(QString text, const QStringList &names) {
    static const QRegularExpression innermost(u"\\[!! ((?:(?!\\[!! |!!\\]).)*?) !!\\]"_s, QRegularExpression::DotMatchesEverythingOption);
    for (qsizetype before = -1; before != text.size();) {
        before = text.size();
        text.replace(innermost, u" "_s);
    }
    for (const auto &name : names)
        text.replace(name, u" "_s);
    text.replace(u"HackCAD"_s, u" "_s); // a name in every language
    static const QRegularExpression files(u"\\S*[/\\\\]\\S*|\\S+\\.[A-Za-z0-9]{2,6}\\b"_s);
    text.replace(files, u" "_s);
    static const QRegularExpression keys(u"(?:[⌘⌃⌥⇧]|\\b(?:Ctrl|Shift|Alt|Meta|Cmd)\\+)+\\S*"_s);
    text.replace(keys, u" "_s);
    for (int month = 1; month <= 12; ++month)
        text.replace(QRegularExpression(u"\\b"_s + QLocale().monthName(month, QLocale::ShortFormat) + u"\\b"_s), u" "_s);
    static const QRegularExpression units(
        u"\\b[A-Z]\\d+\\b|\\b(mm|cm|m|in|ft|inch|deg|rad|ms|s|min|h|g|kg|px|pt|x|N|V|A|W|mA|mW|kB|MB|GB|B|K|°C|°|[A-Za-z])\\b|[\\d.,:;+\\-−–—×%°²³″′/()\\[\\]…·•|=<>@#*_\"'Øø≈]"_s);
    text.replace(units, u" "_s); // a single letter is an axis or a mark, such as X or A
    static const QRegularExpression letter(u"\\p{L}"_s);
    return text.contains(letter) ? text.simplified() : QString();
}

} // namespace

QString MarkingTranslator::translate(const char *, const char *source, const char *, int) const {
    return source && *source ? marked(QString::fromUtf8(source)) : QString();
}

QString MarkingTranslator::marked(const QString &text) { return u"[!! "_s + text + u" !!]"_s; }

QStringList namesIn(const Project &project) {
    QStringList names{project.name(), QFileInfo(project.path()).completeBaseName()};
    for (const auto &part : project.parts()) {
        names << part.name;
        for (const auto &feature : part.features)
            names << feature.name;
    }
    const auto sheets = QJsonDocument::fromJson(project.query(u"sheets"_s).value_or(QByteArray())).object()[u"sheets"].toArray();
    for (const auto &sheet : sheets)
        names << sheet[u"name"].toString();
    const auto jobs = QJsonDocument::fromJson(project.query(u"jobs"_s).value_or(QByteArray())).object()[u"jobs"].toArray();
    for (const auto &job : jobs)
        names << job[u"name"].toString();
    const auto assembly = QJsonDocument::fromJson(project.query(u"assembly"_s).value_or(QByteArray())).object();
    for (const auto &list : {assembly[u"instances"], assembly[u"assemblies"]})
        for (const auto &one : list.toArray())
            names << one[u"name"].toString();
    const auto links = QJsonDocument::fromJson(project.query(u"links"_s).value_or(QByteArray())).object()[u"links"].toArray();
    for (const auto &link : links)
        names << link[u"name"].toString();
    const auto circuit = QJsonDocument::fromJson(project.query(u"netlist"_s).value_or(QByteArray())).object();
    for (const auto &net : circuit[u"nets"].toArray())
        names << net[u"name"].toString() << net[u"shown"].toString();
    for (const auto &part : circuit[u"parts"].toArray())
        names << part[u"designator"].toString();
    for (const auto &cable : circuit[u"cables"].toArray())
        names << cable[u"name"].toString();
    names.removeAll(QString());
    names.removeDuplicates();
    std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) { return a.size() > b.size(); }); // "Extrude 12" before "Extrude 1"
    return names;
}

QStringList unmarkedTexts(const QWidget &window, const QStringList &names) {
    QStringList found;
    auto parts = window.findChildren<const QWidget *>();
    parts.prepend(&window);
    for (const auto *part : parts) {
        if (!part->isVisible() || part->window() != &window || wordsFromElsewhere(*part))
            continue;
        for (const auto &text : textsOf(*part))
            if (!unmarkedPart(text, names).isEmpty())
                found << describe(*part) + u": "_s + text;
    }
    return found;
}

QStringList unnamedControls(const QWidget &window) {
    QStringList found;
    for (auto *part : window.findChildren<QWidget *>()) {
        if (!part->isVisible() || part->window() != &window || !(part->focusPolicy() & Qt::TabFocus) || part->focusProxy())
            continue;
        if (const auto *above = part->parentWidget(); qobject_cast<const QAbstractSpinBox *>(above) || qobject_cast<const QComboBox *>(above))
            continue; // the line of a spin box or of a list to type in: the box has the name
        if (qobject_cast<const QScrollArea *>(part))
            continue; // what it holds has the names; a reader passes the frame by
        const auto *about = QAccessible::queryAccessibleInterface(part);
        if (!about || about->text(QAccessible::Name).trimmed().isEmpty())
            found << describe(*part) + u" has no name"_s;
    }
    return found;
}
