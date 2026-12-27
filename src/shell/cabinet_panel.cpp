#include "cabinet_panel.h"

#include "value_field.h"

#include <QFormLayout>
#include <QLabel>

using namespace Qt::StringLiterals;

CabinetPanel::CabinetPanel(Project &project, QWidget *parent) : StockedPanel(project, parent, true) {
    auto &outside = addGroup(tr("Outside size"), "DLG-WOOD-01.E1"_L1);
    outside.addRow(operation_panel::headingOf(tr("Outside size")));
    lengths().add(outside, u"width"_s, tr("Width"), tr("cabinet width"), tr("From the outer face of one side to that of the other"));
    lengths().add(outside, u"depth"_s, tr("Depth"), tr("cabinet depth"), tr("From the front edge to the rear edge, without the drawer fronts"));
    lengths().add(outside, u"height"_s, tr("Height"), tr("cabinet height"), tr("From the lower to the upper end of the sides"));

    auto &joinery = addGroup(tr("Joinery"), "DLG-WOOD-01.E2"_L1);
    const auto addLine = [&](const QString &name, const QString &words, const QString &tip) {
        auto *line = new QLabel(words);
        line->setToolTip(tip);
        joinery.addRow(name, line);
    };
    addLine(tr("Joinery"), tr("Dado and rabbet"),
            tr("The bottom sits in a groove across the sides, the top in a step at their upper ends, both 1/4 in deep. "
               "Each joint can be changed on its own afterwards"));
    addLine(tr("Back"), tr("1/4 in, in a groove"), tr("The back sits in a groove 1/4 in from the rear edges, which keeps the cabinet square"));
    addStock(joinery);
    addFoot("cabinet"_L1);
    reset();
}

void CabinetPanel::reset() {
    sizes().start(u"width"_s, u"21 in"_s, u"600 mm"_s);
    sizes().start(u"depth"_s, u"26 in"_s, u"600 mm"_s);
    sizes().start(u"height"_s, u"27 in"_s, u"720 mm"_s);
    showStep(false);
}

void CabinetPanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    sizes().load(settings, formulas);
    showStep(true);
}
