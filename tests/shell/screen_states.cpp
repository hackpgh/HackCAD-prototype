#include "screen_states.h"

#include "delete_parameter_dialog.h"
#include "fake_reports.h"
#include "interface_scale.h"
#include "left_behind.h"
#include "paste_parameters_dialog.h"
#include "project.h"
#include "report_dialog.h"
#include "restore_dialog.h"
#include "screen_check.h"
#include "selection.h"
#include "settings_dialog.h"
#include "sketch_constrain.h"
#include "sketch_mode.h"
#include "sketch_offer.h"
#include "start_window.h"
#include "status_bar.h"
#include "tester_reports.h"
#include "type_dialog.h"
#include "value_field.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QBoxLayout>
#include <QHelpEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

bool addParameter(Project &project, const QByteArray &name, const QByteArray &formula) {
    return runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":"length"})");
}

// A value as the Parameters panel and a set have it: with a group, and in a part when one is given.
void addValue(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &kind, const QByteArray &group = {},
              const QByteArray &more = {}) {
    runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":")" + kind + '"'
               + (group.isEmpty() ? QByteArray() : R"(,"group":")" + group + '"') + more + '}');
}

// The panel with the parameters as in its mockup; with too little in it, or with rows that have something to say.
void openParameters(Opened &opened, const QString &state) {
    opened.project->create(Project::Start{u"print3d"_s, u"bit-bins"_s, {}, {}});
    auto &project = *opened.project;
    if (state != u"nothing") {
        runCommand(project, "create_part", R"({"name":"Baseplate"})");
        runCommand(project, "create_part", R"({"name":"Bin"})");
        addValue(project, "grid", "42", "length", "System");
        addValue(project, "unit_h", "7", "length", "System");
        addValue(project, "units_x", "2", "number", "Bin");
        addValue(project, "wall", "1.2", "length", "Bin");
        addValue(project, "inner_w", "units_x * grid - 2 * wall", "length", {}, R"(,"part":"part-2")");
        // What a printer profile will give; the numbers are those of the mockup.
        runCommand(project, "set_printer", R"({"printer":{"id":"mk4","name":"Prusa MK4","values":{"slip":0.2,"press":0.05}}})");
        addValue(project, "length", "units_x * grid", "length", {}, R"(,"part":"part-1","exposed":true)");
        runCommand(project, "set_stock", R"({"part":"part-1","stock":{"id":"ply","name":"plywood 18 mm","values":{"thickness":18.2}}})");
        if (state == u"with notes") { // a part's value that hides the project's, and one that lost its printer
            addValue(project, "wall", "printer.slip * 4", "length", {}, R"(,"part":"part-1")");
            addValue(project, "rib_t", "wall * 2", "length", {}, R"(,"part":"part-1")");
            runCommand(project, "set_printer", "{}");
        }
        runCommand(project, "add_extrude", R"({"part":"part-2","width":"grid","depth":"grid","distance":"wall"})");
    }
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->tools().start(u"parameters"_s);
    opened.window = std::move(window);
}

// A set from another project, which has one name with another value, one that is new and one that needs a third.
void openPaste(Opened &opened, const QString &state) {
    Project other;
    addValue(other, "wall", "1.2", "length");
    addValue(other, "grid", "42", "length", "Gridfinity");
    addValue(other, "height_unit", state.isEmpty() ? "7" : "7 * wall", "length", "Gridfinity");
    QJsonArray ids;
    for (const auto &parameter : readParameters(other))
        if (!parameter.group.isEmpty())
            ids << parameter.id;
    const auto arguments = QJsonDocument(QJsonObject{{u"parameters"_s, ids}, {u"name"_s, u"Gridfinity"_s}}).toJson(QJsonDocument::Compact);
    const auto set = QJsonDocument::fromJson(other.query(u"parameter_set"_s, arguments).value_or(QByteArray()))[u"text"].toString();
    auto &project = *opened.project;
    if (state == u"the same already") {
        addValue(project, "wall", "1.2", "length");
        addValue(project, "height_unit", "7 * wall", "length");
    }
    addValue(project, "grid", state == u"the same already" ? "42" : "40", "length");
    opened.window = std::make_unique<PasteParametersDialog>(project, set, nullptr);
}

// The value field as in its mockup: while a name is typed, while a formula is, and while nobody edits it.
void openValueFields(Opened &opened) {
    auto &project = *opened.project;
    for (const auto &[name, value] : {std::pair{"r_corner", "12"}, {"r_grip", "30"}, {"r_bend", "3"}, {"height", "105"}})
        addParameter(project, name, value);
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
    for (const auto &[when, feature, label] : texts) {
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
        fields << new ValueField(project);
        setScaledFixedWidth(*fields.last(), 190);
        beside->setBuddy(fields.last()->line());
        row->addWidget(beside, 0, Qt::AlignTop);
        row->addWidget(fields.last(), 0, Qt::AlignTop);
        row->addStretch();
        column->addLayout(row);
        column->addStretch();
        columns->addLayout(column);
    }
    fields[2]->setOwner(u"extrude-2"_s);
    fields[2]->setFormula(u"r_corner"_s);
    whenScaled(*opened.window, [window = opened.window.get()] { window->setMinimumHeight(scaled(190)); }); // for what stands over it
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

// Clicks through a sketch: what is drawn there already, a rectangle in the middle of it, or an outline that crosses itself.
void drawIn(StartWindow &window, const QString &state) {
    window.show(); // in its size, which says where the places are
    auto &view = window.viewport();
    auto &mode = window.frame().sketchMode();
    const auto moveTo = [&](const QPointF &at) {
        QMouseEvent event(QEvent::MouseMove, at, view.mapToGlobal(at), Qt::NoButton, Qt::NoButton, {});
        QApplication::sendEvent(&view, &event);
    };
    const auto move = [&](double x, double y) {
        const auto seen = view.camera().project(mode.sketch()->place.at({x, y}), {double(view.width()), double(view.height())}).at;
        const QPointF at(seen.x, seen.y);
        moveTo(at);
        return at;
    };
    const auto click = [&](double x, double y) {
        const auto at = move(x, y);
        for (const auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {
            QMouseEvent event(type, at, view.mapToGlobal(at), Qt::LeftButton, type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, {});
            QApplication::sendEvent(&view, &event);
        }
    };
    if (state == u"drawing with a crossing") {
        mode.useTool(u"line"_s);
        for (const auto &[x, y] : {std::pair(-40.0, -20.0), {40.0, 25.0}, {42.0, -20.0}, {-45.0, 22.0}, {-40.0, -20.0}})
            click(x, y);
        return;
    }
    if (state.startsWith(u"changing")) {
        mode.useTool(u"spline"_s);
        for (const auto &[x, y] : {std::pair(-40.0, 10.0), {-20.0, 25.0}, {5.0, 12.0}, {30.0, 28.0}})
            click(x, y);
        window.findChild<QAction *>(u"finishSketch"_s)->trigger(); // Enter, also where the window is not the active one
    }
    mode.useTool(u"rectangle"_s);
    click(-55, -35);
    click(55, 35);
    if (state == u"changing a corner") { // with more than fits there
        mode.useTool(u"fillet"_s);
        click(55, -35);
        QTest::keyClick(&view, Qt::Key_9);
        QTest::keyClick(window.focusWidget(), Qt::Key_9);
        return;
    }
    if (state == u"changing by an offset") {
        mode.useTool(u"offset"_s);
        click(0, -35);
        move(5, -20);
        return;
    }
    if (state == u"changing by a trim") {
        mode.useTool(u"line"_s);
        click(20, -34);
        click(20, 34);
        mode.escape();
        QTest::keyPress(&view, Qt::Key_T);
        move(20, 0);
        return;
    }
    mode.useTool(u"ellipse"_s);
    click(30, 0);
    click(45, 0);
    click(30, 8);
    mode.useTool(u"slot"_s);
    click(-40, -20);
    click(-15, -20);
    click(-15, -15);
    if (state == u"drawing a rectangle") {
        mode.useTool(u"rectangle"_s);
        click(-40, 0);
        moveTo({370, 260}); // in pixels: a new size of the window does not move the pointer
        QTest::keyClick(&view, Qt::Key_2);
    } else { // a polygon that cannot be
        mode.useTool(u"polygon"_s);
        click(-30, 10);
        move(-20, 15);
        for (const auto key : {Qt::Key_Tab, Qt::Key_Tab, Qt::Key_2})
            QTest::keyClick(window.focusWidget(), key);
    }
}

// A window in which a sketch is open: an empty one on a face, one with shapes, or one whose face is gone.
void openSketch(Opened &opened, const QString &state) {
    auto &project = *opened.project;
    project.create(Project::Start{u"print3d"_s, u"pocket arcade"_s, {}, {}});
    runCommand(project, "create_part", R"({"name":"Case"})");
    runCommand(project, "add_extrude", R"({"part":"part-1","width":120,"depth":80,"distance":20})");
    runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":40,"distance":40})");
    const bool drawing = state.startsWith(u"drawing") || state.startsWith(u"changing");
    const QByteArray shapes = R"({"id":"line-1","kind":"line","start":[-60,-40],"end":[60,-40]},{"id":"line-2","kind":"line","start":[60,-40],"end":[60,40]},
        {"id":"line-3","kind":"line","start":[60,40],"end":[-60,40]},{"id":"line-4","kind":"line","start":[-60,40],"end":[-60,-40]},
        {"id":"circle-1","kind":"circle","center":[-35,16],"radius":8})";
    const bool lost = state == u"face lost";
    const QByteArray feature = lost ? "extrude-2" : "extrude-1";
    const bool made = runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + (state.isEmpty() || drawing ? QByteArray() : shapes) +
                                          R"(],"constraints":[],"attachment":{"face":{"feature":")" + feature + R"(","path":")" + feature +
                                          R"(/profile/end"}}})");
    if (!made || (lost && !runCommand(project, "delete_feature", R"({"feature":"extrude-2"})")))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900); // the view fits the sketch to its size
    window->frame().sketchMode().open(u"sketch-1"_s);
    if (!QTest::qWaitFor([&] { return !window->viewport().isMoving(); }))
        return;
    if (drawing)
        drawIn(*window, state);
    opened.window = std::move(window);
}

// Four edges of a pod with a hole in it, and as many rules as the state has: the list of them, or the picker of rules for what is selected.
void openRules(Opened &opened, const QString &state, bool picking) {
    const QByteArray shapes = R"({"id":"line-1","kind":"line","start":[-60,-40],"end":[60,-40]},{"id":"line-2","kind":"line","start":[60,-40],"end":[60,40]},
        {"id":"line-3","kind":"line","start":[60,40],"end":[-60,40]},{"id":"line-4","kind":"line","start":[-60,40],"end":[-60,-40]},
        {"id":"circle-1","kind":"circle","center":[-25,12],"radius":12})";
    const QByteArray corners = R"({"id":"j-1","type":"coincident","refs":[{"entity":"line-1","at":"end"},{"entity":"line-2","at":"start"}]},
        {"id":"j-2","type":"coincident","refs":[{"entity":"line-2","at":"end"},{"entity":"line-3","at":"start"}]},
        {"id":"j-3","type":"coincident","refs":[{"entity":"line-3","at":"end"},{"entity":"line-4","at":"start"}]},
        {"id":"j-4","type":"coincident","refs":[{"entity":"line-4","at":"end"},{"entity":"line-1","at":"start"}]},
        {"id":"h-1","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"v-2","type":"vertical","refs":[{"entity":"line-2"}]},
        {"id":"h-3","type":"horizontal","refs":[{"entity":"line-3"}]},{"id":"v-4","type":"vertical","refs":[{"entity":"line-4"}]},
        {"id":"w-1","type":"length","refs":[{"entity":"line-1"}],"value":120})";
    const QByteArray height = R"(,{"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":80})";
    const QByteArray measured = R"(,{"id":"w-2","type":"length","refs":[{"entity":"line-2"}],"value":80,"driving":false})";
    const QByteArray held = R"(,{"id":"k-1","type":"lock","refs":[{"entity":"line-1","at":"start"}],"locked":[-60,-40]},
        {"id":"d-1","type":"radius","refs":[{"entity":"circle-1"}],"value":12},{"id":"k-2","type":"lock","refs":[{"entity":"circle-1","at":"center"}],"locked":[-25,12]})";
    const QByteArray other = R"(,{"id":"w-3","type":"length","refs":[{"entity":"line-1"}],"value":100})";
    const QByteArray rules = picking || state == u"no rules"     ? QByteArray()
                             : state == u"everything is held"    ? corners + height + held
                             : state == u"rules that disagree"   ? corners + height + other
                                                                 : corners + measured;
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"mill stand"_s, {}, {}});
    runCommand(project, "create_part", R"({"name":"Cabinet"})");
    if (!runCommand(project, "add_sketch", R"({"part":"part-1","entities":[)" + shapes + R"(],"constraints":[)" + rules + "]}"))
        return;
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    window->show();
    auto &view = window->viewport();
    auto &mode = window->frame().sketchMode();
    mode.open(u"sketch-1"_s);
    if (!QTest::qWaitFor([&] { return !view.isMoving(); }))
        return;
    const auto at = [&](double x, double y) {
        const auto seen = view.camera().project(mode.sketch()->place.at({x, y}), {double(view.width()), double(view.height())}).at;
        return QPointF(seen.x, seen.y);
    };
    const auto pick = [&](double x, double y, Qt::KeyboardModifiers keys = {}) {
        for (const auto type : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {
            QMouseEvent event(type, at(x, y), view.mapToGlobal(at(x, y)), Qt::LeftButton, type == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, keys);
            QApplication::sendEvent(&view, &event);
        }
    };
    if (state == u"nothing for the selection")
        pick(-13, 12);
    if (!picking && state.isEmpty()) // as in the mockup: one mark is hidden
        runCommand(project, "hide_rules", R"({"feature":"sketch-1","rules":["v-4"],"hidden":true})");
    if (picking && state != u"the menu") {
        const bool none = state == u"nothing fits"; // two corners and a circle
        none ? pick(60, -40) : pick(20, -40);
        none ? pick(60, 40, Qt::ShiftModifier) : pick(60, 10, Qt::ShiftModifier);
        if (none)
            pick(-13, 12, Qt::ShiftModifier);
        opened.popup = [&mode, &view]() -> QWidget * {
            if (!QApplication::activePopupWidget())
                mode.constrain().pickAt(view.mapToGlobal(QPoint(view.width() / 2 - 60, view.height() / 2 - 60)));
            return QApplication::activePopupWidget();
        };
    }
    if (picking && state == u"the menu") {
        pick(20, -40);
        pick(60, 10, Qt::ShiftModifier);
        opened.popup = [at = window.get()]() -> QWidget * {
            auto *menu = at->findChild<QMenu *>(u"DLG-SKETCH-02.E2"_s);
            menu->popup(at->mapToGlobal(QPoint(at->width() / 2, 120)));
            return menu;
        };
    }
    opened.window = std::move(window);
}

// The pop-over that offers planes; "in the view" opens it from a narrow face in a window.
void openSketchOffer(Opened &opened, const QString &state) {
    if (state == u"in the view") {
        auto &project = *opened.project;
        project.create(Project::Start{u"woodworking"_s, u"mill stand"_s, {}, {}});
        runCommand(project, "create_part", R"({"name":"Cabinet"})");
        runCommand(project, "add_extrude", R"({"part":"part-1","width":600,"depth":40,"distance":300})");
        auto window = std::make_unique<StartWindow>(project, *opened.settings);
        opened.popup = [&project, at = window.get()]() -> QWidget * {
            at->viewport().setCamera({{300, 20, 150}, 30, 30, 700, false});
            for (std::uint32_t face = 1; face <= 6; ++face)
                if (const auto size = project.measureFace(u"extrude-1"_s, face); size && std::abs(size->area - 600 * 40) < 1)
                    at->selection().set({{"extrude-1", render::Kind::face, face}});
            at->tools().start(u"sketch"_s);
            return QApplication::activePopupWidget();
        };
        opened.window = std::move(window);
        return;
    }
    const auto plane = [](const QString &id) { return SketchOffer{u"plane"_s, QJsonObject{{u"plane"_s, id}}, {}, {}}; };
    QList<SketchOffer> offers{plane(u"front"_s), plane(u"top"_s), plane(u"right"_s)};
    if (state.isEmpty())
        offers << SketchOffer{u"face"_s, {}, {}, {}};
    else
        offers = QList<SketchOffer>{{u"tangent"_s, {}, {}, {}}, {u"projected"_s, {}, {}, {}}} + offers;
    opened.window = std::make_unique<SketchOfferPopup>(state.isEmpty() ? u"narrow"_s : u"curved"_s, offers, nullptr);
    opened.window->setAttribute(Qt::WA_DeleteOnClose, false); // it belongs to the one who opened it here
}

} // namespace

Opened openScreen(const QString &screen, const QString &state) {
    Opened opened;
    opened.settings->setScale(int(std::lround(interfaceScale() * 100))); // what the member has when it looks like this
    if (screen == u"SCR-SHELL-01" && state.isEmpty()) {
        opened.folder = std::make_unique<QTemporaryDir>();
        // Fixed dates long ago, so that two start screens read the same whatever the time of day, midnight and New Year included:
        // the screen counts from the real clock, and 'Today 19:33' would be 'Today 19:34' a minute later.
        const QDateTime now(QDate(2020, 6, 30), QTime(10, 0));
        const std::pair<QString, int> files[] = {{u"desk organizer"_s, 210}, {u"Glowforge tray"_s, 45}, {u"cam slider"_s, 12},
                                                 {u"flying toaster"_s, 5}, {u"bit bins"_s, 3}, {u"bookshelf"_s, 1}, {u"phone stand"_s, 0}};
        for (const auto &[name, days] : files) // the oldest first
            opened.settings->addRecent(opened.folder->filePath(u"HackCAD/"_s + name + u".hackcad"_s), now.addDays(-days));
        auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
        window->findChild<QAbstractButton *>(u"type-print3d"_s)->click();
        window->findChild<QAbstractButton *>(u"add-motion"_s)->click();
        window->findChild<QLineEdit *>(u"projectName"_s)->setText(u"phone stand"_s);
        opened.window = std::move(window);
    }
    if (screen == u"SCR-SHELL-05" && (state.isEmpty() || state == u"all tools")) {
        if (!state.isEmpty()) {
            opened.settings->setShowsAllTools(true);
            opened.settings->setShrunkGroups({u"Woodworking"_s, u"Motion"_s});
        }
        opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {u"motion"_s, u"electronics"_s}});
        runCommand(*opened.project, "create_part", R"({"name":"Body"})");
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":40})");
        opened.window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    }
    if ((screen == u"SCR-SHELL-02" && state.isEmpty()) || (screen == u"SCR-SHELL-06" && (state.isEmpty() || state == u"axes chosen"))) {
        if (!state.isEmpty())
            opened.settings->setCornerWidget(CornerWidget::Axes);
        opened.project->create(Project::Start{u"woodworking"_s, u"bookshelf"_s, {}, {}});
        // Boards stand in for the mockups' models, which need sketches, joints and holes.
        runCommand(*opened.project, "create_part", R"({"name":"Shelf"})");
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":600,"depth":240,"distance":18})");
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":18,"depth":240,"distance":300})");
        opened.window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    }
    if (screen == u"SCR-SHELL-04" && state.isEmpty()) {
        opened.folder = std::make_unique<QTemporaryDir>();
        auto now = std::make_shared<QDateTime>(QDate::currentDate(), QTime(14, 31));
        opened.project = std::make_unique<Project>(Project::Recovery{opened.folder->path(), [now] { return *now; }});
        runCommand(*opened.project, "create_part", R"({"name":"Cube"})");
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":40,"depth":40,"distance":10})");
        opened.selection = std::make_unique<Selection>();
        *now = now->addSecs(60);
        const auto copied = [&] {
            opened.project->tick();
            return opened.project->saveState().copied.isValid();
        };
        if (QTest::qWaitFor(copied)) {
            auto bar = std::make_unique<StatusBar>(*opened.project, opened.selection.get());
            bar->setMessage(u"2 things free: height, position"_s); // the sketcher will say it
            for (std::uint32_t face = 1; face <= 6; ++face)
                if (const auto size = opened.project->measureFace(u"extrude-1"_s, face); size && size->area > 1000)
                    opened.selection->set({{"extrude-1", render::Kind::face, face}});
            opened.window = std::move(bar);
        }
    }
    if ((screen == u"DLG-SHELL-03" && QStringList{u""_s, u"page Navigation"_s, u"page Learning"_s, u"page Files"_s, u"page Tester reports"_s}.contains(state)) ||
        (screen == u"DLG-HELP-02" && state.isEmpty())) {
        opened.types = std::make_unique<ProjectTypes>(*opened.settings);
        opened.store = std::make_unique<FakeStore>();
        opened.sink = std::make_unique<RecordingSink>();
        opened.reports = std::make_unique<TesterReports>(*opened.settings, *opened.store, *opened.sink);
        opened.window = std::make_unique<SettingsDialog>(*opened.settings, *opened.types, nullptr, opened.reports.get());
        const int page = screen == u"DLG-HELP-02" || state == u"page Tester reports" ? 4
                         : state.isEmpty()             ? 0
                         : state == u"page Navigation" ? 1
                         : state == u"page Learning"   ? 2
                                                       : 3;
        opened.window->findChild<QListWidget *>(u"settingsPages"_s)->setCurrentRow(page);
        if (screen == u"DLG-HELP-02") { // as in the mockup: a token was just saved
            opened.reports->saveToken(u"ghp_EXAMPLE"_s);
            if (!QTest::qWaitFor([&] { return opened.reports->tokenState() == TesterReports::TokenState::Saved; }))
                opened.window.reset();
        }
    }
    if (screen == u"DLG-HELP-01" && state.isEmpty()) {
        opened.store = std::make_unique<FakeStore>();
        opened.store->saved = u"ghp_EXAMPLE"_s;
        opened.sink = std::make_unique<RecordingSink>();
        opened.reports = std::make_unique<TesterReports>(*opened.settings, *opened.store, *opened.sink);
        opened.reports->setDetails([] { // those of the mockup
            return report::Details{"0.1.0", "214", "Windows 11, x86_64", "Intel(R) UHD Graphics", "31.0.101", "Model"};
        });
        opened.reports->setDraft(u"Fillet fails on the lip of the phone stand"_s,
                                 u"I picked the short edge at the front of the lip and typed 2 mm.\nI expected a round edge. "
                                 "The fillet turned red and the edge stayed sharp."_s);
        opened.window = std::make_unique<ReportDialog>(*opened.reports);
    }
    if (screen == u"DLG-SHELL-01" && state.isEmpty()) {
        opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {u"motion"_s}});
        opened.types = std::make_unique<ProjectTypes>(*opened.settings);
        opened.window = std::make_unique<TypeDialog>(*opened.project, *opened.types);
    }
    if (screen == u"SCR-SHELL-03" && (state.isEmpty() || state == u"no match")) {
        opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
        auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
        window->tools().build(u"edges"_s, [] {}, [] {}); // a later issue will; the mockup has it
        window->frame().setWorkspace(WorkspaceFrame::Drawing);
        opened.popup = [&frame = window->frame(), state] {
            frame.searchFor(state.isEmpty() ? u"fil"_s : u"qqq"_s);
            return QApplication::activePopupWidget();
        };
        opened.window = std::move(window);
    }
    if (screen == u"SCR-SKETCH-01" && (state.isEmpty() || state == u"face lost" || state == u"with shapes" || state.startsWith(u"drawing") ||
                                        state.startsWith(u"changing")))
        openSketch(opened, state);
    if (screen == u"SCR-SKETCH-02" && (state.isEmpty() || state == u"no rules" || state == u"nothing for the selection" || state == u"everything is held" ||
                                        state == u"rules that disagree"))
        openRules(opened, state, false);
    if (screen == u"DLG-SKETCH-02" && (state.isEmpty() || state == u"nothing fits" || state == u"the menu"))
        openRules(opened, state, true);
    if (screen == u"DLG-SKETCH-01" && (state.isEmpty() || state == u"curved" || state == u"in the view"))
        openSketchOffer(opened, state);
    if (screen == u"SCR-PARAM-02" && state.isEmpty())
        openValueFields(opened);
    if (screen == u"SCR-PARAM-01" && (state.isEmpty() || state == u"with notes" || state == u"nothing"))
        openParameters(opened, state);
    if (screen == u"DLG-PARAM-03" && (state.isEmpty() || state == u"something is missing" || state == u"the same already"))
        openPaste(opened, state);
    if (screen == u"DLG-PARAM-02" && (state.isEmpty() || state == u"places open" || state == u"no other")) {
        addParameter(*opened.project, "wall", "2");
        if (state != u"no other")
            addParameter(*opened.project, "fit_slip", "0.2"), addParameter(*opened.project, "lid_h", "12");
        runCommand(*opened.project, "create_part", R"({"name":"Body"})");
        for (int i = 0; i < 5; ++i)
            runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":"wall","depth":40,"distance":"wall"})");
        opened.selection = std::make_unique<Selection>();
        for (const auto &parameter : readParameters(*opened.project))
            if (parameter.name == u"wall")
                opened.window = std::make_unique<DeleteParameterDialog>(*opened.project, *opened.selection, parameter);
        if (state == u"places open" && opened.window)
            opened.window->findChild<QAbstractButton *>(u"DLG-PARAM-02.E4"_s)->click();
    }
    if (screen == u"DLG-SHELL-02" && state.isEmpty())
        opened.window = std::make_unique<RestoreDialog>(*opened.project,
            Project::Recoverable{u"id"_s, u"bookshelf"_s, u"bookshelf.hackcad"_s, 7, QDateTime(QDate::currentDate(), QTime(14, 32))});
    if (opened.window && screen != u"SCR-SHELL-04") { // 'Rebuilt in' goes after five seconds: gone at once, a slow machine shows the same
        if (auto *timer = opened.window->findChild<QTimer *>(u"rebuiltTimer"_s)) {
            timer->setInterval(0);
            while (timer->isActive())
                QApplication::processEvents();
        }
    }
    return opened;
}

QImage pictureOf(const Opened &opened, QSize size) {
    auto picture = takePicture(*opened.window, size);
    if (opened.popup) {
        auto *popup = opened.popup();
        if (!popup || !QTest::qWaitForWindowExposed(popup))
            return {};
        picture = opened.window->grab().toImage(); // opening it may have changed what is below
        QPainter painter(&picture);
        painter.drawPixmap(opened.window->mapFromGlobal(popup->pos()), popup->grab());
        for (auto *other : opened.window->findChildren<QWidget *>())
            if (other != popup && other->isWindow() && other->isVisible())
                painter.drawPixmap(opened.window->mapFromGlobal(other->pos()), other->grab());
    }
    return picture;
}

double contrast(const QColor &a, const QColor &b) {
    const auto luminance = [](const QColor &colour) {
        const auto linear = [](double part) { return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(colour.redF()) + 0.7152 * linear(colour.greenF()) + 0.0722 * linear(colour.blueF());
    };
    const auto [dark, light] = std::minmax({luminance(a), luminance(b)});
    return (light + 0.05) / (dark + 0.05);
}
