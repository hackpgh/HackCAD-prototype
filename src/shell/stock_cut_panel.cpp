#include "stock_cut_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "saw_library.h"
#include "stock_cuts.h"
#include "stock_facts.h"
#include "theme.h"
#include "translations.h"

#include <QButtonGroup>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

#include <cstddef>
#include <tuple>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

/** A label of a line of its own, as wide as the panel. */
QLabel *lineOf(const QString &name, const QString &text = {}) {
    auto *label = new QLabel(text);
    label->setObjectName(name);
    label->setWordWrap(true);
    return label;
}

/** The name of a group of fields, in bold. */
QLabel *headingOf(const QString &text) {
    auto *label = lineOf({}, text);
    auto font = label->font();
    font.setBold(true);
    label->setFont(font);
    return label;
}

} // namespace

StockCutPanel::StockCutPanel(const Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_stock(lineOf(u"cutStock"_s)), m_noGrain(lineOf(u"noGrain"_s)), m_kerf(lineOf(u"sawKerf"_s)),
      m_sawGrain(lineOf(u"sawGrain"_s)), m_problem(lineOf(u"stockCutProblem"_s)), m_along(new QRadioButton), m_across(new QRadioButton),
      m_name(new QLineEdit) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    for (int i = 0; i < 3; ++i)
        m_form->addRow(m_steps[std::size_t(i)] = lineOf(u"cutStep%1"_s.arg(i + 1)));
    showsWordsFrom(*m_stock, WordsFrom::data);
    m_stock->setAccessibleName(tr("Stock"));
    m_form->addRow(m_stock);

    // E3: the two sides that the grain can run along.
    auto *grain = new QWidget;
    auto *choices = panelLayout(*grain);
    setScaledSpacing(*choices, 4);
    choices->addWidget(headingOf(tr("Grain")));
    choices->addWidget(m_noGrain);
    showsWordsFrom(*m_noGrain, WordsFrom::data);
    auto *group = new QButtonGroup(this);
    for (const auto &[button, name, value] : {std::tuple{m_along, u"grainAlongLength"_s, u"length"_s}, {m_across, u"grainAlongWidth"_s, u"width"_s}}) {
        button->setObjectName(name);
        button->setToolTip(tr("The grain is the way the fibres of the wood run. A part is strongest along it, and it shows on the face"));
        button->installEventFilter(this);
        group->addButton(button);
        choices->addWidget(button);
        connect(button, &QRadioButton::clicked, this, [this, value] { emit grainPicked(value); });
    }
    grain->setAccessibleName(tr("Grain"));
    m_form->addRow(grain);
    m_parts.append({grain, "SCR-WOOD-02.E3"_L1});

    // E4.
    m_name->setAccessibleName(tr("Name"));
    m_name->installEventFilter(this);
    m_form->addRow(tr("Name"), m_name);
    m_parts.append({m_name, "SCR-WOOD-02.E4"_L1});
    connect(m_name, &QLineEdit::textEdited, this, [this](const QString &text) {
        m_isNamed = !text.trimmed().isEmpty();
        emit edited();
    });

    // E5: what the blade takes away.
    auto *saw = new QWidget;
    auto *lines = panelLayout(*saw);
    setScaledSpacing(*lines, 2);
    lines->addWidget(headingOf(tr("Saw cut")));
    m_kerf->setToolTip(tr("Kerf: the width of the blade, which each cut turns into dust. It comes from the saw profile of the space"));
    showsWordsFrom(*m_kerf, WordsFrom::data);
    lines->addWidget(m_kerf);
    lines->addWidget(lineOf(u"sawDust"_s, tr("The saw turns this much wood into dust at each cut")));
    m_sawGrain->setToolTip(tr("Whether a part may be turned on the sheet, across its grain, when the sheets are laid out. It comes from the saw profile"));
    lines->addWidget(m_sawGrain);
    saw->setAccessibleName(tr("Saw cut"));
    m_form->addRow(saw);
    m_parts.append({saw, "SCR-WOOD-02.E5"_L1});

    showsWordsFrom(*m_problem, WordsFrom::core);
    m_form->addRow(m_problem);
    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, "stockCut"_L1);
    attachStatus(*this, *m_form, *m_problem, nullptr, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, &StockCutPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &StockCutPanel::cancelled);
    reset();
    nameParts(false);
}

void StockCutPanel::reset() {
    m_isNamed = false;
    m_name->clear();
    showNaming(true);
    showStock(nullptr);
    showSides({}, {});
    showGrain({});
    showStep(1);
    refuse({});
    setAcceptable(true);
}

void StockCutPanel::showStock(const ProjectStock *stock) {
    m_noGrain->setVisible(stock && !stock->grain);
    if (!stock) {
        m_stock->setText(tr("Double-click a board or a sheet in the library"));
        m_stock->setToolTip({});
        return;
    }
    const auto unit = usesMillimetres(m_project) ? u" mm"_s : u" in"_s;
    const double thickness = stock->actual.thickness;
    m_stock->setText(stock->name + u'\n' + tr("%1 thick").arg(stock->milledKind.isEmpty() ? stock->rough.thickness : stock->milledText));
    m_stock->setToolTip(tr("Exactly %1").arg(QString::number(usesMillimetres(m_project) ? thickness : thickness / 25.4, 'g', 6) + unit));
    m_noGrain->setText(tr("%1 has no grain").arg(stock->material));
}

void StockCutPanel::showSides(const QString &length, const QString &width) {
    m_along->setText(grainWords(true, length, width));
    m_across->setText(grainWords(false, length, width));
}

void StockCutPanel::showGrain(const QString &grain) {
    auto *group = m_along->group();
    group->setExclusive(false); // or none could be off
    m_along->setChecked(grain == "length"_L1);
    m_across->setChecked(grain == "width"_L1);
    group->setExclusive(true);
}

void StockCutPanel::showSaw(const Saw &saw) {
    const auto unit = usesMillimetres(m_project) ? u" mm"_s : u" in"_s;
    m_kerf->setText(tr("%1 · from %2").arg(m_project.show(saw.kerf).text + unit, saw.name));
    m_sawGrain->setText(saw.keepsGrain ? tr("Parts keep their grain direction on the sheet") : tr("Parts may be turned across the grain on the sheet"));
}

void StockCutPanel::showStep(int now) {
    const std::array words{tr("Pick the stock"), tr("Draw the outline"), tr("Name the part")};
    for (int i = 0; i < 3; ++i) {
        auto &label = *m_steps[std::size_t(i)];
        const bool isNow = i + 1 == now;
        label.setText((i + 1 < now ? u"✓ "_s : isNow ? u"▸ "_s : u"   "_s) + u"%1 "_s.arg(i + 1) + words[std::size_t(i)]);
        auto font = label.font();
        font.setBold(isNow);
        label.setFont(font);
        label.setAccessibleDescription(i + 1 < now ? tr("Done") : isNow ? tr("Next") : QString());
    }
}

QString StockCutPanel::name() const { return m_name->text().trimmed(); }

void StockCutPanel::setName(const QString &name) { m_name->setText(name); }

bool StockCutPanel::isNamed() const { return m_isNamed; }

void StockCutPanel::showNaming(bool shown) {
    m_form->setRowVisible(m_name, shown);
    m_steps[2]->setVisible(shown);
}

void StockCutPanel::enter() { (m_across->isChecked() ? m_across : m_along)->setFocus(Qt::TabFocusReason); }

void StockCutPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

bool StockCutPanel::eventFilter(QObject *watched, QEvent *event) {
    if (!isEnter(watched, event))
        return ToolPanel::eventFilter(watched, event);
    emit accepted();
    return true;
}
