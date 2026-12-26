#include "screen_check.h"

#include <QAbstractSpinBox>
#include <QAction>
#include <QComboBox>
#include <QFile>
#include <QGroupBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QStatusBar>
#include <QTabBar>
#include <QTableWidget>
#include <QTextDocumentFragment>
#include <QTextEdit>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QtTest>

#include <algorithm>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

QJsonObject readObject(const QString &path, QStringList &failures) {
    QFile file(path);
    QJsonParseError error{};
    if (file.open(QIODevice::ReadOnly)) {
        const auto document = QJsonDocument::fromJson(file.readAll(), &error);
        if (document.isObject())
            return document.object();
    }
    failures << u"%1 cannot be read: %2"_s.arg(path, file.error() ? file.errorString() : error.errorString());
    return {};
}

// "&Edit\tCtrl+E" is shown as "Edit".
QString withoutMnemonic(QString text) {
    static const QRegularExpression mnemonic(u"&(.)"_s);
    return text.section(u'\t', 0, 0).replace(mnemonic, u"\\1"_s);
}

void addMenu(const QMenu *menu, QStringList &words);

void addActions(const QList<QAction *> &actions, QStringList &words) {
    for (const auto *action : actions) {
        if (!action->isVisible())
            continue;
        words << withoutMnemonic(action->text());
        addMenu(action->menu(), words);
    }
}

void addMenu(const QMenu *menu, QStringList &words) {
    if (menu)
        addActions(menu->actions(), words);
}

// What one widget says itself. A control of a new sort needs a line here; until then its words count as missing.
void addWords(const QWidget &widget, QStringList &words) {
    if (const auto *button = qobject_cast<const QAbstractButton *>(&widget)) {
        if (button->text().isEmpty()) // a picture says its words in the tooltip
            words << button->accessibleName() << button->toolTip().simplified(); // a break in a long one is a space
        else
            words << withoutMnemonic(button->text());
    }
    if (const auto *button = qobject_cast<const QPushButton *>(&widget))
        addMenu(button->menu(), words);
    if (const auto *button = qobject_cast<const QToolButton *>(&widget))
        addMenu(button->menu(), words);
    if (const auto *label = qobject_cast<const QLabel *>(&widget)) {
        if (label->buddy())
            words << withoutMnemonic(label->text());
        else if (label->textFormat() == Qt::RichText || (label->textFormat() == Qt::AutoText && Qt::mightBeRichText(label->text())))
            words << QTextDocumentFragment::fromHtml(label->text()).toPlainText(); // a link says its text
        else
            words << label->text();
    }
    if (const auto *group = qobject_cast<const QGroupBox *>(&widget))
        words << withoutMnemonic(group->title());
    if (const auto *field = qobject_cast<const QLineEdit *>(&widget))
        words << field->placeholderText().section(u"   "_s, 0, 0); // a shortcut may follow
    if (const auto *field = qobject_cast<const QPlainTextEdit *>(&widget))
        words << field->placeholderText();
    if (const auto *field = qobject_cast<const QTextEdit *>(&widget))
        words << field->placeholderText();
    if (const auto *field = qobject_cast<const QAbstractSpinBox *>(&widget))
        words << field->toolTip().simplified(); // a number field says what it is for in the tooltip
    if (const auto *choice = qobject_cast<const QComboBox *>(&widget)) {
        for (int i = 0; i < choice->count(); ++i)
            words << choice->itemText(i);
    }
    if (const auto *list = qobject_cast<const QListWidget *>(&widget)) {
        for (int i = 0; i < list->count(); ++i)
            words << list->item(i)->text() << list->item(i)->data(Qt::AccessibleTextRole).toString().split(u", "_s);
    }
    if (const auto *tree = qobject_cast<const QTreeWidget *>(&widget)) {
        for (QTreeWidgetItemIterator it(const_cast<QTreeWidget *>(tree)); *it; ++it)
            for (int i = 0; i < tree->columnCount(); ++i)
                words << (*it)->text(i);
    }
    if (const auto *table = qobject_cast<const QTableWidget *>(&widget)) {
        for (int row = 0; row < table->rowCount(); ++row)
            for (int column = 0; column < table->columnCount(); ++column)
                if (const auto *cell = table->item(row, column))
                    words << cell->text().split(u", "_s) << cell->text();
    }
    if (const auto *tabs = qobject_cast<const QTabBar *>(&widget)) {
        for (int i = 0; i < tabs->count(); ++i) {
            if (tabs->isTabVisible(i))
                words << withoutMnemonic(tabs->tabText(i));
        }
    }
    addActions(widget.actions(), words);
}

// Everything a person can read in a part: its own words, those of the visible widgets in it, and its menus.
QStringList wordsOf(const QObject &part) {
    QStringList words;
    if (const auto *action = qobject_cast<const QAction *>(&part)) {
        words << withoutMnemonic(action->text());
        addMenu(action->menu(), words);
    } else if (const auto *widget = qobject_cast<const QWidget *>(&part)) {
        addWords(*widget, words);
        for (const auto *label : widget->window()->findChildren<QLabel *>()) { // a field says what its labels say
            if (label->buddy() == widget && label->isVisibleTo(widget->window()))
                addWords(*label, words);
        }
        for (const auto *child : widget->findChildren<QWidget *>()) {
            if (child->isVisibleTo(widget))
                addWords(*child, words);
        }
    }
    words.removeAll(QString());
    return words;
}

bool isShown(const QObject &part, const QWidget &window) {
    if (const auto *action = qobject_cast<const QAction *>(&part))
        return action->isVisible();
    const auto *widget = qobject_cast<const QWidget *>(&part);
    return widget && (widget == &window || widget->isVisibleTo(&window));
}

// Whether a control says a wording of the design: the same letters, where ‹name› stands for any text and a colon after
// a field's label does not count.
bool says(const QStringList &words, const QString &wording) {
    const auto bare = [](QString text) {
        text = text.trimmed();
        if (text.size() > 1 && text.endsWith(u':'))
            text.chop(1);
        return text;
    };
    static const QRegularExpression placeholder(u"‹[^›]*›"_s);
    QStringList fixed = bare(wording).split(placeholder);
    for (auto &text : fixed)
        text = QRegularExpression::escape(text);
    const QRegularExpression pattern(QRegularExpression::anchoredPattern(fixed.join(u".+"_s)));
    return std::any_of(words.begin(), words.end(), [&](const QString &text) { return pattern.match(bare(text)).hasMatch(); });
}

// The texts between quotation marks in a clause.
QStringList quotedIn(const QString &clause) {
    static const QRegularExpression quoted(u"\"([^\"]+)\""_s);
    QStringList found;
    for (const auto &match : quoted.globalMatch(clause))
        found << match.captured(1);
    return found;
}

} // namespace

QStringList Screen::states() const {
    QStringList states{QString()};
    for (const auto &options : built)
        states << options.toObject()[u"state"].toString();
    states.removeDuplicates();
    return states;
}

QList<Screen> readScreens(const QString &folder, QStringList &failures) {
    static const QSet<QString> known{u"state"_s, u"in"_s, u"words"_s, u"except"_s};
    const auto clauses = readObject(folder + u"/clauses.json"_s, failures);
    const auto built = readObject(folder + u"/built.json"_s, failures);
    QList<Screen> screens;
    for (auto it = built.begin(); it != built.end(); ++it) {
        const auto design = clauses[it.key()].toObject();
        if (design.isEmpty()) {
            failures << u"%1 is not in clauses.json; run python3 tools/screen_clauses.py"_s.arg(it.key());
            continue;
        }
        Screen screen{it.key(), design[u"title"].toString(), design[u"clauses"].toObject(), {}, it.value().toObject()};
        for (const auto &label : design[u"not_in_mockup"].toArray())
            screen.notInMockup << label.toString();

        for (auto part = screen.built.begin(); part != screen.built.end(); ++part) {
            const auto name = screen.id + u'.' + part.key();
            const auto clause = screen.clauses[part.key()].toString();
            const auto options = part.value().toObject();
            if (clause.isEmpty())
                failures << u"%1 is listed as built, but the design has no such clause"_s.arg(name);
            for (const auto &option : options.keys()) {
                if (!known.contains(option))
                    failures << u"%1 has the unknown option \"%2\" in built.json"_s.arg(name, option);
            }
            if (screen.notInMockup.contains(part.key()) && options[u"state"].toString().isEmpty())
                failures << u"%1 is not in the mockup: it exists only in another state. Name that state in built.json"_s.arg(name);
            for (const auto &word : options[u"words"].toArray()) {
                if (!clause.contains(word.toString()))
                    failures << u"%1: \"%2\" in built.json is not in the clause"_s.arg(name, word.toString());
            }
            for (const auto &word : options[u"except"].toObject().keys()) {
                if (!quotedIn(clause).contains(word))
                    failures << u"%1: the exception \"%2\" in built.json is not a wording of the clause"_s.arg(name, word);
            }
        }
        screens << screen;
    }
    return screens;
}

Findings checkScreen(const Screen &screen, const QWidget &window, const QString &state) {
    Findings findings;
    findings.report << screen.id + u' ' + screen.title + (state.isEmpty() ? QString() : u" · "_s + state);

    QMultiMap<QString, const QObject *> named;
    if (window.objectName().startsWith(screen.id + u'.'))
        named.insert(window.objectName(), &window);
    for (const auto *part : window.findChildren<QObject *>()) {
        if (part->objectName().startsWith(screen.id + u'.'))
            named.insert(part->objectName(), part);
    }
    for (const auto &name : named.uniqueKeys()) {
        if (!screen.built.contains(name.section(u'.', 1)))
            findings.failures << u"%1 has a control, but is not listed as built"_s.arg(name);
    }

    auto labels = screen.clauses.keys();
    std::sort(labels.begin(), labels.end(), [](const QString &a, const QString &b) { // E2 before E10
        return a.size() != b.size() ? a.size() < b.size() : a < b;
    });
    for (const auto &label : std::as_const(labels)) {
        const auto name = screen.id + u'.' + label;
        const auto clause = screen.clauses[label].toString();
        if (!screen.built.contains(label)) {
            findings.report << u"  %1 not built yet: %2%3"_s.arg(label, clause.section(u" | "_s, 0, 0),
                screen.notInMockup.contains(label) ? u" (not in the mockup: exists only in another state)"_s : QString());
            continue;
        }
        const auto options = screen.built[label].toObject();
        if (const auto wanted = options[u"state"].toString(); wanted != state) {
            findings.report << u"  %1 not checked here, but in the state \"%2\""_s.arg(label, wanted.isEmpty() ? u"mockup"_s : wanted);
            continue;
        }

        // What each row of a list has is no control of its own.
        const auto holder = options[u"in"].toString(label);
        const auto parts = named.values(screen.id + u'.' + holder);
        if (parts.size() != 1 || !isShown(*parts.first(), window)) {
            findings.failures << u"%1 is listed as built, but %2: %3"_s.arg(name,
                parts.isEmpty() ? u"no control has that object name"_s
                : parts.size() > 1 ? u"several controls have that object name"_s : u"its control is hidden"_s, clause);
            continue;
        }
        auto wordings = quotedIn(clause);
        for (const auto &word : options[u"words"].toArray())
            wordings << word.toString();
        const auto exceptions = options[u"except"].toObject();
        const auto words = wordsOf(*parts.first());
        int checked = 0;
        QStringList left;
        for (const auto &wording : std::as_const(wordings)) {
            if (exceptions.contains(wording)) {
                left << u"\"%1\" (%2)"_s.arg(wording, exceptions[wording].toString());
                continue;
            }
            ++checked;
            if (!says(words, wording))
                findings.failures << u"%1 does not say \"%2\". It says: \"%3\""_s.arg(name, wording, words.join(u"\", \""_s));
        }
        findings.report << u"  %1 built, %2%3"_s.arg(label,
            checked ? u"%1 wordings checked"_s.arg(checked) : u"no fixed wording to check"_s,
            left.isEmpty() ? QString() : u"; not checked: "_s + left.join(u", "_s));
    }
    return findings;
}

QImage takePicture(QWidget &window, QSize size) {
    if (qobject_cast<QMainWindow *>(&window)) // not a dialog or a part of a window
        window.resize(size);
    else if (qobject_cast<QStatusBar *>(&window)) // as wide as the window it belongs to
        window.resize(size.width(), window.sizeHint().height());
    else if (!window.testAttribute(Qt::WA_Resized)) // as QDialog does when it is shown
        window.adjustSize();
    window.show();
    if (!QTest::qWaitForWindowExposed(&window))
        return {};
    return window.grab().toImage();
}
