#include "face_tool.h"

#include "drawing_page.h"
#include "finish_choice.h"
#include "project.h"
#include "sketch_command.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>

#include <algorithm>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

/** A face as commands take it. */
QJsonObject placeOf(const SheetEdge &face) { return {{u"body"_s, face.of[u"body"]}, {u"face"_s, face.of[u"face"]}}; }

} // namespace

FaceTool::FaceTool(Project &project, DrawingPage &page)
    : QObject(&page), m_project(project), m_page(page), m_finish(FinishChoice::USUAL), m_edges(project, page, [this] {
          findFaceAgain();
          m_page.paper().update();
          emit changed();
      }) {
    connect(&page, &DrawingPage::sheetRead, this, [this] {
        if (isOn())
            m_edges.read();
    });
    connect(&page, &DrawingPage::shownChanged, this, [this] {
        if (isOn() && m_sheet != m_page.sheet())
            stop(); // another sheet, or none
    });
}

void FaceTool::startRepair(const QJsonObject &frame, const QString &letter) {
    m_frame = frame;
    m_letter = letter;
    start(letter.isEmpty() ? Purpose::Face : Purpose::Datum);
}

void FaceTool::endRepair() {
    stop();
    m_page.paper().selectSymbol(SheetPaper::symbolKey(m_frame));
}

void FaceTool::start(Purpose purpose) {
    if (m_page.sheet().isEmpty())
        return;
    m_purpose = purpose;
    m_sheet = m_page.sheet();
    m_problem.clear();
    m_face.reset();
    m_pointer.reset();
    m_wantsDatums = false;
    m_page.paper().setTool(this);
    m_page.paper().setFocus();
    m_edges.start();
    emit changed();
}

void FaceTool::stop() {
    if (!isOn())
        return;
    m_purpose = Purpose::None;
    m_problem.clear();
    m_face.reset();
    m_edges.cancel();
    m_page.paper().setTool(nullptr);
    emit changed();
}

void FaceTool::stepBack() {
    if (m_face)
        forgetFace();
    else
        stop();
}

void FaceTool::forgetFace() {
    m_problem.clear();
    m_face.reset();
    m_wantsDatums = false;
    m_page.paper().update();
    emit changed();
}

void FaceTool::setFinish(double finish) {
    if (std::exchange(m_finish, finish) != finish)
        emit changed();
}

void FaceTool::setWantsDatums(bool wants) {
    if (std::exchange(m_wantsDatums, wants) != wants)
        emit changed();
}

/** After a change of the project the numbers of faces may be others: the face stays when it is where it was. */
void FaceTool::findFaceAgain() {
    if (!m_face)
        return;
    const auto &all = m_edges.faces();
    const auto same = std::find_if(all.begin(), all.end(), [this](const SheetEdge &one) {
        return one.view == m_face->view && one.form == m_face->form && one.numbers == m_face->numbers && placeOf(one) == placeOf(*m_face);
    });
    if (same == all.end())
        forgetFace();
    else
        m_face = *same;
}

QString FaceTool::hint() const {
    if (!m_problem.isEmpty())
        return m_problem;
    switch (m_purpose) {
    case Purpose::Finish:
        if (const auto missing = m_page.paper().sheet()[u"notShown"].toArray().size(); missing > 0)
            return missing == 1 ? tr("Click the faces that a machine cuts to size · 1 marked face has no symbol, as no view here shows it from the side")
                                : tr("Click the faces that a machine cuts to size · %1 marked faces have no symbol, as no view here shows them from the side").arg(missing);
        return tr("Click the faces that a machine cuts to size, where a view shows them from the side · %1").arg(finishText(m_finish));
    case Purpose::Tolerance:
        if (!m_face)
            return tr("Click the face that must be right, where a view shows it as a line or a circle");
        return m_wantsDatums ? tr("Click the faces to measure from, the most important first") : tr("Say in the properties what must be right · Click another face to take that one");
    case Purpose::Face:
        return tr("Click the face that this tolerance belongs to");
    case Purpose::Datum:
        return tr("Click the face that is datum %1 from now on").arg(m_letter);
    case Purpose::None:
        break;
    }
    return {};
}

void FaceTool::say(const QString &problem) {
    m_problem = problem;
    emit changed();
}

void FaceTool::hover(const QPointF &paper) {
    m_pointer = paper;
    m_page.paper().update();
}

void FaceTool::leave() {
    m_pointer.reset();
    m_page.paper().update();
}

void FaceTool::press(const QPointF &paper) {
    m_pointer = paper;
    const auto face = m_edges.faceAt(paper);
    if (face)
        return take(*face);
    say(isReady() ? tr("No face here · Click a line or a circle that shows a face from the side") : tr("Looking for the faces of the views…"));
}

void FaceTool::take(const SheetEdge &face) {
    m_problem.clear();
    switch (m_purpose) {
    case Purpose::Finish:
        if (!m_project.execute(commandText(u"mark_machined"_s, {{u"faces"_s, QJsonArray{placeOf(face)}}, {u"finish"_s, m_finish}}, newId())))
            return say(m_project.problem());
        break;
    case Purpose::Tolerance:
        if (m_face && m_wantsDatums) {
            if (placeOf(face) == placeOf(*m_face))
                return say(tr("This is the face itself · Click the face to measure from"));
            emit datumClicked(face);
            break;
        }
        m_face = face;
        m_page.paper().update();
        break;
    case Purpose::Face:
        if (!m_page.send(u"set_geometric_tolerance"_s, {{u"tolerance"_s, m_frame[u"id"]}, {u"face"_s, placeOf(face)}}))
            return say(m_project.problem());
        return endRepair();
    case Purpose::Datum:
        if (!m_project.execute(commandText(u"set_datum"_s, {{u"face"_s, placeOf(face)}, {u"letter"_s, m_letter}}, newId())))
            return say(m_project.problem());
        return endRepair();
    case Purpose::None:
        return;
    }
    emit changed();
}

void FaceTool::paint(QPainter &painter, const SheetPaper &paper) const {
    if (m_face)
        paintSheetEdge(painter, paper, *m_face, 3);
    if (m_pointer)
        if (const auto face = m_edges.faceAt(*m_pointer))
            paintSheetEdge(painter, paper, *face, 2);
}
