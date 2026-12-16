#include "mark_toggle.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QPainter>
#include <QPushButton>

namespace {

/** Has a bar along its foot while it is on, as a pressed button alone is hard to tell in the dark themes. */
class Choice : public QPushButton {
public:
    using QPushButton::QPushButton;

protected:
    void paintEvent(QPaintEvent *event) override {
        QPushButton::paintEvent(event);
        if (isChecked())
            QPainter(this).fillRect(QRect(0, height() - scaled(3), width(), scaled(3)), palette().color(QPalette::Highlight));
    }
};

} // namespace

MarkToggle::MarkToggle(Settings &settings, QWidget *parent) : QWidget(parent) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-01.E6"), tr("Marks in the sketch"));
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 2);
    auto *group = new QButtonGroup(this); // one of them is on
    const auto add = [&](MarkFilter filter, const char *name, const QString &text, const QString &tip) {
        auto *button = new Choice(text);
        button->setObjectName(QLatin1StringView(name));
        button->setCheckable(true);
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
