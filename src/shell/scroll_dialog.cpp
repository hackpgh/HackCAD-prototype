#include "scroll_dialog.h"

#include "interface_scale.h"
#include "steady_scroll_area.h"

#include <QDialog>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

namespace scroll_dialog {

SteadyScrollArea *fill(QDialog &dialog, QWidget *content, QLayout *buttons) {
    auto *scroll = new SteadyScrollArea;
    scroll->setWidget(content);
    scroll->setFocusPolicy(Qt::NoFocus);
    auto *layout = new QVBoxLayout(&dialog);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 14);
    layout->addWidget(scroll, 1);
    layout->addLayout(buttons);
    return scroll;
}

QSize wantedSize(const QDialog &dialog, const QWidget &content, const SteadyScrollArea &scroll, const QPushButton &button,
                 int leastWidth, int mostHeight) {
    const int width = std::min(std::max(content.sizeHint().width(), scaled(leastWidth)), roomFor(dialog).width() - scaled(34));
    int height = scroll.contentHeight(width);
    if (mostHeight > 0)
        height = std::min(height, scaled(mostHeight));
    return {width + scaled(34), height + button.sizeHint().height() + scaled(48)};
}

void fit(QDialog &dialog, const std::function<QSize()> &wanted) {
    makeRoomToHit(dialog);
    fitToScreen(dialog, wanted());
    fitWhenScaled(dialog, wanted);
}

} // namespace scroll_dialog
