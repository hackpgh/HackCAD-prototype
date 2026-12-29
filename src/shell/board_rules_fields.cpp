#include "board_rules_fields.h"

#include "board_words.h"
#include "cards.h"
#include "interface_scale.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "screen_part.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

// What the fields of a bit start with: a common engraving bit, cut just through the copper. Our own values, to be typed over.
constexpr double ANGLE = 30, TIP = 0.1, DIAMETER = 0.8, DEPTH = 0.1;

} // namespace

BoardRulesFields::BoardRulesFields(Project &project, QWidget *parent) : QWidget(parent), m_project(project) {
    nameScreenPart(*this, "SCR-ELEC-02.E6"_L1, tr("Rules"));
    auto *layout = operation_panel::panelLayout(*this);
    layout->addWidget(operation_panel::headingOf(tr("Rules")));
    auto *fields = new QWidget;
    auto *form = operation_panel::formOf(*fields);
    const auto field = [&project](const QString &name, const QString &spoken) {
        auto *made = new LengthField(project);
        made->setObjectName(name);
        made->setAccessibleName(spoken);
        return made;
    };
    m_width = field(u"ruleWidth"_s, tr("Width of new traces"));
    m_clearance = field(u"ruleClearance"_s, tr("Clearance"));
    form->addRow(tr("Width"), m_width);
    form->addRow(tr("Clearance"), m_clearance);
    layout->addWidget(fields);
    m_from = quietLabel({});
    m_from->setObjectName(u"ruleFrom"_s);
    m_from->setWordWrap(true);
    layout->addWidget(m_from);
    m_choose = new QPushButton(tr("Choose bit"));
    m_choose->setObjectName(u"ruleChoose"_s);
    m_choose->setCheckable(true);
    m_choose->setAutoDefault(false);
    layout->addWidget(m_choose);

    m_bit = new QWidget;
    m_bitForm = operation_panel::formOf(*m_bit);
    m_kind = new QComboBox;
    m_kind->setObjectName(u"bitKind"_s);
    m_kind->addItem(tr("V-bit"), u"v"_s);
    m_kind->addItem(tr("End mill"), u"end"_s);
    m_angle = new QDoubleSpinBox;
    m_angle->setObjectName(u"bitAngle"_s);
    m_angle->setAccessibleName(tr("Angle of the bit"));
    m_angle->setRange(5, 170);
    m_angle->setDecimals(1);
    m_angle->setSuffix(u"°"_s);
    m_tip = field(u"bitTip"_s, tr("Width of the tip"));
    m_diameter = field(u"bitDiameter"_s, tr("Diameter of the bit"));
    m_depth = field(u"bitDepth"_s, tr("Depth of the cut"));
    m_angle->setValue(ANGLE);
    m_tip->setLength(TIP);
    m_diameter->setLength(DIAMETER);
    m_depth->setLength(DEPTH);
    m_bitForm->addRow(tr("Bit"), m_kind);
    m_bitForm->addRow(tr("Angle"), m_angle);
    m_bitForm->addRow(tr("Tip"), m_tip);
    m_bitForm->addRow(tr("Diameter"), m_diameter);
    m_bitForm->addRow(tr("Depth"), m_depth);
    auto *buttons = new QHBoxLayout;
    auto *use = new QPushButton(tr("Use this bit"));
    use->setObjectName(u"bitUse"_s);
    use->setAutoDefault(false);
    m_none = new QPushButton(tr("No bit"));
    m_none->setObjectName(u"bitNone"_s);
    m_none->setAutoDefault(false);
    buttons->addWidget(use);
    buttons->addWidget(m_none);
    m_bitForm->addRow(buttons);
    layout->addWidget(m_bit);
    m_bit->hide();
    showKind();

    connect(m_choose, &QPushButton::toggled, m_bit, &QWidget::setVisible);
    connect(m_kind, &QComboBox::activated, this, &BoardRulesFields::showKind);
    connect(m_width, &LengthField::lengthChanged, this, [this](double width) { emit rulesWanted({{u"width"_s, width}}); });
    connect(m_clearance, &LengthField::lengthChanged, this, [this](double gap) { emit rulesWanted({{u"clearance"_s, gap}}); });
    connect(use, &QPushButton::clicked, this, [this] {
        for (auto *one : {m_tip, m_diameter, m_depth})
            one->read();
        const auto kind = m_kind->currentData().toString();
        QJsonObject bit{{u"kind"_s, kind}, {u"depth"_s, m_depth->length()}};
        if (kind == "v"_L1) {
            bit[u"angle"_s] = m_angle->value();
            bit[u"tip"_s] = m_tip->length();
        } else {
            bit[u"diameter"_s] = m_diameter->length();
        }
        emit rulesWanted({{u"bit"_s, bit}});
        m_choose->setChecked(false);
    });
    connect(m_none, &QPushButton::clicked, this, [this] {
        emit rulesWanted({{u"bit"_s, QJsonValue()}});
        m_choose->setChecked(false);
    });
}

void BoardRulesFields::showKind() {
    const bool isPointed = m_kind->currentData().toString() == "v"_L1;
    m_bitForm->setRowVisible(m_angle, isPointed);
    m_bitForm->setRowVisible(m_tip, isPointed);
    m_bitForm->setRowVisible(m_diameter, !isPointed);
}

// trace: R-ELEC-009.C6, C7
void BoardRulesFields::showRules(const QJsonObject &rules) {
    const auto show = [](LengthField &field, double length) {
        if (field.length() != length)
            field.setLength(length);
    };
    show(*m_width, rules[u"width"].toDouble());
    show(*m_clearance, rules[u"clearance"].toDouble());
    m_from->setText(board_words::rulesText(m_project, rules));
    const auto bit = rules[u"bit"].toObject();
    m_choose->setText(bit.isEmpty() ? tr("Choose bit") : tr("Change bit"));
    m_none->setEnabled(!bit.isEmpty());
    if (bit.isEmpty() || m_choose->isChecked())
        return;
    m_kind->setCurrentIndex(m_kind->findData(bit[u"kind"].toString()));
    m_depth->setLength(bit[u"depth"].toDouble(DEPTH));
    if (bit[u"kind"].toString() == "v"_L1) {
        m_angle->setValue(bit[u"angle"].toDouble(ANGLE));
        m_tip->setLength(bit[u"tip"].toDouble(TIP));
    } else {
        m_diameter->setLength(bit[u"diameter"].toDouble(DIAMETER));
    }
    showKind();
}
