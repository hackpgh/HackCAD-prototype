#include "snap_panel.h"

#include "length_field.h"
#include "project.h"
#include "screen_part.h"
#include "translations.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

#include <initializer_list>

using namespace Qt::StringLiterals;
using namespace operation_panel;

SnapPanel::SnapPanel(Project &project, QWidget *parent)
    : AssemblyToolPanel(parent), m_front(new QRadioButton(tr("Front", "the side of a rail"))), m_back(new QRadioButton(tr("Back", "the side of a rail"))),
      m_out(new LengthField(project)), m_beside(new LengthField(project)), m_pulley(new QCheckBox(tr("Add pulley GT2 20T"))), m_problem(new QLabel),
      m_warning(new QLabel) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    auto *rows = new QVBoxLayout(fields);
    rows->setContentsMargins(0, 0, 0, 0);
    auto *part = new QWidget;
    m_form = formOf(*part);
    m_form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    rows->addWidget(part);
    rows->addStretch();
    nameScreenPart(*part, "SCR-MOTION-02.E8"_L1, tr("Motor at the end of the rail"));
    m_parts.append({part, "SCR-MOTION-02.E8"_L1});

    auto *sides = new QWidget;
    auto *sideRow = new QVBoxLayout(sides); // below each other: beside each other they have no room with large letters
    sideRow->setContentsMargins(0, 0, 0, 0);
    m_front->setObjectName(u"snapFront"_s);
    m_back->setObjectName(u"snapBack"_s);
    for (auto *side : {m_front, m_back}) {
        side->setToolTip(tr("The belt runs along this side of the rail"));
        sideRow->addWidget(side);
        connect(side, &QRadioButton::clicked, this, &SnapPanel::edited);
    }
    m_form->addRow(tr("Belt side"), sides);

    m_out->setObjectName(u"snapOut"_s);
    m_beside->setObjectName(u"snapBeside"_s);
    m_out->explain(tr("From the end of the rail to the shaft of the motor"));
    m_beside->explain(tr("From the middle of the rail to the shaft of the motor"));
    const auto add = [this](const QString &name, LengthField *field) {
        auto *label = new QLabel(name);
        label->setBuddy(field);
        m_form->addRow(label, field);
        field->installEventFilter(this);
    };
    add(tr("From the rail end"), m_out);
    add(tr("From the rail centre"), m_beside);
    m_pulley->setObjectName(u"snapPulley"_s);
    m_pulley->setToolTip(tr("Puts a pulley with 20 teeth on the shaft, level with an idler that is there"));
    m_form->addRow(m_pulley);
    connect(m_pulley, &QCheckBox::clicked, this, &SnapPanel::edited);
    connect(m_out, &LengthField::lengthChanged, this, [this](double length) { ask(u"out"_s, length); });
    connect(m_beside, &LengthField::lengthChanged, this, [this](double length) { ask(u"beside"_s, length); });
    addScrolled(*layout, fields);

    m_foot = addFoot(*layout);
    for (auto *label : {m_problem, m_warning}) {
        showsWordsFrom(*label, WordsFrom::core);
        label->setWordWrap(true);
        m_foot->addRow(label);
    }
    m_problem->setObjectName(u"snapProblem"_s);
    m_warning->setObjectName(u"snapWarning"_s);
    const auto buttons = addOkCancel(*layout, "snap"_L1);
    attachStatus(*this, *m_foot, *m_problem, m_warning, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, &SnapPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &SnapPanel::cancelled);
    begin();
    refuse({});
    warn({});
    nameParts(false);
}

void SnapPanel::begin() {
    m_asked = {};
    m_back->setChecked(true);
    m_pulley->setChecked(true);
    setAcceptable(false);
}

void SnapPanel::enter() { m_back->setFocus(); }

bool SnapPanel::wantsPulley() const { return m_pulley->isChecked(); }
bool SnapPanel::isBack() const { return m_back->isChecked(); }

void SnapPanel::ask(const QString &name, const QJsonValue &value) {
    m_asked.insert(name, value);
    emit edited();
}

void SnapPanel::setOffsets(double out, double beside) {
    m_asked = {{"out"_L1, out}, {"beside"_L1, beside}};
    m_out->setLength(out);
    m_beside->setLength(beside);
    emit edited();
}

QJsonObject SnapPanel::arguments() const {
    auto all = m_asked;
    all.insert("side"_L1, isBack() ? "back"_L1 : "front"_L1);
    return all;
}

void SnapPanel::show(const QJsonObject &plan) {
    const bool fits = plan["fits"_L1].toBool();
    if (fits) {
        m_out->setLength(plan["out"_L1].toDouble());
        m_beside->setLength(plan["beside"_L1].toDouble());
    }
    QStringList remarks;
    for (const auto &one : plan["remarks"_L1].toArray())
        remarks << one.toString();
    warn(remarks.join(u' '));
    refuse(plan["reason"_L1].toString());
    setAcceptable(fits);
}

bool SnapPanel::eventFilter(QObject *watched, QEvent *event) {
    if (!isEnter(watched, event))
        return ToolPanel::eventFilter(watched, event);
    for (auto *field : {m_out, m_beside})
        if (field->hasFocus())
            field->read();
    emit accepted();
    return true;
}
