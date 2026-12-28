#include "sheet_tolerance.h"

#include "drawing_page.h"
#include "interface_scale.h"
#include "project.h"
#include "sheet_paper.h"
#include "tolerance_mode.h"
#include "tolerance_panel.h"
#include "workspace_mode.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QPushButton>

#include <utility>

using namespace Qt::StringLiterals;

SheetTolerance::SheetTolerance(const ModeHost &host, DrawingPage &page)
    : m_project(host.project), m_page(&page), m_panel(new TolerancePanel(host.project, "sheetTolerance"_L1)), m_inModel(new QPushButton(tr("Tolerance in the model…"))) {
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    m_inModel->setObjectName(u"toleranceInModel"_s);
    layout->addWidget(m_inModel, 0, Qt::AlignLeft);
    layout->addWidget(m_panel, 1);
    host.properties.insertWidget(host.properties.count() - 1, this, 1);
    hide();
    connect(m_panel, &TolerancePanel::accepted, this, &SheetTolerance::commit);
    connect(m_panel, &TolerancePanel::cancelled, m_panel, &TolerancePanel::restore);
    connect(m_inModel, &QPushButton::clicked, this, [this, showModel = host.showModel, &modes = host.modes] {
        const auto source = m_page->paper().chosenDimension()["sources"_L1].toArray().first().toObject();
        const auto feature = source["feature"_L1].toString(), size = source["size"_L1].toString();
        showModel();
        if (auto *tool = modes.find<ToleranceMode>())
            tool->openWith(feature, size == "hole"_L1 ? u"diameter"_s : size); // a callout stands for the whole hole
    });
}

void SheetTolerance::showChosen(bool isOpen) {
    const auto chosen = isOpen && m_page ? m_page->paper().chosenDimension() : QJsonObject();
    const auto measured = chosen["measured"_L1].toObject();
    const bool isOfModel = !chosen["sources"_L1].toArray().isEmpty(), isOwn = !isOfModel && !measured.isEmpty();
    setVisible(isOfModel || isOwn);
    m_inModel->setVisible(isOfModel);
    m_panel->setVisible(isOwn);
    const auto id = isOwn ? chosen["id"_L1].toString() : QString();
    const bool isSame = std::exchange(m_dimension, id) == id;
    if (isOwn && !(isSame && m_panel->isEdited()))
        m_panel->open({{u"measured"_s, measured}}, {});
}

void SheetTolerance::commit() {
    if (!m_page || m_dimension.isEmpty() || !m_panel->isEdited() || !m_panel->read())
        return;
    auto args = m_panel->arguments();
    args.insert(u"dimension"_s, m_dimension);
    args.insert(u"measured"_s, m_page->paper().chosenDimension()["measured"_L1]);
    if (!m_page->send(u"set_sheet_tolerance"_s, args))
        return m_panel->refuse(m_project.problem());
    m_panel->restore(); // the sheet is read again, and brings the new one
}
