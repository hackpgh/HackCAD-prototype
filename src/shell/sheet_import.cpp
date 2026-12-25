#include "sheet_import.h"

#include "drawing_page.h"
#include "project.h"

#include <QJsonValue>
#include <QStringList>

using Qt::StringLiterals::operator""_s;

SheetImport::SheetImport(Project &project, DrawingPage &page)
    : QObject(&page), m_project(project), m_page(page),
      m_planning(project, u"import_plan"_s, [this](const QJsonObject &answer) { take(answer); }) {
    connect(&page, &DrawingPage::shownChanged, this, [this] {
        if (!m_sheet.isEmpty() && m_sheet != m_page.sheet())
            clear();
    });
    connect(&page, &DrawingPage::sheetRead, this, [this] {
        if (m_on)
            plan(); // the project changed meanwhile
    });
}

void SheetImport::start() {
    clear();
    m_sheet = m_page.sheet();
    if (m_sheet.isEmpty())
        return;
    m_on = true;
    plan();
    emit changed();
}

void SheetImport::clear() {
    m_planning.cancel();
    m_on = false;
    m_sheet.clear();
    m_message.clear();
    m_unplaced = {};
    emit changed();
}

void SheetImport::plan() {
    if (!m_page.isReading())
        m_planning.read({{u"sheet"_s, m_sheet}}); // when the core is busy the sheet is read again, and then this
}

void SheetImport::take(const QJsonObject &plan) {
    m_on = false;
    const auto dimensions = plan[u"dimensions"].toArray();
    m_unplaced = plan[u"unplaced"].toArray();
    if (!plan.contains(u"dimensions"))
        m_message = tr("The sizes could not be read · Try again");
    else if (!dimensions.isEmpty() && !m_page.send(u"add_dimensions"_s, {{u"dimensions"_s, dimensions}}))
        m_message = m_project.problem();
    else if (!m_unplaced.isEmpty())
        m_message = tr("%1 placed, %2 without a place · The properties say why").arg(dimensions.size()).arg(m_unplaced.size());
    else if (dimensions.isEmpty())
        m_message = tr("Every size of the model is on this sheet already");
    else
        m_message = tr("%1 placed · Undo takes them away again").arg(dimensions.size());
    emit changed();
}

QString SheetImport::unplaced() const {
    if (m_unplaced.isEmpty())
        return {};
    QStringList lines{tr("Could not be placed (%1)").arg(m_unplaced.size())};
    for (const auto &value : m_unplaced) {
        const auto one = value.toObject();
        lines << tr("%1 · %2\n%3").arg(one[u"name"].toString(), one[u"text"].toString(), one[u"reason"].toString());
    }
    return lines.join(u"\n\n"_s);
}
