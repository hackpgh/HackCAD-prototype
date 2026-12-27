#include "glue_up_panel.h"

#include "project.h"
#include "stock_facts.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>

using namespace Qt::StringLiterals;

namespace {

constexpr double USUAL_BOARD = 139.7; ///< 5 1/2 in, a board that most jointers take.

} // namespace

GlueUpPanel::GlueUpPanel(Project &project, QWidget *parent)
    : StockedPanel(project, parent, false), m_boards(new WrappedLabel), m_hint(new WrappedLabel), m_ends(new BoardEnds) {
    auto &size = addGroup(tr("Size of the panel"), "SCR-WOOD-05.E1"_L1);
    lengths().add(size, u"length"_s, tr("Length"), tr("panel length"), tr("Along the boards, which is the way of the grain"));
    lengths().add(size, u"width"_s, tr("Width"), tr("panel width"), tr("Across the boards"));
    addStock(size);
    auto &board = addGroup(tr("Boards"), "SCR-WOOD-05.E2"_L1);
    lengths().add(board, u"board"_s, tr("Board width"), tr("board width"), tr("No board gets wider than this. All get the same width, as few as it takes"));
    auto &ends = addGroup(tr("Board ends"), "SCR-WOOD-05.E3"_L1);
    ends.addRow(operation_panel::headingOf(tr("Board ends")));
    ends.addRow(m_ends);
    m_boards->setObjectName(u"glueUpBoards"_s);
    showsWordsFrom(*m_boards, WordsFrom::core);
    board.addRow(m_boards);
    m_hint->setObjectName(u"glueUpHint"_s);
    showsWordsFrom(*m_hint, WordsFrom::core);
    ends.addRow(m_hint);
    addFoot("glueUp"_L1);
    reset();
}

void GlueUpPanel::reset() {
    sizes().start(u"length"_s, u"44 in"_s, u"1100 mm"_s);
    sizes().start(u"width"_s, u"22 in"_s, u"550 mm"_s);
    const auto stocks = readStocks(m_project);
    const auto *stock = stockFor(stocks, false);
    const bool isNarrow = stock && stock->actual.width > 0 && stock->actual.width < USUAL_BOARD;
    const auto widest = isNarrow ? lengthWords(m_project, stock->actual.width) : QString();
    sizes().start(u"board"_s, isNarrow ? widest : u"5 1/2 in"_s, isNarrow ? widest : u"140 mm"_s);
    showStep(false);
    showPreview({});
}

void GlueUpPanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    sizes().load(settings, formulas);
    showStep(true);
    showPreview({});
}

void GlueUpPanel::showPreview(const QJsonObject &preview) {
    const auto problem = preview["problem"_L1].toString();
    showRefusal(problem, preview["field"_L1].toString());
    m_boards->showText(preview["text"_L1].toString());
    m_hint->showText(preview["hint"_L1].toString());
    QList<BoardEnd> ends;
    for (const auto &one : preview["boards"_L1].toArray())
        ends << BoardEnd{one["width"_L1].toDouble(), one["rings"_L1] == "up"_L1};
    m_ends->show(ends);
    settle();
}
