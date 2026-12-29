// The CAM tab in a whole window, with the hands of somebody who works in it.
#pragma once

#include "app_window.h"
#include "blank_layer.h"
#include "cam_bar.h"
#include "cam_mode.h"
#include "cam_table.h"
#include "job_overview.h"
#include "job_panel.h"
#include "joinery_table.h"
#include "length_field.h"
#include "tool_button.h"
#include "tool_register.h"
#include "viewport.h"
#include "viewport_fixture.h"
#include "waiting.h"
#include "workspace_tabs.h"

#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

namespace cam_shop {

using namespace Qt::StringLiterals;
using joinery_table::INCH;

/** A woodworking project with the top of a router table of 20 × 14 in as extrude-1, and the CAM tab. */
struct Shop {
    QTemporaryDir folder;
    AppWindow app{{}, u"woodworking"_s};
    Project &project = app.project;
    StartWindow &window = app.window;

    explicit Shop(bool hasPart = true) {
        [&] {
            QVERIFY(cam_table::readLibraries(window, app.settings, folder.path()));
            if (hasPart)
                QVERIFY(cam_table::tableTop(project));
        }();
    }
    CamMode &mode() const { return *window.findChild<CamMode *>(); }
    JobPanel &panel() const { return mode().panel(); }
    JobOverview &overview() const { return mode().overview(); }
    BlankLayer &layer() const { return mode().layer(); }
    CamBar &bar() const { return *window.findChild<CamBar *>(); }
    Viewport &view() const { return window.viewport(); }

    bool ready() const {
        settleLayout();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete); // what a panel took out is not found any more
        const bool answered = project.waitForRebuild() && QTest::qWaitFor([this] { return !mode().isReading() && !mode().machines().isReading(); }, 30000);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        settleLayout(); // what the answer put into a panel is shown only in the round after it
        return answered;
    }
    void go() const {
        window.findChild<WorkspaceSwitch *>()->go(WorkspaceSwitch::Cam);
        QVERIFY(ready());
    }
    bool openPanel() const {
        window.tools().start(u"job_setup"_s);
        return ready() && panel().isVisible();
    }
    QPushButton &ok() const { return *panel().findChild<QPushButton *>(u"jobOk"_s); }
    bool create() const {
        if (!openPanel())
            return false;
        QTest::mouseClick(&ok(), Qt::LeftButton);
        return ready() && !panel().isVisible();
    }
    template <typename Widget> Widget &in(const QString &name) const { return *panel().findChild<Widget *>(name); }
    QString words(const QWidget &where, const QString &name) const {
        const auto *label = where.findChild<QLabel *>(name);
        return label && label->isVisible() ? label->text() : QString();
    }
    ToolButton &button(const QString &action) const {
        ToolButton *found = nullptr;
        for (auto *one : bar().findChildren<ToolButton *>())
            if (one->defaultAction() && one->defaultAction()->objectName() == action)
                found = one;
        return *found;
    }
    // Chooses an entry of a list as somebody does it.
    void choose(const QString &list, const QString &id) const {
        auto &box = in<QComboBox>(list);
        const int row = box.findData(id);
        QVERIFY2(row >= 0, qPrintable(id));
        box.setCurrentIndex(row);
        emit box.activated(row);
        QVERIFY(ready());
    }
    void type(LengthField &field, const QString &text) const {
        field.setFocus();
        field.selectAll();
        QTest::keyClicks(&field, text);
        QTest::keyClick(&field, Qt::Key_Return);
        QVERIFY(ready());
    }
    // What the project keeps.
    const QJsonObject job(int number = 0) const { // NOLINT(readability-const-return-type): or [] would write into it
        return QJsonDocument::fromJson(project.query(u"jobs"_s, u"{}"_s.toUtf8()).value_or(QByteArray())).object()["jobs"_L1].toArray().at(number).toObject();
    }
    void look(StandardView from, double height, bool perspective) const {
        const auto direction = render::direction(from);
        view().setCamera({{10 * INCH, 7 * INCH, 0.375 * INCH}, direction.azimuth, direction.elevation, height, perspective});
        settleLayout();
    }
    QPointF seen(const Vec3 &point) const {
        const auto at = view().camera().project(point, {double(view().width()), double(view().height())}).at;
        return {at.x, at.y};
    }
    void mouse(QEvent::Type type, const QPointF &at, Qt::MouseButton button, Qt::MouseButtons buttons) const {
        QMouseEvent event(type, at, view().mapToGlobal(at), button, buttons, {});
        QApplication::sendEvent(&view(), &event);
    }
    void click(const QPointF &at) const {
        mouse(QEvent::MouseMove, at, Qt::NoButton, Qt::NoButton);
        mouse(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, at, Qt::LeftButton, Qt::NoButton);
        QVERIFY(ready());
    }
    void drag(const QPointF &from, const QPointF &to) const {
        mouse(QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
        for (int i = 1; i <= 10; ++i)
            mouse(QEvent::MouseMove, from + (to - from) * i / 10, Qt::NoButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
        QVERIFY(ready());
    }
};

} // namespace cam_shop
