// The cutting file options (DLG-EXPORT-02) as they are with a panel of six closed contours, an open loop, open lines ticked, a kerf
// too wide and a face that is not flat.
#include "screen_states.h"

#include "cutting_dialog.h"
#include "left_behind.h"

#include <QByteArray>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <initializer_list>
#include <memory>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

const QString OPEN_LOOP = u"open loop"_s, TICKED = u"export with open loops"_s, KERF = u"kerf too wide"_s, NOT_FLAT = u"not flat"_s;

// A closed outline through these corners.
QByteArray outline(std::initializer_list<std::pair<double, double>> corners, int &number, double gap = 0) {
    QList<std::pair<double, double>> at(corners);
    at << std::pair{at.first().first, at.first().second + gap};
    QByteArray entities;
    for (qsizetype k = 0; k + 1 < at.size(); ++k)
        entities += (entities.isEmpty() ? "" : ",") + QByteArray(R"({"id":"line-)") + QByteArray::number(++number) +
                    R"(","kind":"line","start":[)" + QByteArray::number(at[k].first) + ',' + QByteArray::number(at[k].second) +
                    "],\"end\":[" + QByteArray::number(at[k + 1].first) + ',' + QByteArray::number(at[k + 1].second) + "]}";
    return entities;
}

QByteArray circle(int number, double x, double y, double radius) {
    return R"({"id":"circle-)" + QByteArray::number(number) + R"(","kind":"circle","center":[)" + QByteArray::number(x) + ',' +
           QByteArray::number(y) + R"(],"radius":)" + QByteArray::number(radius) + '}';
}

// The panel of the mockup: an outline with five holes, of which one is scored and one engraved; in the other states a gap, an open
// line or a slot.
QByteArray panelFor(const QString &state) {
    int lines = 0;
    auto entities = outline({{0, 0}, {120, 0}, {120, 80}, {0, 80}}, lines, state == OPEN_LOOP || state == TICKED ? 0.4 : 0);
    entities += ',' + circle(1, 22, 56, 8) + ',' + circle(2, 22, 22, 5) + ',' + circle(3, 44, 22, 7) + ',' +
                outline({{50, 45}, {104, 45}, {104, 70}, {50, 70}}, lines) + ',' +
                outline({{62, 10}, {108, 10}, {108, 30}, {62, 30}}, lines);
    if (state == KERF)
        entities += ',' + outline({{40, 40}, {46, 40}, {46, 40.15}, {40, 40.15}}, lines);
    return entities;
}

// A block with a rounded edge, whose round face is not flat.
std::optional<QByteArray> roundFace(Project &project) {
    if (!runCommand(project, "create_part", R"({"name":"Panel"})") ||
        !runCommand(project, "add_extrude", R"({"part":"part-1","width":120,"depth":80,"distance":3})"))
        return std::nullopt;
    const auto picked = project.query(u"edge_pick"_s, R"({"body":"extrude-1","edge":1,"chain":false})");
    const auto edge = QJsonDocument::fromJson(picked.value_or(QByteArray())).object()[u"edges"][0].toObject();
    if (!runCommand(project, "add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[)" +
                                               QJsonDocument(edge).toJson(QJsonDocument::Compact) + R"(]}],"sizeA":"1 mm"})") ||
        !project.waitForRebuild())
        return std::nullopt;
    for (int face = 1; face < 30; ++face) {
        const auto request = R"({"body":"extrude-1","face":)" + QByteArray::number(face) + '}';
        QString reason;
        if (!project.takeCutting(request, &reason) && reason == u"Pick a flat face or a sketch."_s)
            return request;
    }
    return std::nullopt;
}

void setOperation(const CuttingDialog &dialog, const QString &name, const QString &operation) {
    for (const auto &contour : dialog.report().contours)
        if (contour.name == name)
            if (auto *choice = dialog.findChild<QWidget *>(u"contour-"_s + contour.key)->findChild<QComboBox *>(u"operation"_s)) {
                const auto index = choice->findData(operation);
                choice->setCurrentIndex(index);
                emit choice->activated(index);
            }
}

void openState(Opened &opened, const QString &state) {
    opened.folder = std::make_unique<QTemporaryDir>();
    opened.settings->setProfileFolder(opened.folder->path());
    opened.project->create(u"woodworking"_s);
    CuttingDialog::Source source{.request = R"({"sketch":"sketch-1"})", .key = u"sketch-1"_s, .name = u"Front panel"_s, .format = {}};
    if (state == NOT_FLAT) {
        const auto round = roundFace(*opened.project);
        if (!round)
            return;
        source = {.request = *round, .key = u"extrude-1#round"_s, .name = u"Panel face"_s, .format = {}};
    } else if (!runCommand(*opened.project, "create_part", R"({"name":"Front panel"})") ||
               !runCommand(*opened.project, "add_sketch",
                           R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + panelFor(state) +
                               R"(],"constraints":[]})")) {
        return;
    }
    auto work = CuttingDialog::systemWork();
    work.askFile = [](QWidget &, const QString &, const QString &) { return QString(); }; // never a file
    auto dialog = std::make_unique<CuttingDialog>(*opened.project, *opened.settings, std::move(source), std::move(work));
    if (state.isEmpty()) {
        setOperation(*dialog, u"Hole 3"_s, u"score"_s);
        setOperation(*dialog, u"Hole 5"_s, u"engrave"_s);
        dialog->findChild<QDoubleSpinBox *>(u"DLG-EXPORT-02.E6"_s)->setValue(0.15);
    }
    if (state == TICKED)
        dialog->findChild<QCheckBox *>(u"openAgreed"_s)->click();
    if (state == KERF)
        dialog->findChild<QDoubleSpinBox *>(u"DLG-EXPORT-02.E6"_s)->setValue(0.2);
    opened.window = std::move(dialog);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-EXPORT-02"_s;
    screen.states = QStringList{OPEN_LOOP, TICKED, KERF, NOT_FLAT};
    screen.pictureStates = screen.states;
    screen.open = openState;
    return screen;
}());

} // namespace
