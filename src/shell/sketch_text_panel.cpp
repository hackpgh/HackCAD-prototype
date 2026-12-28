#include "sketch_text_panel.h"

#include "operation_panel_parts.h"
#include "parameters.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_text.h"
#include "stock_facts.h"
#include "text_fields.h"
#include "value_field.h"
#include "workspace_mode.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr std::array<QLatin1StringView, 3> ALIGNS{"left"_L1, "centre"_L1, "right"_L1};

} // namespace

SketchTextPanel::SketchTextPanel(const ModeHost &host, SketchText &tool, QWidget *parent)
    : QWidget(parent), m_project(host.project), m_tool(tool), m_text(new TextFields(host.project, host.settings, TextFields::LostFont::Refuses, this)),
      m_height(new ValueField(host.project, u"length"_s)), m_align(new QButtonGroup(this)), m_problem(new QLabel), m_openProperties(host.openProperties) {
    nameScreenPart(*this, "SCR-SKETCH-05"_L1, tr("Text"));
    auto *layout = panelLayout(*this);
    layout->addWidget(headingOf(tr("Text")));
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    m_text->addTo(*m_form, tr("Words"));
    nameScreenPart(m_text->words(), "SCR-SKETCH-05.E1"_L1, tr("Text"));
    nameScreenPart(m_text->font(), "SCR-SKETCH-05.E2"_L1, tr("Font"));
    m_height->setLabel(tr("text height"));
    m_height->line()->setAccessibleName(tr("Height"));
    m_height->setToolTip(tr("How high a capital H is: a number, a parameter or a formula"));
    addNamedRow(*m_form, tr("Height"), m_height->line(), rowOf(m_height), "SCR-SKETCH-05.E3"_L1);

    auto *aligns = new QWidget;
    auto *row = new QHBoxLayout(aligns);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    const std::array words{tr("Left"), tr("Centre"), tr("Right")};
    const std::array tips{tr("The text begins at the point that you click"), tr("The text has its middle at the point that you click"),
                          tr("The text ends at the point that you click")};
    for (std::size_t i = 0; i < ALIGNS.size(); ++i) {
        auto *button = new QToolButton;
        button->setText(words[i]);
        button->setAccessibleName(words[i]);
        button->setToolTip(tips[i]);
        button->setCheckable(true);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_align->addButton(button, int(i));
        row->addWidget(button);
    }
    m_align->button(0)->setChecked(true);
    addNamedRow(*m_form, tr("Align"), m_align->button(0), aligns, "SCR-SKETCH-05.E4"_L1);
    m_problem->setObjectName(u"sketchTextProblem"_s);
    m_problem->setWordWrap(true);
    m_form->addRow(m_problem);
    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, "sketchText"_L1);
    m_ok = buttons.ok;
    nameScreenPart(*buttons.row, "SCR-SKETCH-05.E5"_L1, tr("OK and Cancel"));

    connect(m_text, &TextFields::edited, this, &SketchTextPanel::edited);
    connect(m_text, &TextFields::entered, this, &SketchTextPanel::accept);
    connect(m_height->line(), &QLineEdit::textEdited, this, &SketchTextPanel::edited);
    connect(m_height, &ValueField::formulaChanged, this, &SketchTextPanel::edited);
    connect(m_height, &ValueField::entered, this, &SketchTextPanel::accept);
    connect(m_align, &QButtonGroup::idToggled, this, [this](int, bool on) {
        if (on)
            edited();
    });
    connect(buttons.ok, &QPushButton::clicked, this, &SketchTextPanel::accept);
    connect(buttons.cancel, &QPushButton::clicked, &m_tool, [this] { m_tool.escape(); });
    connect(&m_tool, &SketchText::changed, this, &SketchTextPanel::refresh);
    connect(&m_tool, &SketchText::opened, this, &SketchTextPanel::open);
    connect(&m_tool, &SketchText::placed, this, [this] { m_text->words().setFocus(Qt::OtherFocusReason); });
    connect(&m_tool, &SketchText::acceptWanted, this, &SketchTextPanel::accept);
    host.onNarrowChanged([this] { m_hasOpened = m_tool.isOpen() && m_openProperties(true); });
    refresh();
}

void SketchTextPanel::refresh() {
    setVisible(m_tool.isOpen());
    if (!m_tool.isOpen() && std::exchange(m_hasOpened, false))
        m_openProperties(false);
}

void SketchTextPanel::open() {
    m_isFilling = true;
    const auto *old = m_tool.text();
    m_lastHeight = 10;
    if (old) {
        m_text->load(old->words, old->font);
        m_height->setFormula(old->height);
        const auto at = std::ranges::find(ALIGNS, old->align);
        m_align->button(at == ALIGNS.end() ? 0 : int(at - ALIGNS.begin()))->setChecked(true);
    } else {
        m_text->reset(); // the height and the alignment stay as they were for the last one
        if (m_height->formula().isEmpty())
            m_height->setFormula(usesMillimetres(m_project) ? u"10 mm"_s : u"1/2 in"_s);
    }
    m_isFilling = false;
    edited();
    setVisible(true);
    m_hasOpened = m_openProperties(true) || m_hasOpened;
    m_text->words().setFocus(Qt::OtherFocusReason);
    m_text->words().selectAll();
}

QString SketchTextPanel::align() const { return ALIGNS[std::size_t(std::max(0, m_align->checkedId()))]; }

QAbstractButton &SketchTextPanel::alignButton(const QString &align) const {
    return *m_align->button(int(std::ranges::find(ALIGNS, align) - ALIGNS.begin()));
}

// trace: R-SKT-042.C7
void SketchTextPanel::edited() {
    if (m_isFilling || !m_tool.isOpen())
        return;
    if (const auto height = m_project.readLength(m_height->liveFormula()); height && *height > 0)
        m_lastHeight = *height;
    m_tool.show(m_text->outlines(align()), m_lastHeight);
    const auto problem = m_text->problem();
    m_ok->setEnabled(problem.isEmpty());
    m_ok->setToolTip(problem);
    showProblem(*m_problem, *this, *m_form, {});
}

// trace: R-SKT-042.C10
void SketchTextPanel::accept() {
    if (!m_tool.isOpen() || !m_text->problem().isEmpty())
        return;
    if (!m_height->enter())
        return m_height->line()->setFocus();
    QJsonObject args{{u"height"_s, m_height->liveFormula()}, {u"align"_s, align()}};
    const auto *old = m_tool.text();
    if (!old || old->words != m_text->words().text() || old->font != m_text->font().currentText())
        m_text->addArguments(args); // else the outlines stay as they are (C5)
    if (const auto created = createArgument(m_height->create()); !created.isEmpty())
        args.insert("create"_L1, created);
    if (const auto why = m_tool.write(args); !why.isEmpty())
        showProblem(*m_problem, *this, *m_form, why);
}
