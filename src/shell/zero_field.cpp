#include "zero_field.h"

#include "focus_tip.h"
#include "interface_scale.h"

#include <QButtonGroup>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QRadioButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <array>
#include <cstddef>
#include <tuple>

namespace {

using namespace Qt::StringLiterals;

struct Place {
    const char *key, *name;
};
// As they lie on the table: the back row first.
constexpr std::array PLACES{Place{"back_left", QT_TRANSLATE_NOOP("ZeroField", "Back left corner")},
                            Place{"back", QT_TRANSLATE_NOOP("ZeroField", "Middle of the back edge")},
                            Place{"back_right", QT_TRANSLATE_NOOP("ZeroField", "Back right corner")},
                            Place{"left", QT_TRANSLATE_NOOP("ZeroField", "Middle of the left edge")},
                            Place{"center", QT_TRANSLATE_NOOP("ZeroField", "Center")},
                            Place{"right", QT_TRANSLATE_NOOP("ZeroField", "Middle of the right edge")},
                            Place{"front_left", QT_TRANSLATE_NOOP("ZeroField", "Front left corner")},
                            Place{"front", QT_TRANSLATE_NOOP("ZeroField", "Middle of the front edge")},
                            Place{"front_right", QT_TRANSLATE_NOOP("ZeroField", "Front right corner")}};
constexpr int TOP = 0, BOTTOM = 1;
constexpr int COLUMNS = 3;

/** Takes the mark from all buttons of a group, which an exclusive one does not allow. */
void clear(QButtonGroup &group) {
    group.setExclusive(false);
    for (auto *button : group.buttons())
        button->setChecked(false);
    group.setExclusive(true);
}

} // namespace

ZeroField::ZeroField(QWidget *parent) : QWidget(parent), m_heights(new QButtonGroup(this)), m_places(new QButtonGroup(this)), m_pick(new QToolButton) {
    auto *column = new QVBoxLayout(this);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 4);
    // trace: R-CAM-003.C5, UXR-CAM-002.C1
    const auto explained = tr("The point on your blank where you touch off the bit. The machine measures everything from here.");
    const auto explain = [&explained](QWidget &control) {
        control.setToolTip(explained);
        control.setAccessibleDescription(explained);
        showsTipOnFocus(control);
    };
    auto *heights = new QHBoxLayout;
    for (const auto &[id, text, name] : {std::tuple{TOP, tr("Top"), "zeroTop"_L1}, std::tuple{BOTTOM, tr("Bottom"), "zeroBottom"_L1}}) {
        auto *button = new QRadioButton(text);
        button->setObjectName(name);
        button->setAccessibleName(id == TOP ? tr("Zero on the top of the blank") : tr("Zero on the bottom of the blank"));
        explain(*button);
        m_heights->addButton(button, id);
        heights->addWidget(button);
    }
    heights->addStretch(1);
    column->addLayout(heights);

    auto *grid = new QGridLayout;
    setScaledSpacing(*grid, 2);
    for (std::size_t i = 0; i < PLACES.size(); ++i) {
        auto *button = new QRadioButton;
        button->setObjectName(u"zero-"_s + QLatin1StringView(PLACES[i].key));
        button->setAccessibleName(tr(PLACES[i].name));
        button->setAccessibleDescription(explained);
        button->setToolTip(tr("%1\n%2").arg(tr(PLACES[i].name), explained));
        showsTipOnFocus(*button);
        m_places->addButton(button, int(i));
        grid->addWidget(button, int(i) / COLUMNS, int(i) % COLUMNS);
    }
    grid->addWidget(new QLabel(tr("back")), 0, COLUMNS);
    grid->addWidget(new QLabel(tr("front")), 2, COLUMNS);
    grid->setColumnStretch(COLUMNS + 1, 1);
    column->addLayout(grid);

    m_pick->setObjectName(u"zeroPick"_s);
    m_pick->setText(tr("Pick a point"));
    m_pick->setToolTip(tr("Then click anywhere on the blank in the view."));
    m_pick->setAccessibleDescription(m_pick->toolTip());
    m_pick->setCheckable(true);
    column->addWidget(m_pick, 0, Qt::AlignLeft);
    setFocusProxy(m_heights->button(TOP));

    setZero({});
    connect(m_heights, &QButtonGroup::idClicked, this, &ZeroField::read);
    connect(m_places, &QButtonGroup::idClicked, this, &ZeroField::read);
    connect(m_pick, &QToolButton::toggled, this, &ZeroField::pickingChanged);
}

/** A button was chosen. After a point of its own, the other group has none: then the usual one of it counts. */
void ZeroField::read() {
    const int place = m_places->checkedId();
    setZero({{u"height"_s, m_heights->checkedId() == BOTTOM ? u"bottom"_s : u"top"_s},
             {u"place"_s, place < 0 ? u"front_left"_s : QString::fromLatin1(PLACES[std::size_t(place)].key)}});
    setPicking(false);
    emit changed();
}

void ZeroField::setZero(const QJsonObject &zero) {
    m_zero = zero.isEmpty() ? QJsonObject{{u"height"_s, u"top"_s}, {u"place"_s, u"front_left"_s}} : zero;
    clear(*m_heights);
    clear(*m_places);
    if (m_zero.contains("at"_L1))
        return;
    m_heights->button(m_zero["height"_L1].toString() == "bottom"_L1 ? BOTTOM : TOP)->setChecked(true);
    for (std::size_t i = 0; i < PLACES.size(); ++i)
        if (m_zero["place"_L1].toString() == QLatin1StringView(PLACES[i].key))
            m_places->button(int(i))->setChecked(true);
}

bool ZeroField::isPicking() const { return m_pick->isChecked(); }

void ZeroField::setPicking(bool picking) { m_pick->setChecked(picking); }
