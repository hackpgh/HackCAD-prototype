// A window with a field for a value, for the tests of such fields.
#pragma once

#include "dialogs.h"
#include "left_behind.h"
#include "parameters.h"
#include "uses_popup.h"
#include "value_field.h"
#include "waiting.h"

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtTest>

using Qt::StringLiterals::operator""_s;

inline bool add(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &kind = "length") {
    return runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":")" + kind + "\"}");
}

inline ParameterShown named(const Project &project, const QString &name) {
    for (const auto &parameter : readParameters(project))
        if (parameter.name == name)
            return parameter;
    return {};
}

// A window with a field and something else that can have the focus.
struct Form {
    explicit Form(Project &project, const QString &kind = u"length"_s) : field(new ValueField(project, kind)) {
        auto *layout = new QVBoxLayout(&window);
        layout->addWidget(field);
        next = new QPushButton(u"Next"_s);
        layout->addWidget(next);
        window.resize(260, 200);
        window.show();
        next->setFocus();
    }
    void edit(const QString &text) const {
        field->line()->setFocus();
        field->line()->selectAll();
        QTest::keyClicks(field->line(), text);
    }
    void press(Qt::Key key) const { QTest::keyClick(field->line(), key); }
    QString text() const { return field->line()->text(); }
    QString below() const {
        for (const auto *label : field->findChildren<QLabel *>())
            if (label->parent() == field && label->isVisible())
                return label->text();
        return {};
    }
    QStringList offered() const {
        QStringList texts;
        const auto *list = field->findChild<QListWidget *>();
        for (int i = 0; list->isVisible() && i < list->count(); ++i)
            texts << list->item(i)->text();
        return texts;
    }
    // What the hover shows, line by line.
    QStringList hover() const {
        auto *popup = field->findChild<UsesPopup *>();
        emit popup->wanted();
        QStringList texts;
        for (const auto *label : popup->findChildren<QLabel *>())
            if (label->isVisible())
                texts << label->text().split(u'\n');
        popup->stop();
        return texts;
    }

    QWidget window;
    ValueField *field;
    QPushButton *next = nullptr;
};

// The fields of a question about new parameters.
inline QList<ValueField *> fieldsIn(const QDialog &dialog) { return dialog.findChildren<ValueField *>(); }
