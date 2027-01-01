/**
 * @file
 * The part of BoardMode that turns a board with holes into a milled board or a perfboard (R-ELEC-017).
 */
#include "board_mode.h"

#include "board_page.h"
#include "library_rail.h"
#include "project.h"
#include "promote_dialog.h"
#include "sketch_command.h"
#include "stock_library.h"
#include "tool_register.h"
#include "viewport.h"

using namespace Qt::StringLiterals;

// trace: R-ELEC-017.C1, C4, SCR-ELEC-01.E10, DLG-ELEC-02.I1, I2, I3
void BoardMode::askPromote(const QString &type) {
    if (!isProto())
        return;
    delete m_promote;
    auto *dialog = new PromoteDialog(m_host.project, m_layout, type, m_host.viewport.window());
    m_promote = dialog;
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    auto &stocks = m_host.library.stocks();
    const auto offer = [&stocks, dialog] { dialog->showBlanks(stocks.stocks()); };
    connect(&stocks, &StockLibrary::read, dialog, offer);
    offer();
    if (stocks.stocks().isEmpty() && !stocks.isReading())
        stocks.readAgain();
    connect(dialog, &PromoteDialog::promoteWanted, this, [this, dialog] {
        if (!m_host.project.execute(commandText(u"promote_board"_s, dialog->wanted(), newId()))) {
            dialog->showRefusal(m_host.project.problem());
            return;
        }
        dialog->accept();
        m_host.tools.endActive();
        if (const auto all = boards(); !all.isEmpty())
            open(all.last().first);
    });
    emit promoting(*dialog);
    dialog->open();
}
