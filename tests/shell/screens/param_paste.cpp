// The dialog to paste a set of parameters (DLG-PARAM-03), with one that is missing and one that is the same.
#include "screen_states.h"

#include "parameters.h"
#include "paste_parameters_dialog.h"
#include "project.h"
#include "selection.h"

#include <QJsonArray>

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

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
    opened.window = std::make_unique<PasteParametersDialog>(project, QJsonObject{{QStringLiteral("text"), set}}, nullptr);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-PARAM-03"_s;
    screen.states = QStringList{u"something is missing"_s, u"the same already"_s};
    screen.pictureStates = QStringList{u"something is missing"_s, u"the same already"_s};
    screen.open = openPaste;
    return screen;
}());

} // namespace
