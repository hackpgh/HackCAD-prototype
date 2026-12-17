#include "mark_toggle.h"

#include "choice_button.h"
#include "interface_scale.h"
#include "screen_part.h"

#include <QButtonGroup>
#include <QHBoxLayout>

MarkToggle::MarkToggle(Settings &settings, QWidget *parent) : QWidget(parent) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-01.E6"), tr("Marks in the sketch"));
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 2);
    auto *group = new QButtonGroup(this); // one of them is on
    const auto add = [&](MarkFilter filter, const char *name, const QString &text, const QString &tip) {
        auto *button = new ChoiceButton(text);
        button->setObjectName(QLatin1StringView(name));
        button->setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the view
        button->setToolTip(tip);
        group->addButton(button, int(filter));
        layout->addWidget(button);
    };
    add(MarkFilter::All, "showAllMarks", tr("Show all"), tr("Shows the marks of all rules, and the sizes"));
    add(MarkFilter::Dimensions, "showDimensions", tr("Show dimensions"), tr("Shows only the sizes. The other rules still hold."));
    add(MarkFilter::None, "showNoMarks", tr("Show none"), tr("Shows only what fights. All rules still hold."));
    const auto show = [group, &settings] { group->button(int(settings.markFilter()))->setChecked(true); };
    connect(group, &QButtonGroup::idClicked, &settings, [&settings](int id) { settings.setMarkFilter(MarkFilter(id)); });
    connect(&settings, &Settings::markFilterChanged, this, show);
    show();
}

StyleToggle::StyleToggle(Settings &settings, QWidget *parent) : QWidget(parent) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-04.E6"), tr("Dimensions"));
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 2);
    auto *group = new QButtonGroup(this);
    const auto add = [&](DimensionStyle style, const char *name, const QString &text, const QString &tip) {
        auto *button = new ChoiceButton(text);
        button->setObjectName(QLatin1StringView(name));
        button->setFocusPolicy(Qt::TabFocus);
        button->setToolTip(tip);
        group->addButton(button, int(style));
        layout->addWidget(button);
    };
    add(DimensionStyle::Guided, "guidedSizes", tr("Guided"), tr("Sizes show the names of parameters, and the letter of equal corners"));
    add(DimensionStyle::Standard, "standardSizes", tr("Standard"), tr("Sizes look as on a drawing; resting on one shows its parameter"));
    const auto show = [group, &settings] { group->button(int(settings.dimensionStyle()))->setChecked(true); };
    connect(group, &QButtonGroup::idClicked, &settings, [&settings](int id) { settings.setDimensionStyle(DimensionStyle(id)); });
    connect(&settings, &Settings::dimensionStyleChanged, this, show);
    show();
}
