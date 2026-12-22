// The value field (SCR-PARAM-02), while a name is typed, a formula is, and nobody edits; and with what it cannot use.
#include "screen_states.h"

#include "interface_scale.h"
#include "left_behind.h"
#include "project.h"
#include "translations.h"
#include "value_field.h"

#include <QApplication>
#include <QBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

// The value field as in its mockup: while a name is typed, while a formula is, and while nobody edits it. Or three that are wrong.
void openValueFields(Opened &opened, bool wrong) {
    auto &project = *opened.project;
    for (const auto &[name, value] : {std::pair{"r_corner", "12"}, {"r_grip", "30"}, {"r_bend", "3"}, {"height", "105"}})
        addParameter(project, name, value);
    addValue(project, "tilt", "30", "angle");
    runCommand(project, "create_part", R"({"name":"Body"})");
    for (int i = 0; i < 2; ++i) // in the place of the mockup's fillets
        runCommand(project, "add_extrude", R"({"part":"part-1","width":"r_corner","depth":40,"distance":20})");

    opened.window = std::make_unique<QWidget>();
    auto *columns = new QHBoxLayout(opened.window.get());
    setScaledMargins(*columns, 16);
    setScaledSpacing(*columns, 28);
    QList<ValueField *> fields;
    const QString texts[][3] = {{u"While a name is typed"_s, u"Fillet"_s, u"Radius:"_s}, {u"While a formula is typed"_s, u"Extrude"_s, u"Distance:"_s},
                                {u"When the field is not being edited"_s, u"Fillet"_s, u"Radius:"_s}};
    const QString mistakes[][3] = {{u"A name that nobody has made"_s, u"Fillet"_s, u"Radius:"_s}, {u"A formula that stops too soon"_s, u"Extrude"_s, u"Distance:"_s},
                                   {u"An angle instead of a length"_s, u"Fillet"_s, u"Radius:"_s}};
    for (const auto &[when, feature, label] : wrong ? mistakes : texts) {
        auto *column = new QVBoxLayout;
        setScaledSpacing(*column, 10);
        auto *grey = new QLabel(when);
        grey->setForegroundRole(QPalette::PlaceholderText);
        auto *title = new QLabel(feature);
        auto bold = title->font();
        bold.setBold(true);
        title->setFont(bold);
        column->addWidget(grey);
        column->addWidget(title);
        auto *row = new QHBoxLayout;
        setScaledSpacing(*row, 8);
        auto *beside = new QLabel(label);
        whenScaled(*beside, [beside] { beside->setFixedWidth(std::max(scaled(60), beside->sizeHint().width())); });
        for (auto *caption : {grey, title, beside}) // the mockup's captions, not words of HackCAD
            showsWordsFrom(*caption, WordsFrom::data);
        fields << new ValueField(project);
        fields.last()->setLabel(QString(label).remove(u':'));
        setScaledFixedWidth(*fields.last(), 190);
        beside->setBuddy(fields.last()->line());
        row->addWidget(beside, 0, Qt::AlignTop);
        row->addWidget(fields.last(), 0, Qt::AlignTop);
        row->addStretch();
        column->addLayout(row);
        column->addStretch();
        columns->addLayout(column);
    }
    whenScaled(*opened.window, [window = opened.window.get()] { window->setMinimumHeight(scaled(190)); }); // for the reasons, and what stands over it
    if (wrong) {
        opened.popup = [fields, window = opened.window.get()]() -> QWidget * {
            const QString typed[] = {u"r_side"_s, u"height *"_s, u"tilt * 2"_s};
            for (int i = 0; i < fields.size(); ++i) {
                QFocusEvent focus(QEvent::FocusIn);
                QApplication::sendEvent(fields[i]->line(), &focus);
                QTest::keyClicks(fields[i]->line(), typed[i]);
                fields[i]->enter(false); // as by leaving it, which says what is wrong
            }
            QCoreApplication::processEvents();
            return window;
        };
        return;
    }
    fields[2]->setOwner(u"extrude-2"_s);
    fields[2]->setFormula(u"r_corner"_s);
    opened.popup = [fields]() -> QWidget * {
        const auto type = [](ValueField *field, const QString &text) {
            QFocusEvent focus(QEvent::FocusIn); // only one can have it, and the mockup shows two
            QApplication::sendEvent(field->line(), &focus);
            QTest::keyClicks(field->line(), text);
        };
        type(fields[1], u"height - 20"_s);
        type(fields[0], u"=r_"_s);
        QHelpEvent hover(QEvent::ToolTip, {5, 5}, fields[2]->line()->mapToGlobal(QPoint(5, 5)));
        QApplication::sendEvent(fields[2]->line(), &hover);
        for (int i = 0; i < fields.size(); ++i) // the same parts of the other fields
            for (auto *part : fields[i]->findChildren<QWidget *>(QRegularExpression(u"^SCR-PARAM-02"_s)))
                if (!part->isVisible() || (i == 1 && part == fields[i]->line()))
                    part->setObjectName(QString());
        return fields[0]->findChild<QListWidget *>();
    };
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-PARAM-02"_s;
    screen.states = screen.pictureStates = QStringList{u"mistakes"_s};
    screen.open = [](Opened &opened, const QString &state) { openValueFields(opened, state == u"mistakes"); };
    return screen;
}());

} // namespace
