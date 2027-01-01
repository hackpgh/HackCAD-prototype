// The window of an electronics project with what the tests of modules and of cases do in it.
#pragma once

#include "app_window.h"
#include "graphics.h"
#include "model_tree.h"
#include "module_case.h"
#include "process_chips.h"
#include "tool_register.h"
#include "value_field.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"

#include <QJsonDocument>
#include <QLineEdit>
#include <QTreeWidget>
#include <QtTest>

namespace module_bench {

using namespace Qt::StringLiterals;

struct Bench {
    AppWindow app{{}, u"electronics"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    template <typename Mode> Mode &mode() const { return *window.findChild<Mode *>(); }
    Viewport &view() const { return *window.findChild<Viewport *>(); }
    ToolRegister &tools() const { return window.tools(); }

    void run(const QString &type, const QJsonObject &args) const { QVERIFY2(module_case::run(project, type, args), qPrintable(type)); }
    void insert(const QString &part, double x, double y) const { QVERIFY2(module_case::insert(project, part, x, y), qPrintable(part)); }
    template <typename Mode> bool answered() const {
        return QTest::qWaitFor([this] { return mode<Mode>().isCurrent(); }, 20000);
    }
    template <typename Mode> void start(const QString &tool) const {
        tools().start(tool);
        settleLayout();
        QVERIFY(answered<Mode>());
    }
    void type(ValueField *field, const QString &text) const {
        QVERIFY(field);
        field->line()->setFocus();
        field->line()->selectAll();
        QTest::keyClicks(field->line(), text);
        QTest::keyClick(field->line(), Qt::Key_Tab);
    }
    bool ended() const { return QTest::qWaitFor([this] { return tools().active().isEmpty(); }, 20000) && project.waitForRebuild(120000); }
    QJsonObject read(const QString &name, const QJsonObject &args = {}) const {
        return QJsonDocument::fromJson(project.query(name, QJsonDocument(args).toJson()).value_or(QByteArray())).object();
    }
    QTreeWidgetItem *row(const QString &id) const {
        for (auto *item : window.findChild<QTreeWidget *>(u"parts"_s)->findItems(u"*"_s, Qt::MatchWildcard | Qt::MatchRecursive))
            if (item->data(0, Qt::UserRole).toString() == id)
                return item;
        return nullptr;
    }
    QString chip(const QString &id) const {
        auto *item = row(id);
        const auto *made = item ? qobject_cast<ProcessChip *>(item->treeWidget()->itemWidget(item, 2)) : nullptr;
        return made ? made->process() : QString();
    }
    template <typename Widget> Widget *find(const QString &name) const { return window.findChild<Widget *>(name); }
};

} // namespace module_bench
