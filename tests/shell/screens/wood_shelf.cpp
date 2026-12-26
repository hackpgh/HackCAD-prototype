// The shelves of lumber and sheet goods with the panel of a stock and the list of the project's stock (SCR-WOOD-01), in the whole
// window: with two rough boards that are milled, as in the mockup, with nothing yet (S1), with other sizes than those of the library
// (S2), with a size that is refused (S3), and with a stock that the project does not use yet (S4).
#include "screen_states.h"

#include "interface_scale.h"
#include "left_behind.h"
#include "library_rail.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "stock_library.h"
#include "stock_mode.h"
#include "stock_panel.h"
#include "value_field.h"

#include <QAbstractButton>
#include <QByteArray>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRadioButton>
#include <QTest>
#include <QTreeWidget>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

const QString NOTHING = u"nothing yet"_s, EDITED = u"edited"_s, REFUSED = u"refused"_s, NOT_USED = u"not used yet"_s;

// The entry of the library, as the commands take it.
QByteArray entryOf(const LibraryRail &rail, const QString &id) {
    return QJsonDocument(rail.stocks().find(id)->stock).toJson(QJsonDocument::Compact);
}

void openShelf(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>(); // the member's own library: none
    opened.settings->setProfileFolder(opened.folder->path());
    auto &project = *opened.project;
    project.create(Project::Start{u"woodworking"_s, u"coffee-table"_s, {}, {}});
    auto window = std::make_unique<StartWindow>(project, *opened.settings);
    window->resize(1440, 900);
    auto *rail = window->findChild<LibraryRail *>();
    auto *stock = window->findChild<StockMode *>();
    rail->readLibrary();
    if (!QTest::qWaitFor([rail] { return !rail->isReading(); }, 20000))
        return;
    auto *shelves = rail->findChild<QTreeWidget *>(u"SCR-LIB-01.E2"_s);
    shelves->setCurrentItem(shelves->topLevelItem(state == EDITED ? 1 : 0));
    if (state == NOT_USED)
        stock->showStock(u"walnut-4-4"_s);
    if (state != NOTHING && state != NOT_USED) {
        stock->use(u"walnut-4-4"_s); // the model is empty: the board lies at the origin
        stock->setProjectStock(u"walnut-4-4"_s);
        for (const auto *part : {R"({"name":"Apron 1"})", R"({"name":"Apron 2"})", R"({"name":"Leg 1"})"})
            runCommand(project, "create_part", part);
        runCommand(project, "use_stock", R"({"parts":["part-3"],"stock":)" + entryOf(*rail, u"maple-12-4"_s) + "}");
        runCommand(project, "change_stock", R"({"id":"walnut-4-4","milled":{"kind":"thickness","formula":"3/4"}})");
        runCommand(project, "change_stock", R"({"id":"maple-12-4","milled":{"kind":"square","formula":"2 1/4"}})");
    }
    if (state == EDITED) {
        runCommand(project, "use_stock", R"({"next":true,"stock":)" + entryOf(*rail, u"plywood-3-4"_s) + "}");
        runCommand(project, "change_stock", R"({"id":"plywood-3-4","actual":{"thickness":17.8}})");
        stock->showStock(u"plywood-3-4"_s);
    }
    if (state == REFUSED) {
        auto *field = window->findChild<StockPanel *>()->findChild<ValueField *>();
        field->setFormula(u"2"_s);
        window->findChild<QRadioButton *>(u"millThickness"_s)->click();
    }
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"SCR-WOOD-01"_s;
    screen.needsGraphics = true;
    screen.states = QStringList{NOTHING, EDITED, REFUSED, NOT_USED};
    screen.pictureStates = screen.states;
    screen.open = openShelf;
    screen.morePictures = [](const QString &state, const QString &name, const QDir &pictures) {
        if (!state.isEmpty())
            return;
        setInterfaceScale(200); // the panels are folded away then, and come over the view
        for (const auto &shown : {u"library"_s, u"properties"_s}) {
            const auto opened = openScreen(u"SCR-WOOD-01"_s, state);
            pictureOf(opened, {1280, 800});
            if (shown == u"properties"_s)
                opened.window->findChild<StockMode *>()->showStock(u"walnut-4-4"_s);
            else
                opened.window->findChild<QAbstractButton *>(u"libraryIcon"_s)->click();
            pictureOf(opened, {1280, 800}).save(pictures.filePath(name + u" with the "_s + shown + u" at 200 %.png"_s));
        }
        setInterfaceScale(100);
    };
    return screen;
}());

} // namespace
