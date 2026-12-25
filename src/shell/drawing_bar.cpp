#include "drawing_bar.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "tool_bar.h"

#include <QAction>
#include <QHBoxLayout>
#include <QKeySequence>

using Qt::StringLiterals::operator""_s;

DrawingBar::DrawingBar(QWidget *parent)
    : QWidget(parent), m_dimension(new QAction(tr("Dimension"), this)), m_import(new QAction(tr("Import model dims"), this)) {
    nameScreenPart(*this, QLatin1StringView("SCR-DRAW-01.E4"), tr("Drawing toolbar"));
    setProperty("takesToolbarPlace", true); // as high as the toolbar it stands for
    auto *strip = new ToolStrip;
    const QKeySequence key(Qt::Key_D);
    m_dimension->setObjectName(u"drawing-dimension"_s);
    m_dimension->setCheckable(true);
    m_dimension->setShortcut(key);
    m_dimension->setToolTip(tr("%1 (%2)\n%3").arg(m_dimension->text(), key.toString(QKeySequence::NativeText),
                                                  tr("Measures the part: click an edge for its length or diameter, or two for the distance or angle "
                                                     "between them, then click where the label goes.")));
    m_import->setObjectName(u"drawing-import"_s);
    m_import->setToolTip(tr("%1\n%2").arg(m_import->text(), tr("Places the sizes that make the part, each one once. Undo takes them all away again.")));
    addAction(m_dimension); // so that the key works while the button is behind "More"
    strip->setTools({{.title = {}, .actions = {m_dimension, m_import}}}, nullptr);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 6, 0, 6, 0);
    layout->addWidget(strip, 1);
    connect(m_dimension, &QAction::triggered, this, &DrawingBar::dimensionWanted);
    connect(m_import, &QAction::triggered, this, &DrawingBar::importWanted);
    showTools(false, false, false);
}

void DrawingBar::showTools(bool hasSheet, bool isDimensioning, bool isImporting) {
    m_dimension->setEnabled(hasSheet);
    m_dimension->setChecked(isDimensioning);
    m_import->setEnabled(hasSheet && !isImporting);
}

QList<SearchEntry> DrawingBar::searchEntries(bool isOpen) const {
    QList<SearchEntry> entries;
    for (const auto *action : {m_dimension, m_import}) {
        SearchEntry entry;
        entry.id = action->objectName();
        entry.name = isOpen ? action->text() : tr("%1 on a drawing").arg(action->text());
        entry.line = action->toolTip().section(u'\n', 1);
        entry.key = action->shortcut().toString(QKeySequence::NativeText);
        entry.isHere = isOpen;
        if (isOpen)
            entry.place = tr("Drawing");
        else
            entry.reason = tr("Open a drawing sheet first");
        entries << entry;
    }
    return entries;
}

bool DrawingBar::use(const QString &entry) {
    for (auto *action : {m_dimension, m_import})
        if (action->objectName() == entry) {
            action->trigger();
            return true;
        }
    return false;
}
