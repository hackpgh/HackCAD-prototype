#include "metal_bar_panel.h"

#include "operation_panel_parts.h"
#include "stock_facts.h"
#include "translations.h"
#include "value_field.h"

#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

using namespace Qt::StringLiterals;
using namespace operation_panel;

} // namespace

MetalBarPanel::MetalBarPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_length(*this, project), m_width(*this, project), m_heading(headingOf({})), m_alloy(new QLabel), m_problem(new QLabel) {
    auto *layout = panelLayout(*this);
    m_heading->setObjectName(u"metalBarStock"_s);
    m_heading->setWordWrap(true);
    showsWordsFrom(*m_heading, WordsFrom::data); // the name of the stock
    layout->addWidget(m_heading);
    m_alloy->setObjectName(u"metalBarAlloy"_s);
    m_alloy->setWordWrap(true);
    showsWordsFrom(*m_alloy, WordsFrom::data);
    layout->addWidget(m_alloy);

    auto *fields = new QWidget;
    m_form = formOf(*fields);
    m_length.add(*m_form, u"length"_s, tr("Length"), tr("length"), tr("How long the part is; a formula such as =leg works too"));
    m_width.add(*m_form, u"width"_s, tr("Width"), tr("width"), tr("How wide a piece you cut from the plate"));
    m_problem->setObjectName(u"metalBarProblem"_s);
    m_problem->setWordWrap(true);
    m_form->addRow(m_problem);
    addScrolled(*layout, fields);

    const auto buttons = addOkCancel(*layout, "metalBar"_L1);
    connect(buttons.ok, &QPushButton::clicked, this, &MetalBarPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &MetalBarPanel::cancelled);
    showsWordsFrom(*m_problem, WordsFrom::core);
    attachStatus(*this, *m_form, *m_problem, nullptr, *buttons.ok);
    reset();
}

void MetalBarPanel::reset() {
    // Ours, no rule of a shop: short enough to see the section, long enough to see that it is a bar.
    m_length.start(u"length"_s, u"6"_s, u"150"_s);
    m_width.start(u"width"_s, u"4"_s, u"100"_s);
    showUnfit({});
    showStock(nullptr);
    refuse({});
    setAcceptable(true);
}

void MetalBarPanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    m_length.load(settings, formulas);
    if (settings.contains("width"_L1))
        m_width.load(settings, formulas);
}

void MetalBarPanel::showStock(const StockFacts *stock) {
    // The name of a stock ends with its alloy, which has its own line here.
    auto name = stock ? stock->name : tr("No metal stock yet · Pick a size in the library");
    if (stock && name.endsWith(u", "_s + stock->material))
        name.chop(stock->material.size() + 2);
    m_heading->setText(name);
    m_alloy->setText(stock ? stock->material : QString{});
    m_alloy->setVisible(stock != nullptr);
    m_isPlate = stock && !stock->hasWidth();
    m_form->setRowVisible(width().parentWidget(), m_isPlate);
}

QString MetalBarPanel::missing() const {
    return !m_length.isComplete() ? tr("Enter a length") : m_isPlate && !m_width.isComplete() ? tr("Enter a width") : QString();
}

QJsonObject MetalBarPanel::sizes() const {
    auto sizes = m_length.arguments();
    if (!m_isPlate)
        return sizes;
    auto create = sizes.value("create"_L1).toArray();
    const auto across = m_width.arguments();
    sizes.insert(u"width"_s, across["width"_L1]);
    for (const auto &one : across["create"_L1].toArray())
        create.append(one);
    if (!create.isEmpty())
        sizes.insert(u"create"_s, create);
    return sizes;
}

bool MetalBarPanel::read() { return m_length.enter() && (!m_isPlate || m_width.enter()); }

/** What a reason is called here: the core says the same of any size that is 0 or less, by the name of its field. */
QString MetalBarPanel::inWords(const QString &reason) {
    if (reason == "Enter a length"_L1 || reason == "`args.length` must be more than 0"_L1)
        return tr("Enter a length");
    if (reason == "Enter a width"_L1 || reason == "`args.width` must be more than 0"_L1)
        return tr("Enter a width");
    return reason;
}

void MetalBarPanel::showUnfit(const QString &reason) {
    m_length.showUnfit(reason == tr("Enter a length") ? u"length"_s : QString());
    m_width.showUnfit(reason == tr("Enter a width") ? u"width"_s : QString());
}

void MetalBarPanel::nameParts(bool named) { length().parentWidget()->setObjectName(named ? u"SCR-MACH-01.E4"_s : QString()); }
