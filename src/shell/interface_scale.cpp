#include "interface_scale.h"

#include "theme.h"

#include <QAbstractButton>
#include <QApplication>
#include <QBoxLayout>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QFont>
#include <QLayout>
#include <QLineEdit>
#include <QObject>
#include <QScreen>
#include <QSpacerItem>
#include <QString>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>

namespace {

/** Says that the scale changed. The name of the object is all it needs. */
QObject &told() {
    static QObject object;
    return object;
}

/** Says that everything in the windows has its new size. */
QObject &toldLast() {
    static QObject object;
    return object;
}

int &percentNow() {
    static int percent = SMALLEST_SCALE;
    return percent;
}

/** The sorts of widgets that a system may give letters of their own, as macOS does. */
constexpr std::array SORTS{"QMenu", "QMenuBar", "QMenuItem", "QMessageBox", "QLabel", "QTipLabel", "QTitleBar", "QStatusBar",
                           "QMdiSubWindowTitleBar", "QDockWidgetTitle", "QPushButton", "QCheckBox", "QRadioButton", "QToolButton",
                           "QAbstractItemView", "QListView", "QHeaderView", "QListBox", "QComboMenuItem", "QComboLineEdit", "QSmallFont",
                           "QMiniFont"};

/** The fonts of the app at 100 %. */
struct Fonts {
    QFont all;
    std::array<QFont, SORTS.size()> sorts;
};

Fonts &fontsAtFirst() {
    static Fonts fonts = [] {
        Fonts found;
        found.all = QApplication::font();
        std::transform(SORTS.begin(), SORTS.end(), found.sorts.begin(), [](const char *sort) { return QApplication::font(sort); });
        return found;
    }();
    return fonts;
}

QFont larger(QFont font) {
    if (font.pointSizeF() > 0)
        font.setPointSizeF(scaled(font.pointSizeF()));
    else
        font.setPixelSize(scaled(font.pixelSize()));
    return font;
}

/** Makes all widgets and layouts ask again how much room they need. Some keep a size from between the change of the style and of the letters. */
void forgetSizes() {
    const auto widgets = QApplication::allWidgets(); // in no order that can be relied on
    for (auto *widget : widgets) {
        QEvent event(QEvent::StyleChange);
        QCoreApplication::sendEvent(widget, &event);
    }
    // Only now, as some widgets measure others on that event, and then keep sizes of those that have not had it yet.
    for (auto *widget : widgets) {
        widget->updateGeometry();
        if (auto *layout = widget->layout()) { // also on a page that is not shown
            for (auto *inner : layout->findChildren<QLayout *>())
                inner->invalidate(); // the widgets in it only tell the outermost one
            layout->invalidate();
        }
    }
    QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
}

/** Gives everything in a window its own letters, and forgets the sizes that layouts keep from before. Qt does so when the window shows. */
void askSizesAgain(QWidget &window) {
    window.ensurePolished();
    for (auto *widget : window.findChildren<QWidget *>()) {
        widget->ensurePolished();
        widget->updateGeometry();
    }
    for (auto *layout : window.findChildren<QLayout *>())
        layout->invalidate();
}

} // namespace

int nearestScale(int percent) {
    const int steps = int(std::lround((std::clamp(percent, SMALLEST_SCALE, LARGEST_SCALE) - SMALLEST_SCALE) / double(SCALE_STEP)));
    return SMALLEST_SCALE + steps * SCALE_STEP;
}

double interfaceScale() { return percentNow() / 100.0; }

int scaled(int length) {
    const int now = int(std::lround(length * interfaceScale()));
    return now == 0 && length > 0 ? 1 : now;
}

double scaled(double length) { return length * interfaceScale(); }

QSize scaled(const QSize &size) { return {scaled(size.width()), scaled(size.height())}; }

void whenScaled(QObject &owner, const std::function<void()> &fit) {
    fit();
    QObject::connect(&told(), &QObject::objectNameChanged, &owner, fit);
}

void fitWhenScaled(QWidget &window, const std::function<QSize()> &wanted) {
    QObject::connect(&toldLast(), &QObject::objectNameChanged, &window, [&window, wanted] { fitToScreen(window, wanted()); });
}

void setScaledMargins(QLayout &layout, int left, int top, int right, int bottom) {
    whenScaled(layout, [&layout, left, top, right, bottom] {
        layout.setContentsMargins(scaled(left), scaled(top), scaled(right), scaled(bottom));
    });
}

void setScaledMargins(QLayout &layout, int around) { setScaledMargins(layout, around, around, around, around); }

void setScaledMargins(QWidget &widget, int around) {
    whenScaled(widget, [&widget, around] { widget.setContentsMargins(scaled(around), scaled(around), scaled(around), scaled(around)); });
}

void setScaledSpacing(QLayout &layout, int spacing) {
    whenScaled(layout, [&layout, spacing] { layout.setSpacing(scaled(spacing)); });
}

void addScaledSpace(QBoxLayout &layout, int length) {
    layout.addSpacing(length);
    auto *space = layout.itemAt(layout.count() - 1)->spacerItem();
    whenScaled(layout, [&layout, space, length] {
        const bool across = layout.direction() == QBoxLayout::LeftToRight || layout.direction() == QBoxLayout::RightToLeft;
        if (across)
            space->changeSize(scaled(length), 0, QSizePolicy::Fixed, QSizePolicy::Minimum);
        else
            space->changeSize(0, scaled(length), QSizePolicy::Minimum, QSizePolicy::Fixed);
        layout.invalidate();
    });
}

void setScaledFixedWidth(QWidget &widget, int width) {
    whenScaled(widget, [&widget, width] { widget.setFixedWidth(scaled(width)); });
}

void setScaledFixedSize(QWidget &widget, const QSize &size) {
    whenScaled(widget, [&widget, size] { widget.setFixedSize(scaled(size)); });
}

void setScaledMinimumWidth(QWidget &widget, int width) {
    whenScaled(widget, [&widget, width] { widget.setMinimumWidth(scaled(width)); });
}

void setScaledMinimumSize(QWidget &widget, const QSize &size) {
    whenScaled(widget, [&widget, size] { widget.setMinimumSize(scaled(size)); });
}

void setScaledMaximumWidth(QWidget &widget, int width) {
    whenScaled(widget, [&widget, width] { widget.setMaximumWidth(scaled(width)); });
}

void makeRoomToHit(QWidget &dialog) {
    for (auto *control : dialog.findChildren<QWidget *>()) {
        const bool isHit = qobject_cast<QAbstractButton *>(control) || qobject_cast<QComboBox *>(control)
                           || (qobject_cast<QLineEdit *>(control) && !qobject_cast<QComboBox *>(control->parentWidget()));
        if (isHit && !control->layout() && control->minimumHeight() == 0) // a card is as large as what is on it
            whenScaled(*control, [control] { control->setMinimumHeight(scaled(24)); });
    }
    askSizesAgain(dialog);
}

QSize naturalSize(const QWidget &window) {
    auto wanted = window.sizeHint();
    wanted.setWidth(std::min(wanted.width(), roomFor(window).width()));
    if (const auto *layout = window.layout(); layout && layout->hasHeightForWidth())
        wanted.setHeight(layout->totalHeightForWidth(wanted.width()));
    return wanted;
}

QSize roomFor(const QWidget &window) { return window.screen()->availableSize() - QSize(16, 40); }

void fitToScreen(QWidget &window, const QSize &wanted) {
    window.resize(wanted.boundedTo(roomFor(window)));
    if (!window.isVisible())
        return; // Qt finds the place when it shows
    const auto screen = window.screen()->availableGeometry();
    const auto frame = window.frameGeometry();
    window.move(std::max(screen.left(), std::min(frame.left(), screen.right() + 1 - frame.width())),
                std::max(screen.top(), std::min(frame.top(), screen.bottom() + 1 - frame.height())));
}

void showBeside(QWidget &popup, const QPoint &point) {
    popup.adjustSize();
    const auto room = popup.parentWidget()->screen()->availableGeometry();
    QPoint at = point + QPoint(scaled(14), scaled(14));
    if (at.x() + popup.width() > room.right()) // on the other side rather than over the point
        at.setX(point.x() - scaled(14) - popup.width());
    at.setX(std::max(at.x(), room.left()));
    at.setY(std::max(room.top(), std::min(at.y(), room.bottom() - popup.height())));
    popup.move(at);
    popup.show();
}

void applyInterfaceFonts() {
    static bool changed = false;
    if (percentNow() == SMALLEST_SCALE && !changed)
        return;
    changed = true;
    const auto &first = fontsAtFirst();
    QApplication::setFont(larger(first.all)); // also takes away the fonts of single sorts
    for (std::size_t i = 0; i < SORTS.size(); ++i)
        if (first.sorts[i] != first.all)
            QApplication::setFont(larger(first.sorts[i]), SORTS[i]);
}

void setInterfaceScale(int percent) {
    const int nearest = nearestScale(percent);
    if (nearest == percentNow())
        return;
    (void)fontsAtFirst(); // before anything has another size
    percentNow() = nearest;
    useTheme(currentTheme()); // the style has sizes of its own, and then the letters theirs
    QCoreApplication::sendPostedEvents(nullptr, QEvent::ApplicationFontChange); // Qt tells the windows later otherwise
    told().setObjectName(QString::number(nearest));
    forgetSizes();
    toldLast().setObjectName(QString::number(nearest));
}
