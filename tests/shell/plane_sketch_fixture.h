// A window whose sketches lie on any plane or face, and what an open sketch adds to a picture of the view; used by
// viewport_sketch_axes_test and viewport_sketch_rulers_test.
#pragma once

#include "drawn_fixture.h"
#include "ground_grid.h"
#include "interface_scale.h"
#include "sketch_in_place.h"
#include "theme.h"
#include "waiting.h"

inline const QByteArray RECTANGLE = R"({"id":"line-1","kind":"line","start":[-50,-30],"end":[50,-30]},{"id":"line-2","kind":"line","start":[50,-30],"end":[50,30]},
    {"id":"line-3","kind":"line","start":[50,30],"end":[-50,30]},{"id":"line-4","kind":"line","start":[-50,30],"end":[-50,-30]})";
inline const QByteArray TOP_FACE = R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})";

struct OnAPlane : Drawn {
    OnAPlane() : Drawn({1440, 900}) { settings.setShowsGrid(true); }

    // Opens another sketch on a plane or a face, with a rectangle of 100 x 60 around its origin, and looks straight at it.
    void sketchOn(const QByteArray &attachment, const QByteArray &entities = RECTANGLE) {
        QVERIFY2(runCommand(project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":)" + attachment + R"(,"entities":[)" + entities + "]}"),
                 qPrintable(project.problem()));
        mode().open(u"sketch-%1"_s.arg(++m_sketches));
        QVERIFY(mode().sketch());
        QTRY_VERIFY(dot(view.camera().back(), place().normal) > 1 - 1e-9); // the view takes a moment to turn
        QApplication::processEvents();
    }
    // A box of 100 x 60 x 20 on the Top plane, from the rectangle of a sketch of its own.
    void box() {
        sketchOn(R"({"plane":"top"})");
        const auto text = project.query(u"sketch"_s, asked());
        const auto region = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["regions"_L1][0]["name"_L1].toString();
        QVERIFY2(runCommand(project, "add_extrude",
                            R"({"part":"part-1","sketch":"sketch-2","regions":[")" + region.toUtf8() + R"("],"distance":20})"),
                 qPrintable(project.problem()));
        QVERIFY(rebuilt(project));
        QTRY_VERIFY(!view.scene().bodies().empty());
    }
    void setScale(int percent) {
        setInterfaceScale(percent); // not followAppearance(), which takes the theme of the settings too
        QTRY_COMPARE(interfaceScale(), percent / 100.0);
        QApplication::processEvents();
    }
    const render::Plane &place() { return mode().sketch()->place; }

    // The picture of the view as the layers of the sketch, the sketches in place and the ground grid make it.
    render::View layers() {
        render::View drawn;
        drawn.camera = view.camera();
        drawn.size = view.pixelSize();
        drawn.scale = view.devicePixelRatio() * interfaceScale();
        drawn.origin_planes = view.scene().bodies().empty();
        const auto colours = viewColours(view.palette());
        mode().draw(drawn, colours);
        view.findChild<GroundGrid *>()->draw(drawn, colours);
        window.findChild<SketchInPlace *>()->draw(drawn, colours);
        return drawn;
    }

protected:
    int m_sketches = 1; ///< How many there are, for the ID of the next one.
};
