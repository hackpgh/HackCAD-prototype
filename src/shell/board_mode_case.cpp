/**
 * @file
 * The part of BoardMode that lines parts up with the case (R-ELEC-029): it shows the case around the board, takes the click on an opening, and
 * turns round which of the two follows the other.
 */
#include "board_mode.h"

#include "add_board_dialog.h"
#include "board_paper.h"
#include "board_words.h"
#include "case_keeping.h"
#include "project.h"
#include "tool_register.h"

#include <QJsonArray>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

void BoardMode::joinCase() {
    auto &paper = m_page->paper();
    m_host.tools.build(u"place_from_case"_s, [this] {
        if (!openForTool(true))
            return;
        m_page->paper().setTool(BoardPaper::Tool::Opening);
        m_page->paper().setFocus();
        readCase();
    }, [this] {
        delete m_dialog;
        if (m_page)
            m_page->paper().setTool(BoardPaper::Tool::Select);
    }, this);
    connect(&paper, &BoardPaper::openingChosen, this, &BoardMode::placeFromCase);
    connect(&paper, &BoardPaper::driveClicked, this, &BoardMode::reverseDrive);
    connect(m_page, &BoardPage::referenceChanged, this, &BoardMode::readCase);
    connect(&m_host.project, &Project::rebuilt, this, &BoardMode::readCase);
    m_keeping = new CaseKeeping(m_host.project, [this] {
        const auto boards = m_circuit[u"layouts"].toArray();
        return !boards.isEmpty() && !(m_page && m_page->paper().isBusy()) && m_host.tools.active() != "sketch"_L1;
    }, this);
    connect(&paper, &BoardPaper::busyChanged, m_keeping, &CaseKeeping::look);
    connect(&m_host.tools, &ToolRegister::activeChanged, m_keeping, &CaseKeeping::look);
}

// trace: SCR-ELEC-02.I10
void BoardMode::readCase() {
    if (!isShown() || !isBoardInView() || isProto() || m_isNew || m_layout.isEmpty())
        return;
    QJsonObject args{{u"layout"_s, m_layout}};
    const auto &paper = m_page->paper();
    if (paper.tool() == BoardPaper::Tool::Opening && !paper.part(paper.selected()).isEmpty())
        args[u"part"_s] = paper.selected(); // only what its side of the board faces
    if (const auto sketch = m_page->reference(); !sketch.isEmpty())
        args[u"sketch"_s] = sketch;
    m_caseReader.read(args); // not while something is rebuilt, after which it is asked again
}

void BoardMode::takeCase(const QJsonObject &answer) {
    if (answer.isEmpty() || answer.contains(u"problem"_s) || isProto() || m_isNew)
        return;
    m_page->paper().setCase(answer);
    if (m_page->paper().tool() == BoardPaper::Tool::Opening)
        tellOpenings();
    else
        tellLostOpenings();
}

/** Says why nothing lights up, while an opening is to be picked. */
void BoardMode::tellOpenings() {
    const auto &paper = m_page->paper();
    const auto &shape = paper.caseAround();
    if (shape[u"from"].toString() == "stand_in"_L1)
        m_page->say(tr("There is no case around this board yet. The dashed line marked REF only shows where one could be, 10 mm outside the board."),
                    {{tr("Make a case"), [this] { m_host.tools.start(u"enclosure"_s); }}});
    else if (!paper.part(paper.selected()).isEmpty() && shape[u"openings"].toArray().isEmpty())
        m_page->say(tr("The case has no opening on this side of %1. Cut a hole through the wall that lies over the board, from a sketch of its own, then try again.").arg(paper.selected()));
}

/** Says once which parts no longer find their opening. */
void BoardMode::tellLostOpenings() {
    QStringList lost;
    const auto links = m_page->paper().caseAround()[u"links"].toArray();
    for (const auto &link : links)
        if (const auto part = link[u"part"].toString(); !link[u"state"].toString().isEmpty() && !lost.contains(part))
            lost << part;
    if (std::exchange(m_lostOpenings, lost.join(u", "_s)) == m_lostOpenings || lost.isEmpty())
        return;
    m_page->say(tr("The case was changed, and the opening for %1 is not found for sure. The part stays where it is.").arg(m_lostOpenings),
                {{tr("Pick again"), [this, part = lost.first()] { pickOpening(part); }}, letGoFix(lost.first())});
}

void BoardMode::pickOpening(const QString &part) {
    m_page->paper().select(part);
    m_host.tools.start(u"place_from_case"_s);
}

// trace: R-ELEC-029.C3, SCR-ELEC-02.I9
void BoardMode::placeFromCase(const QString &part, const QJsonValue &opening) {
    if (!execute(u"place_from_case"_s, {{u"part"_s, part}, {u"opening"_s, opening}}))
        return;
    m_host.tools.endActive();
    m_page->say(tr("%1 is in the middle of the opening and follows it when the case changes. Click the arrow at the part to let the opening follow the part.").arg(part));
}

// trace: R-ELEC-029.C6, C7, SCR-ELEC-02.E13
void BoardMode::reverseDrive(const QString &part, const QJsonValue &opening) { change(u"reverse_case_link"_s, {{u"part"_s, part}, {u"opening"_s, opening}}); }

bool BoardMode::isTied(const QString &part, bool follows) const {
    const auto links = m_page->paper().caseAround()[u"links"].toArray();
    return std::ranges::any_of(links, [&](const auto &link) { return link[u"part"].toString() == part && (!follows || link[u"drive"].toString() == "case"_L1); });
}

BoardFix BoardMode::letGoFix(const QString &part) {
    return {tr("Let go of the case"), [this, part] { change(u"drop_case_link"_s, {{u"part"_s, part}}); }};
}
