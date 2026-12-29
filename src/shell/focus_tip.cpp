#include "focus_tip.h"

#include "interface_scale.h"

#include <QEvent>
#include <QFocusEvent>
#include <QToolTip>
#include <QWidget>

namespace {

class FocusTip : public QObject {
public:
    explicit FocusTip(QWidget &widget) : QObject(&widget), m_widget(widget) { widget.installEventFilter(this); }

    bool eventFilter(QObject *watched, QEvent *event) override {
        if (watched != &m_widget || event->type() != QEvent::FocusIn)
            return false;
        const auto reason = static_cast<QFocusEvent *>(event)->reason();
        if (reason == Qt::TabFocusReason || reason == Qt::BacktabFocusReason)
            // After the key is let go, which would take a tooltip away.
            QMetaObject::invokeMethod(this, [this] {
                if (m_widget.hasFocus() && !m_widget.toolTip().isEmpty())
                    QToolTip::showText(m_widget.mapToGlobal(QPoint(0, m_widget.height() + scaled(4))), m_widget.toolTip(), &m_widget);
            }, Qt::QueuedConnection);
        return false;
    }

private:
    QWidget &m_widget;
};

} // namespace

void showsTipOnFocus(QWidget &widget) { new FocusTip(widget); }
