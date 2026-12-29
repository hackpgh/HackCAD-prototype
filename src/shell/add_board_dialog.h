/**
 * @file
 * The dialog Add board (DLG-ELEC-01): how to make the circuit board.
 */
#pragma once

#include <QDialog>
#include <QString>

class QLabel;
class QPushButton;

/** Shows the four ways to a board as cards. Only drawing one here is built so far; the others say so. */
class AddBoardDialog : public QDialog {
    Q_OBJECT
public:
    /** @param why a line above the cards, such as why a tool needs a board first; empty for none */
    explicit AddBoardDialog(const QString &why = {}, QWidget *parent = nullptr);

private:
    QPushButton *m_continue = nullptr;
    QLabel *m_hint = nullptr;
};
