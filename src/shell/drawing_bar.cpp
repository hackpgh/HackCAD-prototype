#include "drawing_bar.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "tool_bar.h"

#include <QAction>
#include <QHBoxLayout>
#include <QKeySequence>

#include <utility>

using Qt::StringLiterals::operator""_s;

DrawingBar::DrawingBar(QWidget *parent)
    : QWidget(parent), m_section(new QAction(tr("Section"), this)), m_detail(new QAction(tr("Detail"), this)),
      m_dimension(new QAction(tr("Dimension"), this)), m_import(new QAction(tr("Import model dims"), this)),
      m_holes(new QAction(tr("Hole table"), this)), m_finish(new QAction(tr("Finish symbol"), this)),
      m_tolerance(new QAction(tr("Tolerance"), this)), m_export(new QAction(tr("Export PDF"), this)),
      m_template(new QAction(tr("Turning template"), this)),
      m_plans(new QAction(tr("Plan set"), this)), m_strip(new ToolStrip) {
    nameScreenPart(*this, QLatin1StringView("SCR-DRAW-01.E4"), tr("Drawing toolbar"));
    setProperty("takesToolbarPlace", true); // as high as the toolbar it stands for
    m_section->setObjectName(u"drawing-section"_s);
    m_section->setToolTip(tr("%1\n%2").arg(m_section->text(), tr("Cuts the part along a line and shows it from inside: click two points across a view, then click "
                                                                "where the section goes.")));
    m_detail->setObjectName(u"drawing-detail"_s);
    m_detail->setToolTip(tr("%1\n%2").arg(m_detail->text(), tr("Shows a small place larger: click its middle on a view, click how far around it, then click where "
                                                              "the detail goes.")));
    const QKeySequence key(Qt::Key_D);
    m_dimension->setObjectName(u"drawing-dimension"_s);
    m_dimension->setShortcut(key);
    m_dimension->setToolTip(tr("%1 (%2)\n%3").arg(m_dimension->text(), key.toString(QKeySequence::NativeText),
                                                  tr("Measures the part: click an edge for its length or diameter, or two for the distance or angle "
                                                     "between them, then click where the label goes.")));
    m_import->setObjectName(u"drawing-import"_s);
    m_import->setToolTip(tr("%1\n%2").arg(m_import->text(), tr("Places the sizes that make the part, each one once. Undo takes them all away again.")));
    m_holes->setObjectName(u"drawing-hole-table"_s);
    m_holes->setToolTip(tr("%1\n%2").arg(m_holes->text(), tr("Lists the holes that face a view: where each one is, its size and its depth, with a tag beside it.")));
    m_finish->setObjectName(u"drawing-finish"_s);
    m_finish->setToolTip(tr("%1\n%2").arg(m_finish->text(), tr("Marks faces that a machine cuts to size and says how smooth: click them where a view shows them from the side.")));
    m_tolerance->setObjectName(u"drawing-tolerance"_s);
    m_tolerance->setToolTip(tr("%1\n%2").arg(m_tolerance->text(), tr("Says how flat, round, square, parallel or well placed a face must be, and names the faces to measure from.")));
    m_export->setObjectName(u"drawing-export"_s);
    m_export->setToolTip(tr("%1 (%2)\n%3").arg(m_export->text(), QKeySequence(Qt::CTRL | Qt::Key_E).toString(QKeySequence::NativeText),
                                               tr("Saves the sheets as a PDF, to print at their scale."))); // the key is that of File ▸ Export…
    m_template->setObjectName(u"drawing-turning-template"_s);
    m_template->setToolTip(tr("%1\n%2").arg(m_template->text(), tr("Prints a turned part at full size, to check the work on the lathe against it.")));
    m_plans->setObjectName(u"drawing-plan-set"_s);
    m_plans->setToolTip(tr("%1\n%2").arg(m_plans->text(), tr("Prints plans to build from: every part with its sizes, the joints, the cut list and templates at full size.")));
    addAction(m_dimension); // so that the key works while the button is behind "More"
    showStrip();
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 6, 0, 6, 0);
    layout->addWidget(m_strip, 1);
    for (const auto &[action, tool] : {std::pair{m_section, Tool::Section}, std::pair{m_detail, Tool::Detail}, std::pair{m_dimension, Tool::Dimension},
                                        std::pair{m_holes, Tool::HoleTable}, std::pair{m_finish, Tool::Finish}, std::pair{m_tolerance, Tool::Tolerance}}) {
        action->setCheckable(true);
        connect(action, &QAction::triggered, this, [this, tool] { emit toolWanted(tool); });
    }
    connect(m_import, &QAction::triggered, this, &DrawingBar::importWanted);
    connect(m_export, &QAction::triggered, this, &DrawingBar::exportWanted);
    connect(m_template, &QAction::triggered, this, &DrawingBar::templateWanted);
    connect(m_plans, &QAction::triggered, this, &DrawingBar::plansWanted);
    showTools(false, Tool::None, false, false);
}

void DrawingBar::showStrip() {
    QList<QAction *> files{m_export};
    if (m_hasPlans)
        files << m_plans;
    if (m_hasTemplate)
        files << m_template;
    m_strip->setTools({{.title = {}, .actions = sheetTools()}, {.title = {}, .actions = files}}, nullptr);
}

void DrawingBar::showPlans(bool hasPlans) {
    if (std::exchange(m_hasPlans, hasPlans) != hasPlans)
        showStrip();
}

void DrawingBar::showTools(bool hasSheet, Tool on, bool isImporting, bool hasTurned) {
    for (auto *action : {m_section, m_detail, m_dimension, m_holes, m_finish, m_tolerance})
        action->setEnabled(hasSheet);
    m_section->setChecked(on == Tool::Section);
    m_detail->setChecked(on == Tool::Detail);
    m_dimension->setChecked(on == Tool::Dimension);
    m_holes->setChecked(on == Tool::HoleTable);
    m_finish->setChecked(on == Tool::Finish);
    m_tolerance->setChecked(on == Tool::Tolerance);
    m_import->setEnabled(hasSheet && !isImporting);
    if (std::exchange(m_hasTemplate, hasTurned) != hasTurned)
        showStrip();
}

QList<SearchEntry> DrawingBar::searchEntries(bool isOpen, bool hasTurned) const {
    QList<SearchEntry> entries;
    for (const auto *action : searchTools()) {
        const bool ofPart = action == m_template;
        const bool isHere = ofPart ? hasTurned : isOpen;
        SearchEntry entry;
        entry.id = action->objectName();
        entry.name = isOpen || ofPart ? action->text() : tr("%1 on a drawing").arg(action->text());
        entry.line = action->toolTip().section(u'\n', 1);
        entry.key = action->shortcut().toString(QKeySequence::NativeText);
        entry.isHere = isHere;
        if (isHere)
            entry.place = tr("Drawing");
        else
            entry.reason = ofPart ? tr("Turn a part first: Turning profile in Model") : tr("Open a drawing sheet first");
        entries << entry;
    }
    return entries;
}

bool DrawingBar::use(const QString &entry) {
    for (auto *action : searchTools())
        if (action->objectName() == entry) {
            action->trigger();
            return true;
        }
    return false;
}
