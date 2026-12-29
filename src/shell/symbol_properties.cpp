#include "symbol_properties.h"

#include "drawing_page.h"
#include "face_tool.h"
#include "finish_choice.h"
#include "geometric_panel.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "sheet_paper.h"
#include "sheet_symbols.h"
#include "sketch_command.h"
#include "translations.h"
#include "workspace_mode.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QStringList>

#include <utility>

using namespace Qt::StringLiterals;

SymbolProperties::SymbolProperties(const ModeHost &host, DrawingPage &page, FaceTool &tool)
    : m_project(host.project), m_page(&page), m_tool(&tool), m_heading(operation_panel::headingOf(tr("Finish"))), m_finish(new FinishChoice("sheet"_L1)),
      m_panel(new GeometricPanel(host.project)), m_reading(host.project, u"geometric_tolerance"_s, [this](const QJsonObject &answer) { take(answer); }) {
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    layout->addWidget(m_heading);
    m_finish->setAccessibleName(tr("Finish"));
    layout->addWidget(m_finish);
    layout->addWidget(m_panel, 1);
    host.properties.insertWidget(host.properties.count() - 1, this, 1);
    hide();
    connect(m_finish, &FinishChoice::changed, this, &SymbolProperties::giveFinish);
    connect(m_panel, &GeometricPanel::accepted, this, &SymbolProperties::accept);
    connect(m_panel, &GeometricPanel::cancelled, this, &SymbolProperties::cancel);
    connect(m_panel, &GeometricPanel::datumWanted, this, &SymbolProperties::useAsDatum);
    connect(m_panel, &GeometricPanel::edited, this, [this] {
        if (m_tool)
            m_tool->setWantsDatums(m_panel->wantsDatum());
    });
    connect(&tool, &FaceTool::datumClicked, this, &SymbolProperties::takeDatum);
    connect(&page, &DrawingPage::sheetRead, this, &SymbolProperties::read); // when the project is ready again
}

void SymbolProperties::showNow(bool isOpen) {
    const bool isHere = isOpen && m_page && m_tool;
    const auto purpose = isHere ? m_tool->purpose() : FaceTool::Purpose::None;
    const auto chosen = isHere && purpose == FaceTool::Purpose::None ? m_page->paper().chosenSymbol() : QJsonObject();
    const bool isFinish = chosen["kind"_L1].toString() == "finish"_L1;
    m_mark = isFinish ? chosen["id"_L1].toString() : QString();
    QJsonObject subject;
    if (purpose == FaceTool::Purpose::Tolerance && m_tool->face())
        subject = {{u"face"_s, QJsonObject{{u"body"_s, m_tool->face()->of["body"_L1]}, {u"face"_s, m_tool->face()->of["face"_L1]}}}};
    else if (isFrame(chosen))
        subject = {{u"sheet"_s, m_page->sheet()}, {u"tolerance"_s, chosen["id"_L1]}};

    const bool showsFinish = isFinish || purpose == FaceTool::Purpose::Finish;
    if (showsFinish)
        m_finish->setFinish(isFinish ? chosen["finish"_L1].toDouble() : m_tool->finish());
    m_heading->setVisible(showsFinish);
    m_finish->setVisible(showsFinish);
    m_panel->setVisible(!subject.isEmpty());
    setVisible(showsFinish || !subject.isEmpty());
    if (std::exchange(m_subject, subject) != subject) {
        m_awaited = {};
        m_reading.cancel();
        m_panel->clear();
        read();
    }
}

void SymbolProperties::read() {
    if (!m_subject.isEmpty())
        m_reading.read(m_subject); // while the project rebuilds this is refused; the sheet is read after that, and then this
}

void SymbolProperties::take(const QJsonObject &answer) {
    if (const auto message = answer["message"_L1].toString(); !message.isEmpty())
        return m_panel->refuse(coreWords(message));
    if (!answer["characteristics"_L1].isArray())
        return;
    m_panel->showAnswer(answer);
    if (m_awaited.isEmpty())
        return;
    for (const auto &value : answer["datums"_L1].toArray())
        if (const auto datum = value.toObject(); datum["face"_L1].toObject() == m_awaited) {
            m_awaited = {};
            return m_panel->addDatum(datum["letter"_L1].toString());
        }
}

void SymbolProperties::giveFinish() {
    if (!m_tool)
        return;
    if (m_mark.isEmpty())
        return m_tool->setFinish(m_finish->finish());
    m_project.execute(commandText(u"mark_machined"_s, {{u"marks"_s, QJsonArray{m_mark}}, {u"finish"_s, m_finish->finish()}}, newId()));
}

void SymbolProperties::useAsDatum() {
    if (!m_project.execute(commandText(u"set_datum"_s, {{u"face"_s, m_subject["face"_L1]}}, newId())))
        return m_panel->refuse(m_project.problem());
    if (m_tool)
        m_tool->forgetFace(); // the next click is the face that is measured from it
}

void SymbolProperties::takeDatum(const SheetEdge &face) {
    if (const auto letter = face.of["datum"_L1].toString(); !letter.isEmpty())
        return m_panel->addDatum(letter);
    const QJsonObject place{{u"body"_s, face.of["body"_L1]}, {u"face"_s, face.of["face"_L1]}};
    if (!m_project.execute(commandText(u"set_datum"_s, {{u"face"_s, place}}, newId())))
        return m_panel->refuse(m_project.problem());
    m_awaited = place;
}

void SymbolProperties::accept() {
    if (!m_page || m_subject.isEmpty() || !m_panel->isAcceptable() || !m_panel->enter())
        return;
    auto args = m_panel->arguments();
    const bool isNew = m_subject.contains("face"_L1);
    if (isNew) {
        args.insert(u"face"_s, m_subject["face"_L1]);
        args.insert(u"view"_s, m_tool && m_tool->face() ? m_tool->face()->view : QString());
    } else {
        args.insert(u"tolerance"_s, m_subject["tolerance"_L1]);
    }
    if (!m_page->send(isNew ? u"add_geometric_tolerance"_s : u"set_geometric_tolerance"_s, args))
        return m_panel->refuse(m_project.problem());
    if (!isNew)
        return m_panel->settle(); // the sheet is read again, and then this
    chooseNewFrame();
    if (m_tool)
        m_tool->stop();
}

/** Chooses the frame that was added, as soon as the sheet with it is read. */
void SymbolProperties::chooseNewFrame() {
    QStringList known;
    for (const auto &symbol : m_page->paper().symbols())
        known << SheetPaper::symbolKey(symbol.toObject());
    connect(m_page, &DrawingPage::sheetRead, this, [this, known] {
        for (const auto &value : m_page->paper().symbols())
            if (const auto symbol = value.toObject(); isFrame(symbol) && !known.contains(SheetPaper::symbolKey(symbol)))
                return m_page->paper().selectSymbol(SheetPaper::symbolKey(symbol));
    }, Qt::SingleShotConnection);
}

void SymbolProperties::cancel() {
    if (m_subject.contains("face"_L1) && m_tool)
        m_tool->stop();
    else
        m_panel->restore();
}
