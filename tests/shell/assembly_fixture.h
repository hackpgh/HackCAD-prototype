// What the tests of the Assembly workspace share: a project with two parts, and what stands in it.
#pragma once

#include "assembly_mode.h"
#include "assembly_work.h"
#include "graphics.h"
#include "model.h"
#include "status_block.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_frame.h"

#include <QAction>
#include <QTreeWidget>
#include <QtTest>

#include <cmath>

using namespace Qt::StringLiterals;

// A project with the blocks "Block" (40 x 40 x 10) and "Block" (20 x 20 x 20), and Assembly shown.
struct Assembled : Opened {
    WorkspaceFrame &frame = *window.findChild<WorkspaceFrame *>();
    AssemblyMode &mode = *frame.modes().find<AssemblyMode>();
    AssemblyWork &work = mode.work();

    Assembled() : Opened("", {1700, 1000}) { // wide enough for the panels to show
        addBlock(project, 1);
        addBlock(project, 2, R"("width":20,"depth":20,"distance":20)");
        runCommand(project, "rename_part", R"({"part":"part-1","name":"Plate"})");
        runCommand(project, "rename_part", R"({"part":"part-2","name":"Post"})");
        frame.setWorkspace(WorkspaceFrame::Assembly);
        settleLayout();
    }
    void run(const char *command, const QByteArray &args) { QVERIFY2(runCommand(project, command, args), qPrintable(project.problem())); }
    // Places a part with the lower front left corner of its block here.
    void put(int part, double x, double y) {
        run("insert_instance", R"({"part":"part-)" + QByteArray::number(part) + R"(","at":[1,0,0,0,1,0,0,0,1,)" + QByteArray::number(x) + "," +
                                   QByteArray::number(y) + ",0]}");
    }
    // Plate and Post in the sub-assembly inst-3 "Gantry", and another plate beside it.
    void gantry() {
        put(1, 0, 0);
        put(2, 100, 0);
        run("create_assembly", R"({"name":"Gantry","instances":["inst-1","inst-2"]})");
        put(1, 0, 150);
        view.setCamera({{50, 75, 0}, 0, 90, 300, false});
        settleLayout();
    }
    QTreeWidget &rows() { return *window.findChild<QTreeWidget *>(u"assembly-rows"_s); }
    QStringList texts() {
        QStringList found;
        for (int i = 0; i < rows().topLevelItemCount(); ++i)
            found << rows().topLevelItem(i)->text(0);
        return found;
    }
    template <typename Widget> Widget &field(const char *name) { return *window.findChild<Widget *>(QLatin1StringView(name)); }
    QAction &action(const char *name) { return *window.findChild<QAction *>(QLatin1StringView(name)); }
    QString pill() { return frame.findChild<StatusBlock *>()->pill().text(); }
    void key(int key, Qt::KeyboardModifiers keys = {}) {
        QKeyEvent event(QEvent::KeyPress, key, keys);
        QApplication::sendEvent(&view, &event);
    }
    Vec3 shift(const QString &path) { return work.list().placementOf(path).shift; }
};

#define COMPARE_POINT(actual, x_, y_, z_)                                                                                                             \
    do {                                                                                                                                              \
        const Vec3 found_ = actual;                                                                                                                   \
        QVERIFY2(std::hypot(found_.x - (x_), found_.y - (y_), found_.z - (z_)) < 1e-3,                                                                \
                 qPrintable(u"%1, %2, %3"_s.arg(found_.x).arg(found_.y).arg(found_.z)));                                                              \
    } while (false)
