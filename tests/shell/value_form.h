// A window with a field for a value, for the tests of such fields.
#pragma once

#include "left_behind.h"
#include "parameters.h"
#include "uses_popup.h"
#include "value_field.h"

#include <QByteArray>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QtTest>

#include <functional>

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
    // The window has the keys, again after a dialog.
    bool ready() {
        window.activateWindow();
        return QTest::qWaitForWindowActive(&window);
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

// Does something in the dialog that the next lines of the test open, and closes it when that did not. It waits until the dialog has
// the keys: a key that a test sends to a field before that still meets the shortcuts of the window behind, where Enter ends the
// sketch. (What the app does with a real key then is in viewport_names_test.) What one case leaves over does nothing in the next.
inline void inTheDialog(const std::function<void(QDialog &)> &act, int tries = 200, const QByteArray &test = QTest::currentTestFunction()) {
    QTimer::singleShot(10, qApp, [act, tries, test] {
        if (test != QTest::currentTestFunction())
            return QTest::qFail("The case before has asked for a dialog that never came: " + test, __FILE__, __LINE__);
        const QPointer<QDialog> dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!(dialog && dialog->isActiveWindow()) && tries > 0)
            return inTheDialog(act, tries - 1, test);
        QVERIFY(dialog);
        if (dialog->isActiveWindow())
            act(*dialog);
        else
            QTest::qFail("The dialog never got the keys", __FILE__, __LINE__);
        if (dialog && dialog->isVisible()) {
            QTest::qFail("The dialog is still there", __FILE__, __LINE__);
            dialog->reject();
        }
    });
}

// The fields of a question about new parameters.
inline QList<ValueField *> fieldsIn(const QDialog &dialog) { return dialog.findChildren<ValueField *>(); }
