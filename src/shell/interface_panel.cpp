#include "interface_panel.h"

#include "fit_panel.h"
#include "operation_panel_parts.h"
#include "parameters.h"
#include "project.h"
#include "steady_scroll_area.h"
#include "step_edit.h"
#include "stock_facts.h"
#include "translations.h"
#include "value_field.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;
using namespace operation_panel;

InterfacePanel::InterfacePanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_lengths(*this, project), m_adds(new QComboBox), m_fit(new QComboBox), m_cuts(new QLabel),
      m_source(new QLabel), m_swap(new QToolButton), m_section(new GapSection) {
    auto *layout = panelLayout(*this);
    layout->addWidget(headingOf(tr("Interface sketch")));
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    auto *area = new FittingScrollArea; // the rules of the sketch are below it: in a low window both scroll
    area->setWidget(fields);
    area->mayBeLower(true);
    layout->addWidget(area);

    // E2, E3: who gains the shape and who loses it.
    mayBeNarrow(*m_adds);
    showsWordsFrom(*m_adds, WordsFrom::data);
    m_adds->setToolTip(tr("The part that the shape is added to"));
    addNamedRow(*m_form, tr("Adds it"), m_adds, rowOf(m_adds), "SCR-SKETCH-08.E2"_L1);
    m_cuts->setWordWrap(true);
    showsWordsFrom(*m_cuts, WordsFrom::data);
    m_swap->setText(u"⇅"_s);
    m_swap->setObjectName(u"interfaceSwap"_s);
    m_swap->setToolTip(tr("Swap the two parts"));
    m_swap->setAccessibleName(tr("Swap the two parts"));
    addNamedRow(*m_form, tr("Cuts it"), m_cuts, rowOf(m_cuts, m_swap), "SCR-SKETCH-08.E3"_L1);
    connect(m_adds, &QComboBox::currentIndexChanged, this, &InterfacePanel::choose);
    connect(m_swap, &QToolButton::clicked, this, &InterfacePanel::swap);

    // E4: the fit, its number and the picture of the gap.
    FitPanel::fillFits(*m_fit);
    mayBeNarrow(*m_fit);
    m_fit->setAccessibleName(tr("Fit"));
    addNamedRow(*m_form, tr("Fit"), m_fit, rowOf(m_fit), "SCR-SKETCH-08.E4"_L1);
    connect(m_fit, &QComboBox::currentIndexChanged, this, [this] {
        if (m_isFilling)
            return;
        m_isTyped = false; // the number of the fit again
        choose();
    });
    auto *gap = m_lengths.add(*m_form, u"gap"_s, tr("Per side"), tr("gap per side"), tr("How much larger the cut is than the shape, on every side and in its depth"));
    gap->setObjectName(u"interfaceGap"_s);
    connect(gap->line(), &QLineEdit::textEdited, this, [this] {
        m_isTyped = true;
        showGap();
    });
    m_source->setWordWrap(true);
    showsWordsFrom(*m_source, WordsFrom::core);
    m_form->addRow(QString(), m_source);
    m_sectionRow = rowOf(m_section);
    m_form->addRow(m_sectionRow);

    // E5: one depth for both.
    m_lengths.add(*m_form, u"depth"_s, tr("Depth"), tr("interface depth"), tr("How far the shape reaches into the other part"))
        ->setObjectName(u"SCR-SKETCH-08.E5"_s);

    auto *foot = addFoot(*layout);
    auto *problem = new QLabel, *note = new QLabel;
    problem->setWordWrap(true);
    problem->setObjectName(u"interfaceProblem"_s);
    showsWordsFrom(*problem, WordsFrom::core);
    note->setWordWrap(true);
    note->setObjectName(u"interfaceNote"_s);
    foot->addRow(problem);
    foot->addRow(note);
    const auto okCancel = addOkCancel(*layout, "interface"_L1);
    attachStatus(*this, *foot, *problem, note, *okCancel.ok);
    connect(okCancel.ok, &QPushButton::clicked, this, &InterfacePanel::accepted);
    connect(okCancel.cancel, &QPushButton::clicked, this, &InterfacePanel::cancelled);
    refuse({});
    warn({});
}

QString InterfacePanel::fit() const { return m_fit->currentData().toString(); }

QJsonObject InterfacePanel::clearance() const {
    const auto cut = m_adds->currentData().toString() == "still"_L1 ? u"moving"_s : u"still"_s;
    return m_joint[cut][u"fits"_s][fit()].toObject();
}

void InterfacePanel::start(const QJsonObject &joint) {
    m_joint = joint;
    m_isFilling = true;
    const bool isNew = !joint.contains("feature"_L1);
    const QJsonObject formulas{{u"depth"_s, joint[u"depthFormula"_s]}, {u"gap"_s, joint[u"gapFormula"_s]}};
    m_fit->setCurrentIndex(std::max(0, m_fit->findData(isNew ? u"slip"_s : joint[u"fit"_s].toString())));
    m_isTyped = joint.contains("gap"_L1);
    if (isNew)
        m_lengths.start(u"depth"_s, u"1/4 in"_s, u"5 mm"_s);
    else
        m_lengths.field(u"depth"_s)->setFormula(settingText(m_project, joint, formulas, u"depth"_s));
    if (m_isTyped)
        m_lengths.field(u"gap"_s)->setFormula(settingText(m_project, joint, formulas, u"gap"_s));
    m_adds->clear();
    for (const auto &side : {u"still"_s, u"moving"_s})
        m_adds->addItem(QString(), side);
    m_adds->setCurrentIndex(std::max(0, m_adds->findData(joint[u"adds"_s].toString())));
    m_isFilling = false;
    refuse({});
    showSides();
}

void InterfacePanel::follow(const QJsonObject &joint) {
    m_joint = joint;
    showSides();
}

void InterfacePanel::swap() { m_adds->setCurrentIndex(1 - m_adds->currentIndex()); }

void InterfacePanel::choose() {
    if (m_isFilling)
        return;
    showSides();
    emit edited();
}

void InterfacePanel::showSides() {
    const auto nameOf = [this](int row) { return m_joint[m_adds->itemData(row).toString()][u"name"_s].toString(); };
    for (int row = 0; row < m_adds->count(); ++row)
        m_adds->setItemText(row, nameOf(row));
    const int adds = m_adds->currentIndex();
    m_adds->setAccessibleName(tr("Adds it: %1", "a part").arg(nameOf(adds)));
    m_cuts->setText(nameOf(1 - adds));
    m_cuts->setAccessibleName(tr("Cuts it: %1", "a part").arg(nameOf(1 - adds)));
    showGap();
}

void InterfacePanel::showGap() {
    auto &field = *m_lengths.field(u"gap"_s);
    const auto taken = clearance();
    if (!m_isTyped)
        field.setFormula(m_project.show(taken[u"perSide"_s].toDouble()).text);
    m_source->setText(m_isTyped ? QString() : taken[u"source"_s].toString());
    m_form->setRowVisible(m_source, !m_source->text().isEmpty());
    const auto gap = m_isTyped ? m_project.readLength(readFormula(m_project, field.liveFormula(), u"length"_s).shown).value_or(0) : taken[u"perSide"_s].toDouble();
    m_section->setGap(gap, !m_isTyped && fit() == "press"_L1, tr("%1 per side", "a length").arg(m_project.show(gap).text + (usesMillimetres(m_project) ? u" mm"_s : u" in"_s)));
    m_form->setRowVisible(m_sectionRow, gap > 0); // no gap, nothing to magnify
}

QJsonObject InterfacePanel::arguments() const {
    auto args = m_lengths.arguments();
    args.insert(u"adds"_s, m_adds->currentData().toString());
    args.insert(u"fit"_s, fit());
    if (!m_isTyped)
        args.remove(u"gap"_s); // else the fit would no longer set it
    return args;
}
