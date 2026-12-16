// The pop-over that offers planes for a sketch (DLG-SKETCH-01).
#include "screen_states.h"

#include "left_behind.h"
#include "project.h"
#include "sketch_offer.h"
#include "start_window.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QtTest>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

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

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-SKETCH-01"_s;
    screen.states = QStringList{u"curved"_s, u"in the view"_s};
    screen.pictureStates = QStringList{u"in the view"_s};
    screen.open = openSketchOffer;
    return screen;
}());

} // namespace
