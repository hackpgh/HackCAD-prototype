#include "finish_choice.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"

#include <QButtonGroup>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <array>
#include <cmath>
#include <cstddef>

namespace {

using namespace Qt::StringLiterals;

constexpr std::array FINISHES{0.8, 1.6, FinishChoice::USUAL, 6.3};
constexpr int OTHER = int(FINISHES.size()); ///< The number of the button for another value.

/** A field for a length that shows no zeros at its end. */
class ShortSpinBox : public QDoubleSpinBox {
public:
    using QDoubleSpinBox::QDoubleSpinBox;
    QString textFromValue(double value) const override { return locale().toString(value, 'g', 6); }
};

} // namespace

QString finishText(double finish) { return FinishChoice::tr("Ra %1").arg(QString::number(finish, 'g', 6)); }

FinishChoice::FinishChoice(QLatin1StringView prefix, QWidget *parent) : QWidget(parent), m_choices(new QButtonGroup(this)), m_other(new ShortSpinBox) {
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 4);
    const std::array words{tr("%1 · smooth as ground"), u"%1"_s, u"%1"_s, tr("%1 · visible tool marks")};
    for (std::size_t i = 0; i < FINISHES.size(); ++i) {
        const auto name = finishText(FINISHES[i]);
        auto *button = new QRadioButton(words[i].arg(name));
        button->setObjectName(prefix + u"Finish-"_s + QString::number(FINISHES[i]));
        m_choices->addButton(button, int(i));
        layout->addWidget(button);
    }
    auto *row = new QHBoxLayout;
    auto *button = new QRadioButton(tr("Another value"));
    button->setObjectName(prefix + u"Finish-other"_s);
    m_choices->addButton(button, OTHER);
    row->addWidget(button);
    m_other->setObjectName(prefix + u"FinishValue"_s);
    m_other->setAccessibleName(tr("Ra in micrometres"));
    m_other->setToolTip(tr("Ra is the average height of the roughness, in thousandths of a millimetre: smaller is smoother"));
    m_other->setDecimals(3);
    m_other->setRange(0.001, 1000);
    m_other->setSuffix(tr(" µm"));
    m_other->setValue(12.5);
    m_other->installEventFilter(this);
    row->addWidget(m_other, 1);
    layout->addLayout(row);
    setToolTip(m_other->toolTip());
    setFinish(USUAL);

    connect(m_choices, &QButtonGroup::idClicked, this, [this](int choice) {
        m_other->setEnabled(choice == OTHER);
        if (choice == OTHER) {
            m_other->setFocus();
            m_other->selectAll();
        }
        emit changed();
    });
    connect(m_other, &QDoubleSpinBox::valueChanged, this, &FinishChoice::changed);
}

double FinishChoice::finish() const {
    const int choice = m_choices->checkedId();
    return choice == OTHER ? m_other->value() : FINISHES[std::size_t(choice)];
}

void FinishChoice::setFinish(double finish) {
    const QSignalBlocker quiet(m_other);
    int choice = OTHER;
    for (std::size_t i = 0; i < FINISHES.size(); ++i)
        if (std::abs(FINISHES[i] - finish) < 1e-9)
            choice = int(i);
    if (choice == OTHER)
        m_other->setValue(finish);
    m_other->setEnabled(choice == OTHER);
    m_choices->button(choice)->setChecked(true);
}

bool FinishChoice::eventFilter(QObject *object, QEvent *event) {
    if (!operation_panel::isEnter(object, event))
        return QWidget::eventFilter(object, event);
    m_other->interpretText();
    emit entered();
    return true;
}
